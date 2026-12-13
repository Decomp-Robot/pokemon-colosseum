#ifndef SYSDOLPHIN_BASELIB_UTIL_H
#define SYSDOLPHIN_BASELIB_UTIL_H

#include <dolphin/gx.h>
#include <dolphin/mtx.h>
#include <dolphin/types.h>

extern Mtx HSD_identityMtx;

int HSD_GetNbBits(u32 value);
GXPosNrmMtx HSD_Index2PosNrmMtx(s32 index);
void HSD_MulColor(GXColor* a, GXColor* b, GXColor* out);

#endif
