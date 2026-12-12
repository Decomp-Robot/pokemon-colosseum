#ifndef SYSDOLPHIN_BASELIB_STATE_INTERNAL_H
#define SYSDOLPHIN_BASELIB_STATE_INTERNAL_H

#include <dolphin/gx/GXEnum.h>

extern GXBlendMode gxBlendModeCache;
extern GXBlendFactor gxBlendSrcFactorCache;
extern GXBlendFactor gxBlendDstFactorCache;
extern GXLogicOp gxBlendLogicOpCache;
extern GXBool gxZEnableCache;
extern GXCompare gxZFuncCache;
extern GXBool gxZUpdateCache;
extern GXCompare gxAlphaComp0Cache;
extern u8 gxAlphaRef0Cache;
extern GXAlphaOp gxAlphaOpCache;
extern GXCompare gxAlphaComp1Cache;
extern u8 gxAlphaRef1Cache;
extern GXBool gxColorUpdateCache;
extern GXBool gxAlphaUpdateCache;
extern GXBool gxDstAlphaEnableCache;
extern u8 gxDstAlphaCache;
extern GXBool gxZCompLocCache;
extern GXBool gxDitherCache;

#endif
