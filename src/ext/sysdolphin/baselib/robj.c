#include <string.h>

#include <sysdolphin/baselib/robj.h>

#include <dolphin/os.h>

#include <sysdolphin/baselib/bytecode.h>
#include <sysdolphin/baselib/id.h>
#include <sysdolphin/baselib/jobj.h>
#include <sysdolphin/baselib/math.h>
#include <sysdolphin/baselib/memory.h>
#include <sysdolphin/baselib/mtx.h>
#include <sysdolphin/baselib/util.h>

static HSD_ObjAllocData robj_alloc_data;
static HSD_ObjAllocData rvalue_alloc_data;

static u32 arg_buf_size;
static f32* arg_buf;

static s32 axis_tracks[3] = { HSD_RTrack_AxisX, HSD_RTrack_AxisY, HSD_RTrack_AxisZ };

#define RAD_TO_DEG 57.29578f
#define DEG_TO_RAD 0.017453292f

static void HSD_RObjResolveRValueNode(HSD_RValueNode* rvalue, HSD_RValueNodeDesc* entry);
static void HSD_RObjSetJObjTarget(HSD_RObj* robj, HSD_JObj* jobj);
static void HSD_RObjAddJObjRef(HSD_JObj* jobj);
static void HSD_RObjClearMem(void* ptr, u32 nitems);

void HSD_RObjInit(void)
{
    HSD_ObjAllocInit(&robj_alloc_data, sizeof(HSD_RObj), 4);
    HSD_ObjAllocInit(&rvalue_alloc_data, sizeof(HSD_RValueNode), 4);
}

HSD_ObjAllocData* HSD_RObjGetAllocData(void)
{
    return &robj_alloc_data;
}

HSD_ObjAllocData* HSD_RValueGetAllocData(void)
{
    return &rvalue_alloc_data;
}

HSD_RObj* HSD_RObjFind(HSD_RObj* robj, u32 type, u32 subtype)
{
    HSD_RObj* rp;

    if (robj == NULL) {
        return NULL;
    }

    for (rp = robj; rp != NULL; rp = rp->next) {
        u32 rp_type;

        if (!(rp->flags & HSD_RObjFlag_Enable)) {
            continue;
        }
        rp_type = rp->flags & HSD_RObjFlag_TypeMask;
        if (rp_type != type) {
            continue;
        }
        if (subtype == HSD_RObjSubtype_Any || HSD_RObjGetSubType(rp) == subtype) {
            return rp;
        }
    }
    return NULL;
}

void HSD_RObjInterpretAnimCallback(void* obj, s32 track, HSD_ObjData* value)
{
    HSD_RObj* robj = obj;

    if (robj == NULL) {
        return;
    }
    if (track != HSD_RTrack_Enable) {
        return;
    }

    if (value->fv >= 0.5) {
        robj->flags |= HSD_RObjFlag_Enable;
    } else {
        robj->flags &= ~HSD_RObjFlag_Enable;
    }
}

void HSD_RObjInterpretAnim(HSD_RObj* robj)
{
    HSD_RObj* rp;

    if (robj == NULL) {
        return;
    }

    for (rp = robj; rp != NULL; rp = rp->next) {
        if (rp != NULL) {
            HSD_AObjInterpret(rp->aobj, rp, HSD_RObjInterpretAnimCallback);
        }
    }
}

void HSD_RObjRemoveAnim(HSD_RObj* robj)
{
    if (robj == NULL) {
        return;
    }
    while (robj != NULL) {
        if (robj != NULL && robj->aobj != NULL) {
            HSD_AObjRelease(robj->aobj);
            robj->aobj = NULL;
        }
        robj = robj->next;
    }
}

void HSD_RObjSetFrameWithFlag(HSD_RObj* robj, u32 flags, f32 frame)
{
    if (robj == NULL) {
        return;
    }
    while (robj != NULL) {
        if (robj != NULL && robj->aobj != NULL && (flags & HSD_ANIM_FRAME_ROBJ)) {
            HSD_AObjSetFrame(robj->aobj, frame);
        }
        robj = robj->next;
    }
}

void HSD_RObjSetFrame(HSD_RObj* robj, f32 frame)
{
    if (robj == NULL) {
        return;
    }
    while (robj != NULL) {
        if (robj != NULL && robj->aobj != NULL) {
            HSD_AObjSetFrame(robj->aobj, frame);
        }
        robj = robj->next;
    }
}

void HSD_RObjAddAnim(HSD_RObj* robj, HSD_RObjAnimDesc* desc)
{
    HSD_RObj* rp;
    HSD_RObjAnimDesc* d;

    if (robj == NULL || desc == NULL) {
        return;
    }

    for (rp = robj, d = desc; rp != NULL && d != NULL; rp = rp->next, d = d->next) {
        if (rp != NULL && d != NULL) {
            if (rp->aobj != NULL) {
                HSD_AObjRelease(rp->aobj);
            }
            rp->aobj = HSD_AObjLoad(d->aobj);
        }
    }
}

s32 HSD_RObjGetAveragePosition(HSD_RObj* robj, u32 subtype, Vec* out)
{
    HSD_RObj* rp;
    Vec sum = { 0.0f, 0.0f, 0.0f };
    s32 count = 0;

    if (robj == NULL) {
        return count;
    }

    rp = robj;
    while (rp != NULL) {
        if ((rp->flags & HSD_RObjFlag_TypeMask) == HSD_RObjType_JObj && (rp->flags & HSD_RObjFlag_Enable) &&
            (rp == NULL ? 0 : HSD_RObjGetSubType(rp)) == subtype) {
            HSD_ASSERT(498, rp->u.jobj);
            HSD_JObjSetupMatrix(rp->u.jobj);
            sum.x += rp->u.jobj->mtx[0][3];
            sum.y += rp->u.jobj->mtx[1][3];
            sum.z += rp->u.jobj->mtx[2][3];
            count++;
        }
        rp = rp->next;
    }

    if (count != 0) {
        f32 inv = 1.0f / count;

        out->x = inv * sum.x;
        out->y = inv * sum.y;
        out->z = inv * sum.z;
    }
    return count;
}

static void HSD_RObjEmitBasis(HSD_JObj* jobj, Vec* avg1, Vec* ref_axis, Vec* scale, HSD_AObjUpdateCallback cb)
{
    Vec cross;
    HSD_ObjData basis;

    PSVECCrossProduct(avg1, ref_axis, &cross);

    PSVECScale(avg1, avg1, HSD_SqrtfBits(1.0f / (1e-10f + PSVECDotProduct(avg1, avg1))));
    PSVECScale(&cross, &cross, HSD_SqrtfBits(1.0f / (1e-10f + PSVECDotProduct(&cross, &cross))));
    PSVECCrossProduct(&cross, avg1, ref_axis);

    basis.p.x = avg1->x * scale->x;
    basis.p.y = avg1->y * scale->x;
    basis.p.z = avg1->z * scale->x;
    cb(jobj, HSD_RTrack_AxisX, &basis);

    basis.p.x = ref_axis->x * scale->y;
    basis.p.y = ref_axis->y * scale->y;
    basis.p.z = ref_axis->z * scale->y;
    cb(jobj, HSD_RTrack_AxisY, &basis);

    basis.p.x = cross.x * scale->z;
    basis.p.y = cross.y * scale->z;
    basis.p.z = cross.z * scale->z;
    cb(jobj, HSD_RTrack_AxisZ, &basis);

    cb(jobj, HSD_RTrack_ExtractRotation, NULL);
}

void HSD_RObjEvalBasis(HSD_RObj* robj, HSD_JObj* jobj, HSD_AObjUpdateCallback cb)
{
    Vec scale = { 1.0f, 1.0f, 1.0f };
    Vec ref_axis = { 0.0f, 1.0f, 0.0f };
    Vec avg1;
    Vec pos;
    HSD_JObj* obj = jobj;
    HSD_AObjUpdateCallback callback = cb;

    if (HSD_RObjGetAveragePosition(robj, 2, &avg1) == 0) {
        return;
    }

    pos.x = obj->mtx[0][3];
    pos.y = obj->mtx[1][3];
    pos.z = obj->mtx[2][3];
    PSVECSubtract(&avg1, &pos, &avg1);

    if (HSD_RObjGetAveragePosition(robj, HSD_RObjJObjSubtype_BendReference, &ref_axis) != 0) {
        PSVECSubtract(&ref_axis, &pos, &ref_axis);
    } else if (fabsf(1.0f - PSVECDotProduct(&avg1, &ref_axis)) < (f64) 1e-10f) {
        ref_axis.x = 0.0f;
        ref_axis.y = 0.0f;
        ref_axis.z = 1.0f;
    }

    if (obj->scale_factor != NULL) {
        scale = *obj->scale_factor;
    }

    HSD_RObjEmitBasis(obj, &avg1, &ref_axis, &scale, callback);
}

static inline f32 HSD_RObjGetAxisFactor(HSD_JObj* obj, Vec* axis, s32 i)
{
    f32 factor = VECMag(axis);

    if (factor > 1e-10f) {
        factor = 1.0f / factor;
    }
    factor *= HSD_SqrtfBits(obj->mtx[1][i] * obj->mtx[1][i] +
                            obj->mtx[0][i] * obj->mtx[0][i] +
                            obj->mtx[2][i] * obj->mtx[2][i]);
    return factor;
}

void HSD_RObjEvalAxis(HSD_RObj* robj, HSD_JObj* jobj, HSD_AObjUpdateCallback cb)
{
    HSD_JObj* target;
    s32 track;
    HSD_JObj* obj = jobj;
    Mtx mtx;
    HSD_ObjData axis;
    s32 i;

    HSD_ASSERT(630, obj);

    robj = HSD_RObjFind(robj, HSD_RObjType_JObj, 4);
    if (robj == NULL) {
        return;
    }

    target = HSD_JObjGetTarget(robj->u.jobj);
    HSD_JObjSetupMatrix(target);
    PSMTXCopy(target->mtx, mtx);

    for (i = 0; i < 3; i++) {
        f32 factor;

        axis.p.x = mtx[0][i];
        axis.p.y = mtx[1][i];
        axis.p.z = mtx[2][i];

        factor = HSD_RObjGetAxisFactor(obj, &axis.p, i);

        track = i;
        axis.p.x *= factor;
        axis.p.y *= factor;
        axis.p.z *= factor;

        cb(obj, axis_tracks[track], &axis);
    }

    cb(obj, HSD_RTrack_ExtractRotation, NULL);
}

void HSD_RObjEvalClamp(HSD_RObj* robj, HSD_JObj* obj, HSD_AObjUpdateCallback cb)
{
    HSD_RObj* rp;
    HSD_JObj* jobj = obj;
    BOOL applied;

    applied = FALSE;
    HSD_ASSERT(670, jobj);

    for (rp = robj; rp != NULL; rp = rp->next) {
        if (HSD_RObjGetType(rp) == HSD_RObjType_Float) {
            break;
        }
    }
    if (rp == NULL) {
        return;
    }

    for (rp = robj; rp != NULL; rp = rp->next) {
        if (HSD_RObjGetType(rp) == HSD_RObjType_Float) {
            switch (HSD_RObjGetSubType(rp)) {
            case HSD_RObjFloatSubtype_None:
                continue;
            case HSD_RObjFloatSubtype_MinimumXRotation:
                if (jobj->rotation.x < rp->u.scalar) {
                    jobj->rotation.x = rp->u.scalar;
                }
                break;
            case HSD_RObjFloatSubtype_MaximumXRotation:
                if (jobj->rotation.x > rp->u.scalar) {
                    jobj->rotation.x = rp->u.scalar;
                }
                break;
            case HSD_RObjFloatSubtype_MinimumYRotation:
                if (jobj->rotation.y < rp->u.scalar) {
                    jobj->rotation.y = rp->u.scalar;
                }
                break;
            case HSD_RObjFloatSubtype_MaximumYRotation:
                if (jobj->rotation.y > rp->u.scalar) {
                    jobj->rotation.y = rp->u.scalar;
                }
                break;
            case HSD_RObjFloatSubtype_MinimumZRotation:
                if (jobj->rotation.z < rp->u.scalar) {
                    jobj->rotation.z = rp->u.scalar;
                }
                break;
            case HSD_RObjFloatSubtype_MaximumZRotation:
                if (jobj->rotation.z > rp->u.scalar) {
                    jobj->rotation.z = rp->u.scalar;
                }
                break;
            case HSD_RObjFloatSubtype_MinimumXTranslation:
                if (jobj->translate.x < rp->u.scalar) {
                    jobj->translate.x = rp->u.scalar;
                }
                break;
            case HSD_RObjFloatSubtype_MaximumXTranslation:
                if (jobj->translate.x > rp->u.scalar) {
                    jobj->translate.x = rp->u.scalar;
                }
                break;
            case HSD_RObjFloatSubtype_MinimumYTranslation:
                if (jobj->translate.y < rp->u.scalar) {
                    jobj->translate.y = rp->u.scalar;
                }
                break;
            case HSD_RObjFloatSubtype_MaximumYTranslation:
                if (jobj->translate.y > rp->u.scalar) {
                    jobj->translate.y = rp->u.scalar;
                }
                break;
            case HSD_RObjFloatSubtype_UNK11:
                if (jobj->translate.y < rp->u.scalar) {
                    jobj->translate.y = rp->u.scalar;
                }
                break;
            case HSD_RObjFloatSubtype_UNK12:
                if (jobj->translate.y > rp->u.scalar) {
                    jobj->translate.y = rp->u.scalar;
                }
                break;
            default:
                continue;
            }
            applied = TRUE;
        }
    }

    if (applied) {
        HSD_JObjMakeMtx(jobj);
    }
}

void HSD_RObjInterpret(HSD_RObj* robj, HSD_JObj* jobj, HSD_AObjUpdateCallback cb)
{
    HSD_RObj* rp;
    HSD_ObjData position;

    if (robj == NULL) {
        return;
    }

    if (HSD_RObjGetAveragePosition(robj, HSD_RObjJObjSubtype_TargetPosition, &position.p) != 0) {
        cb(jobj, HSD_RTrack_AveragePosition, &position);
        cb(jobj, HSD_RTrack_Translate, NULL);
    }

    HSD_RObjEvalBasis(robj, jobj, cb);
    HSD_RObjEvalAxis(robj, jobj, cb);
    HSD_RObjEvalClamp(robj, jobj, cb);

    for (rp = robj; rp != NULL; rp = rp->next) {
        if (HSD_RObjGetType(rp) == HSD_RObjType_RValue && (rp->flags & HSD_RObjFlag_Enable)) {
            HSD_RValueEval(&rp->u.rvalue, HSD_RObjGetSubType(rp), jobj, cb);
        }
    }
}

void HSD_RObjResolveRefs(HSD_RObj* robj, HSD_RObjDesc* desc)
{
    while (robj != NULL && desc != NULL) {
        if (robj != NULL && desc != NULL) {
            switch (HSD_RObjGetType(robj)) {
            case HSD_RObjType_JObj:
                HSD_ObjUnrefIndividual((HSD_Obj*) robj->u.jobj);
                robj->u.jobj = HSD_IDGet(NULL, desc->u.jobj, NULL);
                HSD_ASSERT(816, robj->u.jobj);
                HSD_RObjAddJObjRef(robj->u.jobj);
                break;
            case HSD_RObjType_RValue: {
                HSD_RValueNode* rvalue = robj->u.rvalue.list;
                HSD_RValueNodeDesc* entry = desc->u.rvalue->list;

                if (entry == NULL) {
                    break;
                } else {
                    while (rvalue != NULL && entry->jobj != 0) {
                        if (rvalue != NULL && entry != NULL) {
                            HSD_RObjResolveRValueNode(rvalue, entry);
                            HSD_RObjAddJObjRef(rvalue->jobj);
                        }
                        rvalue = rvalue->next;
                        entry++;
                    }
                }
                break;
            }
            }
        }
        robj = robj->next;
        desc = desc->next;
    }
}

void HSD_RObjDebug(HSD_ObjAllocData* alloc, const char* label)
{
}

HSD_RObj* HSD_RObjLoad(HSD_RObjDesc* desc)
{
    if (desc != NULL) {
        HSD_RObj* robj = HSD_RObjAlloc();

        robj->next = HSD_RObjLoad(desc->next);
        robj->flags = desc->flags;

        switch (robj->flags & HSD_RObjFlag_TypeMask) {
        case HSD_RObjType_JObj:
            break;
        case HSD_RObjType_Float: {
            s32 subtype = robj->flags & HSD_RObjFlag_SubtypeMask;

            switch (subtype) {
            case HSD_RObjFloatSubtype_MinimumXRotation:
            case HSD_RObjFloatSubtype_MaximumXRotation:
            case HSD_RObjFloatSubtype_MinimumYRotation:
            case HSD_RObjFloatSubtype_MaximumYRotation:
            case HSD_RObjFloatSubtype_MinimumZRotation:
            case HSD_RObjFloatSubtype_MaximumZRotation:
                robj->u.scalar = desc->u.fvalue * DEG_TO_RAD;
                break;
            default:
                robj->u.scalar = desc->u.fvalue;
                break;
            }
            break;
        }
        case HSD_RObjType_RValue:
            HSD_RValueLoad(&robj->u.rvalue, desc->u.rvalue);
            break;
        case HSD_RObjType_Bytecode:
            HSD_RValueLoadBytecode(&robj->u.rvalue, desc->u.rvalue);
            robj->flags &= ~HSD_RObjFlag_TypeMask;
            break;
        case HSD_RObjType_FloatPair:
            robj->u.fvalue[HSD_RObjFloatPair_BoneLength] = desc->u.pfvalue[HSD_RObjFloatPair_BoneLength];
            robj->u.fvalue[HSD_RObjFloatPair_RootTwist] = desc->u.pfvalue[HSD_RObjFloatPair_RootTwist];
            break;
        default:
            HSD_ERR(893, "unexpected type of robj.\n");
            break;
        }
        return robj;
    }
    return NULL;
}

void HSD_RObjRelease(HSD_RObj* robj)
{
    while (robj != NULL) {
        HSD_RValueNode* next_node;
        HSD_RValueNode* node;
        HSD_RObj* next;

        next = robj->next;
        if (robj != NULL) {
            switch (HSD_RObjGetType(robj)) {
            case HSD_RObjType_JObj:
                HSD_ObjUnrefIndividual((HSD_Obj*) robj->u.jobj);
                break;
            case HSD_RObjType_RValue:
                for (node = robj->u.rvalue.list; node != NULL; node = next_node) {
                    next_node = node->next;
                    if (node != NULL) {
                        HSD_ObjUnrefIndividual((HSD_Obj*) node->jobj);
                        HSD_ObjFree(&rvalue_alloc_data, node);
                    }
                }
                break;
            }
            HSD_AObjRelease(robj->aobj);
            HSD_ObjFree(&robj_alloc_data, robj);
        }
        robj = next;
    }
}

HSD_RObj* HSD_RObjAlloc(void)
{
    HSD_RObj* new = HSD_ObjAlloc(&robj_alloc_data);

    HSD_RObjDebug(&robj_alloc_data, "robj: alloc");
    HSD_ASSERT(965, new);
    memset(new, 0, sizeof(HSD_RObj));
    return new;
}

static void HSD_RObjClearMem(void* ptr, u32 nitems)
{
    HSD_ASSERT(1005, (ptr && nitems) || !ptr);
    memset(ptr, 0, nitems);
}

void HSD_RValueEval(HSD_RValue* rvalue, u32 track, HSD_JObj* jobj, HSD_AObjUpdateCallback cb)
{
    HSD_RValueNode* node;
    f32* argp;
    Vec scale;
    s32 nb_bits;
    Quaternion euler;
    HSD_RValueNode* recount_node;
    s32 bit;
    HSD_ObjData value;

    if ((u32) (rvalue->nb_bits + 65536) == 65535) {
        nb_bits = 0;

        for (recount_node = rvalue->list; recount_node != NULL; recount_node = recount_node->next) {
            nb_bits += HSD_GetNbBits(recount_node->mask);
        }
        rvalue->nb_bits = nb_bits;
    }

    if (arg_buf == NULL) {
        if (arg_buf_size == 0) {
            arg_buf_size = 100;
        }
        arg_buf = HSD_Alloc(arg_buf_size * sizeof(f32));
    }

    if ((u32) arg_buf_size < (u32) rvalue->nb_bits) {
        OSReport("Number of argment of expression exceeds the argument buffer\n"
                 "size. (requested num of arg %d, allocated %d)\n",
                 rvalue->nb_bits, arg_buf_size);
        HSD_ERR(1051, "");
    }

    argp = arg_buf;
    for (node = rvalue->list; node != NULL; node = node->next) {
        HSD_JObj* jobj = node->jobj;

        HSD_ASSERT(1060, jobj);
        HSD_JObjSetupMatrix(node->jobj);

        for (bit = 1; bit != 0 && bit <= node->mask; bit <<= 1) {
            switch (node->mask & bit) {
            case HSD_RValueMask_RotX:
                *argp = jobj->rotation.x * RAD_TO_DEG;
                argp++;
                break;
            case HSD_RValueMask_RotY:
                *argp = jobj->rotation.y * RAD_TO_DEG;
                argp++;
                break;
            case HSD_RValueMask_RotZ:
                *argp = jobj->rotation.z * RAD_TO_DEG;
                argp++;
                break;
            case HSD_RValueMask_Unused3:
                break;
            case HSD_RValueMask_TransX:
                *argp = jobj->translate.x;
                argp++;
                break;
            case HSD_RValueMask_TransY:
                *argp = jobj->translate.y;
                argp++;
                break;
            case HSD_RValueMask_TransZ:
                *argp = jobj->translate.z;
                argp++;
                break;
            case HSD_RValueMask_ScaleX:
                *argp = jobj->scale.x;
                argp++;
                break;
            case HSD_RValueMask_ScaleY:
                *argp = jobj->scale.y;
                argp++;
                break;
            case HSD_RValueMask_ScaleZ:
                *argp = jobj->scale.z;
                argp++;
                break;
            case HSD_RValueMask_Unused10:
                break;
            case HSD_RValueMask_Unused11:
                break;
            case HSD_RValueMask_EulerX:
                HSD_MtxToEuler(jobj->mtx, &euler);
                *argp = euler.x * RAD_TO_DEG;
                argp++;
                break;
            case HSD_RValueMask_EulerY:
                HSD_MtxToEuler(jobj->mtx, &euler);
                *argp = euler.y * RAD_TO_DEG;
                argp++;
                break;
            case HSD_RValueMask_EulerZ:
                HSD_MtxToEuler(jobj->mtx, &euler);
                *argp = euler.z * RAD_TO_DEG;
                argp++;
                break;
            case HSD_RValueMask_MtxTransX:
                *argp = jobj->mtx[0][3];
                argp++;
                break;
            case HSD_RValueMask_MtxTransY:
                *argp = jobj->mtx[1][3];
                argp++;
                break;
            case HSD_RValueMask_MtxTransZ:
                *argp = jobj->mtx[2][3];
                argp++;
                break;
            case HSD_RValueMask_MtxScaleX:
                HSD_MtxToScale(jobj->mtx, &scale);
                *argp = scale.x;
                argp++;
                break;
            case HSD_RValueMask_MtxScaleY:
                HSD_MtxToScale(jobj->mtx, &scale);
                *argp = scale.y;
                argp++;
                break;
            case HSD_RValueMask_MtxScaleZ:
                HSD_MtxToScale(jobj->mtx, &scale);
                *argp = scale.z;
                argp++;
                break;
            }
        }
    }

    if (rvalue->is_bytecode) {
        value.fv = HSD_EvalBytecode(rvalue->u.bytecode, arg_buf, rvalue->nb_bits);
    } else {
        value.fv = rvalue->u.eval(arg_buf);
    }

    if ((track - 1 <= 1) || track == 3) {
        value.fv = DEG_TO_RAD * value.fv;
    }

    cb(jobj, track, &value);
}

f32 HSD_RValueEvalZero(f32* args)
{
    return 0.0f;
}

static inline HSD_RValueNode* HSD_RValueNodeCreate(void)
{
    HSD_RValueNode* rvalue = HSD_ObjAlloc(&rvalue_alloc_data);

    HSD_ASSERT(1157, rvalue);
    memset(rvalue, 0, sizeof(HSD_RValueNode));
    return rvalue;
}

HSD_RValueNode* HSD_RValueLoadList(HSD_RValueNodeDesc* desc)
{
    HSD_RValueNode* list = NULL;
    HSD_RValueNode** ppnode = &list;

    if (desc == NULL) {
        return NULL;
    }

    while (desc->jobj != 0) {
        *ppnode = HSD_RValueNodeCreate();
        (*ppnode)->mask = desc->mask;
        desc++;
        ppnode = &(*ppnode)->next;
    }
    return list;
}

void HSD_RValueLoad(HSD_RValue* rvalue, HSD_RValueDesc* desc)
{
    memset(rvalue, 0, sizeof(HSD_RValue));
    if (desc == NULL) {
        return;
    }

    if (desc->u.eval != NULL) {
        rvalue->u.eval = desc->u.eval;
    } else {
        rvalue->u.eval = HSD_RValueEvalZero;
    }
    rvalue->list = HSD_RValueLoadList(desc->list);
    rvalue->nb_bits = -1;
}

void HSD_RValueLoadBytecode(HSD_RValue* rvalue, HSD_RValueDesc* desc)
{
    memset(rvalue, 0, sizeof(HSD_RValue));
    if (desc == NULL) {
        return;
    }

    if (desc->u.bytecode != NULL) {
        rvalue->u.bytecode = desc->u.bytecode;
    } else {
        rvalue->u.bytecode = NULL;
    }
    rvalue->list = HSD_RValueLoadList(desc->list);
    rvalue->nb_bits = -1;
    rvalue->is_bytecode = 1;
}

void HSD_RObjResetArgBuffer(void)
{
    if (HSD_IsHeapMem(arg_buf)) {
        arg_buf = NULL;
        arg_buf_size = 0;
    }
}

static inline HSD_JObj* HSD_RObjResolveJObj(HSD_JObj* jobj, HSD_RValueNodeDesc* entry)
{
    HSD_ObjUnrefIndividual((HSD_Obj*) jobj);
    return HSD_IDGet(NULL, entry->jobj, NULL);
}

static void HSD_RObjResolveRValueNode(HSD_RValueNode* rvalue, HSD_RValueNodeDesc* entry)
{
    rvalue->jobj = HSD_RObjResolveJObj(rvalue->jobj, entry);
    HSD_ASSERT(1266, rvalue->jobj);
}

static void HSD_RObjSetJObjTarget(HSD_RObj* robj, HSD_JObj* jobj)
{
    if (HSD_RObjGetType(robj) != HSD_RObjType_JObj) {
        HSD_ERR(1280, "constraint only support jobj target.\n");
    }
    robj->u.jobj = jobj;
}

static void HSD_RObjAddJObjRef(HSD_JObj* jobj)
{
    if (jobj != NULL) {
        HSD_ObjAddRefIndividual((HSD_Obj*) jobj);
    }
}
