#include "MWTrace.h"
#include "dolphin_trk_glue.h"
#include "msgbuf.h"
#include "nubevent.h"
#include "packet.h"
#include "serpoll.h"

typedef struct TRKFramingState {
    MessageBufferID bufferID;
    u32 length;
    u32 size;
    u32 offset;
    u32 checksum;
    u32 sequence;
} TRKFramingState;

static TRKFramingState gTRKFramingState;

volatile u8* gTRKInputPendingPtr;

DSError TRKTerminateSerialHandler(void) {
    return kNoError;
}

DSError TRKInitializeSerialHandler(void) {
    gTRKFramingState.bufferID = TRK_INVALID_BUFFER_ID;
    gTRKFramingState.size = 0;
    gTRKFramingState.offset = 0;

    MWTRACE(kTRKTraceGeneral, "TRK_Packet_Header \t    %ld bytes\n", (long)sizeof(TRKPacketHeader));
    MWTRACE(kTRKTraceGeneral, "TRK_CMD_ReadMemory     %ld bytes\n", (long)sizeof(TRKReadMemoryRequest));
    MWTRACE(kTRKTraceGeneral, "TRK_CMD_WriteMemory    %ld bytes\n", (long)sizeof(TRKWriteMemoryRequest));
    MWTRACE(kTRKTraceGeneral, "TRK_CMD_Connect \t    %ld bytes\n", (long)sizeof(TRKConnectRequest));
    MWTRACE(kTRKTraceGeneral, "TRK_CMD_ReplyAck\t    %ld bytes\n", (long)sizeof(TRKReplyAckPacket));
    MWTRACE(kTRKTraceGeneral, "TRK_CMD_ReadRegisters\t%ld bytes\n", (long)sizeof(TRKReadRegistersRequest));
    return kNoError;
}

void TRKProcessInput(MessageBufferID bufferID) {
    TRKEvent event;

    TRKConstructEvent(&event, kRequestEvent);
    event.msgBufID = bufferID;
    gTRKFramingState.bufferID = TRK_INVALID_BUFFER_ID;
    TRKPostEvent(&event);
}

void TRKGetInput(void) {
    MessageBufferID bufferID = TRKTestForPacket();

    if (bufferID != TRK_INVALID_BUFFER_ID) {
        TRKEvent event;

        TRKGetBuffer(bufferID);
        TRKConstructEvent(&event, kRequestEvent);
        event.msgBufID = bufferID;
        gTRKFramingState.bufferID = TRK_INVALID_BUFFER_ID;
        TRKPostEvent(&event);
    }
}

MessageBufferID TRKTestForPacket(void) {
    MessageBufferID bufferID;
    TRKBuffer* buffer;
    TRKPacketHeader header;
    u8 payload[sizeof(buffer->data)];
    DSError allocationError;
    MessageBufferID packetID;

    if (TRKInputPending() <= 0) {
        return TRK_INVALID_BUFFER_ID;
    }

    allocationError = TRKGetFreeBuffer(&bufferID, &buffer);
    MWTRACE(kTRKTraceDetail, "TestForPacket : FreeBuffer is  %ld\n", (long)allocationError);
    TRKSetBufferPosition(buffer, 0);

    if (TRKReadUARTN(header.bytes, sizeof(header)) == kUARTNoError) {
        TRKAppendBuffer_ui8(buffer, header.bytes, sizeof(header));
        packetID = bufferID;

        if ((s32)(header.prefix.size - sizeof(header)) > 0) {
            MWTRACE(kTRKTraceGeneral, "Reading payload %ld bytes\n", (long)(header.prefix.size - sizeof(header)));

            if (TRKReadUARTN(payload, header.prefix.size - sizeof(header)) == kUARTNoError) {
                TRKAppendBuffer_ui8(buffer, payload, header.prefix.size);
            } else {
                MWTRACE(kTRKTraceVerbose, "TestForPacket : Invalid size of packet hdr.size\n");
                TRKReleaseBuffer(packetID);
                packetID = TRK_INVALID_BUFFER_ID;
            }
        }
    } else {
        MWTRACE(kTRKTraceVerbose, "TestForPacket : Invalid size of packet\n");
        TRKReleaseBuffer(allocationError);
        packetID = TRK_INVALID_BUFFER_ID;
    }

    MWTRACE(kTRKTraceGeneral, "TestForPacket returning %ld\n", (long)packetID);
    return packetID;
}
