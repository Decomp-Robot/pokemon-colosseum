#include <string.h>

#include "app/battle/battleMove.h"
#include "app/floor/floor.h"
#include "app/menu/menuPdaDPMonitor.h"
#include "app/model/modelCache.h"
#include "app/pokemon/trainer.h"
#include "app/task/task.h"

#define PDA_DP_MONITOR_DIRECT_FLAGS (PDA_DP_MONITOR_FLAG_START_WITH_TABS | PDA_DP_MONITOR_FLAG_FADE_TRANSITION)

s32 menuPdaDPMonitorOpenPartyMon(u8 slot)
{
    TrainerParty *party;
    Pokemon *pokemon;

    pokemon = NULL;
    if (slot < TRAINER_PARTY_CAPACITY) {
        party = trainerGetData(NULL, TRAINER_DATA_PARTY);
        if (party != NULL) {
            pokemon = trainerPartyGetPokemon(party, slot);
            if (pokemonIsValid(pokemon) == 0) {
                pokemon = NULL;
            }
        }
    }
    if (pokemon == NULL) {
        return PDA_DP_MONITOR_NO_SELECTION;
    }
    while (modelCacheIsLoading() != 0) {
        waitFrame();
    }
    memset(&menuPdaDPMonitorState, 0, sizeof(menuPdaDPMonitorState));
    menuPdaDPMonitorState.flags = PDA_DP_MONITOR_FLAG_END_SCENE | PDA_DP_MONITOR_FLAG_CONFIRM_MOVE;
    menuPdaDPMonitorState.trainer = NULL;
    menuPdaDPMonitorState.pokemon = pokemon;
    menuPdaDPMonitorState.extraMoveId = MOVE_ID_EMPTY;
    menuPdaDPMonitorState.navigate = NULL;
    menuPdaDPMonitorState.navigationContext = NULL;
    menuPdaDPMonitorState.result = PDA_DP_MONITOR_NO_SELECTION;
    requestFloorOpen(ROOM_PDA_DP_MONITOR);
    if ((menuPdaDPMonitorState.flags & PDA_DP_MONITOR_FLAG_FADE_TRANSITION) != 0) {
        setFloorTransitionScripts(0, 0);
    }
    waitFrame();
    return menuPdaDPMonitorState.result;
}

s32 menuPdaDPMonitorOpen(Pokemon *pokemon, PdaDPMonitorNavigate navigate, void *navigationContext)
{
    const u8 flags = PDA_DP_MONITOR_DIRECT_FLAGS;

    while (modelCacheIsLoading() != 0) {
        waitFrame();
    }
    memset(&menuPdaDPMonitorState, 0, sizeof(menuPdaDPMonitorState));
    menuPdaDPMonitorState.flags = flags;
    menuPdaDPMonitorState.trainer = NULL;
    menuPdaDPMonitorState.pokemon = pokemon;
    menuPdaDPMonitorState.extraMoveId = MOVE_ID_EMPTY;
    menuPdaDPMonitorState.navigate = navigate;
    menuPdaDPMonitorState.navigationContext = navigationContext;
    menuPdaDPMonitorState.result = PDA_DP_MONITOR_NO_SELECTION;
    menuPdaDPMonitorRun(flags, NULL, pokemon, MOVE_ID_EMPTY, navigate, navigationContext);
    return menuPdaDPMonitorState.result;
}

s32 menuPdaDPMonitorOpenForMoveReorder(Pokemon *pokemon, PdaDPMonitorNavigate navigate, void *navigationContext)
{
    const u8 flags = PDA_DP_MONITOR_DIRECT_FLAGS | PDA_DP_MONITOR_FLAG_ALLOW_MOVE_REORDER;

    while (modelCacheIsLoading() != 0) {
        waitFrame();
    }
    memset(&menuPdaDPMonitorState, 0, sizeof(menuPdaDPMonitorState));
    menuPdaDPMonitorState.flags = flags;
    menuPdaDPMonitorState.trainer = NULL;
    menuPdaDPMonitorState.pokemon = pokemon;
    menuPdaDPMonitorState.extraMoveId = MOVE_ID_EMPTY;
    menuPdaDPMonitorState.navigate = navigate;
    menuPdaDPMonitorState.navigationContext = navigationContext;
    menuPdaDPMonitorState.result = PDA_DP_MONITOR_NO_SELECTION;
    menuPdaDPMonitorRun(flags, NULL, pokemon, MOVE_ID_EMPTY, navigate, navigationContext);
    return menuPdaDPMonitorState.result;
}

s32 menuPdaDPMonitorOpenWithTrainerSave(BattleDiskFieldData *trainer, Pokemon *pokemon,
                                       PdaDPMonitorNavigate navigate, void *navigationContext)
{
    const u8 flags = PDA_DP_MONITOR_DIRECT_FLAGS | PDA_DP_MONITOR_FLAG_USE_SAVE_DATA | PDA_DP_MONITOR_FLAG_FAST_FADE;

    while (modelCacheIsLoading() != 0) {
        waitFrame();
    }
    memset(&menuPdaDPMonitorState, 0, sizeof(menuPdaDPMonitorState));
    menuPdaDPMonitorState.flags = flags;
    menuPdaDPMonitorState.trainer = trainer;
    menuPdaDPMonitorState.pokemon = pokemon;
    menuPdaDPMonitorState.extraMoveId = MOVE_ID_EMPTY;
    menuPdaDPMonitorState.navigate = navigate;
    menuPdaDPMonitorState.navigationContext = navigationContext;
    menuPdaDPMonitorState.result = PDA_DP_MONITOR_NO_SELECTION;
    menuPdaDPMonitorRun(flags, trainer, pokemon, MOVE_ID_EMPTY, navigate, navigationContext);
    return menuPdaDPMonitorState.result;
}
