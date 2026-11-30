#ifndef METROTRK_DOLPHIN_TRK_GLUE_H
#define METROTRK_DOLPHIN_TRK_GLUE_H

#include <dolphin/os/OSUartExi.h>

#ifdef __cplusplus
extern "C" {
#endif

void InitializeProgramEndTrap(void);
void TRK_board_display(char* text);
UARTError TRKInitializeIntDrivenUART(u32 baudRate, u8 intDrivenInput, u8 intDrivenOutput,
                                    volatile u8** inputPendingPtrRef);

#ifdef __cplusplus
}
#endif

#endif
