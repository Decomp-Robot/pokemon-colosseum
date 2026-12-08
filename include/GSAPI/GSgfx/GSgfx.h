#ifndef GSAPI_GSGFX_GSGFX_H
#define GSAPI_GSGFX_GSGFX_H

struct GScamera;
struct GStexture;

typedef enum GSgfxRequestMode {
    GS_GFX_REQUEST_QUEUED = 1,
    GS_GFX_REQUEST_IMMEDIATE
} GSgfxRequestMode;

typedef enum GSgfxPixelFormat {
    GS_GFX_RGB8_Z24 = 1,
    GS_GFX_RGBA6_Z24
} GSgfxPixelFormat;

#ifdef __cplusplus
extern "C" {
#endif

unsigned long GSgetElapsedFrames(void);
signed long GSgfxGetFrameRate(void);
void GSgfxSetRequestMode(GSgfxRequestMode mode);
void GSgfxSetPixelFormat(GSgfxPixelFormat format);
void GSgfxGetScissor(unsigned short *left, unsigned short *top,
                     unsigned short *right, unsigned short *bottom);
void GSgfxGetViewport(unsigned short *left, unsigned short *top,
                      unsigned short *right, unsigned short *bottom);
void GSgfxSetScissor(unsigned short left, unsigned short top,
                     unsigned short right, unsigned short bottom);
void GSgfxSetViewport(unsigned short left, unsigned short top,
                      unsigned short right, unsigned short bottom);
struct GScamera *GSgfxGetCamera(void);
void GSgfxSetCamera(struct GScamera *camera);
void GSgfxUpdateCamera(void);
void GSgfxBeginRender(struct GStexture *target, unsigned char prepareScene);
void GSgfxEndRender(void);

#ifdef __cplusplus
}
#endif

#endif
