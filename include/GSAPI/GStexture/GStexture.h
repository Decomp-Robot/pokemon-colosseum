#ifndef GSAPI_GSTEXTURE_GSTEXTURE_H
#define GSAPI_GSTEXTURE_GSTEXTURE_H

#include <dolphin/types.h>

typedef struct GStexture GStexture;

typedef enum GStextureFormat {
    GS_TEXTURE_C4,
    GS_TEXTURE_C8,
    GS_TEXTURE_C14X2 = 48,
    GS_TEXTURE_I4 = 64,
    GS_TEXTURE_IA4,
    GS_TEXTURE_I8,
    GS_TEXTURE_IA8,
    GS_TEXTURE_RGB565,
    GS_TEXTURE_RGBA8,
    GS_TEXTURE_RGB5A3 = 144,
    GS_TEXTURE_ALPHA8 = 160,
    GS_TEXTURE_CMPR = 176
} GStextureFormat;

typedef enum GStexturePaletteFormat {
    GS_TEXTURE_PALETTE_NONE,
    GS_TEXTURE_PALETTE_IA8,
    GS_TEXTURE_PALETTE_RGB565,
    GS_TEXTURE_PALETTE_RGB5A3
} GStexturePaletteFormat;

typedef enum GStextureFilter {
    GS_TEXTURE_FILTER_NEAREST = 1,
    GS_TEXTURE_FILTER_LINEAR
} GStextureFilter;

typedef enum GStextureMipFilter {
    GS_TEXTURE_MIP_NONE,
    GS_TEXTURE_MIP_NEAREST,
    GS_TEXTURE_MIP_LINEAR
} GStextureMipFilter;

#ifdef __cplusplus
extern "C" {
#endif

GStexture *GStextureCreate(u16 width, u16 height, GStextureFormat format,
                          GStexturePaletteFormat paletteFormat, u8 maxMipLevel);
void GStextureDestroy(GStexture *texture);
u16 GStextureGetWidth(GStexture *texture);
u16 GStextureGetHeight(GStexture *texture);
void GStextureSetFilter(GStexture *texture, GStextureFilter minFilter,
                        GStextureFilter magFilter, GStextureMipFilter mipFilter);

#ifdef __cplusplus
}
#endif

#endif
