#include "CircleBuffer.h"

#include <metrotrk/MWCriticalSection_gc.h>
#include <string.h>

int CircleBufferReadBytes(CircleBuffer* cb, u8* buf, u32 len) {
    u32 contiguous;

    if (len > cb->bytesToRead) {
        return -1;
    }

    MWEnterCriticalSection(&cb->section);

    contiguous = cb->size - (cb->readPtr - cb->start);
    if (len < contiguous) {
        memcpy(buf, cb->readPtr, len);
        cb->readPtr += len;
    } else {
        memcpy(buf, cb->readPtr, contiguous);
        memcpy(buf + contiguous, cb->start, len - contiguous);
        cb->readPtr = cb->start + len - contiguous;
    }

    if ((cb->readPtr - cb->start) == cb->size) {
        cb->readPtr = cb->start;
    }

    cb->space += len;
    cb->bytesToRead -= len;

    MWExitCriticalSection(&cb->section);
    return 0;
}

int CircleBufferWriteBytes(CircleBuffer* cb, u8* buf, u32 len) {
    u32 contiguous;

    if (len > cb->space) {
        return -1;
    }

    MWEnterCriticalSection(&cb->section);

    contiguous = cb->size - (cb->writePtr - cb->start);
    if (contiguous >= len) {
        memcpy(cb->writePtr, buf, len);
        cb->writePtr += len;
    } else {
        memcpy(cb->writePtr, buf, contiguous);
        memcpy(cb->start, buf + contiguous, len - contiguous);
        cb->writePtr = cb->start + len - contiguous;
    }

    if ((cb->writePtr - cb->start) == cb->size) {
        cb->writePtr = cb->start;
    }

    cb->space -= len;
    cb->bytesToRead += len;

    MWExitCriticalSection(&cb->section);
    return 0;
}

void CircleBufferInitialize(CircleBuffer* cb, u8* buf, u32 size) {
    cb->start = buf;
    cb->size = size;
    cb->readPtr = cb->start;
    cb->writePtr = cb->start;
    cb->bytesToRead = 0;
    cb->space = cb->size;
    MWInitializeCriticalSection(&cb->section);
}

u32 CBGetBytesAvailableForRead(CircleBuffer* cb) {
    return cb->bytesToRead;
}
