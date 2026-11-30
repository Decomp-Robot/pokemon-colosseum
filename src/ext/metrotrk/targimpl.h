#ifndef METROTRK_TARGIMPL_H
#define METROTRK_TARGIMPL_H

#include <dolphin/types.h>

#include "dserror.h"
#include "nubevent.h"

#ifdef __cplusplus
extern "C" {
#endif

DSError TRKInitializeTarget(void);
DSError TRKTargetContinue(void);
DSError TRKTargetInterrupt(TRKEvent* event);
BOOL TRKTargetStopped(void);
DSError TRKTargetSupportRequest(void);
void TRKTargetSetInputPendingPtr(volatile u8* inputPendingPtr);

#ifdef __cplusplus
}
#endif

#endif
