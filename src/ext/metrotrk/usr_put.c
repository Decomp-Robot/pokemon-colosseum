#include <dolphin/os/OSError.h>

#include "dolphin_trk_glue.h"
#include "usr_put.h"

void usr_put_initialize(void) {}

static inline BOOL usr_putchar_serial(char c) {
    char buffer[2];
    BOOL connected = TRKGetConnected();

    buffer[0] = c;
    buffer[1] = '\0';
    TRKSetConnected(FALSE);
    OSReport(buffer);
    TRKSetConnected(connected);
    return FALSE;
}

BOOL usr_puts_serial(const char* message) {
    BOOL failed = FALSE;
    char c;

    while (!failed && (c = *message++) != '\0') {
        failed = usr_putchar_serial(c);
    }

    return failed;
}
