#include <dolphin/os.h>
#include <dolphin/types.h>

#include <math.h>
#include <string.h>

#include <sysdolphin/baselib/aobj.h>
#include <sysdolphin/baselib/class.h>
#include <sysdolphin/baselib/cobj.h>
#include <sysdolphin/baselib/debug.h>
#include <sysdolphin/baselib/displayfunc.h>
#include <sysdolphin/baselib/dobj.h>
#include <sysdolphin/baselib/fobj.h>
#include <sysdolphin/baselib/id.h>
#include <sysdolphin/baselib/jobj.h>
#include <sysdolphin/baselib/list.h>
#include <sysdolphin/baselib/math.h>
#include <sysdolphin/baselib/mtx.h>
#include <sysdolphin/baselib/object.h>
#include <sysdolphin/baselib/robj.h>
#include <sysdolphin/baselib/spline.h>

static HSD_JObj* current_jobj;
static void (*user_callback)(HSD_JObj* jobj, s32 id);
static void (*event_word_callback)(u32 value);
static void (*ptcl_callback)(s32, s32, s32, HSD_JObj*);
static HSD_JObjEventList* jobj_callback_list;
static HSD_ClassInfo* jobj_default_class;

static HSD_JObjInfo hsdJObj = { { HSD_JObjInit } };

static const int JOBJ_TRSP_CHILD_SHIFT = 28;
static const int JOBJ_TRSP_PROPAGATE_SHIFT = JOBJ_TRSP_CHILD_SHIFT - JOBJ_TRSP_SHIFT;

static const u32 HSD_JOBJ_ANIM_DESC_CLASSICAL_SCALE = 1 << 0;
static const f64 JOBJ_VISIBILITY_THRESHOLD = 0.5;
static const f32 JOBJ_IK_MIN_DISTANCE_SQ = 1e-8f;
static const f32 JOBJ_IK_NORMALIZE_BIAS = 1e-10f;

enum JObjMtxColumn {
    JOBJ_MTX_X_AXIS,
    JOBJ_MTX_Y_AXIS,
    JOBJ_MTX_Z_AXIS,
    JOBJ_MTX_TRANSLATION
};

static void JObjSetMtxDirtyFromParent(HSD_JObj* jobj);
static void HSD_JObjMoveHiddenAllTrackToFront(HSD_AObj* aobj);
static void HSD_JObjInterpretAnim(HSD_JObj* jobj);
static inline HSD_JObj* HSD_JObjLoadDescSub(HSD_JObjDesc* desc, HSD_JObj* parent);
static inline HSD_JObj* JObjGetByID(u32 id, u32* found);
static void HSD_JObjResolveRefs(HSD_JObj* jobj, HSD_JObjDesc* desc);
static void HSD_JObjSetMtxDirty(HSD_JObj* jobj);
static void JObjPrintDebug(HSD_JObj* jobj, int depth, int index);
static inline void HSD_JObjMake2BoneRootMtx(HSD_JObj* jobj);
static inline void HSD_JObjMake2BoneMidMtx(HSD_JObj* jobj);
static inline void HSD_JObjUpdateMtxWithAnim(HSD_JObj* jobj);
static inline void GetMtxColumn(MtxPtr mtx, enum JObjMtxColumn column, Vec* v);
static inline HSD_JObj* HSD_JObjFindBoneChild(HSD_JObj* jobj, u32 kind);
static inline HSD_JObj* HSD_JObjFindEff(HSD_JObj* jobj);
static inline HSD_JObj* HSD_JObjGetPrev(HSD_JObj* jobj);
static inline void HSD_JObjDetach(HSD_JObj* jobj);

static void JObjSetMtxDirtyFromParent(HSD_JObj* jobj)
{
    if (jobj == NULL || HSD_JObjMtxIsDirty(jobj)) {
        return;
    }
    if (jobj->flags & JOBJ_USER_DEF_MTX) {
        if (jobj->flags & JOBJ_MTX_INDEPEND_PARENT) {
            return;
        }
        if (jobj->parent != NULL && HSD_JObjMtxIsDirty(jobj->parent)) {
            jobj->flags |= JOBJ_MTX_DIRTY;
        }
        return;
    }
    if ((jobj->parent != NULL && (jobj->parent->flags & JOBJ_MTX_DIRTY)) ||
        (jobj->flags & JOBJ_2BONE_FIELD) == JOBJ_2BONE_ROOT ||
        (jobj->flags & JOBJ_2BONE_FIELD) == JOBJ_2BONE_MID ||
        (jobj->flags & JOBJ_2BONE_FIELD) == JOBJ_2BONE_EFF || jobj->robj != NULL) {
        jobj->flags |= JOBJ_MTX_DIRTY;
    }
}

void HSD_JObjExecSub(HSD_JObj* jobj, HSD_JObjCallback callback, void* arg)
{
    s32 kind;
    HSD_JObj* child;
    if (!jobj) {
        return;
    }
    HSD_ASSERT(173, jobj->parent);
    if (jobj->parent->child == jobj) {
        kind = JOBJ_EXEC_FIRST_CHILD;
    } else {
        kind = JOBJ_EXEC_SIBLING;
    }
    if (callback) {
        callback(jobj, arg, kind);
    }
    if (jobj->flags & JOBJ_INSTANCE) {
        return;
    }
    for (child = jobj->child; child; child = child->next) {
        HSD_JObjExecSub(child, callback, arg);
    }
}

void HSD_JObjExec(HSD_JObj* jobj, HSD_JObjCallback callback, void* arg)
{
    HSD_JObj* child;
    if (jobj == NULL) {
        return;
    }
    if (callback != NULL) {
        callback(jobj, arg, JOBJ_EXEC_ROOT);
    }
    if ((jobj->flags & JOBJ_INSTANCE) != 0) {
        return;
    }
    for (child = jobj->child; child != NULL; child = child->next) {
        HSD_JObjExecSub(child, callback, arg);
    }
}

void HSD_JObjMakeMtx(HSD_JObj* jobj)
{
    HSD_JObjSetupMatrix(jobj->parent);
    if (jobj->flags & JOBJ_CLASSICAL_SCALE) {
        if (jobj->parent != NULL && jobj->parent->scale_factor != NULL) {
            if (jobj->scale_factor == NULL) {
                jobj->scale_factor = HSD_VecAlloc();
            }
            *jobj->scale_factor = *jobj->parent->scale_factor;
        } else if (jobj->scale_factor != NULL) {
            HSD_VecFree(jobj->scale_factor);
            jobj->scale_factor = NULL;
        }
    } else {
        if (jobj->scale_factor == NULL) {
            jobj->scale_factor = HSD_VecAlloc();
        }
        if (jobj->parent != NULL && jobj->parent->scale_factor != NULL) {
            jobj->scale_factor->x = jobj->scale.x * jobj->parent->scale_factor->x;
            jobj->scale_factor->y = jobj->scale.y * jobj->parent->scale_factor->y;
            jobj->scale_factor->z = jobj->scale.z * jobj->parent->scale_factor->z;
        } else {
            *jobj->scale_factor = jobj->scale;
        }
    }
    if (jobj->flags & JOBJ_USE_QUATERNION) {
        HSD_MtxSRT(jobj->mtx, &jobj->scale, &jobj->rotation,
                   &jobj->translate,
                   (jobj->parent != NULL && jobj->parent->scale_factor != NULL) ? jobj->parent->scale_factor : NULL);
    } else {
        HSD_MtxEulerSRT(jobj->mtx, &jobj->scale, (Vec*) &jobj->rotation,
                        &jobj->translate,
                        (jobj->parent != NULL && jobj->parent->scale_factor != NULL) ? jobj->parent->scale_factor : NULL);
    }
    if (jobj->parent != NULL) {
        PSMTXConcat(jobj->parent->mtx, jobj->mtx, jobj->mtx);
    }
    if (jobj->aobj != NULL && jobj->aobj->obj != NULL) {
        Vec tmp;
        HSD_JObj* obj = jobj->aobj->obj;
        HSD_JObjSetupMatrix(obj);
        PSMTXMultVec(obj->mtx, &jobj->translate, &tmp);
        jobj->mtx[0][JOBJ_MTX_TRANSLATION] = tmp.x;
        jobj->mtx[1][JOBJ_MTX_TRANSLATION] = tmp.y;
        jobj->mtx[2][JOBJ_MTX_TRANSLATION] = tmp.z;
    }
}

void HSD_JObjReqAnim(HSD_JObj* jobj, u32 flags, f32 frame)
{
    BOOL has_dobj;

    if (jobj) {
        if (flags & HSD_ANIM_FRAME_JOBJ) {
            HSD_AObjSetFrame(jobj->aobj, frame);
        }
        has_dobj = !(jobj->flags & (JOBJ_SPLINE | JOBJ_PTCL));
        if (has_dobj) {
            HSD_DObjReqAnimAllByFlags(jobj->u.dobj, flags, frame);
        }
        HSD_RObjSetFrameWithFlag(jobj->robj, flags, frame);
    }
}

void HSD_JObjReqAnimAllByFlags(HSD_JObj* jobj, u32 flags, f32 frame)
{
    HSD_JObj* child;

    if (jobj) {
        HSD_JObjReqAnim(jobj, flags, frame);
        if (!(jobj->flags & JOBJ_INSTANCE)) {
            child = jobj->child;
            while (child) {
                HSD_JObjReqAnimAllByFlags(child, flags, frame);
                child = child->next;
            }
        }
    }
}

static void HSD_JObjMoveHiddenAllTrackToFront(HSD_AObj* aobj)
{
    HSD_FObj** fobjp;
    HSD_FObj* fobj;

    if (!aobj || !aobj->fobj) {
        return;
    }
    for (fobjp = &aobj->fobj; *fobjp; fobjp = &(*fobjp)->next) {
        if ((*fobjp)->obj_type == HSD_A_JOBJ_HIDDEN_ALL) {
            fobj = *fobjp;
            *fobjp = (*fobjp)->next;
            fobj->next = aobj->fobj;
            aobj->fobj = fobj;
            return;
        }
    }
}

void HSD_JObjAddAnim(HSD_JObj* jobj, HSD_JObjAnimDesc* anim_desc,
                          HSD_JObjMObjAnimDesc* mat_anim_desc,
                          HSD_JObjPObjAnimDesc* pobj_anim_desc)
{
    BOOL has_dobj;

    if (jobj) {
        if (anim_desc) {
            if (jobj->aobj) {
                HSD_AObjRelease(jobj->aobj);
            }
            jobj->aobj = HSD_AObjLoad(anim_desc->aobj_desc);
            HSD_JObjMoveHiddenAllTrackToFront(jobj->aobj);
            HSD_RObjAddAnim(jobj->robj, anim_desc->robj_anim_desc);
            if (anim_desc->flags & HSD_JOBJ_ANIM_DESC_CLASSICAL_SCALE) {
                HSD_JObjSetFlags(jobj, JOBJ_CLASSICAL_SCALE);
            } else {
                HSD_JObjClearFlags(jobj, JOBJ_CLASSICAL_SCALE);
            }
        }
        has_dobj = (jobj->flags & (JOBJ_SPLINE | JOBJ_PTCL)) == 0;
        if (has_dobj) {
            HSD_DObjAddAnimAll(
                jobj->u.dobj,
                mat_anim_desc ? mat_anim_desc->mobj_anim_desc : NULL,
                pobj_anim_desc ? pobj_anim_desc->pobj_anim_desc : NULL);
        }
    }
}

void HSD_JObjAddAnimAll(HSD_JObj* jobj, HSD_JObjAnimDesc* anim_desc,
                        HSD_JObjMObjAnimDesc* mat_anim_desc,
                        HSD_JObjPObjAnimDesc* pobj_anim_desc)
{
    if (jobj) {
        HSD_JObjAddAnim(jobj, anim_desc, mat_anim_desc, pobj_anim_desc);
        if (!(jobj->flags & JOBJ_INSTANCE)) {
            HSD_JObj* child = jobj->child;
            HSD_JObjAnimDesc* anim_child = anim_desc ? anim_desc->child : NULL;
            HSD_JObjMObjAnimDesc* mat_child = mat_anim_desc ? mat_anim_desc->child : NULL;
            HSD_JObjPObjAnimDesc* pobj_child = pobj_anim_desc ? pobj_anim_desc->child : NULL;
            while (child) {
                HSD_JObjAddAnimAll(child, anim_child, mat_child, pobj_child);
                child = child->next;
                anim_child = anim_child ? anim_child->next : NULL;
                mat_child = mat_child ? mat_child->next : NULL;
                pobj_child = pobj_child ? pobj_child->next : NULL;
            }
        }
    }
}

static HSD_Spline* JObjGetSpline(HSD_JObj* jobj);


void HSD_JObjAnim(void* obj, s32 cmd, HSD_ObjData* value)
{
    HSD_JObj* jobj = obj;

    if (jobj == NULL) {
        return;
    }

    switch (cmd) {
    case HSD_A_JOBJ_TRANS_SPLINE: {
        Vec pos;

        if (value->fv < 0.0) {
            value->fv = 0.0;
        }
        if (1.0 < value->fv) {
            value->fv = 1.0;
        }
        HSD_SplineEvaluate(&pos, JObjGetSpline(jobj), value->fv);
        HSD_JObjSetTransX(jobj, pos.x);
        HSD_JObjSetTransY(jobj, pos.y);
        HSD_JObjSetTransZ(jobj, pos.z);
        break;
    }
    case HSD_A_JOBJ_ROT_X:
        if (jobj->flags & JOBJ_2BONE_ROOT) {
            HSD_RObj* robj = HSD_RObjFind(jobj->robj, HSD_RObjType_FloatPair, HSD_RObjSubtype_Any);
            if (robj != NULL) {
                robj->u.fvalue[HSD_RObjFloatPair_RootTwist] = value->fv;
            }
        }
        HSD_JObjSetRotX(jobj, value->fv);
        break;
    case HSD_A_JOBJ_ROT_Y:
        HSD_JObjSetRotY(jobj, value->fv);
        break;
    case HSD_A_JOBJ_ROT_Z:
        HSD_JObjSetRotZ(jobj, value->fv);
        break;
    case HSD_A_JOBJ_TRANS_X:
        HSD_JObjSetTransX(jobj, value->fv);
        break;
    case HSD_A_JOBJ_TRANS_Y:
        HSD_JObjSetTransY(jobj, value->fv);
        break;
    case HSD_A_JOBJ_TRANS_Z:
        HSD_JObjSetTransZ(jobj, value->fv);
        break;
    case HSD_A_JOBJ_SCALE_X:
        HSD_JObjSetScaleX(jobj, value->fv);
        break;
    case HSD_A_JOBJ_SCALE_Y:
        HSD_JObjSetScaleY(jobj, value->fv);
        break;
    case HSD_A_JOBJ_SCALE_Z:
        HSD_JObjSetScaleZ(jobj, value->fv);
        break;
    case HSD_A_JOBJ_HIDDEN_ALL:
        if (value->fv > JOBJ_VISIBILITY_THRESHOLD) {
            HSD_JObjClearFlagsAll(jobj, JOBJ_HIDDEN);
        } else {
            HSD_JObjSetFlagsAll(jobj, JOBJ_HIDDEN);
        }
        break;
    case HSD_A_JOBJ_HIDDEN:
        if (value->fv > JOBJ_VISIBILITY_THRESHOLD) {
            HSD_JObjClearFlags(jobj, JOBJ_HIDDEN);
        } else {
            HSD_JObjSetFlags(jobj, JOBJ_HIDDEN);
        }
        break;
    case HSD_A_JOBJ_EVENT_INT0:
    case HSD_A_JOBJ_EVENT_INT1:
    case HSD_A_JOBJ_EVENT_INT2:
    case HSD_A_JOBJ_EVENT_INT3:
    case HSD_A_JOBJ_EVENT_INT4:
    case HSD_A_JOBJ_EVENT_INT5:
    case HSD_A_JOBJ_EVENT_INT6:
    case HSD_A_JOBJ_EVENT_INT7:
    case HSD_A_JOBJ_EVENT_INT8:
    case HSD_A_JOBJ_EVENT_INT9: {
        HSD_JObjEventList* node;

        for (node = jobj_callback_list; node != NULL; node = node->next) {
            node->callback(jobj, cmd, value->iv);
        }
        break;
    }
    case HSD_A_JOBJ_EVENT_FLT0:
    case HSD_A_JOBJ_EVENT_FLT1:
    case HSD_A_JOBJ_EVENT_FLT2:
    case HSD_A_JOBJ_EVENT_FLT3:
    case HSD_A_JOBJ_EVENT_FLT4:
    case HSD_A_JOBJ_EVENT_FLT5:
    case HSD_A_JOBJ_EVENT_FLT6:
    case HSD_A_JOBJ_EVENT_FLT7:
    case HSD_A_JOBJ_EVENT_FLT8:
    case HSD_A_JOBJ_EVENT_FLT9: {
        HSD_JObjEventList* node;

        for (node = jobj_callback_list; node != NULL; node = node->next) {
            node->callback(jobj, cmd, value->fv);
        }
        break;
    }
    case HSD_A_JOBJ_PTCL: {
        s32 bank = value->iv & JOBJ_PTCL_BANK_MASK;
        s32 generator = (value->iv & JOBJ_PTCL_OFFSET_MASK) >> JOBJ_PTCL_OFFSET_SHIFT;

        if (ptcl_callback != NULL) {
            ptcl_callback(0, bank, generator, jobj);
        }
        break;
    }
    case HSD_A_JOBJ_EVENT_WORD:
        if (event_word_callback != NULL) {
            event_word_callback(value->iv);
        }
        break;
    case HSD_A_JOBJ_USER:
        if (user_callback != NULL) {
            user_callback(jobj, value->iv);
        }
        break;
    case HSD_RTrack_AxisX: {
        jobj->mtx[0][JOBJ_MTX_X_AXIS] = value->p.x;
        jobj->mtx[1][JOBJ_MTX_X_AXIS] = value->p.y;
        jobj->mtx[2][JOBJ_MTX_X_AXIS] = value->p.z;
        break;
    }
    case HSD_RTrack_AxisY: {
        jobj->mtx[0][JOBJ_MTX_Y_AXIS] = value->p.x;
        jobj->mtx[1][JOBJ_MTX_Y_AXIS] = value->p.y;
        jobj->mtx[2][JOBJ_MTX_Y_AXIS] = value->p.z;
        break;
    }
    case HSD_RTrack_AxisZ: {
        jobj->mtx[0][JOBJ_MTX_Z_AXIS] = value->p.x;
        jobj->mtx[1][JOBJ_MTX_Z_AXIS] = value->p.y;
        jobj->mtx[2][JOBJ_MTX_Z_AXIS] = value->p.z;
        break;
    }
    case HSD_RTrack_AveragePosition: {
        jobj->mtx[0][JOBJ_MTX_TRANSLATION] = value->p.x;
        jobj->mtx[1][JOBJ_MTX_TRANSLATION] = value->p.y;
        jobj->mtx[2][JOBJ_MTX_TRANSLATION] = value->p.z;
        break;
    }
    case HSD_RTrack_ExtractSRT:
    case HSD_RTrack_ExtractRotation:
    case HSD_RTrack_Translate:
    case HSD_RTrack_Scale: {
        Mtx tmp_mtx;

        if (jobj->parent != NULL) {
            HSD_MtxInverseConcat(jobj->parent->mtx, jobj->mtx, tmp_mtx);
        } else {
            PSMTXCopy(jobj->mtx, tmp_mtx);
        }
        if ((u32) cmd == HSD_RTrack_ExtractSRT || (u32) cmd == HSD_RTrack_Translate) {
            HSD_MtxGetTranslation(tmp_mtx, &jobj->translate);
        }
        if ((u32) cmd == HSD_RTrack_ExtractSRT || (u32) cmd == HSD_RTrack_ExtractRotation) {
            HSD_MtxToEuler(tmp_mtx, &jobj->rotation);
        }
        if ((u32) cmd == HSD_RTrack_ExtractSRT || (u32) cmd == HSD_RTrack_Scale) {
            HSD_MtxToScale(tmp_mtx, &jobj->scale);
        }
        break;
    }
    default:
        break;
    }
}

static HSD_Spline* JObjGetSpline(HSD_JObj* jobj)
{
    HSD_JObj* jp;

    HSD_ASSERT(590, jobj->aobj);
    jp = jobj->aobj->obj;
    HSD_ASSERT(592, jp);
    HSD_ASSERT(593, jp->u.spline);
    return jp->u.spline;
}

static void HSD_JObjInterpretAnim(HSD_JObj* jobj)
{
    BOOL has_dobj;

    if (jobj == NULL) {
        return;
    }
    JObjSetMtxDirtyFromParent(jobj);
    HSD_AObjInterpret(jobj->aobj, jobj, HSD_JOBJ_METHOD(jobj)->anim);
    HSD_RObjInterpretAnim(jobj->robj);
    has_dobj = (jobj->flags & (JOBJ_SPLINE | JOBJ_PTCL)) == 0;
    if (has_dobj) {
        HSD_DObjAnimAll(jobj->u.dobj);
    }
}

void HSD_JObjInterpretAnimAll(HSD_JObj* jobj)
{
    HSD_JObj* child;

    if (jobj == NULL) {
        return;
    }
    HSD_JObjInterpretAnim(jobj);
    if (jobj->flags & JOBJ_INSTANCE) {
        return;
    }
    for (child = jobj->child; child != NULL; child = child->next) {
        HSD_JObjInterpretAnimAll(child);
    }
}

void HSD_JObjAnimAll(HSD_JObj* jobj)
{
    if (jobj == NULL) {
        return;
    }
    HSD_AObjResetAnimCb();
    HSD_JObjInterpretAnimAll(jobj);
    HSD_AObjProcessAnimCb();
}

void HSD_JObjMakeInstanceMtx(Mtx vmtx, HSD_JObj* jobj, Mtx dst)
{
    HSD_CObj* cobj;

    HSD_JObjSetupMatrix(jobj);
    HSD_JObjSetupMatrix(jobj->child);
    PSMTXInverse(jobj->child->mtx, dst);
    PSMTXConcat(jobj->mtx, dst, dst);
    if (vmtx) {
        PSMTXConcat(vmtx, dst, dst);
    } else {
        cobj = HSD_CObjGetCurrent();
        if (cobj != NULL) {
            PSMTXConcat(HSD_CObjGetCachedViewMtx(cobj), dst, dst);
        }
    }
}

void HSD_JObjDispAll(HSD_JObj* jobj, Mtx vmtx, HSD_TrspMask trsp_mask, u32 rendermode)
{
    if (jobj != NULL) {
        if (jobj->flags & JOBJ_INSTANCE) {
            if (!(jobj->flags & JOBJ_HIDDEN)) {
                Mtx mtx;

                HSD_JObjMakeInstanceMtx(vmtx, jobj, mtx);
                HSD_JObjDispAll(jobj->child, mtx, trsp_mask, rendermode);
            }
        } else {
            if (jobj->flags & (trsp_mask << JOBJ_TRSP_SHIFT)) {
                HSD_JObjDisp(jobj, vmtx, trsp_mask, rendermode);
            }
            if (jobj->flags & (trsp_mask << JOBJ_TRSP_CHILD_SHIFT)) {
                for (jobj = jobj->child; jobj != NULL; jobj = jobj->next) {
                    HSD_JObjDispAll(jobj, vmtx, trsp_mask, rendermode);
                }
            }
        }
    }
}

static inline HSD_JObj* HSD_JObjLoadDescSub(HSD_JObjDesc* desc, HSD_JObj* parent)
{
    HSD_JObj* jobj;
    HSD_ClassInfo* info;

    if (desc == NULL) {
        return NULL;
    }
    if (desc->class_name == NULL || (info = HSD_ClassSearch(desc->class_name)) == NULL) {
        jobj = HSD_JObjAlloc();
    } else {
        jobj = hsdNew(info);
        HSD_ASSERT(981, jobj);
    }
    HSD_JOBJ_METHOD(jobj)->load(jobj, desc, parent);
    return jobj;
}

s32 HSD_JObjLoad(HSD_JObj* jobj, HSD_JObjDesc* desc, HSD_JObj* parent)
{
    HSD_SList* node;
    HSD_JObjDesc* child_desc;
    HSD_JObj* child;

    jobj->child = NULL;
    jobj->next = NULL;
    jobj->parent = NULL;

    jobj->flags |= desc->flags;

    if (jobj->flags & JOBJ_SPLINE) {
        jobj->u.spline = desc->u.spline;
    } else if (jobj->flags & JOBJ_PTCL) {
        jobj->u.ptcl = desc->u.ptcl;
        for (node = desc->u.ptcl; node != NULL; node = node->next) {
            node->data = (void*) ((u32) node->data | JOBJ_PTCL_PENDING);
        }
    } else {
        jobj->u.dobj = HSD_DObjLoadDesc(desc->u.dobj_desc);
    }

    jobj->robj = HSD_RObjLoad(desc->robj_desc);

    jobj->rotation.x = desc->rotation.x;
    jobj->rotation.y = desc->rotation.y;
    jobj->rotation.z = desc->rotation.z;
    jobj->scale = desc->scale;
    jobj->translate = desc->translate;

    PSMTXIdentity(jobj->mtx);
    jobj->scale_factor = NULL;

    if (desc->envelopemtx != NULL) {
        jobj->envelopemtx = HSD_MtxAlloc();
        memcpy(jobj->envelopemtx, desc->envelopemtx, sizeof(Mtx));
    }

    HSD_IDSet(NULL, (u32) desc, jobj);
    jobj->desc = desc;

    if (!(desc->flags & JOBJ_INSTANCE)) {
        for (child_desc = desc->child; child_desc != NULL; child_desc = child_desc->next) {
            child = HSD_JObjLoadDescSub(child_desc, jobj);
            if (child == NULL) {
                return -1;
            }
            HSD_JObjAppendChild(jobj, child);
        }
    }

    return 0;
}

HSD_JObj* HSD_JObjLoadDesc(HSD_JObjDesc* desc)
{
    HSD_JObj* jobj;

    jobj = HSD_JObjLoadDescSub(desc, NULL);
    HSD_JObjResolveRefsAll(jobj, desc);
    return jobj;
}

static HSD_JObj* jobj_root;

void HSD_JObjSetDefaultClass(HSD_ClassInfo* info)
{
    if (info != NULL) {
        HSD_ASSERT(735, hsdIsDescendantOf(info, &hsdJObj));
    }
    jobj_default_class = info;
}

void HSD_JObjSetRoot(HSD_JObj* root)
{
    HSD_ASSERT(743, jobj_root == NULL);
    jobj_root = root;
}

HSD_JObj* HSD_JObjGetRoot(void)
{
    HSD_ASSERT(749, jobj_root);
    return jobj_root;
}


static inline HSD_JObj* JObjGetByID(u32 id, u32* found)
{
    return HSD_IDGet(NULL, id, found);
}

static void HSD_JObjResolveRefs(HSD_JObj* jobj, HSD_JObjDesc* desc)
{
    BOOL has_dobj;

    if (jobj == NULL || desc == NULL) {
        return;
    }

    HSD_RObjResolveRefs(jobj->robj, desc->robj_desc);
    if (jobj->flags & JOBJ_INSTANCE) {
        HSD_JObjUnref(jobj->child);
        jobj->child = JObjGetByID((u32) desc->child, NULL);
        HSD_ASSERT(1119, jobj->child);
        HSD_ObjAddRef(HSD_OBJ(jobj->child));
    }
    has_dobj = (jobj->flags & (JOBJ_SPLINE | JOBJ_PTCL)) == 0;
    if (has_dobj) {
        HSD_DObjResolveRefsAll(jobj->u.dobj, desc->u.dobj_desc);
    }
}

void HSD_JObjResolveRefsAll(HSD_JObj* jobj, HSD_JObjDesc* desc)
{
    while (jobj != NULL && desc != NULL) {
        HSD_JObjResolveRefs(jobj, desc);
        if ((jobj->flags & JOBJ_INSTANCE) == 0) {
            HSD_JObjResolveRefsAll(jobj->child, desc->child);
        }
        jobj = jobj->next;
        desc = desc->next;
    }
}

void HSD_JObjUnref(HSD_JObj* jobj)
{
    if (jobj != NULL && HSD_ObjUnref(HSD_OBJ(jobj))) {
        if (HSD_ObjGetBiasedIndividualRefCount(&jobj->obj) < 0) {
            HSD_ObjDelete(jobj);
        } else {
            HSD_ObjAddRefIndividual(HSD_OBJ(jobj));
            HSD_JOBJ_METHOD(jobj)->release_child(jobj);
            if (HSD_ObjDecRefIndividual(&jobj->obj)) {
                HSD_ObjDelete(jobj);
            }
        }
    }
}

void HSD_ObjUnrefIndividual(HSD_Obj* obj)
{
    if (obj != NULL && HSD_ObjDecRefIndividual(obj)) {
        s32 ref_count = obj->ref_count == HSD_OBJ_NOREF ? -1 : obj->ref_count;
        if (ref_count < 0) {
            HSD_ObjDelete(obj);
        }
    }
}

HSD_JObj* HSD_JObjRemoveChild(HSD_JObj* jobj)
{
    HSD_JObj* child;
    HSD_JObj* next;
    HSD_JObj* prev;

    if (jobj == NULL) {
        return NULL;
    }

    child = jobj->child;
    if (child != NULL) {
        HSD_ASSERT(1227, child->next == NULL);
    }

    next = child != NULL ? child : jobj->next;

    prev = HSD_JObjGetPrev(jobj);
    if (prev != NULL) {
        prev->next = next;
    } else if (jobj->parent != NULL) {
        jobj->parent->child = next;
    }

    if (next != NULL && next == child) {
        next->next = jobj->next;
        next->parent = jobj->parent;
    }

    jobj->parent = NULL;
    jobj->child = NULL;
    jobj->next = NULL;

    HSD_JObjUnref(jobj);

    return child;
}

void HSD_JObjAppendChild(HSD_JObj* jobj, HSD_JObj* child)
{
    HSD_JObj* last;
    HSD_JObj* jp;
    u32 flags;

    if (jobj == NULL || child == NULL) {
        return;
    }
    if (child->parent != NULL) {
        OSReport("child should be a orphan.\n");
        HSD_AssertFail(__FILE__, 1362, "child->parent == NULL");
    }
    if (child->next != NULL) {
        OSReport("child should not have siblings");
        HSD_AssertFail(__FILE__, 1363, "child->next == NULL");
    }

    if (jobj->child == NULL) {
        jobj->child = child;
    } else {
        HSD_ASSERT(1369, !(jobj->flags & JOBJ_INSTANCE));
        last = jobj->child;
        while (last->next != NULL) {
            HSD_ASSERT(1372, last != child);
            last = last->next;
        }
        last->next = child;
    }

    child->parent = jobj;

    flags = ((child->flags << JOBJ_TRSP_PROPAGATE_SHIFT) | child->flags) & JOBJ_ROOT_FIELD;
    for (jp = jobj; jp != NULL; jp = jp->parent) {
        if ((flags & ~jp->flags) == 0) {
            break;
        }
        jp->flags |= flags;
    }
}

void HSD_JObjInsertAfter(HSD_JObj* sibling, HSD_JObj* jobj)
{
    HSD_JObj* parent;

    if (sibling == NULL || jobj == NULL) {
        return;
    }
    HSD_JObjDetach(jobj);
    jobj->parent = sibling->parent;
    jobj->next = sibling->next;
    sibling->next = jobj;

    if (sibling->parent != NULL) {
        u32 flags = ((jobj->flags << JOBJ_TRSP_PROPAGATE_SHIFT) | jobj->flags) & JOBJ_ROOT_FIELD;

        for (parent = sibling->parent; parent != NULL; parent = parent->parent) {
            if ((flags & ~parent->flags) == 0) {
                break;
            }
            parent->flags |= flags;
        }
    }
}

HSD_DObj* HSD_JObjGetDObj(HSD_JObj* jobj)
{
    if (jobj == NULL || !HSD_JObjHasDObj(jobj)) {
        return NULL;
    }
    return jobj->u.dobj;
}

u32 HSD_JObjGetFlags(HSD_JObj* jobj)
{
    if (jobj != NULL) {
        return jobj->flags;
    }
    return 0;
}

void HSD_JObjSetFlags(HSD_JObj* jobj, u32 flags)
{
    if (jobj != NULL) {
        if ((jobj->flags ^ flags) & JOBJ_CLASSICAL_SCALE) {
            HSD_JObjSetMtxDirty(jobj);
        }
        jobj->flags |= flags;
    }
}

void HSD_JObjSetFlagsAll(HSD_JObj* jobj, u32 flags)
{
    if (jobj) {
        HSD_JObjSetFlags(jobj, flags);
        if (!(jobj->flags & JOBJ_INSTANCE)) {
            HSD_JObj* child;

            for (child = jobj->child; child; child = child->next) {
                HSD_JObjSetFlagsAll(child, flags);
            }
        }
    }
}

void HSD_JObjClearFlags(HSD_JObj* jobj, u32 flags)
{
    if (jobj != NULL) {
        if ((jobj->flags ^ flags) & JOBJ_CLASSICAL_SCALE) {
            HSD_JObjSetMtxDirty(jobj);
        }
        jobj->flags &= ~flags;
    }
}

void HSD_JObjClearFlagsAll(HSD_JObj* jobj, u32 flags)
{
    if (jobj) {
        HSD_JObjClearFlags(jobj, flags);
        if (!(jobj->flags & JOBJ_INSTANCE)) {
            HSD_JObj* child;

            for (child = jobj->child; child; child = child->next) {
                HSD_JObjClearFlagsAll(child, flags);
            }
        }
    }
}

static void HSD_JObjSetMtxDirty(HSD_JObj* jobj)
{
    extern void HSD_JObjSetMtxDirtyAll(HSD_JObj*);

    if (jobj == NULL || HSD_JObjMtxIsDirty(jobj)) {
        return;
    }
    HSD_JObjSetMtxDirtyAll(jobj);
}

HSD_JObj* HSD_JObjAlloc(void)
{
    HSD_JObj* jobj = hsdNew(jobj_default_class != NULL ? jobj_default_class : &hsdJObj.info);

    HSD_ASSERT(2015, jobj);
    return jobj;
}

void HSD_JObjGetNbVertexAndPolygon(HSD_JObj* jobj, u32* nb_vertex, u32* nb_polygon)
{
    u32 total_vertex = 0;
    u32 total_polygon = 0;
    u32 vertex_count, polygon_count;
    HSD_JObj* child;

    if (jobj != NULL) {
        if (jobj->flags & JOBJ_INSTANCE) {
            HSD_JObjGetNbVertexAndPolygon(jobj->child, &total_vertex, &total_polygon);
        } else {
            if (!(jobj->flags & JOBJ_HIDDEN)) {
                BOOL has_dobj = (jobj->flags & (JOBJ_SPLINE | JOBJ_PTCL)) == 0;
                if (has_dobj) {
                    HSD_DObjGetNbVertexAndPolygon(jobj->u.dobj, &total_vertex, &total_polygon);
                }
            }
            for (child = jobj->child; child != NULL; child = child->next) {
                HSD_JObjGetNbVertexAndPolygon(child, &vertex_count, &polygon_count);
                total_vertex += vertex_count;
                total_polygon += polygon_count;
            }
        }
    }
    if (nb_vertex) {
        *nb_vertex = total_vertex;
    }
    if (nb_polygon) {
        *nb_polygon = total_polygon;
    }
}

static void PrintSRT(f32 x, f32 y, f32 z)
{
    OSReport("%g, ", x);
    OSReport("%g, ", y);
    OSReport("%g\n", z);
}

static void JObjPrintDebug(HSD_JObj* jobj, int depth, int index)
{
    HSD_JObj* child;
    Quaternion rot;
    Vec sca, tra;
    int i;

    for (i = 0; i < depth; ++i) {
        OSReport("\t");
    }
    OSReport("jobj[%d,%d]", depth, index);
    if (jobj->flags & JOBJ_SKELETON_ROOT) {
        OSReport("SKELETON_ROOT ");
    }
    if (jobj->flags & JOBJ_SKELETON) {
        OSReport("SKELETON ");
    }
    if (jobj->envelopemtx != NULL) {
        OSReport("ENVELOPE_MODEL ");
    }
    if ((jobj->flags & JOBJ_2BONE_FIELD) == JOBJ_2BONE_EFF) {
        OSReport("EFFECTOR ");
    }
    OSReport("  rot(L): ");
    PrintSRT(jobj->rotation.x, jobj->rotation.y, jobj->rotation.z);
    OSReport("  sca(L): ");
    PrintSRT(jobj->scale.x, jobj->scale.y, jobj->scale.z);
    OSReport("  tra(L): ");
    PrintSRT(jobj->translate.x, jobj->translate.y, jobj->translate.z);
    HSD_JObjSetupMatrix(jobj);
    HSD_MtxToEuler(jobj->mtx, &rot);
    HSD_MtxToScale(jobj->mtx, &sca);
    HSD_MtxGetTranslation(jobj->mtx, &tra);
    OSReport("  rot(G): ");
    PrintSRT(rot.x, rot.y, rot.z);
    OSReport("  sca(G): ");
    PrintSRT(sca.x, sca.y, sca.z);
    OSReport("  tra(G): ");
    PrintSRT(tra.x, tra.y, tra.z);
    if (!(jobj->flags & JOBJ_INSTANCE)) {
        i = 0;
        for (child = jobj->child; child != NULL; child = child->next) {
            JObjPrintDebug(child, depth + 1, i++);
        }
    }
}

void HSD_JObjSetCurrent(HSD_JObj* jobj)
{
    HSD_ObjAddRef(HSD_OBJ(jobj));
    HSD_JObjUnref(current_jobj);
    current_jobj = jobj;
}

HSD_JObj* HSD_JObjGetCurrent(void)
{
    return current_jobj;
}

static inline void HSD_JObjMake2BoneRootMtx(HSD_JObj* jobj)
{
    Vec scale = { 1.0f, 1.0f, 1.0f };
    f32 bend_scale;
    s32 invert = FALSE;
    f32 inv_plane_length;
    f32 inv_bend_length;
    f32 inv_axis_length;
    f32 scale_x;
    f32 raw_length;
    f32 len1;
    f32 len2 = 0.0f;
    HSD_JObj* mid = HSD_JObjFindBoneChild(jobj, JOBJ_2BONE_MID);
    Vec parent_pos = { 0.0f, 0.0f, 0.0f };
    Vec unit_z = { 0.0f, 0.0f, 1.0f };
    Vec axis_x;
    Vec diff;
    Vec axis_z;
    Vec bend_dir;
    Vec dir;
    Vec bend;
    Vec plane_normal;
    Mtx tmp_mtx;
    HSD_JObj* eff;
    HSD_RObj* robj;
    f32 twist;
    f32 dist2;
    f32 len1sq;
    f32 len2sq;
    f32 height_sq;
    f32 projection_ratio_sq;
    f32 along_scale;

    if (jobj->scale_factor != NULL) {
        scale = *jobj->scale_factor;
    }
    robj = HSD_RObjFind(jobj->robj, HSD_RObjType_FloatPair, HSD_RObjSubtype_Any);
    HSD_ASSERT(2140, robj);
    twist = robj->u.fvalue[HSD_RObjFloatPair_RootTwist];
    scale_x = scale.x;
    raw_length = robj->u.fvalue[HSD_RObjFloatPair_BoneLength];
    len1 = raw_length * scale_x;
    if (mid != NULL) {
        robj = HSD_RObjFind(mid->robj, HSD_RObjType_FloatPair, HSD_RObjSubtype_Any);
        HSD_ASSERT(2151, robj);
        len2 = scale.x * (robj->u.fvalue[HSD_RObjFloatPair_BoneLength] * mid->scale.x);
        invert = (robj->flags & HSD_RObjFloatPair_BendPositive) != 0;
        eff = HSD_JObjFindEff(mid);
    } else {
        eff = HSD_JObjFindEff(jobj);
    }
    if (eff == NULL) {
        return;
    }
    if (HSD_RObjFind(jobj->robj, HSD_RObjType_JObj, HSD_RObjJObjSubtype_BendReference) == NULL) {
        HSD_JObjUpdateMtxWithAnim(jobj);
    }
    if (jobj->parent != NULL) {
        HSD_MtxGetTranslation(jobj->parent->mtx, &parent_pos);
    }
    HSD_RObjGetAveragePosition(eff->robj, HSD_RObjJObjSubtype_TargetPosition, &eff->translate);
    PSVECSubtract(&eff->translate, &parent_pos, &diff);
    dist2 = PSVECDotProduct(&diff, &diff);
    if (dist2 > JOBJ_IK_MIN_DISTANCE_SQ) {
        dir = diff;
        if (HSD_RObjGetAveragePosition(jobj->robj, HSD_RObjJObjSubtype_BendReference, &bend) != 0) {
            PSVECSubtract(&bend, &parent_pos, &bend);
            if (0.0f != twist) {
                MTXRotAxisRad(tmp_mtx, &dir, twist);
                PSMTXMultVec(tmp_mtx, &bend, &bend);
            }
            PSVECCrossProduct(&dir, &bend, &plane_normal);
            PSVECCrossProduct(&plane_normal, &dir, &bend);
        } else {
            plane_normal.x = jobj->mtx[0][JOBJ_MTX_Z_AXIS];
            plane_normal.y = jobj->mtx[1][JOBJ_MTX_Z_AXIS];
            plane_normal.z = jobj->mtx[2][JOBJ_MTX_Z_AXIS];
            PSVECCrossProduct(&plane_normal, &dir, &bend);
            PSVECCrossProduct(&dir, &bend, &plane_normal);
        }
        inv_plane_length = HSD_SqrtfBits(1.0f / (JOBJ_IK_NORMALIZE_BIAS + PSVECDotProduct(&plane_normal, &plane_normal)));
        PSVECScale(&plane_normal, &axis_z, inv_plane_length);
        inv_bend_length = HSD_SqrtfBits(1.0f / (JOBJ_IK_NORMALIZE_BIAS + PSVECDotProduct(&bend, &bend)));
        PSVECScale(&bend, &bend_dir, inv_bend_length);
        len1sq = len1 * len1;
        len2sq = len2 * len2;
        height_sq = 0.25f * (2.0f * (len1sq + len2sq) - dist2
                      - (len1sq - len2sq) * (len1sq - len2sq) / dist2);
        if (height_sq < 0.0f) {
            height_sq = 0.0f;
        }
        projection_ratio_sq = (len1sq - height_sq) / dist2;
        along_scale = projection_ratio_sq * HSD_SqrtfBits(1.0f / (JOBJ_IK_NORMALIZE_BIAS + projection_ratio_sq));
        bend_scale = height_sq * HSD_SqrtfBits(1.0f / (JOBJ_IK_NORMALIZE_BIAS + height_sq));
    } else {
        along_scale = 0.0f;
        bend_scale = len1;
    }
    if (invert) {
        bend_scale = -bend_scale;
    }
    if ((len2sq - height_sq) < dist2) {
        PSVECScale(&diff, &axis_x, along_scale);
    } else {
        PSVECScale(&diff, &axis_x, -along_scale);
    }
    PSVECScale(&bend_dir, &bend, bend_scale);
    PSVECAdd(&axis_x, &bend, &axis_x);
    inv_axis_length = HSD_SqrtfBits(1.0f / (JOBJ_IK_NORMALIZE_BIAS + PSVECDotProduct(&axis_x, &axis_x)));
    PSVECScale(&axis_x, &axis_x, inv_axis_length);
    jobj->mtx[0][JOBJ_MTX_X_AXIS] = axis_x.x * scale.x;
    jobj->mtx[1][JOBJ_MTX_X_AXIS] = axis_x.y * scale.x;
    jobj->mtx[2][JOBJ_MTX_X_AXIS] = axis_x.z * scale.x;
    PSVECCrossProduct(&axis_z, &axis_x, &bend);
    jobj->mtx[0][JOBJ_MTX_Y_AXIS] = bend.x * scale.y;
    jobj->mtx[1][JOBJ_MTX_Y_AXIS] = bend.y * scale.y;
    jobj->mtx[2][JOBJ_MTX_Y_AXIS] = bend.z * scale.y;
    jobj->mtx[0][JOBJ_MTX_Z_AXIS] = axis_z.x * scale.z;
    jobj->mtx[1][JOBJ_MTX_Z_AXIS] = axis_z.y * scale.z;
    jobj->mtx[2][JOBJ_MTX_Z_AXIS] = axis_z.z * scale.z;
    jobj->mtx[0][JOBJ_MTX_TRANSLATION] = parent_pos.x;
    jobj->mtx[1][JOBJ_MTX_TRANSLATION] = parent_pos.y;
    jobj->mtx[2][JOBJ_MTX_TRANSLATION] = parent_pos.z;
}

static inline void HSD_JObjMake2BoneMidMtx(HSD_JObj* jobj)
{
    Vec scale = { 1.0f, 1.0f, 1.0f };
    Vec elbow;
    Vec pos;
    Vec axis_x;
    Vec y_axis;
    Vec z_axis;
    Vec src_x;
    Vec rot_axis;
    HSD_RObj* min_angle;
    HSD_RObj* max_angle;
    Mtx tmp_mtx;
    HSD_JObj* eff;
    HSD_RObj* robj;
    f32 inv_x_length;
    f32 inv_y_length;
    f32 parent_scale_x = 1.0f;
    f32 cos_angle;
    f32 angle;
    f32 unsigned_angle;

    eff = HSD_JObjFindEff(jobj);
    if (eff == NULL || jobj->parent == NULL) {
        return;
    }
    if (jobj->scale_factor != NULL) {
        scale = *jobj->scale_factor;
    }
    GetMtxColumn(jobj->parent->mtx, JOBJ_MTX_TRANSLATION, &pos);
    GetMtxColumn(jobj->parent->mtx, JOBJ_MTX_X_AXIS, &axis_x);
    inv_x_length = HSD_SqrtfBits(1.0f / (JOBJ_IK_NORMALIZE_BIAS + PSVECDotProduct(&axis_x, &axis_x)));
    PSVECScale(&axis_x, &axis_x, inv_x_length);
    if (jobj->parent->scale_factor != NULL) {
        parent_scale_x = jobj->parent->scale_factor->x;
    }
    robj = HSD_RObjFind(jobj->parent->robj, HSD_RObjType_FloatPair, HSD_RObjSubtype_Any);
    HSD_ASSERT(2309, robj);
    PSVECScale(&axis_x, &axis_x, robj->u.fvalue[HSD_RObjFloatPair_BoneLength] * parent_scale_x);
    PSVECAdd(&pos, &axis_x, &elbow);
    PSVECSubtract(&eff->translate, &elbow, &axis_x);
    inv_x_length = HSD_SqrtfBits(1.0f / (JOBJ_IK_NORMALIZE_BIAS + PSVECDotProduct(&axis_x, &axis_x)));
    PSVECScale(&axis_x, &axis_x, inv_x_length);
    min_angle = HSD_RObjFind(jobj->robj, HSD_RObjType_Float, HSD_RObjFloatSubtype_MinimumZRotation);
    max_angle = HSD_RObjFind(jobj->robj, HSD_RObjType_Float, HSD_RObjFloatSubtype_MaximumZRotation);
    if (min_angle != NULL || max_angle != NULL) {
        s32 clamped = FALSE;
        s32 bend_positive;
        HSD_RObj* robj = HSD_RObjFind(jobj->robj, HSD_RObjType_FloatPair, HSD_RObjSubtype_Any);
        HSD_ASSERT(2343, robj);
        bend_positive = (robj->flags & HSD_RObjFloatPair_BendPositive) != 0;
        GetMtxColumn(jobj->parent->mtx, JOBJ_MTX_X_AXIS, &src_x);
        PSVECNormalize(&src_x, &src_x);
        cos_angle = PSVECDotProduct(&src_x, &axis_x);
        if (cos_angle >= 1.0f) {
            unsigned_angle = 0.0f;
        } else if (cos_angle <= -1.0f) {
            unsigned_angle = HSD_PI_F;
        } else {
            unsigned_angle = acos(cos_angle);
        }
        angle = unsigned_angle;
        if (!bend_positive) {
            angle = -angle;
        }
        if (min_angle != NULL && angle < min_angle->u.scalar) {
            angle = min_angle->u.scalar;
            clamped = TRUE;
        } else if (max_angle != NULL && max_angle->u.scalar < angle) {
            angle = max_angle->u.scalar;
            clamped = TRUE;
        }
        if (clamped) {
            GetMtxColumn(jobj->parent->mtx, JOBJ_MTX_Z_AXIS, &rot_axis);
            MTXRotAxisRad(tmp_mtx, &rot_axis, angle);
            PSMTXMultVec(tmp_mtx, &src_x, &axis_x);
        }
    }
    GetMtxColumn(jobj->parent->mtx, JOBJ_MTX_Z_AXIS, &z_axis);
    PSVECCrossProduct(&z_axis, &axis_x, &y_axis);
    inv_y_length = HSD_SqrtfBits(1.0f / (JOBJ_IK_NORMALIZE_BIAS + PSVECDotProduct(&y_axis, &y_axis)));
    PSVECScale(&y_axis, &y_axis, inv_y_length);
    PSVECCrossProduct(&axis_x, &y_axis, &z_axis);
    jobj->mtx[0][JOBJ_MTX_X_AXIS] = axis_x.x * scale.x;
    jobj->mtx[1][JOBJ_MTX_X_AXIS] = axis_x.y * scale.x;
    jobj->mtx[2][JOBJ_MTX_X_AXIS] = axis_x.z * scale.x;
    jobj->mtx[0][JOBJ_MTX_Y_AXIS] = y_axis.x * scale.y;
    jobj->mtx[1][JOBJ_MTX_Y_AXIS] = y_axis.y * scale.y;
    jobj->mtx[2][JOBJ_MTX_Y_AXIS] = y_axis.z * scale.y;
    jobj->mtx[0][JOBJ_MTX_Z_AXIS] = z_axis.x * scale.z;
    jobj->mtx[1][JOBJ_MTX_Z_AXIS] = z_axis.y * scale.z;
    jobj->mtx[2][JOBJ_MTX_Z_AXIS] = z_axis.z * scale.z;
    jobj->mtx[0][JOBJ_MTX_TRANSLATION] = elbow.x;
    jobj->mtx[1][JOBJ_MTX_TRANSLATION] = elbow.y;
    jobj->mtx[2][JOBJ_MTX_TRANSLATION] = elbow.z;
}

static inline void HSD_JObjUpdateMtxWithAnim(HSD_JObj* jobj)
{
    if (jobj != NULL && jobj->robj != NULL) {
        HSD_RObjInterpret(jobj->robj, jobj, HSD_JOBJ_METHOD(jobj)->anim);
        if (HSD_JObjMtxIsDirty(jobj)) {
            HSD_JOBJ_METHOD(jobj)->make_mtx(jobj);
            jobj->flags &= ~JOBJ_MTX_DIRTY;
        }
    }
}

static inline void GetMtxColumn(MtxPtr mtx, enum JObjMtxColumn column, Vec* v)
{
    v->x = mtx[0][column];
    v->y = mtx[1][column];
    v->z = mtx[2][column];
}

static inline HSD_JObj* HSD_JObjFindBoneChild(HSD_JObj* jobj, u32 kind)
{
    HSD_JObj* child;

    for (child = jobj->child; child != NULL; child = child->next) {
        if ((child->flags & JOBJ_2BONE_FIELD) == kind) {
            return child;
        }
    }
    return NULL;
}

static inline HSD_JObj* HSD_JObjFindEff(HSD_JObj* jobj)
{
    HSD_JObj* eff = HSD_JObjFindBoneChild(jobj, JOBJ_2BONE_EFF);

    HSD_ASSERT(2093, eff);
    if (HSD_RObjFind(eff->robj, HSD_RObjType_JObj, HSD_RObjJObjSubtype_TargetPosition) != NULL) {
        return eff;
    }
    return NULL;
}

void HSD_JObjUpdateMtx(HSD_JObj* jobj)
{
    HSD_JObjInfo* info;

    info = HSD_JOBJ_METHOD(jobj);
    info->make_mtx(jobj);
    jobj->flags &= ~JOBJ_MTX_DIRTY;
    if (!(jobj->flags & JOBJ_USER_DEF_MTX)) {
        switch (jobj->flags & JOBJ_2BONE_FIELD) {
        case JOBJ_2BONE_ROOT:
            HSD_JObjMake2BoneRootMtx(jobj);
            break;
        case JOBJ_2BONE_MID:
            HSD_JObjMake2BoneMidMtx(jobj);
            break;
        case JOBJ_2BONE_EFF:
            {
                HSD_RObj* robj;
                HSD_JObj* parent;
                Vec elbow_pos;
                Vec pos;
                Vec axis_x;
                f32 x_scale;

                parent = jobj->parent;
                x_scale = 1.0f;
                if (parent != NULL) {
                    robj = HSD_RObjFind(parent->robj, HSD_RObjType_FloatPair, HSD_RObjSubtype_Any);
                    if (robj != NULL) {
                        pos.x = parent->mtx[0][JOBJ_MTX_TRANSLATION];
                        pos.y = parent->mtx[1][JOBJ_MTX_TRANSLATION];
                        pos.z = parent->mtx[2][JOBJ_MTX_TRANSLATION];
                        axis_x.x = parent->mtx[0][JOBJ_MTX_X_AXIS];
                        axis_x.y = parent->mtx[1][JOBJ_MTX_X_AXIS];
                        axis_x.z = parent->mtx[2][JOBJ_MTX_X_AXIS];
                        PSVECScale(
                            &axis_x, &axis_x,
                            HSD_SqrtfBits(1.0f / (JOBJ_IK_NORMALIZE_BIAS + PSVECDotProduct(&axis_x, &axis_x))));
                        if (parent->scale_factor != NULL) {
                            x_scale = parent->scale_factor->x;
                        }
                        PSVECScale(&axis_x, &axis_x, robj->u.fvalue[HSD_RObjFloatPair_BoneLength] * x_scale);
                        PSVECAdd(&pos, &axis_x, &elbow_pos);
                        jobj->mtx[0][JOBJ_MTX_TRANSLATION] = elbow_pos.x;
                        jobj->mtx[1][JOBJ_MTX_TRANSLATION] = elbow_pos.y;
                        jobj->mtx[2][JOBJ_MTX_TRANSLATION] = elbow_pos.z;
                    }
                }
            }
            break;
        default:
            if (jobj->robj != NULL) {
                HSD_JObjUpdateMtxWithAnim(jobj);
            }
            break;
        }
        jobj->flags &= ~JOBJ_MTX_DIRTY;
    }
}

void HSD_JObjSetMtxDirtyAll(HSD_JObj* jobj)
{
    jobj->flags |= JOBJ_MTX_DIRTY;
    if (jobj->flags & JOBJ_INSTANCE) {
        return;
    }
    for (jobj = jobj->child; jobj != NULL; jobj = jobj->next) {
        if (!(jobj->flags & JOBJ_MTX_INDEPEND_PARENT) && !HSD_JObjMtxIsDirty(jobj)) {
            HSD_JObjSetMtxDirtyAll(jobj);
        }
    }
}

void HSD_JObjSetPtclCallback(void (*callback)(s32, s32, s32, HSD_JObj*))
{
    ptcl_callback = callback;
}

void HSD_JObjSetUserCallback(void (*callback)(HSD_JObj* jobj, s32 id))
{
    user_callback = callback;
}

s32 HSD_JObjInitInstance(void* obj)
{
    s32 ret = hsdJObj.info.parent->init_instance(obj);

    if (ret >= 0) {
        HSD_JObj* jobj = obj;
        jobj->flags = JOBJ_MTX_DIRTY;
        jobj->scale.x = 1.0f;
        jobj->scale.y = 1.0f;
        jobj->scale.z = 1.0f;
        ret = 0;
    }
    return ret;
}

static inline HSD_JObj* HSD_JObjGetPrev(HSD_JObj* jobj)
{
    HSD_JObj* prev;

    if (jobj == NULL || jobj->parent == NULL) {
        return NULL;
    }
    if (jobj == jobj->parent->child) {
        return NULL;
    }
    for (prev = jobj->parent->child; prev != NULL; prev = prev->next) {
        if (prev->next == jobj) {
            return prev;
        }
    }
    HSD_ERR(1528, "can not find specified jobj. maybe jobj tree is broken.\n");
    return NULL;
}

static inline void HSD_JObjDetach(HSD_JObj* jobj)
{
    if (jobj != NULL) {
        HSD_JObj* next = jobj->next;
        HSD_JObj* prev;
        HSD_JObj* branch;
        HSD_JObj* child;
        u32 mask;

        if (jobj->parent != NULL) {
            if (jobj->parent->child == jobj) {
                jobj->parent->child = next;
            } else {
                prev = HSD_JObjGetPrev(jobj);
                HSD_ASSERT(1403, prev);
                prev->next = next;
            }

            for (branch = jobj->parent; branch != NULL; branch = branch->next) {
                mask = ~JOBJ_ROOT_FIELD;

                for (child = branch->child; child != NULL; child = child->next) {
                    mask |= ((child->flags << JOBJ_TRSP_PROPAGATE_SHIFT) | child->flags) & JOBJ_ROOT_FIELD;
                }
                if ((branch->flags & ~mask) == 0) {
                    break;
                }
                branch->flags &= mask;
            }

            jobj->parent = NULL;
        }
        jobj->next = NULL;
    }
}

static inline void HSD_JObjRemoveAll(HSD_JObj* child)
{
    HSD_JObj* next;
    HSD_JObj* prev;

    if (child != NULL) {
        if (child->parent != NULL) {
            prev = HSD_JObjGetPrev(child);
            if (prev != NULL) {
                prev->next = NULL;
            } else {
                child->parent->child = NULL;
            }
        }
        for (; child != NULL; child = next) {
            next = child->next;
            child->parent = NULL;
            child->next = NULL;
            HSD_JObjUnref(child);
        }
    }
}

void HSD_JObjReleaseChild(HSD_JObj* jobj)
{
    if (jobj->child != NULL) {
        if (jobj->flags & JOBJ_INSTANCE) {
            HSD_JObjUnref(jobj->child);
        } else {
            jobj->child->parent = NULL;
            HSD_JObjRemoveAll(jobj->child);
        }
        jobj->child = NULL;
    }

    if (jobj->parent != NULL) {
        HSD_JObjDetach(jobj);
    }

    if (HSD_JObjHasDObj(jobj) && jobj->u.dobj != NULL) {
        HSD_DObjRemoveAll(jobj->u.dobj);
        jobj->u.dobj = NULL;
    }
    if (jobj->robj != NULL) {
        HSD_RObjRelease(jobj->robj);
        jobj->robj = NULL;
    }
    if (jobj->aobj != NULL) {
        HSD_AObjRelease(jobj->aobj);
        jobj->aobj = NULL;
    }
}

void HSD_JObjRelease(void* obj)
{
    HSD_JObj* jobj = obj;

    HSD_JOBJ_METHOD(jobj)->release_child(jobj);
    if (HSD_IDGet(NULL, (u32) jobj->desc, NULL) == jobj) {
        HSD_IDRemove(NULL, (u32) jobj->desc);
    }
    if (jobj->scale_factor != NULL) {
        HSD_VecFree(jobj->scale_factor);
    }
    if (jobj->envelopemtx != NULL) {
        HSD_MtxFree(jobj->envelopemtx);
    }
    hsdJObj.info.parent->release(obj);
}

void HSD_JObjReset(HSD_ClassInfo* class_info)
{
    if (class_info == jobj_default_class) {
        jobj_default_class = NULL;
    }
    if (class_info == &hsdJObj.info) {
        jobj_callback_list = NULL;
        current_jobj = NULL;
    }
    hsdJObj.info.parent->reset(class_info);
}

void HSD_JObjInit(void)
{
    HSD_ClassInfoInit(&hsdJObj.info, &hsd_ObjInfo, "sysdolphin_base_library", "hsd_jobj",
                      sizeof(HSD_JObjInfo), sizeof(HSD_JObj));
    hsdJObj.info.init_instance = HSD_JObjInitInstance;
    hsdJObj.info.release = HSD_JObjRelease;
    hsdJObj.info.reset = HSD_JObjReset;
    hsdJObj.make_mtx = HSD_JObjMakeMtx;
    hsdJObj.make_pmtx = HSD_JObjMakePositionMtx;
    hsdJObj.disp = HSD_JObjDispSub;
    hsdJObj.load = HSD_JObjLoad;
    hsdJObj.release_child = HSD_JObjReleaseChild;
    hsdJObj.anim = HSD_JObjAnim;
}
