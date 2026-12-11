#ifndef GSAPI_PSLIST_PSLIST_H
#define GSAPI_PSLIST_PSLIST_H

#include <dolphin/types.h>

#ifdef __cplusplus
extern "C" {
#endif

typedef enum PsListKind {
    PSLIST_KIND_FREE,
    PSLIST_KIND_FRAME,
    PSLIST_KIND_IDLE,
    PSLIST_KIND_POST_RETRACE
} PsListKind;

typedef void (*PsListCallback)(u32 entryId, u32 data);

s32 pslistRegister(PsListKind kind, u8 priority, u32 data, PsListCallback callback);

#ifdef __cplusplus
}
#endif

#endif
