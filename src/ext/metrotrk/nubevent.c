#include "nubevent.h"

#include "mem_TRK.h"
#include "mutex_TRK.h"

#define TRK_EVENT_QUEUE_SIZE 2
static const NubEventID TRK_MIN_EVENT_ID = 256;

typedef struct TRKEventQueue {
    DSMutex mutex;
    int count;
    int next;
    TRKEvent events[TRK_EVENT_QUEUE_SIZE];
    NubEventID eventID;
} TRKEventQueue;

TRKEventQueue gTRKEventQueue;

void TRKDestructEvent(TRKEvent* event) {
    TRKReleaseBuffer(event->msgBufID);
}

void TRKConstructEvent(TRKEvent* event, NubEventType eventType) {
    event->type = eventType;
    event->eventID = 0;
    event->msgBufID = TRK_INVALID_BUFFER_ID;
}

DSError TRKPostEvent(TRKEvent* event) {
    DSError result = kNoError;

    TRKAcquireMutex(&gTRKEventQueue.mutex);
    if (gTRKEventQueue.count == TRK_EVENT_QUEUE_SIZE) {
        result = kEventQueueFull;
    } else {
        int eventIndex = (gTRKEventQueue.next + gTRKEventQueue.count) % TRK_EVENT_QUEUE_SIZE;

        TRK_memcpy(&gTRKEventQueue.events[eventIndex], event, sizeof(TRKEvent));
        gTRKEventQueue.events[eventIndex].eventID = gTRKEventQueue.eventID;
        if (++gTRKEventQueue.eventID < TRK_MIN_EVENT_ID) {
            gTRKEventQueue.eventID = TRK_MIN_EVENT_ID;
        }
        gTRKEventQueue.count++;
    }
    TRKReleaseMutex(&gTRKEventQueue.mutex);
    return result;
}

BOOL TRKGetNextEvent(TRKEvent* event) {
    BOOL eventFound = FALSE;

    TRKAcquireMutex(&gTRKEventQueue.mutex);
    if (gTRKEventQueue.count > 0) {
        TRK_memcpy(event, &gTRKEventQueue.events[gTRKEventQueue.next], sizeof(TRKEvent));
        gTRKEventQueue.count--;
        gTRKEventQueue.next++;
        if (gTRKEventQueue.next == TRK_EVENT_QUEUE_SIZE) {
            gTRKEventQueue.next = 0;
        }
        eventFound = TRUE;
    }
    TRKReleaseMutex(&gTRKEventQueue.mutex);
    return eventFound;
}

DSError TRKInitializeEventQueue(void) {
    TRKInitializeMutex(&gTRKEventQueue.mutex);
    TRKAcquireMutex(&gTRKEventQueue.mutex);
    gTRKEventQueue.count = 0;
    gTRKEventQueue.next = 0;
    gTRKEventQueue.eventID = TRK_MIN_EVENT_ID;
    TRKReleaseMutex(&gTRKEventQueue.mutex);
    return kNoError;
}
