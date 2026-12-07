#include <sysdolphin/baselib/displayfunc.h>

#include <stddef.h>
#include <string.h>

#include <dolphin/gx.h>
#include <sysdolphin/baselib/cobj.h>
#include <sysdolphin/baselib/debug.h>
#include <sysdolphin/baselib/dobj.h>
#include <sysdolphin/baselib/list.h>
#include <sysdolphin/baselib/lobj.h>
#include <sysdolphin/baselib/math.h>
#include <sysdolphin/baselib/mtx.h>
#include <sysdolphin/baselib/objalloc.h>
#include <sysdolphin/baselib/pobj.h>
#include <sysdolphin/baselib/state.h>
#include <sysdolphin/baselib/util.h>

typedef struct _HSD_ZList {
    Mtx pmtx;
    MtxPtr vmtx;
    HSD_JObj* jobj;
    u32 rendermode;
    struct {
        struct _HSD_ZList* texedge;
        struct _HSD_ZList* xlu;
    } sort;
    struct _HSD_ZList* next;
} HSD_ZList;

HSD_ObjAllocData zlist_alloc_data;
static u8 depth_image[] ATTRIBUTE_ALIGN(32) = {
    255, 255, 255, 255, 255, 255, 255, 255, 255, 255, 255, 255, 255, 255, 255, 255,
    255, 255, 255, 255, 255, 255, 255, 255, 255, 255, 255, 255, 255, 255, 255, 255,
    255, 255, 255, 255, 255, 255, 255, 255, 255, 255, 255, 255, 255, 255, 255, 255,
    255, 255, 255, 255, 255, 255, 255, 255, 255, 255, 255, 255, 255, 255, 255, 255,
    255, 255, 255, 255, 255, 255, 255, 255, 255, 255, 255, 255, 255, 255, 255, 255,
    255, 255, 255, 255, 255, 255, 255, 255, 255, 255, 255, 255, 255, 255, 255, 255,
    255, 255, 255, 255, 255, 255, 255, 255, 255, 255, 255, 255, 255, 255, 255, 255,
    255, 255, 255, 255, 255, 255, 255, 255, 255, 255, 255, 255, 255, 255, 255, 255,
};
void (*sptcl_callback)(s32, s32, s32, HSD_JObj*) = NULL;
GXColor erase_color = { 0, 0, 0, 0 };
BOOL zsort_listing = FALSE;
BOOL zsort_sorting = FALSE;
HSD_ZList* zlist_top = NULL;
HSD_ZList** zlist_bottom = &zlist_top;
HSD_ZList* zlist_texedge_top = NULL;
HSD_ZList** zlist_texedge_bottom = &zlist_texedge_top;
int zlist_texedge_nb = 0;
HSD_ZList* zlist_xlu_top = NULL;
HSD_ZList** zlist_xlu_bottom = &zlist_xlu_top;
int zlist_xlu_nb = 0;

static const u32 HSD_STATE_ALL = (u32) -1;
static const int JOBJ_TRSP_SHIFT = 18;
static const int DOBJ_TRSP_SHIFT = 1;
static const u32 JOBJ_PTCL_PENDING = 0x80000000;
static const u32 JOBJ_PTCL_BANK_MASK = 0x3F;
static const int JOBJ_PTCL_OFFSET_SHIFT = 6;
static const u32 JOBJ_PTCL_OFFSET_MASK = 0x3FFFFFC0;

#define ZLIST_NEXT(list, offset) (*(HSD_ZList**) ((u8*) (list) + (offset)))

HSD_ZList* zlist_sort(HSD_ZList* list, int count, int offset);
void mkRBillBoardMtx(HSD_JObj* jobj, MtxPtr src, MtxPtr dst);
void mkBillBoardMtx(HSD_JObj* jobj, MtxPtr src, MtxPtr dst);
void mkHBillBoardMtx(HSD_JObj* jobj, MtxPtr src, MtxPtr dst);
void mkVBillBoardMtx(HSD_JObj* jobj, MtxPtr src, MtxPtr dst);

static inline void HSD_MtxColVec(Mtx m, s32 col, Vec* v)
{
    v->x = m[0][col];
    v->y = m[1][col];
    v->z = m[2][col];
}

static inline void HSD_MtxSetColVec(Mtx m, s32 col, const Vec* v)
{
    m[0][col] = v->x;
    m[1][col] = v->y;
    m[2][col] = v->z;
}

static inline f32 HSD_MtxColMag(Mtx m, s32 col)
{
    return HSD_SqrtfBits(m[0][col] * m[0][col] + m[1][col] * m[1][col] +
                         m[2][col] * m[2][col]);
}

static inline HSD_JObj* HSD_JObjFindSkeleton(HSD_JObj* jobj)
{
    HSD_ASSERT(388, jobj);
    while (jobj != NULL) {
        if (jobj->flags & (JOBJ_SKELETON | JOBJ_SKELETON_ROOT)) {
            return jobj;
        }
        jobj = jobj->parent;
    }
    return NULL;
}

static inline HSD_ZList* HSD_ZListAlloc(void)
{
    HSD_ZList* list = HSD_ObjAlloc(&zlist_alloc_data);
    memset(&list->vmtx, 0, sizeof(HSD_ZList) - offsetof(HSD_ZList, vmtx));
    return list;
}

static inline void ZListReset(void)
{
    zlist_top = NULL;
    zlist_bottom = &zlist_top;
    zlist_texedge_top = NULL;
    zlist_texedge_bottom = &zlist_texedge_top;
    zlist_texedge_nb = 0;
    zlist_xlu_top = NULL;
    zlist_xlu_bottom = &zlist_xlu_top;
    zlist_xlu_nb = 0;
}

static inline BOOL JObjUsesDObj(HSD_JObj* jobj)
{
    return (jobj->flags & (JOBJ_PTCL | JOBJ_SPLINE)) ? FALSE : TRUE;
}

static inline GXColor GetEraseColor(void)
{
    return erase_color;
}

static inline void DrawEraseVertex(f32 x, f32 y, f32 z, const GXColor* color,
                                   u8 s, u8 t)
{
    GXPosition3f32(x, y, z);
    GXColor4u8(color->r, color->g, color->b, color->a);
    GXTexCoord2u8(s, t);
}

static inline void CrossWithUnitZ(Vec* axis, Vec* cross)
{
    PSVECCrossProduct(axis, &(Vec) { 0.0f, 0.0f, 1.0f }, cross);
}

void _HSD_DispForgetMemory(void* lo, void* hi)
{
    ZListReset();
}

void HSD_EraseRect(f32 top, f32 bottom, f32 left, f32 right, f32 z,
                  int enable_color, int enable_alpha, int enable_depth)
{
    GXTexObj depth_tex;

    if (!enable_color && !enable_alpha && !enable_depth) {
        return;
    }

    if (enable_depth) {
        GXInitTexObj(&depth_tex, depth_image, 4, 4, GX_TF_Z8, GX_REPEAT, GX_REPEAT,
                     GX_FALSE);
        GXLoadTexObj(&depth_tex, GX_TEXMAP0);
        GXSetNumTexGens(1);
        GXSetTexCoordGen(GX_TEXCOORD0, GX_TG_MTX2x4, GX_TG_TEX0, GX_IDENTITY);
        GXSetNumTevStages(1);
        GXSetTevOrder(GX_TEVSTAGE0, GX_TEXCOORD0, GX_TEXMAP0, GX_COLOR0A0);
        GXSetTevOp(GX_TEVSTAGE0, GX_PASSCLR);
        GXSetZTexture(GX_ZT_REPLACE, GX_TF_Z8, 0);
    } else {
        GXSetNumTexGens(0);
        GXSetNumTevStages(1);
        GXSetTevOrder(GX_TEVSTAGE0, GX_TEXCOORD_NULL, GX_TEXMAP_NULL,
                      GX_COLOR0A0);
        GXSetTevOp(GX_TEVSTAGE0, GX_PASSCLR);
    }

    GXSetCullMode(GX_CULL_NONE);
    GXSetAlphaCompare(GX_ALWAYS, 0, GX_AOP_OR, GX_ALWAYS, 0);
    GXSetZCompLoc(GX_TRUE);
    GXSetZMode(GX_ENABLE, GX_ALWAYS, enable_depth ? GX_ENABLE : GX_DISABLE);
    GXSetBlendMode(GX_BM_LOGIC, GX_BL_ONE, GX_BL_ZERO, GX_LO_COPY);
    GXSetColorUpdate(enable_color ? GX_ENABLE : GX_DISABLE);
    GXSetAlphaUpdate(enable_alpha ? GX_ENABLE : GX_DISABLE);

    GXSetNumChans(1);
    GXSetChanCtrl(GX_COLOR0A0, GX_DISABLE, GX_SRC_REG, GX_SRC_VTX, GX_LIGHT_NULL,
                  GX_DF_NONE, GX_AF_NONE);

    GXClearVtxDesc();
    GXSetVtxAttrFmt(GX_VTXFMT0, GX_VA_POS, GX_POS_XYZ, GX_F32, 0);
    GXSetVtxAttrFmt(GX_VTXFMT0, GX_VA_CLR0, GX_CLR_RGBA, GX_RGBA8, 0);
    GXSetVtxAttrFmt(GX_VTXFMT0, GX_VA_TEX0, GX_TEX_ST, GX_U8, 0);
    GXLoadPosMtxImm(HSD_identityMtx, GX_PNMTX0);
    GXSetCurrentMtx(GX_PNMTX0);
    GXSetVtxDesc(GX_VA_POS, GX_DIRECT);
    GXSetVtxDesc(GX_VA_CLR0, GX_DIRECT);
    GXSetVtxDesc(GX_VA_TEX0, GX_DIRECT);

    {
        GXColor color = GetEraseColor();
        GXBegin(GX_QUADS, GX_VTXFMT0, 4);
        DrawEraseVertex(left, top, z, &color, 0, 0);
        DrawEraseVertex(right, top, z, &color, 1, 0);
        DrawEraseVertex(right, bottom, z, &color, 1, 1);
        DrawEraseVertex(left, bottom, z, &color, 0, 1);
        GXEnd();
    }

    GXSetZTexture(GX_ZT_DISABLE, GX_TF_Z8, 0);
    HSD_StateInvalidate(HSD_STATE_ALL);
}

void HSD_SetEraseColor(u8 r, u8 g, u8 b, u8 a)
{
    erase_color.r = r;
    erase_color.g = g;
    erase_color.b = b;
    erase_color.a = a;
}

void HSD_JObjSetSPtclCallback(void (*callback)(s32, s32, s32, HSD_JObj*))
{
    sptcl_callback = callback;
}

void HSD_JObjDisp(HSD_JObj* jobj, Mtx vmtx, HSD_TrspMask trsp_mask, u32 rendermode)
{
    HSD_SList* particle;

    if (jobj != NULL) {
        if (JObjUsesDObj(jobj)) {
            HSD_JObjDispDObj(jobj, vmtx, trsp_mask, rendermode);
        } else if ((jobj->flags & JOBJ_PTCL) && sptcl_callback != NULL) {
            for (particle = jobj->u.ptcl; particle != NULL; particle = particle->next) {
                if ((u32) particle->data & JOBJ_PTCL_PENDING) {
                    u32 bank = (u32) particle->data & JOBJ_PTCL_BANK_MASK;
                    u32 offset = ((u32) particle->data & JOBJ_PTCL_OFFSET_MASK) >>
                                 JOBJ_PTCL_OFFSET_SHIFT;
                    sptcl_callback(0, bank, offset, jobj);
                }
                particle->data = (void*) ((u32) particle->data & ~JOBJ_PTCL_PENDING);
            }
        }
    }
}

void HSD_RenderStateClear(void)
{
    HSD_ZList* list = zlist_top;

    while (list != NULL) {
        HSD_ZList* next = list->next;
        if (list->vmtx != NULL) {
            HSD_MtxFree(list->vmtx);
        }
        HSD_ObjFree(&zlist_alloc_data, list);
        list = next;
    }
    ZListReset();
}

void HSD_RenderStateUpdate(void)
{
    HSD_ZList* list;
    HSD_CObj* cobj = HSD_CObjGetCurrent();
    MtxPtr vmtx = HSD_CObjGetViewingMtxPtrDirect(cobj);

    for (list = zlist_texedge_top; list != NULL; list = list->sort.texedge) {
        HSD_JOBJ_METHOD(list->jobj)->disp(list->jobj, list->vmtx ? list->vmtx : vmtx,
                                         list->pmtx, HSD_TRSP_TEXEDGE, list->rendermode);
    }
    for (list = zlist_xlu_top; list != NULL; list = list->sort.xlu) {
        HSD_JOBJ_METHOD(list->jobj)->disp(list->jobj, list->vmtx ? list->vmtx : vmtx,
                                         list->pmtx, HSD_TRSP_XLU, list->rendermode);
    }
    HSD_RenderStateClear();
}

void HSD_RenderStateFlush(void)
{
    if (zsort_sorting) {
        zlist_texedge_top = zlist_sort(zlist_texedge_top, zlist_texedge_nb,
                                       offsetof(HSD_ZList, sort.texedge));
        zlist_xlu_top = zlist_sort(zlist_xlu_top, zlist_xlu_nb,
                                   offsetof(HSD_ZList, sort.xlu));
    }
}

HSD_ZList* zlist_sort(HSD_ZList* list, int count, int offset)
{
    HSD_ZList* first;
    HSD_ZList* second;
    HSD_ZList** tail;
    int first_count, second_count;
    int i;

    if (count <= 1) {
        if (list != NULL) {
            ZLIST_NEXT(list, offset) = NULL;
        }
        return list;
    }

    first_count = count / 2;
    second_count = count - first_count;
    second = list;
    for (i = 0; i < first_count; ++i) {
        second = ZLIST_NEXT(second, offset);
    }
    first = zlist_sort(list, first_count, offset);
    second = zlist_sort(second, second_count, offset);

    list = NULL;
    tail = &list;
    while (first != NULL && second != NULL) {
        if (first->pmtx[2][3] <= second->pmtx[2][3]) {
            *tail = first;
            first = ZLIST_NEXT(first, offset);
        } else {
            *tail = second;
            second = ZLIST_NEXT(second, offset);
        }
        tail = &ZLIST_NEXT(*tail, offset);
    }

    if (first != NULL) {
        *tail = first;
    } else if (second != NULL) {
        *tail = second;
    }
    return list;
}

void HSD_JObjDispDObj(HSD_JObj* jobj, Mtx vmtx, HSD_TrspMask trsp_mask,
                      u32 rendermode)
{
    HSD_CObj* cobj;
    Mtx pmtx;

    if (!(jobj->flags & JOBJ_HIDDEN)) {
        HSD_JObjFlags trsp = jobj->flags & (trsp_mask << JOBJ_TRSP_SHIFT);
        if (trsp != 0) {
            HSD_JObjSetupMatrix(jobj);
            if (vmtx == NULL) {
                cobj = HSD_CObjGetCurrent();
                vmtx = HSD_CObjGetViewingMtxPtrDirect(cobj);
            }
            HSD_JOBJ_METHOD(jobj)->make_pmtx(jobj, vmtx, pmtx);
            if (trsp & JOBJ_OPA) {
                HSD_JOBJ_METHOD(jobj)->disp(jobj, vmtx, pmtx, HSD_TRSP_OPA, rendermode);
            }
            if (!zsort_listing) {
                if (trsp & JOBJ_TEXEDGE) {
                    HSD_JOBJ_METHOD(jobj)->disp(jobj, vmtx, pmtx, HSD_TRSP_TEXEDGE, rendermode);
                }
                if (trsp & JOBJ_XLU) {
                    HSD_JOBJ_METHOD(jobj)->disp(jobj, vmtx, pmtx, HSD_TRSP_XLU, rendermode);
                }
            } else if (trsp & (JOBJ_TEXEDGE | JOBJ_XLU)) {
                HSD_ZList* list = HSD_ZListAlloc();
                MTXCopy(pmtx, list->pmtx);
                if (vmtx != NULL) {
                    list->vmtx = HSD_MtxAlloc();
                    MTXCopy(vmtx, list->vmtx);
                }
                list->jobj = jobj;
                list->rendermode = rendermode;
                *zlist_bottom = list;
                zlist_bottom = &list->next;
                if (trsp & JOBJ_TEXEDGE) {
                    *zlist_texedge_bottom = list;
                    zlist_texedge_bottom = &list->sort.texedge;
                    ++zlist_texedge_nb;
                }
                if (trsp & JOBJ_XLU) {
                    *zlist_xlu_bottom = list;
                    zlist_xlu_bottom = &list->sort.xlu;
                    ++zlist_xlu_nb;
                }
            }
        }
    }
}

void HSD_JObjDispSub(HSD_JObj* jobj, Mtx vmtx, Mtx pmtx,
                     HSD_TrspMask trsp_mask, u32 rendermode)
{
    HSD_DObj* dobj;
    HSD_DObjRenderMode dobj_trsp;

    HSD_JObjSetCurrent(jobj);
    dobj_trsp = trsp_mask << DOBJ_TRSP_SHIFT;
    if (!(rendermode & HSD_RENDER_SKIP_MATERIAL)) {
        if (jobj->flags & JOBJ_SPECULAR) {
            HSD_LObjSetupSpecularInit(pmtx);
        }
    }
    HSD_PObjClearMtxMark(NULL, 0);
    for (dobj = jobj->u.dobj; dobj != NULL; dobj = dobj->next) {
        if (dobj->flags & HSD_DOBJ_RENDERMODE_HIDDEN) {
            continue;
        }
        if (dobj->flags & dobj_trsp) {
            HSD_DObjSetCurrent(dobj);
            HSD_DOBJ_METHOD(dobj)->disp(dobj, vmtx, pmtx, rendermode);
        }
    }
    HSD_DObjSetCurrent(NULL);
    HSD_JObjSetCurrent(NULL);
}

MtxPtr _HSD_mkEnvelopeModelNodeMtx(HSD_JObj* jobj, Mtx mtx)
{
    if (jobj->flags & JOBJ_SKELETON_ROOT) {
        return NULL;
    } else {
        HSD_JObj* x = HSD_JObjFindSkeleton(jobj);
        HSD_ASSERT(468, x);

        if (x == jobj) {
            MTXInverse(x->envelopemtx, mtx);
        } else if (x->flags & JOBJ_SKELETON_ROOT) {
            HSD_MtxInverseConcat(x->mtx, jobj->mtx, mtx);
        } else {
            Mtx envelope;
            MTXConcat(x->mtx, x->envelopemtx, envelope);
            HSD_MtxInverseConcat(envelope, jobj->mtx, mtx);
        }
        return mtx;
    }
}

void HSD_JObjMakePositionMtx(HSD_JObj* jobj, Mtx vmtx, Mtx pmtx)
{
    Mtx mtx;

    if (jobj->flags & JOBJ_BILLBOARD_FIELD) {
        MTXConcat(vmtx, jobj->mtx, mtx);
        switch (jobj->flags & JOBJ_BILLBOARD_FIELD) {
        case JOBJ_BILLBOARD:
            mkBillBoardMtx(jobj, mtx, pmtx);
            break;
        case JOBJ_VBILLBOARD:
            mkVBillBoardMtx(jobj, mtx, pmtx);
            break;
        case JOBJ_HBILLBOARD:
            mkHBillBoardMtx(jobj, mtx, pmtx);
            break;
        case JOBJ_RBILLBOARD:
            mkRBillBoardMtx(jobj, mtx, pmtx);
            break;
        default:
            HSD_ERR(368, "unkown type of billboard.\n");
        }
    } else {
        MTXConcat(vmtx, jobj->mtx, pmtx);
    }
}

void mkRBillBoardMtx(HSD_JObj* jobj, MtxPtr src, MtxPtr dst)
{
    Mtx rot, scl;
    f32 sx, sy, sz;

    sx = HSD_MtxColMag(src, 0);
    sy = HSD_MtxColMag(src, 1);
    sz = HSD_MtxColMag(src, 2);
    MTXScale(scl, sx, sy, sz);
    MTXRotRad(rot, 'z', jobj->rotation.z);
    rot[0][3] = src[0][3];
    rot[1][3] = src[1][3];
    rot[2][3] = src[2][3];
    MTXConcat(rot, scl, dst);
}

void mkBillBoardMtx(HSD_JObj* jobj, MtxPtr src, MtxPtr dst)
{
    Vec ax, ay, az, pos;
    f32 sx, sy, sz, mag;

    sx = HSD_MtxColMag(src, 0);
    sz = HSD_MtxColMag(src, 2);
    HSD_MtxColVec(src, 1, &ay);
    sy = VECMag(&ay);
    HSD_MtxColVec(src, 3, &pos);

    if (jobj->flags & JOBJ_PBILLBOARD) {
        PSVECScale(&pos, &az, -1.0f / (HSD_EPSILON + VECMag(&pos)));
    } else {
        az.x = 0.0f;
        az.y = 0.0f;
        az.z = 1.0f;
    }
    PSVECScale(&ay, &ay, 1.0f / (sy + HSD_EPSILON));
    VECCrossProduct(&ay, &az, &ax);
    mag = VECMag(&ax);
    if (mag >= HSD_EPSILON) {
        sx /= mag;
        VECCrossProduct(&az, &ax, &ay);
        sy /= HSD_EPSILON + VECMag(&ay);
    } else {
        ay.y = HSD_EPSILON + HSD_SqrtfBits(az.x * az.x + az.z * az.z);
        ay.x = -az.y / ay.y * az.x;
        ay.z = -az.y / ay.y * az.z;
        VECCrossProduct(&ay, &az, &ax);
        sx /= HSD_EPSILON + VECMag(&ax);
    }

    dst[0][0] = sx * ax.x;
    dst[1][0] = sx * ax.y;
    dst[2][0] = sx * ax.z;
    dst[0][1] = sy * ay.x;
    dst[1][1] = sy * ay.y;
    dst[2][1] = sy * ay.z;
    dst[0][2] = sz * az.x;
    dst[1][2] = sz * az.y;
    dst[2][2] = sz * az.z;
    HSD_MtxSetColVec(dst, 3, &pos);
}

void mkHBillBoardMtx(HSD_JObj* jobj, MtxPtr src, MtxPtr dst)
{
    Vec position;
    Vec sourceX;
    Vec yAxis;
    Vec zAxis;
    Vec xAxis;
    f32 magnitude;
    f32 yScale;
    f32 zScale;

    HSD_MtxColVec(src, 3, &position);
    HSD_MtxColVec(src, 0, &sourceX);
    PSVECScale(&sourceX, &xAxis, 1.0f / (HSD_EPSILON + VECMag(&sourceX)));
    yScale = HSD_MtxColMag(src, 1);
    zScale = HSD_MtxColMag(src, 2);
    if (jobj->flags & JOBJ_PBILLBOARD) {
        yAxis.y = HSD_SqrtfBits(position.x * position.x + position.z * position.z) + HSD_EPSILON;
        yAxis.x = -position.y / yAxis.y * position.x;
        yAxis.z = -position.y / yAxis.y * position.z;
        PSVECNormalize(&yAxis, &yAxis);
    } else {
        yAxis.x = 0.0f;
        yAxis.y = 1.0f;
        yAxis.z = 0.0f;
    }
    PSVECCrossProduct(&xAxis, &yAxis, &zAxis);
    magnitude = VECMag(&zAxis);
    if (!(magnitude < HSD_EPSILON)) {
        zScale /= magnitude;
        PSVECCrossProduct(&zAxis, &xAxis, &yAxis);
        yScale /= HSD_EPSILON + VECMag(&yAxis);
        HSD_MtxSetColVec(dst, 0, &sourceX);
        dst[0][1] = yScale * yAxis.x;
        dst[1][1] = yScale * yAxis.y;
        dst[2][1] = yScale * yAxis.z;
        dst[0][2] = zScale * zAxis.x;
        dst[1][2] = zScale * zAxis.y;
        dst[2][2] = zScale * zAxis.z;
        HSD_MtxSetColVec(dst, 3, &position);
    } else {
        PSMTXCopy(src, dst);
    }
}

void mkVBillBoardMtx(HSD_JObj* jobj, MtxPtr src, MtxPtr dst)
{
    Vec position;
    Vec xAxis;
    Vec yAxis;
    Vec zAxis;
    Vec unitY;
    f32 xScale;
    f32 zScale;
    f32 magnitude;

    HSD_MtxColVec(src, 3, &position);
    HSD_MtxColVec(src, 1, &yAxis);
    PSVECScale(&yAxis, &unitY, 1.0f / (HSD_EPSILON + VECMag(&yAxis)));
    xScale = HSD_MtxColMag(src, 0);
    zScale = HSD_MtxColMag(src, 2);
    if (jobj->flags & JOBJ_PBILLBOARD) {
        PSVECScale(&position, &zAxis, -1.0f / (HSD_EPSILON + VECMag(&position)));
        PSVECCrossProduct(&unitY, &zAxis, &xAxis);
    } else {
        CrossWithUnitZ(&unitY, &xAxis);
    }
    magnitude = VECMag(&xAxis);
    if (!(magnitude < HSD_EPSILON)) {
        xScale /= magnitude;
        PSVECCrossProduct(&xAxis, &unitY, &zAxis);
        zScale /= HSD_EPSILON + VECMag(&zAxis);
        dst[0][0] = xScale * xAxis.x;
        dst[1][0] = xScale * xAxis.y;
        dst[2][0] = xScale * xAxis.z;
        HSD_MtxSetColVec(dst, 1, &yAxis);
        dst[0][2] = zScale * zAxis.x;
        dst[1][2] = zScale * zAxis.y;
        dst[2][2] = zScale * zAxis.z;
        HSD_MtxSetColVec(dst, 3, &position);
    } else {
        PSMTXCopy(src, dst);
    }
}

void HSD_ZListInitAllocData(void)
{
    HSD_ObjAllocInit(&zlist_alloc_data, sizeof(HSD_ZList), 4);
}
