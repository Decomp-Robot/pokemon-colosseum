#ifndef GAMEDATA_GSFLAG_H
#define GAMEDATA_GSFLAG_H

#include "pokemon/types.h"

typedef struct FlagEntry {
    u8 reserved0[3];
    u8 infoIndex;
    u8 reserved1[2];
    s16 next;
} FlagEntry;

typedef struct FlagListInfo {
    s32 entryCount;
    s16 firstEntry;
    s16 reserved;
} FlagListInfo;

typedef struct FlagEntryInfo {
    u8 reserved[20];
    u32 value;
} FlagEntryInfo;

#ifdef __cplusplus
extern "C" {
#endif

extern FlagListInfo *flagListInfo;
extern FlagEntry *flagEntries;
extern FlagEntryInfo *flagEntryInfoTable;

void GSflagInit(u32 *level0, u32 level0WordCount, u32 *level1, u32 level1WordCount,
                u32 *level2, u32 level2WordCount);
u32 GSflagGet(u32 flagId);
void GSflagSet(u32 flagId, u32 value);
void GSflagOn(u32 flagId);
void GSflagOff(u32 flagId);
void GSflagApplyScenario(s32 scenarioEntryId);

#ifdef __cplusplus
}
#endif

#endif
