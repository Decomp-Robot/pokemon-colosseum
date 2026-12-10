#ifndef SYSDOLPHIN_BASELIB_MTX_H
#define SYSDOLPHIN_BASELIB_MTX_H

#include <dolphin/mtx.h>

u32 HSD_MtxInverseConcat(Mtx inverse, Mtx src, Mtx dst);
void HSD_MtxToEuler(MtxPtr mtx, Quaternion* euler);
void HSD_MtxToScale(MtxPtr mtx, Vec* scale);
void HSD_MtxFree(MtxPtr mtx);
MtxPtr HSD_MtxAlloc(void);

#endif
