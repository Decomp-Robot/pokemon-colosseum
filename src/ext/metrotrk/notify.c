#include "notify.h"

#include "msgbuf.h"
#include "support.h"
#include "targimpl.h"

#define TRK_NOTIFY_REQUEST_RETRIES 3

DSError TRKDoNotifyStopped(TRKCommand command) {
    MessageBufferID replyID;
    MessageBufferID bufferID;
    TRKBuffer* buffer;
    DSError error;

    error = TRKGetFreeBuffer(&bufferID, &buffer);
    if (error == kNoError) {
        if (error == kNoError) {
            if (command == TRK_CMD_NotifyStopped) {
                TRKTargetAddStopInfo(buffer);
            } else {
                TRKTargetAddExceptionInfo(buffer);
            }
        }
        error = TRKRequestSend(buffer, &replyID, 2, TRK_NOTIFY_REQUEST_RETRIES, TRUE);
        if (error == kNoError) {
            TRKReleaseBuffer(replyID);
        }
        TRKReleaseBuffer(bufferID);
    }
    return error;
}
