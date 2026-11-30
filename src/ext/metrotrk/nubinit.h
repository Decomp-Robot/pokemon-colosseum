#ifndef METROTRK_NUBINIT_H
#define METROTRK_NUBINIT_H

#include <dolphin/types.h>

#include "dserror.h"

#ifdef __cplusplus
extern "C" {
#endif

extern BOOL gTRKBigEndian;

void TRKNubWelcome(void);
DSError TRKInitializeNub(void);
DSError TRKTerminateNub(void);

#ifdef __cplusplus
}
#endif

#endif
