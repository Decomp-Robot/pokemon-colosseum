#include <metrotrk/ddh_cc.h>

#ifdef __cplusplus
extern "C" {
#endif
#include <dolphin/amc/AmcExi2Comm.h>
#ifdef __cplusplus
}
#endif

#include "CircleBuffer.h"
#include "MWTrace.h"

#define DDH_RECEIVE_BUFFER_SIZE 2048

static CircleBuffer gDDHReceiveCircleBuffer;
static BOOL gDDHChannelOpen;

static void InitializeReceiveBuffer(CircleBuffer* buffer) {
    static u8 receiveBuffer[DDH_RECEIVE_BUFFER_SIZE];

    CircleBufferInitialize(buffer, receiveBuffer, sizeof(receiveBuffer));
}

int ddh_cc_initinterrupts(void) {
    EXI2_EnableInterrupts();
    return 0;
}

int ddh_cc_peek(void) {
    u8 buffer[DDH_RECEIVE_BUFFER_SIZE];
    int count = EXI2_Poll();

    if (count <= 0) {
        return 0;
    }
    if (EXI2_ReadN(buffer, count) == AMC_EXI_NO_ERROR) {
        CircleBufferWriteBytes(&gDDHReceiveCircleBuffer, buffer, count);
    } else {
        return kDDHCCReadFailed;
    }
    return count;
}

int ddh_cc_post_stop(void) {
    EXI2_Reserve();
    return 0;
}

int ddh_cc_pre_continue(void) {
    EXI2_Unreserve();
    return 0;
}

int ddh_cc_write(const void* buffer, int length) {
    int remaining = length;
    const u8* bytes = buffer;

    if (!gDDHChannelOpen) {
        MWTRACE(kTRKTraceVerbose, "cc not initialized\n");
        return kDDHCCNotInitialized;
    }

    MWTRACE(kTRKTraceVerbose, "cc_write : Output data 0x%08x %ld bytes\n", (unsigned int)buffer, (long)length);

    while (remaining > 0) {
        AmcExiError status;

        MWTRACE(kTRKTraceGeneral, "cc_write sending %ld bytes\n", (long)remaining);
        status = EXI2_WriteN(bytes, remaining);
        if (status == AMC_EXI_NO_ERROR) {
            break;
        }
        bytes += status;
        remaining -= status;
    }
    return 0;
}

int ddh_cc_read(void* buffer, int length) {
    u8 tempBuffer[DDH_RECEIVE_BUFFER_SIZE];
    u32 error = AMC_EXI_NO_ERROR;

    if (!gDDHChannelOpen) {
        return kDDHCCNotInitialized;
    }

    MWTRACE(kTRKTraceGeneral, "Expected packet size : 0x%08x (%ld)\n", (unsigned int)length, (long)length);

    while (CBGetBytesAvailableForRead(&gDDHReceiveCircleBuffer) < (u32)length) {
        int count;

        error = AMC_EXI_NO_ERROR;
        count = EXI2_Poll();
        if (count != 0) {
            error = EXI2_ReadN(tempBuffer, count);
            if (error == AMC_EXI_NO_ERROR) {
                CircleBufferWriteBytes(&gDDHReceiveCircleBuffer, tempBuffer, count);
            }
        }
    }

    if (error == AMC_EXI_NO_ERROR) {
        CircleBufferReadBytes(&gDDHReceiveCircleBuffer, buffer, length);
    } else {
        MWTRACE(kTRKTraceVerbose, "cc_read : error reading bytes from EXI2 %ld\n", (long)error);
    }
    return error;
}

int ddh_cc_close(void) {
    return 0;
}

int ddh_cc_open(void) {
    if (gDDHChannelOpen) {
        return kDDHCCAlreadyOpen;
    }
    gDDHChannelOpen = TRUE;
    return 0;
}

int ddh_cc_shutdown(void) {
    return 0;
}

int ddh_cc_initialize(volatile unsigned char** inputPendingPtrRef, TRKCommCallback monitorCallback) {
    MWTRACE(kTRKTraceGeneral, "CALLING EXI2_Init\n");
    EXI2_Init(inputPendingPtrRef, monitorCallback);
    MWTRACE(kTRKTraceGeneral, "DONE CALLING EXI2_Init\n");
    InitializeReceiveBuffer(&gDDHReceiveCircleBuffer);
    return 0;
}
