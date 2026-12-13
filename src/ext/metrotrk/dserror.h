#ifndef METROTRK_DSERROR_H
#define METROTRK_DSERROR_H

typedef enum DSError {
    kUARTError = -1,
    kNoError,
    kInternalError,
    kInvalidArgumentError,
    kEventQueueFull = 256,
    kNoMessageBuffersAvailable = 768,
    kMessageBufferFull,
    kMessageBufferEmpty,
    kDispatchError = 1280,
    kInvalidMemory = 1792,
    kInvalidRegister,
    kCWDSException,
    kUnsupportedError,
    kMemoryAccessError,
    kRegisterAccessError,
    kUnsupportedAccessError,
    kNoReplyError = 2048
} DSError;

#endif
