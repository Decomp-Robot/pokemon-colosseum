#include <metrotrk/udp_cc.h>

__declspec(weak) int udp_cc_post_stop(void) {
    return kUDPChannelUnavailable;
}

__declspec(weak) int udp_cc_pre_continue(void) {
    return kUDPChannelUnavailable;
}

__declspec(weak) int udp_cc_peek(void) {
    return 0;
}

__declspec(weak) int udp_cc_write(const void* buffer, unsigned long length) {
    return kUDPChannelSuccess;
}

__declspec(weak) int udp_cc_read(void* buffer, unsigned long length) {
    return kUDPChannelSuccess;
}

__declspec(weak) int udp_cc_close(void) {
    return kUDPChannelUnavailable;
}

__declspec(weak) int udp_cc_open(void) {
    return kUDPChannelUnavailable;
}

__declspec(weak) int udp_cc_shutdown(void) {
    return kUDPChannelUnavailable;
}

__declspec(weak) int udp_cc_initialize(volatile unsigned char** inputPendingPtrRef, TRKCommCallback monitorCallback) {
    return kUDPChannelUnavailable;
}
