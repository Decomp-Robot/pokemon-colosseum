#include "ansi_files.h"

#include <dolphin/os.h>
#include <dolphin/os/OSUartExi.h>

#include "mslsupp.h"

static int initialized = 0;

int __write_console(__file_handle handle, unsigned char* buffer, size_t* count, __idle_proc idleProc) {
    if (!(OSGetConsoleType() & OS_CONSOLE_TDEV)) {
        UARTError error = kUARTNoError;
        if (!initialized) {
            error = InitializeUART(57600);
            if (error == kUARTNoError) {
                initialized = 1;
            }
        }
        if (error != kUARTNoError) {
            return __io_error;
        }
        if (WriteUARTN(buffer, *count) != kUARTNoError) {
            *count = 0;
            return __io_error;
        }
    }

    __TRK_write_console(handle, buffer, count, idleProc);
    return __no_io_error;
}
