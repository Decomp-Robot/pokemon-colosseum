#ifndef SYSDOLPHIN_BASELIB_VIDEO_H
#define SYSDOLPHIN_BASELIB_VIDEO_H

#include <dolphin/types.h>
#include <dolphin/gx/GXStruct.h>
#include <dolphin/vi/vitypes.h>

#include <sysdolphin/baselib/state.h>

typedef enum _HSD_VIXfbStatus {
    HSD_VI_XFB_FREE,
    HSD_VI_XFB_UNK1,
    HSD_VI_XFB_READY,
    HSD_VI_XFB_DRAWING,
    HSD_VI_XFB_WAITDONE,
    HSD_VI_XFB_QUEUED,
    HSD_VI_XFB_NEXT,
    HSD_VI_XFB_DISPLAYED,
    HSD_VI_XFB_PENDING
} HSD_VIXfbStatus;

typedef void (*HSD_VIDrawDoneFunc)(s32 drawIdx);

typedef struct _HSD_VIConfig {
    GXRenderModeObj rmode;
    u32 black;
    GXBool vf;
    GXGamma gamma;
    GXColor clear_color;
    u32 clear_z;
    GXBool color_update;
    GXBool alpha_update;
    GXBool zmode;
} HSD_VIConfig;

typedef struct _HSD_VIXfbSetting {
    HSD_VIConfig config;
    GXBool dirty;
} HSD_VIXfbSetting;

typedef struct _HSD_VIXfb {
    void* xfb;
    HSD_VIXfbStatus status;
    HSD_VIXfbSetting setting;
} HSD_VIXfb;

typedef struct _HSD_VIDesc {
    HSD_VIXfbSetting setting;
    HSD_VIXfb xfb[3];
    BOOL single_buffer;
    HSD_VIXfbSetting staged;
    s32 xfb_count;
    VIRetraceCallback pre_retrace_cb;
    VIRetraceCallback post_retrace_cb;
    BOOL draw_in_flight;
    s32 draw_idx;
    HSD_VIDrawDoneFunc draw_done_cb;
    s32 retrace_limit;
    s32 saved_frame_count;
    u32 reserved;
} HSD_VIDesc;

extern HSD_VIDesc RenderMode;

void HSD_VIInit(HSD_VIConfig* config, void* xfb1, void* xfb2, void* xfb3);
void HSD_VISetBlack(BOOL black);
void HSD_VISetRenderMode(GXRenderModeObj* rmode);
s32 HSD_VIFindXfbInUse(void);
void HSD_VIEndDraw(void);
void HSD_VIDraw(HSD_RenderPass pass);
void HSD_VICopyToXfb(HSD_VIConfig* config, void* xfb, HSD_RenderPass pass);
BOOL HSD_VIIsDrawInFlight(void);
void HSD_VIDrawDoneCallback(void);
void HSD_VIPostRetraceCallback(u32 retraceCount);
void HSD_VIPreRetraceCallback(u32 retraceCount);
HSD_VIDrawDoneFunc HSD_VISetDrawDoneUserCallback(HSD_VIDrawDoneFunc cb);
VIRetraceCallback HSD_VISetPostRetraceUserCallback(VIRetraceCallback cb);

#endif
