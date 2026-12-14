#ifndef SYSDOLPHIN_BASELIB_TEV_H
#define SYSDOLPHIN_BASELIB_TEV_H

#include <dolphin/gx/GXEnum.h>
#include <dolphin/gx/GXStruct.h>
#include <dolphin/types.h>

typedef enum _HSD_TevDescType {
    HSD_TEVDESC_SIMPLE,
    HSD_TEVDESC_FULL
} HSD_TevDescType;

typedef struct _HSD_TevDesc {
    struct _HSD_TevDesc* next;
    u32 type;
    GXTevStageID stage;
    GXTexCoordID texCoord;
    GXTexMapID texMap;
    GXChannelID colorChannel;
    union {
        GXTevMode mode;
        GXTevOp op;
    } colorOp;
    GXTevColorArg colorInA;
    GXTevColorArg colorInB;
    GXTevColorArg colorInC;
    GXTevColorArg colorInD;
    GXTevScale colorScale;
    GXTevBias colorBias;
    GXBool colorClamp;
    GXTevRegID colorReg;
    GXTevOp alphaOp;
    GXTevAlphaArg alphaInA;
    GXTevAlphaArg alphaInB;
    GXTevAlphaArg alphaInC;
    GXTevAlphaArg alphaInD;
    GXTevScale alphaScale;
    GXTevBias alphaBias;
    GXBool alphaClamp;
    GXTevRegID alphaReg;
    u32 reserved;
    GXTevSwapSel rasSwapSel;
    GXTevSwapSel texSwapSel;
    GXTevKColorSel kColorSel;
    GXTevKAlphaSel kAlphaSel;
    GXTevColorChan swapTable[GX_CH_ALPHA + 1];
} HSD_TevDesc;

typedef union _HSD_ChanColor {
    GXColor color;
    u32 bits;
} HSD_ChanColor;

typedef struct _HSD_ChanDesc {
    struct _HSD_ChanDesc* next;
    GXChannelID chan;
    u32 reserved0;
    HSD_ChanColor ambColor;
    HSD_ChanColor matColor;
    GXBool enable;
    GXColorSrc ambSrc;
    GXColorSrc matSrc;
    GXLightID lightMask;
    GXDiffuseFn diffFn;
    GXAttnFn attnFn;
    u32 reserved1;
} HSD_ChanDesc;

void HSD_StateInvalidateColorChannel(void);
void HSD_StateInvalidateTevStage(void);
void HSD_StateInvalidateTevRegister(void);
void HSD_StateInvalidateTexCoordGen(void);
void HSD_TevRegUpdate(void);
GXTevStageID HSD_TevStageIDFromIndex(s32 index);
void HSD_TevDescSetList(HSD_TevDesc* desc);
void HSD_TevDescSet(HSD_TevDesc* tevdesc);
void HSD_TevFlushNumStages(void);
GXTevStageID HSD_TevAllocStageID(void);
s32 HSD_TevGetNumStages(void);
void HSD_TexGenFlushNum(void);
void HSD_TexGenUpdateNum(GXTexCoordID coord);
void HSD_ChanDescSetList(HSD_ChanDesc* desc);
void HSD_GXSetNumChans(s32 numChans);
void HSD_ChanCtrlClear(GXChannelID chan);
void HSD_ChanDescSet(HSD_ChanDesc* desc);

#endif
