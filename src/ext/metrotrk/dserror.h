#ifndef METROTRK_DSERROR_H
#define METROTRK_DSERROR_H

typedef enum DSError {
    kUARTError = -1,
    kNoError,
    kInternalError,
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
    kUnsupportedAccessError
} DSError;

#endif
