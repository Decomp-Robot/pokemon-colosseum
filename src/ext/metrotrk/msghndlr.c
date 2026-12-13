#include <stddef.h>
#include <string.h>

#include <dolphin/ar.h>

#include "MWTrace.h"
#include "dispatch.h"
#include "dolphin_trk_glue.h"
#include "dolphin_trk.h"
#include "msgbuf.h"
#include "nubevent.h"
#include "packet.h"
#include "targimpl.h"
#include "usr_put.h"

#define kDSOptionSerialIO 1
#define TRK_MEMORY_SCRATCH_SIZE 2080
#define TRK_DUMP_BYTES_PER_LINE 16

typedef enum TRKMemoryRequestOptions {
    kMemoryOptionUnsupported = 2,
    kMemoryOptionUserMemory = 8,
    kMemoryOptionARAM = 64
} TRKMemoryRequestOptions;

#define TRK_SEND_REPLY_ACK(replyError)                                                     \
    do {                                                                                   \
        TRKReplyAckPacket packet;                                                          \
        memset(&packet, 0, sizeof(TRKReplyAckPacket));                                     \
        packet.prefix.command = TRK_CMD_ReplyAck;                                          \
        packet.prefix.size = TRK_PACKET_HEADER_SIZE;                                       \
        packet.error = (replyError);                                                       \
        TRKWriteUARTN(&packet, TRK_PACKET_HEADER_SIZE);                                    \
    } while (0)

static BOOL IsTRKConnected;

DSError TRKDoSetOption(TRKBuffer* buffer) {
    TRKSetOptionRequest* request = (TRKSetOptionRequest*)buffer->data;
    u8 option = request->option;
    u8 state = request->state;

    if (option == kDSOptionSerialIO) {
        usr_puts_serial("\nMetroTRK Option : SerialIO - ");
        if (state) {
            usr_puts_serial("Enable\n");
        } else {
            usr_puts_serial("Disable\n");
        }
        TRKSetSerialOutput(state);
    }
    TRK_SEND_REPLY_ACK(kDSReplyNoError);

    return kNoError;
}

DSError TRKDoStop(TRKBuffer* buffer) {
    DSError error = TRKTargetStop();
    DSReplyError replyError;

    switch (error) {
    case kNoError:
        replyError = kDSReplyNoError;
        break;
    case kMemoryAccessError:
        replyError = kDSReplyMemoryError;
        break;
    case kRegisterAccessError:
        replyError = kDSReplyRegisterError;
        break;
    case kUnsupportedAccessError:
        replyError = kDSReplyUnsupportedAccessError;
        break;
    default:
        replyError = kDSReplyError;
        break;
    }
    TRK_SEND_REPLY_ACK(replyError);

    return kNoError;
}

DSError TRKDoStep(TRKBuffer* buffer) {
    TRKStepRequest* request = (TRKStepRequest*)buffer->data;
    DSMessageStepOptions options;
    u8 count;
    u32 rangeStart;
    u32 rangeEnd;
    u32 pc;
    DSError result;

    TRKSetBufferPosition(buffer, 0);
    options = request->options;
    rangeStart = request->rangeStart;
    rangeEnd = request->rangeEnd;

    switch (options) {
    case kDSStepIntoCount:
    case kDSStepOverCount:
        count = request->count;
        if (count < 1) {
            TRK_SEND_REPLY_ACK(kDSReplyInvalidStepError);
            return kNoError;
        }
        break;
    case kDSStepIntoRange:
    case kDSStepOverRange:
        pc = TRKTargetGetPC();
        if (pc < rangeStart || pc > rangeEnd) {
            TRK_SEND_REPLY_ACK(kDSReplyInvalidStepError);
            return kNoError;
        }
        break;
    default:
        TRK_SEND_REPLY_ACK(kDSReplyUnsupportedOptionError);
        return kNoError;
    }

    if (!TRKTargetStopped()) {
        TRK_SEND_REPLY_ACK(kDSReplyNotStoppedError);
        return kNoError;
    }
    TRK_SEND_REPLY_ACK(kDSReplyNoError);
    result = kNoError;

    switch (options) {
    case kDSStepOverCount:
    case kDSStepIntoCount:
        result = TRKTargetSingleStep(count, options == kDSStepOverCount);
        break;
    case kDSStepOverRange:
    case kDSStepIntoRange:
        result = TRKTargetStepOutOfRange(rangeStart, rangeEnd, options == kDSStepOverRange);
        break;
    }

    return result;
}

DSError TRKDoContinue(TRKBuffer* buffer) {
    MWTRACE(kTRKTraceGeneral, "DoContinue\n");

    if (!TRKTargetStopped()) {
        TRK_SEND_REPLY_ACK(kDSReplyNotStoppedError);

        return kNoError;
    }
    TRK_SEND_REPLY_ACK(kDSReplyNoError);

    return TRKTargetContinue();
}

DSError TRKDoFlushCache(TRKBuffer* buffer) {
    MWTRACE(kTRKTraceGeneral, "DoFlushCache unimplemented!!!\n");
    return kNoError;
}

DSError TRKDoWriteRegisters(TRKBuffer* buffer) {
    TRKWriteRegistersRequest* request = (TRKWriteRegistersRequest*)buffer->data;
    DSError error;
    DSReplyError replyError;
    TRKRegisterGroup registerGroup = (TRKRegisterGroup)request->registerGroup;
    u16 firstRegister = request->firstRegister;
    u16 lastRegister = request->lastRegister;
    size_t length;
    TRKReplyAckPacket packet;

    TRKSetBufferPosition(buffer, 0);

    if (firstRegister > lastRegister) {
        TRK_SEND_REPLY_ACK(kDSReplyInvalidRegisterError);
        return kNoError;
    }
    TRKSetBufferPosition(buffer, TRK_PACKET_HEADER_SIZE);

    switch (registerGroup) {
    case kTRKRegisterGroupDefault:
        error = TRKTargetAccessDefault(firstRegister, lastRegister, buffer, &length, FALSE);
        break;
    case kTRKRegisterGroupFloat:
        error = TRKTargetAccessFP(firstRegister, lastRegister, buffer, &length, FALSE);
        break;
    case kTRKRegisterGroupExtended1:
        error = TRKTargetAccessExtended1(firstRegister, lastRegister, buffer, &length, FALSE);
        break;
    case kTRKRegisterGroupExtended2:
        error = TRKTargetAccessExtended2(firstRegister, lastRegister, buffer, &length, FALSE);
        break;
    default:
        error = kUnsupportedError;
        break;
    }

    TRKResetBuffer(buffer, FALSE);

    if (error == kNoError) {
        memset(&packet, 0, sizeof(TRKReplyAckPacket));
        packet.prefix.size = TRK_PACKET_HEADER_SIZE;
        packet.prefix.command = TRK_CMD_ReplyAck;
        packet.error = error;
        error = TRKAppendBuffer(buffer, &packet, TRK_PACKET_HEADER_SIZE);
    }

    if (error != kNoError) {
        switch (error) {
        case kUnsupportedError:
            replyError = kDSReplyUnsupportedOptionError;
            break;
        case kInvalidRegister:
            replyError = kDSReplyInvalidRegisterError;
            break;
        case kMessageBufferEmpty:
            replyError = kDSReplyParameterError;
            break;
        case kCWDSException:
            replyError = kDSReplyCWDSExceptionError;
            break;
        case kMemoryAccessError:
            replyError = kDSReplyMemoryError;
            break;
        case kRegisterAccessError:
            replyError = kDSReplyRegisterError;
            break;
        case kUnsupportedAccessError:
            replyError = kDSReplyUnsupportedAccessError;
            break;
        default:
            replyError = kDSReplyInternalError;
            break;
        }
        TRK_SEND_REPLY_ACK(replyError);

        return kNoError;
    }

    MWTRACE(kTRKTraceGeneral, "SendACK : Calling MessageSend\n");
    error = TRKMessageSend(buffer);
    MWTRACE(kTRKTraceGeneral, "MessageSend err : %ld\n", (long)error);

    return error;
}

DSError TRKDoReadRegisters(TRKBuffer* buffer) {
    TRKReadRegistersRequest* request = (TRKReadRegistersRequest*)buffer->data;
    TRKPacketHeader header;
    size_t length;
    DSError error;
    DSReplyError replyError;

    if (request->firstRegister > request->lastRegister) {
        TRK_SEND_REPLY_ACK(kDSReplyInvalidRegisterError);
        return kNoError;
    }

    header.prefix.command = TRK_CMD_ReplyAck;
    header.prefix.size = sizeof(TRKPacketHeader) + sizeof(Default_PPC) + sizeof(Float_PPC) +
                         sizeof(Extended1_PPC_6xx_7xx) + sizeof(Extended2_PPC_6xx_7xx);

    TRKResetBuffer(buffer, FALSE);

    MWTRACE(kTRKTraceDetail, "DoReadRegisters : Buffer length 0x%08x\n", buffer->length);
    TRKAppendBuffer_ui8(buffer, header.bytes, TRK_PACKET_HEADER_SIZE);
    MWTRACE(kTRKTraceDetail, "DoReadRegisters : Buffer length 0x%08x\n", buffer->length);

    error = TRKTargetAccessDefault(0, sizeof(Default_PPC) / sizeof(u32) - 1, buffer, &length, TRUE);
    MWTRACE(kTRKTraceDetail, "DoReadRegisters : Error reading  default regs 0x%08x\n", error);
    MWTRACE(kTRKTraceDetail, "DoReadRegisters : Buffer length 0x%08x\n", buffer->length);

    if (error == kNoError) {
        error = TRKTargetAccessFP(0, sizeof(Float_PPC) / sizeof(u64) - 1, buffer, &length, TRUE);
    }
    MWTRACE(kTRKTraceDetail, "DoReadRegisters : Error FP regs 0x%08x\n", error);
    MWTRACE(kTRKTraceDetail, "DoReadRegisters : Buffer length 0x%08x\n", buffer->length);

    if (error == kNoError) {
        error = TRKTargetAccessExtended1(0, sizeof(Extended1_PPC_6xx_7xx) / sizeof(u32) - 1, buffer, &length, TRUE);
    }
    MWTRACE(kTRKTraceDetail, "DoReadRegisters : Error extended1 regs 0x%08x\n", error);
    MWTRACE(kTRKTraceDetail, "DoReadRegisters : Buffer length 0x%08x\n", buffer->length);

    if (error == kNoError) {
        error = TRKTargetAccessExtended2(0, PPC_PSR_COUNT - 1, buffer, &length, TRUE);
    }
    MWTRACE(kTRKTraceDetail, "DoReadRegisters : Error extended2 regs 0x%08x\n", error);
    MWTRACE(kTRKTraceDetail, "DoReadRegisters : Buffer length 0x%08x\n", buffer->length);

    if (error != kNoError) {
        switch (error) {
        case kUnsupportedError:
            replyError = kDSReplyUnsupportedOptionError;
            break;
        case kInvalidRegister:
            replyError = kDSReplyInvalidRegisterError;
            break;
        case kCWDSException:
            replyError = kDSReplyCWDSExceptionError;
            break;
        case kMemoryAccessError:
            replyError = kDSReplyMemoryError;
            break;
        case kRegisterAccessError:
            replyError = kDSReplyRegisterError;
            break;
        case kUnsupportedAccessError:
            replyError = kDSReplyUnsupportedAccessError;
            break;
        default:
            replyError = kDSReplyInternalError;
            break;
        }
        TRK_SEND_REPLY_ACK(replyError);

        return kNoError;
    }

    MWTRACE(kTRKTraceGeneral, "SendACK : Calling MessageSend\n");
    error = TRKMessageSend(buffer);
    MWTRACE(kTRKTraceGeneral, "MessageSend err : %ld\n", (long)error);

    return error;
}

DSError TRKDoWriteMemory(TRKBuffer* buffer) {
    TRKMemoryRequest* request = (TRKMemoryRequest*)buffer->data;
    u8 data[TRK_MEMORY_SCRATCH_SIZE] ATTRIBUTE_ALIGN(ARQ_DMA_ALIGNMENT);
    DSError error;
    DSReplyError replyError;
    int options;
    u16 requestedLength;
    u32 address;
    size_t transferLength;
    TRKReplyAckPacket packet;

    address = request->address;
    requestedLength = request->length;
    options = request->options;
    MWTRACE(kTRKTraceGeneral, "WriteMemory (0x%02x) : 0x%08x 0x%08x 0x%08x\n",
            request->prefix.command, (unsigned int)address, requestedLength, options);

    if (options & kMemoryOptionUnsupported) {
        TRK_SEND_REPLY_ACK(kDSReplyUnsupportedOptionError);
        return kNoError;
    }

    transferLength = requestedLength;
    TRKSetBufferPosition(buffer, TRK_PACKET_HEADER_SIZE);

    if (options & kMemoryOptionARAM) {
        TRKReadBuffer(buffer, data + (address & (ARQ_DMA_ALIGNMENT - 1)), transferLength);
        error = TRKTargetAccessARAM(data, address, &transferLength, FALSE);
    } else {
        MemoryAccessOptions accessOptions;

        TRKReadBuffer(buffer, data, transferLength);
        accessOptions = (options & kMemoryOptionUserMemory) ? kUserMemory : kDebuggerMemory;
        error = TRKTargetAccessMemory(data, address, &transferLength, accessOptions, FALSE);
    }

    TRKResetBuffer(buffer, FALSE);

    if (error == kNoError) {
        memset(&packet, 0, sizeof(TRKReplyAckPacket));
        packet.prefix.size = TRK_PACKET_HEADER_SIZE;
        packet.prefix.command = TRK_CMD_ReplyAck;
        packet.error = error;
        error = TRKAppendBuffer(buffer, &packet, TRK_PACKET_HEADER_SIZE);
    }

    if (error != kNoError) {
        switch (error) {
        case kCWDSException:
            replyError = kDSReplyCWDSExceptionError;
            break;
        case kInvalidMemory:
            replyError = kDSReplyInvalidMemoryError;
            break;
        case kMemoryAccessError:
            replyError = kDSReplyMemoryError;
            break;
        case kRegisterAccessError:
            replyError = kDSReplyRegisterError;
            break;
        case kUnsupportedAccessError:
            replyError = kDSReplyUnsupportedAccessError;
            break;
        default:
            replyError = kDSReplyInternalError;
            break;
        }
        TRK_SEND_REPLY_ACK(replyError);

        return kNoError;
    }

    MWTRACE(kTRKTraceGeneral, "SendACK : Calling MessageSend\n");
    error = TRKMessageSend(buffer);
    MWTRACE(kTRKTraceGeneral, "MessageSend err : %ld\n", (long)error);

    return error;
}

DSError TRKDoReadMemory(TRKBuffer* buffer) {
    TRKMemoryRequest* request = (TRKMemoryRequest*)buffer->data;
    u8 data[TRK_MEMORY_SCRATCH_SIZE] ATTRIBUTE_ALIGN(ARQ_DMA_ALIGNMENT);
    int options;
    BOOL isARAM;
    DSError error;
    DSReplyError replyError;
    u16 requestedLength;
    u32 address;
    size_t transferLength;
    TRKReplyAckPacket packet;

    address = request->address;
    requestedLength = request->length;
    options = request->options;

    MWTRACE(kTRKTraceGeneral, "ReadMemory (0x%02x) : 0x%08x 0x%08x 0x%08x\n",
            request->prefix.command, (unsigned int)address, requestedLength, options);

    if (options & kMemoryOptionUnsupported) {
        TRK_SEND_REPLY_ACK(kDSReplyUnsupportedOptionError);
        return kNoError;
    }

    transferLength = requestedLength;
    isARAM = (options & kMemoryOptionARAM);

    error = isARAM
                ? TRKTargetAccessARAM(data, address, &transferLength, TRUE)
                : TRKTargetAccessMemory(data, address, &transferLength,
                                        (options & kMemoryOptionUserMemory) ? kUserMemory : kDebuggerMemory,
                                        TRUE);

    TRKResetBuffer(buffer, FALSE);

    if (error == kNoError) {
        memset(&packet, 0, sizeof(TRKReplyAckPacket));
        packet.error = error;
        packet.prefix.size = transferLength + TRK_PACKET_HEADER_SIZE;
        packet.prefix.command = TRK_CMD_ReplyAck;
        TRKAppendBuffer(buffer, &packet, TRK_PACKET_HEADER_SIZE);

        if (isARAM) {
            error = TRKAppendBuffer(buffer, data + (address & (ARQ_DMA_ALIGNMENT - 1)), transferLength);
        } else {
            error = TRKAppendBuffer(buffer, data, transferLength);
        }
    }

    if (error != kNoError) {
        switch (error) {
        case kCWDSException:
            replyError = kDSReplyCWDSExceptionError;
            break;
        case kInvalidMemory:
            replyError = kDSReplyInvalidMemoryError;
            break;
        case kMemoryAccessError:
            replyError = kDSReplyMemoryError;
            break;
        case kRegisterAccessError:
            replyError = kDSReplyRegisterError;
            break;
        case kUnsupportedAccessError:
            replyError = kDSReplyUnsupportedAccessError;
            break;
        default:
            replyError = kDSReplyInternalError;
            break;
        }
        TRK_SEND_REPLY_ACK(replyError);

        return kNoError;
    }

    MWTRACE(kTRKTraceGeneral, "SendACK : Calling MessageSend\n");
    error = TRKMessageSend(buffer);
    MWTRACE(kTRKTraceGeneral, "MessageSend err : %ld\n", (long)error);

    return error;
}

DSError TRKDoSupportMask(TRKBuffer* buffer) {
    return kNoError;
}

DSError TRKDoVersions(TRKBuffer* buffer) {
    return kNoError;
}

DSError TRKDoOverride(TRKBuffer* buffer) {
    TRK_SEND_REPLY_ACK(kDSReplyNoError);
    __TRK_copy_vectors();

    return kNoError;
}

DSError TRKDoReset(TRKBuffer* buffer) {
    TRK_SEND_REPLY_ACK(kDSReplyNoError);
    __TRK_reset();

    return kNoError;
}

DSError TRKDoDisconnect(TRKBuffer* buffer) {
    TRKEvent event;

    IsTRKConnected = FALSE;
    TRK_SEND_REPLY_ACK(kDSReplyNoError);
    TRKConstructEvent(&event, kShutdownEvent);
    TRKPostEvent(&event);

    return kNoError;
}

DSError TRKDoConnect(TRKBuffer* buffer) {
    IsTRKConnected = TRUE;
    TRK_SEND_REPLY_ACK(kDSReplyNoError);

    return kNoError;
}

void TRKSetConnected(BOOL connected) {
    IsTRKConnected = connected;
}

BOOL TRKGetConnected(void) {
    return IsTRKConnected;
}

void OutputData(const u8* data, int length) {
    int i;

    for (i = 0; i < length; i++) {
        MWTRACE(kTRKTraceVerbose, "%02x ", data[i]);
        if ((i % TRK_DUMP_BYTES_PER_LINE) == TRK_DUMP_BYTES_PER_LINE - 1) {
            MWTRACE(kTRKTraceVerbose, "\n");
        }
    }
    MWTRACE(kTRKTraceVerbose, "\n");
}
