#ifndef METROTRK_UDP_CC_H
#define METROTRK_UDP_CC_H

#ifdef __cplusplus
extern "C" {
#endif

struct OSContext;
typedef void (*TRKCommCallback)(long channel, struct OSContext* context);

typedef enum UDPChannelResult {
    kUDPChannelUnavailable = -1,
    kUDPChannelSuccess
} UDPChannelResult;

int udp_cc_initialize(volatile unsigned char** inputPendingPtrRef, TRKCommCallback monitorCallback);
int udp_cc_shutdown(void);
int udp_cc_open(void);
int udp_cc_close(void);
int udp_cc_read(void* buffer, unsigned long length);
int udp_cc_write(const void* buffer, unsigned long length);
int udp_cc_peek(void);
int udp_cc_pre_continue(void);
int udp_cc_post_stop(void);

#ifdef __cplusplus
}
#endif

#endif
