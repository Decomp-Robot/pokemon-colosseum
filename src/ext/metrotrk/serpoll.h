#ifndef METROTRK_SERPOLL_H
#define METROTRK_SERPOLL_H

#include <dolphin/types.h>

#include "dserror.h"
#include "msgbuf.h"

#ifdef __cplusplus
extern "C" {
#endif

extern volatile u8* gTRKInputPendingPtr;

DSError TRKInitializeSerialHandler(void);
DSError TRKTerminateSerialHandler(void);
void TRKGetInput(void);
void TRKProcessInput(MessageBufferID bufferID);
MessageBufferID TRKTestForPacket(void);

#ifdef __cplusplus
}
#endif

#endif
