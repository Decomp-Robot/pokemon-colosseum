#ifndef METROTRK_MSGBUF_H
#define METROTRK_MSGBUF_H

#include <dolphin/types.h>

#include "dserror.h"
#include "mutex_TRK.h"

typedef int MessageBufferID;

static const MessageBufferID TRK_INVALID_BUFFER_ID = -1;

#ifdef __cplusplus
extern "C" {
#endif

typedef struct TRKBuffer {
    DSMutex mutex;
    int isInUse;
    int length;
    int position;
    u8 data[2176];
} TRKBuffer;

void TRKReleaseBuffer(MessageBufferID bufferID);
TRKBuffer* TRKGetBuffer(MessageBufferID bufferID);
DSError TRKGetFreeBuffer(MessageBufferID* bufferID, TRKBuffer** buffer);
DSError TRKMessageSend(TRKBuffer* buffer);
DSError TRKInitializeMessageBuffers(void);
DSError TRKSetBufferPosition(TRKBuffer* buffer, u32 position);
void TRKResetBuffer(TRKBuffer* buffer, int keepData);
DSError TRKAppendBuffer(TRKBuffer* buffer, const void* src, u32 length);
DSError TRKAppendBuffer_ui8(TRKBuffer* buffer, const u8* src, int length);
DSError TRKAppendBuffer_ui32(TRKBuffer* buffer, const u32* src, int length);
DSError TRKAppendBuffer1_ui64(TRKBuffer* buffer, u64 value);
DSError TRKReadBuffer(TRKBuffer* buffer, void* dest, u32 length);
DSError TRKReadBuffer_ui8(TRKBuffer* buffer, u8* dest, int length);
DSError TRKReadBuffer_ui32(TRKBuffer* buffer, u32* dest, int length);
DSError TRKReadBuffer1_ui64(TRKBuffer* buffer, u64* dest);

#ifdef __cplusplus
}
#endif

#endif
