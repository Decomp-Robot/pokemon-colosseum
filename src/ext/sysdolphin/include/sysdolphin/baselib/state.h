#ifndef SYSDOLPHIN_BASELIB_STATE_H
#define SYSDOLPHIN_BASELIB_STATE_H

#include <dolphin/types.h>
#include <dolphin/gx/GXEnum.h>
#include <sysdolphin/baselib/objalloc.h>

typedef enum _HSD_RenderPass {
    HSD_RENDER_PASS_SCALED,
    HSD_RENDER_PASS_DIRECT,
    HSD_RENDER_PASS_PROJECTION_SCALED,
    HSD_RENDER_PASS_NORMAL
} HSD_RenderPass;

typedef enum _HSD_StateMask {
    HSD_STATE_NONE = 0,
    HSD_STATE_PRIMITIVE = 1,
    HSD_STATE_VTX_ATTR = 2,
    HSD_STATE_COLOR_CHANNEL = 4,
    HSD_STATE_TEV_STAGE = 8,
    HSD_STATE_TEV_REGISTER = 16,
    HSD_STATE_TEX_COORD_GEN = 32,
    HSD_STATE_RENDER_MODE = 64,
    HSD_STATE_ALL = -1
} HSD_StateMask;

void HSD_RenderStateInitAllocData(void);
HSD_ObjAllocData* HSD_RenderGetAllocData(void);
HSD_ObjAllocData* HSD_ChanGetAllocData(void);
HSD_ObjAllocData* HSD_TevRegGetAllocData(void);

void HSD_RenderStateClear(void);
void HSD_RenderStateUpdate(void);
void HSD_RenderStateFlush(void);
void HSD_StateInvalidate(u32 mask);
HSD_RenderPass HSD_RenderPassGet(void);

void HSD_GXSetAlphaUpdate(BOOL update_enable);
void HSD_GXSetColorUpdate(BOOL update_enable);
void HSD_GXSetZMode(BOOL compare_enable, GXCompare func, BOOL update_enable);
void HSD_GXSetCullMode(GXCullMode mode);

#endif
