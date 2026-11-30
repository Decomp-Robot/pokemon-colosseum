#include "mainloop.h"

#include "dispatch.h"
#include "msgbuf.h"
#include "nubevent.h"
#include "serpoll.h"
#include "targimpl.h"

void TRKNubMainLoop(void) {
    TRKEvent event;
    BOOL stopRequested = FALSE;
    BOOL isIdle = FALSE;

    while (!stopRequested) {
        if (TRKGetNextEvent(&event)) {
            isIdle = FALSE;

            switch (event.type) {
                case kNullEvent:
                    break;
                case kRequestEvent:
                    TRKDispatchMessage(TRKGetBuffer(event.msgBufID));
                    break;
                case kShutdownEvent:
                    stopRequested = TRUE;
                    break;
                case kBreakpointEvent:
                case kExceptionEvent:
                    TRKTargetInterrupt(&event);
                    break;
                case kSupportEvent:
                    TRKTargetSupportRequest();
                    break;
            }

            TRKDestructEvent(&event);
        } else if (!isIdle || *gTRKInputPendingPtr) {
            isIdle = TRUE;
            TRKGetInput();
        } else {
            if (!TRKTargetStopped()) {
                TRKTargetContinue();
            }
            isIdle = FALSE;
        }
    }
}
