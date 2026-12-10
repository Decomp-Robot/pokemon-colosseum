#ifndef SYSDOLPHIN_BASELIB_JOBJ_H
#define SYSDOLPHIN_BASELIB_JOBJ_H

#include <dolphin/mtx.h>
#include <dolphin/types.h>

#include <sysdolphin/baselib/aobj.h>
#include <sysdolphin/baselib/debug.h>
#include <sysdolphin/baselib/dobj.h>
#include <sysdolphin/baselib/list.h>
#include <sysdolphin/baselib/object.h>
#include <sysdolphin/baselib/robj.h>
#include <sysdolphin/baselib/spline.h>

typedef struct _HSD_JObjDesc HSD_JObjDesc;

typedef struct _HSD_JObj {
    HSD_Obj obj;
    struct _HSD_JObj* next;
    struct _HSD_JObj* parent;
    struct _HSD_JObj* child;
    u32 flags;
    union {
        HSD_Spline* spline;
        HSD_SList* ptcl;
        HSD_DObj* dobj;
    } u;
    Quaternion rotation;
    Vec scale;
    Vec translate;
    Mtx mtx;
    Vec* scale_factor;
    MtxPtr envelopemtx;
    HSD_AObj* aobj;
    HSD_RObj* robj;
    HSD_JObjDesc* desc;
} HSD_JObj;

typedef enum _HSD_JObjFlags {
    JOBJ_SKELETON = 0x00000001,
    JOBJ_SKELETON_ROOT = 0x00000002,
    JOBJ_HIDDEN = 0x00000010,
    JOBJ_PTCL = 0x00000020,
    JOBJ_MTX_DIRTY = 0x00000040,
    JOBJ_BILLBOARD = 0x00000200,
    JOBJ_VBILLBOARD = 0x00000400,
    JOBJ_HBILLBOARD = 0x00000600,
    JOBJ_RBILLBOARD = 0x00000800,
    JOBJ_BILLBOARD_FIELD = 0x00000E00,
    JOBJ_INSTANCE = 0x00001000,
    JOBJ_PBILLBOARD = 0x00002000,
    JOBJ_SPLINE = 0x00004000,
    JOBJ_SPECULAR = 0x00010000,
    JOBJ_OPA = 0x00040000,
    JOBJ_XLU = 0x00080000,
    JOBJ_TEXEDGE = 0x00100000,
    JOBJ_USER_DEF_MTX = 0x00800000
} HSD_JObjFlags;

typedef enum _HSD_TrspMask {
    HSD_TRSP_OPA = 0x1,
    HSD_TRSP_XLU = 0x2,
    HSD_TRSP_TEXEDGE = 0x4
} HSD_TrspMask;

typedef struct _HSD_JObjInfo {
    HSD_ClassInfo info;
    s32 (*load)(HSD_JObj* jobj, HSD_JObjDesc* desc, HSD_JObj* parent);
    void (*make_mtx)(HSD_JObj* jobj);
    void (*make_pmtx)(HSD_JObj* jobj, Mtx vmtx, Mtx pmtx);
    void (*disp)(HSD_JObj* jobj, Mtx vmtx, Mtx pmtx, HSD_TrspMask trsp_mask,
                 u32 rendermode);
    void (*release_child)(HSD_JObj* jobj);
    HSD_AObjUpdateCallback anim;
} HSD_JObjInfo;

#define HSD_JOBJ_METHOD(jobj) ((HSD_JObjInfo*) (jobj)->obj.class_info)

void HSD_JObjSetCurrent(HSD_JObj* jobj);

extern void HSD_JObjUpdateMtx(HSD_JObj* jobj);
extern void HSD_JObjUnref(HSD_JObj* obj);
extern HSD_JObj* HSD_JObjLoadDesc(HSD_JObjDesc* desc);
void HSD_JObjMakeMtx(HSD_JObj* jobj);

static inline HSD_JObj* HSD_JObjGetTarget(HSD_JObj* jobj)
{
    HSD_ASSERT(1148, jobj);
    return jobj;
}

static inline BOOL HSD_JObjMtxIsDirty(HSD_JObj* jobj)
{
    BOOL update;

    HSD_ASSERT(605, jobj);
    update = FALSE;
    if (!(jobj->flags & JOBJ_USER_DEF_MTX) && (jobj->flags & JOBJ_MTX_DIRTY)) {
        update = TRUE;
    }
    return update;
}

static inline void HSD_JObjSetupMatrix(HSD_JObj* jobj)
{
    if (jobj != NULL && HSD_JObjMtxIsDirty(jobj)) {
        HSD_JObjUpdateMtx(jobj);
    }
}

#endif
