#ifndef SYSDOLPHIN_BASELIB_STATE_H
#define SYSDOLPHIN_BASELIB_STATE_H

#include <dolphin/types.h>
#include <dolphin/gx/GXEnum.h>

typedef enum _HSD_RenderPass {
    HSD_RENDER_PASS_SCALED,
    HSD_RENDER_PASS_DIRECT,
    HSD_RENDER_PASS_PROJECTION_SCALED,
    HSD_RENDER_PASS_NORMAL
} HSD_RenderPass;

void HSD_RenderStateClear(void);
void HSD_RenderStateUpdate(void);
void HSD_RenderStateFlush(void);
void HSD_StateInvalidate(u32 mask);
HSD_RenderPass HSD_RenderPassGet(void);

void HSD_GXSetAlphaUpdate(BOOL update_enable);
void HSD_GXSetColorUpdate(BOOL update_enable);
void HSD_GXSetZMode(BOOL compare_enable, GXCompare func, BOOL update_enable);

#endif
