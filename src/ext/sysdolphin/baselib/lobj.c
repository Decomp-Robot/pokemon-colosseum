#include <dolphin/gx.h>
#include <dolphin/mtx.h>
#include <dolphin/os.h>
#include <dolphin/types.h>

#include <sysdolphin/baselib/aobj.h>
#include <sysdolphin/baselib/class.h>
#include <sysdolphin/baselib/cobj.h>
#include <sysdolphin/baselib/debug.h>
#include <sysdolphin/baselib/math.h>
#include <sysdolphin/baselib/list.h>
#include <libc/msl_math_data.h>
#include <sysdolphin/baselib/lobj.h>
#include <sysdolphin/baselib/object.h>
#include <sysdolphin/baselib/wobj.h>

static inline f64 LObjAbs(f64 x)
{
    return __fabs(x);
}

#define LOBJ_POSITION_SCALE 1048576.0F
#define LOBJ_DEFAULT_SHININESS 50.0F
#define LOBJ_COLOR_SCALE 255.0F
#define LOBJ_NB_SLOTS (LOBJ_MAX_ACTIVE + 1)

static s32 HSD_LightID2Index(GXLightID id);

static GXLightID light_mask_alpha;
static GXLightID light_mask_attn;
static GXLightID light_mask_specular;
static GXLightID light_mask_diffuse;
static u32 nb_active_lights;
static HSD_SList* current_lights;
HSD_ClassInfo* hsd_LObjDefaultClass;
static HSD_LObj* active_lights[LOBJ_NB_SLOTS];

static inline u8 LObjColorValue(f32 value)
{
    if (value <= 0.0F) {
        value = 0.0F;
    } else if (value >= 1.0F) {
        value = 1.0F;
    }
    return value * LOBJ_COLOR_SCALE;
}

static inline HSD_WObj* LObjPosition(HSD_LObj* lobj)
{
    return lobj != NULL ? lobj->position : NULL;
}

static inline HSD_WObj* LObjInterest(HSD_LObj* lobj)
{
    return lobj != NULL ? lobj->interest : NULL;
}

static inline s32 NormalizeLightVector(Vec* v, Vec* out)
{
    if (!v || !out) {
        return -1;
    }
    if (LObjAbs(v->x) <= MinNormalFloat[0] && LObjAbs(v->y) <= MinNormalFloat[0] &&
        LObjAbs(v->z) <= MinNormalFloat[0]) {
        return -1;
    }
    PSVECNormalize(v, out);
    return 0;
}

static inline void HSD_LObjSetPositionWObj(HSD_LObj* lobj, HSD_WObj* wobj)
{
    if (lobj == NULL) {
        return;
    }
    HSD_WObjUnref(lobj->position);
    lobj->position = wobj;
}

static inline void HSD_LObjSetInterestWObj(HSD_LObj* lobj, HSD_WObj* wobj)
{
    if (lobj == NULL) {
        return;
    }
    HSD_WObjUnref(lobj->interest);
    lobj->interest = wobj;
}

static inline void HSD_LObjSetSpot(HSD_LObj* lobj, f32 cutoff, GXSpotFn spot_func)
{
    if (lobj != NULL) {
        lobj->u.spot.cutoff = cutoff;
        lobj->u.spot.spot_func = spot_func;
    }
}

static inline void HSD_LObjSetDistAttn(HSD_LObj* lobj, f32 ref_dist, f32 ref_br, GXDistAttnFn dist_func)
{
    if (lobj != NULL) {
        lobj->u.spot.ref_dist = ref_dist;
        lobj->u.spot.ref_br = ref_br;
        lobj->u.spot.dist_func = dist_func;
    }
}

static inline void HSD_LObjSetAttnA(HSD_LObj* lobj, f32 a0, f32 a1, f32 a2)
{
    if (lobj == NULL) {
        return;
    }
    lobj->u.attn.a0 = a0;
    lobj->u.attn.a1 = a1;
    lobj->u.attn.a2 = a2;
}

static inline void HSD_LObjSetAttnK(HSD_LObj* lobj, f32 k0, f32 k1, f32 k2)
{
    if (lobj == NULL) {
        return;
    }
    lobj->u.attn.k0 = k0;
    lobj->u.attn.k1 = k1;
    lobj->u.attn.k2 = k2;
}

static inline void HSD_LObjSetAttn(HSD_LObj* lobj, f32 a0, f32 a1, f32 a2, f32 k0, f32 k1, f32 k2)
{
    HSD_LObjSetAttnA(lobj, a0, a1, a2);
    HSD_LObjSetAttnK(lobj, k0, k1, k2);
}

static inline void setup_lightobj(HSD_LObj* lobj, GXColor color, f32 shininess)
{
    if (lobj->flags & HSD_LOBJ_HIDDEN) {
        return;
    }
    if ((lobj->flags & HSD_LOBJ_TYPE_MASK) == HSD_LOBJ_AMBIENT) {
        return;
    }
    if (lobj->flags & (HSD_LOBJ_DIFFUSE | HSD_LOBJ_ALPHA)) {
        if (lobj->hw_color.r != color.r || lobj->hw_color.g != color.g ||
            lobj->hw_color.b != color.b || lobj->hw_color.a != color.a) {
            GXInitLightColor(&lobj->lightobj, color);
            lobj->hw_color = color;
            lobj->flags |= HSD_LOBJ_HWCOLOR;
        }
        if (lobj->flags & HSD_LOBJ_HWCOLOR) {
            GXLoadLightObjImm(&lobj->lightobj, lobj->id);
            lobj->flags &= ~HSD_LOBJ_HWCOLOR;
        }
    }
    if (lobj->spec_id != GX_LIGHT_NULL) {
        if (lobj->shininess != shininess) {
            lobj->shininess = shininess;
            GXInitLightAttn(&lobj->spec_lightobj, 0.0F, 0.0F, 1.0F,
                            shininess / 2.0F, 0.0F, 1.0F - shininess / 2.0F);
            lobj->flags |= HSD_LOBJ_DIRTY;
        }
        if (lobj->flags & HSD_LOBJ_DIRTY) {
            GXLoadLightObjImm(&lobj->spec_lightobj, lobj->spec_id);
            lobj->flags &= ~HSD_LOBJ_DIRTY;
        }
    }
}

static inline void HSD_LObjSetActive(HSD_LObj* lobj)
{
    s32 idx;

    if ((lobj->flags & HSD_LOBJ_TYPE_MASK) == HSD_LOBJ_AMBIENT) {
        idx = LOBJ_MAX_ACTIVE;
        if (active_lights[idx] != NULL) {
            return;
        }
    } else {
        idx = nb_active_lights++;
    }
    active_lights[idx] = lobj;
    lobj->id = HSD_Index2LightID(idx);
}

static inline void setup_infinite_lightobj(HSD_LObj* lobj, MtxPtr vmtx)
{
    Vec lpos;

    HSD_LObjGetPosition(lobj, &lpos);
    lpos.x *= LOBJ_POSITION_SCALE;
    lpos.y *= LOBJ_POSITION_SCALE;
    lpos.z *= LOBJ_POSITION_SCALE;
    PSMTXMultVec(vmtx, &lpos, &lpos);
    if (lobj->flags & HSD_LOBJ_DIFFUSE) {
        GXInitLightPos(&lobj->lightobj, lpos.x, lpos.y, lpos.z);
        GXInitLightAttn(&lobj->lightobj, 1.0F, 0.0F, 0.0F, 1.0F, 0.0F, 0.0F);
    }
    if (lobj->flags & HSD_LOBJ_SPECULAR) {
        GXInitLightPos(&lobj->spec_lightobj, lpos.x, lpos.y, lpos.z);
    }
}

static inline void setup_point_lightobj(HSD_LObj* lobj, MtxPtr vmtx)
{
    Vec lpos;
    f32 ref_br;
    f32 ref_dist;
    GXDistAttnFn dist_func;

    GXInitLightColor(&lobj->lightobj, lobj->color);
    lobj->hw_color = lobj->color;
    HSD_LObjGetPosition(lobj, &lpos);
    PSMTXMultVec(vmtx, &lpos, &lpos);
    GXInitLightPos(&lobj->lightobj, lpos.x, lpos.y, lpos.z);
    GXInitLightPos(&lobj->spec_lightobj, lpos.x, lpos.y, lpos.z);
    if (lobj->flags & HSD_LOBJ_ATTN) {
        GXInitLightAttn(&lobj->lightobj, 1.0F, 0.0F, 0.0F, lobj->u.attn.k0,
                        lobj->u.attn.k1, lobj->u.attn.k2);
    } else {
        ref_br = lobj->u.spot.ref_br;
        ref_dist = lobj->u.spot.ref_dist;
        dist_func = lobj->u.spot.dist_func;
        GXInitLightDistAttn(&lobj->lightobj, ref_dist, ref_br, dist_func);
        GXInitLightSpot(&lobj->lightobj, 0.0F, GX_SP_OFF);
        GXInitLightDistAttn(&lobj->spec_lightobj, ref_dist, ref_br, dist_func);
    }
}

static inline void setup_spot_lightobj(HSD_LObj* lobj, MtxPtr vmtx)
{
    Vec lpos;
    Vec ldir;
    f32 ref_br;
    f32 ref_dist;
    f32 cutoff;
    GXSpotFn spot_func;
    GXDistAttnFn dist_func;

    HSD_LObjGetPosition(lobj, &lpos);
    PSMTXMultVec(vmtx, &lpos, &lpos);
    HSD_LObjGetLightVector(lobj, &ldir);
    MTXMultVecSR(vmtx, &ldir, &ldir);
    PSVECNormalize(&ldir, &ldir);
    GXInitLightPos(&lobj->lightobj, lpos.x, lpos.y, lpos.z);
    GXInitLightPos(&lobj->spec_lightobj, lpos.x, lpos.y, lpos.z);
    GXInitLightDir(&lobj->lightobj, ldir.x, ldir.y, ldir.z);
    if (lobj->flags & HSD_LOBJ_ATTN) {
        GXInitLightAttn(&lobj->lightobj, lobj->u.attn.a0, lobj->u.attn.a1,
                        lobj->u.attn.a2, lobj->u.attn.k0, lobj->u.attn.k1,
                        lobj->u.attn.k2);
    } else {
        ref_dist = lobj->u.spot.ref_dist;
        ref_br = lobj->u.spot.ref_br;
        cutoff = lobj->u.spot.cutoff;
        spot_func = lobj->u.spot.spot_func;
        dist_func = lobj->u.spot.dist_func;
        if (ref_dist < 0.001) {
            ref_dist = 0.001;
        }
        GXInitLightDistAttn(&lobj->lightobj, ref_dist, ref_br, dist_func);
        GXInitLightDistAttn(&lobj->spec_lightobj, ref_dist, ref_br, dist_func);
        GXInitLightSpot(&lobj->lightobj, cutoff, spot_func);
    }
}

static inline void RemoveCurrentLight(HSD_LObj* lobj)
{
    HSD_SList** prev;
    s32 i;

    if (lobj == NULL) {
        return;
    }
    for (prev = &current_lights; *prev != NULL; prev = &(*prev)->next) {
        if ((*prev)->data == lobj) {
            for (i = 0; i < LOBJ_NB_SLOTS; i++) {
                if (lobj == active_lights[i]) {
                    active_lights[i] = NULL;
                }
            }
            *prev = HSD_SListRemove(*prev);
            if (lobj != NULL && HSD_ObjUnref(HSD_OBJ(lobj))) {
                HSD_ObjDelete(lobj);
            }
            break;
        }
    }
}

static inline void AddCurrentLight(HSD_LObj* lobj)
{
    HSD_SList* node;
    HSD_SList** prev;
    HSD_LObj* cur;

    if (lobj == NULL) {
        return;
    }
    for (node = current_lights; node != NULL; node = node->next) {
        if (node->data == lobj) {
            RemoveCurrentLight(lobj);
            break;
        }
    }
    HSD_ObjAddRef(HSD_OBJ(lobj));
    for (prev = &current_lights; *prev != NULL; prev = &(*prev)->next) {
        u8 priority = HSD_LObjGetPriority(lobj);
        cur = (*prev)->data;
        if (HSD_LObjGetPriority(cur) > priority) {
            break;
        }
    }
    *prev = HSD_SListPrepend(*prev, lobj);
}

static inline HSD_LObj* get_active_light(s32 index)
{
    if (index >= 0 && index < LOBJ_MAX_ACTIVE) {
        return active_lights[index];
    }
    return NULL;
}

void HSD_LObjSetFlags(HSD_LObj* lobj, u32 flags)
{
    if (lobj == NULL) {
        return;
    }
    lobj->flags |= flags;
}

void HSD_LObjClearFlags(HSD_LObj* lobj, u32 flags)
{
    if (lobj == NULL) {
        return;
    }
    lobj->flags &= ~flags;
}

GXLightID HSD_LObjGetLightMaskDiffuse(void)
{
    return light_mask_diffuse;
}

GXLightID HSD_LObjGetLightMaskAttn(void)
{
    return light_mask_attn;
}

GXLightID HSD_LObjGetLightMaskAlpha(void)
{
    return light_mask_alpha;
}

GXLightID HSD_LObjGetLightMaskSpecular(void)
{
    return light_mask_specular;
}

u32 HSD_LObjGetNbActive(void)
{
    return nb_active_lights;
}

HSD_LObj* HSD_LObjGetActiveByID(GXLightID id)
{
    s32 index = HSD_LightID2Index(id);

    if (index >= 0 && index < LOBJ_NB_SLOTS) {
        return active_lights[index];
    }
    return NULL;
}

HSD_LObj* HSD_LObjGetActiveByIndex(s32 index)
{
    return get_active_light(index);
}

static inline void RemoveLightAnim(HSD_LObj* lobj)
{
    if (lobj == NULL) {
        return;
    }
    HSD_AObjRelease(lobj->aobj);
    lobj->aobj = NULL;
    HSD_WObjRemoveAnim(LObjPosition(lobj));
    HSD_WObjRemoveAnim(LObjInterest(lobj));
}

static inline void RemoveLightListAnim(HSD_LObj* lobj)
{
    HSD_LObj* cur;

    if (lobj == NULL) {
        return;
    }
    for (cur = lobj; cur != NULL; cur = cur->next) {
        RemoveLightAnim(cur);
    }
}

void HSD_LObjRemoveAnim(HSD_LObj* lobj)
{
    HSD_LObj* lp;

    if (lobj == NULL) {
        return;
    }
    for (lp = lobj; lp != NULL; lp = lp->next) {
        RemoveLightListAnim(lp);
    }
}

void HSD_LObjUpdate(void* obj, s32 cmd, HSD_ObjData* value)
{
    HSD_LObj* lobj = obj;

    if (lobj == NULL) {
        return;
    }

    switch (cmd) {
    case HSD_A_LOBJ_HIDDEN:
        if (value->fv >= 0.5) {
            lobj->flags &= ~HSD_LOBJ_HIDDEN;
        } else {
            lobj->flags |= HSD_LOBJ_HIDDEN;
        }
        break;
    case HSD_A_LOBJ_ATTN_A0:
    case HSD_A_LOBJ_SPOT_A0:
        if (lobj->flags & HSD_LOBJ_ATTN) {
            lobj->u.attn.a0 = value->fv;
        } else {
            lobj->u.spot.cutoff = value->fv;
        }
        break;
    case HSD_A_LOBJ_ATTN_A1:
    case HSD_A_LOBJ_SPOT_A1:
        if (lobj->flags & HSD_LOBJ_ATTN) {
            lobj->u.attn.a1 = value->fv;
        } else {
            lobj->u.spot.ref_dist = value->fv;
        }
        break;
    case HSD_A_LOBJ_ATTN_A2:
    case HSD_A_LOBJ_SPOT_A2:
        if (lobj->flags & HSD_LOBJ_ATTN) {
            lobj->u.attn.a2 = value->fv;
        } else {
            lobj->u.spot.ref_br = value->fv;
        }
        break;
    case HSD_A_LOBJ_ATTN_K0:
        if (lobj->flags & HSD_LOBJ_ATTN) {
            lobj->u.attn.k0 = value->fv;
        }
        break;
    case HSD_A_LOBJ_ATTN_K1:
        if (lobj->flags & HSD_LOBJ_ATTN) {
            lobj->u.attn.k1 = value->fv;
        }
        break;
    case HSD_A_LOBJ_ATTN_K2:
        if (lobj->flags & HSD_LOBJ_ATTN) {
            lobj->u.attn.k2 = value->fv;
        }
        break;
    case HSD_A_LOBJ_COL_R:
        lobj->color.r = LObjColorValue(value->fv);
        break;
    case HSD_A_LOBJ_COL_G:
        lobj->color.g = LObjColorValue(value->fv);
        break;
    case HSD_A_LOBJ_COL_B:
        lobj->color.b = LObjColorValue(value->fv);
        break;
    case HSD_A_LOBJ_COL_A:
        lobj->color.a = LObjColorValue(value->fv);
        break;
    default:
        break;
    }
}

void HSD_LObjInterpretAnim(HSD_LObj* lobj)
{
    HSD_LObj* lp;

    if (lobj == NULL) {
        return;
    }
    for (lp = lobj; lp != NULL; lp = lp->next) {
        if (lp != NULL) {
            HSD_AObjInterpret(lp->aobj, lp, ((HSD_LObjInfo*) lp->obj.class_info)->update);
            HSD_WObjInterpretAnim(LObjPosition(lp));
            HSD_WObjInterpretAnim(LObjInterest(lp));
        }
    }
}

void HSD_LObjReqAnim(HSD_LObj* lobj, f32 frame)
{
    HSD_LObj* lp;

    if (lobj == NULL) {
        return;
    }
    for (lp = lobj; lp != NULL; lp = lp->next) {
        if (lp != NULL) {
            HSD_AObjSetFrame(lp->aobj, frame);
            HSD_WObjSetFrame(LObjPosition(lp), frame);
            HSD_WObjSetFrame(LObjInterest(lp), frame);
        }
    }
}

void HSD_LObjGetLightVector(HSD_LObj* lobj, Vec* dir)
{
    Vec position = { 0.0F, 0.0F, 0.0F };
    Vec interest = { 0.0F, 0.0F, 0.0F };

    if (lobj == NULL) {
        return;
    }
    HSD_LObjGetPosition(lobj, &position);
    HSD_LObjGetInterest(lobj, &interest);
    PSVECSubtract(&interest, &position, dir);
    if (NormalizeLightVector(dir, dir)) {
        dir->x = 0.0F;
        dir->y = 0.0F;
        dir->z = 1.0F;
    }
}

void HSD_LObjSetup(HSD_LObj* lobj, GXColor* color, f32 shininess)
{
    if ((lobj->flags & HSD_LOBJ_HIDDEN) ||
        (lobj->flags & HSD_LOBJ_TYPE_MASK) == HSD_LOBJ_AMBIENT) {
        return;
    }
    if (lobj->flags & (HSD_LOBJ_DIFFUSE | HSD_LOBJ_ALPHA)) {
        if (lobj->hw_color.r != color->r || lobj->hw_color.g != color->g ||
            lobj->hw_color.b != color->b || lobj->hw_color.a != color->a) {
            GXInitLightColor(&lobj->lightobj, *color);
            lobj->hw_color = *color;
            lobj->flags |= HSD_LOBJ_HWCOLOR;
        }
        if (lobj->flags & HSD_LOBJ_HWCOLOR) {
            GXLoadLightObjImm(&lobj->lightobj, lobj->id);
            lobj->flags &= ~HSD_LOBJ_HWCOLOR;
        }
    }
    if (lobj->spec_id != GX_LIGHT_NULL) {
        if (lobj->shininess != shininess) {
            lobj->shininess = shininess;
            GXInitLightAttn(&lobj->spec_lightobj, 0.0F, 0.0F, 1.0F,
                            shininess / 2.0F, 0.0F, 1.0F - shininess / 2.0F);
            lobj->flags |= HSD_LOBJ_DIRTY;
        }
        if (lobj->flags & HSD_LOBJ_DIRTY) {
            GXLoadLightObjImm(&lobj->spec_lightobj, lobj->spec_id);
            lobj->flags &= ~HSD_LOBJ_DIRTY;
        }
    }
}

static inline void GetHalfAngleVector(HSD_LObj* lobj, Vec* jpos, Vec* cdir,
                                      Vec* half)
{
    Vec ldir;

    switch (lobj->flags & HSD_LOBJ_TYPE_MASK) {
    case HSD_LOBJ_POINT:
    case HSD_LOBJ_SPOT:
        PSVECSubtract(jpos, &lobj->lvec, &ldir);
        if (!NormalizeLightVector(&ldir, &ldir)) {
            PSVECAdd(&ldir, cdir, half);
        } else {
            half->x = 0.0F;
            half->y = 0.0F;
            half->z = 1.0F;
            return;
        }
        break;
    case HSD_LOBJ_INFINITE:
        PSVECAdd(&lobj->lvec, cdir, half);
        break;
    default:
        HSD_ASSERT(634, 0);
        break;
    }
    if (NormalizeLightVector(half, half)) {
        half->x = 0.0F;
        half->y = 0.0F;
        half->z = 1.0F;
    }
}

void HSD_LObjSetupSpecularInit(Mtx pmtx)
{
    s32 i;
    s32 n;
    HSD_LObj* lobj;
    Vec cdir;
    Vec jpos;
    Vec half;

    jpos.x = pmtx[0][3];
    jpos.y = pmtx[1][3];
    jpos.z = pmtx[2][3];

    if (NormalizeLightVector(&jpos, &cdir)) {
        cdir.x = 0.0F;
        cdir.y = 0.0F;
        cdir.z = -1.0F;
    }

    n = nb_active_lights;
    for (i = 0; i < n; i++) {
        lobj = get_active_light(i);
        if (lobj->spec_id == GX_LIGHT_NULL) {
            continue;
        }
        GetHalfAngleVector(lobj, &jpos, &cdir, &half);
        GXInitLightDir(&lobj->spec_lightobj, half.x, half.y, half.z);
        lobj->flags |= HSD_LOBJ_DIRTY;
    }
}

static inline void setup_diffuse_lightobj(HSD_LObj* lobj)
{
    GXInitLightColor(&lobj->lightobj, lobj->color);
    lobj->hw_color = lobj->color;
    lobj->flags |= HSD_LOBJ_HWCOLOR;
    switch (lobj->flags & HSD_LOBJ_TYPE_MASK) {
    case HSD_LOBJ_INFINITE:
        break;
    case HSD_LOBJ_POINT:
    case HSD_LOBJ_SPOT:
        light_mask_attn |= lobj->id;
        break;
    default:
        HSD_ASSERT(664, 0);
        break;
    }
    if (lobj->flags & HSD_LOBJ_DIFFUSE) {
        light_mask_diffuse |= lobj->id;
    }
    if (lobj->flags & HSD_LOBJ_ALPHA) {
        light_mask_alpha |= lobj->id;
    }
}

static inline void setup_spec_lightobj(HSD_LObj* lobj, MtxPtr vmtx, GXLightID spec_id)
{
    lobj->spec_id = spec_id;
    if (spec_id != GX_LIGHT_NULL) {
        GXInitLightColor(&lobj->spec_lightobj, lobj->color);
        lobj->shininess = LOBJ_DEFAULT_SHININESS;
        GXInitLightAttn(&lobj->spec_lightobj, 0.0F, 0.0F, 1.0F,
                        lobj->shininess / 2.0F, 0.0F,
                        1.0F - lobj->shininess / 2.0F);
        switch (lobj->flags & HSD_LOBJ_TYPE_MASK) {
        case HSD_LOBJ_POINT:
        case HSD_LOBJ_SPOT:
            HSD_LObjGetPosition(lobj, &lobj->lvec);
            PSMTXMultVec(vmtx, &lobj->lvec, &lobj->lvec);
            break;
        case HSD_LOBJ_INFINITE:
            HSD_LObjGetLightVector(lobj, &lobj->lvec);
            MTXMultVecSR(vmtx, &lobj->lvec, &lobj->lvec);
            PSVECNormalize(&lobj->lvec, &lobj->lvec);
            break;
        default:
            HSD_ASSERT(704, 0);
            break;
        }
        lobj->flags |= HSD_LOBJ_DIRTY;
        light_mask_specular |= spec_id;
    }
}

static inline MtxPtr GetViewMtx(HSD_CObj* cobj)
{
    return cobj->view_mtx;
}

void HSD_LObjSetupInit(HSD_CObj* cobj)
{
    MtxPtr view_mtx = GetViewMtx(cobj);
    HSD_LObj* lobj;
    HSD_SList* node;
    s32 num;
    s32 idx;
    s32 i;
    s32 j;
    s32 k;
    u32 lighting;
    HSD_LObjType type;
    HSD_LObj* light;

    idx = 0;
    light_mask_diffuse = GX_LIGHT_NULL;
    light_mask_specular = GX_LIGHT_NULL;
    light_mask_attn = GX_LIGHT_NULL;
    light_mask_alpha = GX_LIGHT_NULL;
    for (i = 0; i < LOBJ_NB_SLOTS; i++) {
        active_lights[i] = NULL;
    }
    nb_active_lights = 0;

    for (node = current_lights; idx < LOBJ_MAX_ACTIVE && node != NULL; node = node->next) {
        lobj = node->data;
        if (lobj == NULL) {
            continue;
        }
        if (lobj->flags & HSD_LOBJ_HIDDEN) {
            continue;
        }
        type = (lobj->flags & HSD_LOBJ_TYPE_MASK);
        lighting = lobj->flags & HSD_LOBJ_LIGHTING_MASK;
        if (lighting == 0) {
            continue;
        }
        HSD_LObjSetActive(lobj);
        idx = nb_active_lights;
        lobj->spec_id = GX_LIGHT_NULL;
        switch (type) {
        case HSD_LOBJ_AMBIENT:
            continue;
        case HSD_LOBJ_INFINITE:
            setup_infinite_lightobj(lobj, view_mtx);
            break;
        case HSD_LOBJ_POINT:
            setup_point_lightobj(lobj, view_mtx);
            break;
        case HSD_LOBJ_SPOT:
            setup_spot_lightobj(lobj, view_mtx);
            break;
        }
        if (lighting & (HSD_LOBJ_DIFFUSE | HSD_LOBJ_ALPHA)) {
            setup_diffuse_lightobj(lobj);
        } else if (lighting & HSD_LOBJ_SPECULAR) {
            setup_spec_lightobj(lobj, view_mtx, lobj->id);
        }
    }

    if (HSD_LObjGetActiveByID(GX_MAX_LIGHT) == NULL) {
        HSD_LObj* cur;

        for (; node != NULL; node = node->next) {
            cur = node->data;
            if (cur == NULL) {
                continue;
            }
            if (cur->flags & HSD_LOBJ_HIDDEN) {
                continue;
            }
            type = cur->flags & HSD_LOBJ_TYPE_MASK;
            if (type != HSD_LOBJ_AMBIENT) {
                continue;
            }
            if (!(cur->flags & (HSD_LOBJ_DIFFUSE | HSD_LOBJ_ALPHA))) {
                continue;
            }
            HSD_LObjSetActive(cur);
            break;
        }
    }

    num = nb_active_lights;
    for (j = 0; idx < LOBJ_MAX_ACTIVE && j < num; j++) {
        u32 flags;

        light = get_active_light(j);
        if (light == NULL) {
            continue;
        }
        flags = light->flags;
        if (!(flags & HSD_LOBJ_SPECULAR)) {
            continue;
        }
        if (!(flags & (HSD_LOBJ_DIFFUSE | HSD_LOBJ_ALPHA))) {
            continue;
        }
        setup_spec_lightobj(light, view_mtx, HSD_Index2LightID(idx++));
    }

    for (k = 0; k < num; k++) {
        light = get_active_light(k);
        if (light == NULL) {
            continue;
        }
        setup_lightobj(light, light->color, light->shininess);
    }
}

void HSD_LObjAddCurrent(HSD_LObj* lobj)
{
    for (; lobj != NULL; lobj = lobj->next) {
        AddCurrentLight(lobj);
    }
}

void HSD_LObjRemoveCurrent(HSD_LObj* lobj)
{
    HSD_LObj* cur;
    s32 i;

    if (lobj != NULL) {
        for (; lobj != NULL; lobj = lobj->next) {
            RemoveCurrentLight(lobj);
        }
    } else {
        for (i = 0; i < LOBJ_NB_SLOTS; i++) {
            active_lights[i] = NULL;
        }
        nb_active_lights = 0;
        while (current_lights != NULL) {
            cur = current_lights->data;
            if (cur != NULL && HSD_ObjUnref(HSD_OBJ(cur))) {
                HSD_ObjDelete(cur);
            }
            current_lights = HSD_SListRemove(current_lights);
        }
    }
}

HSD_LObj* HSD_LObjGetCurrentByType(HSD_LObjType type)
{
    HSD_SList* node;
    u32 flags;

    type &= HSD_LOBJ_TYPE_MASK;
    for (node = current_lights; node != NULL; node = node->next) {
        flags = ((HSD_LObj*) node->data)->flags & HSD_LOBJ_TYPE_MASK;
        if (type == flags) {
            return node->data;
        }
    }
    return NULL;
}

static s32 HSD_LightID2Index(GXLightID id)
{
    s32 index;

    switch (id) {
    case GX_LIGHT0:
        index = 0;
        break;
    case GX_LIGHT1:
        index = 1;
        break;
    case GX_LIGHT2:
        index = 2;
        break;
    case GX_LIGHT3:
        index = 3;
        break;
    case GX_LIGHT4:
        index = 4;
        break;
    case GX_LIGHT5:
        index = 5;
        break;
    case GX_LIGHT6:
        index = 6;
        break;
    case GX_LIGHT7:
        index = 7;
        break;
    case GX_MAX_LIGHT:
        index = LOBJ_MAX_ACTIVE;
        break;
    default:
        HSD_ASSERT(1185, 0);
        break;
    }
    return index;
}

GXLightID HSD_Index2LightID(s32 index)
{
    switch (index) {
    case 0:
        return GX_LIGHT0;
    case 1:
        return GX_LIGHT1;
    case 2:
        return GX_LIGHT2;
    case 3:
        return GX_LIGHT3;
    case 4:
        return GX_LIGHT4;
    case 5:
        return GX_LIGHT5;
    case 6:
        return GX_LIGHT6;
    case 7:
        return GX_LIGHT7;
    case LOBJ_MAX_ACTIVE:
        return GX_MAX_LIGHT;
    default:
        return GX_LIGHT_NULL;
    }
}

void HSD_LObjSetColor(HSD_LObj* lobj, GXColor color)
{
    lobj->color = color;
}

void HSD_LObjSetPosition(HSD_LObj* lobj, Vec* position)
{
    HSD_ASSERT(1384, lobj);
    if (lobj->position == NULL) {
        lobj->position = HSD_WObjAlloc();
        HSD_ASSERT(1387, lobj->position);
    }
    HSD_WObjSetPosition(lobj->position, position);
}

BOOL HSD_LObjGetPosition(HSD_LObj* lobj, Vec* position)
{
    if (lobj != NULL && lobj->position != NULL) {
        HSD_WObjGetPosition(lobj->position, position);
        return TRUE;
    }
    return FALSE;
}

void HSD_LObjSetInterest(HSD_LObj* lobj, Vec* interest)
{
    HSD_ASSERT(1420, lobj);
    if (lobj->interest == NULL) {
        lobj->interest = HSD_WObjAlloc();
        HSD_ASSERT(1423, lobj->interest);
    }
    HSD_WObjSetPosition(lobj->interest, interest);
}

BOOL HSD_LObjGetInterest(HSD_LObj* lobj, Vec* interest)
{
    if (lobj != NULL && lobj->interest != NULL) {
        HSD_WObjGetPosition(lobj->interest, interest);
        return TRUE;
    }
    return FALSE;
}

static inline HSD_LObj* LObjAlloc(HSD_ClassInfo* class_info)
{
    HSD_LObj* new = hsdNew(class_info);
    HSD_ASSERT(1493, new);
    return new;
}

s32 HSD_LObjLoad(HSD_LObj* lobj, HSD_LightDesc* desc)
{
    HSD_LObjSetColor(lobj, desc->color);
    HSD_LObjSetFlags(lobj, desc->flags);
    switch (desc->flags & HSD_LOBJ_TYPE_MASK) {
    case HSD_LOBJ_AMBIENT:
        break;
    case HSD_LOBJ_INFINITE:
        HSD_LObjSetPositionWObj(lobj, HSD_WObjLoad(desc->position));
        break;
    case HSD_LOBJ_POINT:
        HSD_LObjSetPositionWObj(lobj, HSD_WObjLoad(desc->position));
        if (desc->attnflags & HSD_LIGHTDESC_ATTN_RAW) {
            HSD_LObjSetFlags(lobj, HSD_LOBJ_ATTN);
            HSD_LObjSetAttnK(lobj, desc->u.attn->k0, desc->u.attn->k1, desc->u.attn->k2);
        } else {
            HSD_LObjSetDistAttn(lobj, desc->u.point->ref_dist, desc->u.point->ref_br, desc->u.point->dist_func);
        }
        break;
    case HSD_LOBJ_SPOT:
        HSD_LObjSetPositionWObj(lobj, HSD_WObjLoad(desc->position));
        HSD_LObjSetInterestWObj(lobj, HSD_WObjLoad(desc->interest));
        if (desc->attnflags & HSD_LIGHTDESC_ATTN_RAW) {
            HSD_LObjSetFlags(lobj, HSD_LOBJ_ATTN);
            HSD_LObjSetAttn(lobj, desc->u.attn->a0, desc->u.attn->a1, desc->u.attn->a2, desc->u.attn->k0,
                            desc->u.attn->k1, desc->u.attn->k2);
        } else {
            HSD_LObjSetDistAttn(lobj, desc->u.spot->ref_dist, desc->u.spot->ref_br, desc->u.spot->dist_func);
            HSD_LObjSetSpot(lobj, desc->u.spot->cutoff, desc->u.spot->spot_func);
        }
        break;
    default:
        OSReport("unexpected lightdesc flags (%x)\n", desc->flags);
        HSD_Panic(__FILE__, 1625, "");
        break;
    }
    return 0;
}

HSD_LObj* HSD_LObjLoadDesc(HSD_LightDesc* ldesc)
{
    HSD_LObj* top;
    HSD_LObj** p = &top;
    HSD_LightDesc* desc = ldesc;

    for (; desc != NULL; desc = desc->next) {
        HSD_ClassInfo* info;

        if (desc->class_name == NULL || (info = HSD_ClassSearch(desc->class_name)) == NULL) {
            *p = LObjAlloc(hsd_LObjDefaultClass != NULL ? hsd_LObjDefaultClass : &hsd_LObjInfo.parent);
        } else {
            *p = hsdNew(info);
            HSD_ASSERT(1659, *p);
        }
        ((HSD_LObjInfo*) (*p)->obj.class_info)->load(*p, desc);
        p = &(*p)->next;
    }
    *p = NULL;
    return top;
}

void HSD_LObjAddAnim(HSD_LObj* lobj, HSD_LightAnim* anim)
{
    HSD_LObj* lp;
    HSD_LightAnim* ap;

    if (lobj == NULL) {
        return;
    }
    lp = lobj;
    ap = anim;
    while (lp != NULL) {
        if (lp != NULL && ap != NULL) {
            if (lp->aobj != NULL) {
                HSD_AObjRelease(lp->aobj);
            }
            lp->aobj = HSD_AObjLoad(ap->aobjdesc);
            HSD_WObjAddAnim(LObjPosition(lp), ap->position_anim);
            HSD_WObjAddAnim(LObjInterest(lp), ap->interest_anim);
        }
        lp = lp != NULL ? lp->next : NULL;
        ap = ap != NULL ? ap->next : NULL;
    }
}

void HSD_LObjRelease(void* obj)
{
    HSD_LObj* lobj = obj;

    HSD_AObjRelease(lobj->aobj);
    HSD_WObjUnref(LObjPosition(lobj));
    HSD_WObjUnref(LObjInterest(lobj));
    hsd_LObjInfo.parent.parent->release(lobj);
}

void HSD_LObjAmnesia(HSD_ClassInfo* info)
{
    if (info == hsd_LObjDefaultClass) {
        hsd_LObjDefaultClass = NULL;
    }
    if (info == &hsd_LObjInfo.parent) {
        current_lights = NULL;
    }
    hsd_LObjInfo.parent.parent->reset(info);
}

void HSD_LObjInit(void)
{
    HSD_ClassInfoInit(&hsd_LObjInfo.parent, &hsd_ObjInfo, "sysdolphin_base_library",
                      "hsd_lobj", sizeof(HSD_LObjInfo), sizeof(HSD_LObj));
    hsd_LObjInfo.parent.release = HSD_LObjRelease;
    hsd_LObjInfo.parent.reset = HSD_LObjAmnesia;
    hsd_LObjInfo.load = HSD_LObjLoad;
    hsd_LObjInfo.update = HSD_LObjUpdate;
}

HSD_LObjInfo hsd_LObjInfo = { { HSD_LObjInit } };
