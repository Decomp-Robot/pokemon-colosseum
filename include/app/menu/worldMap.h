#ifndef APP_MENU_WORLDMAP_H
#define APP_MENU_WORLDMAP_H

#include "app/floor/floorCommand.h"
#include "app/menu/debugMenu.h"
#include "app/menu/pocket.h"
#include "app/menu/screenElement.h"
#include "gamedata/gamedatasaveBios.h"

#define WORLD_MAP_SLOT_COUNT 8
#define WORLD_MAP_CHOICE_COUNT 4
#define WORLD_MAP_COMMAND_OFFSET_COUNT 6

typedef struct WorldMapSlot {
    u16 id;
    u32 value;
} WorldMapSlot;

typedef struct WorldMapSlotTable {
    WorldMapSlot slots[WORLD_MAP_SLOT_COUNT];
    s32 count;
} WorldMapSlotTable;

typedef struct WorldMapFieldList {
    u32 selectedField;
    u16 fields[WORLD_MAP_CHOICE_COUNT];
    s32 count;
} WorldMapFieldList;

typedef struct WorldMapCommandOffset {
    ScreenElementId command;
    s16 offsetA;
    s16 offsetB;
    s32 adjustOffsetB;
} WorldMapCommandOffset;

#ifdef __cplusplus
extern "C" {
#endif

extern u32 worldMapFieldMode;
extern u32 worldMapNpcId;
extern u32 worldMapSelectionPending;
extern u16 worldMapSelectionResult;
extern float worldMapSelectionEffectPhase;
extern WorldMapCommandOffset worldMapCommandOffsets[WORLD_MAP_COMMAND_OFFSET_COUNT];
extern WorldMapSlotTable worldMapSlotValues;

u32 runWorldMapSelection(void);
u16 setWorldMapFieldSelection(PocketFieldMode mode, s32 *resultOut, GamedataSaveBios *fieldData);
u8 getWorldMapFieldMode(void);
s32 takeWorldMapSlotValue(s32 id);
void addWorldMapSlotValue(s32 id, s32 value);
int refreshWorldMapCommandAlpha(DbgMenuItem *item, FloorCommandEntry *entry);
int refreshWorldMapCommandAvailability(DbgMenuItem *item, FloorCommandEntry *entry);
int showWorldMapPocketItemCount(DbgMenuItem *item, FloorCommandEntry *entry);
int storeWorldMapFieldSelection(DbgMenuItem *item, FloorCommandEntry *entry);
int adjustWorldMapCommandOffsets(DbgMenuItem *item, FloorCommandEntry *entry);
int handleWorldMapSelectionInput(DbgMenuItem *item);
int updateWorldMapSelectionEffect(DbgMenuItem *item);

#ifdef __cplusplus
}
#endif

#endif
