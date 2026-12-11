#ifndef SYSDOLPHIN_BASELIB_INITIALIZE_H
#define SYSDOLPHIN_BASELIB_INITIALIZE_H

#include <dolphin/types.h>
#include <dolphin/gx/GXEnum.h>
#include <sysdolphin/baselib/state.h>

typedef enum _HSD_InitParameter {
    HSD_INIT_GX_FIFO_SIZE,
    HSD_INIT_FRAMEBUFFER_NUM,
    HSD_INIT_HEAP_MAX_NUM,
    HSD_INIT_AUDIO_HEAP_SIZE,
    HSD_INIT_RENDER_MODE,
    HSD_INIT_MEM_SIZE,
    HSD_INIT_HEAP_RANGE,
    HSD_INIT_MEMORY_CALLBACKS
} HSD_InitParameter;

typedef enum _HSD_CacheInvalidateFlags {
    HSD_INVALIDATE_VTX_CACHE = 1,
    HSD_INVALIDATE_TEX_CACHE = 2
} HSD_CacheInvalidateFlags;

BOOL HSD_SetInitParameter(HSD_InitParameter param, ...);
void HSD_SetPixelFmt(GXPixelFmt pix_fmt, GXZFmt16 z_fmt);
void HSD_InvalidateCache(u32 flags);
void HSD_CheckRenderPassNormal(void);
void HSD_StartRender(HSD_RenderPass pass);
void HSD_ObjDumpStat(void);
void HSD_GetNextArena(void** lo, void** hi);
void HSD_InitComponent(void);

#endif
