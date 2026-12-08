#include <dolphin/types.h>
#include <dolphin/gx.h>
#include <dolphin/os.h>
#include <dolphin/vi.h>

#include <sysdolphin/baselib/debug.h>
#include <sysdolphin/baselib/state.h>
#include <sysdolphin/baselib/video.h>

#define _p ((HSD_VIDesc*)&RenderMode)

u8 videoCopyBuffer[4 * 640 * 2];

s32 videoFrameCount;
s32 videoRetraceCount;

static inline s32 HSD_VIGetXfbIndex(HSD_VIXfbStatus status)
{
    s32 i;

    for (i = 0; i < 3; i++) {
        if (_p->xfb[i].status == status) {
            return i;
        }
    }

    return -1;
}

void HSD_VIInit(HSD_VIConfig* config, void* xfb1, void* xfb2, void* xfb3)
{
    s32 i;
    s32 idx;
    s32 xfb_count;
    void* xfb_ptr;

    VIInit();

    _p->setting.config = *config;
    _p->setting.dirty = FALSE;

    _p->xfb[0].xfb = xfb1;
    _p->xfb[1].xfb = xfb2;
    _p->xfb[2].xfb = xfb3;

    for (i = 0, xfb_count = 0; i < 3; i++) {
        _p->xfb[i].setting = _p->setting;

        if (_p->xfb[i].xfb != NULL) {
            xfb_count++;
            _p->xfb[i].status = HSD_VI_XFB_READY;
        } else {
            _p->xfb[i].status = HSD_VI_XFB_FREE;
        }
    }

    _p->xfb_count = xfb_count;
    _p->single_buffer = FALSE;
    _p->staged = _p->setting;

    VISetPreRetraceCallback(HSD_VIPreRetraceCallback);
    VISetPostRetraceCallback(HSD_VIPostRetraceCallback);

    _p->pre_retrace_cb = NULL;
    _p->post_retrace_cb = NULL;
    _p->draw_in_flight = FALSE;
    _p->draw_idx = 0;
    GXSetDrawDoneCallback(HSD_VIDrawDoneCallback);
    _p->draw_done_cb = NULL;

    _p->retrace_limit = (VIGetTvFormat() == VI_NTSC) ? 60 : 50;
    _p->saved_frame_count = 0;

    VIConfigure(&_p->setting.config.rmode);
    VISetBlack(_p->setting.config.black);
    VIFlush();

    idx = HSD_VIGetXfbIndex(HSD_VI_XFB_READY);
    xfb_ptr = RenderMode.xfb[idx].xfb;
    HSD_VICopyToXfb(&_p->setting.config, xfb_ptr, HSD_RENDER_PASS_SCALED);
}

void HSD_VISetBlack(BOOL black)
{
    _p->setting.config.black = black;
    _p->setting.dirty = TRUE;
}

void HSD_VISetRenderMode(GXRenderModeObj* rmode)
{
    _p->setting.config.rmode = *rmode;
    _p->setting.dirty = TRUE;
}

s32 HSD_VIFindXfbInUse(void)
{
    BOOL enabled;
    s32 idx;

    enabled = OSDisableInterrupts();

    idx = HSD_VIGetXfbIndex(HSD_VI_XFB_WAITDONE);
    if (idx == -1) {
        idx = HSD_VIGetXfbIndex(HSD_VI_XFB_QUEUED);

        if (idx == -1) {
            idx = HSD_VIGetXfbIndex(HSD_VI_XFB_NEXT);

            if (idx == -1) {
                idx = HSD_VIGetXfbIndex(HSD_VI_XFB_DISPLAYED);
            }
        }
    }

    OSRestoreInterrupts(enabled);

    return idx;
}

static inline void HSD_VIMarkXfbWaitDone(s32 idx)
{
    BOOL enabled;

    enabled = OSDisableInterrupts();

    HSD_ASSERT(608, _p->xfb[idx].status == HSD_VI_XFB_DRAWING);
    _p->xfb[idx].status = HSD_VI_XFB_WAITDONE;
    _p->xfb[idx].setting = _p->setting;
    _p->setting.dirty = FALSE;

    OSRestoreInterrupts(enabled);
}

static inline void HSD_VIQueueXfb(s32 idx)
{
    BOOL enabled;

    enabled = OSDisableInterrupts();

    HSD_ASSERT(740, _p->xfb[idx].status == HSD_VI_XFB_WAITDONE);
    _p->xfb[idx].status = (HSD_VIGetXfbIndex(HSD_VI_XFB_NEXT) != -1) ? HSD_VI_XFB_QUEUED : HSD_VI_XFB_NEXT;

    OSRestoreInterrupts(enabled);
}

void HSD_VIEndDraw(void)
{
    BOOL enabled;
    s32 idx;

    if (_p->xfb_count < 2) {
        return;
    }

    enabled = OSDisableInterrupts();

    idx = HSD_VIGetXfbIndex(HSD_VI_XFB_DRAWING);
    HSD_ASSERT(781, idx != -1);

    HSD_VIMarkXfbWaitDone(idx);
    HSD_VIQueueXfb(idx);

    OSRestoreInterrupts(enabled);
}

static inline s32 HSD_VIClaimXfb(void)
{
    BOOL enabled;
    s32 idx;

    idx = -1;

    if (_p->xfb_count >= 2) {
        enabled = OSDisableInterrupts();

        idx = HSD_VIGetXfbIndex(HSD_VI_XFB_DRAWING);

        if (idx == -1) {
            idx = HSD_VIGetXfbIndex(HSD_VI_XFB_READY);

            if (idx != -1) {
                _p->xfb[idx].status = HSD_VI_XFB_DRAWING;
            }
        }

        OSRestoreInterrupts(enabled);
    }

    return idx;
}

static inline s32 HSD_VIWaitForXfb(void)
{
    s32 idx;

    idx = -1;

    if (_p->xfb_count >= 2) {
        while ((idx = HSD_VIClaimXfb()) == -1) {
            VIWaitForRetrace();
        }
    }

    return idx;
}

void HSD_VIDraw(HSD_RenderPass pass)
{
    s32 idx;
    void* xfb;

    if (_p->xfb_count < 2) {
        return;
    }

    idx = HSD_VIWaitForXfb();

    xfb = RenderMode.xfb[idx].xfb;
    HSD_VICopyToXfb(&_p->setting.config, xfb, pass);

    while (HSD_VIIsDrawInFlight()) {
        GXWaitDrawDone();
    }

    _p->draw_in_flight = TRUE;
    _p->draw_idx = idx;
    GXDrawDone();
}

void HSD_VICopyToXfb(HSD_VIConfig* config, void* xfb, HSD_RenderPass pass)
{
    GXRenderModeObj* rmode = &config->rmode;
    u16 pitch;
    u16 height;
    u32 yScale;

    GXSetCopyFilter(rmode->aa, rmode->sample_pattern, config->vf, rmode->vfilter);
    GXSetDispCopyGamma(config->gamma);
    HSD_GXSetColorUpdate(config->color_update);
    HSD_GXSetAlphaUpdate(config->alpha_update);
    HSD_GXSetZMode(config->zmode, GX_LEQUAL, GX_TRUE);
    GXSetCopyClear(config->clear_color, config->clear_z);

    switch (pass) {
    case HSD_RENDER_PASS_SCALED: {
        u32 diff;
        u32 stride;
        u32 count;
        u32* dst;
        const u32 black_luma = 16;
        const u32 neutral_chroma = 128;
        const u32 xfb_black = (black_luma << 24) | (neutral_chroma << 16) |
                              (black_luma << 8) | neutral_chroma;

        GXSetCopyClamp((GXFBClamp) (GX_CLAMP_TOP | GX_CLAMP_BOTTOM));
        GXSetDispCopySrc(0, 0, rmode->fbWidth, rmode->efbHeight);

        yScale = GXSetDispCopyYScale(GXGetYScaleFactor(rmode->efbHeight,
                                                      rmode->xfbHeight));
        GXSetDispCopyDst(rmode->fbWidth, yScale);
        GXCopyDisp(xfb, GX_TRUE);

        diff = rmode->xfbHeight - yScale;
        if (diff) {
            pitch = (rmode->fbWidth + 15) & ~0xF;
            stride = pitch * 2;
            dst = (u32*) ((u8*) xfb + stride * yScale);
            count = diff * stride >> 2;

            while (count--) {
                *dst++ = xfb_black;
            }
        }
        break;
    }
    case HSD_RENDER_PASS_DIRECT:
        GXSetDispCopySrc(0, 0, rmode->fbWidth, rmode->efbHeight - 4);
        GXSetDispCopyDst(rmode->fbWidth, GXSetDispCopyYScale(1.0f));
        GXSetCopyClamp(GX_CLAMP_TOP);
        height = rmode->efbHeight - 4;
        GXSetDispCopySrc(0, 0, rmode->fbWidth, height);
        GXCopyDisp(xfb, GX_TRUE);
        GXPixModeSync();
        return;
    case HSD_RENDER_PASS_PROJECTION_SCALED:
        GXSetDispCopySrc(0, 0, rmode->fbWidth, rmode->efbHeight - 4);
        GXSetDispCopyDst(rmode->fbWidth, GXSetDispCopyYScale(1.0f));
        GXSetCopyClamp(GX_CLAMP_BOTTOM);
        height = rmode->efbHeight - 4;
        GXSetDispCopySrc(0, 4, rmode->fbWidth, height);
        pitch = (rmode->fbWidth + 15) & ~0xF;
        GXCopyDisp((u8*) xfb + pitch * height * 2, GX_TRUE);
        GXSetDispCopySrc(0, 0, rmode->fbWidth, 4);
        GXSetCopyClamp((GXFBClamp) (GX_CLAMP_TOP | GX_CLAMP_BOTTOM));
        GXCopyDisp(videoCopyBuffer, GX_TRUE);
        break;
    default:
        HSD_ERR(537, "unexpected type of render pass.\n");
        break;
    }

    GXPixModeSync();
}

BOOL HSD_VIIsDrawInFlight(void)
{
    return _p->draw_in_flight;
}

void HSD_VIDrawDoneCallback(void)
{
    _p->draw_in_flight = FALSE;

    if (_p->draw_done_cb != NULL) {
        _p->draw_done_cb(_p->draw_idx);
    }
}

void HSD_VIPostRetraceCallback(u32 retraceCount)
{
    s32 idx;
    s32 found;

    idx = HSD_VIGetXfbIndex(HSD_VI_XFB_NEXT);

    if (idx != -1) {
        found = HSD_VIGetXfbIndex(HSD_VI_XFB_DISPLAYED);

        if (found != -1) {
            _p->xfb[found].status = HSD_VI_XFB_READY;
        }

        _p->xfb[idx].status = HSD_VI_XFB_DISPLAYED;

        found = HSD_VIGetXfbIndex(HSD_VI_XFB_QUEUED);

        if (found != -1) {
            _p->xfb[found].status = HSD_VI_XFB_NEXT;
        }
    } else {
        found = HSD_VIGetXfbIndex(HSD_VI_XFB_PENDING);

        if (found != -1) {
            HSD_VICopyToXfb(&_p->staged.config, _p->xfb[found].xfb, HSD_RENDER_PASS_SCALED);
            _p->xfb[found].status = HSD_VI_XFB_DISPLAYED;
            _p->single_buffer = FALSE;
        }
    }

    if (_p->post_retrace_cb != NULL) {
        _p->post_retrace_cb(retraceCount);
    }
}

void HSD_VIPreRetraceCallback(u32 retraceCount)
{
    BOOL flush;
    BOOL frame_inc;
    s32 idx;

    flush = FALSE;
    frame_inc = FALSE;

    idx = HSD_VIGetXfbIndex(HSD_VI_XFB_NEXT);

    if (idx != -1) {
        VISetNextFrameBuffer(_p->xfb[idx].xfb);

        if (_p->xfb[idx].setting.dirty) {
            VIConfigure(&_p->xfb[idx].setting.config.rmode);
            VISetBlack(_p->xfb[idx].setting.config.black);
        }

        flush = TRUE;
        frame_inc = TRUE;
    } else if (_p->xfb_count == 1 && _p->single_buffer == TRUE) {
        idx = HSD_VIGetXfbIndex(HSD_VI_XFB_DISPLAYED);

        if (idx == -1) {
            idx = HSD_VIGetXfbIndex(HSD_VI_XFB_READY);
            HSD_ASSERT(252, idx != -1);
            VISetNextFrameBuffer(_p->xfb[idx].xfb);
            flush = TRUE;
        }

        _p->xfb[idx].status = HSD_VI_XFB_PENDING;

        if (_p->staged.dirty) {
            VIConfigure(&_p->staged.config.rmode);
            VISetBlack(_p->staged.config.black);
            flush = TRUE;
        }

        frame_inc = TRUE;
    }

    if (flush) {
        VIFlush();
    }

    if (frame_inc) {
        videoFrameCount++;
    }

    if (++videoRetraceCount >= _p->retrace_limit) {
        _p->saved_frame_count = videoFrameCount;
        videoRetraceCount = videoFrameCount = 0;
    }

    if (_p->pre_retrace_cb != NULL) {
        _p->pre_retrace_cb(retraceCount);
    }
}

HSD_VIDrawDoneFunc HSD_VISetDrawDoneUserCallback(HSD_VIDrawDoneFunc cb)
{
    HSD_VIDrawDoneFunc old;
    BOOL enabled;

    old = _p->draw_done_cb;

    enabled = OSDisableInterrupts();
    _p->draw_done_cb = cb;
    OSRestoreInterrupts(enabled);

    return old;
}

VIRetraceCallback HSD_VISetPostRetraceUserCallback(VIRetraceCallback cb)
{
    VIRetraceCallback old;
    BOOL enabled;

    old = _p->post_retrace_cb;

    enabled = OSDisableInterrupts();
    _p->post_retrace_cb = cb;
    OSRestoreInterrupts(enabled);

    return old;
}

HSD_VIDesc RenderMode;
