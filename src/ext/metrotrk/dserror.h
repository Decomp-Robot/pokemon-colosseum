#ifndef METROTRK_DSERROR_H
#define METROTRK_DSERROR_H

typedef enum DSError {
    kUARTError = -1,
    kNoError,
    kEventQueueFull = 256
} DSError;

#endif
