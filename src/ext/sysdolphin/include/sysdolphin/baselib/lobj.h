#ifndef SYSDOLPHIN_BASELIB_LOBJ_H
#define SYSDOLPHIN_BASELIB_LOBJ_H

#include <dolphin/gx.h>
#include <dolphin/mtx.h>
#include <dolphin/types.h>

#include <sysdolphin/baselib/aobj.h>
#include <sysdolphin/baselib/class.h>
#include <sysdolphin/baselib/cobj.h>
#include <sysdolphin/baselib/debug.h>
#include <sysdolphin/baselib/object.h>
#include <sysdolphin/baselib/wobj.h>

#define LOBJ_MAX_ACTIVE 8

typedef enum _HSD_LObjType {
    HSD_LOBJ_AMBIENT = 0,
    HSD_LOBJ_INFINITE = 1,
    HSD_LOBJ_POINT = 2,
    HSD_LOBJ_SPOT = 3,
} HSD_LObjType;

typedef enum _HSD_LObjFlag {
    HSD_LOBJ_TYPE_MASK = 0x03,
    HSD_LOBJ_DIFFUSE = 0x04,
    HSD_LOBJ_SPECULAR = 0x08,
    HSD_LOBJ_ALPHA = 0x10,
    HSD_LOBJ_LIGHTING_MASK = 0x1C,
    HSD_LOBJ_HIDDEN = 0x20,
    HSD_LOBJ_ATTN = 0x40,
    HSD_LOBJ_HWCOLOR = 0x80,
    HSD_LOBJ_DIRTY = 0x100,
} HSD_LObjFlag;

static const u16 HSD_LIGHTDESC_ATTN_RAW = 0x01;

typedef enum _HSD_LObjAnim {
    HSD_A_LOBJ_COL_R = 9,
    HSD_A_LOBJ_COL_G = 10,
    HSD_A_LOBJ_COL_B = 11,
    HSD_A_LOBJ_HIDDEN = 12,
    HSD_A_LOBJ_ATTN_A0 = 13,
    HSD_A_LOBJ_ATTN_A1 = 14,
    HSD_A_LOBJ_ATTN_A2 = 15,
    HSD_A_LOBJ_ATTN_K0 = 16,
    HSD_A_LOBJ_ATTN_K1 = 17,
    HSD_A_LOBJ_ATTN_K2 = 18,
    HSD_A_LOBJ_SPOT_A0 = 19,
    HSD_A_LOBJ_SPOT_A1 = 20,
    HSD_A_LOBJ_SPOT_A2 = 21,
    HSD_A_LOBJ_COL_A = 22,
} HSD_LObjAnim;

typedef struct _HSD_LObj HSD_LObj;
typedef struct _HSD_LightDesc HSD_LightDesc;
typedef struct _HSD_LightAnim HSD_LightAnim;

typedef struct _HSD_LightPointDesc {
    f32 ref_br;
    f32 ref_dist;
    GXDistAttnFn dist_func;
} HSD_LightPointDesc;

typedef struct _HSD_LightSpotDesc {
    f32 cutoff;
    GXSpotFn spot_func;
    f32 ref_br;
    f32 ref_dist;
    GXDistAttnFn dist_func;
} HSD_LightSpotDesc;

typedef struct _HSD_LightAttn {
    f32 a0;
    f32 a1;
    f32 a2;
    f32 k0;
    f32 k1;
    f32 k2;
} HSD_LightAttn;

struct _HSD_LObj {
    HSD_Obj obj;
    u16 flags;
    u16 priority;
    HSD_LObj* next;
    GXColor color;
    GXColor hw_color;
    HSD_WObj* position;
    HSD_WObj* interest;
    union {
        HSD_LightSpotDesc spot;
        HSD_LightAttn attn;
    } u;
    f32 shininess;
    Vec lvec;
    HSD_AObj* aobj;
    GXLightID id;
    GXLightObj lightobj;
    GXLightID spec_id;
    GXLightObj spec_lightobj;
};

struct _HSD_LightDesc {
    char* class_name;
    HSD_LightDesc* next;
    u16 flags;
    u16 attnflags;
    GXColor color;
    HSD_WObjDesc* position;
    HSD_WObjDesc* interest;
    union {
        HSD_LightPointDesc* point;
        HSD_LightSpotDesc* spot;
        HSD_LightAttn* attn;
    } u;
};

struct _HSD_LightAnim {
    HSD_LightAnim* next;
    HSD_AObjDesc* aobjdesc;
    HSD_WObjAnimDesc* position_anim;
    HSD_WObjAnimDesc* interest_anim;
};

typedef struct _HSD_LObjInfo {
    HSD_ClassInfo parent;
    s32 (*load)(HSD_LObj* lobj, HSD_LightDesc* desc);
    void (*update)(void* obj, s32 cmd, f32* value);
} HSD_LObjInfo;

extern HSD_LObjInfo hsd_LObjInfo;
extern HSD_ClassInfo* hsd_LObjDefaultClass;

static inline u8 HSD_LObjGetPriority(HSD_LObj* lobj)
{
    HSD_ASSERT(355, lobj);
    return lobj->priority;
}

HSD_LObj* HSD_LObjGetActiveByIndex(s32 index);

void HSD_LObjInit(void);
void HSD_LObjAmnesia(HSD_ClassInfo* info);
void HSD_LObjRelease(void* obj);
void HSD_LObjAddAnim(HSD_LObj* lobj, HSD_LightAnim* anim);
HSD_LObj* HSD_LObjLoadDesc(HSD_LightDesc* desc);
s32 HSD_LObjLoad(HSD_LObj* lobj, HSD_LightDesc* desc);
void HSD_LObjUpdate(void* obj, s32 cmd, f32* value);

BOOL HSD_LObjGetInterest(HSD_LObj* lobj, Vec* interest);
void HSD_LObjSetInterest(HSD_LObj* lobj, Vec* interest);
BOOL HSD_LObjGetPosition(HSD_LObj* lobj, Vec* position);
void HSD_LObjSetPosition(HSD_LObj* lobj, Vec* position);
void HSD_LObjSetColor(HSD_LObj* lobj, GXColor color);
GXLightID HSD_Index2LightID(s32 index);
HSD_LObj* HSD_LObjGetCurrentByType(HSD_LObjType type);
void HSD_LObjRemoveCurrent(HSD_LObj* lobj);
void HSD_LObjAddCurrent(HSD_LObj* lobj);
void HSD_LObjSetupInit(HSD_CObj* cobj);
void HSD_LObjSetupSpecularInit(Mtx pmtx);
void HSD_LObjSetup(HSD_LObj* lobj, GXColor* color, f32 shininess);
void HSD_LObjGetLightVector(HSD_LObj* lobj, Vec* dir);
void HSD_LObjReqAnim(HSD_LObj* lobj, f32 frame);
void HSD_LObjInterpretAnim(HSD_LObj* lobj);
void HSD_LObjRemoveAnim(HSD_LObj* lobj);
HSD_LObj* HSD_LObjGetActiveByID(GXLightID id);
u32 HSD_LObjGetNbActive(void);
GXLightID HSD_LObjGetLightMaskSpecular(void);
GXLightID HSD_LObjGetLightMaskAlpha(void);
GXLightID HSD_LObjGetLightMaskAttn(void);
GXLightID HSD_LObjGetLightMaskDiffuse(void);
void HSD_LObjClearFlags(HSD_LObj* lobj, u32 flags);
void HSD_LObjSetFlags(HSD_LObj* lobj, u32 flags);

#endif
