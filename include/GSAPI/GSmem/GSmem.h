#ifndef GSAPI_GSMEM_GSMEM_H
#define GSAPI_GSMEM_GSMEM_H

#include <dolphin/types.h>

#ifdef __cplusplus
extern "C" {
#endif

typedef u16 GSmemHandle;

s32 GSmemGetOSAvailableMemory(void);
GSmemHandle GSmemAlloc(u32 size, s32 align);
void *GSmemLock(GSmemHandle handle);

#ifdef __cplusplus
}
#endif

#endif
