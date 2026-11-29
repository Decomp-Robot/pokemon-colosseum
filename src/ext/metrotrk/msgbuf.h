#ifndef METROTRK_MSGBUF_H
#define METROTRK_MSGBUF_H

typedef int MessageBufferID;

static const MessageBufferID TRK_INVALID_BUFFER_ID = -1;

#ifdef __cplusplus
extern "C" {
#endif

void TRKReleaseBuffer(MessageBufferID bufferID);

#ifdef __cplusplus
}
#endif

#endif
