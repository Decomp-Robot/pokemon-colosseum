#ifndef SYSDOLPHIN_BASELIB_TEXP_H
#define SYSDOLPHIN_BASELIB_TEXP_H

#include <dolphin/gx/GXEnum.h>
#include <dolphin/gx/GXStruct.h>
#include <dolphin/types.h>
#include <sysdolphin/baselib/tev.h>

typedef struct _HSD_TExp HSD_TExp;
typedef struct _HSD_TObj HSD_TObj;

typedef struct _HSD_TExpTevDesc {
    HSD_TevDesc desc;
    HSD_TObj* tobj;
} HSD_TExpTevDesc;

typedef enum _HSD_TExpType {
    HSD_TEXP_TYPE_ZERO,
    HSD_TEXP_TYPE_TEV,
    HSD_TEXP_TYPE_TEX,
    HSD_TEXP_TYPE_RAS,
    HSD_TEXP_TYPE_CNST,
    HSD_TEXP_TYPE_IMM,
    HSD_TEXP_TYPE_KONST,
    HSD_TEXP_TYPE_ALL
} HSD_TExpType;

typedef enum _HSD_TEInput {
    HSD_TE_RGB = 1,
    HSD_TE_A = 5,
    HSD_TE_X = 6,
    HSD_TE_0 = 7,
    HSD_TE_1 = 8,
    HSD_TE_UNDEF = 255
} HSD_TEInput;

typedef enum _HSD_TEType {
    HSD_TE_U8,
    HSD_TE_U16,
    HSD_TE_U32,
    HSD_TE_F32,
    HSD_TE_F64
} HSD_TEType;

#define HSD_TEXP_TEX ((HSD_TExp*)-1)
#define HSD_TEXP_RAS ((HSD_TExp*)-2)

HSD_TExp* HSD_TExpNew(HSD_TExp** list);
HSD_TExp* HSD_TExpFindTexID(void* value, HSD_TEInput input, HSD_TEType type, HSD_TExp** list);
void HSD_TExpSetTexID(HSD_TExp* texp, HSD_TObj* tobj, GXChannelID channel);
void HSD_TExpSetColor(HSD_TExp* texp, GXTevOp op, GXTevBias bias, GXTevScale scale,
                      GXBool clamp);
void HSD_TExpSetAlpha(HSD_TExp* texp, GXTevOp op, GXTevBias bias, GXTevScale scale,
                      GXBool clamp);
void HSD_TExpSetRasStages(HSD_TExp* texp, HSD_TEInput a_sel, HSD_TExp* a_exp, HSD_TEInput b_sel,
                          HSD_TExp* b_exp, HSD_TEInput c_sel, HSD_TExp* c_exp,
                          HSD_TEInput d_sel, HSD_TExp* d_exp);
void HSD_TExpSetTevStages(HSD_TExp* texp, HSD_TEInput a_sel, HSD_TExp* a_exp, HSD_TEInput b_sel,
                          HSD_TExp* b_exp, HSD_TEInput c_sel, HSD_TExp* c_exp,
                          HSD_TEInput d_sel, HSD_TExp* d_exp);
HSD_TExpType HSD_TExpGetType(HSD_TExp* texp);
HSD_TExp* HSD_TExpFreeList(HSD_TExp* texp, HSD_TExpType type, s32 all);
void HSD_TExpUpdate(HSD_TObj* tobj);
void HSD_TExpClearCurrent(void);

void HSD_TevDescFree(HSD_TExpTevDesc* tevdesc);
s32 HSD_TevDescBuild(HSD_TExp* root, HSD_TExpTevDesc** tevdesc, HSD_TExp** list);
void HSD_TevDescSetTExp(HSD_TExpTevDesc* tevdesc, HSD_TExp* texp);
void HSD_TevSetColors(GXColor* diffuse, GXColor* specular, GXColor* ambient, f32 alpha);
void HSD_TevSetFloat(f32 value);

#endif
