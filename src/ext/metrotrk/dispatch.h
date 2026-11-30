#ifndef METROTRK_DISPATCH_H
#define METROTRK_DISPATCH_H

#include "dserror.h"
#include "msgbuf.h"

#ifdef __cplusplus
extern "C" {
#endif

DSError TRKInitializeDispatcher(void);
DSError TRKDispatchMessage(TRKBuffer* buffer);

#ifdef __cplusplus
}
#endif

#endif
