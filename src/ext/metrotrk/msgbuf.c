#include "msgbuf.h"

#include "mem_TRK.h"
#include "mutex_TRK.h"
#include "nubinit.h"
#include "usr_put.h"

#define TRK_BUFFER_SIZE 2176
#define TRK_BUFFER_COUNT 3

TRKBuffer gTRKMsgBufs[TRK_BUFFER_COUNT];

static inline DSError ReadBufferImpl(TRKBuffer* buffer, void* dest, u32 length) {
    DSError result = kNoError;
    unsigned int available;

    if (length == 0) {
        return result;
    }
    available = buffer->length - buffer->position;
    if (length > available) {
        result = kMessageBufferEmpty;
        length = available;
    }
    TRK_memcpy(dest, &buffer->data[buffer->position], length);
    buffer->position += length;
    return result;
}

static inline DSError AppendBufferImpl(TRKBuffer* buffer, const void* src, u32 length) {
    u32 copyLength = length;
    DSError result = kNoError;

    if (copyLength == 0) {
        return result;
    }
    if (TRK_BUFFER_SIZE - buffer->position < copyLength) {
        result = kMessageBufferFull;
        copyLength = TRK_BUFFER_SIZE - buffer->position;
    }
    if (copyLength == 1) {
        buffer->data[buffer->position] = *(const u8*)src;
    } else {
        TRK_memcpy(&buffer->data[buffer->position], src, copyLength);
    }
    buffer->position += copyLength;
    buffer->length = buffer->position;
    return result;
}

DSError TRKReadBuffer_ui32(TRKBuffer* buffer, u32* dest, int count) {
    u8* destBytes = (u8*)dest;
    int i = 0;
    DSError result = kNoError;
    u8* readDest;
    u8 bytes[4];

    while (result == kNoError && i < count) {
        DSError error = ReadBufferImpl(buffer, readDest = gTRKBigEndian ? destBytes : bytes, sizeof(u32));

        if (!gTRKBigEndian && error == kNoError) {
            int j;

            for (j = 0; j < 4; j++) {
                destBytes[j] = readDest[3 - j];
            }
        }
        result = error;
        destBytes += 4;
        i++;
    }
    return result;
}

DSError TRKReadBuffer_ui8(TRKBuffer* buffer, u8* dest, int count) {
    int i = 0;
    DSError result = kNoError;

    while (result == kNoError && i < count) {
        result = ReadBufferImpl(buffer, dest + i, 1);
        i++;
    }
    return result;
}

DSError TRKReadBuffer1_ui64(TRKBuffer* buffer, u64* dest) {
    DSError result;
    u8 bytes[8];
    u8* readDest;

    if (gTRKBigEndian) {
        readDest = (u8*)dest;
    } else {
        readDest = bytes;
    }
    result = ReadBufferImpl(buffer, readDest, sizeof(u64));
    if (!gTRKBigEndian && result == kNoError) {
        int i;

        for (i = 0; i < 8; i++) {
            ((u8*)dest)[i] = readDest[7 - i];
        }
    }
    return result;
}

DSError TRKAppendBuffer_ui32(TRKBuffer* buffer, const u32* src, int count) {
    int i = 0;
    DSError result = kNoError;
    BOOL* bigEndianPtr = &gTRKBigEndian;

    while (result == kNoError && i < count) {
        u8 bytes[4];
        u32 value = src[i];
        u8* writeSrc;

        if (*bigEndianPtr) {
            writeSrc = (u8*)&value;
        } else {
            u8* valueBytes = (u8*)&value;

            bytes[0] = valueBytes[3];
            bytes[1] = valueBytes[2];
            bytes[2] = valueBytes[1];
            bytes[3] = valueBytes[0];
            writeSrc = bytes;
        }
        result = AppendBufferImpl(buffer, writeSrc, sizeof(u32));
        i++;
    }
    return result;
}

DSError TRKAppendBuffer_ui8(TRKBuffer* buffer, const u8* src, int count) {
    DSError error;
    u32 value;
    int i;
    DSError result;

    i = 0;
    result = kNoError;
    while (result == kNoError && i < count) {
        u32 position = buffer->position;
        value = *src;
        if (position >= TRK_BUFFER_SIZE) {
            error = kMessageBufferFull;
        } else {
            buffer->position = position + 1;
            error = kNoError;
            buffer->data[position] = value;
            buffer->length++;
        }
        i++;
        src++;
        result = error;
    }
    return result;
}

DSError TRKAppendBuffer1_ui64(TRKBuffer* buffer, u64 value) {
    DSError result;
    u8 bytes[8];
    u8* writeSrc;

    if (gTRKBigEndian) {
        writeSrc = (u8*)&value;
    } else {
        u8* valueBytes = (u8*)&value;

        bytes[0] = valueBytes[7];
        bytes[1] = valueBytes[6];
        bytes[2] = valueBytes[5];
        bytes[3] = valueBytes[4];
        bytes[4] = valueBytes[3];
        bytes[5] = valueBytes[2];
        bytes[6] = valueBytes[1];
        bytes[7] = valueBytes[0];
        writeSrc = bytes;
    }
    result = AppendBufferImpl(buffer, writeSrc, sizeof(u64));
    return result;
}

DSError TRKReadBuffer(TRKBuffer* buffer, void* dest, u32 length) {
    DSError result = kNoError;

    if (length == 0) {
        return result;
    }
    if (length > buffer->length - buffer->position) {
        result = kMessageBufferEmpty;
        length = buffer->length - buffer->position;
    }
    TRK_memcpy(dest, &buffer->data[buffer->position], length);
    buffer->position += length;
    return result;
}

DSError TRKAppendBuffer(TRKBuffer* buffer, const void* src, u32 length) {
    DSError result = kNoError;

    if (length == 0) {
        return result;
    }
    if (TRK_BUFFER_SIZE - buffer->position < length) {
        result = kMessageBufferFull;
        length = TRK_BUFFER_SIZE - buffer->position;
    }
    if (length == 1) {
        buffer->data[buffer->position] = *(const u8*)src;
    } else {
        TRK_memcpy(&buffer->data[buffer->position], src, length);
    }
    buffer->position += length;
    buffer->length = buffer->position;
    return result;
}

DSError TRKSetBufferPosition(TRKBuffer* buffer, u32 position) {
    DSError result = kNoError;

    if (position > TRK_BUFFER_SIZE) {
        result = kMessageBufferFull;
    } else {
        buffer->position = position;
        if (position > buffer->length) {
            buffer->length = position;
        }
    }
    return result;
}

void TRKResetBuffer(TRKBuffer* buffer, int keepData) {
    buffer->length = 0;
    buffer->position = 0;
    if (!keepData) {
        TRK_memset(buffer->data, 0, TRK_BUFFER_SIZE);
    }
}

void TRKReleaseBuffer(MessageBufferID bufferID) {
    TRKBuffer* buffer = NULL;

    if (bufferID != TRK_INVALID_BUFFER_ID && bufferID >= 0 && bufferID < TRK_BUFFER_COUNT) {
        buffer = &gTRKMsgBufs[bufferID];
        TRKAcquireMutex(&buffer->mutex);
        buffer->isInUse = FALSE;
        TRKReleaseMutex(&buffer->mutex);
    }
}

TRKBuffer* TRKGetBuffer(MessageBufferID bufferID) {
    TRKBuffer* buffer = NULL;

    if (bufferID >= 0 && bufferID < TRK_BUFFER_COUNT) {
        buffer = &gTRKMsgBufs[bufferID];
    }
    return buffer;
}

DSError TRKGetFreeBuffer(MessageBufferID* bufferID, TRKBuffer** buffer) {
    DSError result = kNoMessageBuffersAvailable;
    int i;

    *buffer = NULL;
    for (i = 0; i < TRK_BUFFER_COUNT; i++) {
        TRKBuffer* candidate = TRKGetBuffer(i);

        TRKAcquireMutex(&candidate->mutex);
        if (!candidate->isInUse) {
            candidate->length = 0;
            candidate->position = 0;
            candidate->isInUse = TRUE;
            result = kNoError;
            *buffer = candidate;
            *bufferID = i;
            i = TRK_BUFFER_COUNT;
        }
        TRKReleaseMutex(&candidate->mutex);
    }
    if (result == kNoMessageBuffersAvailable) {
        const char* message = "ERROR : No buffer available\n";

        usr_puts_serial(message);
    }
    return result;
}

DSError TRKInitializeMessageBuffers(void) {
    int i;

    for (i = 0; i < TRK_BUFFER_COUNT; i++) {
        TRKBuffer* buffer = &gTRKMsgBufs[i];

        TRKInitializeMutex(&buffer->mutex);
        TRKAcquireMutex(&buffer->mutex);
        buffer->isInUse = FALSE;
        TRKReleaseMutex(&buffer->mutex);
    }
    return kNoError;
}
