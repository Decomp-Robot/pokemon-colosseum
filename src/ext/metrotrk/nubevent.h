#ifndef METROTRK_NUBEVENT_H
#define METROTRK_NUBEVENT_H

#include <dolphin/types.h>

#include "dserror.h"
#include "msgbuf.h"

typedef enum NubEventType {
    kNullEvent,
    kShutdownEvent,
    kRequestEvent,
    kBreakpointEvent,
    kExceptionEvent,
    kSupportEvent
} NubEventType;

typedef u32 NubEventID;

typedef struct TRKEvent {
    NubEventType type;
    NubEventID eventID;
    MessageBufferID msgBufID;
} TRKEvent;

#ifdef __cplusplus
extern "C" {
#endif

void TRKDestructEvent(TRKEvent* event);
void TRKConstructEvent(TRKEvent* event, NubEventType eventType);
DSError TRKPostEvent(TRKEvent* event);
BOOL TRKGetNextEvent(TRKEvent* event);
DSError TRKInitializeEventQueue(void);

#ifdef __cplusplus
}
#endif

#endif
