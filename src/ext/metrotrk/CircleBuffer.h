#ifndef METROTRK_CIRCLEBUFFER_H
#define METROTRK_CIRCLEBUFFER_H

#include <dolphin/types.h>

#ifdef __cplusplus
extern "C" {
#endif

typedef struct CircleBuffer {
    u8* readPtr;
    u8* writePtr;
    u8* start;
    u32 size;
    u32 bytesToRead;
    u32 space;
    BOOL section;
} CircleBuffer;

int CircleBufferReadBytes(CircleBuffer* cb, u8* buf, u32 len);
int CircleBufferWriteBytes(CircleBuffer* cb, u8* buf, u32 len);
void CircleBufferInitialize(CircleBuffer* cb, u8* buf, u32 size);
u32 CBGetBytesAvailableForRead(CircleBuffer* cb);

#ifdef __cplusplus
}
#endif

#endif
