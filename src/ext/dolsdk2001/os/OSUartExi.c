#include <dolphin/exi.h>
#include <dolphin/os.h>
#include <dolphin/os/OSUartExi.h>

static u32 serDev;
static u32 serChan;
static u32 serEnabled;
static u32 serInitialized;

static inline int QueueLength(void) {
    unsigned long cmd;

    if (EXISelect(serDev, serChan, 3) == 0) {
        return -1;
    }
    cmd = 0x20010000;
    EXIImm(serDev, &cmd, 4, 1, 0);
    EXISync(serDev);
    EXIImm(serDev, &cmd, 1, 0, 0);
    EXISync(serDev);
    EXIDeselect(serDev);
    return 0x10 - (cmd >> 0x18);
}

UARTError InitializeUART(u32 baudRate) {
    if (serInitialized == 0xA5FF005A) {
        return kUARTNoError;
    }
    if (!(OSGetConsoleType() & OS_CONSOLE_DEVELOPMENT)) {
        serEnabled = 0;
        return kUARTConfigurationError;
    }
    serEnabled = 0xA5FF005A;
    serDev = 0;
    serChan = 1;
    return kUARTNoError;
}

UARTError ReadUARTN(void* buffer, u32 length) {
    return kUARTNoData;
}

UARTError WriteUARTN(void* buf, u32 len) {
    unsigned long cmd;
    long xLen;
    BOOL enabled;
    int qLen;
    char* ptr;
    UARTError error;

    if (serEnabled != 0xA5FF005A) {
        return kUARTConfigurationError;
    }

    enabled = OSDisableInterrupts();
    if (EXILock(serDev, serChan, 0) == 0) {
        OSRestoreInterrupts(enabled);
        return kUARTNoError;
    }
    else {
        ptr = (char*)buf;
    }

    while ((u32)ptr - (u32)buf < len) {
        if (*(s8*)ptr == 0xA) {
            *ptr = 0xD;
        }
        ptr++;
    }
    error = kUARTNoError;
    cmd = 0xA0010000;

    while (len != 0) {
        qLen = QueueLength();
        if (qLen < 0) {
            error = kUARTBufferOverflow;
            break;
        }

        if ((qLen >= 0xC) || (qLen >= len)) {
            if (EXISelect(serDev, serChan, 3) == 0) {
                error = kUARTBufferOverflow;
                break;
            }

            EXIImm(serDev, &cmd, 4, 1, 0);
            EXISync(serDev);

            while ((qLen != 0) && (len != 0)) {
                if ((qLen < 4) && (qLen < len)) {
                    break;
                }

                xLen = len < 4 ? (long)len : 4;

                EXIImm(serDev, buf, xLen, 1, 0);
                (char*)buf += xLen;
                len -= xLen;
                qLen -= xLen;
                EXISync(serDev);
            }
            EXIDeselect(serDev);
        }
    }
    EXIUnlock(serDev);
    OSRestoreInterrupts(enabled);
    return error;
}
