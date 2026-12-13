#ifndef METROTRK_SUPPORT_H
#define METROTRK_SUPPORT_H

#include <stddef.h>
#include <dolphin/types.h>

#include "dserror.h"
#include "msgbuf.h"

typedef enum DSIOResult {
    kDSIONoError,
    kDSIOError,
    kDSIOEOF
} DSIOResult;

#ifdef __cplusplus
extern "C" {
#endif

DSError HandleOpenFileSupportRequest(const char* path, u8 mode, u32* handle, DSIOResult* result);
DSError HandleCloseFileSupportRequest(u32 handle, DSIOResult* result);
DSError HandlePositionFileSupportRequest(u32 handle, u32* position, u8 mode, DSIOResult* result);
DSError TRKRequestSend(TRKBuffer* buffer, MessageBufferID* replyBufferID, int unusedReplyArg,
                       int retries, BOOL waitWithTimeout);
DSError TRKSuppAccessFile(u32 handle, u8* data, size_t* count, DSIOResult* result,
                          BOOL needReply, BOOL read);

#ifdef __cplusplus
}
#endif

#endif
