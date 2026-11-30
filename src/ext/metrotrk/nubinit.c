#include "nubinit.h"

#include "dispatch.h"
#include "dolphin_trk_glue.h"
#include "msgbuf.h"
#include "MWTrace.h"
#include "nubevent.h"
#include "serpoll.h"
#include "targimpl.h"
#include "usr_put.h"

#define TRK_BAUD_RATE 57600
#define USE_TXIRQ 0
#define USE_RXIRQ 1

BOOL gTRKBigEndian;

static inline DSError TRKInitializeEndian(void) {
    DSError err = kNoError;
    u32 test;
    u8* byteAlias = (u8*)&test;

    gTRKBigEndian = TRUE;
    byteAlias[0] = 0x12;
    byteAlias[1] = 0x34;
    byteAlias[2] = 0x56;
    byteAlias[3] = 0x78;
    if (test == 0x12345678) {
        gTRKBigEndian = TRUE;
    } else if (test == 0x78563412) {
        gTRKBigEndian = FALSE;
    } else {
        err = kInternalError;
    }

    return err;
}

void TRKNubWelcome(void) {
    TRK_board_display("MetroTRK for GAMECUBE v2.6");
}

DSError TRKTerminateNub(void) {
    TRKTerminateSerialHandler();
    return kNoError;
}

DSError TRKInitializeNub(void) {
    DSError err = TRKInitializeEndian();

    MWTRACE(1, "Initialize NUB\n");

    if (err == kNoError) {
        usr_put_initialize();
    }
    if (err == kNoError) {
        err = TRKInitializeEventQueue();
    }
    if (err == kNoError) {
        err = TRKInitializeMessageBuffers();
    }
    if (err == kNoError) {
        err = TRKInitializeDispatcher();
    }
    InitializeProgramEndTrap();
    if (err == kNoError) {
        err = TRKInitializeSerialHandler();
    }
    if (err == kNoError) {
        err = TRKInitializeTarget();
    }
    if (err == kNoError) {
        UARTError ret = TRKInitializeIntDrivenUART(TRK_BAUD_RATE, USE_RXIRQ, USE_TXIRQ, &gTRKInputPendingPtr);

        TRKTargetSetInputPendingPtr(gTRKInputPendingPtr);
        if (ret != kUARTNoError) {
            err = (DSError)ret;
        }
    }

    return err;
}
