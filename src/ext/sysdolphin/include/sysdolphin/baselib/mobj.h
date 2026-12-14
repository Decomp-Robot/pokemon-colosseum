#ifndef SYSDOLPHIN_BASELIB_MOBJ_H
#define SYSDOLPHIN_BASELIB_MOBJ_H

#include <dolphin/gx/GXStruct.h>
#include <dolphin/types.h>

#include <sysdolphin/baselib/aobj.h>
#include <sysdolphin/baselib/class.h>
#include <sysdolphin/baselib/object.h>
#include <sysdolphin/baselib/texp.h>
#include <sysdolphin/baselib/tobj.h>

typedef struct _HSD_MObj HSD_MObj;
typedef struct _HSD_MObjDesc HSD_MObjDesc;
typedef struct _HSD_MObjAnimDesc HSD_MObjAnimDesc;
typedef struct _HSD_MObjInfo HSD_MObjInfo;
typedef struct _HSD_Mat HSD_Mat;
typedef struct _HSD_MatDesc HSD_MatDesc;
typedef struct _HSD_PEDesc HSD_PEDesc;

typedef struct _HSD_Mat {
    GXColor diffuse;
    GXColor specular;
    GXColor ambient;
    f32 alpha;
    f32 tev_float;
} HSD_Mat;

struct _HSD_MatDesc {
    GXColor diffuse;
    GXColor specular;
    GXColor ambient;
    f32 alpha;
    f32 tev_float;
};

typedef struct _HSD_MObj {
    HSD_Class parent;
    u32 rendermode;
    HSD_TObj* tobj;
    HSD_Mat* mat;
    HSD_PEDesc* pe;
    HSD_AObj* aobj;
    HSD_TExpTevDesc* tevdesc;
    HSD_TExp* texp;
} HSD_MObj;

typedef enum _HSD_MObjBlend {
    HSD_MOBJ_BLEND_NONE = 0,
    HSD_MOBJ_BLEND_TRANSLUCENT = 0x40000000,
    HSD_MOBJ_BLEND_TEXEDGE = 0x60000000
} HSD_MObjBlend;

static const u32 HSD_MOBJ_BLEND_MASK = 0x60000000;

typedef enum _HSD_MObjTexBlend {
    HSD_MOBJ_TEXBLEND_NONE = 0,
    HSD_MOBJ_TEXBLEND_MODE1 = 0x2000,
    HSD_MOBJ_TEXBLEND_TRANSLUCENT = 0x4000,
    HSD_MOBJ_TEXBLEND_MODE3 = 0x6000
} HSD_MObjTexBlend;

static const u32 HSD_MOBJ_TEXBLEND_MASK = 0x6000;
static const u32 HSD_MOBJ_TEXBLEND_SHIFT = 13;

typedef enum _HSD_MObjDiffuse {
    HSD_MOBJ_DIFFUSE_NONE,
    HSD_MOBJ_DIFFUSE_COLOR,
    HSD_MOBJ_DIFFUSE_TEXTURE,
    HSD_MOBJ_DIFFUSE_COLOR_TEXTURE
} HSD_MObjDiffuse;

typedef enum _HSD_MObjRenderFlags {
    HSD_MOBJ_RENDER_TOBJ_LIST = 0x04000000,
    HSD_MOBJ_RENDER_CURRENT_TOBJ = 0x00001000,
    HSD_MOBJ_RENDER_TEV_FLOAT = 0x00000008,
    HSD_MOBJ_RENDER_ANIM_FRAME = 0x00000004
} HSD_MObjRenderFlags;

typedef struct _HSD_MObjInfo {
    HSD_ClassInfo info;
    void (*setup)(HSD_MObj* mobj, u32 flags);
    s32 (*load)(HSD_MObj* mobj, HSD_MObjDesc* desc);
    HSD_TExp* (*make_texp)(HSD_MObj* mobj, HSD_TObj* textures, HSD_TExp** texp);
    void (*submit_texp)(HSD_MObj* mobj, HSD_TObj* textures, u32 flags);
    HSD_AObjUpdateCallback anim;
    void (*unset)(HSD_MObj* mobj, u32 flags);
} HSD_MObjInfo;

typedef enum _HSD_PEFlags {
    HSD_PE_COLOR_UPDATE = 0x01,
    HSD_PE_ALPHA_UPDATE = 0x02,
    HSD_PE_DST_ALPHA_ENABLE = 0x04,
    HSD_PE_Z_COMPARE_BEFORE_TEX = 0x08,
    HSD_PE_Z_TEST_ENABLE = 0x10,
    HSD_PE_Z_WRITE_ENABLE = 0x20,
    HSD_PE_DITHER = 0x40
} HSD_PEFlags;

struct _HSD_PEDesc {
    u8 flags;
    u8 ref0;
    u8 ref1;
    u8 dstAlpha;
    u8 blendMode;
    u8 srcFactor;
    u8 dstFactor;
    u8 logicOp;
    u8 zComp;
    u8 alphaComp0;
    u8 alphaOp;
    u8 alphaComp1;
};

struct _HSD_MObjDesc {
    char* class_name;
    u32 rendermode;
    HSD_TObjDesc* tobj_desc;
    HSD_MatDesc* mat_desc;
    void* reserved;
    HSD_PEDesc* pe_desc;
};

struct _HSD_MObjAnimDesc {
    HSD_MObjAnimDesc* next;
    HSD_AObjDesc* aobj_desc;
    HSD_TObjAnimDesc* tobj_anim;
};

typedef enum _HSD_MObjTrack {
    HSD_MOBJ_TRACK_NONE,
    HSD_MOBJ_TRACK_DIFFUSE_R,
    HSD_MOBJ_TRACK_DIFFUSE_G,
    HSD_MOBJ_TRACK_DIFFUSE_B,
    HSD_MOBJ_TRACK_SPECULAR_R,
    HSD_MOBJ_TRACK_SPECULAR_G,
    HSD_MOBJ_TRACK_SPECULAR_B,
    HSD_MOBJ_TRACK_AMBIENT_R,
    HSD_MOBJ_TRACK_AMBIENT_G,
    HSD_MOBJ_TRACK_AMBIENT_B,
    HSD_MOBJ_TRACK_ALPHA,
    HSD_MOBJ_TRACK_PE_REF0,
    HSD_MOBJ_TRACK_PE_REF1,
    HSD_MOBJ_TRACK_PE_DST_ALPHA
} HSD_MObjTrack;

void HSD_MObjInit(void);
void HSD_MObjRelease(HSD_MObj* mobj);
void HSD_MObjReset(HSD_ClassInfo* class_info);
void HSD_MObjSetup(HSD_MObj* mobj, u32 flags);
s32 HSD_MObjLoad(HSD_MObj* mobj, HSD_MObjDesc* desc);
HSD_TExp* HSD_MObjMakeTExp(HSD_MObj* mobj, HSD_TObj* tobj, HSD_TExp** texp);
void HSD_MObjSubmitTExp(HSD_MObj* mobj, HSD_TObj* tobj, u32 flags);
void HSD_MObjSetParam(void* mobj, s32 track, HSD_ObjData* value);
void HSD_MObjUnset(HSD_MObj* mobj, u32 flags);
void HSD_MObjUpdateTExp(HSD_MObj* mobj);
void HSD_MObjSetDefaultClass(HSD_ClassInfo* info);
void HSD_MObjSetAlpha(HSD_MObj* mobj, f32 alpha);
void HSD_PESet(u32 rendermode, HSD_PEDesc* pe);

HSD_TObj* HSD_MObjGetTObj(HSD_MObj* mobj);
void HSD_TObjAddToList(HSD_TObj* tobj);
HSD_TObj* HSD_TObjRemoveFromList(HSD_TObj* tobj);
void HSD_TObjAppendToList(HSD_TObj* list, HSD_TObj* tail, HSD_TObj* tobj);
void HSD_TObjPrependToList(HSD_TObj* list, HSD_TObj* tobj);

void HSD_MObjRemove(HSD_MObj* mobj);
HSD_MObj* HSD_MObjLoadDesc(HSD_MObjDesc* desc);
void HSD_MObjAnim(HSD_MObj* mobj);
void HSD_MObjReqAnimByFlags(HSD_MObj* mobj, u32 flags, f32 frame);
void HSD_MObjAddAnim(HSD_MObj* mobj, HSD_MObjAnimDesc* desc);
void HSD_MObjSetCurrent(HSD_MObj* mobj);

#endif
