#ifndef METROTRK_MUTEX_TRK_H
#define METROTRK_MUTEX_TRK_H

#include "dserror.h"

typedef unsigned int DSMutex;

#ifdef __cplusplus
extern "C" {
#endif

DSError TRKInitializeMutex(DSMutex* mutex);
DSError TRKAcquireMutex(DSMutex* mutex);
DSError TRKReleaseMutex(DSMutex* mutex);

#ifdef __cplusplus
}
#endif

#endif
