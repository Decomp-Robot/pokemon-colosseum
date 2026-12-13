#ifndef METROTRK_DISPATCH_H
#define METROTRK_DISPATCH_H

#include "dserror.h"
#include "msgbuf.h"

typedef enum TRKCommand {
    TRK_CMD_UNK_0,
    TRK_CMD_Connect,
    TRK_CMD_Disconnect,
    TRK_CMD_Reset,
    TRK_CMD_Versions,
    TRK_CMD_SupportMask,
    TRK_CMD_UNK_6,
    TRK_CMD_Override,
    TRK_CMD_UNK_8,
    TRK_CMD_UNK_9,
    TRK_CMD_UNK_10,
    TRK_CMD_UNK_11,
    TRK_CMD_UNK_12,
    TRK_CMD_UNK_13,
    TRK_CMD_UNK_14,
    TRK_CMD_UNK_15,
    TRK_CMD_ReadMemory,
    TRK_CMD_WriteMemory,
    TRK_CMD_ReadRegisters,
    TRK_CMD_WriteRegisters,
    TRK_CMD_UNK_20,
    TRK_CMD_UNK_21,
    TRK_CMD_UNK_22,
    TRK_CMD_SetOption,
    TRK_CMD_Continue,
    TRK_CMD_Step,
    TRK_CMD_Stop,
    TRK_CMD_ReplyAck = 128,
    TRK_CMD_NotifyStopped = 144,
    TRK_CMD_NotifyException,
    TRK_CMD_WriteFile = 208,
    TRK_CMD_ReadFile,
    TRK_CMD_OpenFile,
    TRK_CMD_CloseFile,
    TRK_CMD_PositionFile
} TRKCommand;

typedef enum DSMessageStepOptions {
    kDSStepIntoCount,
    kDSStepIntoRange,
    kDSStepOverCount = 16,
    kDSStepOverRange
} DSMessageStepOptions;

#ifdef __cplusplus
extern "C" {
#endif

DSError TRKInitializeDispatcher(void);
DSError TRKDispatchMessage(TRKBuffer* buffer);

#ifdef __cplusplus
}
#endif

#endif
