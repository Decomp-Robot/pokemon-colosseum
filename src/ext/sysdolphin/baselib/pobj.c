#include <dolphin/types.h>

#include <sysdolphin/baselib/aobj.h>
#include <sysdolphin/baselib/pobj.h>

static inline void HSD_PObjReqAnim(HSD_PObj* pobj, u32 flags, f32 frame)
{
    if (pobj != NULL) {
        if ((flags & HSD_ANIM_FRAME_POBJ) != 0) {
            HSD_AObjSetFrame(pobj->aobj, frame);
        }
    }
}

void HSD_PObjReqAnimAllByFlags(HSD_PObj* pobj, u32 flags, f32 frame)
{
    HSD_PObj* cur;

    if (pobj == NULL) {
        return;
    }
    cur = pobj;
    while (cur != NULL) {
        HSD_PObjReqAnim(cur, flags, frame);
        cur = cur->next;
    }
}

static inline void HSD_PObjAddAnim(HSD_PObj* pobj, HSD_PObjAnim* anim)
{
    if (pobj != NULL) {
        if (pobj->aobj != NULL) {
            HSD_AObjRelease(pobj->aobj);
        }
        pobj->aobj = HSD_AObjLoad(anim->aobj_desc);
    }
}

void HSD_PObjAddAnimAll(HSD_PObj* pobj, HSD_PObjAnim* anim)
{
    HSD_PObj* cur;
    HSD_PObjAnim* cur_anim;

    if (pobj == NULL || anim == NULL) {
        return;
    }
    cur = pobj;
    cur_anim = anim;
    while (cur != NULL) {
        HSD_PObjAddAnim(cur, cur_anim);
        cur = cur->next;
        cur_anim = cur_anim != NULL ? cur_anim->next : NULL;
    }
}
