#ifndef SYSDOLPHIN_BASELIB_TOBJ_H
#define SYSDOLPHIN_BASELIB_TOBJ_H

#include <sysdolphin/baselib/aobj.h>
#include <sysdolphin/baselib/class.h>
#include <sysdolphin/baselib/object.h>
#include <sysdolphin/baselib/texp.h>
#include <dolphin/types.h>

typedef struct _HSD_TObj HSD_TObj;
typedef struct _HSD_TObjDesc HSD_TObjDesc;
typedef struct _HSD_TObjAnimDesc HSD_TObjAnimDesc;
typedef struct _HSD_TObjInfo HSD_TObjInfo;
typedef struct _HSD_AObj HSD_AObj;
typedef struct _HSD_AObjDesc HSD_AObjDesc;
typedef struct _HSD_MObjAnimDesc HSD_MObjAnimDesc;
typedef struct _HSD_ImageDesc HSD_ImageDesc;

typedef enum _HSD_TObjFlags {
    HSD_TOBJ_COORD_MASK = 0x0F,
    HSD_TOBJ_COORD_TOON = 4,
    HSD_TOBJ_LIGHTMAP_DIFFUSE = 1 << 4,
    HSD_TOBJ_LIGHTMAP_SPECULAR = 1 << 5,
    HSD_TOBJ_LIGHTMAP_AMBIENT = 1 << 6,
    HSD_TOBJ_LIGHTMAP_EXT = 1 << 7,
    HSD_TOBJ_TEXP_STAGE_COLOR = HSD_TOBJ_LIGHTMAP_DIFFUSE | HSD_TOBJ_LIGHTMAP_AMBIENT,
    HSD_TOBJ_TEXP_STAGE_SPECULAR = HSD_TOBJ_LIGHTMAP_SPECULAR,
    HSD_TOBJ_TEXP_STAGE_ALPHA = HSD_TOBJ_LIGHTMAP_EXT
} HSD_TObjFlags;

typedef void (*HSD_TObjMakeTExpCallback)(HSD_TObj* tobj, u32 lightmap, u32 lightmap_done,
                                         HSD_TExp** texp, HSD_TExp** prev_texp,
                                         HSD_TExp** list);

struct _HSD_TObjInfo {
    HSD_ClassInfo info;
    void (*setup)(HSD_TObj* tobj);
    void (*load)(HSD_TObj* tobj, HSD_TObjDesc* desc);
    HSD_TObjMakeTExpCallback make_texp;
    HSD_AObjUpdateCallback anim;
};

struct _HSD_TObj {
    HSD_Obj parent;
    HSD_TObj* next;
    GXTexMapID tex_id;
    u8 reserved0[60];
    u32 flags;
    u8 reserved1[8];
    HSD_ImageDesc* imagedesc;
    u8 reserved2[8];
    HSD_AObj* aobj;
};

struct _HSD_TObjAnimDesc {
    HSD_TObjAnimDesc* next;
    HSD_AObjDesc* aobj_desc;
};

HSD_TObj* HSD_TObjLoadDesc(HSD_TObjDesc* desc);
void HSD_TObjRemoveAll(HSD_TObj* tobj);
void HSD_TObjInsertAfter(HSD_TObj* tobj0, HSD_TObj* tobj1);
void HSD_TObjSubmitTExp(HSD_TObj* tobj, u32 flags);
void HSD_TObjSetupTExp(HSD_TObj* tobj);
void HSD_TObjAnimAll(HSD_TObj* tobj);
void HSD_TObjReqAnimAllByFlags(HSD_TObj* tobj, u32 flags, f32 frame);
void HSD_TObjAddAnimAll(HSD_TObj* tobj, HSD_TObjAnimDesc* anim_desc);
s32 HSD_TExpGetStageCount(HSD_TObj* tobj);

#endif
