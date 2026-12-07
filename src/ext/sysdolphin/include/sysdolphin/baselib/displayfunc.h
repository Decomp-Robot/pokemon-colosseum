#ifndef SYSDOLPHIN_BASELIB_DISPLAYFUNC_H
#define SYSDOLPHIN_BASELIB_DISPLAYFUNC_H

#include <dolphin/mtx.h>
#include <dolphin/types.h>
#include <sysdolphin/baselib/jobj.h>

void _HSD_DispForgetMemory(void* lo, void* hi);
void HSD_ZListInitAllocData(void);
void HSD_EraseRect(f32 top, f32 bottom, f32 left, f32 right, f32 z,
                   int enable_color, int enable_alpha, int enable_depth);
void HSD_SetEraseColor(u8 r, u8 g, u8 b, u8 a);
void HSD_JObjSetSPtclCallback(void (*callback)(s32, s32, s32, HSD_JObj*));
void HSD_JObjDisp(HSD_JObj* jobj, Mtx vmtx, HSD_TrspMask trsp_mask, u32 rendermode);
void HSD_JObjDispSub(HSD_JObj* jobj, Mtx vmtx, Mtx pmtx,
                     HSD_TrspMask trsp_mask, u32 rendermode);
void HSD_JObjDispDObj(HSD_JObj* jobj, Mtx vmtx, HSD_TrspMask trsp_mask,
                      u32 rendermode);
void HSD_JObjMakePositionMtx(HSD_JObj* jobj, Mtx vmtx, Mtx pmtx);
MtxPtr _HSD_mkEnvelopeModelNodeMtx(HSD_JObj* jobj, Mtx mtx);

#endif
