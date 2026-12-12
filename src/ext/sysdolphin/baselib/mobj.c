#include <string.h>

#include <dolphin/types.h>

#include <sysdolphin/baselib/class.h>
#include <sysdolphin/baselib/debug.h>
#include <sysdolphin/baselib/mobj.h>

HSD_TObj* hsdMObjTObjList;
HSD_TObj* hsdMObjCurrentTObj;
HSD_MObj* hsdMObjCurrent;
HSD_ClassInfo* hsdMObjDefaultClass;

u8 hsdMObjOpaqueAlpha[8] = { 255 };

HSD_MObjInfo hsdMObj = { { HSD_MObjInit } };

static HSD_MObj* HSD_MObjAlloc(HSD_ClassInfo* class_info);
static HSD_Mat* HSD_MatAlloc(void);

void HSD_MObjAddAnim(HSD_MObj* mobj, HSD_MObjAnimDesc* desc)
{
    if (mobj != NULL && desc != NULL) {
        if (mobj->aobj != NULL) {
            HSD_AObjRelease(mobj->aobj);
        }
        mobj->aobj = HSD_AObjLoad(desc->aobj_desc);
        HSD_TObjAddAnimAll(mobj->tobj, desc->tobj_anim);
    }
}

void HSD_MObjReqAnimByFlags(HSD_MObj* mobj, u32 flags, f32 frame)
{
    if (mobj != NULL) {
        if ((flags & HSD_ANIM_FRAME_MOBJ) != 0) {
            HSD_AObjSetFrame(mobj->aobj, frame);
        }
        HSD_TObjReqAnimAllByFlags(mobj->tobj, flags, frame);
    }
}

void HSD_MObjSetParam(void* obj, s32 track, HSD_ObjData* value)
{
    HSD_MObj* mobj;

    mobj = (HSD_MObj*)obj;
    if (mobj == NULL) {
        return;
    }
    switch (track) {
    case HSD_MOBJ_TRACK_NONE:
        break;
    case HSD_MOBJ_TRACK_DIFFUSE_R: {
        f32 r;

        if (mobj->mat == NULL) {
            return;
        }
        r = value->fv;
        if (r <= 0.0f) {
            r = 0.0f;
        } else if (r >= 1.0f) {
            r = 1.0f;
        }
        mobj->mat->diffuse.r = 255.0f * r;
        break;
    }
    case HSD_MOBJ_TRACK_DIFFUSE_G: {
        f32 g;

        if (mobj->mat == NULL) {
            return;
        }
        g = value->fv;
        if (g <= 0.0f) {
            g = 0.0f;
        } else if (g >= 1.0f) {
            g = 1.0f;
        }
        mobj->mat->diffuse.g = 255.0f * g;
        break;
    }
    case HSD_MOBJ_TRACK_DIFFUSE_B: {
        f32 b;

        if (mobj->mat == NULL) {
            return;
        }
        b = value->fv;
        if (b <= 0.0f) {
            b = 0.0f;
        } else if (b >= 1.0f) {
            b = 1.0f;
        }
        mobj->mat->diffuse.b = 255.0f * b;
        break;
    }
    case HSD_MOBJ_TRACK_SPECULAR_R: {
        f32 r;

        if (mobj->mat == NULL) {
            return;
        }
        r = value->fv;
        if (r <= 0.0f) {
            r = 0.0f;
        } else if (r >= 1.0f) {
            r = 1.0f;
        }
        mobj->mat->specular.r = 255.0f * r;
        break;
    }
    case HSD_MOBJ_TRACK_SPECULAR_G: {
        f32 g;

        if (mobj->mat == NULL) {
            return;
        }
        g = value->fv;
        if (g <= 0.0f) {
            g = 0.0f;
        } else if (g >= 1.0f) {
            g = 1.0f;
        }
        mobj->mat->specular.g = 255.0f * g;
        break;
    }
    case HSD_MOBJ_TRACK_SPECULAR_B: {
        f32 b;

        if (mobj->mat == NULL) {
            return;
        }
        b = value->fv;
        if (b <= 0.0f) {
            b = 0.0f;
        } else if (b >= 1.0f) {
            b = 1.0f;
        }
        mobj->mat->specular.b = 255.0f * b;
        break;
    }
    case HSD_MOBJ_TRACK_ALPHA: {
        f32 alpha;

        if (mobj->mat == NULL) {
            return;
        }
        alpha = 1.0f - value->fv;
        if (alpha <= 0.0f) {
            alpha = 0.0f;
        } else if (alpha >= 1.0f) {
            alpha = 1.0f;
        }
        mobj->mat->alpha = alpha;
        break;
    }
    case HSD_MOBJ_TRACK_AMBIENT_R: {
        f32 r;

        if (mobj->mat == NULL) {
            return;
        }
        r = value->fv;
        if (r <= 0.0f) {
            r = 0.0f;
        } else if (r >= 1.0f) {
            r = 1.0f;
        }
        mobj->mat->ambient.r = 255.0f * r;
        break;
    }
    case HSD_MOBJ_TRACK_AMBIENT_G: {
        f32 g;

        if (mobj->mat == NULL) {
            return;
        }
        g = value->fv;
        if (g <= 0.0f) {
            g = 0.0f;
        } else if (g >= 1.0f) {
            g = 1.0f;
        }
        mobj->mat->ambient.g = 255.0f * g;
        break;
    }
    case HSD_MOBJ_TRACK_AMBIENT_B: {
        f32 b;

        if (mobj->mat == NULL) {
            return;
        }
        b = value->fv;
        if (b <= 0.0f) {
            b = 0.0f;
        } else if (b >= 1.0f) {
            b = 1.0f;
        }
        mobj->mat->ambient.b = 255.0f * b;
        break;
    }
    case HSD_MOBJ_TRACK_PE_REF0: {
        f32 ref0;

        if (mobj->pe == NULL) {
            return;
        }
        ref0 = value->fv;
        if (ref0 <= 0.0f) {
            ref0 = 0.0f;
        } else if (ref0 >= 1.0f) {
            ref0 = 1.0f;
        }
        mobj->pe->ref0 = 255.0f * ref0;
        break;
    }
    case HSD_MOBJ_TRACK_PE_REF1: {
        f32 ref1;

        if (mobj->pe == NULL) {
            return;
        }
        ref1 = value->fv;
        if (ref1 <= 0.0f) {
            ref1 = 0.0f;
        } else if (ref1 >= 1.0f) {
            ref1 = 1.0f;
        }
        mobj->pe->ref1 = 255.0f * ref1;
        break;
    }
    case HSD_MOBJ_TRACK_PE_DST_ALPHA: {
        f32 dstAlpha;

        if (mobj->pe == NULL) {
            return;
        }
        dstAlpha = value->fv;
        if (dstAlpha <= 0.0f) {
            dstAlpha = 0.0f;
        } else if (dstAlpha >= 1.0f) {
            dstAlpha = 1.0f;
        }
        mobj->pe->dstAlpha = 255.0f * dstAlpha;
        break;
    }
    }
}

void HSD_MObjAnim(HSD_MObj* mobj)
{
    if (mobj != NULL) {
        HSD_AObjInterpret(mobj->aobj, mobj, ((HSD_MObjInfo*)mobj->parent.class_info)->anim);
        HSD_TObjAnimAll(mobj->tobj);
    }
}

s32 HSD_MObjLoad(HSD_MObj* mobj, HSD_MObjDesc* desc)
{
    HSD_Mat* mat;

    mobj->rendermode = desc->rendermode;
    mobj->tobj = HSD_TObjLoadDesc(desc->tobj_desc);
    mobj->mat = HSD_MatAlloc();
    memcpy(mobj->mat, desc->mat_desc, sizeof(HSD_Mat));
    mobj->rendermode |= HSD_MOBJ_RENDER_CURRENT_TOBJ;
    if (desc->pe_desc != NULL) {
        mobj->pe = HSD_ClassAlloc(sizeof(HSD_PEDesc));
        memcpy(mobj->pe, desc->pe_desc, sizeof(HSD_PEDesc));
    }
    mobj->aobj = NULL;
    return 0;
}

void HSD_MObjSetDefaultClass(HSD_ClassInfo* info)
{
    if (info != NULL && !hsdIsDescendantOf(info, &hsdMObj.info)) {
        HSD_AssertFail(__FILE__, 334, "hsdIsDescendantOf(info, &hsdMObj)");
    }
    hsdMObjDefaultClass = info;
}

HSD_MObj* HSD_MObjLoadDesc(HSD_MObjDesc* desc)
{
    HSD_ClassInfo* info;
    HSD_TObj* tobj;
    HSD_TObj** next;
    HSD_MObj* mobj;

    if (desc != NULL) {
        if (desc->class_name == NULL || (info = HSD_ClassSearch(desc->class_name)) == NULL) {
            mobj = HSD_MObjAlloc(hsdMObjDefaultClass != NULL ? hsdMObjDefaultClass : &hsdMObj.info);
        } else {
            mobj = hsdNew(info);
            HSD_ASSERT(373, mobj);
        }
        ((HSD_MObjInfo*)mobj->parent.class_info)->load(mobj, desc);
        next = NULL;
        if (mobj != NULL) {
            if (mobj->tevdesc != NULL) {
                HSD_TevDescFree(mobj->tevdesc);
                mobj->tevdesc = NULL;
            }
            if (mobj->texp != NULL) {
                HSD_TExpFreeList(mobj->texp, HSD_TEXP_TYPE_ALL, TRUE);
                mobj->texp = NULL;
            }
            tobj = mobj->tobj;
            if ((mobj->rendermode & HSD_MOBJ_RENDER_TOBJ_LIST) != 0 && hsdMObjTObjList != NULL) {
                next = &tobj;
                while (*next != NULL) {
                    next = &(*next)->next;
                }
                *next = hsdMObjTObjList;
            }
            if ((mobj->rendermode & HSD_MOBJ_RENDER_CURRENT_TOBJ) != 0 &&
                hsdMObjCurrentTObj != NULL && hsdMObjCurrentTObj->imagedesc != NULL) {
                hsdMObjCurrentTObj->next = tobj;
                tobj = hsdMObjCurrentTObj;
            }
            HSD_TExpGetStageCount(tobj);
            HSD_TevDescBuild(
                ((HSD_MObjInfo*)mobj->parent.class_info)->make_texp(mobj, tobj, &mobj->texp),
                &mobj->tevdesc, &mobj->texp);
            if (next != NULL) {
                *next = NULL;
            }
        }
        return mobj;
    }
    return NULL;
}

HSD_TExp* HSD_MObjMakeTExp(HSD_MObj* mobj, HSD_TObj* tobj, HSD_TExp** list)
{
    HSD_TExp* texp;
    HSD_TObj* cur;
    HSD_TObj* last;
    HSD_TExp* texid;
    HSD_TExp* texp_color;
    HSD_TExp* texp_specular;
    HSD_TExp* texp_final;
    HSD_TExp* texp_alpha;
    s32 diffuse;
    u32 flags;
    s32 blend;

    last = NULL;
    flags = 0;
    HSD_ASSERT(395, list);
    *list = NULL;
    for (cur = tobj; cur != NULL; cur = cur->next) {
        if ((cur->flags & HSD_TOBJ_COORD_MASK) == HSD_TOBJ_COORD_TOON) {
            last = cur;
        }
    }
    diffuse = mobj->rendermode & HSD_MOBJ_DIFFUSE_COLOR_TEXTURE;
    if (diffuse == 0) {
        diffuse = HSD_MOBJ_DIFFUSE_COLOR;
    }
    blend = mobj->rendermode & HSD_MOBJ_TEXBLEND_MASK;
    if (blend == 0) {
        blend = diffuse << HSD_MOBJ_TEXBLEND_SHIFT;
    }
    texp = HSD_TExpNew(list);
    if ((mobj->rendermode & HSD_MOBJ_RENDER_ANIM_FRAME) != 0) {
        switch (diffuse) {
        case HSD_MOBJ_DIFFUSE_TEXTURE:
            HSD_TExpSetColor(texp, GX_TEV_ADD, GX_TB_ZERO, GX_CS_SCALE_1, GX_TRUE);
            HSD_TExpSetRasStages(texp, HSD_TE_0, NULL, HSD_TE_0, NULL, HSD_TE_0, NULL, HSD_TE_1,
                                 NULL);
            break;
        default:
            texid = HSD_TExpFindTexID(&mobj->mat->specular, HSD_TE_RGB, HSD_TE_U8, list);
            HSD_TExpSetColor(texp, GX_TEV_ADD, GX_TB_ZERO, GX_CS_SCALE_1, GX_TRUE);
            HSD_TExpSetRasStages(texp, HSD_TE_0, NULL, HSD_TE_0, NULL, HSD_TE_0, NULL, HSD_TE_RGB,
                                 texid);
            break;
        }
        switch (blend) {
        case HSD_MOBJ_TEXBLEND_TRANSLUCENT:
            texid = HSD_TExpFindTexID(hsdMObjOpaqueAlpha, HSD_TE_X, HSD_TE_U8, list);
            HSD_TExpSetAlpha(texp, GX_TEV_ADD, GX_TB_ZERO, GX_CS_SCALE_1, GX_TRUE);
            HSD_TExpSetTevStages(texp, HSD_TE_0, NULL, HSD_TE_0, NULL, HSD_TE_0, NULL, HSD_TE_X,
                                 texid);
            break;
        default:
            texid = HSD_TExpFindTexID(&mobj->mat->alpha, HSD_TE_X, HSD_TE_F32, list);
            HSD_TExpSetAlpha(texp, GX_TEV_ADD, GX_TB_ZERO, GX_CS_SCALE_1, GX_TRUE);
            HSD_TExpSetTevStages(texp, HSD_TE_0, NULL, HSD_TE_0, NULL, HSD_TE_0, NULL, HSD_TE_X,
                                 texid);
            break;
        }
    } else {
        switch (diffuse) {
        case HSD_MOBJ_DIFFUSE_COLOR:
            texid = HSD_TExpFindTexID(&mobj->mat->specular, HSD_TE_RGB, HSD_TE_U8, list);
            HSD_TExpSetColor(texp, GX_TEV_ADD, GX_TB_ZERO, GX_CS_SCALE_1, GX_TRUE);
            HSD_TExpSetRasStages(texp, HSD_TE_0, NULL, HSD_TE_0, NULL, HSD_TE_0, NULL, HSD_TE_RGB,
                                 texid);
            break;
        case HSD_MOBJ_DIFFUSE_TEXTURE:
            HSD_TExpSetTexID(texp, last, GX_COLOR0A0);
            HSD_TExpSetColor(texp, GX_TEV_ADD, GX_TB_ZERO, GX_CS_SCALE_1, GX_TRUE);
            HSD_TExpSetRasStages(texp, HSD_TE_0, NULL, HSD_TE_0, NULL, HSD_TE_0, NULL, HSD_TE_RGB,
                                 last != NULL ? HSD_TEXP_TEX : HSD_TEXP_RAS);
            break;
        default:
            texid = HSD_TExpFindTexID(&mobj->mat->specular, HSD_TE_RGB, HSD_TE_U8, list);
            HSD_TExpSetTexID(texp, last, GX_COLOR0A0);
            HSD_TExpSetColor(texp, GX_TEV_ADD, GX_TB_ZERO, GX_CS_SCALE_1, GX_TRUE);
            HSD_TExpSetRasStages(texp, HSD_TE_RGB, last != NULL ? HSD_TEXP_TEX : HSD_TEXP_RAS,
                                 HSD_TE_0, NULL, HSD_TE_0, NULL, HSD_TE_RGB, texid);
            break;
        }
        switch (blend) {
        case HSD_MOBJ_TEXBLEND_MODE1:
            texid = HSD_TExpFindTexID(&mobj->mat->alpha, HSD_TE_X, HSD_TE_F32, list);
            HSD_TExpSetAlpha(texp, GX_TEV_ADD, GX_TB_ZERO, GX_CS_SCALE_1, GX_TRUE);
            HSD_TExpSetTevStages(texp, HSD_TE_0, NULL, HSD_TE_0, NULL, HSD_TE_0, NULL, HSD_TE_X,
                                 texid);
            break;
        case HSD_MOBJ_TEXBLEND_TRANSLUCENT:
            HSD_TExpSetTexID(texp, last, GX_COLOR0A0);
            HSD_TExpSetAlpha(texp, GX_TEV_ADD, GX_TB_ZERO, GX_CS_SCALE_1, GX_TRUE);
            HSD_TExpSetTevStages(texp, HSD_TE_0, NULL, HSD_TE_0, NULL, HSD_TE_0, NULL, HSD_TE_A,
                                 HSD_TEXP_RAS);
            break;
        default:
            texid = HSD_TExpFindTexID(&mobj->mat->alpha, HSD_TE_X, HSD_TE_F32, list);
            HSD_TExpSetTexID(texp, last, GX_COLOR0A0);
            HSD_TExpSetAlpha(texp, GX_TEV_ADD, GX_TB_ZERO, GX_CS_SCALE_1, GX_TRUE);
            HSD_TExpSetTevStages(texp, HSD_TE_0, NULL, HSD_TE_A, HSD_TEXP_RAS, HSD_TE_X, texid,
                                 HSD_TE_0, NULL);
            break;
        }
    }
    texp_color = texp;
    texp_alpha = texp;
    for (cur = tobj; cur != NULL; cur = cur->next) {
        if ((cur->flags & HSD_TOBJ_TEXP_STAGE_COLOR) != 0 && cur->tex_id != GX_TEXMAP_NULL) {
            ((HSD_TObjInfo*)cur->parent.class_info)
                ->make_texp(cur, HSD_TOBJ_TEXP_STAGE_COLOR, flags, &texp_color, &texp_alpha, list);
        }
    }
    flags |= HSD_TOBJ_TEXP_STAGE_COLOR;
    if ((mobj->rendermode & HSD_MOBJ_RENDER_ANIM_FRAME) != 0) {
        if ((blend & HSD_MOBJ_TEXBLEND_TRANSLUCENT) != 0) {
            texp = HSD_TExpNew(list);
            HSD_TExpSetTexID(texp, NULL, GX_COLOR1A1);
            HSD_TExpSetColor(texp, GX_TEV_ADD, GX_TB_ZERO, GX_CS_SCALE_1, GX_TRUE);
            HSD_TExpSetRasStages(texp, HSD_TE_0, NULL, HSD_TE_0, NULL, HSD_TE_0, NULL, HSD_TE_RGB,
                                 texp_color);
            HSD_TExpSetAlpha(texp, GX_TEV_ADD, GX_TB_ZERO, GX_CS_SCALE_1, GX_TRUE);
            HSD_TExpSetTevStages(texp, HSD_TE_A, texp_alpha, HSD_TE_0, NULL, HSD_TE_A,
                                 HSD_TEXP_RAS, HSD_TE_0, NULL);
            texp_color = texp;
            texp_alpha = texp;
        }
        texp = HSD_TExpNew(list);
        if (last != NULL) {
            HSD_TExpSetTexID(texp, last, GX_COLOR0A0);
            HSD_TExpSetColor(texp, GX_TEV_ADD, GX_TB_ZERO, GX_CS_SCALE_1, GX_TRUE);
            HSD_TExpSetRasStages(texp, HSD_TE_0, NULL, HSD_TE_RGB, texp_color, HSD_TE_RGB,
                                 HSD_TEXP_TEX, HSD_TE_0, NULL);
        } else {
            HSD_TExpSetTexID(texp, NULL, GX_COLOR0A0);
            HSD_TExpSetColor(texp, GX_TEV_ADD, GX_TB_ZERO, GX_CS_SCALE_1, GX_TRUE);
            HSD_TExpSetRasStages(texp, HSD_TE_0, NULL, HSD_TE_RGB, texp_color, HSD_TE_RGB,
                                 HSD_TEXP_RAS, HSD_TE_0, NULL);
        }
        texp_color = texp;
        if ((blend & HSD_MOBJ_TEXBLEND_TRANSLUCENT) != 0) {
            HSD_TExpSetAlpha(texp, GX_TEV_ADD, GX_TB_ZERO, GX_CS_SCALE_1, GX_TRUE);
            HSD_TExpSetTevStages(texp, HSD_TE_0, NULL, HSD_TE_A, texp_alpha, HSD_TE_A,
                                 HSD_TEXP_RAS, HSD_TE_0, NULL);
        } else {
            HSD_TExpSetAlpha(texp, GX_TEV_ADD, GX_TB_ZERO, GX_CS_SCALE_1, GX_TRUE);
            HSD_TExpSetTevStages(texp, HSD_TE_A, texp_alpha, HSD_TE_0, NULL, HSD_TE_A,
                                 HSD_TEXP_RAS, HSD_TE_0, NULL);
        }
        texp_alpha = texp;
    }
    if ((mobj->rendermode & HSD_MOBJ_RENDER_TEV_FLOAT) != 0) {
        texid = HSD_TExpFindTexID(&mobj->mat->ambient, HSD_TE_RGB, HSD_TE_U8, list);
        texp = HSD_TExpNew(list);
        HSD_TExpSetColor(texp, GX_TEV_ADD, GX_TB_ZERO, GX_CS_SCALE_1, GX_TRUE);
        HSD_TExpSetRasStages(texp, HSD_TE_0, NULL, HSD_TE_0, NULL, HSD_TE_0, NULL, HSD_TE_RGB,
                             texid);
        texp_specular = texp;
        for (cur = tobj; cur != NULL; cur = cur->next) {
            if ((cur->flags & HSD_TOBJ_TEXP_STAGE_SPECULAR) != 0 &&
                cur->tex_id != GX_TEXMAP_NULL) {
                ((HSD_TObjInfo*)cur->parent.class_info)
                    ->make_texp(cur, HSD_TOBJ_TEXP_STAGE_SPECULAR, flags, &texp_specular,
                                &texp_alpha, list);
            }
        }
        flags |= HSD_TOBJ_TEXP_STAGE_SPECULAR;
        texp = HSD_TExpNew(list);
        HSD_TExpSetTexID(texp, NULL, GX_COLOR1A1);
        HSD_TExpSetColor(texp, GX_TEV_ADD, GX_TB_ZERO, GX_CS_SCALE_1, GX_TRUE);
        HSD_TExpSetRasStages(texp, HSD_TE_0, NULL, HSD_TE_RGB, texp_specular, HSD_TE_RGB,
                             HSD_TEXP_RAS, HSD_TE_0, NULL);
        texp_specular = texp;
        texp = HSD_TExpNew(list);
        HSD_TExpSetColor(texp, GX_TEV_ADD, GX_TB_ZERO, GX_CS_SCALE_1, GX_TRUE);
        HSD_TExpSetRasStages(texp, HSD_TE_RGB, texp_specular, HSD_TE_0, NULL, HSD_TE_0, NULL,
                             HSD_TE_RGB, texp_color);
        texp_color = texp;
    }
    texp_final = texp_color;
    for (cur = tobj; cur != NULL; cur = cur->next) {
        if ((cur->flags & HSD_TOBJ_TEXP_STAGE_ALPHA) != 0 && cur->tex_id != GX_TEXMAP_NULL) {
            ((HSD_TObjInfo*)cur->parent.class_info)
                ->make_texp(cur, HSD_TOBJ_TEXP_STAGE_ALPHA, flags, &texp_final, &texp_alpha, list);
        }
    }
    if (texp_final != texp_alpha || HSD_TExpGetType(texp_final) != HSD_TEXP_TYPE_TEV ||
        HSD_TExpGetType(texp_alpha) != HSD_TEXP_TYPE_TEV) {
        texp = HSD_TExpNew(list);
        HSD_TExpSetColor(texp, GX_TEV_ADD, GX_TB_ZERO, GX_CS_SCALE_1, GX_TRUE);
        HSD_TExpSetRasStages(texp, HSD_TE_0, NULL, HSD_TE_0, NULL, HSD_TE_0, NULL, HSD_TE_RGB,
                             texp_final);
        HSD_TExpSetAlpha(texp, GX_TEV_ADD, GX_TB_ZERO, GX_CS_SCALE_1, GX_TRUE);
        HSD_TExpSetTevStages(texp, HSD_TE_0, NULL, HSD_TE_0, NULL, HSD_TE_0, NULL, HSD_TE_A,
                             texp_alpha);
        return texp;
    }
    return texp_final;
}

void HSD_MObjUpdateTExp(HSD_MObj* mobj)
{
    HSD_TObj* tobj;
    HSD_TObj** next;

    next = NULL;
    if (mobj == NULL) {
        return;
    }
    if (mobj->tevdesc != NULL) {
        HSD_TevDescFree(mobj->tevdesc);
        mobj->tevdesc = NULL;
    }
    if (mobj->texp != NULL) {
        HSD_TExpFreeList(mobj->texp, HSD_TEXP_TYPE_ALL, TRUE);
        mobj->texp = NULL;
    }
    tobj = mobj->tobj;
    if ((mobj->rendermode & HSD_MOBJ_RENDER_TOBJ_LIST) != 0 && hsdMObjTObjList != NULL) {
        next = &tobj;
        while (*next != NULL) {
            next = &(*next)->next;
        }
        *next = hsdMObjTObjList;
    }
    if ((mobj->rendermode & HSD_MOBJ_RENDER_CURRENT_TOBJ) != 0 && hsdMObjCurrentTObj != NULL &&
        hsdMObjCurrentTObj->imagedesc != NULL) {
        hsdMObjCurrentTObj->next = tobj;
        tobj = hsdMObjCurrentTObj;
    }
    HSD_TExpGetStageCount(tobj);
    HSD_TevDescBuild(((HSD_MObjInfo*)mobj->parent.class_info)->make_texp(mobj, tobj, &mobj->texp),
                     &mobj->tevdesc, &mobj->texp);
    if (next != NULL) {
        *next = NULL;
    }
}

void HSD_MObjSubmitTExp(HSD_MObj* mobj, HSD_TObj* tobj, u32 flags)
{
    HSD_ASSERT(798, mobj->tevdesc);
    HSD_TevDescSetTExp(mobj->tevdesc, mobj->texp);
    HSD_TObjSubmitTExp(tobj, flags);
}

void HSD_MObjSetup(HSD_MObj* mobj, u32 flags)
{
    HSD_TObj* tobj;
    HSD_TObj** next;
    GXColor diffuse;
    GXColor specular;
    GXColor ambient;
    u32 rendermode;
    HSD_Mat* mat;
    GXColor* pdiffuse;
    GXColor* pspecular;
    GXColor* pambient;

    HSD_TExpClearCurrent();
    rendermode = mobj->rendermode;
    pambient = &ambient;
    *pambient = mobj->mat->ambient;
    pspecular = &specular;
    *pspecular = mobj->mat->specular;
    pdiffuse = &diffuse;
    *pdiffuse = mobj->mat->diffuse;
    mat = mobj->mat;
    HSD_TevSetColors(pdiffuse, pspecular, pambient, mat->alpha);
    if ((rendermode & HSD_MOBJ_RENDER_TEV_FLOAT) != 0) {
        HSD_TevSetFloat(mobj->mat->tev_float);
    }
    tobj = mobj->tobj;
    next = NULL;
    if ((rendermode & HSD_MOBJ_RENDER_TOBJ_LIST) != 0 && hsdMObjTObjList != NULL) {
        next = &tobj;
        while (*next != NULL) {
            next = &(*next)->next;
        }
        *next = hsdMObjTObjList;
    }
    if ((rendermode & HSD_MOBJ_RENDER_CURRENT_TOBJ) != 0 && hsdMObjCurrentTObj != NULL &&
        hsdMObjCurrentTObj->imagedesc != NULL) {
        hsdMObjCurrentTObj->next = tobj;
        tobj = hsdMObjCurrentTObj;
    }
    HSD_TExpUpdate(tobj);
    HSD_TObjSetupTExp(tobj);
    ((HSD_MObjInfo*)mobj->parent.class_info)->submit_texp(mobj, tobj, rendermode);
    HSD_PESet(rendermode, mobj->pe);
    if (next != NULL) {
        *next = NULL;
    }
}

void HSD_MObjUnset(HSD_MObj* mobj, u32 flags)
{
    HSD_TExpUpdate(NULL);
}

void HSD_MObjSetAlpha(HSD_MObj* mobj, f32 alpha)
{
    if (mobj == NULL || mobj->mat == NULL) {
        return;
    }
    mobj->mat->alpha = alpha;
}

HSD_TObj* HSD_MObjGetTObj(HSD_MObj* mobj)
{
    return mobj == NULL ? NULL : mobj->tobj;
}

void HSD_TObjPrependToList(HSD_TObj* list, HSD_TObj* tobj)
{
    if (list == NULL || tobj == NULL) {
        return;
    }
    tobj->next = list->next;
    list->next = tobj;
}

void HSD_TObjAppendToList(HSD_TObj* list, HSD_TObj* tail, HSD_TObj* tobj)
{
    if (list == NULL || tail == NULL || tobj == NULL) {
        return;
    }
    HSD_TObjInsertAfter(tail, tobj);
}

void HSD_MObjRemove(HSD_MObj* mobj)
{
    if (mobj != NULL) {
        mobj->parent.class_info->release(mobj);
        mobj->parent.class_info->destroy(mobj);
    }
}

static HSD_MObj* HSD_MObjAlloc(HSD_ClassInfo* class_info)
{
    HSD_MObj* mobj = hsdNew(class_info);
    HSD_ASSERT(1098, mobj);
    return mobj;
}

static HSD_Mat* HSD_MatAlloc(void)
{
    HSD_Mat* mat = HSD_ClassAlloc(sizeof(HSD_Mat));
    HSD_ASSERT(1126, mat);
    memset(mat, 0, sizeof(HSD_Mat));
    mat->alpha = 1.0f;
    return mat;
}

void HSD_TObjAddToList(HSD_TObj* tobj)
{
    HSD_TObj* cur;

    HSD_ASSERT(1173, tobj);
    for (cur = hsdMObjTObjList; cur != NULL; cur = cur->next) {
        if (cur == tobj) {
            return;
        }
    }
    tobj->next = hsdMObjTObjList;
    hsdMObjTObjList = tobj;
}

HSD_TObj* HSD_TObjRemoveFromList(HSD_TObj* tobj)
{
    HSD_TObj** next;
    HSD_TObj* next_tobj;

    if (tobj != NULL) {
        next = &hsdMObjTObjList;
        while (*next != NULL) {
            if (*next == tobj) {
                *next = tobj->next;
                tobj->next = NULL;
                return tobj;
            }
            next = &(*next)->next;
        }
        return tobj;
    }
    while (hsdMObjTObjList != NULL) {
        next_tobj = hsdMObjTObjList->next;
        tobj = hsdMObjTObjList;
        tobj->next = NULL;
        hsdMObjTObjList = next_tobj;
    }
    return tobj;
}

void HSD_MObjRelease(HSD_MObj* mobj)
{
    HSD_AObjRelease(mobj->aobj);
    HSD_ClassFree(mobj->mat, sizeof(HSD_Mat));
    HSD_TObjRemoveAll(mobj->tobj);
    if (mobj->tevdesc != NULL) {
        HSD_TevDescFree(mobj->tevdesc);
    }
    if (mobj->texp != NULL) {
        HSD_TExpFreeList(mobj->texp, HSD_TEXP_TYPE_ALL, TRUE);
    }
    if (mobj->pe != NULL) {
        HSD_ClassFree(mobj->pe, sizeof(HSD_PEDesc));
    }
    hsdMObj.info.parent->release(mobj);
}

void HSD_MObjReset(HSD_ClassInfo* class_info)
{
    if (class_info == hsdMObjDefaultClass) {
        hsdMObjDefaultClass = NULL;
    }
    if (class_info == &hsdMObj.info) {
        hsdMObjCurrentTObj = NULL;
        hsdMObjTObjList = NULL;
    }
    hsdMObj.info.parent->reset(class_info);
}

void HSD_MObjInit(void)
{
    HSD_ClassInfoInit(&hsdMObj.info, &hsdClass, "sysdolphin_base_library", "hsd_mobj",
                      sizeof(HSD_MObjInfo), sizeof(HSD_MObj));
    hsdMObj.info.release = (void (*)(void*))HSD_MObjRelease;
    hsdMObj.info.reset = HSD_MObjReset;
    hsdMObj.setup = HSD_MObjSetup;
    hsdMObj.unset = HSD_MObjUnset;
    hsdMObj.load = HSD_MObjLoad;
    hsdMObj.make_texp = HSD_MObjMakeTExp;
    hsdMObj.submit_texp = HSD_MObjSubmitTExp;
    hsdMObj.anim = HSD_MObjSetParam;
}
