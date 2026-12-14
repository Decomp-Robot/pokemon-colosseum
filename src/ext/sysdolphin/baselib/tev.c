#include <dolphin/gx.h>
#include <string.h>
#include <sysdolphin/baselib/debug.h>
#include <sysdolphin/baselib/tev.h>
#include <sysdolphin/baselib/texp.h>

#define HSD_CHAN_ENABLE_INVALID ((GXBool) -1)
#define HSD_CHAN_CTRL_COUNT 4
#define HSD_CHAN_PAIR_COUNT 2
#define HSD_CHAN_CTRL_INDEX_MASK (HSD_CHAN_CTRL_COUNT - 1)
#define HSD_CHAN_PAIR_INDEX_MASK (HSD_CHAN_PAIR_COUNT - 1)
#define HSD_CHAN_ALPHA_INDEX_OFFSET HSD_CHAN_PAIR_COUNT
#define HSD_CHAN_ALPHA_MASK 0x000000FFU
#define HSD_CHAN_RGB_MASK (~HSD_CHAN_ALPHA_MASK)

typedef struct _HSD_TevRegCache {
    GXColorS10 color;
    s32 dirty;
} HSD_TevRegCache;

HSD_TevRegCache TevReg[GX_MAX_TEVREG] = {0};

#define HSD_CHAN_DESC_INIT(chan)                                                \
    {NULL, chan, 0, {{0, 0, 0, 0}}, {{0, 0, 0, 0}}, HSD_CHAN_ENABLE_INVALID,     \
     GX_SRC_REG, GX_SRC_REG, GX_LIGHT_NULL, GX_DF_NONE, GX_AF_NONE, 0}

#define HSD_CHAN_DESC_DEFAULTS                                                 \
    {HSD_CHAN_DESC_INIT(GX_COLOR0), HSD_CHAN_DESC_INIT(GX_COLOR1),                \
     HSD_CHAN_DESC_INIT(GX_ALPHA0), HSD_CHAN_DESC_INIT(GX_ALPHA1)}

static HSD_ChanDesc hsdChanDescCache[HSD_CHAN_CTRL_COUNT] = HSD_CHAN_DESC_DEFAULTS;
static HSD_ChanDesc hsdChanDescDefault[HSD_CHAN_CTRL_COUNT] = HSD_CHAN_DESC_DEFAULTS;

static s32 hsdTevStageNum;
static s32 hsdChanAmbDirty[HSD_CHAN_PAIR_COUNT];
static s32 hsdChanMatDirty[HSD_CHAN_PAIR_COUNT];
static s32 hsdNumChans;
static s32 hsdTexGenNum;

static inline GXTevStageID HSD_TevStageIDFromIndexInternal(s32 index)
{
    switch (index) {
    case 0:
        return GX_TEVSTAGE0;
    case 1:
        return GX_TEVSTAGE1;
    case 2:
        return GX_TEVSTAGE2;
    case 3:
        return GX_TEVSTAGE3;
    case 4:
        return GX_TEVSTAGE4;
    case 5:
        return GX_TEVSTAGE5;
    case 6:
        return GX_TEVSTAGE6;
    case 7:
        return GX_TEVSTAGE7;
    case 8:
        return GX_TEVSTAGE8;
    case 9:
        return GX_TEVSTAGE9;
    case 10:
        return GX_TEVSTAGE10;
    case 11:
        return GX_TEVSTAGE11;
    case 12:
        return GX_TEVSTAGE12;
    case 13:
        return GX_TEVSTAGE13;
    case 14:
        return GX_TEVSTAGE14;
    case 15:
        return GX_TEVSTAGE15;
    default:
        HSD_ASSERT(806, 0);
        return GX_TEVSTAGE15;
    }
}

static inline void HSD_TevDescSetOne(HSD_TevDesc* desc)
{
    GXSetTevOrder(desc->stage, desc->texCoord, desc->texMap, desc->colorChannel);
    if (desc->type == HSD_TEVDESC_SIMPLE) {
        GXSetTevOp(desc->stage, desc->colorOp.mode);
        GXSetTevSwapMode(desc->stage, GX_TEV_SWAP0, GX_TEV_SWAP0);
    } else {
        GXSetTevColorOp(desc->stage, desc->colorOp.op, desc->colorBias, desc->colorScale, desc->colorClamp, desc->colorReg);
        GXSetTevColorIn(desc->stage, desc->colorInA, desc->colorInB, desc->colorInC, desc->colorInD);
        GXSetTevAlphaOp(desc->stage, desc->alphaOp, desc->alphaBias, desc->alphaScale, desc->alphaClamp, desc->alphaReg);
        GXSetTevAlphaIn(desc->stage, desc->alphaInA, desc->alphaInB, desc->alphaInC, desc->alphaInD);
        GXSetTevSwapModeTable(desc->rasSwapSel, desc->swapTable[GX_CH_RED],
                              desc->swapTable[GX_CH_GREEN], desc->swapTable[GX_CH_BLUE],
                              desc->swapTable[GX_CH_ALPHA]);
        if (desc->texSwapSel != desc->rasSwapSel) {
            GXSetTevSwapModeTable(desc->texSwapSel, desc->swapTable[GX_CH_RED],
                                  desc->swapTable[GX_CH_GREEN], desc->swapTable[GX_CH_BLUE],
                                  desc->swapTable[GX_CH_ALPHA]);
        }
        GXSetTevSwapMode(desc->stage, desc->rasSwapSel, desc->texSwapSel);
        GXSetTevKColorSel(desc->stage, desc->kColorSel);
        GXSetTevKAlphaSel(desc->stage, desc->kAlphaSel);
    }
}

void HSD_StateInvalidateTexCoordGen(void)
{
    hsdTexGenNum = 0;
}

void HSD_StateInvalidateTevRegister(void)
{
    s32 i;

    for (i = 0; i < GX_MAX_TEVREG; i++) {
        TevReg[i].dirty = 0;
    }
}

void HSD_StateInvalidateTevStage(void)
{
    GXTevStageID stage;

    for (stage = GX_TEVSTAGE0; stage < GX_MAX_TEVSTAGE; stage++) {
        GXSetTevDirect(stage);
    }
    GXSetNumIndStages(0);
    hsdTevStageNum = 0;
}

void HSD_StateInvalidateColorChannel(void)
{
    memcpy(hsdChanDescCache, hsdChanDescDefault, sizeof(hsdChanDescCache));
    hsdChanAmbDirty[GX_COLOR0] = 1;
    hsdChanAmbDirty[GX_COLOR1] = 1;
    hsdChanMatDirty[GX_COLOR0] = 1;
    hsdChanMatDirty[GX_COLOR1] = 1;
    hsdNumChans = -1;
}


static inline GXTevRegID HSD_TevRegIDFromIndex(u32 i)
{
    switch (i) {
    case 0:
        return GX_TEVREG0;
    case 1:
        return GX_TEVREG1;
    case 2:
        return GX_TEVREG2;
    case 3:
        return GX_TEVPREV;
    default:
        return GX_TEVREG0;
    }
}

void HSD_TevRegUpdate(void)
{
    u32 i;

    for (i = 0; i < GX_MAX_TEVREG; i++) {
        if (TevReg[i].dirty != 0) {
            GXSetTevColorS10(HSD_TevRegIDFromIndex(i), TevReg[i].color);
            TevReg[i].dirty = 0;
        }
    }
}

GXTevStageID HSD_TevStageIDFromIndex(s32 index)
{
    return HSD_TevStageIDFromIndexInternal(index);
}

static inline void HSD_TevFlushNumStagesInternal(void)
{
    GXSetNumTevStages(hsdTevStageNum);
    hsdTevStageNum = 0;
}

void HSD_TevDescSetList(HSD_TevDesc* desc)
{
    s32 maxNumStages;

    maxNumStages = 0;
    while (desc != NULL) {
        s32 numStages;

        switch (desc->stage) {
        case GX_TEVSTAGE0:
            numStages = 1;
            break;
        case GX_TEVSTAGE1:
            numStages = 2;
            break;
        case GX_TEVSTAGE2:
            numStages = 3;
            break;
        case GX_TEVSTAGE3:
            numStages = 4;
            break;
        case GX_TEVSTAGE4:
            numStages = 5;
            break;
        case GX_TEVSTAGE5:
            numStages = 6;
            break;
        case GX_TEVSTAGE6:
            numStages = 7;
            break;
        case GX_TEVSTAGE7:
            numStages = 8;
            break;
        case GX_TEVSTAGE8:
            numStages = 9;
            break;
        case GX_TEVSTAGE9:
            numStages = 10;
            break;
        case GX_TEVSTAGE10:
            numStages = 11;
            break;
        case GX_TEVSTAGE11:
            numStages = 12;
            break;
        case GX_TEVSTAGE12:
            numStages = 13;
            break;
        case GX_TEVSTAGE13:
            numStages = 14;
            break;
        case GX_TEVSTAGE14:
            numStages = 15;
            break;
        case GX_TEVSTAGE15:
            numStages = GX_MAX_TEVSTAGE;
            break;
        default:
            HSD_ASSERT(890, 0);
            numStages = 0;
            break;
        }
        if (numStages > maxNumStages) {
            maxNumStages = numStages;
        }
        HSD_TevDescSetOne(desc);
        desc = desc->next;
    }
    hsdTevStageNum = maxNumStages;
    HSD_TevFlushNumStagesInternal();
}

void HSD_TevDescSet(HSD_TevDesc* desc)
{
    HSD_TevDescSetOne(desc);
}

void HSD_TevFlushNumStages(void)
{
    HSD_TevFlushNumStagesInternal();
}

GXTevStageID HSD_TevAllocStageID(void)
{
    return HSD_TevStageIDFromIndexInternal(hsdTevStageNum++);
}

s32 HSD_TevGetNumStages(void)
{
    return hsdTevStageNum;
}

void HSD_TExpClearCurrent(void)
{
    hsdTevStageNum = 0;
}

void HSD_TexGenFlushNum(void)
{
    GXSetNumTexGens(hsdTexGenNum);
    hsdTexGenNum = 0;
}

void HSD_TexGenUpdateNum(GXTexCoordID coord)
{
    s32 numTexGens;

    switch (coord) {
    case GX_TEXCOORD0:
        numTexGens = 1;
        break;
    case GX_TEXCOORD1:
        numTexGens = 2;
        break;
    case GX_TEXCOORD2:
        numTexGens = 3;
        break;
    case GX_TEXCOORD3:
        numTexGens = 4;
        break;
    case GX_TEXCOORD4:
        numTexGens = 5;
        break;
    case GX_TEXCOORD5:
        numTexGens = 6;
        break;
    case GX_TEXCOORD6:
        numTexGens = 7;
        break;
    case GX_TEXCOORD7:
        numTexGens = GX_MAX_TEXCOORD;
        break;
    case GX_TEXCOORD_NULL:
        numTexGens = 0;
        break;
    default:
        HSD_ASSERT(1107, 0);
        numTexGens = 0;
        break;
    }
    if (numTexGens > hsdTexGenNum) {
        hsdTexGenNum = numTexGens;
    }
}

static inline void HSD_GXSetNumChansInternal(s32 numChans)
{
    if (hsdNumChans != numChans) {
        GXSetNumChans(numChans);
        hsdNumChans = numChans;
    }
}

void HSD_ChanDescSetList(HSD_ChanDesc* desc)
{
    s32 maxNumChans;

    maxNumChans = 0;
    while (desc != NULL) {
        s32 numChans;

        switch (desc->chan) {
        case GX_COLOR0:
            numChans = 1;
            break;
        case GX_COLOR1:
            numChans = 2;
            break;
        case GX_ALPHA0:
            numChans = 1;
            break;
        case GX_ALPHA1:
            numChans = 2;
            break;
        case GX_COLOR0A0:
            numChans = 1;
            break;
        case GX_COLOR1A1:
            numChans = 2;
            break;
        case GX_COLOR_NULL:
            numChans = 0;
            break;
        default:
            HSD_ASSERT(753, 0);
            numChans = 0;
            break;
        }
        if (numChans > maxNumChans) {
            maxNumChans = numChans;
        }
        HSD_ChanDescSet(desc);
        desc = desc->next;
    }
    HSD_GXSetNumChansInternal((u8) maxNumChans);
}

void HSD_GXSetNumChans(s32 numChans)
{
    HSD_GXSetNumChansInternal(numChans);
}

void HSD_ChanCtrlClear(GXChannelID chan)
{
    s32 idx = chan & HSD_CHAN_CTRL_INDEX_MASK;
    GXColorSrc ambSrc;
    GXColorSrc matSrc;
    GXDiffuseFn diffFn;
    GXAttnFn attnFn;

    switch (chan) {
    case GX_COLOR0A0:
    case GX_COLOR1A1:
        if (hsdChanDescCache[idx].enable != GX_DISABLE ||
            hsdChanDescCache[idx + HSD_CHAN_ALPHA_INDEX_OFFSET].enable != GX_DISABLE) {
            hsdChanDescCache[idx].enable =
                hsdChanDescCache[idx + HSD_CHAN_ALPHA_INDEX_OFFSET].enable = GX_DISABLE;
            hsdChanDescCache[idx].lightMask =
                hsdChanDescCache[idx + HSD_CHAN_ALPHA_INDEX_OFFSET].lightMask = GX_LIGHT_NULL;
            ambSrc = hsdChanDescCache[idx].ambSrc;
            matSrc = hsdChanDescCache[idx].matSrc;
            diffFn = hsdChanDescCache[idx].diffFn;
            attnFn = hsdChanDescCache[idx].attnFn;
            hsdChanDescCache[idx + HSD_CHAN_ALPHA_INDEX_OFFSET].ambSrc = ambSrc;
            hsdChanDescCache[idx + HSD_CHAN_ALPHA_INDEX_OFFSET].matSrc = matSrc;
            hsdChanDescCache[idx + HSD_CHAN_ALPHA_INDEX_OFFSET].diffFn = diffFn;
            hsdChanDescCache[idx + HSD_CHAN_ALPHA_INDEX_OFFSET].attnFn = attnFn;
            GXSetChanCtrl(chan, GX_DISABLE, ambSrc, matSrc, GX_LIGHT_NULL, diffFn, attnFn);
        }
        break;
    default:
        if (hsdChanDescCache[idx].enable != GX_DISABLE) {
            hsdChanDescCache[idx].enable = GX_DISABLE;
            hsdChanDescCache[idx].lightMask = GX_LIGHT_NULL;
            ambSrc = hsdChanDescCache[idx].ambSrc;
            matSrc = hsdChanDescCache[idx].matSrc;
            diffFn = hsdChanDescCache[idx].diffFn;
            attnFn = hsdChanDescCache[idx].attnFn;
            GXSetChanCtrl(chan, GX_DISABLE, ambSrc, matSrc, GX_LIGHT_NULL, diffFn, attnFn);
        }
        break;
    }
}

#define HSD_CHAN_COLOR_COPY_RGB(dst, src)                                     \
    do {                                                                      \
        HSD_ChanColor* cachedColor = (dst);                                   \
        cachedColor->bits = (cachedColor->bits & HSD_CHAN_ALPHA_MASK) |       \
                            ((src)->bits & HSD_CHAN_RGB_MASK);                \
    } while (0)

static inline void HSD_ChanAmbColorFlush(const HSD_ChanDesc* desc, s32 colorIndex)
{
    hsdChanAmbDirty[colorIndex] = 0;
    GXSetChanAmbColor(colorIndex + GX_COLOR0A0, desc->ambColor.color);
    hsdChanDescCache[colorIndex].ambColor.color = desc->ambColor.color;
}

static inline void HSD_ChanAmbColorSet(const HSD_ChanDesc* desc, GXChannelID chan, s32 colorIndex)
{
    if (chan == GX_COLOR0A0 || chan == GX_COLOR1A1) {
        const HSD_ChanColor* requested = &desc->ambColor;
        const HSD_ChanColor* cached = &hsdChanDescCache[colorIndex].ambColor;

        if (requested->bits == cached->bits) {
            return;
        }
        hsdChanDescCache[colorIndex].ambColor.color = desc->ambColor.color;
    } else if (chan == GX_COLOR0 || chan == GX_COLOR1) {
        const HSD_ChanColor* requested = &desc->ambColor;
        const HSD_ChanColor* cached = &hsdChanDescCache[colorIndex].ambColor;

        if (((requested->bits ^ cached->bits) & HSD_CHAN_RGB_MASK) == 0) {
            return;
        }
        HSD_CHAN_COLOR_COPY_RGB(&hsdChanDescCache[colorIndex].ambColor,
                                &desc->ambColor);
    } else {
        if (desc->ambColor.color.a == hsdChanDescCache[colorIndex].ambColor.color.a) {
            return;
        }
        hsdChanDescCache[colorIndex].ambColor.color.a = desc->ambColor.color.a;
    }
    GXSetChanAmbColor(chan, desc->ambColor.color);
}

static inline void HSD_ChanMatColorFlush(const HSD_ChanDesc* desc, s32 colorIndex)
{
    hsdChanMatDirty[colorIndex] = 0;
    GXSetChanMatColor(colorIndex + GX_COLOR0A0, desc->matColor.color);
    hsdChanDescCache[colorIndex].matColor.color = desc->matColor.color;
}

static inline void HSD_ChanMatColorSet(const HSD_ChanDesc* desc, GXChannelID chan, s32 colorIndex)
{
    if (chan == GX_COLOR0A0 || chan == GX_COLOR1A1) {
        const HSD_ChanColor* requested = &desc->matColor;
        const HSD_ChanColor* cached = &hsdChanDescCache[colorIndex].matColor;

        if (requested->bits == cached->bits) {
            return;
        }
        hsdChanDescCache[colorIndex].matColor.color = desc->matColor.color;
    } else if (chan == GX_COLOR0 || chan == GX_COLOR1) {
        const HSD_ChanColor* requested = &desc->matColor;
        const HSD_ChanColor* cached = &hsdChanDescCache[colorIndex].matColor;

        if (((requested->bits ^ cached->bits) & HSD_CHAN_RGB_MASK) == 0) {
            return;
        }
        HSD_CHAN_COLOR_COPY_RGB(&hsdChanDescCache[colorIndex].matColor,
                                &desc->matColor);
    } else {
        if (desc->matColor.color.a == hsdChanDescCache[colorIndex].matColor.color.a) {
            return;
        }
        hsdChanDescCache[colorIndex].matColor.color.a = desc->matColor.color.a;
    }
    GXSetChanMatColor(chan, desc->matColor.color);
}

void HSD_ChanDescSet(HSD_ChanDesc* desc)
{
    s32 ctrlIndex;
    GXChannelID chan;
    s32 colorIndex;

    if (desc == NULL || desc->chan == GX_COLOR_NULL) {
        return;
    }
    chan = desc->chan;
    ctrlIndex = chan & HSD_CHAN_CTRL_INDEX_MASK;
    colorIndex = chan & HSD_CHAN_PAIR_INDEX_MASK;
    if (desc->enable != GX_DISABLE && desc->ambSrc == GX_SRC_REG) {
        if (hsdChanAmbDirty[colorIndex] != 0) {
            HSD_ChanAmbColorFlush(desc, colorIndex);
        } else {
            HSD_ChanAmbColorSet(desc, chan, colorIndex);
        }
    }
    if (desc->matSrc == GX_SRC_REG) {
        if (hsdChanMatDirty[colorIndex] != 0) {
            HSD_ChanMatColorFlush(desc, colorIndex);
        } else {
            HSD_ChanMatColorSet(desc, chan, colorIndex);
        }
    }
    if (desc->enable != hsdChanDescCache[ctrlIndex].enable ||
        desc->ambSrc != hsdChanDescCache[ctrlIndex].ambSrc ||
        desc->matSrc != hsdChanDescCache[ctrlIndex].matSrc ||
        desc->lightMask != hsdChanDescCache[ctrlIndex].lightMask ||
        desc->diffFn != hsdChanDescCache[ctrlIndex].diffFn ||
        desc->attnFn != hsdChanDescCache[ctrlIndex].attnFn) {
        GXSetChanCtrl(chan, desc->enable, desc->ambSrc, desc->matSrc, desc->lightMask, desc->diffFn, desc->attnFn);
        hsdChanDescCache[ctrlIndex].enable = desc->enable;
        hsdChanDescCache[ctrlIndex].ambSrc = desc->ambSrc;
        hsdChanDescCache[ctrlIndex].matSrc = desc->matSrc;
        hsdChanDescCache[ctrlIndex].lightMask = desc->lightMask;
        hsdChanDescCache[ctrlIndex].diffFn = desc->diffFn;
        hsdChanDescCache[ctrlIndex].attnFn = desc->attnFn;
        if (chan == GX_COLOR0A0 || chan == GX_COLOR1A1) {
            hsdChanDescCache[ctrlIndex + HSD_CHAN_ALPHA_INDEX_OFFSET].enable = desc->enable;
            hsdChanDescCache[ctrlIndex + HSD_CHAN_ALPHA_INDEX_OFFSET].ambSrc = desc->ambSrc;
            hsdChanDescCache[ctrlIndex + HSD_CHAN_ALPHA_INDEX_OFFSET].matSrc = desc->matSrc;
            hsdChanDescCache[ctrlIndex + HSD_CHAN_ALPHA_INDEX_OFFSET].lightMask = desc->lightMask;
            hsdChanDescCache[ctrlIndex + HSD_CHAN_ALPHA_INDEX_OFFSET].diffFn = desc->diffFn;
            hsdChanDescCache[ctrlIndex + HSD_CHAN_ALPHA_INDEX_OFFSET].attnFn = desc->attnFn;
        }
    }
}
