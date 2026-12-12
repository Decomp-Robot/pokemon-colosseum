#include <dolphin/gx.h>
#include <dolphin/types.h>

#include <sysdolphin/baselib/pobj.h>
#include <sysdolphin/baselib/state.h>
#include <sysdolphin/baselib/state_internal.h>
#include <sysdolphin/baselib/tev.h>

typedef struct _HSD_StateInvalidateEntry {
    HSD_StateMask mask;
    void (*func)(void);
} HSD_StateInvalidateEntry;

static const s32 HSD_STATE_CACHE_INVALID = -1;

static u8 gxLineWidthCache;
static u8 gxPointSizeCache;
static GXCullMode gxCullModeCache;
GXBlendMode gxBlendModeCache;
GXBlendFactor gxBlendSrcFactorCache;
GXBlendFactor gxBlendDstFactorCache;
GXLogicOp gxBlendLogicOpCache;
GXBool gxZEnableCache;
GXCompare gxZFuncCache;
GXBool gxZUpdateCache;
GXCompare gxAlphaComp0Cache;
u8 gxAlphaRef0Cache;
GXAlphaOp gxAlphaOpCache;
GXCompare gxAlphaComp1Cache;
u8 gxAlphaRef1Cache;
GXBool gxColorUpdateCache;
GXBool gxAlphaUpdateCache;
GXBool gxDstAlphaEnableCache;
u8 gxDstAlphaCache;
GXBool gxZCompLocCache;
GXBool gxDitherCache;

static void HSD_StateResetPE(void);
static void HSD_StateResetVtxDesc(void);
static void HSD_StateResetPrimitive(void);

void HSD_StateInvalidate(u32 mask)
{
    static HSD_StateInvalidateEntry hsdStateInvalidateTable[] = {
        { HSD_STATE_PRIMITIVE, HSD_StateResetPrimitive },
        { HSD_STATE_VTX_ATTR, HSD_StateResetVtxDesc },
        { HSD_STATE_COLOR_CHANNEL, HSD_StateInvalidateColorChannel },
        { HSD_STATE_TEV_STAGE, HSD_StateInvalidateTevStage },
        { HSD_STATE_TEV_REGISTER, HSD_StateInvalidateTevRegister },
        { HSD_STATE_TEX_COORD_GEN, HSD_StateInvalidateTexCoordGen },
        { HSD_STATE_RENDER_MODE, HSD_StateResetPE },
        { HSD_STATE_NONE, NULL }
    };
    s32 i;

    for (i = 0; hsdStateInvalidateTable[i].mask != HSD_STATE_NONE; i++) {
        if ((mask & hsdStateInvalidateTable[i].mask) != 0) {
            hsdStateInvalidateTable[i].func();
        }
    }
}

static void HSD_StateResetPE(void)
{
    gxBlendModeCache = HSD_STATE_CACHE_INVALID;
    gxBlendSrcFactorCache = HSD_STATE_CACHE_INVALID;
    gxBlendDstFactorCache = HSD_STATE_CACHE_INVALID;
    gxBlendLogicOpCache = HSD_STATE_CACHE_INVALID;
    gxZEnableCache = HSD_STATE_CACHE_INVALID;
    gxZFuncCache = HSD_STATE_CACHE_INVALID;
    gxZUpdateCache = HSD_STATE_CACHE_INVALID;
    gxAlphaComp0Cache = HSD_STATE_CACHE_INVALID;
    gxAlphaRef0Cache = 0;
    gxAlphaOpCache = HSD_STATE_CACHE_INVALID;
    gxAlphaComp1Cache = HSD_STATE_CACHE_INVALID;
    gxAlphaRef1Cache = 0;
    gxColorUpdateCache = HSD_STATE_CACHE_INVALID;
    gxAlphaUpdateCache = HSD_STATE_CACHE_INVALID;
    gxDstAlphaEnableCache = HSD_STATE_CACHE_INVALID;
    gxDstAlphaCache = 0;
    gxZCompLocCache = HSD_STATE_CACHE_INVALID;
    gxDitherCache = HSD_STATE_CACHE_INVALID;
}

static void HSD_StateResetVtxDesc(void)
{
    HSD_ClearVtxDesc();
}

static void HSD_StateResetPrimitive(void)
{
    gxLineWidthCache = 0;
    gxPointSizeCache = 0;
    gxCullModeCache = HSD_STATE_CACHE_INVALID;
    gxLineWidthCache = HSD_STATE_CACHE_INVALID;
}

void HSD_GXSetAlphaUpdate(BOOL update_enable)
{
    GXBool enable = update_enable != FALSE;

    if (gxAlphaUpdateCache != enable) {
        GXSetAlphaUpdate(enable);
        gxAlphaUpdateCache = enable;
    }
}

void HSD_GXSetColorUpdate(BOOL update_enable)
{
    GXBool enable = update_enable != FALSE;

    if (gxColorUpdateCache != enable) {
        GXSetColorUpdate(enable);
        gxColorUpdateCache = enable;
    }
}

void HSD_GXSetZMode(BOOL compare_enable, GXCompare func, BOOL update_enable)
{
    GXBool enable = compare_enable ? GX_TRUE : GX_FALSE;
    GXBool update = update_enable ? GX_TRUE : GX_FALSE;

    if (gxZEnableCache != enable || gxZFuncCache != func ||
        gxZUpdateCache != update) {
        GXSetZMode(enable, func, update);
        gxZEnableCache = enable;
        gxZFuncCache = func;
        gxZUpdateCache = update;
    }
}

void HSD_GXSetCullMode(GXCullMode mode)
{
    if (gxCullModeCache != mode) {
        GXSetCullMode(mode);
        gxCullModeCache = mode;
    }
}
