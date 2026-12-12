#include "GSAPI/GSthread/GSthread.h"
#include "app/battle/battleAi.h"
#include "app/battle/battleData.h"
#include "app/battle/battleDisplay.h"
#include "app/battle/battleInfo.h"
#include "app/battle/battleMove.h"
#include "app/floor/floorCamera.h"
#include "app/floor/floorStack.h"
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
#include <dolphin/pad.h>

extern u16 dbgFightDialogueTrainerId;
extern u16 dbgFightAiValueId;
extern BattleTrainerList *dbgFightTrainerList;
extern BattleDiskFieldData *dbgFightTrainer;
extern BattleDiskPokemon *dbgFightPartyPokemon;
extern u8 dbgFightWaitStepFlag;
extern u8 dbgFightTrainerAiLastValueReviseFlag;
extern u8 dbgFightSoubikoukaItemFlag;
extern u16 dbgFightYubiwohuruWazaDataId;
extern u8 dbgFightPokeStMenuOpenFlag;
extern u8 dbgFightPokeStMenuOpenFlagSub;
extern u8 dbgFightSoubikoukaEffectFlag;

char *_dbgMenuFightGetWazaDataIdSub(u32 index);
char *dbgMenuFightGetTypeName(u32 index);
char *_dbgMenuFightGetFightDeckDataIdSub(u32 index);

static const u16 CAMERA_INFO_X = 20;
static const u16 CAMERA_INFO_Y = 260;
static const u32 FIGHT_PAD_PORT = 1;
static const int TRAINER_AI_ADDSUB_LIMIT = 200;

static const int FIGHT_MOVE_SELECTION_COUNT = MOVE_ID_PSYCHO_BOOST + 1;
static const u32 FIGHT_BATTLE_THREAD_STACK_SIZE = 16384;

static const u8 FIGHT_WAIT_RATE_INDEX_MIN = 1;
static const u8 FIGHT_WAIT_RATE_INDEX_MAX = 9;
static const u16 FIGHT_RATE_INPUT_X = 50;
static const u16 FIGHT_RATE_INPUT_Y = 50;
static const s16 FIGHT_SELECT_KEEP_POSITION = -1;

static const int POKEMON_SELECTION_CANCELLED = -1;

u8 dbgFightRateIndex = 5;
u16 dbgFightMoveId = 1;
u16 dbgFightDeckDataId = 1;
u8 dbgFightYubiwohuruWazaFlag = 1;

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

static inline int selectFightTableEntry(u16 initial, char *(*getName)(u32 index), u32 *const *selectionCount)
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

static inline int selectFightOption(u16 initial, char *(*getName)(u32 index), u32 selectionCount)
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

int dbgMenuFightEditBattleOptions(void)
{
    int savedHiddenFlag;
    u8 savedPokeStFlagSub;
    u8 savedSoubikoukaEffectFlag;
    u8 savedSoubikoukaItemFlag;
    u16 savedYubiwohuruWazaId;
    u8 savedYubiwohuruFlag;
    u8 savedRateIndex;
    u8 savedPokeStFlag;
    u8 savedStepFlag;
    u8 savedReviseFlag;

    savedRateIndex = dbgFightRateIndex;
    savedReviseFlag = dbgFightTrainerAiLastValueReviseFlag;
    savedStepFlag = dbgFightWaitStepFlag;
    savedPokeStFlag = dbgFightPokeStMenuOpenFlag;
    savedPokeStFlagSub = dbgFightPokeStMenuOpenFlagSub;
    savedHiddenFlag = battleHiddenFlagGet();
    savedSoubikoukaEffectFlag = dbgFightSoubikoukaEffectFlag;
    savedSoubikoukaItemFlag = dbgFightSoubikoukaItemFlag;
    savedYubiwohuruWazaId = dbgFightYubiwohuruWazaDataId;
    savedYubiwohuruFlag = dbgFightYubiwohuruWazaFlag;

    while (1) {
        int selection = menuWindowOpenEx(MENU_WINDOW_DEBUG_FIGHT_OPTIONS, MENU_WINDOW_NONE, 0, 0, 1, 0, 0);

        if (selection == MENU_WINDOW_SELECTION_CANCEL) {
            menuWindowClose(MENU_WINDOW_DEBUG_FIGHT_OPTIONS, MENU_WINDOW_CLOSE_ALL, MENU_WINDOW_WAIT_FOR_CLOSE);
            if (savedRateIndex < FIGHT_WAIT_RATE_INDEX_MIN) {
                savedRateIndex = FIGHT_WAIT_RATE_INDEX_MIN;
            }
            if (savedRateIndex > FIGHT_WAIT_RATE_INDEX_MAX) {
                savedRateIndex = FIGHT_WAIT_RATE_INDEX_MAX;
            }
            dbgFightRateIndex = savedRateIndex;
            dbgFightTrainerAiLastValueReviseFlag = savedReviseFlag;
            dbgFightWaitStepFlag = savedStepFlag;
            dbgFightPokeStMenuOpenFlag = savedPokeStFlag;
            dbgFightPokeStMenuOpenFlagSub = savedPokeStFlagSub;
            battleHiddenFlagSet(savedHiddenFlag);
            dbgFightSoubikoukaEffectFlag = savedSoubikoukaEffectFlag;
            dbgFightSoubikoukaItemFlag = savedSoubikoukaItemFlag;
            dbgFightYubiwohuruWazaDataId = savedYubiwohuruWazaId;
            dbgFightYubiwohuruWazaFlag = savedYubiwohuruFlag;
            return -1;
        }
        if (selection == MENU_WINDOW_SELECTION_CLOSE) {
            if (menuWindowOpen(MENU_WINDOW_YES_NO, 1) != MENU_YES_NO_YES) {
                menuWindowClose(MENU_WINDOW_YES_NO, MENU_WINDOW_CLOSE_ALL, MENU_WINDOW_WAIT_FOR_CLOSE);
                continue;
            }
            menuWindowClose(MENU_WINDOW_YES_NO, MENU_WINDOW_CLOSE_ALL, MENU_WINDOW_WAIT_FOR_CLOSE);
            break;
        }
        if (selection == SCREEN_ELEMENT_BATTLE_OPTIONS_ADDITIONAL_EFFECT_99_PERCENT) {
            s8 result = menuWindowOpenSelect(MENU_SELECT_DEFAULT_YES_NO, FIGHT_SELECT_KEEP_POSITION,
                                            FIGHT_SELECT_KEEP_POSITION, dbgFightTrainerAiLastValueReviseFlag == 0);
            if (result == MENU_YES_NO_YES) {
                dbgFightTrainerAiLastValueReviseFlag = 1;
            } else if (result == MENU_YES_NO_NO) {
                dbgFightTrainerAiLastValueReviseFlag = 0;
            }
        } else if (selection == SCREEN_ELEMENT_BATTLE_OPTIONS_MESSAGE_WAIT_SPEED) {
            int value;

            if (menuInputNumberEx(dbgFightRateIndex, &value, MENU_NUMBER_UNSIGNED_DECIMAL,
                                  FIGHT_RATE_INPUT_X, FIGHT_RATE_INPUT_Y, MENU_INPUT_NUMBER_LEAVE_OPEN) == 0) {
                menuPokemonSelectClose();
            } else {
                u8 newRate = value;

                if (newRate < FIGHT_WAIT_RATE_INDEX_MIN) {
                    newRate = FIGHT_WAIT_RATE_INDEX_MIN;
                }
                if (newRate > FIGHT_WAIT_RATE_INDEX_MAX) {
                    newRate = FIGHT_WAIT_RATE_INDEX_MAX;
                }
                dbgFightRateIndex = newRate;
                menuPokemonSelectClose();
            }
        } else if (selection == SCREEN_ELEMENT_BATTLE_OPTIONS_WAIT_FOR_KEY) {
            s8 result = menuWindowOpenSelect(MENU_SELECT_DEFAULT_YES_NO, FIGHT_SELECT_KEEP_POSITION,
                                            FIGHT_SELECT_KEEP_POSITION, dbgFightWaitStepFlag == 0);
            if (result == MENU_YES_NO_YES) {
                dbgFightWaitStepFlag = 1;
            } else if (result == MENU_YES_NO_NO) {
                dbgFightWaitStepFlag = 0;
            }
        } else if (selection == SCREEN_ELEMENT_BATTLE_OPTIONS_EFFECTS) {
            u8 hiddenFlag = battleHiddenFlagGet();
            s8 result = menuWindowOpenSelect(MENU_SELECT_DEFAULT_YES_NO, FIGHT_SELECT_KEEP_POSITION,
                                            FIGHT_SELECT_KEEP_POSITION, hiddenFlag == 0);
            if (result == MENU_YES_NO_YES) {
                battleHiddenFlagSet(1);
            } else if (result == MENU_YES_NO_NO) {
                battleHiddenFlagSet(0);
            }
        } else if (selection == SCREEN_ELEMENT_BATTLE_OPTIONS_CONTROL_ALL_TRAINERS) {
            s8 result = menuWindowOpenSelect(MENU_SELECT_DEFAULT_YES_NO, FIGHT_SELECT_KEEP_POSITION,
                                            FIGHT_SELECT_KEEP_POSITION, dbgFightPokeStMenuOpenFlag == 0);
            if (result == MENU_YES_NO_YES) {
                dbgFightPokeStMenuOpenFlag = 1;
            } else if (result == MENU_YES_NO_NO) {
                dbgFightPokeStMenuOpenFlag = 0;
            }
        } else if (selection == SCREEN_ELEMENT_BATTLE_OPTIONS_DEBUG_MENU) {
            s8 result = menuWindowOpenSelect(MENU_SELECT_DEFAULT_YES_NO, FIGHT_SELECT_KEEP_POSITION,
                                            FIGHT_SELECT_KEEP_POSITION, dbgFightPokeStMenuOpenFlagSub == 0);
            if (result == MENU_YES_NO_YES) {
                dbgFightPokeStMenuOpenFlagSub = 1;
            } else if (result == MENU_YES_NO_NO) {
                dbgFightPokeStMenuOpenFlagSub = 0;
            }
        } else if (selection == SCREEN_ELEMENT_BATTLE_OPTIONS_SHOW_AI_FLOW) {
            s8 result = menuWindowOpenSelect(MENU_SELECT_DEFAULT_YES_NO, FIGHT_SELECT_KEEP_POSITION,
                                            FIGHT_SELECT_KEEP_POSITION, dbgFightSoubikoukaEffectFlag == 0);
            if (result == MENU_YES_NO_YES) {
                dbgFightSoubikoukaEffectFlag = 1;
            } else if (result == MENU_YES_NO_NO) {
                dbgFightSoubikoukaEffectFlag = 0;
            }
        } else if (selection == SCREEN_ELEMENT_BATTLE_OPTIONS_HELD_ITEM_EFFECT_99_PERCENT) {
            s8 result = menuWindowOpenSelect(MENU_SELECT_DEFAULT_YES_NO, FIGHT_SELECT_KEEP_POSITION,
                                            FIGHT_SELECT_KEEP_POSITION, dbgFightSoubikoukaItemFlag == 0);
            if (result == MENU_YES_NO_YES) {
                dbgFightSoubikoukaItemFlag = 1;
            } else if (result == MENU_YES_NO_NO) {
                dbgFightSoubikoukaItemFlag = 0;
            }
        } else if (selection == SCREEN_ELEMENT_BATTLE_OPTIONS_METRONOME_MOVE) {
            if (dbgTriggerIsEnabled() != 0) {
                int wazaId = dbgFightYubiwohuruWazaDataId;

                while (1) {
                    wazaId = selectFightOption(wazaId, dbgMenuFightGetMoveName, FIGHT_MOVE_SELECTION_COUNT);
                    if (wazaId < 0) {
                        break;
                    }
                    if (wazaIsSelectable((u16)wazaId) != 1) {
                        continue;
                    }
                    dbgFightYubiwohuruWazaDataId = wazaId;
                    break;
                }
            }
        } else if (selection == SCREEN_ELEMENT_BATTLE_OPTIONS_AI_VARIANCE) {
            s8 result = menuWindowOpenSelect(MENU_SELECT_DEFAULT_YES_NO, FIGHT_SELECT_KEEP_POSITION,
                                            FIGHT_SELECT_KEEP_POSITION, dbgFightYubiwohuruWazaFlag == 0);
            if (result == MENU_YES_NO_YES) {
                dbgFightYubiwohuruWazaFlag = 1;
            } else if (result == MENU_YES_NO_NO) {
                dbgFightYubiwohuruWazaFlag = 0;
            }
        }
    }
    menuWindowClose(MENU_WINDOW_DEBUG_FIGHT_OPTIONS, MENU_WINDOW_CLOSE_ALL, MENU_WINDOW_WAIT_FOR_CLOSE);
    return 1;
}

int dbgMenuFightBattleOptionsEnabled(void)
{
    if (dbgTriggerIsEnabled() == 0) {
        return -1;
    }
    return 1;
}

int dbgMenuFightStartBattleEnabled(void)
{
    if (dbgTriggerIsEnabled() == 0) {
        return -1;
    }
    return 1;
}

int dbgMenuFightSelectDeckStartBattle(void)
{
    while (1) {
        int result = selectFightTableEntry(dbgFightDeckDataId, _dbgMenuFightGetFightDeckDataIdSub,
                                           &battleInfoCount);

        if (result < 0) {
            break;
        }
        dbgFightDeckDataId = result;
        if (dbgFightDeckDataId == 0) {
            continue;
        }
        if (dbgMenuFightEditBattleSetup(dbgFightDeckDataId) < 0) {
            continue;
        }
        if (dbgTriggerIsEnabled() != 0) {
            break;
        }
        {
            u16 deckDataId = dbgFightDeckDataId;
            GSthread *thread = GSthreadCreate(1, floorStackGetThreadGroupID(), FIGHT_BATTLE_THREAD_STACK_SIZE, 1, 1,
                                              (GSthreadEntry)battleStartWithInfoId);

            if (thread != 0) {
                GSthreadSetArgs(thread, 1, deckDataId);
            }
        }
        return 0;
    }

    return -1;
}

int dbgMenuFightMain(void)
{
    return 1;
}

u16 dbgMenuFightSetYubiwohuruWazaDataId(void)
{
    return dbgFightYubiwohuruWazaDataId;
}

u8 dbgMenuFightSetSoubikoukaFlag(void)
{
    return dbgFightSoubikoukaItemFlag;
}

u8 dbgMenuFightGetYubiwohuruWazaDataId(void)
{
    return dbgFightYubiwohuruWazaFlag;
}

u8 dbgMenuFightGetSoubikoukaFlag(void)
{
    return dbgFightSoubikoukaEffectFlag;
}

u8 dbgMenuFightSetFightPokeStMenuOpenFlag(void)
{
    return dbgFightPokeStMenuOpenFlagSub;
}

u8 dbgMenuFightGetFightPokeStMenuOpenFlag(void)
{
    return dbgFightPokeStMenuOpenFlag;
}

u8 dbgMenuFightSetFightTrainerAiLastValueReviseFlag(void)
{
    return dbgFightTrainerAiLastValueReviseFlag;
}

int dbgMenuFightAdjustWaitFrames(int frames)
{
    u8 rateIndex = dbgFightRateIndex;
    u8 rates[] = {0, 10, 25, 50, 75, 100, 125, 150, 175, 200};
    int result = frames;

    if (menuMessageWindowIsOpen() == 1) {
        result = (u32)(frames * rates[rateIndex]) / 100;
        if (dbgFightWaitStepFlag == 1) {
            result = 0;
            while (1) {
                if ((padGetButtons(FIGHT_PAD_PORT) & padGetButtonChanges(FIGHT_PAD_PORT)) & PAD_BUTTON_A) {
                    break;
                }
                waitFrame();
            }
        }
    }
    return result;
}

char *_dbgMenuFightGetFightTrainerAiAddsubValueDataIdSub(u32 index)
{
    u32 actionNameId;
    u32 stageNameId;
    u32 conditionId;
    u32 value;

    if (index >= *trainerAiValueCount) {
        actionNameId = MESSAGE_ID_FULLWIDTH_HYPHEN;
        stageNameId = MESSAGE_ID_FULLWIDTH_HYPHEN;
        conditionId = MESSAGE_ID_FULLWIDTH_HYPHEN;
        value = 0;
    } else {
        actionNameId = battleDiskGetValue(0, index, BATTLE_DISK_VALUE_AI_ADD_SUB_ACTION_MESSAGE_ID, 0);
        stageNameId = battleDiskGetValue(0, index, BATTLE_DISK_VALUE_AI_ADD_SUB_STAGE_MESSAGE_ID, 0);
        conditionId = battleDiskGetValue(0, index, BATTLE_DISK_VALUE_AI_ADD_SUB_CONDITION_MESSAGE_ID, 0);
        value = battleDiskGetValue(0, index, BATTLE_DISK_VALUE_AI_ADD_SUB_VALUE, 0);
    }
    if (conditionId == 0) {
        conditionId = MESSAGE_ID_FULLWIDTH_HYPHEN;
    }
    if (actionNameId == 0) {
        actionNameId = MESSAGE_ID_FULLWIDTH_HYPHEN;
    }
    if (stageNameId == 0) {
        stageNameId = MESSAGE_ID_FULLWIDTH_HYPHEN;
    }
    setMessageVariable(MESSAGE_VARIABLE_UNK_13, (u32)getMessageString(actionNameId));
    setMessageVariable(MESSAGE_VARIABLE_UNK_14, (u32)getMessageString(stageNameId));
    setMessageVariable(MESSAGE_VARIABLE_UNK_77, (u32)getMessageString(conditionId));
    setMessageVariable(MESSAGE_VARIABLE_UNK_47, value);
    return getMessageString(MESSAGE_ID_BATTLE_AI_ADDSUB_VALUE_TEMPLATE);
}

char *dbgMenuFightGetPokemonName(u32 index)
{
    if (index == 0) {
        return getMessageString(MESSAGE_ID_FULLWIDTH_HYPHEN);
    }
    if (index >= *pokemonSelectionCountPtr) {
        return getMessageString(MESSAGE_ID_FULLWIDTH_HYPHEN);
    }
    return getMessageString(battleDiskGetValue(0, index, BATTLE_DISK_VALUE_POKEMON_SELECTION_NAME_MESSAGE_ID, 0));
}

char *dbgMenuFightGetMoveName(u32 index)
{
    if (index == 0) {
        return getMessageString(MESSAGE_ID_FULLWIDTH_HYPHEN);
    }
    if (index >= FIGHT_MOVE_SELECTION_COUNT) {
        return getMessageString(MESSAGE_ID_FULLWIDTH_HYPHEN);
    }
    return getMessageString(moveGetAttribute(0, index, MOVE_ATTRIBUTE_NAME_MESSAGE, 0));
}

int dbgMenuFightGetWazaDataId(u8 index)
{
    int selection;

    if (menuPokemonSelect(index, &selection, _dbgMenuFightGetWazaDataIdSub) == 0) {
        return -1;
    }
    if ((u32)selection > MOVE_CATEGORY_NON_BATTLE) {
        selection = MOVE_CATEGORY_NON_BATTLE;
    }
    menuPokemonSelectClose();
    return selection;
}

char *_dbgMenuFightGetWazaDataIdSub(u32 index)
{
    if (index == MOVE_CATEGORY_NONE) {
        return getMessageString(MESSAGE_ID_FULLWIDTH_HYPHEN);
    }
    if (index > MOVE_CATEGORY_NON_BATTLE) {
        return getMessageString(MESSAGE_ID_FULLWIDTH_HYPHEN);
    }
    return getMessageString(wazaDataGetNameId((u8)index));
}

int dbgMenuFightSelectType(u16 typeId)
{
    int selection;

    if (menuPokemonSelect(typeId, &selection, dbgMenuFightGetTypeName) == 0) {
        return -1;
    }
    if (selection >= gTypeInfo.count) {
        selection = gTypeInfo.count - 1;
    }
    menuPokemonSelectClose();
    return selection;
}

char *dbgMenuFightGetTypeName(u32 index)
{
    if (index == TYPE_UNKNOWN) {
        return getMessageString(MESSAGE_ID_FULLWIDTH_HYPHEN);
    }
    if (index >= gTypeInfo.count) {
        return getMessageString(MESSAGE_ID_FULLWIDTH_HYPHEN);
    }
    return getMessageString(typeGetNameId(index));
}

char *dbgMenuFightGetControllerName(u32 selection)
{
    int index = (int)selection;
    u32 messageId;

    if (index >= BATTLE_CONTROLLER_COUNT) {
        messageId = MESSAGE_ID_FULLWIDTH_HYPHEN;
    } else {
        u32 optionId;

        if (index == BATTLE_CONTROLLER_NONE) {
            optionId = MESSAGE_ID_BATTLE_CONTROLLER_NONE;
        } else if (index == BATTLE_CONTROLLER_PAD_1) {
            optionId = MESSAGE_ID_BATTLE_CONTROLLER_1;
        } else if (index == BATTLE_CONTROLLER_PAD_2) {
            optionId = MESSAGE_ID_BATTLE_CONTROLLER_2;
        } else if (index == BATTLE_CONTROLLER_PAD_3) {
            optionId = MESSAGE_ID_BATTLE_CONTROLLER_3;
        } else if (index == BATTLE_CONTROLLER_PAD_4) {
            optionId = MESSAGE_ID_BATTLE_CONTROLLER_4;
        } else {
            optionId = MESSAGE_ID_BATTLE_CONTROLLER_NONE;
        }
        messageId = optionId;
    }
    if (messageId == 0) {
        messageId = MESSAGE_ID_FULLWIDTH_HYPHEN;
    }
    return getMessageString(messageId);
}

char *dbgMenuFightGetTrainerDeckName(u32 index)
{
    u32 messageId;

    if (index >= *battleTrainerDeckCount) {
        messageId = MESSAGE_ID_FULLWIDTH_HYPHEN;
    } else {
        messageId = battleDiskGetValue(0, index, BATTLE_DISK_VALUE_MSGCTRL_MESSAGE_ID, 0);
    }
    if (messageId == 0) {
        messageId = MESSAGE_ID_FULLWIDTH_HYPHEN;
    }
    return getMessageString(messageId);
}

char *dbgMenuFightGetBattleStyleName(u32 index)
{
    u32 messageId;

    if (index >= *battleStyleCount) {
        messageId = MESSAGE_ID_FULLWIDTH_HYPHEN;
    } else {
        const BattleStyleEntry *style = battleStyleGetEntry(index);
        messageId = battleStyleGetNameId(style);
    }
    if (messageId == 0) {
        messageId = MESSAGE_ID_FULLWIDTH_HYPHEN;
    }
    return getMessageString(messageId);
}

char *dbgMenuFightGetBattleTypeName(u32 index)
{
    u32 messageId;

    if (index >= *battleTypeCount) {
        messageId = MESSAGE_ID_FULLWIDTH_HYPHEN;
    } else {
        const BattleTypeEntry *type = battleTypeGetEntry(index);
        messageId = battleTypeGetNameId(type);
    }
    if (messageId == 0) {
        messageId = MESSAGE_ID_FULLWIDTH_HYPHEN;
    }
    return getMessageString(messageId);
}

char *dbgMenuFightGetBattleFieldName(u32 index)
{
    u32 messageId;

    if (index >= *battleFieldCount) {
        messageId = MESSAGE_ID_FULLWIDTH_HYPHEN;
    } else {
        messageId = battleDataGetValue(0, index, BATTLE_DATA_VALUE_FIELD_NAME_MESSAGE_ID, 0);
    }
    if (messageId == 0) {
        messageId = MESSAGE_ID_FULLWIDTH_HYPHEN;
    }
    return getMessageString(messageId);
}

char *_dbgMenuFightGetFightDeckDataIdSub(u32 index)
{
    u32 messageId;

    if (index == 0) {
        messageId = MESSAGE_ID_FULLWIDTH_HYPHEN;
    } else if (index >= *battleInfoCount) {
        messageId = MESSAGE_ID_FULLWIDTH_HYPHEN;
    } else {
        const BattleInfo *battleInfo = battleInfoGet(index);
        messageId = battleDataGetNameId(battleInfo);
    }
    if (messageId == 0) {
        messageId = MESSAGE_ID_FULLWIDTH_HYPHEN;
    }
    return getMessageString(messageId);
}
