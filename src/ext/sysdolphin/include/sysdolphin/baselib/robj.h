#ifndef SYSDOLPHIN_BASELIB_ROBJ_H
#define SYSDOLPHIN_BASELIB_ROBJ_H

#include <dolphin/mtx.h>
#include <dolphin/types.h>

#include <sysdolphin/baselib/aobj.h>
#include <sysdolphin/baselib/object.h>

typedef struct _HSD_RObj HSD_RObj;
typedef struct _HSD_RObjDesc HSD_RObjDesc;
typedef struct _HSD_RObjAnimDesc HSD_RObjAnimDesc;
typedef struct _HSD_RValue HSD_RValue;
typedef struct _HSD_RValueDesc HSD_RValueDesc;
typedef struct _HSD_RValueNode HSD_RValueNode;
typedef struct _HSD_RValueNodeDesc HSD_RValueNodeDesc;

typedef f32 (*HSD_RValueEvalFunc)(f32* args);

typedef enum _HSD_RObjFlag {
    HSD_RObjFlag_Enable = 0x80000000,
    HSD_RObjFlag_TypeMask = 0x70000000,
    HSD_RObjFlag_SubtypeMask = 0x0FFFFFFF
} HSD_RObjFlag;

typedef enum _HSD_RObjType {
    HSD_RObjType_RValue = 0x00000000,
    HSD_RObjType_JObj = 0x10000000,
    HSD_RObjType_Float = 0x20000000,
    HSD_RObjType_Bytecode = 0x30000000,
    HSD_RObjType_FloatPair = 0x40000000
} HSD_RObjType;

static const u32 HSD_RObjSubtype_Any = 0;

typedef enum _HSD_RObjJObjSubtype {
    HSD_RObjJObjSubtype_TargetPosition = 1,
    HSD_RObjJObjSubtype_BendReference = 3
} HSD_RObjJObjSubtype;

typedef enum _HSD_RObjFloatSubtype {
    HSD_RObjFloatSubtype_None,
    HSD_RObjFloatSubtype_MinimumXRotation,
    HSD_RObjFloatSubtype_MaximumXRotation,
    HSD_RObjFloatSubtype_MinimumYRotation,
    HSD_RObjFloatSubtype_MaximumYRotation,
    HSD_RObjFloatSubtype_MinimumZRotation,
    HSD_RObjFloatSubtype_MaximumZRotation,
    HSD_RObjFloatSubtype_MinimumXTranslation,
    HSD_RObjFloatSubtype_MaximumXTranslation,
    HSD_RObjFloatSubtype_MinimumYTranslation,
    HSD_RObjFloatSubtype_MaximumYTranslation,
    HSD_RObjFloatSubtype_UNK11,
    HSD_RObjFloatSubtype_UNK12
} HSD_RObjFloatSubtype;

static const u32 HSD_RObjFloatPair_BendPositive = 1 << 2;

typedef enum _HSD_RObjFloatPairIndex {
    HSD_RObjFloatPair_BoneLength,
    HSD_RObjFloatPair_RootTwist
} HSD_RObjFloatPairIndex;

typedef enum _HSD_RObjTrack {
    HSD_RTrack_Enable = 1,
    HSD_RTrack_AxisX = 50,
    HSD_RTrack_AxisY = 51,
    HSD_RTrack_AxisZ = 52,
    HSD_RTrack_AveragePosition = 53,
    HSD_RTrack_ExtractSRT = 54,
    HSD_RTrack_ExtractRotation = 55,
    HSD_RTrack_Translate = 56,
    HSD_RTrack_Scale = 57
} HSD_RObjTrack;

typedef enum _HSD_RValueMask {
    HSD_RValueMask_RotX = 0x00000001,
    HSD_RValueMask_RotY = 0x00000002,
    HSD_RValueMask_RotZ = 0x00000004,
    HSD_RValueMask_Unused3 = 0x00000008,
    HSD_RValueMask_TransX = 0x00000010,
    HSD_RValueMask_TransY = 0x00000020,
    HSD_RValueMask_TransZ = 0x00000040,
    HSD_RValueMask_ScaleX = 0x00000080,
    HSD_RValueMask_ScaleY = 0x00000100,
    HSD_RValueMask_ScaleZ = 0x00000200,
    HSD_RValueMask_Unused10 = 0x00000400,
    HSD_RValueMask_Unused11 = 0x00000800,
    HSD_RValueMask_EulerX = 0x00010000,
    HSD_RValueMask_EulerY = 0x00020000,
    HSD_RValueMask_EulerZ = 0x00040000,
    HSD_RValueMask_MtxTransX = 0x00100000,
    HSD_RValueMask_MtxTransY = 0x00200000,
    HSD_RValueMask_MtxTransZ = 0x00400000,
    HSD_RValueMask_MtxScaleX = 0x00800000,
    HSD_RValueMask_MtxScaleY = 0x01000000,
    HSD_RValueMask_MtxScaleZ = 0x02000000
} HSD_RValueMask;

struct _HSD_RValueNode {
    HSD_RValueNode* next;
    u32 mask;
    HSD_JObj* jobj;
};

struct _HSD_RValue {
    union {
        HSD_RValueEvalFunc eval;
        u8* bytecode;
    } u;
    HSD_RValueNode* list;
    s32 nb_bits;
    u8 is_bytecode;
};

struct _HSD_RObj {
    HSD_RObj* next;
    u32 flags;
    union {
        HSD_JObj* jobj;
        HSD_RValue rvalue;
        f32 scalar;
        f32 fvalue[2];
    } u;
    HSD_AObj* aobj;
};

struct _HSD_RValueNodeDesc {
    u32 mask;
    u32 jobj;
};

struct _HSD_RValueDesc {
    union {
        HSD_RValueEvalFunc eval;
        u8* bytecode;
    } u;
    HSD_RValueNodeDesc* list;
};

struct _HSD_RObjDesc {
    HSD_RObjDesc* next;
    u32 flags;
    union {
        u32 jobj;
        f32 fvalue;
        f32* pfvalue;
        HSD_RValueDesc* rvalue;
    } u;
};

struct _HSD_RObjAnimDesc {
    HSD_RObjAnimDesc* next;
    HSD_AObjDesc* aobj;
};

static inline u32 HSD_RObjGetType(HSD_RObj* rp)
{
    return rp->flags & HSD_RObjFlag_TypeMask;
}

static inline u32 HSD_RObjGetSubType(HSD_RObj* rp)
{
    return rp->flags & HSD_RObjFlag_SubtypeMask;
}

void HSD_RObjResetArgBuffer(void);
f32 HSD_RValueEvalZero(f32* args);
void HSD_RValueEval(HSD_RValue* rvalue, u32 track, HSD_JObj* jobj, HSD_AObjUpdateCallback cb);
void HSD_RValueLoad(HSD_RValue* rvalue, HSD_RValueDesc* desc);
void HSD_RValueLoadBytecode(HSD_RValue* rvalue, HSD_RValueDesc* desc);
HSD_RValueNode* HSD_RValueLoadList(HSD_RValueNodeDesc* list);

HSD_RObj* HSD_RObjAlloc(void);
void HSD_RObjDebug(HSD_ObjAllocData* alloc, const char* label);
void HSD_RObjRelease(HSD_RObj* robj);
HSD_RObj* HSD_RObjLoad(HSD_RObjDesc* desc);
void HSD_RObjResolveRefs(HSD_RObj* robj, HSD_RObjDesc* desc);
void HSD_RObjAddAnim(HSD_RObj* robj, HSD_RObjAnimDesc* desc);
void HSD_RObjSetFrame(HSD_RObj* robj, f32 frame);
void HSD_RObjSetFrameWithFlag(HSD_RObj* robj, u32 flags, f32 frame);
void HSD_RObjRemoveAnim(HSD_RObj* robj);
void HSD_RObjInterpretAnim(HSD_RObj* robj);
void HSD_RObjInterpretAnimCallback(void* obj, s32 track, HSD_ObjData* value);
void HSD_RObjInterpret(HSD_RObj* robj, HSD_JObj* jobj, HSD_AObjUpdateCallback cb);
void HSD_RObjEvalBasis(HSD_RObj* robj, HSD_JObj* jobj, HSD_AObjUpdateCallback cb);
void HSD_RObjEvalAxis(HSD_RObj* robj, HSD_JObj* jobj, HSD_AObjUpdateCallback cb);
void HSD_RObjEvalClamp(HSD_RObj* robj, HSD_JObj* jobj, HSD_AObjUpdateCallback cb);
s32 HSD_RObjGetAveragePosition(HSD_RObj* robj, u32 subtype, Vec* out);
HSD_RObj* HSD_RObjFind(HSD_RObj* robj, u32 type, u32 subtype);
HSD_ObjAllocData* HSD_RObjGetAllocData(void);
HSD_ObjAllocData* HSD_RValueGetAllocData(void);
void HSD_RObjInit(void);

#endif
