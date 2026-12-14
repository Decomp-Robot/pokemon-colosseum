#ifndef METROTRK_DDH_CC_H
#define METROTRK_DDH_CC_H

#include <metrotrk/comm.h>

#ifdef __cplusplus
extern "C" {
#endif

typedef enum DDHCCError {
    kDDHCCNotInitialized = -10001,
    kDDHCCAlreadyOpen = -10005,
    kDDHCCReadFailed = -10009
} DDHCCError;

int ddh_cc_initialize(volatile unsigned char** inputPendingPtrRef, TRKCommCallback monitorCallback);
int ddh_cc_shutdown(void);
int ddh_cc_open(void);
int ddh_cc_close(void);
int ddh_cc_read(void* buffer, int length);
int ddh_cc_write(const void* buffer, int length);
int ddh_cc_peek(void);
int ddh_cc_pre_continue(void);
int ddh_cc_post_stop(void);
int ddh_cc_initinterrupts(void);

#ifdef __cplusplus
}
#endif

#endif
