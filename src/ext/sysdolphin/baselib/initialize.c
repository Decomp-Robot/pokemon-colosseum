#include <stdarg.h>
#include <string.h>
#include <macros.h>
#include <sysdolphin/baselib/initialize.h>
#include <sysdolphin/baselib/aobj.h>
#include <sysdolphin/baselib/debug.h>
#include <sysdolphin/baselib/displayfunc.h>
#include <sysdolphin/baselib/fobj.h>
#include <sysdolphin/baselib/id.h>
#include <sysdolphin/baselib/list.h>
#include <sysdolphin/baselib/lobj.h>
#include <sysdolphin/baselib/memory.h>
#include <sysdolphin/baselib/mtx.h>
#include <sysdolphin/baselib/objalloc.h>
#include <sysdolphin/baselib/random.h>
#include <sysdolphin/baselib/robj.h>
#include <sysdolphin/baselib/shadow.h>
#include <sysdolphin/baselib/state.h>
#include <sysdolphin/baselib/video.h>
#include <dolphin/dvd.h>
#include <dolphin/gx/GXFrameBuffer.h>
#include <dolphin/gx/GXGeometry.h>
#include <dolphin/gx/GXLighting.h>
#include <dolphin/gx/GXManage.h>
#include <dolphin/gx/GXPixel.h>
#include <dolphin/gx/GXTexture.h>
#include <dolphin/os/OSAlloc.h>
#include <dolphin/os.h>
#include <dolphin/vi/vifuncs.h>

typedef struct _HSD_MemInfo {
    u32 physical_mem_size;
    u32 system_mem_size;
    u32 xfb_size;
    u32 gx_fifo_size;
    u32 heap_size;
} HSD_MemInfo;

static const u32 HSD_ARENA_ALIGN = 32;
static const u32 HSD_XFB_WIDTH_ALIGN = 16;
static const u32 HSD_DEFAULT_FIFO_SIZE = 256 * 1024;
static const u32 HSD_DEFAULT_XFB_NUM = 2;
static const s32 MAX_FRAMEBUFFERS = 3;

static OSHeapHandle cur_heap = -1;
static GXRenderModeObj* iparam_render_mode = &GXNtsc480IntDf;
static GXZFmt16 iparam_z_fmt = GX_ZC_MID;
static u32 iparam_gx_fifo_size = HSD_DEFAULT_FIFO_SIZE;
static u32 iparam_framebuffer_num = HSD_DEFAULT_XFB_NUM;
static GXColor default_light_color = {0, 0, 0, 0};

static void ForgetMemory(void)
{
    typedef void (*ForgetMemoryFunc)(void);
    const ForgetMemoryFunc reset_funcs[] = {
        HSD_AObjInit,
        _HSD_DispForgetMemory,
        HSD_IDClear,
        HSD_ObjAllocResetRegistry,
        HSD_RandForgetMemory,
        HSD_RObjResetArgBuffer,
        NULL,
    };
    s32 i;

    for (i = 0; reset_funcs[i] != NULL; i++) {
        reset_funcs[i]();
    }
}

static HSD_ObjAllocData* GetObjAllocData(s32 index, const char** name)
{
    const struct HSD_AllocatorEntry {
        HSD_ObjAllocData* (*get_data)(void);
        const char* name;
    } allocators[] = {
        {HSD_AObjGetAllocData, "aobj"},
        {HSD_FObjGetAllocData, "fobj"},
        {HSD_IDGetAllocData, "id"},
        {HSD_SListGetAllocData, "slist"},
        {HSD_DListGetAllocData, "dlist"},
        {HSD_VecGetAllocData, "vec"},
        {HSD_MtxGetAllocData, "mtx"},
        {HSD_RObjGetAllocData, "robj"},
        {HSD_RValueGetAllocData, "rval"},
        {HSD_ShadowGetAllocData, "shadow"},
        {HSD_RenderGetAllocData, "render"},
        {HSD_ChanGetAllocData, "chan"},
        {HSD_TevRegGetAllocData, "tevreg"},
        {NULL, NULL},
    };

    const struct HSD_AllocatorEntry* entry = &allocators[index];

    *name = entry->name;
    if (entry->get_data == NULL) {
        return NULL;
    }
    return entry->get_data();
}

static HSD_MemInfo mem_info;
static void* xfb[MAX_FRAMEBUFFERS];

static HSD_RenderPass render_pass;
static HSD_CacheInvalidateFlags cache_invalidate_flags;
static BOOL already_reported;
static BOOL iparam_memory_callbacks;
static s32 iparam_mem_size;
static BOOL hsd_initialized;
static GXPixelFmt iparam_pix_fmt;
static GXFifoObj* gx_fifo;
static void* iparam_heap_end;
static void* iparam_heap_start;
static void* heap_end;
static void* heap_start;

BOOL HSD_SetInitParameter(HSD_InitParameter param, ...)
{
    va_list ap;
    BOOL result = FALSE;

    if (hsd_initialized) {
        if (!already_reported) {
            OSReport("init parameter should be set before invoking HSD_Init().\n");
            already_reported = TRUE;
        }
        return result;
    }

    va_start(ap, param);
    switch (param) {
    case HSD_INIT_GX_FIFO_SIZE: {
        u32 size = va_arg(ap, u32);
        if (size != 0) {
            iparam_gx_fifo_size = size;
            result = TRUE;
        }
        break;
    }
    case HSD_INIT_FRAMEBUFFER_NUM: {
        u32 num = va_arg(ap, u32);
        if (num != 0) {
            iparam_framebuffer_num = num;
            result = TRUE;
        }
        break;
    }
    case HSD_INIT_MEM_SIZE: {
        u32 size = va_arg(ap, u32);
        if (size < OSGetPhysicalMemSize()) {
            iparam_mem_size = size;
            result = TRUE;
        }
        break;
    }
    case HSD_INIT_HEAP_RANGE: {
        void* start = va_arg(ap, void*);
        void* end = va_arg(ap, void*);

        iparam_heap_start = start;
        iparam_heap_end = end;
        result = TRUE;
        break;
    }
    case HSD_INIT_MEMORY_CALLBACKS: {
        __mem_cb cb;

        cb.alloc = va_arg(ap, HSD_MemAllocFunc);
        cb.free = va_arg(ap, HSD_MemFreeFunc);
        cb.reset_heap = va_arg(ap, HSD_MemResetHeapFunc);
        cb.check_heap = va_arg(ap, HSD_MemCheckHeapFunc);
        cb.is_heap_mem = va_arg(ap, HSD_MemIsHeapMemFunc);
        if (va_arg(ap, void*) != NULL) {
            OSReport("ERROR in HSD_SetInitParameter():\n");
            OSReport("  HSD_INIT_MEMORY_CALLBACKS was given invalid arguments.\n");
        } else {
            HSD_SetMemCB(&cb, sizeof(cb));
            iparam_memory_callbacks = TRUE;
            result = TRUE;
        }
        break;
    }
    case HSD_INIT_RENDER_MODE: {
        GXRenderModeObj* rmode = va_arg(ap, GXRenderModeObj*);
        if (rmode != NULL) {
            iparam_render_mode = rmode;
            result = TRUE;
        }
        break;
    }
    case HSD_INIT_HEAP_MAX_NUM:
        OSReport("ERROR in HSD_SetInitParameter():\n");
        OSReport("  HSD_INIT_HEAP_MAX_NUM is obsolete since 1.3.0.0. \n");
        if (va_arg(ap, s32) == 0) {
            result = TRUE;
        }
        break;
    case HSD_INIT_AUDIO_HEAP_SIZE:
        OSReport("ERROR in HSD_SetInitParameter():\n");
        OSReport("  HSD_INIT_AUDIO_HEAP_SIZE is obsolete since 1.3.0.0. \n");
        break;
    }
    va_end(ap);

    return result;
}

static void ReportObjAllocators(void)
{
    const char* section_name = "objalloc.h";
    const char* name;
    HSD_ObjAllocData* data;
    int total_used = 0;
    int total_freed = 0;
    int total_peak = 0;
    s32 i;

    for (i = 0; (data = GetObjAllocData(i, &name)) != NULL; i++) {
        int used = data->num_alloc;
        int freed = data->num_free;
        int peak = data->num_alloc_max;

        OSReport("objalloc: %s\tusing %d\tfreed %d\tpeak %d\n", name, used, freed, peak);
        total_used += used;
        total_freed += freed;
        total_peak += peak;
    }
    OSReport("objalloc: %s\tusing %d\tfreed %d\tpeak %d\n", section_name,
             total_used, total_freed, total_peak);
}

void HSD_SetPixelFmt(GXPixelFmt pix_fmt, GXZFmt16 z_fmt)
{
    HSD_ASSERT(758, pix_fmt != GX_PF_RGB565_Z16);
    iparam_pix_fmt = pix_fmt;
    iparam_z_fmt = z_fmt;
}

void HSD_InvalidateCache(u32 flags)
{
    cache_invalidate_flags |= flags;
}

void HSD_CheckRenderPassNormal(void)
{
    if (render_pass != HSD_RENDER_PASS_NORMAL) {
        ASSERT(FALSE);
        return;
    }
}

void HSD_StartRender(HSD_RenderPass pass)
{
    GXRenderModeObj* rmode = &RenderMode.setting.config.rmode;

    render_pass = pass;
    if (rmode->aa) {
        GXSetPixelFmt(GX_PF_RGB565_Z16, iparam_z_fmt);
    } else {
        GXSetPixelFmt(iparam_pix_fmt, GX_ZC_LINEAR);
    }
    GXSetFieldMode(rmode->field_rendering, rmode->xfbHeight < rmode->viHeight);
    if (cache_invalidate_flags != 0) {
        if (cache_invalidate_flags & HSD_INVALIDATE_VTX_CACHE) {
            GXInvalidateVtxCache();
        }
        if (cache_invalidate_flags & HSD_INVALIDATE_TEX_CACHE) {
            GXInvalidateTexAll();
        }
        cache_invalidate_flags = 0;
    }
}

HSD_RenderPass HSD_RenderPassGet(void)
{
    return render_pass;
}

void HSD_ObjDumpStat(void)
{
    ReportObjAllocators();
    if (!iparam_memory_callbacks && cur_heap >= 0) {
        int remain = OSCheckHeap(cur_heap);
        int heap_size = mem_info.heap_size;

        if (remain >= 0) {
            OSReport("objalloc: %s\tusing %d\tfreed %d\tpeak %d\n",
                     "sysdolphin_base_library", heap_size - remain, remain, heap_size);
        }
    }
}

static inline OSHeapHandle GetDefaultHeap(void)
{
    HSD_ASSERT(438, !iparam_memory_callbacks);
    return cur_heap;
}

static BOOL HSD_DefaultIsHeapMem(void* ptr)
{
    return heap_start <= ptr && ptr < heap_end;
}

static void HSD_DefaultResetHeap(void)
{
    OSDestroyHeap(cur_heap);
    if (iparam_heap_start != NULL && iparam_heap_end != NULL) {
        heap_start = iparam_heap_start;
        heap_end = iparam_heap_end;
        iparam_heap_start = NULL;
        iparam_heap_end = NULL;
    }
    cur_heap = OSCreateHeap(heap_start, heap_end);
    OSSetCurrentHeap(cur_heap);
}

static s32 HSD_DefaultCheckHeap(void)
{
    return OSCheckHeap(GetDefaultHeap());
}

static void HSD_DefaultMemFree(void* ptr)
{
    OSFreeToHeap(GetDefaultHeap(), ptr);
}

static void* HSD_DefaultMemAlloc(u32 size, u32 align, u32 param)
{
    void* addr;

    if (size == 0) {
        return NULL;
    }
    addr = OSAllocFromHeap(GetDefaultHeap(), size);
    HSD_ASSERT(378, addr);
    return addr;
}

void HSD_GetNextArena(void** lo, void** hi)
{
    if (lo == NULL || hi == NULL) {
        OSReport("missing argument.\n");
        return;
    }

    *lo = iparam_heap_start;
    *hi = iparam_heap_end;
}

static inline void HSD_CreateDefaultHeap(void)
{
    cur_heap = OSCreateHeap(heap_start, heap_end);
    OSSetCurrentHeap(cur_heap);
    mem_info.heap_size = (u8*)heap_end - (u8*)heap_start;
    HSD_ObjAllocSetArenaConfig(mem_info.heap_size, 0);
}

static void HSD_InitHeap(void)
{
    void* arena_lo = OSGetArenaLo();
    void* arena_hi = OSGetArenaHi();
    __mem_cb cb;

    ASSERT(arena_lo <= arena_hi);
    mem_info.physical_mem_size = OSGetPhysicalMemSize();
    mem_info.system_mem_size = mem_info.physical_mem_size - (u32)OSGetArenaHi() +
                               (u32)OSGetArenaLo() - mem_info.xfb_size - mem_info.gx_fifo_size;

    if (iparam_memory_callbacks) {
        return;
    }
    cb.alloc = HSD_DefaultMemAlloc;
    cb.free = HSD_DefaultMemFree;
    cb.check_heap = HSD_DefaultCheckHeap;
    cb.reset_heap = HSD_DefaultResetHeap;
    cb.is_heap_mem = HSD_DefaultIsHeapMem;
    HSD_SetMemCB(&cb, sizeof(cb));

    if (iparam_heap_start != NULL && iparam_heap_end != NULL) {
        heap_start = iparam_heap_start;
        heap_end = iparam_heap_end;
        iparam_heap_start = NULL;
        iparam_heap_end = NULL;
        HSD_CreateDefaultHeap();
    } else {
        arena_lo = (void*)OSRoundUp32B(OSGetArenaLo());
        arena_hi = OSGetArenaHi();

        heap_start = arena_lo;
        if (iparam_mem_size > 0) {
            heap_end = (u8*)arena_lo + iparam_mem_size;
            if (heap_end > arena_hi) {
                heap_end = arena_hi;
            }
            heap_end = (void*)OSRoundDown32B(heap_end);
        } else {
            heap_end = (void*)OSRoundDown32B(arena_hi);
        }
        HSD_CreateDefaultHeap();
        OSSetArenaLo(heap_end);
    }
}

static void* HSD_AllocateFifo(u32 size)
{
    void* fifo = OSAllocFromArenaLo(size, HSD_ARENA_ALIGN);

    if (fifo == NULL) {
        HSD_Panic(__FILE__, 260, "no space remains for gx fifo.\n");
    }
    return fifo;
}

static void HSD_AllocateXFB(s32 framebuffer_num, GXRenderModeObj* rmode)
{
    s32 i;
    u16 fb_width;
    u32 framebuffer_size;

    if (rmode != NULL) {
        fb_width = (rmode->fbWidth + (HSD_XFB_WIDTH_ALIGN - 1)) & ~(HSD_XFB_WIDTH_ALIGN - 1);
        framebuffer_size = fb_width * rmode->xfbHeight * VI_DISPLAY_PIX_SZ;

        mem_info.xfb_size = framebuffer_size * framebuffer_num;
        for (i = 0; i < framebuffer_num; i++) {
            void* framebuffer = OSAllocFromArenaLo(framebuffer_size, HSD_ARENA_ALIGN);

            xfb[i] = framebuffer;
            if (framebuffer == NULL) {
                HSD_Panic(__FILE__, 241, "No memory space remains for XFB.\n");
            }
        }
        for (i = framebuffer_num; i < MAX_FRAMEBUFFERS; i++) {
            xfb[i] = NULL;
        }
    }
}

static inline void HSD_InitVideo(void)
{
    HSD_VIConfig config;
    GXColor clear_color = {0, 0, 0, 0};

    config.rmode = *iparam_render_mode;
    config.black = TRUE;
    config.vf = TRUE;
    config.gamma = GX_GM_1_0;
    config.clear_color = clear_color;
    config.clear_z = GX_MAX_Z24;
    config.color_update = TRUE;
    config.alpha_update = TRUE;
    config.zmode = TRUE;
    HSD_VIInit(&config, xfb[0], xfb[1], xfb[2]);
}

static inline void HSD_InitLights(void)
{
    GXLightObj light;
    s32 j;

    GXInitLightPos(&light, 1.0f, 0.0f, 0.0f);
    GXInitLightDir(&light, 1.0f, 0.0f, 0.0f);
    GXInitLightAttn(&light, 1.0f, 0.0f, 0.0f, 1.0f, 0.0f, 0.0f);
    GXInitLightColor(&light, default_light_color);
    for (j = 0; j < LOBJ_MAX_ACTIVE; j++) {
        GXLoadLightObjImm(&light, HSD_Index2LightID(j));
    }
}

void HSD_InitComponent(void)
{
    void* fifo;

    DVDInit();
    HSD_AllocateXFB(iparam_framebuffer_num, iparam_render_mode);
    fifo = HSD_AllocateFifo(iparam_gx_fifo_size);
    gx_fifo = GXInit(fifo, iparam_gx_fifo_size);
    mem_info.gx_fifo_size = iparam_gx_fifo_size;
    HSD_InitHeap();
    HSD_InitVideo();
    HSD_InitLights();
    HSD_StateInvalidate(HSD_STATE_ALL);
    HSD_IDReset();
    VIWaitForRetrace();
    HSD_ListInit();
    HSD_AObjInitAllocData();
    HSD_FObjInit();
    HSD_IDInit();
    HSD_VecInitAllocData();
    HSD_MtxInitAllocData();
    HSD_RObjInit();
    HSD_RenderStateInitAllocData();
    HSD_ShadowInitAllocData();
    HSD_ZListInitAllocData();
    hsd_initialized = TRUE;
}
