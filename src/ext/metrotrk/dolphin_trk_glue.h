#ifndef METROTRK_DOLPHIN_TRK_GLUE_H
#define METROTRK_DOLPHIN_TRK_GLUE_H

#include <dolphin/os/OSUartExi.h>

#include "dserror.h"
#include "msgbuf.h"

#ifdef __cplusplus
extern "C" {
#endif

DSError TRKDoConnect(TRKBuffer* buffer);
DSError TRKDoDisconnect(TRKBuffer* buffer);
DSError TRKDoReset(TRKBuffer* buffer);
DSError TRKDoOverride(TRKBuffer* buffer);
DSError TRKDoVersions(TRKBuffer* buffer);
DSError TRKDoSupportMask(TRKBuffer* buffer);
DSError TRKDoReadMemory(TRKBuffer* buffer);
DSError TRKDoWriteMemory(TRKBuffer* buffer);
DSError TRKDoReadRegisters(TRKBuffer* buffer);
DSError TRKDoWriteRegisters(TRKBuffer* buffer);
DSError TRKDoContinue(TRKBuffer* buffer);
DSError TRKDoStep(TRKBuffer* buffer);
DSError TRKDoStop(TRKBuffer* buffer);
DSError TRKDoSetOption(TRKBuffer* buffer);

UARTError TRKWriteUARTN(const void* data, u32 length);
UARTError TRKReadUARTN(void* buffer, u32 length);
int TRKInputPending(void);
BOOL TRKGetConnected(void);
void TRKSetConnected(BOOL connected);
void TRKSetSerialOutput(u8 enabled);
u8 TRKGetSerialOutput(void);

void TRKUARTInterruptHandler(void);

void InitializeProgramEndTrap(void);
void TRK_board_display(char* text);
UARTError TRKInitializeIntDrivenUART(u32 baudRate, u8 intDrivenInput, u8 intDrivenOutput,
                                    volatile u8** inputPendingPtrRef);

#ifdef __cplusplus
}
#endif

#endif
