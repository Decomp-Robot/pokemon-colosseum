#ifndef SYSDOLPHIN_BASELIB_MTX_H
#define SYSDOLPHIN_BASELIB_MTX_H

#include <dolphin/mtx.h>

#include <sysdolphin/baselib/objalloc.h>

u32 HSD_MtxInverseConcat(Mtx inverse, Mtx src, Mtx dst);
void HSD_MtxToEuler(MtxPtr mtx, Quaternion* euler);
void HSD_MtxToScale(MtxPtr mtx, Vec* scale);
void HSD_MtxFree(MtxPtr mtx);
MtxPtr HSD_MtxAlloc(void);
void HSD_MtxInitAllocData(void);
HSD_ObjAllocData* HSD_MtxGetAllocData(void);
void HSD_VecFree(Vec* vec);
Vec* HSD_VecAlloc(void);
void HSD_VecInitAllocData(void);
HSD_ObjAllocData* HSD_VecGetAllocData(void);
void HSD_MtxBlend(MtxPtr src, MtxPtr base, f32 scale, MtxPtr dst);
void HSD_MtxSRT(MtxPtr dst, Vec* scale, Quaternion* quat, Vec* translate, Vec* scale_factor);
void HSD_MtxEulerSRT(MtxPtr dst, Vec* scale, Vec* euler, Vec* translate, Vec* scale_factor);
void HSD_MtxEuler(MtxPtr dst, Vec* euler);
void HSD_MtxGetTranslation(MtxPtr mtx, Vec* translation);
void HSD_MtxNormalize(MtxPtr src, MtxPtr dst, char axis1, char axis2);

#endif
