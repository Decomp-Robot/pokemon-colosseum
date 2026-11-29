#ifndef _DOLPHIN_OSUARTEXI_H_
#define _DOLPHIN_OSUARTEXI_H_

#include <dolphin/types.h>

#ifdef __cplusplus
extern "C" {
#endif

typedef enum UARTStatus {
    kUARTDataError = -1,
    kUARTNoError,
    kUARTUnknownBaudRate,
    kUARTConfigurationError,
    kUARTBufferOverflow,
    kUARTNoData
} UARTError;

UARTError InitializeUART(u32 baudRate);
UARTError ReadUARTN(void* buffer, u32 length);
UARTError WriteUARTN(void* buffer, u32 length);

#ifdef __cplusplus
}
#endif

#endif
