#include "support.h"

#include <string.h>

#include "MWTrace.h"
#include "dispatch.h"
#include "msgbuf.h"
#include "packet.h"
#include "serpoll.h"

#define TRK_FILE_ACCESS_CHUNK_SIZE 2048
#define TRK_REQUEST_POLL_LIMIT 79999980
#define TRK_FILE_REQUEST_RETRIES 3
#define TRK_POSITION_FILE_REPLY_ARG 3
#define TRK_CLOSE_FILE_REPLY_ARG 3
#define TRK_OPEN_FILE_REPLY_ARG 7
#define TRK_READ_FILE_REPLY_ARG 5
#define TRK_WRITE_FILE_REPLY_ARG 5
#define TRK_STDIN_HANDLE 0

typedef struct TRKOpenFileRequest {
    TRKPacketPrefix prefix;
    u8 mode;
    u8 reserved1[3];
    u16 pathLength;
    u8 reserved2[TRK_PACKET_HEADER_SIZE - sizeof(TRKPacketPrefix) - sizeof(u8) - 3 - sizeof(u16)];
} TRKOpenFileRequest;

typedef struct TRKCloseFileRequest {
    TRKPacketPrefix prefix;
    u32 handle;
    u8 reserved[TRK_PACKET_HEADER_SIZE - sizeof(TRKPacketPrefix) - sizeof(u32)];
} TRKCloseFileRequest;

typedef struct TRKPositionFileRequest {
    TRKPacketPrefix prefix;
    u32 handle;
    u32 position;
    u8 mode;
    u8 reserved[TRK_PACKET_HEADER_SIZE - sizeof(TRKPacketPrefix) - 2 * sizeof(u32) - sizeof(u8)];
} TRKPositionFileRequest;

typedef struct TRKFileAccessRequest {
    TRKPacketPrefix prefix;
    u32 handle;
    u16 length;
    u8 reserved[TRK_PACKET_HEADER_SIZE - sizeof(TRKPacketPrefix) - sizeof(u32) - sizeof(u16)];
} TRKFileAccessRequest;

typedef struct TRKFileReply {
    TRKPacketPrefix prefix;
    u32 handle;
    u32 reserved1;
    DSIOResult result;
    u16 length;
    u8 reserved2[2];
    u32 position;
    u8 reserved3[TRK_PACKET_HEADER_SIZE - sizeof(TRKPacketPrefix) - 3 * sizeof(u32) -
                 sizeof(DSIOResult) - sizeof(u16) - 2];
} TRKFileReply;

DSError HandlePositionFileSupportRequest(u32 handle, u32* position, u8 mode, DSIOResult* result) {
    TRKPositionFileRequest packet;
    MessageBufferID replyID;
    MessageBufferID bufferID;
    TRKBuffer* buffer;
    DSError error;

    memset(&packet, 0, sizeof(packet));
    packet.prefix.command = TRK_CMD_PositionFile;
    packet.prefix.size = sizeof(packet);
    packet.handle = handle;
    packet.position = *position;
    packet.mode = mode;

    error = TRKGetFreeBuffer(&bufferID, &buffer);
    if (error == kNoError) {
        error = TRKAppendBuffer_ui8(buffer, (const u8*)&packet, sizeof(packet));
    }
    if (error == kNoError) {
        TRKBuffer* replyBuffer;

        *result = kDSIONoError;
        *position = (u32)-1;
        error = TRKRequestSend(buffer, &replyID, TRK_POSITION_FILE_REPLY_ARG,
                               TRK_FILE_REQUEST_RETRIES, FALSE);
        if (error == kNoError) {
            replyBuffer = TRKGetBuffer(replyID);
            if (replyBuffer != NULL) {
                TRKFileReply* reply = (TRKFileReply*)replyBuffer->data;

                *result = reply->result;
                *position = reply->position;
            }
        }
        TRKReleaseBuffer(replyID);
    }
    TRKReleaseBuffer(bufferID);
    return error;
}

DSError HandleCloseFileSupportRequest(u32 handle, DSIOResult* result) {
    TRKCloseFileRequest packet;
    MessageBufferID replyID;
    MessageBufferID bufferID;
    TRKBuffer* buffer;
    DSError error;
    TRKBuffer* replyBuffer;

    memset(&packet, 0, sizeof(packet));
    packet.prefix.command = TRK_CMD_CloseFile;
    packet.prefix.size = sizeof(packet);
    packet.handle = handle;

    error = TRKGetFreeBuffer(&bufferID, &buffer);
    if (error == kNoError) {
        error = TRKAppendBuffer_ui8(buffer, (const u8*)&packet, sizeof(packet));
    }
    if (error == kNoError) {
        *result = kDSIONoError;
        error = TRKRequestSend(buffer, &replyID, TRK_CLOSE_FILE_REPLY_ARG,
                               TRK_FILE_REQUEST_RETRIES, FALSE);
        if (error == kNoError) {
            replyBuffer = TRKGetBuffer(replyID);
        }
        if (error == kNoError) {
            TRKFileReply* reply = (TRKFileReply*)replyBuffer->data;

            *result = reply->result;
        }
        TRKReleaseBuffer(replyID);
    }
    TRKReleaseBuffer(bufferID);
    return error;
}

DSError HandleOpenFileSupportRequest(const char* path, u8 mode, u32* handle, DSIOResult* result) {
    TRKOpenFileRequest packet;
    MessageBufferID replyID;
    MessageBufferID bufferID;
    TRKBuffer* buffer;
    DSError error;
    TRKBuffer* replyBuffer;

    memset(&packet, 0, sizeof(packet));
    *handle = 0;
    packet.prefix.command = TRK_CMD_OpenFile;
    packet.prefix.size = strlen(path) + sizeof(packet) + 1;
    packet.mode = mode;
    packet.pathLength = strlen(path) + 1;

    TRKGetFreeBuffer(&bufferID, &buffer);
    error = TRKAppendBuffer_ui8(buffer, (const u8*)&packet, sizeof(packet));
    if (error == kNoError) {
        error = TRKAppendBuffer_ui8(buffer, (const u8*)path, strlen(path) + 1);
    }
    if (error == kNoError) {
        TRKFileReply* reply;

        *result = kDSIONoError;
        error = TRKRequestSend(buffer, &replyID, TRK_OPEN_FILE_REPLY_ARG,
                               TRK_FILE_REQUEST_RETRIES, FALSE);
        if (error == kNoError) {
            replyBuffer = TRKGetBuffer(replyID);
        }
        reply = (TRKFileReply*)replyBuffer->data;
        *result = reply->result;
        *handle = reply->handle;
        TRKReleaseBuffer(replyID);
    }
    TRKReleaseBuffer(bufferID);
    return error;
}

DSError TRKRequestSend(TRKBuffer* buffer, MessageBufferID* replyBufferID, int unusedReplyArg,
                       int retries, BOOL waitWithTimeout) {
    DSError error = kNoError;
    TRKBuffer* replyBuffer;
    u32 pollCount;
    int attempts = retries + 1;
    u8 msgCommand;
    DSReplyError msgError;
    BOOL badReply = TRUE;

    *replyBufferID = TRK_INVALID_BUFFER_ID;
    while (attempts != 0 && *replyBufferID == TRK_INVALID_BUFFER_ID && error == kNoError) {
        MWTRACE(kTRKTraceGeneral, "Calling MessageSend\n");
        error = TRKMessageSend(buffer);
        if (error == kNoError) {
            if (waitWithTimeout != FALSE) {
                pollCount = 0;
            }
            while (1) {
                do {
                    *replyBufferID = TRKTestForPacket();
                } while (*replyBufferID == TRK_INVALID_BUFFER_ID &&
                         (!waitWithTimeout || ++pollCount < TRK_REQUEST_POLL_LIMIT));
                if (*replyBufferID == TRK_INVALID_BUFFER_ID) {
                    break;
                }
                badReply = FALSE;
                replyBuffer = TRKGetBuffer(*replyBufferID);
                TRKSetBufferPosition(replyBuffer, 0);
                OutputData(replyBuffer->data, replyBuffer->length);
                msgCommand = ((TRKReplyAckPacket*)replyBuffer->data)->prefix.command;
                MWTRACE(kTRKTraceGeneral, "msg_command : 0x%02x hdr->cmdID 0x%02x\n", msgCommand,
                        msgCommand);
                if (msgCommand >= TRK_CMD_ReplyAck) {
                    break;
                }
                TRKProcessInput(*replyBufferID);
                *replyBufferID = TRK_INVALID_BUFFER_ID;
            }
            if (*replyBufferID != TRK_INVALID_BUFFER_ID) {
                if (replyBuffer->length < sizeof(TRKReplyAckPacket)) {
                    badReply = TRUE;
                }
                if (error == kNoError && !badReply) {
                    msgError = (DSReplyError)((TRKReplyAckPacket*)replyBuffer->data)->error;
                    MWTRACE(kTRKTraceGeneral, "msg_error : 0x%02x\n", msgError);
                }
                if (error == kNoError && !badReply) {
                    if ((int)msgCommand != TRK_CMD_ReplyAck || msgError != kDSReplyNoError) {
                        MWTRACE(kTRKTraceVerbose,
                                "RequestSend : Bad ack or non ack received msg_command : 0x%02x "
                                "msg_error 0x%02x\n",
                                msgCommand, msgError);
                        badReply = TRUE;
                    }
                }
                if (error != kNoError || badReply) {
                    TRKReleaseBuffer(*replyBufferID);
                    *replyBufferID = TRK_INVALID_BUFFER_ID;
                }
            }
        }
        attempts--;
    }
    if (*replyBufferID == TRK_INVALID_BUFFER_ID) {
        error = kNoReplyError;
    }
    return error;
}

DSError TRKSuppAccessFile(u32 handle, u8* data, size_t* count, DSIOResult* result, BOOL needReply,
                          BOOL read) {
    TRKFileAccessRequest packet;
    MessageBufferID replyID;
    MessageBufferID bufferID;
    TRKBuffer* buffer;
    DSError error;
    TRKBuffer* replyBuffer;
    size_t chunk;
    size_t transferred;
    BOOL lengthMismatch;
    if (data == NULL || *count == 0) {
        return kInvalidArgumentError;
    }
    lengthMismatch = FALSE;
    *result = kDSIONoError;
    transferred = 0;
    error = kNoError;
    while (!lengthMismatch && transferred < *count && error == kNoError && *result == kDSIONoError) {
        memset(&packet, 0, sizeof(packet));
        if (*count - transferred <= TRK_FILE_ACCESS_CHUNK_SIZE) {
            chunk = *count - transferred;
        } else {
            chunk = TRK_FILE_ACCESS_CHUNK_SIZE;
        }
        packet.prefix.command = read ? TRK_CMD_ReadFile : TRK_CMD_WriteFile;
        packet.prefix.size = read ? sizeof(packet) : chunk + sizeof(packet);
        packet.handle = handle;
        packet.length = chunk;

        TRKGetFreeBuffer(&bufferID, &buffer);
        error = TRKAppendBuffer_ui8(buffer, (const u8*)&packet, sizeof(packet));
        if (!read && error == kNoError) {
            error = TRKAppendBuffer_ui8(buffer, data + transferred, chunk);
        }
        if (error == kNoError) {
            if (needReply) {
                TRKFileReply* reply;
                u8 replyResult;
                size_t replyLength;
                error = TRKRequestSend(buffer, &replyID,
                                       read ? TRK_READ_FILE_REPLY_ARG : TRK_WRITE_FILE_REPLY_ARG,
                                       TRK_FILE_REQUEST_RETRIES, !(read && handle == TRK_STDIN_HANDLE));
                if (error == kNoError) {
                    replyBuffer = TRKGetBuffer(replyID);
                }
                reply = (TRKFileReply*)replyBuffer->data;
                replyLength = reply->length;
                replyResult = (u8)reply->result;
                if (read && error == kNoError && replyLength <= chunk) {
                    TRKSetBufferPosition(replyBuffer, TRK_PACKET_HEADER_SIZE);
                    error = TRKReadBuffer_ui8(replyBuffer, data + transferred, replyLength);
                    if (error == kMessageBufferEmpty) {
                        error = kNoError;
                    }
                }
                if (replyLength != chunk) {
                    chunk = replyLength;
                    lengthMismatch = TRUE;
                }
                *result = replyResult;
                TRKReleaseBuffer(replyID);
            } else {
                error = TRKMessageSend(buffer);
            }
        }
        TRKReleaseBuffer(bufferID);
        transferred += chunk;
    }
    *count = transferred;
    return error;
}
