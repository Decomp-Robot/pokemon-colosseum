#ifndef METROTRK_USR_PUT_H
#define METROTRK_USR_PUT_H

#include <dolphin/types.h>

#ifdef __cplusplus
extern "C" {
#endif

void usr_put_initialize(void);
BOOL usr_puts_serial(const char* message);

#ifdef __cplusplus
}
#endif

#endif
