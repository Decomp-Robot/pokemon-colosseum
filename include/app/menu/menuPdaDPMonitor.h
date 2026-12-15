#ifndef APP_MENU_MENUPDADPMONITOR_H
#define APP_MENU_MENUPDADPMONITOR_H

#include "app/pokemon/battleDisk.h"
#include "app/pokemon/pokemon.h"

#define PDA_DP_MONITOR_NO_SELECTION (-1)
#define PDA_DP_MONITOR_GRID_ROWS 4
#define PDA_DP_MONITOR_GRID_COLUMNS 9

typedef enum PdaDPMonitorFlag {
    PDA_DP_MONITOR_FLAG_END_SCENE = 1 << 0,
    PDA_DP_MONITOR_FLAG_ALLOW_MOVE_REORDER = 1 << 1,
    PDA_DP_MONITOR_FLAG_START_WITH_TABS = 1 << 2,
    PDA_DP_MONITOR_FLAG_FADE_TRANSITION = 1 << 3,
    PDA_DP_MONITOR_FLAG_CONFIRM_MOVE = 1 << 4,
    PDA_DP_MONITOR_FLAG_USE_SAVE_DATA = 1 << 5,
    PDA_DP_MONITOR_FLAG_VALIDATE_MOVE = 1 << 6,
    PDA_DP_MONITOR_FLAG_FAST_FADE = 1 << 7,
} PdaDPMonitorFlag;

typedef enum PdaDPMonitorDirection {
    PDA_DP_MONITOR_DIRECTION_PREVIOUS = 1,
    PDA_DP_MONITOR_DIRECTION_NEXT,
} PdaDPMonitorDirection;

typedef Pokemon *(*PdaDPMonitorNavigate)(Pokemon *pokemon, PdaDPMonitorDirection direction, void *context);

typedef struct PdaDPMonitorGrid {
    s32 count;
    s8 cells[PDA_DP_MONITOR_GRID_COLUMNS][PDA_DP_MONITOR_GRID_ROWS];
} PdaDPMonitorGrid;

typedef struct PdaDPMonitorState {
    u8 flags;
    u8 phase;
    s8 moveSlot;
    s8 swapSourceSlot;
    s32 result;
    BattleDiskFieldData *trainer;
    Pokemon *pokemon;
    PdaDPMonitorNavigate navigate;
    void *navigationContext;
    u16 extraMoveId;
    s8 gridCursor;
    PdaDPMonitorGrid grid;
} PdaDPMonitorState;

#ifdef __cplusplus
extern "C" {
#endif

extern PdaDPMonitorState menuPdaDPMonitorState;

s32 menuPdaDPMonitorRun(u8 flags, BattleDiskFieldData *trainer, Pokemon *pokemon, u16 extraMoveId,
                       PdaDPMonitorNavigate navigate, void *navigationContext);
s32 menuPdaDPMonitorOpenPartyMon(u8 slot);
s32 menuPdaDPMonitorOpen(Pokemon *pokemon, PdaDPMonitorNavigate navigate, void *navigationContext);
s32 menuPdaDPMonitorOpenForMoveReorder(Pokemon *pokemon, PdaDPMonitorNavigate navigate, void *navigationContext);
s32 menuPdaDPMonitorOpenWithTrainerSave(BattleDiskFieldData *trainer, Pokemon *pokemon,
                                       PdaDPMonitorNavigate navigate, void *navigationContext);

#ifdef __cplusplus
}
#endif

#endif
