#ifndef SYSDOLPHIN_BASELIB_OBJECT_H
#define SYSDOLPHIN_BASELIB_OBJECT_H

#include <dolphin/types.h>

#include <sysdolphin/baselib/class.h>
#include <sysdolphin/baselib/debug.h>

typedef struct _HSD_Obj {
    HSD_ClassInfo* class_info;
    u16 ref_count;
    u16 ref_count_individual;
} HSD_Obj;

#define HSD_OBJ(o) ((HSD_Obj*) (o))
#define HSD_OBJ_NOREF 0xFFFF
#define HSD_OBJ_USER_FLAGS 0x3FFFFFFF

static inline void HSD_ObjIncRef(HSD_Obj* o)
{
    o->ref_count++;
    HSD_ASSERT(93, HSD_OBJ(o)->ref_count != HSD_OBJ_NOREF);
}

static inline void HSD_ObjAddRef(HSD_Obj* o)
{
    if (o != NULL) {
        HSD_ObjIncRef(o);
    }
}

static inline BOOL HSD_ObjDecRefIndividual(HSD_Obj* o)
{
    BOOL no_individual_refs = o->ref_count_individual == 0;

    if (no_individual_refs) {
        return no_individual_refs;
    }
    o->ref_count_individual--;
    return o->ref_count_individual == 0;
}

static inline void HSD_ObjAddRefIndividual(HSD_Obj* o)
{
    o->ref_count_individual++;
    HSD_ASSERT(158, HSD_OBJ(o)->ref_count_individual != 0);
}

void HSD_ObjUnrefIndividual(HSD_Obj* obj);

static inline BOOL HSD_ObjUnref(HSD_Obj* obj)
{
    BOOL ret = obj->ref_count == HSD_OBJ_NOREF;
    if (ret) {
        return ret;
    }
    ret = obj->ref_count == 0;
    obj->ref_count--;
    return ret;
}

extern HSD_ClassInfo hsd_ObjInfo;

void HSD_ObjInit(void);

static inline void HSD_ObjDelete(void* obj)
{
    if (obj != NULL) {
        HSD_OBJ(obj)->class_info->release(obj);
        HSD_OBJ(obj)->class_info->destroy(obj);
    }
}

static inline s32 HSD_ObjGetBiasedIndividualRefCount(HSD_Obj* o)
{
    return o->ref_count_individual - 1;
}

#endif
