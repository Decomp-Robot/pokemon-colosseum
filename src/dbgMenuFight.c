#include "app/battle/battleAi.h"
#include "app/battle/battleData.h"
#include "app/battle/battleDisplay.h"
#include "app/battle/battleInfo.h"
#include "app/battle/battleMove.h"
#include "app/floor/floorCamera.h"
#include "app/menu/dbgMenu.h"
#include "app/menu/menuPokemon.h"
#include "app/menu/menuWindow.h"
#include "app/menu/screenElement.h"
#include "app/message/message.h"
#include "app/model/modelCache.h"
#include "app/pad/padInput.h"
#include "app/pokemon/battleDisk.h"
#include "app/pokemon/pokemon.h"
#include "app/task/task.h"
#include "pokemon/battlePokemon.h"
#include "pokemon/model.h"
#include "pokemon/types.h"

static const u16 CAMERA_INFO_X = 20;
static const u16 CAMERA_INFO_Y = 260;
static const u32 FIGHT_PAD_PORT = 1;
static const int TRAINER_AI_ADDSUB_LIMIT = 200;

static const int FIGHT_MOVE_SELECTION_COUNT = MOVE_ID_PSYCHO_BOOST + 1;

static const int POKEMON_SELECTION_CANCELLED = -1;

u16 dbgFightPokemonSelectIndex = 1;

int dbgMenuCameraReset(void)
{
    floorCameraResetEditor();
    return 0;
}

int dbgMenuCameraToggleInfo(void)
{
    if (menuWindowIsOpen(MENU_WINDOW_CAMERA_INFO) != 0) {
        menuWindowCloseSingle(MENU_WINDOW_CAMERA_INFO);
    } else {
        menuWindowOpenEx(MENU_WINDOW_CAMERA_INFO, MENU_WINDOW_NONE, 0, 0, 1, 0);
        menuWindowSetPosition(MENU_WINDOW_CAMERA_INFO, CAMERA_INFO_X, CAMERA_INFO_Y);
    }
    return 0;
}

int dbgMenuCameraSetMode(MenuWindow *window, CameraEditorMenuChoice choice)
{
    switch (choice) {
    case CAMERA_EDITOR_MENU_FOLLOW:
    default:
        floorCameraSetEditorMode(FLOOR_CAMERA_EDITOR_FOLLOW);
        break;
    case CAMERA_EDITOR_MENU_ROTATE:
        floorCameraSetEditorMode(FLOOR_CAMERA_EDITOR_ROTATE);
        break;
    case CAMERA_EDITOR_MENU_MOVE:
        floorCameraSetEditorMode(FLOOR_CAMERA_EDITOR_MOVE);
        break;
    }
    return 0;
}

int dbgMenuFightTestTrainerSecondLossMessage(void)
{
    u32 messageId = battleDiskGetValue(0, dbgFightDialogueTrainerId, BATTLE_DISK_VALUE_TRAINER_DIALOGUE_ID, BATTLE_DISK_DIALOGUE_SECOND_DEFEAT);

    if (messageId == 0) {
        return -1;
    }
    menuMessageOpenWithId(messageId, 1, MESSAGE_DISPLAY_ARGUMENT_SET);
    menuMessageClose(MESSAGE_WINDOW_CLOSE_WAIT);
    return 1;
}

int dbgMenuFightTestTrainerLossMessage(void)
{
    u32 messageId = battleDiskGetValue(0, dbgFightDialogueTrainerId, BATTLE_DISK_VALUE_TRAINER_DIALOGUE_ID, BATTLE_DISK_DIALOGUE_DEFEAT);

    if (messageId == 0) {
        return -1;
    }
    menuMessageOpenWithId(messageId, 1, MESSAGE_DISPLAY_ARGUMENT_SET);
    menuMessageClose(MESSAGE_WINDOW_CLOSE_WAIT);
    return 1;
}

int dbgMenuFightTestTrainerWinMessage(void)
{
    u32 messageId = battleDiskGetValue(0, dbgFightDialogueTrainerId, BATTLE_DISK_VALUE_TRAINER_DIALOGUE_ID, BATTLE_DISK_DIALOGUE_VICTORY);

    if (messageId == 0) {
        return -1;
    }
    menuMessageOpenWithId(messageId, 1, MESSAGE_DISPLAY_ARGUMENT_SET);
    menuMessageClose(MESSAGE_WINDOW_CLOSE_WAIT);
    return 1;
}

int dbgMenuFightTestTrainerIntroMessage(void)
{
    u32 messageId = battleDiskGetValue(0, dbgFightDialogueTrainerId, BATTLE_DISK_VALUE_TRAINER_DIALOGUE_ID, BATTLE_DISK_DIALOGUE_INTRO);

    if (messageId == 0) {
        return -1;
    }
    menuMessageOpenWithId(messageId, 1, MESSAGE_DISPLAY_ARGUMENT_SET);
    menuMessageClose(MESSAGE_WINDOW_CLOSE_WAIT);
    return 1;
}

static inline int selectFightTableEntry(u16 initial, char *(*getName)(u16 index), u32 *const *selectionCount)
{
    int selection;

    if (menuPokemonSelect(initial, &selection, getName) == 0) {
        return POKEMON_SELECTION_CANCELLED;
    }
    if ((u32)selection >= **selectionCount) {
        selection = **selectionCount - 1;
    }
    menuPokemonSelectClose();
    return selection;
}

static inline int selectFightOption(u16 initial, char *(*getName)(u16 index), u32 selectionCount)
{
    int selection;

    if (menuPokemonSelect(initial, &selection, getName) == 0) {
        return POKEMON_SELECTION_CANCELLED;
    }
    if ((u32)selection >= selectionCount) {
        selection = selectionCount - 1;
    }
    menuPokemonSelectClose();
    return selection;
}

int dbgMenuFightSelectDialogueTrainer(void)
{
    int trainer = selectFightTableEntry(dbgFightDialogueTrainerId, dbgMenuFightGetTrainerDeckName, &battleTrainerDeckCount);
    if (trainer < 0) {
        return -1;
    }
    dbgFightDialogueTrainerId = trainer;
    return 1;
}

static inline void editFightSetupTrainer(BattleInfo *data, BattleInfoTrainerSlot slot)
{
    int deck;
    int controller;

    deck = selectFightTableEntry(battleInfoGetTrainerDeckId(data, slot), dbgMenuFightGetTrainerDeckName,
                                 &battleTrainerDeckCount);
    if (deck < 0) {
        return;
    }
    battleInfoSetTrainerDeckId(data, slot, deck);

    controller = selectFightOption(battleInfoGetTrainerController(data, slot), dbgMenuFightGetControllerName,
                                   BATTLE_CONTROLLER_COUNT);
    if (controller < 0) {
        return;
    }
    battleInfoSetTrainerController(data, slot, controller);
}

int dbgMenuFightEditBattleSetup(u16 index)
{
    BattleInfo saved;
    BattleInfo *data;

    if (index == 0) {
        return 1;
    }
    if (index >= *battleInfoCount) {
        return 1;
    }
    data = battleInfoGet(index);
    saved = *data;
    while (1) {
        int result = menuWindowOpenEx(MENU_WINDOW_BATTLE_SETUP, MENU_WINDOW_NONE, 0, 0, 1, 1, index);

        if (result == MENU_WINDOW_SELECTION_CANCEL) {
            menuWindowClose(MENU_WINDOW_BATTLE_SETUP, MENU_WINDOW_CLOSE_ALL, MENU_WINDOW_WAIT_FOR_CLOSE);
            *data = saved;
            return -1;
        }
        if (result == MENU_WINDOW_SELECTION_CLOSE) {
            if (menuWindowOpen(MENU_WINDOW_YES_NO, 1) != MENU_YES_NO_YES) {
                menuWindowClose(MENU_WINDOW_YES_NO, MENU_WINDOW_CLOSE_ALL, MENU_WINDOW_WAIT_FOR_CLOSE);
                continue;
            }
            menuWindowClose(MENU_WINDOW_YES_NO, MENU_WINDOW_CLOSE_ALL, MENU_WINDOW_WAIT_FOR_CLOSE);
            break;
        }
        switch (menuWindowGetSelectedElementId(MENU_WINDOW_BATTLE_SETUP)) {
        case SCREEN_ELEMENT_BATTLE_SETUP_TYPE: {
            int value = selectFightTableEntry(battleInfoGetType(data), dbgMenuFightGetBattleTypeName, &battleTypeCount);
            if (value < 0) {
                continue;
            }
            battleInfoSetType(data, value);
            break;
        }
        case SCREEN_ELEMENT_BATTLE_SETUP_STYLE: {
            int value = selectFightTableEntry(battleInfoGetStyle(data), dbgMenuFightGetBattleStyleName, &battleStyleCount);
            if (value < 0) {
                continue;
            }
            battleInfoSetStyle(data, value);
            break;
        }
        case SCREEN_ELEMENT_BATTLE_SETUP_FIELD: {
            int value = selectFightTableEntry(battleInfoGetField(data), dbgMenuFightGetBattleFieldName, &battleFieldCount);
            if (value < 0) {
                continue;
            }
            battleInfoSetField(data, value);
            break;
        }
        case SCREEN_ELEMENT_BATTLE_SETUP_TRAINER_1:
            editFightSetupTrainer(data, BATTLE_INFO_TRAINER_1);
            break;
        case SCREEN_ELEMENT_BATTLE_SETUP_TRAINER_2:
            editFightSetupTrainer(data, BATTLE_INFO_TRAINER_2);
            break;
        case SCREEN_ELEMENT_BATTLE_SETUP_TRAINER_3:
            editFightSetupTrainer(data, BATTLE_INFO_TRAINER_3);
            break;
        case SCREEN_ELEMENT_BATTLE_SETUP_TRAINER_4:
            editFightSetupTrainer(data, BATTLE_INFO_TRAINER_4);
            break;
        }
    }
    menuWindowClose(MENU_WINDOW_BATTLE_SETUP, MENU_WINDOW_CLOSE_ALL, MENU_WINDOW_WAIT_FOR_CLOSE);
    return 1;
}

void dbmMenuFightButtonNormal(MenuWindow *window)
{
    if (window == 0) {
        return;
    }
    if ((padGetButtons(FIGHT_PAD_PORT) & padGetButtonChanges(FIGHT_PAD_PORT)) & PAD_INPUT_BUTTON_A) {
        window->changed = 1;
        window->fixedSelection = menuWindowGetSelectedElementId(window->id);
    }
    if ((padGetButtons(FIGHT_PAD_PORT) & padGetButtonChanges(FIGHT_PAD_PORT)) & PAD_INPUT_BUTTON_START) {
        window->changed = 1;
        window->fixedSelection = MENU_WINDOW_SELECTION_CLOSE;
    }
    if ((padGetButtons(FIGHT_PAD_PORT) & padGetButtonChanges(FIGHT_PAD_PORT)) & PAD_INPUT_BUTTON_B) {
        window->changed = 1;
        window->refreshPending = 1;
        window->fixedSelection = MENU_WINDOW_SELECTION_CANCEL;
    }
}

int dbgMenuFightForceTimeOut(void)
{
    if (dbgTriggerIsEnabled() == 0) {
        return -1;
    }
    battleJudgeTimeout(0);
    dbgMenuClose();
    return 0;
}

int dbgMenuFightForceLoss(void)
{
    if (dbgTriggerIsEnabled() == 0) {
        return -1;
    }
    battleSetEndStatus(BATTLE_END_LOSS);
    dbgMenuClose();
    return 0;
}

int dbgMenuFightForceWin(void)
{
    if (dbgTriggerIsEnabled() == 0) {
        return -1;
    }
    battleSetEndStatus(BATTLE_END_WIN);
    dbgMenuClose();
    return 0;
}

int dbgMenuFightEditPartyPokemon5(void)
{
    BattleDiskPokemon *pokemon;

    if (dbgTriggerIsEnabled() == 0) {
        return -1;
    }
    pokemon = battleDiskTrainerGetPartyPokemon(dbgFightTrainer, BATTLE_PARTY_SLOT_6);
    dbgFightPartyPokemon = pokemon;
    if (pokemon == 0) {
        return -1;
    }
    return _dbgMenuFightFightPokemonSelectSub(pokemon);
}

int dbgMenuFightEditPartyPokemon4(void)
{
    BattleDiskPokemon *pokemon;

    if (dbgTriggerIsEnabled() == 0) {
        return -1;
    }
    pokemon = battleDiskTrainerGetPartyPokemon(dbgFightTrainer, BATTLE_PARTY_SLOT_5);
    dbgFightPartyPokemon = pokemon;
    if (pokemon == 0) {
        return -1;
    }
    return _dbgMenuFightFightPokemonSelectSub(pokemon);
}

int dbgMenuFightEditPartyPokemon3(void)
{
    BattleDiskPokemon *pokemon;

    if (dbgTriggerIsEnabled() == 0) {
        return -1;
    }
    pokemon = battleDiskTrainerGetPartyPokemon(dbgFightTrainer, BATTLE_PARTY_SLOT_4);
    dbgFightPartyPokemon = pokemon;
    if (pokemon == 0) {
        return -1;
    }
    return _dbgMenuFightFightPokemonSelectSub(pokemon);
}

int dbgMenuFightEditPartyPokemon2(void)
{
    BattleDiskPokemon *pokemon;

    if (dbgTriggerIsEnabled() == 0) {
        return -1;
    }
    pokemon = battleDiskTrainerGetPartyPokemon(dbgFightTrainer, BATTLE_PARTY_SLOT_3);
    dbgFightPartyPokemon = pokemon;
    if (pokemon == 0) {
        return -1;
    }
    return _dbgMenuFightFightPokemonSelectSub(pokemon);
}

int dbgMenuFightEditPartyPokemon1(void)
{
    BattleDiskPokemon *pokemon;

    if (dbgTriggerIsEnabled() == 0) {
        return -1;
    }
    pokemon = battleDiskTrainerGetPartyPokemon(dbgFightTrainer, BATTLE_PARTY_SLOT_2);
    dbgFightPartyPokemon = pokemon;
    if (pokemon == 0) {
        return -1;
    }
    return _dbgMenuFightFightPokemonSelectSub(pokemon);
}

int dbgMenuFightEditPartyPokemon0(void)
{
    BattleDiskPokemon *pokemon;

    if (dbgTriggerIsEnabled() == 0) {
        return -1;
    }
    pokemon = battleDiskTrainerGetPartyPokemon(dbgFightTrainer, BATTLE_PARTY_SLOT_1);
    dbgFightPartyPokemon = pokemon;
    if (pokemon == 0) {
        return -1;
    }
    return _dbgMenuFightFightPokemonSelectSub(pokemon);
}

int _dbgMenuFightFightPokemonSelectSub(BattleDiskPokemon *pokemon)
{
    u8 appearanceChanged = 0;
    u8 attributesChanged = 0;
    u8 abilityChanged = 0;
    u8 heldItemChanged = 0;
    BattleDiskFieldData *trainer;
    Pokemon *diskPokemon;
    u8 previousLevel;
    int result;
    BattlePokemon *battlePokemon;
    PokemonModel *model;
    PokemonModel *newModel;
    u16 species;
    u16 i;
    u16 battleStyle;

    battleStyle = battleDataGetValue(0, 0, BATTLE_DATA_VALUE_BATTLE_STYLE, 0);
    diskPokemon = battleDiskPokemonGetRecord(pokemon);
    if (diskPokemon == 0) {
        return -1;
    }
    trainer = battleFindPokemonTrainer(0, pokemon);
    if (trainer == 0) {
        return -1;
    }
    previousLevel = battleDiskPokemonGetLevel(pokemon);
    if (battleDiskTrainerGetPokemonStatus(trainer, pokemon) == BATTLE_DISK_POKEMON_RECORD_MATCH) {
        battlePokemon = battleDiskTrainerFindActivePokemon(trainer, pokemon);
        if (battlePokemonUsesLocalRecord(battlePokemon) == 1) {
            return -1;
        }
        if (battlePokemon != 0) {
            battlePokemonGetAbility(battlePokemon);
            for (i = 0; i < POKEMON_TYPE_SLOT_COUNT; i++) {
                battlePokemonGetType(battlePokemon, POKEMON_TYPE_SLOT_PRIMARY);
            }
        }
        result = dbgMenuEditPokemon(diskPokemon, 1, &appearanceChanged, &attributesChanged, &abilityChanged, &heldItemChanged);
        if (result == 1) {
            species = battlePokemonGetValue(diskPokemon, 0, BATTLE_POKEMON_VALUE_SPECIES, 0);
            if (battlePokemon != 0) {
                model = (PokemonModel *)battlePokemonGetValue(battlePokemon, 0,
                    BATTLE_POKEMON_VALUE_MODEL, 0);
                if (model != 0) {
                    modelCacheLoadPokemon(diskPokemon, 0, 0);
                    while (modelCacheGetModelLoadStatus(modelCacheGetPokemonModelId(diskPokemon)) == MODEL_CACHE_PENDING) {
                        waitFrame();
                    }
                    newModel = pokemonModelCreateForPokemon(diskPokemon);
                    battleGridReplacePokemon(model, newModel);
                    battleGridLayoutPokemon();
                    battlePokemonSetValue(battlePokemon, 0, BATTLE_POKEMON_VALUE_MODEL, 0, (s32)newModel);
                    pokemonModelDestroy(model);
                    pokemonModelSetVisible(newModel, 1);
                    battlePokemonClearStatus(battlePokemon, STATUS_DESCRIPTOR_SUBSTITUTE);
                }
                battlePokemonRefreshDisplay(battlePokemon,
                    battleDataGetValue(0, 0, BATTLE_DATA_VALUE_BATTLE_STYLE, 0), 1);
                pokemonModelApplyRecordEffects(diskPokemon,
                    (PokemonModel *)battlePokemonGetValue(battlePokemon, 0, BATTLE_POKEMON_VALUE_MODEL, 0));
                battlePokemonSetAbility(battlePokemon, pokemonGetAbilityId(diskPokemon));
                for (i = 0; i < POKEMON_TYPE_SLOT_COUNT; i++) {
                    battlePokemonSetType(battlePokemon, i,
                        battlePokemonGetValue(0, species, BATTLE_POKEMON_VALUE_SPECIES_TYPE, i));
                }
            }
        }
    } else {
        result = dbgMenuEditPokemon(diskPokemon, 1, 0, 0, 0, 0);
    }
    if (battleDiskPokemonGetLevel(pokemon) > previousLevel) {
        battlePokemonSetValue(pokemon, 0, BATTLE_POKEMON_VALUE_LEVEL_UP_PENDING, 0, 1);
    }
    battleTrainerRefreshDisplay(trainer, battleStyle);
    return result;
}

static inline int selectFightPokemon(void)
{
    int selection;
    u32 count;

    if (menuPokemonSelect(dbgFightPokemonSelectIndex, &selection, dbgMenuFightGetPokemonName) == 0) {
        return POKEMON_SELECTION_CANCELLED;
    }
    count = *pokemonSelectionCountPtr;
    if (selection >= count) {
        selection = count - 1;
    }
    menuPokemonSelectClose();
    return selection;
}

int dbgMenuFightFightPokemonSelectCallback(void)
{
    int selection;

    if (dbgTriggerIsEnabled() == 0) {
        return DBG_MENU_CALLBACK_DISABLED;
    }
    while (1) {
        selection = selectFightPokemon();
        if (selection < 0) {
            return DBG_MENU_CALLBACK_COMPLETE;
        }
        dbgFightPokemonSelectIndex = selection;
        dbgMenuFightEditSelectedPokemon(selection);
    }
}

int dbgMenuFightFightTrainerAiDataEdit(void)
{
    u16 deckId;
    u16 aiId;

    deckId = battleDiskGetValue(dbgFightTrainer, 0, BATTLE_DISK_VALUE_TRAINER_DECK_ID, 0);
    aiId = battleDiskGetValue(0, deckId, BATTLE_DISK_VALUE_TRAINER_AI_ID, 0);

    if (dbgTriggerIsEnabled() == 0) {
        return -1;
    }
    return dbgMenuFightEditTrainerAiData(aiId);
}

int dbgMenuFightFightTrainerAiAddsubCombo(void)
{
    return dbgMenuFightEditAiCombo();
}

int dbgMenuFightFightTrainerAiAddsubItem(void)
{
    return dbgMenuFightEditAiItem();
}

int dbgMenuFightFightTrainerAiAddsubWazaUsewaza(void)
{
    return dbgMenuFightEditAiMoveChoice();
}

int dbgMenuFightFightTrainerAiAddsubWazaDefpokemon(void)
{
    return dbgMenuFightEditAiTargetChoice();
}

int dbgMenuFightFightTrainerAiAddsubWaza(void)
{
    return 1;
}

int dbgMenuFightFightTrainerAiAddsubIrekaeDasu(void)
{
    return dbgMenuFightEditAiSwitchIn();
}

int dbgMenuFightFightTrainerAiAddsubIrekaeModosu(void)
{
    return dbgMenuFightEditAiSwitchOut();
}

int dbgMenuFightFightTrainerAiAddsubIrekae(void)
{
    return 1;
}

static inline int selectFightAiValue(void)
{
    int selection;

    if (menuPokemonSelect(dbgFightAiValueId, &selection, _dbgMenuFightGetFightTrainerAiAddsubValueDataIdSub) == 0) {
        return POKEMON_SELECTION_CANCELLED;
    }
    if (selection > *trainerAiValueCount) {
        selection = *trainerAiValueCount - 1;
    }
    menuPokemonSelectClose();
    return selection;
}

int dbgMenuFightFightTrainerAiAddsubEditValue(void)
{
    while (1) {
        int value = selectFightAiValue();

        if (value < 0) {
            return 1;
        }
        dbgFightAiValueId = value;
        dbgMenuFightEditDiskValue(value, BATTLE_DISK_VALUE_AI_ADD_SUB_VALUE, 0, TRAINER_AI_ADDSUB_LIMIT,
            -TRAINER_AI_ADDSUB_LIMIT);
    }
}

int dbgMenuFightSelectTrainer1(void)
{
    if (dbgTriggerIsEnabled() == 0) {
        return -1;
    }
    dbgFightTrainer = battleDiskSideGetTrainer(dbgFightTrainerList, BATTLE_SIDE_TRAINER_2);
    if (dbgFightTrainer == 0) {
        return -1;
    }
    return 1;
}

int dbgMenuFightSelectTrainer0(void)
{
    if (dbgTriggerIsEnabled() == 0) {
        return -1;
    }
    dbgFightTrainer = battleDiskSideGetTrainer(dbgFightTrainerList, BATTLE_SIDE_TRAINER_1);
    if (dbgFightTrainer == 0) {
        return -1;
    }
    return 1;
}

int dbgMenuFightSelectEnemySide(void)
{
    if (dbgTriggerIsEnabled() == 0) {
        return -1;
    }
    dbgFightTrainerList = battleResolve(BATTLE_LOOKUP_ENEMY_SIDE, 0);
    if (dbgFightTrainerList == 0) {
        return -1;
    }
    return 1;
}

int dbgMenuFightSelectPlayerSide(void)
{
    if (dbgTriggerIsEnabled() == 0) {
        return -1;
    }
    dbgFightTrainerList = battleResolve(BATTLE_LOOKUP_PLAYER_SIDE, 0);
    if (dbgFightTrainerList == 0) {
        return -1;
    }
    return 1;
}

int dbgMenuFightWeatherMenuEnabled(void)
{
    if (dbgTriggerIsEnabled() == 0) {
        return -1;
    }
    return 1;
}

int dbgMenuFightMoveEdit(void)
{
    if (dbgTriggerIsEnabled() == 0) {
        return -1;
    }
    while (1) {
        int value = selectFightOption(dbgFightMoveId, dbgMenuFightGetMoveName, FIGHT_MOVE_SELECTION_COUNT);
        if (value < 0) {
            return 1;
        }
        dbgFightMoveId = value;
        dbgMenuFightEditMove(value);
    }
}
