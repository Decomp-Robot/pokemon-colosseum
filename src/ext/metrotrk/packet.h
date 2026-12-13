#ifndef METROTRK_PACKET_H
#define METROTRK_PACKET_H

#include <dolphin/types.h>

#define TRK_PACKET_HEADER_SIZE 64

typedef struct TRKPacketPrefix {
    u32 size;
    u8 command;
    u8 headerData[3];
} TRKPacketPrefix;

typedef union TRKPacketHeader {
    TRKPacketPrefix prefix;
    u8 bytes[TRK_PACKET_HEADER_SIZE];
} TRKPacketHeader;

typedef TRKPacketHeader TRKConnectRequest;

typedef struct TRKMemoryRequest {
    TRKPacketPrefix prefix;
    u8 options;
    u8 beforeLength[3];
    u16 length;
    u8 beforeAddress[2];
    u32 address;
    u8 unusedHeaderBytes[TRK_PACKET_HEADER_SIZE - 20];
} TRKMemoryRequest;

typedef TRKMemoryRequest TRKReadMemoryRequest;
typedef TRKMemoryRequest TRKWriteMemoryRequest;

typedef struct TRKSetOptionRequest {
    TRKPacketPrefix prefix;
    u8 option;
    u8 beforeState[3];
    u8 state;
    u8 unusedHeaderBytes[TRK_PACKET_HEADER_SIZE - 13];
} TRKSetOptionRequest;

typedef enum TRKRegisterGroup {
    kTRKRegisterGroupDefault,
    kTRKRegisterGroupFloat,
    kTRKRegisterGroupExtended1,
    kTRKRegisterGroupExtended2
} TRKRegisterGroup;

typedef struct TRKWriteRegistersRequest {
    TRKPacketPrefix prefix;
    u8 registerGroup;
    u8 beforeFirstRegister[3];
    u16 firstRegister;
    u8 beforeLastRegister[2];
    u16 lastRegister;
    u8 unusedHeaderBytes[TRK_PACKET_HEADER_SIZE - 18];
} TRKWriteRegistersRequest;

typedef struct TRKStepRequest {
    TRKPacketPrefix prefix;
    u8 options;
    u8 beforeCount[3];
    u8 count;
    u8 beforeRangeStart[3];
    u32 rangeStart;
    u32 rangeEnd;
    u8 unusedHeaderBytes[TRK_PACKET_HEADER_SIZE - 24];
} TRKStepRequest;

typedef enum DSReplyError {
    kDSReplyNoError = 0,
    kDSReplyError,
    kDSReplyParameterError,
    kDSReplyInternalError,
    kDSReplyInvalidStepError = 17,
    kDSReplyUnsupportedOptionError,
    kDSReplyInvalidMemoryError,
    kDSReplyInvalidRegisterError,
    kDSReplyCWDSExceptionError,
    kDSReplyNotStoppedError,
    kDSReplyUnsupportedAccessError = 32,
    kDSReplyMemoryError,
    kDSReplyRegisterError
} DSReplyError;

typedef struct TRKReplyAckPacket {
    TRKPacketPrefix prefix;
    u8 error;
    u8 unusedHeaderBytes[TRK_PACKET_HEADER_SIZE - 9];
} TRKReplyAckPacket;

typedef struct TRKReadRegistersRequest {
    TRKPacketPrefix prefix;
    u8 beforeFirstRegister[4];
    u16 firstRegister;
    u8 beforeLastRegister[2];
    u16 lastRegister;
    u8 unusedHeaderBytes[TRK_PACKET_HEADER_SIZE - 18];
} TRKReadRegistersRequest;

#endif
