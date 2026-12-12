#ifndef SYSDOLPHIN_BASELIB_JOBJ_H
#define SYSDOLPHIN_BASELIB_JOBJ_H

#include <dolphin/mtx.h>
#include <dolphin/types.h>

#include <sysdolphin/baselib/aobj.h>
#include <sysdolphin/baselib/debug.h>
#include <sysdolphin/baselib/dobj.h>
#include <sysdolphin/baselib/list.h>
#include <sysdolphin/baselib/mobj.h>
#include <sysdolphin/baselib/mtx.h>
#include <sysdolphin/baselib/object.h>
#include <sysdolphin/baselib/pobj.h>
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
    JOBJ_CLASSICAL_SCALE = 0x00000008,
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
    JOBJ_USE_QUATERNION = 0x00020000,
    JOBJ_OPA = 0x00040000,
    JOBJ_XLU = 0x00080000,
    JOBJ_TEXEDGE = 0x00100000,
    JOBJ_2BONE_ROOT = 0x00200000,
    JOBJ_2BONE_MID = 0x00400000,
    JOBJ_2BONE_EFF = 0x00600000,
    JOBJ_2BONE_FIELD = 0x00600000,
    JOBJ_USER_DEF_MTX = 0x00800000,
    JOBJ_MTX_INDEPEND_PARENT = 0x01000000,
    JOBJ_MTX_INDEPEND_SRT = 0x02000000,
    JOBJ_ROOT_OPA = 0x10000000,
    JOBJ_ROOT_XLU = 0x20000000,
    JOBJ_ROOT_TEXEDGE = 0x40000000,
    JOBJ_ROOT_FIELD = 0x70000000
} HSD_JObjFlags;

typedef enum _HSD_TrspMask {
    HSD_TRSP_OPA = 0x1,
    HSD_TRSP_XLU = 0x2,
    HSD_TRSP_TEXEDGE = 0x4
} HSD_TrspMask;

static const int JOBJ_TRSP_SHIFT = 18;

typedef enum _HSD_JObjAnim {
    HSD_A_JOBJ_ROT_X = 1,
    HSD_A_JOBJ_ROT_Y,
    HSD_A_JOBJ_ROT_Z,
    HSD_A_JOBJ_TRANS_SPLINE,
    HSD_A_JOBJ_TRANS_X,
    HSD_A_JOBJ_TRANS_Y,
    HSD_A_JOBJ_TRANS_Z,
    HSD_A_JOBJ_SCALE_X,
    HSD_A_JOBJ_SCALE_Y,
    HSD_A_JOBJ_SCALE_Z,
    HSD_A_JOBJ_HIDDEN,
    HSD_A_JOBJ_HIDDEN_ALL,
    HSD_A_JOBJ_EVENT_INT0 = 20,
    HSD_A_JOBJ_EVENT_INT1,
    HSD_A_JOBJ_EVENT_INT2,
    HSD_A_JOBJ_EVENT_INT3,
    HSD_A_JOBJ_EVENT_INT4,
    HSD_A_JOBJ_EVENT_INT5,
    HSD_A_JOBJ_EVENT_INT6,
    HSD_A_JOBJ_EVENT_INT7,
    HSD_A_JOBJ_EVENT_INT8,
    HSD_A_JOBJ_EVENT_INT9,
    HSD_A_JOBJ_EVENT_FLT0 = 30,
    HSD_A_JOBJ_EVENT_FLT1,
    HSD_A_JOBJ_EVENT_FLT2,
    HSD_A_JOBJ_EVENT_FLT3,
    HSD_A_JOBJ_EVENT_FLT4,
    HSD_A_JOBJ_EVENT_FLT5,
    HSD_A_JOBJ_EVENT_FLT6,
    HSD_A_JOBJ_EVENT_FLT7,
    HSD_A_JOBJ_EVENT_FLT8,
    HSD_A_JOBJ_EVENT_FLT9,
    HSD_A_JOBJ_PTCL = 40,
    HSD_A_JOBJ_EVENT_WORD,
    HSD_A_JOBJ_USER
} HSD_JObjAnimTrack;

typedef struct _HSD_JObjEventList HSD_JObjEventList;

struct _HSD_JObjEventList {
    HSD_JObjEventList* next;
    void (*callback)(HSD_JObj* jobj, s32 track, f32 value);
};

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

struct _HSD_JObjDesc {
    char* class_name;
    u32 flags;
    HSD_JObjDesc* child;
    HSD_JObjDesc* next;
    union {
        HSD_DObjDesc* dobj_desc;
        HSD_Spline* spline;
        HSD_SList* ptcl;
    } u;
    Vec rotation;
    Vec scale;
    Vec translate;
    MtxPtr envelopemtx;
    HSD_RObjDesc* robj_desc;
};

typedef struct _HSD_JObjAnimDesc {
    struct _HSD_JObjAnimDesc* child;
    struct _HSD_JObjAnimDesc* next;
    HSD_AObjDesc* aobj_desc;
    HSD_RObjAnimDesc* robj_anim_desc;
    u32 flags;
} HSD_JObjAnimDesc;

typedef struct _HSD_JObjMObjAnimDesc {
    struct _HSD_JObjMObjAnimDesc* child;
    struct _HSD_JObjMObjAnimDesc* next;
    HSD_MObjAnimDesc* mobj_anim_desc;
} HSD_JObjMObjAnimDesc;

typedef struct _HSD_JObjPObjAnimDesc {
    struct _HSD_JObjPObjAnimDesc* child;
    struct _HSD_JObjPObjAnimDesc* next;
    HSD_PObjAnimDesc* pobj_anim_desc;
} HSD_JObjPObjAnimDesc;

enum HSD_JObjExecKind {
    JOBJ_EXEC_ROOT,
    JOBJ_EXEC_FIRST_CHILD,
    JOBJ_EXEC_SIBLING
};

typedef void (*HSD_JObjCallback)(HSD_JObj* jobj, void* arg, s32 kind);

#define HSD_JOBJ_METHOD(jobj) ((HSD_JObjInfo*) (jobj)->obj.class_info)

void HSD_JObjInit(void);
void HSD_JObjReset(HSD_ClassInfo* class_info);
void HSD_JObjRelease(void* obj);
void HSD_JObjReleaseChild(HSD_JObj* jobj);
s32 HSD_JObjInitInstance(void* obj);
void HSD_JObjSetUserCallback(void (*callback)(HSD_JObj* jobj, s32 id));
void HSD_JObjSetPtclCallback(void (*callback)(s32, s32, s32, HSD_JObj*));

HSD_JObj* HSD_JObjGetCurrent(void);
void HSD_JObjSetCurrent(HSD_JObj* jobj);
void HSD_JObjGetNbVertexAndPolygon(HSD_JObj* jobj, u32* nb_vertex, u32* nb_polygon);
HSD_JObj* HSD_JObjAlloc(void);
void HSD_JObjClearFlagsAll(HSD_JObj* jobj, u32 flags);
void HSD_JObjClearFlags(HSD_JObj* jobj, u32 flags);
void HSD_JObjSetFlagsAll(HSD_JObj* jobj, u32 flags);
void HSD_JObjSetFlags(HSD_JObj* jobj, u32 flags);
u32 HSD_JObjGetFlags(HSD_JObj* jobj);
HSD_DObj* HSD_JObjGetDObj(HSD_JObj* jobj);

void HSD_JObjInsertAfter(HSD_JObj* sibling, HSD_JObj* jobj);
void HSD_JObjAppendChild(HSD_JObj* jobj, HSD_JObj* child);
HSD_JObj* HSD_JObjRemoveChild(HSD_JObj* jobj);

extern void HSD_JObjUpdateMtx(HSD_JObj* jobj);
extern void HSD_JObjUnref(HSD_JObj* obj);
extern HSD_JObj* HSD_JObjLoadDesc(HSD_JObjDesc* desc);
s32 HSD_JObjLoad(HSD_JObj* jobj, HSD_JObjDesc* desc, HSD_JObj* parent);
void HSD_JObjResolveRefsAll(HSD_JObj* jobj, HSD_JObjDesc* desc);
void HSD_JObjMakeMtx(HSD_JObj* jobj);
void HSD_JObjDispAll(HSD_JObj* jobj, Mtx vmtx, HSD_TrspMask trsp_mask,
                     u32 rendermode);
void HSD_JObjMakeInstanceMtx(Mtx vmtx, HSD_JObj* jobj, Mtx dst);
void HSD_JObjAnim(void* obj, s32 track, HSD_ObjData* value);
void HSD_JObjAnimAll(HSD_JObj* jobj);
void HSD_JObjInterpretAnimAll(HSD_JObj* jobj);
void HSD_JObjAddAnimAll(HSD_JObj* jobj, HSD_JObjAnimDesc* anim_desc,
                        HSD_JObjMObjAnimDesc* mat_anim_desc,
                        HSD_JObjPObjAnimDesc* pobj_anim_desc);
void HSD_JObjAddAnim(HSD_JObj* jobj, HSD_JObjAnimDesc* anim_desc,
                     HSD_JObjMObjAnimDesc* mat_anim_desc,
                     HSD_JObjPObjAnimDesc* pobj_anim_desc);
void HSD_JObjReqAnimAllByFlags(HSD_JObj* jobj, u32 flags, f32 frame);
void HSD_JObjReqAnim(HSD_JObj* jobj, u32 flags, f32 frame);
void HSD_JObjExec(HSD_JObj* jobj, HSD_JObjCallback callback, void* arg);

static inline HSD_JObj* HSD_JObjGetTarget(HSD_JObj* jobj)
{
    HSD_ASSERT(1148, jobj);
    return jobj;
}

static inline BOOL HSD_JObjHasDObj(HSD_JObj* jobj)
{
    BOOL has_dobj = (jobj->flags & (JOBJ_SPLINE | JOBJ_PTCL)) == 0;
    return has_dobj;
}

static inline BOOL HSD_JObjMtxIsDirty(HSD_JObj* jobj)
{
    HSD_ASSERT(605, jobj);
    return !(jobj->flags & JOBJ_USER_DEF_MTX) &&
           (jobj->flags & JOBJ_MTX_DIRTY);
}

static inline void HSD_JObjSetupMatrix(HSD_JObj* jobj)
{
    if (jobj == NULL || !HSD_JObjMtxIsDirty(jobj)) {
        return;
    }
    HSD_JObjUpdateMtx(jobj);
}

static inline void HSD_JObjSetMtxDirtyForSRT(HSD_JObj* jobj)
{
    extern void HSD_JObjSetMtxDirtyAll(HSD_JObj* jobj);

    if (!(jobj->flags & JOBJ_MTX_INDEPEND_SRT) &&
        jobj != NULL && !HSD_JObjMtxIsDirty(jobj)) {
        HSD_JObjSetMtxDirtyAll(jobj);
    }
}

static inline void HSD_JObjSetRotX(HSD_JObj* jobj, f32 x)
{
    HSD_ASSERT(676, jobj);
    HSD_ASSERT(677, !(jobj->flags & JOBJ_USE_QUATERNION));
    jobj->rotation.x = x;
    HSD_JObjSetMtxDirtyForSRT(jobj);
}

static inline void HSD_JObjSetRotY(HSD_JObj* jobj, f32 y)
{
    HSD_ASSERT(696, jobj);
    HSD_ASSERT(697, !(jobj->flags & JOBJ_USE_QUATERNION));
    jobj->rotation.y = y;
    HSD_JObjSetMtxDirtyForSRT(jobj);
}

static inline void HSD_JObjSetRotZ(HSD_JObj* jobj, f32 z)
{
    HSD_ASSERT(716, jobj);
    HSD_ASSERT(717, !(jobj->flags & JOBJ_USE_QUATERNION));
    jobj->rotation.z = z;
    HSD_JObjSetMtxDirtyForSRT(jobj);
}

static inline void HSD_JObjSetScaleX(HSD_JObj* jobj, f32 x)
{
    HSD_ASSERT(805, jobj);
    jobj->scale.x = x;
    HSD_JObjSetMtxDirtyForSRT(jobj);
}

static inline void HSD_JObjSetScaleY(HSD_JObj* jobj, f32 y)
{
    HSD_ASSERT(819, jobj);
    jobj->scale.y = y;
    HSD_JObjSetMtxDirtyForSRT(jobj);
}

static inline void HSD_JObjSetScaleZ(HSD_JObj* jobj, f32 z)
{
    HSD_ASSERT(833, jobj);
    jobj->scale.z = z;
    HSD_JObjSetMtxDirtyForSRT(jobj);
}

static inline void HSD_JObjSetTransX(HSD_JObj* jobj, f32 x)
{
    HSD_ASSERT(952, jobj);
    jobj->translate.x = x;
    HSD_JObjSetMtxDirtyForSRT(jobj);
}

static inline void HSD_JObjSetTransY(HSD_JObj* jobj, f32 y)
{
    HSD_ASSERT(966, jobj);
    jobj->translate.y = y;
    HSD_JObjSetMtxDirtyForSRT(jobj);
}

static inline void HSD_JObjSetTransZ(HSD_JObj* jobj, f32 z)
{
    HSD_ASSERT(980, jobj);
    jobj->translate.z = z;
    HSD_JObjSetMtxDirtyForSRT(jobj);
}

#endif
