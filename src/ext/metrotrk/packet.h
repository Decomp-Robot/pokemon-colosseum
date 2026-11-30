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
    u8 data[44];
} TRKMemoryRequest;

typedef TRKMemoryRequest TRKReadMemoryRequest;
typedef TRKMemoryRequest TRKWriteMemoryRequest;

typedef struct TRKReplyAckPacket {
    TRKPacketPrefix prefix;
    u8 error;
    u8 data[55];
} TRKReplyAckPacket;

typedef struct TRKReadRegistersRequest {
    TRKPacketPrefix prefix;
    u8 beforeFirstRegister[4];
    u16 firstRegister;
    u8 beforeLastRegister[2];
    u16 lastRegister;
    u8 data[46];
} TRKReadRegistersRequest;

#endif
