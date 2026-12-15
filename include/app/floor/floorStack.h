#ifndef APP_FLOOR_FLOORSTACK_H
#define APP_FLOOR_FLOORSTACK_H

#include "pokemon/types.h"

struct GSmodel;

typedef struct FloorStackEntry {
    u8 inUse;
    u8 reserved0[7];
    struct GSmodel *model;
    u8 reserved1[20];
    u8 scriptRunEnabled;
    u8 reserved2[43];
    u16 scriptTaskHandle;
    u8 reserved3[142];
} FloorStackEntry;

#ifdef __cplusplus
extern "C" {
#endif

u8 floorStackIsNested(void);
u32 floorStackGetThreadGroupID(void);
FloorStackEntry *floorStackGetEntryAt(s32 index);
s32 floorStackGetEntryCapacity(void);
s32 floorStackRemoveEntry(FloorStackEntry *entry, u8 freeWalkList);
void floorStackSuspendEntryScripts(void);
void floorStackRemoveAllEntries(u8 freeWalkList);

#ifdef __cplusplus
}
#endif

#endif
