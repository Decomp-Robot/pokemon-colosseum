#ifndef GSAPI_GSTHREAD_GSTHREAD_H
#define GSAPI_GSTHREAD_GSTHREAD_H

#include "pokemon/types.h"

typedef struct GSthread GSthread;
typedef int (*GSthreadEntry)();

#ifdef __cplusplus
extern "C" {
#endif

GSthread *GSthreadCreate(u8 priority, u32 groupID, u32 stackSize,
                        u8 usesFPU, u8 autoDelete, GSthreadEntry entry);
void GSthreadSetArgs(GSthread *thread, int wordCount, ...);
u8 GSthreadGetRunning(GSthread *thread);
void GSthreadSuspend(GSthread *thread);
u32 GSthreadRelease(GSthread *thread);
void GSthreadDispatch(void);

#ifdef __cplusplus
}
#endif

#endif
