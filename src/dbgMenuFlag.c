#include "GSAPI/GSprim/text.h"
#include "app/menu/debugMenu.h"
#include "app/menu/menuPokemon.h"
#include "app/menu/menuWindow.h"
#include "app/menu/menuWindowManager.h"
#include "app/battle/battleMove.h"
#include "app/item/itemData.h"
#include "app/pad/padInput.h"
#include "app/message/message.h"
#include "app/pokemon/battleDisk.h"
#include "app/pokemon/pokemon.h"
#include "app/pokemon/pokemonStats.h"
#include "app/pokemon/trainer.h"
#include "app/pokemon/trainerPokemon.h"
#include "pokemon/battlePokemon.h"
#include "pokemon/species.h"
#include "gamedata/gsFlag.h"
#include <libc/stdio.h>

typedef struct DbgFlagListState {
    s16 top;
    s16 cursor;
} DbgFlagListState;

enum FlagListLayout {
    FLAG_LIST_LEFT = 30,
    FLAG_LIST_TOP = 40,
    FLAG_LIST_ROW_HEIGHT = 13,
    FLAG_LIST_WIDTH = 480,
    FLAG_LIST_FRAME_PADDING = 25,
    FLAG_LIST_ARROW_GAP = 7,
    FLAG_LIST_ARROW_HEIGHT = 10,
    FLAG_LIST_ARROW_HALF_WIDTH = 10,
};

char dbgFlagListText[128];
DbgFlagListState dbgFlagListState = { 0, 0 };

static inline u16 getFlagEntryId(int index)
{
    s16 node;
    int i;

    if (index < 0)
        return 0;
    if ((u32)index >= flagListInfo->entryCount)
        return 0;
    node = flagListInfo->firstEntry;
    if (index != 0) {
        for (i = 0; i < index - 1; i++)
            node = flagEntries[node].next;
        node = flagEntries[node].next;
    }
    return node;
}

void dbgMenuFlagDrawList(MenuWindow *window)
{
    static const char valueFormat[8] = "%d";
    const u32 selectedColor = TEXT_RGBA(255, 0, 0, 255);
    const u32 normalColor = TEXT_RGBA(255, 255, 255, 255);
    int listWidth;
    int *listWidthPtr = &listWidth;
    int entryCount;
    int listHeight;
    int halfListWidth;
    int row;
    u8 maxRows;
    int rows;
    int y;

    y = FLAG_LIST_TOP;
    maxRows = menuWindowGetVisibleRows(window->id);
    *listWidthPtr = 0;
    entryCount = flagListInfo->entryCount;
    *listWidthPtr = FLAG_LIST_WIDTH;
    rows = entryCount;
    if (rows > maxRows)
        rows = maxRows;
    listHeight = rows * FLAG_LIST_ROW_HEIGHT;
    menuDrawListFrame(FLAG_LIST_LEFT, FLAG_LIST_TOP, *listWidthPtr + FLAG_LIST_FRAME_PADDING, listHeight);
    if (dbgFlagListState.top > 0) {
        halfListWidth = *listWidthPtr / 2;
        menuDrawWhiteTriangle(halfListWidth + (FLAG_LIST_LEFT - FLAG_LIST_ARROW_HALF_WIDTH), FLAG_LIST_TOP - FLAG_LIST_ARROW_GAP,
                              halfListWidth + (FLAG_LIST_LEFT + FLAG_LIST_ARROW_HALF_WIDTH), FLAG_LIST_TOP - FLAG_LIST_ARROW_GAP,
                              halfListWidth + FLAG_LIST_LEFT, FLAG_LIST_TOP - FLAG_LIST_ARROW_GAP - FLAG_LIST_ARROW_HEIGHT);
    }
    if (flagListInfo->entryCount - dbgFlagListState.top > maxRows) {
        halfListWidth = *listWidthPtr / 2;
        menuDrawWhiteTriangle(halfListWidth + (FLAG_LIST_LEFT - FLAG_LIST_ARROW_HALF_WIDTH), listHeight + (FLAG_LIST_TOP + FLAG_LIST_ARROW_GAP),
                              halfListWidth + (FLAG_LIST_LEFT + FLAG_LIST_ARROW_HALF_WIDTH), listHeight + (FLAG_LIST_TOP + FLAG_LIST_ARROW_GAP),
                              halfListWidth + FLAG_LIST_LEFT, listHeight + (FLAG_LIST_TOP + FLAG_LIST_ARROW_GAP + FLAG_LIST_ARROW_HEIGHT));
    }
    for (row = 0; row < rows; row++) {
        u32 color;

        if (dbgFlagListState.cursor == row)
            color = selectedColor;
        else
            color = normalColor;
        sprintf(dbgFlagListText, "[%4d]FLAG_%4d", row + dbgFlagListState.top,
            getFlagEntryId(row + dbgFlagListState.top));
        printText(FLAG_LIST_LEFT, y, color, dbgFlagListText);
        printText(*listWidthPtr + FLAG_LIST_LEFT, y, color, valueFormat, GSflagGet(getFlagEntryId(row + dbgFlagListState.top)));
        y += FLAG_LIST_ROW_HEIGHT;
    }
}

void dbgMenuFlagInput(MenuWindow *window)
{
    u16 held;
    u16 buttons;
    s16 entryCount;
    int maxCursor;
    DbgFlagListState state;

    held = dbgMenuGetInput()->held;
    buttons = dbgMenuGetInput()->buttons;
    entryCount = flagListInfo->entryCount;
    maxCursor = menuWindowGetVisibleRows(window->id);
    if (entryCount < (s16)maxCursor)
        maxCursor = entryCount;
    state = dbgFlagListState;
    if (held & DBG_MENU_BUTTON_UP)
        state.cursor--;
    else if (held & DBG_MENU_BUTTON_DOWN)
        state.cursor++;
    if (held & DBG_MENU_BUTTON_LEFT)
        state.cursor = (s16)(state.cursor - (menuWindowGetVisibleRows(window->id) - 1));
    else if (held & DBG_MENU_BUTTON_RIGHT) {
        u16 rows;

        rows = menuWindowGetVisibleRows(window->id);
        state.cursor += rows - 1;
    }
    if (state.cursor < 0) {
        state.top += state.cursor;
        state.cursor = 0;
        if (state.top < 0) {
            state.cursor = (s16)((s16)maxCursor - 1);
            state.top = entryCount - (s16)maxCursor;
        }
    } else if (state.cursor >= (s16)maxCursor) {
        int limit;

        limit = (s16)maxCursor - 1;
        state.top = (s16)(state.top + (state.cursor - limit));
        state.cursor = limit;
        if (state.top + state.cursor >= entryCount) {
            state.top = 0;
            state.cursor = 0;
        }
    }
    if (buttons & DBG_MENU_BUTTON_Y)
        GSflagOn(getFlagEntryId(state.top + state.cursor));
    else if (buttons & DBG_MENU_BUTTON_X)
        GSflagOff(getFlagEntryId(state.top + state.cursor));
    dbgFlagListState = state;
    window->fixedSelection = getFlagEntryId(state.top + state.cursor);
}

static inline s32 searchFlagEntry(int top, int row)
{
    FlagEntry *entry;
    FlagEntryInfo *infoTable;
    FlagEntry *entries;
    s32 node;
    int ordinal;
    int target;

    target = top + row;
    ordinal = 0;
    node = flagListInfo->firstEntry;
    entries = flagEntries;
    infoTable = flagEntryInfoTable;
    while (node != -1) {
        entry = &entries[node];
        if (entry->infoIndex != 0 && infoTable[entry->infoIndex].value != 0) {
            if (target == ordinal)
                return node;
            ordinal++;
        }
        node = entry->next;
    }
    return -1;
}

void dbgMenuFlagFilteredInput(MenuWindow *window)
{
    u16 held;
    s32 node;
    int count;
    int validCount;
    s8 maxRow;
    MenuCursor cursor;

    held = dbgMenuGetInput()->held;
    count = 0;
    node = flagListInfo->firstEntry;
    {
        FlagEntry *entries;
        FlagEntryInfo *infoTable;

        entries = flagEntries;
        infoTable = flagEntryInfoTable;
        while (node != -1) {
            FlagEntry *entry;

            entry = &entries[node];
            if (entry->infoIndex != 0 && infoTable[entry->infoIndex].value != 0)
                count++;
            node = entry->next;
        }
    }
    validCount = (s8)count;
    maxRow = menuWindowGetVisibleRows(window->id);
    if (validCount < maxRow)
        maxRow = validCount;
    cursor = window->cursor;
    if (held & DBG_MENU_BUTTON_UP)
        cursor.pos.row--;
    else if (held & DBG_MENU_BUTTON_DOWN)
        cursor.pos.row++;
    if (held & DBG_MENU_BUTTON_LEFT)
        cursor.pos.row = (s8)(cursor.pos.row - (maxRow - 1));
    else if (held & DBG_MENU_BUTTON_RIGHT)
        cursor.pos.row = (s8)(cursor.pos.row + (maxRow - 1));
    if (cursor.pos.row < 0) {
        cursor.pos.top += cursor.pos.row;
        cursor.pos.row = 0;
        if (cursor.pos.top < 0) {
            cursor.pos.row = (s8)(maxRow - 1);
            cursor.pos.top = (s8)(validCount - maxRow);
        }
    } else if (cursor.pos.row >= (s8)maxRow) {
        cursor.pos.top += cursor.pos.row - (maxRow - 1);
        cursor.pos.row = (s8)(maxRow - 1);
        if (cursor.pos.top + cursor.pos.row >= validCount) {
            cursor.pos.top = 0;
            cursor.pos.row = 0;
        }
    }
    window->cursor = cursor;
    window->fixedSelection = searchFlagEntry(cursor.pos.top, cursor.pos.row);
}

s32 dbgMenuFlagEditValue(void)
{
    s32 selection;
    u32 value;

    if ((padGetButtons(1) & PAD_INPUT_TRIGGER_R) != 0) {
        while (1) {
            selection = menuWindowOpen(MENU_WINDOW_DEBUG_FLAG_ID_INPUT, MENU_WINDOW_WAIT_FOR_SELECTION);
            if (selection >= 0) {
                if (menuInputNumber(GSflagGet(selection), &value) != 0)
                    GSflagSet(selection, value);
            } else {
                if (selection == MENU_WINDOW_SELECTION_CANCEL) {
                    menuWindowCloseSingle(MENU_WINDOW_DEBUG_FLAG_ID_INPUT);
                    return MENU_WINDOW_SELECTION_CANCEL;
                }
                break;
            }
        }
    } else {
        selection = menuWindowOpen(MENU_WINDOW_DEBUG_SCENARIO_SELECT, MENU_WINDOW_WAIT_FOR_SELECTION);
        menuWindowCloseSingle(MENU_WINDOW_DEBUG_SCENARIO_SELECT);
        if (selection >= 0) {
            GSflagApplyScenario(selection);
        } else if (selection == MENU_WINDOW_SELECTION_CANCEL) {
            return MENU_WINDOW_SELECTION_CANCEL;
        }
    }
    return 0;
}

enum PokemonParamStep {
    PARAM_STEP_FINE = 1,
    PARAM_STEP_MEDIUM = 10,
    PARAM_STEP_COARSE = 100,
};

static const s32 POKEMON_PARAM_LIMIT_DELTA = 65535;

void dbgMenuPokemonParamInput(MenuWindow *window)
{
    Pokemon *pokemon;
    s32 *deltaPointer;
    u16 held;
    u16 buttons;
    s32 delta;
    ScreenElementId elementId;

    pokemon = window->values[MENU_VALUE_SLOT_0].pointer;
    deltaPointer = window->values[MENU_VALUE_SLOT_1].pointer;
    if (window == NULL)
        return;
    held = dbgMenuGetInput()->held;
    buttons = dbgMenuGetInput()->buttons;
    if (held & DBG_MENU_BUTTON_B) {
        window->fixedSelection = MENU_WINDOW_SELECTION_CANCEL;
        window->changed = 1;
        return;
    }
    if (held & DBG_MENU_BUTTON_A) {
        window->fixedSelection = MENU_WINDOW_SELECTION_CLOSE;
        window->changed = 1;
        return;
    }
    if (pokemon == NULL) {
        window->fixedSelection = MENU_WINDOW_SELECTION_CANCEL;
        window->changed = 1;
        return;
    }
    delta = 0;
    if ((held & DBG_MENU_BUTTON_Y) && (buttons & DBG_MENU_BUTTON_L) && (buttons & DBG_MENU_BUTTON_R))
        delta = PARAM_STEP_COARSE;
    else if ((held & DBG_MENU_BUTTON_X) && (buttons & DBG_MENU_BUTTON_L) && (buttons & DBG_MENU_BUTTON_R))
        delta = -PARAM_STEP_COARSE;
    else if ((held & DBG_MENU_BUTTON_Y) && (buttons & DBG_MENU_BUTTON_L))
        delta = PARAM_STEP_MEDIUM;
    else if ((held & DBG_MENU_BUTTON_X) && (buttons & DBG_MENU_BUTTON_L))
        delta = -PARAM_STEP_MEDIUM;
    else if (held & DBG_MENU_BUTTON_Y)
        delta = PARAM_STEP_FINE;
    else if (held & DBG_MENU_BUTTON_X)
        delta = -PARAM_STEP_FINE;
    else if ((held & DBG_MENU_BUTTON_Z) && (buttons & DBG_MENU_BUTTON_L))
        delta = POKEMON_PARAM_LIMIT_DELTA;
    else if (held & DBG_MENU_BUTTON_Z)
        delta = -POKEMON_PARAM_LIMIT_DELTA;
    if (pokemonIsValid(pokemon) == 0) {
        window->cursor.pos.row = 0;
        elementId = SCREEN_ELEMENT_UNKNOWN_14;
    } else {
        getWindowData(window->id);
        elementId = menuWindowGetSelectedElementId(window->id);
    }
    if (delta != 0) {
        if (deltaPointer != NULL)
            *deltaPointer = delta;
        window->fixedSelection = elementId;
        window->changed = 1;
    }
}

static const int PARAM_WINDOW_VALUE_COUNT = 2;
static const u8 PARAM_DEFAULT_LEVEL = 1;
static const u32 PARAM_NO_MET_LOCATION = 0;
static const u16 PARAM_NO_BALL = 0;
static const u32 PARAM_NO_OT_ID = 0;

enum PokemonParamSelection {
    PARAM_SELECT_CONFIRM = -2,
    PARAM_SELECT_CANCEL = -1,
    PARAM_SELECT_SPECIES = 14,
    PARAM_SELECT_LEVEL = 16,
    PARAM_SELECT_EXPERIENCE = 18,
    PARAM_SELECT_CURRENT_HP = 20,
    PARAM_SELECT_MAX_HP = 30,
    PARAM_SELECT_STAT_ATTACK = 31,
    PARAM_SELECT_STAT_DEFENSE = 32,
    PARAM_SELECT_STAT_SPEED = 33,
    PARAM_SELECT_STAT_SP_ATTACK = 34,
    PARAM_SELECT_STAT_SP_DEFENSE = 35,
    PARAM_SELECT_IV_HP = 36,
    PARAM_SELECT_IV_ATTACK = 37,
    PARAM_SELECT_IV_DEFENSE = 38,
    PARAM_SELECT_IV_SPEED = 39,
    PARAM_SELECT_IV_SP_ATTACK = 40,
    PARAM_SELECT_IV_SP_DEFENSE = 41,
    PARAM_SELECT_EV_HP = 42,
    PARAM_SELECT_EV_ATTACK = 43,
    PARAM_SELECT_EV_DEFENSE = 44,
    PARAM_SELECT_EV_SPEED = 45,
    PARAM_SELECT_EV_SP_ATTACK = 46,
    PARAM_SELECT_EV_SP_DEFENSE = 47,
    PARAM_SELECT_MOVE_1 = 49,
    PARAM_SELECT_MOVE_2 = 50,
    PARAM_SELECT_MOVE_3 = 51,
    PARAM_SELECT_MOVE_4 = 52,
    PARAM_SELECT_MOVE_PP_1 = 53,
    PARAM_SELECT_MOVE_PP_2 = 54,
    PARAM_SELECT_MOVE_PP_3 = 55,
    PARAM_SELECT_MOVE_PP_4 = 56,
    PARAM_SELECT_MOVE_PP_UPS_1 = 57,
    PARAM_SELECT_MOVE_PP_UPS_2 = 58,
    PARAM_SELECT_MOVE_PP_UPS_3 = 59,
    PARAM_SELECT_MOVE_PP_UPS_4 = 60,
    PARAM_SELECT_ABILITY = 62,
    PARAM_SELECT_HELD_ITEM = 64,
    PARAM_SELECT_PERSONALITY = 66,
    PARAM_SELECT_GENDER = 67,
    PARAM_SELECT_NATURE = 68,
    PARAM_SELECT_SHININESS = 69,
    PARAM_SELECT_OT_ID = 71,
    PARAM_SELECT_FRIENDSHIP = 73,
    PARAM_SELECT_POKERUS = 75,
    PARAM_SELECT_STATUS = 77,
    PARAM_SELECT_STATUS_DURATION = 78,
    PARAM_SELECT_STATUS_TURNS_ELAPSED = 79,
    PARAM_SELECT_TEMPLATE_UNK28 = 1528,
    PARAM_SELECT_TEMPLATE_UNK29 = 1529,
    PARAM_SELECT_SHADOW_ID = 2683,
    PARAM_SELECT_HEART_GAUGE = 2685,
    PARAM_SELECT_SHADOW_EXPERIENCE = 2687,
    PARAM_SELECT_SHADOW_FRIENDSHIP_GAIN = 2689,
    PARAM_SELECT_HYPER_MODE = 2691
};

static const u16 PARAM_INPUT_X = 50;
static const u16 PARAM_INPUT_Y = 50;

static const int PARAM_MAX_EXPERIENCE = 2000000;
static const int PARAM_MAX_LEVEL = 100;
static const int PARAM_MAX_STAT = 999;
static const int PARAM_MAX_IV = 31;
static const int PARAM_MAX_EV = 255;
static const int PARAM_MAX_EV_TOTAL = 510;
static const int POKEMON_MAX_PP_UPS = 3;
static const int PARAM_MAX_HEART_GAUGE = 25500;
static const int PARAM_MAX_FRIENDSHIP = 255;
static const int PARAM_MAX_POKERUS = 255;
static const int PARAM_MAX_SHADOW_FRIENDSHIP_GAIN = 255;
static const int PARAM_MAX_STATUS_DURATION = 16;
static const int PARAM_MAX_TEMPLATE_UNK28 = 3;

int dbgMenuEditPokemon(Pokemon *pokemon, u8 updateTrainerData, u8 *appearanceChanged,
                     u8 *attributesChanged, u8 *abilityChanged, u8 *heldItemChanged)
{
    u16 trainerName[2] = { 0 };
    int selectValue;
    u16 ivFields[TRAINER_POKEMON_STAT_COUNT] = {
        BATTLE_POKEMON_VALUE_IV_HP,
        BATTLE_POKEMON_VALUE_IV_ATTACK,
        BATTLE_POKEMON_VALUE_IV_DEFENSE,
        BATTLE_POKEMON_VALUE_IV_SP_ATTACK,
        BATTLE_POKEMON_VALUE_IV_SP_DEFENSE,
        BATTLE_POKEMON_VALUE_IV_SPEED
    };
    u16 evFields[TRAINER_POKEMON_STAT_COUNT] = {
        BATTLE_POKEMON_VALUE_EV_HP,
        BATTLE_POKEMON_VALUE_EV_ATTACK,
        BATTLE_POKEMON_VALUE_EV_DEFENSE,
        BATTLE_POKEMON_VALUE_EV_SP_ATTACK,
        BATTLE_POKEMON_VALUE_EV_SP_DEFENSE,
        BATTLE_POKEMON_VALUE_EV_SPEED
    };
    Pokemon backup;
    s32 value;
    s32 delta;
    u16 templateIndex;
    u8 changed;
    enum PokemonParamSelection selection;
    StatusDescriptor status;
    s32 statusValue;
    u16 shadowId;
    u32 totalEv;

    if (appearanceChanged != NULL)
        *appearanceChanged = 0;
    if (attributesChanged != NULL)
        *attributesChanged = 0;
    if (abilityChanged != NULL)
        *abilityChanged = 0;
    if (heldItemChanged != NULL)
        *heldItemChanged = 0;
    backup = *pokemon;
    if (pokemonIsValid(pokemon) == 0) {
        pokemonGenerateWithLevel(pokemon, POKEMON_SPECIES_TREECKO, PARAM_DEFAULT_LEVEL,
            pokemonTrainerReferenceGetValue(NULL, POKEMON_TRAINER_REFERENCE_ADDRESS));
        pokemonSetOriginInfo(pokemon, PARAM_NO_MET_LOCATION, PARAM_DEFAULT_LEVEL, PARAM_NO_BALL,
                             POKEMON_GENDER_GENDERLESS, PARAM_NO_OT_ID, trainerName);
    }
    templateIndex = battlePokemonGetValue(pokemon, BATTLE_POKEMON_SPECIES_FROM_DATA, BATTLE_POKEMON_VALUE_TRAINER_TEMPLATE_INDEX, BATTLE_POKEMON_NO_INDEX);
    while (1) {
        dbgPokemonParamDelta = 0;
        selection = menuWindowOpenEx(MENU_WINDOW_DEBUG_POKEMON_PARAM, MENU_WINDOW_NONE, NULL, MENU_WINDOW_NO_FLAGS, MENU_WINDOW_WAIT_FOR_SELECTION,
                                  PARAM_WINDOW_VALUE_COUNT, pokemon, &dbgPokemonParamDelta);
        delta = dbgPokemonParamDelta;
        if (selection == PARAM_SELECT_CANCEL) {
            menuWindowClose(MENU_WINDOW_DEBUG_POKEMON_PARAM, MENU_WINDOW_CLOSE_ALL, MENU_WINDOW_WAIT_FOR_CLOSE);
            *pokemon = backup;
            return -1;
        }
        if (selection == PARAM_SELECT_CONFIRM) {
            if (menuWindowOpen(MENU_WINDOW_YES_NO, MENU_WINDOW_WAIT_FOR_SELECTION) == MENU_YES_NO_YES)
                break;
            menuWindowClose(MENU_WINDOW_YES_NO, MENU_WINDOW_CLOSE_ALL, MENU_WINDOW_WAIT_FOR_CLOSE);
            continue;
        }
        if (delta == 0)
            continue;
        changed = 0;
        switch (selection) {
        case PARAM_SELECT_SPECIES:
            value = battlePokemonGetValue(pokemon, BATTLE_POKEMON_SPECIES_FROM_DATA, BATTLE_POKEMON_VALUE_SPECIES, BATTLE_POKEMON_NO_INDEX);
            value = value + delta;
            if (value < 0)
                value = 0;
            if (value >= *speciesCountPtr)
                value = *speciesCountPtr - 1;
            battlePokemonSetValue(pokemon, BATTLE_POKEMON_SPECIES_FROM_DATA, BATTLE_POKEMON_VALUE_SPECIES, BATTLE_POKEMON_NO_INDEX, value);
            battlePokemonSetValue(pokemon, BATTLE_POKEMON_SPECIES_FROM_DATA, BATTLE_POKEMON_VALUE_NICKNAME, BATTLE_POKEMON_NO_INDEX,
                         (u32)getMessageString(battlePokemonGetValue(NULL, value, BATTLE_POKEMON_VALUE_SPECIES_NAME_MESSAGE_ID, BATTLE_POKEMON_NO_INDEX)));
            pokemonSetAbilitySlot(pokemon, POKEMON_ABILITY_SLOT_FIRST);
            changed = 1;
            if (appearanceChanged != NULL)
                *appearanceChanged = 1;
            if (attributesChanged != NULL)
                *attributesChanged = 1;
            break;
        case PARAM_SELECT_LEVEL:
            value = battlePokemonGetValue(pokemon, BATTLE_POKEMON_SPECIES_FROM_DATA, BATTLE_POKEMON_VALUE_LEVEL, BATTLE_POKEMON_NO_INDEX);
            value = value + delta;
            if (value <= 0)
                value = 1;
            if (value > PARAM_MAX_LEVEL)
                value = PARAM_MAX_LEVEL;
            battlePokemonSetValue(pokemon, BATTLE_POKEMON_SPECIES_FROM_DATA, BATTLE_POKEMON_VALUE_LEVEL, BATTLE_POKEMON_NO_INDEX, value);
            changed = 1;
            if (attributesChanged != NULL)
                *attributesChanged = 1;
            break;
        case PARAM_SELECT_EXPERIENCE:
            value = battlePokemonGetValue(pokemon, BATTLE_POKEMON_SPECIES_FROM_DATA, BATTLE_POKEMON_VALUE_EXPERIENCE, BATTLE_POKEMON_NO_INDEX);
            if (delta == -POKEMON_PARAM_LIMIT_DELTA) {
                value = 1;
            } else if (delta == POKEMON_PARAM_LIMIT_DELTA) {
                value = PARAM_MAX_EXPERIENCE;
            } else {
                if (menuInputNumberEx(value, &selectValue, MENU_NUMBER_UNSIGNED_DECIMAL, PARAM_INPUT_X, PARAM_INPUT_Y, MENU_INPUT_NUMBER_LEAVE_OPEN) == 0) {
                    menuPokemonSelectClose();
                    break;
                }
                value = selectValue;
                menuPokemonSelectClose();
                if (value <= 0)
                    value = 1;
                if (value > PARAM_MAX_EXPERIENCE)
                    value = PARAM_MAX_EXPERIENCE;
            }
            battlePokemonSetValue(pokemon, BATTLE_POKEMON_SPECIES_FROM_DATA, BATTLE_POKEMON_VALUE_EXPERIENCE, BATTLE_POKEMON_NO_INDEX, value);
            changed = 1;
            if (attributesChanged != NULL)
                *attributesChanged = 1;
            break;
        case PARAM_SELECT_CURRENT_HP:
            value = battlePokemonGetValue(pokemon, BATTLE_POKEMON_SPECIES_FROM_DATA, BATTLE_POKEMON_VALUE_CURRENT_HP, BATTLE_POKEMON_NO_INDEX);
            value = value + delta;
            if (value < 0)
                value = 0;
            if (value > battlePokemonGetValue(pokemon, BATTLE_POKEMON_SPECIES_FROM_DATA, BATTLE_POKEMON_VALUE_STAT_HP, BATTLE_POKEMON_NO_INDEX))
                value = battlePokemonGetValue(pokemon, BATTLE_POKEMON_SPECIES_FROM_DATA, BATTLE_POKEMON_VALUE_STAT_HP, BATTLE_POKEMON_NO_INDEX);
            battlePokemonSetValue(pokemon, BATTLE_POKEMON_SPECIES_FROM_DATA, BATTLE_POKEMON_VALUE_CURRENT_HP, BATTLE_POKEMON_NO_INDEX, value);
            if (attributesChanged != NULL)
                *attributesChanged = 1;
            break;
        case PARAM_SELECT_MAX_HP:
            value = battlePokemonGetValue(pokemon, BATTLE_POKEMON_SPECIES_FROM_DATA, BATTLE_POKEMON_VALUE_STAT_HP, BATTLE_POKEMON_NO_INDEX);
            value = value + delta;
            if (value < 0)
                value = 0;
            if (value > PARAM_MAX_STAT)
                value = PARAM_MAX_STAT;
            battlePokemonSetValue(pokemon, BATTLE_POKEMON_SPECIES_FROM_DATA, BATTLE_POKEMON_VALUE_STAT_HP, BATTLE_POKEMON_NO_INDEX, value);
            battlePokemonSetValue(pokemon, BATTLE_POKEMON_SPECIES_FROM_DATA, BATTLE_POKEMON_VALUE_CURRENT_HP, BATTLE_POKEMON_NO_INDEX, value);
            if (attributesChanged != NULL)
                *attributesChanged = 1;
            break;
        case PARAM_SELECT_STAT_ATTACK:
            value = battlePokemonGetValue(pokemon, BATTLE_POKEMON_SPECIES_FROM_DATA, BATTLE_POKEMON_VALUE_STAT_ATTACK, BATTLE_POKEMON_NO_INDEX);
            value = value + delta;
            if (value < 0)
                value = 0;
            if (value > PARAM_MAX_STAT)
                value = PARAM_MAX_STAT;
            battlePokemonSetValue(pokemon, BATTLE_POKEMON_SPECIES_FROM_DATA, BATTLE_POKEMON_VALUE_STAT_ATTACK, BATTLE_POKEMON_NO_INDEX, value);
            break;
        case PARAM_SELECT_STAT_DEFENSE:
            value = battlePokemonGetValue(pokemon, BATTLE_POKEMON_SPECIES_FROM_DATA, BATTLE_POKEMON_VALUE_STAT_DEFENSE, BATTLE_POKEMON_NO_INDEX);
            value = value + delta;
            if (value < 0)
                value = 0;
            if (value > PARAM_MAX_STAT)
                value = PARAM_MAX_STAT;
            battlePokemonSetValue(pokemon, BATTLE_POKEMON_SPECIES_FROM_DATA, BATTLE_POKEMON_VALUE_STAT_DEFENSE, BATTLE_POKEMON_NO_INDEX, value);
            break;
        case PARAM_SELECT_STAT_SPEED:
            value = battlePokemonGetValue(pokemon, BATTLE_POKEMON_SPECIES_FROM_DATA, BATTLE_POKEMON_VALUE_STAT_SPEED, BATTLE_POKEMON_NO_INDEX);
            value = value + delta;
            if (value < 0)
                value = 0;
            if (value > PARAM_MAX_STAT)
                value = PARAM_MAX_STAT;
            battlePokemonSetValue(pokemon, BATTLE_POKEMON_SPECIES_FROM_DATA, BATTLE_POKEMON_VALUE_STAT_SPEED, BATTLE_POKEMON_NO_INDEX, value);
            break;
        case PARAM_SELECT_STAT_SP_ATTACK:
            value = battlePokemonGetValue(pokemon, BATTLE_POKEMON_SPECIES_FROM_DATA, BATTLE_POKEMON_VALUE_STAT_SP_ATTACK, BATTLE_POKEMON_NO_INDEX);
            value = value + delta;
            if (value < 0)
                value = 0;
            if (value > PARAM_MAX_STAT)
                value = PARAM_MAX_STAT;
            battlePokemonSetValue(pokemon, BATTLE_POKEMON_SPECIES_FROM_DATA, BATTLE_POKEMON_VALUE_STAT_SP_ATTACK, BATTLE_POKEMON_NO_INDEX, value);
            break;
        case PARAM_SELECT_STAT_SP_DEFENSE:
            value = battlePokemonGetValue(pokemon, BATTLE_POKEMON_SPECIES_FROM_DATA, BATTLE_POKEMON_VALUE_STAT_SP_DEFENSE, BATTLE_POKEMON_NO_INDEX);
            value = value + delta;
            if (value < 0)
                value = 0;
            if (value > PARAM_MAX_STAT)
                value = PARAM_MAX_STAT;
            battlePokemonSetValue(pokemon, BATTLE_POKEMON_SPECIES_FROM_DATA, BATTLE_POKEMON_VALUE_STAT_SP_DEFENSE, BATTLE_POKEMON_NO_INDEX, value);
            break;
        case PARAM_SELECT_IV_HP:
            value = battlePokemonGetValue(pokemon, BATTLE_POKEMON_SPECIES_FROM_DATA, BATTLE_POKEMON_VALUE_IV_HP, BATTLE_POKEMON_NO_INDEX);
            value = value + delta;
            if (value < 0)
                value = 0;
            if (value > PARAM_MAX_IV)
                value = PARAM_MAX_IV;
            battlePokemonSetValue(pokemon, BATTLE_POKEMON_SPECIES_FROM_DATA, BATTLE_POKEMON_VALUE_IV_HP, BATTLE_POKEMON_NO_INDEX, value);
            changed = 1;
            if (attributesChanged != NULL)
                *attributesChanged = 1;
            break;
        case PARAM_SELECT_IV_ATTACK:
            value = battlePokemonGetValue(pokemon, BATTLE_POKEMON_SPECIES_FROM_DATA, BATTLE_POKEMON_VALUE_IV_ATTACK, BATTLE_POKEMON_NO_INDEX);
            value = value + delta;
            if (value < 0)
                value = 0;
            if (value > PARAM_MAX_IV)
                value = PARAM_MAX_IV;
            battlePokemonSetValue(pokemon, BATTLE_POKEMON_SPECIES_FROM_DATA, BATTLE_POKEMON_VALUE_IV_ATTACK, BATTLE_POKEMON_NO_INDEX, value);
            changed = 1;
            break;
        case PARAM_SELECT_IV_DEFENSE:
            value = battlePokemonGetValue(pokemon, BATTLE_POKEMON_SPECIES_FROM_DATA, BATTLE_POKEMON_VALUE_IV_DEFENSE, BATTLE_POKEMON_NO_INDEX);
            value = value + delta;
            if (value < 0)
                value = 0;
            if (value > PARAM_MAX_IV)
                value = PARAM_MAX_IV;
            battlePokemonSetValue(pokemon, BATTLE_POKEMON_SPECIES_FROM_DATA, BATTLE_POKEMON_VALUE_IV_DEFENSE, BATTLE_POKEMON_NO_INDEX, value);
            changed = 1;
            break;
        case PARAM_SELECT_IV_SPEED:
            value = battlePokemonGetValue(pokemon, BATTLE_POKEMON_SPECIES_FROM_DATA, BATTLE_POKEMON_VALUE_IV_SPEED, BATTLE_POKEMON_NO_INDEX);
            value = value + delta;
            if (value < 0)
                value = 0;
            if (value > PARAM_MAX_IV)
                value = PARAM_MAX_IV;
            battlePokemonSetValue(pokemon, BATTLE_POKEMON_SPECIES_FROM_DATA, BATTLE_POKEMON_VALUE_IV_SPEED, BATTLE_POKEMON_NO_INDEX, value);
            changed = 1;
            break;
        case PARAM_SELECT_IV_SP_ATTACK:
            value = battlePokemonGetValue(pokemon, BATTLE_POKEMON_SPECIES_FROM_DATA, BATTLE_POKEMON_VALUE_IV_SP_ATTACK, BATTLE_POKEMON_NO_INDEX);
            value = value + delta;
            if (value < 0)
                value = 0;
            if (value > PARAM_MAX_IV)
                value = PARAM_MAX_IV;
            battlePokemonSetValue(pokemon, BATTLE_POKEMON_SPECIES_FROM_DATA, BATTLE_POKEMON_VALUE_IV_SP_ATTACK, BATTLE_POKEMON_NO_INDEX, value);
            changed = 1;
            break;
        case PARAM_SELECT_IV_SP_DEFENSE:
            value = battlePokemonGetValue(pokemon, BATTLE_POKEMON_SPECIES_FROM_DATA, BATTLE_POKEMON_VALUE_IV_SP_DEFENSE, BATTLE_POKEMON_NO_INDEX);
            value = value + delta;
            if (value < 0)
                value = 0;
            if (value > PARAM_MAX_IV)
                value = PARAM_MAX_IV;
            battlePokemonSetValue(pokemon, BATTLE_POKEMON_SPECIES_FROM_DATA, BATTLE_POKEMON_VALUE_IV_SP_DEFENSE, BATTLE_POKEMON_NO_INDEX, value);
            changed = 1;
            break;
        case PARAM_SELECT_EV_HP:
            if (delta > 0) {
                value = battlePokemonGetValue(pokemon, BATTLE_POKEMON_SPECIES_FROM_DATA, BATTLE_POKEMON_VALUE_EV_HP, BATTLE_POKEMON_NO_INDEX);
                value += battlePokemonGetValue(pokemon, BATTLE_POKEMON_SPECIES_FROM_DATA, BATTLE_POKEMON_VALUE_EV_ATTACK, BATTLE_POKEMON_NO_INDEX);
                value += battlePokemonGetValue(pokemon, BATTLE_POKEMON_SPECIES_FROM_DATA, BATTLE_POKEMON_VALUE_EV_DEFENSE, BATTLE_POKEMON_NO_INDEX);
                value += battlePokemonGetValue(pokemon, BATTLE_POKEMON_SPECIES_FROM_DATA, BATTLE_POKEMON_VALUE_EV_SP_ATTACK, BATTLE_POKEMON_NO_INDEX);
                value += battlePokemonGetValue(pokemon, BATTLE_POKEMON_SPECIES_FROM_DATA, BATTLE_POKEMON_VALUE_EV_SP_DEFENSE, BATTLE_POKEMON_NO_INDEX);
                value += battlePokemonGetValue(pokemon, BATTLE_POKEMON_SPECIES_FROM_DATA, BATTLE_POKEMON_VALUE_EV_SPEED, BATTLE_POKEMON_NO_INDEX);
                totalEv = value;
                if (totalEv >= PARAM_MAX_EV_TOTAL)
                    break;
            }
            value = battlePokemonGetValue(pokemon, BATTLE_POKEMON_SPECIES_FROM_DATA, BATTLE_POKEMON_VALUE_EV_HP, BATTLE_POKEMON_NO_INDEX);
            value = value + delta;
            if (value < 0)
                value = 0;
            if (value > PARAM_MAX_EV)
                value = PARAM_MAX_EV;
            battlePokemonSetValue(pokemon, BATTLE_POKEMON_SPECIES_FROM_DATA, BATTLE_POKEMON_VALUE_EV_HP, BATTLE_POKEMON_NO_INDEX, value);
            changed = 1;
            if (attributesChanged != NULL)
                *attributesChanged = 1;
            break;
        case PARAM_SELECT_EV_ATTACK:
            if (delta > 0) {
                value = battlePokemonGetValue(pokemon, BATTLE_POKEMON_SPECIES_FROM_DATA, BATTLE_POKEMON_VALUE_EV_HP, BATTLE_POKEMON_NO_INDEX);
                value += battlePokemonGetValue(pokemon, BATTLE_POKEMON_SPECIES_FROM_DATA, BATTLE_POKEMON_VALUE_EV_ATTACK, BATTLE_POKEMON_NO_INDEX);
                value += battlePokemonGetValue(pokemon, BATTLE_POKEMON_SPECIES_FROM_DATA, BATTLE_POKEMON_VALUE_EV_DEFENSE, BATTLE_POKEMON_NO_INDEX);
                value += battlePokemonGetValue(pokemon, BATTLE_POKEMON_SPECIES_FROM_DATA, BATTLE_POKEMON_VALUE_EV_SP_ATTACK, BATTLE_POKEMON_NO_INDEX);
                value += battlePokemonGetValue(pokemon, BATTLE_POKEMON_SPECIES_FROM_DATA, BATTLE_POKEMON_VALUE_EV_SP_DEFENSE, BATTLE_POKEMON_NO_INDEX);
                value += battlePokemonGetValue(pokemon, BATTLE_POKEMON_SPECIES_FROM_DATA, BATTLE_POKEMON_VALUE_EV_SPEED, BATTLE_POKEMON_NO_INDEX);
                totalEv = value;
                if (totalEv >= PARAM_MAX_EV_TOTAL)
                    break;
            }
            value = battlePokemonGetValue(pokemon, BATTLE_POKEMON_SPECIES_FROM_DATA, BATTLE_POKEMON_VALUE_EV_ATTACK, BATTLE_POKEMON_NO_INDEX);
            value = value + delta;
            if (value < 0)
                value = 0;
            if (value > PARAM_MAX_EV)
                value = PARAM_MAX_EV;
            battlePokemonSetValue(pokemon, BATTLE_POKEMON_SPECIES_FROM_DATA, BATTLE_POKEMON_VALUE_EV_ATTACK, BATTLE_POKEMON_NO_INDEX, value);
            changed = 1;
            break;
        case PARAM_SELECT_EV_DEFENSE:
            if (delta > 0) {
                value = battlePokemonGetValue(pokemon, BATTLE_POKEMON_SPECIES_FROM_DATA, BATTLE_POKEMON_VALUE_EV_HP, BATTLE_POKEMON_NO_INDEX);
                value += battlePokemonGetValue(pokemon, BATTLE_POKEMON_SPECIES_FROM_DATA, BATTLE_POKEMON_VALUE_EV_ATTACK, BATTLE_POKEMON_NO_INDEX);
                value += battlePokemonGetValue(pokemon, BATTLE_POKEMON_SPECIES_FROM_DATA, BATTLE_POKEMON_VALUE_EV_DEFENSE, BATTLE_POKEMON_NO_INDEX);
                value += battlePokemonGetValue(pokemon, BATTLE_POKEMON_SPECIES_FROM_DATA, BATTLE_POKEMON_VALUE_EV_SP_ATTACK, BATTLE_POKEMON_NO_INDEX);
                value += battlePokemonGetValue(pokemon, BATTLE_POKEMON_SPECIES_FROM_DATA, BATTLE_POKEMON_VALUE_EV_SP_DEFENSE, BATTLE_POKEMON_NO_INDEX);
                value += battlePokemonGetValue(pokemon, BATTLE_POKEMON_SPECIES_FROM_DATA, BATTLE_POKEMON_VALUE_EV_SPEED, BATTLE_POKEMON_NO_INDEX);
                totalEv = value;
                if (totalEv >= PARAM_MAX_EV_TOTAL)
                    break;
            }
            value = battlePokemonGetValue(pokemon, BATTLE_POKEMON_SPECIES_FROM_DATA, BATTLE_POKEMON_VALUE_EV_DEFENSE, BATTLE_POKEMON_NO_INDEX);
            value = value + delta;
            if (value < 0)
                value = 0;
            if (value > PARAM_MAX_EV)
                value = PARAM_MAX_EV;
            battlePokemonSetValue(pokemon, BATTLE_POKEMON_SPECIES_FROM_DATA, BATTLE_POKEMON_VALUE_EV_DEFENSE, BATTLE_POKEMON_NO_INDEX, value);
            changed = 1;
            break;
        case PARAM_SELECT_EV_SPEED:
            if (delta > 0) {
                value = battlePokemonGetValue(pokemon, BATTLE_POKEMON_SPECIES_FROM_DATA, BATTLE_POKEMON_VALUE_EV_HP, BATTLE_POKEMON_NO_INDEX);
                value += battlePokemonGetValue(pokemon, BATTLE_POKEMON_SPECIES_FROM_DATA, BATTLE_POKEMON_VALUE_EV_ATTACK, BATTLE_POKEMON_NO_INDEX);
                value += battlePokemonGetValue(pokemon, BATTLE_POKEMON_SPECIES_FROM_DATA, BATTLE_POKEMON_VALUE_EV_DEFENSE, BATTLE_POKEMON_NO_INDEX);
                value += battlePokemonGetValue(pokemon, BATTLE_POKEMON_SPECIES_FROM_DATA, BATTLE_POKEMON_VALUE_EV_SP_ATTACK, BATTLE_POKEMON_NO_INDEX);
                value += battlePokemonGetValue(pokemon, BATTLE_POKEMON_SPECIES_FROM_DATA, BATTLE_POKEMON_VALUE_EV_SP_DEFENSE, BATTLE_POKEMON_NO_INDEX);
                value += battlePokemonGetValue(pokemon, BATTLE_POKEMON_SPECIES_FROM_DATA, BATTLE_POKEMON_VALUE_EV_SPEED, BATTLE_POKEMON_NO_INDEX);
                totalEv = value;
                if (totalEv >= PARAM_MAX_EV_TOTAL)
                    break;
            }
            value = battlePokemonGetValue(pokemon, BATTLE_POKEMON_SPECIES_FROM_DATA, BATTLE_POKEMON_VALUE_EV_SPEED, BATTLE_POKEMON_NO_INDEX);
            value = value + delta;
            if (value < 0)
                value = 0;
            if (value > PARAM_MAX_EV)
                value = PARAM_MAX_EV;
            battlePokemonSetValue(pokemon, BATTLE_POKEMON_SPECIES_FROM_DATA, BATTLE_POKEMON_VALUE_EV_SPEED, BATTLE_POKEMON_NO_INDEX, value);
            changed = 1;
            break;
        case PARAM_SELECT_EV_SP_ATTACK:
            if (delta > 0) {
                value = battlePokemonGetValue(pokemon, BATTLE_POKEMON_SPECIES_FROM_DATA, BATTLE_POKEMON_VALUE_EV_HP, BATTLE_POKEMON_NO_INDEX);
                value += battlePokemonGetValue(pokemon, BATTLE_POKEMON_SPECIES_FROM_DATA, BATTLE_POKEMON_VALUE_EV_ATTACK, BATTLE_POKEMON_NO_INDEX);
                value += battlePokemonGetValue(pokemon, BATTLE_POKEMON_SPECIES_FROM_DATA, BATTLE_POKEMON_VALUE_EV_DEFENSE, BATTLE_POKEMON_NO_INDEX);
                value += battlePokemonGetValue(pokemon, BATTLE_POKEMON_SPECIES_FROM_DATA, BATTLE_POKEMON_VALUE_EV_SP_ATTACK, BATTLE_POKEMON_NO_INDEX);
                value += battlePokemonGetValue(pokemon, BATTLE_POKEMON_SPECIES_FROM_DATA, BATTLE_POKEMON_VALUE_EV_SP_DEFENSE, BATTLE_POKEMON_NO_INDEX);
                value += battlePokemonGetValue(pokemon, BATTLE_POKEMON_SPECIES_FROM_DATA, BATTLE_POKEMON_VALUE_EV_SPEED, BATTLE_POKEMON_NO_INDEX);
                totalEv = value;
                if (totalEv >= PARAM_MAX_EV_TOTAL)
                    break;
            }
            value = battlePokemonGetValue(pokemon, BATTLE_POKEMON_SPECIES_FROM_DATA, BATTLE_POKEMON_VALUE_EV_SP_ATTACK, BATTLE_POKEMON_NO_INDEX);
            value = value + delta;
            if (value < 0)
                value = 0;
            if (value > PARAM_MAX_EV)
                value = PARAM_MAX_EV;
            battlePokemonSetValue(pokemon, BATTLE_POKEMON_SPECIES_FROM_DATA, BATTLE_POKEMON_VALUE_EV_SP_ATTACK, BATTLE_POKEMON_NO_INDEX, value);
            changed = 1;
            break;
        case PARAM_SELECT_EV_SP_DEFENSE:
            if (delta > 0) {
                value = battlePokemonGetValue(pokemon, BATTLE_POKEMON_SPECIES_FROM_DATA, BATTLE_POKEMON_VALUE_EV_HP, BATTLE_POKEMON_NO_INDEX);
                value += battlePokemonGetValue(pokemon, BATTLE_POKEMON_SPECIES_FROM_DATA, BATTLE_POKEMON_VALUE_EV_ATTACK, BATTLE_POKEMON_NO_INDEX);
                value += battlePokemonGetValue(pokemon, BATTLE_POKEMON_SPECIES_FROM_DATA, BATTLE_POKEMON_VALUE_EV_DEFENSE, BATTLE_POKEMON_NO_INDEX);
                value += battlePokemonGetValue(pokemon, BATTLE_POKEMON_SPECIES_FROM_DATA, BATTLE_POKEMON_VALUE_EV_SP_ATTACK, BATTLE_POKEMON_NO_INDEX);
                value += battlePokemonGetValue(pokemon, BATTLE_POKEMON_SPECIES_FROM_DATA, BATTLE_POKEMON_VALUE_EV_SP_DEFENSE, BATTLE_POKEMON_NO_INDEX);
                value += battlePokemonGetValue(pokemon, BATTLE_POKEMON_SPECIES_FROM_DATA, BATTLE_POKEMON_VALUE_EV_SPEED, BATTLE_POKEMON_NO_INDEX);
                totalEv = value;
                if (totalEv >= PARAM_MAX_EV_TOTAL)
                    break;
            }
            value = battlePokemonGetValue(pokemon, BATTLE_POKEMON_SPECIES_FROM_DATA, BATTLE_POKEMON_VALUE_EV_SP_DEFENSE, BATTLE_POKEMON_NO_INDEX);
            value = value + delta;
            if (value < 0)
                value = 0;
            if (value > PARAM_MAX_EV)
                value = PARAM_MAX_EV;
            battlePokemonSetValue(pokemon, BATTLE_POKEMON_SPECIES_FROM_DATA, BATTLE_POKEMON_VALUE_EV_SP_DEFENSE, BATTLE_POKEMON_NO_INDEX, value);
            changed = 1;
            break;
        case PARAM_SELECT_MOVE_1: {
            s32 newMove;

            value = battlePokemonGetValue(pokemon, BATTLE_POKEMON_SPECIES_FROM_DATA, BATTLE_POKEMON_VALUE_MOVE, MOVE_SLOT_1);
            if (value == MOVE_ID_SHADOW_RUSH || value == MOVE_ID_UNK357)
                break;
            newMove = value + delta;
            if (newMove < 0) {
                pokemonClearMoveSlot(pokemon, MOVE_SLOT_1);
                break;
            }
            if (newMove >= MOVE_ID_UNUSED)
                newMove = MOVE_ID_PSYCHO_BOOST;
            pokemonSetMoveInSlot(pokemon, MOVE_SLOT_1, newMove);
            break;
        }
        case PARAM_SELECT_MOVE_2: {
            s32 newMove;

            value = battlePokemonGetValue(pokemon, BATTLE_POKEMON_SPECIES_FROM_DATA, BATTLE_POKEMON_VALUE_MOVE, MOVE_SLOT_2);
            if (value == MOVE_ID_SHADOW_RUSH || value == MOVE_ID_UNK357)
                break;
            newMove = value + delta;
            if (newMove < 0) {
                pokemonClearMoveSlot(pokemon, MOVE_SLOT_2);
                break;
            }
            if (newMove >= MOVE_ID_UNUSED)
                newMove = MOVE_ID_PSYCHO_BOOST;
            pokemonSetMoveInSlot(pokemon, MOVE_SLOT_2, newMove);
            break;
        }
        case PARAM_SELECT_MOVE_3: {
            s32 newMove;

            value = battlePokemonGetValue(pokemon, BATTLE_POKEMON_SPECIES_FROM_DATA, BATTLE_POKEMON_VALUE_MOVE, MOVE_SLOT_3);
            if (value == MOVE_ID_SHADOW_RUSH || value == MOVE_ID_UNK357)
                break;
            newMove = value + delta;
            if (newMove < 0) {
                pokemonClearMoveSlot(pokemon, MOVE_SLOT_3);
                break;
            }
            if (newMove >= MOVE_ID_UNUSED)
                newMove = MOVE_ID_PSYCHO_BOOST;
            pokemonSetMoveInSlot(pokemon, MOVE_SLOT_3, newMove);
            break;
        }
        case PARAM_SELECT_MOVE_4: {
            s32 newMove;

            value = battlePokemonGetValue(pokemon, BATTLE_POKEMON_SPECIES_FROM_DATA, BATTLE_POKEMON_VALUE_MOVE, MOVE_SLOT_4);
            if (value == MOVE_ID_SHADOW_RUSH || value == MOVE_ID_UNK357)
                break;
            newMove = value + delta;
            if (newMove < 0) {
                pokemonClearMoveSlot(pokemon, MOVE_SLOT_4);
                break;
            }
            if (newMove >= MOVE_ID_UNUSED)
                newMove = MOVE_ID_PSYCHO_BOOST;
            pokemonSetMoveInSlot(pokemon, MOVE_SLOT_4, newMove);
            break;
        }
        case PARAM_SELECT_MOVE_PP_1: {
            s32 maxPp;

            if (pokemonHasMoveInSlot(pokemon, MOVE_SLOT_1) == 0)
                break;
            value = battlePokemonGetValue(pokemon, BATTLE_POKEMON_SPECIES_FROM_DATA, BATTLE_POKEMON_VALUE_MOVE_PP, MOVE_SLOT_1);
            if (value == MOVE_ID_SHADOW_RUSH || value == MOVE_ID_UNK357)
                break;
            value = value + delta;
            if (value < 0)
                value = 0;
            maxPp = pokemonGetMoveMaxPP(pokemon, MOVE_SLOT_1);
            if (value > maxPp)
                value = pokemonGetMoveMaxPP(pokemon, MOVE_SLOT_1);
            battlePokemonSetValue(pokemon, BATTLE_POKEMON_SPECIES_FROM_DATA, BATTLE_POKEMON_VALUE_MOVE_PP, MOVE_SLOT_1, (u8)value);
            break;
        }
        case PARAM_SELECT_MOVE_PP_2: {
            s32 maxPp;

            if (pokemonHasMoveInSlot(pokemon, MOVE_SLOT_2) == 0)
                break;
            value = battlePokemonGetValue(pokemon, BATTLE_POKEMON_SPECIES_FROM_DATA, BATTLE_POKEMON_VALUE_MOVE_PP, MOVE_SLOT_2);
            if (value == MOVE_ID_SHADOW_RUSH || value == MOVE_ID_UNK357)
                break;
            value = value + delta;
            if (value < 0)
                value = 0;
            maxPp = pokemonGetMoveMaxPP(pokemon, MOVE_SLOT_2);
            if (value > maxPp)
                value = pokemonGetMoveMaxPP(pokemon, MOVE_SLOT_2);
            battlePokemonSetValue(pokemon, BATTLE_POKEMON_SPECIES_FROM_DATA, BATTLE_POKEMON_VALUE_MOVE_PP, MOVE_SLOT_2, (u8)value);
            break;
        }
        case PARAM_SELECT_MOVE_PP_3: {
            s32 maxPp;

            if (pokemonHasMoveInSlot(pokemon, MOVE_SLOT_3) == 0)
                break;
            value = battlePokemonGetValue(pokemon, BATTLE_POKEMON_SPECIES_FROM_DATA, BATTLE_POKEMON_VALUE_MOVE_PP, MOVE_SLOT_3);
            if (value == MOVE_ID_SHADOW_RUSH || value == MOVE_ID_UNK357)
                break;
            value = value + delta;
            if (value < 0)
                value = 0;
            maxPp = pokemonGetMoveMaxPP(pokemon, MOVE_SLOT_3);
            if (value > maxPp)
                value = pokemonGetMoveMaxPP(pokemon, MOVE_SLOT_3);
            battlePokemonSetValue(pokemon, BATTLE_POKEMON_SPECIES_FROM_DATA, BATTLE_POKEMON_VALUE_MOVE_PP, MOVE_SLOT_3, (u8)value);
            break;
        }
        case PARAM_SELECT_MOVE_PP_4: {
            s32 maxPp;

            if (pokemonHasMoveInSlot(pokemon, MOVE_SLOT_4) == 0)
                break;
            value = battlePokemonGetValue(pokemon, BATTLE_POKEMON_SPECIES_FROM_DATA, BATTLE_POKEMON_VALUE_MOVE_PP, MOVE_SLOT_4);
            if (value == MOVE_ID_SHADOW_RUSH || value == MOVE_ID_UNK357)
                break;
            value = value + delta;
            if (value < 0)
                value = 0;
            maxPp = pokemonGetMoveMaxPP(pokemon, MOVE_SLOT_4);
            if (value > maxPp)
                value = pokemonGetMoveMaxPP(pokemon, MOVE_SLOT_4);
            battlePokemonSetValue(pokemon, BATTLE_POKEMON_SPECIES_FROM_DATA, BATTLE_POKEMON_VALUE_MOVE_PP, MOVE_SLOT_4, (u8)value);
            break;
        }
        case PARAM_SELECT_MOVE_PP_UPS_1: {
            s32 newValue;

            if (pokemonHasMoveInSlot(pokemon, MOVE_SLOT_1) == 0)
                break;
            value = battlePokemonGetValue(pokemon, BATTLE_POKEMON_SPECIES_FROM_DATA, BATTLE_POKEMON_VALUE_MOVE_PP_UPS, MOVE_SLOT_1);
            if (value == MOVE_ID_SHADOW_RUSH || value == MOVE_ID_UNK357)
                break;
            newValue = value + delta;
            if (newValue < 0)
                newValue = 0;
            if (newValue > POKEMON_MAX_PP_UPS)
                newValue = POKEMON_MAX_PP_UPS;
            battlePokemonSetValue(pokemon, BATTLE_POKEMON_SPECIES_FROM_DATA, BATTLE_POKEMON_VALUE_MOVE_PP_UPS, MOVE_SLOT_1, (u8)newValue);
            battlePokemonSetValue(pokemon, BATTLE_POKEMON_SPECIES_FROM_DATA, BATTLE_POKEMON_VALUE_MOVE_PP, MOVE_SLOT_1, pokemonGetMoveMaxPP(pokemon, MOVE_SLOT_1));
            break;
        }
        case PARAM_SELECT_MOVE_PP_UPS_2: {
            s32 newValue;

            if (pokemonHasMoveInSlot(pokemon, MOVE_SLOT_2) == 0)
                break;
            value = battlePokemonGetValue(pokemon, BATTLE_POKEMON_SPECIES_FROM_DATA, BATTLE_POKEMON_VALUE_MOVE_PP_UPS, MOVE_SLOT_2);
            if (value == MOVE_ID_SHADOW_RUSH || value == MOVE_ID_UNK357)
                break;
            newValue = value + delta;
            if (newValue < 0)
                newValue = 0;
            if (newValue > POKEMON_MAX_PP_UPS)
                newValue = POKEMON_MAX_PP_UPS;
            battlePokemonSetValue(pokemon, BATTLE_POKEMON_SPECIES_FROM_DATA, BATTLE_POKEMON_VALUE_MOVE_PP_UPS, MOVE_SLOT_2, (u8)newValue);
            battlePokemonSetValue(pokemon, BATTLE_POKEMON_SPECIES_FROM_DATA, BATTLE_POKEMON_VALUE_MOVE_PP, MOVE_SLOT_2, pokemonGetMoveMaxPP(pokemon, MOVE_SLOT_2));
            break;
        }
        case PARAM_SELECT_MOVE_PP_UPS_3: {
            s32 newValue;

            if (pokemonHasMoveInSlot(pokemon, MOVE_SLOT_3) == 0)
                break;
            value = battlePokemonGetValue(pokemon, BATTLE_POKEMON_SPECIES_FROM_DATA, BATTLE_POKEMON_VALUE_MOVE_PP_UPS, MOVE_SLOT_3);
            if (value == MOVE_ID_SHADOW_RUSH || value == MOVE_ID_UNK357)
                break;
            newValue = value + delta;
            if (newValue < 0)
                newValue = 0;
            if (newValue > POKEMON_MAX_PP_UPS)
                newValue = POKEMON_MAX_PP_UPS;
            battlePokemonSetValue(pokemon, BATTLE_POKEMON_SPECIES_FROM_DATA, BATTLE_POKEMON_VALUE_MOVE_PP_UPS, MOVE_SLOT_3, (u8)newValue);
            battlePokemonSetValue(pokemon, BATTLE_POKEMON_SPECIES_FROM_DATA, BATTLE_POKEMON_VALUE_MOVE_PP, MOVE_SLOT_3, pokemonGetMoveMaxPP(pokemon, MOVE_SLOT_3));
            break;
        }
        case PARAM_SELECT_MOVE_PP_UPS_4: {
            s32 newValue;

            if (pokemonHasMoveInSlot(pokemon, MOVE_SLOT_4) == 0)
                break;
            value = battlePokemonGetValue(pokemon, BATTLE_POKEMON_SPECIES_FROM_DATA, BATTLE_POKEMON_VALUE_MOVE_PP_UPS, MOVE_SLOT_4);
            if (value == MOVE_ID_SHADOW_RUSH || value == MOVE_ID_UNK357)
                break;
            newValue = value + delta;
            if (newValue < 0)
                newValue = 0;
            if (newValue > POKEMON_MAX_PP_UPS)
                newValue = POKEMON_MAX_PP_UPS;
            battlePokemonSetValue(pokemon, BATTLE_POKEMON_SPECIES_FROM_DATA, BATTLE_POKEMON_VALUE_MOVE_PP_UPS, MOVE_SLOT_4, (u8)newValue);
            battlePokemonSetValue(pokemon, BATTLE_POKEMON_SPECIES_FROM_DATA, BATTLE_POKEMON_VALUE_MOVE_PP, MOVE_SLOT_4, pokemonGetMoveMaxPP(pokemon, MOVE_SLOT_4));
            break;
        }
        case PARAM_SELECT_ABILITY:
            if ((u8)battlePokemonGetValue(pokemon, BATTLE_POKEMON_SPECIES_FROM_DATA, BATTLE_POKEMON_VALUE_ABILITY_SLOT, BATTLE_POKEMON_NO_INDEX) == 1)
                value = 0;
            else
                value = 1;
            if (battlePokemonGetValue(NULL, battlePokemonGetValue(pokemon, BATTLE_POKEMON_SPECIES_FROM_DATA, BATTLE_POKEMON_VALUE_SPECIES, BATTLE_POKEMON_NO_INDEX), BATTLE_POKEMON_VALUE_ABILITY_SLOT_ID, 1) == 0)
                value = 0;
            pokemonSetAbilitySlot(pokemon, value);
            if (abilityChanged != NULL)
                *abilityChanged = 1;
            break;
        case PARAM_SELECT_HELD_ITEM:
            value = getPokemonHeldItemId(pokemon);
            value = value + delta;
            if (value < 0)
                value = 0;
            if (value >= itemCount)
                value = itemCount - 1;
            pokemonGiveOrTakeHeldItem(pokemon, value, POKEMON_ITEM_GIVE_HELD_ITEM);
            if (heldItemChanged != NULL)
                *heldItemChanged = 1;
            break;
        case PARAM_SELECT_PERSONALITY:
            value = battlePokemonGetValue(pokemon, BATTLE_POKEMON_SPECIES_FROM_DATA, BATTLE_POKEMON_VALUE_PERSONALITY, BATTLE_POKEMON_NO_INDEX);
            if (delta == -POKEMON_PARAM_LIMIT_DELTA) {
                value = 0;
            } else if (delta == POKEMON_PARAM_LIMIT_DELTA) {
                value = -1;
            } else {
                if (menuInputNumberEx(value, &selectValue, MENU_NUMBER_UNSIGNED_DECIMAL, PARAM_INPUT_X, PARAM_INPUT_Y, MENU_INPUT_NUMBER_LEAVE_OPEN) == 0) {
                    menuPokemonSelectClose();
                    break;
                }
                value = selectValue;
                menuPokemonSelectClose();
            }
            battlePokemonSetValue(pokemon, BATTLE_POKEMON_SPECIES_FROM_DATA, BATTLE_POKEMON_VALUE_PERSONALITY, BATTLE_POKEMON_NO_INDEX, value);
            changed = 1;
            if (appearanceChanged != NULL)
                *appearanceChanged = 1;
            if (attributesChanged != NULL)
                *attributesChanged = 1;
            break;
        case PARAM_SELECT_GENDER: {
            s32 personality;

            value = battlePokemonGetValue(pokemon, BATTLE_POKEMON_SPECIES_FROM_DATA, BATTLE_POKEMON_VALUE_GENDER, BATTLE_POKEMON_NO_INDEX);
            value = value + delta;
            if (value < 0)
                value = 0;
            if (value >= genderCount)
                value = genderCount - 1;
            personality = pokemonGeneratePersonality(pokemon, value,
                battlePokemonGetValue(pokemon, BATTLE_POKEMON_SPECIES_FROM_DATA, BATTLE_POKEMON_VALUE_NATURE, BATTLE_POKEMON_NO_INDEX),
                pokemonIsShiny(pokemon),
                battlePokemonGetValue(pokemon, BATTLE_POKEMON_SPECIES_FROM_DATA, BATTLE_POKEMON_VALUE_OT_ID, BATTLE_POKEMON_NO_INDEX));
            battlePokemonSetValue(pokemon, BATTLE_POKEMON_SPECIES_FROM_DATA, BATTLE_POKEMON_VALUE_PERSONALITY, BATTLE_POKEMON_NO_INDEX, personality);
            changed = 1;
            if (appearanceChanged != NULL)
                *appearanceChanged = 1;
            if (attributesChanged != NULL)
                *attributesChanged = 1;
            break;
        }
        case PARAM_SELECT_NATURE: {
            u32 natureCount;

            value = (u8)battlePokemonGetValue(pokemon, BATTLE_POKEMON_SPECIES_FROM_DATA, BATTLE_POKEMON_VALUE_NATURE, BATTLE_POKEMON_NO_INDEX);
            value = value + delta;
            if (value < 0)
                value = 0;
            natureCount = *natureCountPtr;
            if (value >= natureCount)
                value = natureCount - 1;
            battlePokemonSetValue(pokemon, BATTLE_POKEMON_SPECIES_FROM_DATA, BATTLE_POKEMON_VALUE_PERSONALITY, BATTLE_POKEMON_NO_INDEX,
                pokemonGeneratePersonality(pokemon,
                    battlePokemonGetValue(pokemon, BATTLE_POKEMON_SPECIES_FROM_DATA, BATTLE_POKEMON_VALUE_GENDER, BATTLE_POKEMON_NO_INDEX), value,
                    pokemonIsShiny(pokemon),
                    battlePokemonGetValue(pokemon, BATTLE_POKEMON_SPECIES_FROM_DATA, BATTLE_POKEMON_VALUE_OT_ID, BATTLE_POKEMON_NO_INDEX)));
            changed = 1;
            if (appearanceChanged != NULL)
                *appearanceChanged = 1;
            if (attributesChanged != NULL)
                *attributesChanged = 1;
            break;
        }
        case PARAM_SELECT_SHININESS:
            if (delta > 0)
                value = 1;
            else
                value = 0;
            battlePokemonSetValue(pokemon, BATTLE_POKEMON_SPECIES_FROM_DATA, BATTLE_POKEMON_VALUE_PERSONALITY, BATTLE_POKEMON_NO_INDEX,
                pokemonGeneratePersonality(pokemon,
                    battlePokemonGetValue(pokemon, BATTLE_POKEMON_SPECIES_FROM_DATA, BATTLE_POKEMON_VALUE_GENDER, BATTLE_POKEMON_NO_INDEX),
                    battlePokemonGetValue(pokemon, BATTLE_POKEMON_SPECIES_FROM_DATA, BATTLE_POKEMON_VALUE_NATURE, BATTLE_POKEMON_NO_INDEX), value,
                    battlePokemonGetValue(pokemon, BATTLE_POKEMON_SPECIES_FROM_DATA, BATTLE_POKEMON_VALUE_OT_ID, BATTLE_POKEMON_NO_INDEX)));
            changed = 1;
            if (appearanceChanged != NULL)
                *appearanceChanged = 1;
            if (attributesChanged != NULL)
                *attributesChanged = 1;
            break;
        case PARAM_SELECT_OT_ID:
            value = battlePokemonGetValue(pokemon, BATTLE_POKEMON_SPECIES_FROM_DATA, BATTLE_POKEMON_VALUE_OT_ID, BATTLE_POKEMON_NO_INDEX);
            if (delta == -POKEMON_PARAM_LIMIT_DELTA) {
                value = 0;
            } else if (delta == POKEMON_PARAM_LIMIT_DELTA) {
                value = -1;
            } else {
                if (menuInputNumberEx(value, &selectValue, MENU_NUMBER_UNSIGNED_DECIMAL, PARAM_INPUT_X, PARAM_INPUT_Y, MENU_INPUT_NUMBER_LEAVE_OPEN) == 0) {
                    menuPokemonSelectClose();
                    break;
                }
                value = selectValue;
                menuPokemonSelectClose();
            }
            battlePokemonSetValue(pokemon, BATTLE_POKEMON_SPECIES_FROM_DATA, BATTLE_POKEMON_VALUE_OT_ID, BATTLE_POKEMON_NO_INDEX, value);
            if (appearanceChanged != NULL)
                *appearanceChanged = 1;
            if (attributesChanged != NULL)
                *attributesChanged = 1;
            break;
        case PARAM_SELECT_FRIENDSHIP:
            value = battlePokemonGetValue(pokemon, BATTLE_POKEMON_SPECIES_FROM_DATA, BATTLE_POKEMON_VALUE_FRIENDSHIP, BATTLE_POKEMON_NO_INDEX);
            value = value + delta;
            if (value < 0)
                value = 0;
            if (value > PARAM_MAX_FRIENDSHIP)
                value = PARAM_MAX_FRIENDSHIP;
            battlePokemonSetValue(pokemon, BATTLE_POKEMON_SPECIES_FROM_DATA, BATTLE_POKEMON_VALUE_FRIENDSHIP, BATTLE_POKEMON_NO_INDEX, value);
            break;
        case PARAM_SELECT_POKERUS:
            value = battlePokemonGetValue(pokemon, BATTLE_POKEMON_SPECIES_FROM_DATA, BATTLE_POKEMON_VALUE_POKERUS, BATTLE_POKEMON_NO_INDEX);
            value = value + delta;
            if (value < 0)
                value = 0;
            if (value > PARAM_MAX_POKERUS)
                value = PARAM_MAX_POKERUS;
            battlePokemonSetValue(pokemon, BATTLE_POKEMON_SPECIES_FROM_DATA, BATTLE_POKEMON_VALUE_POKERUS, BATTLE_POKEMON_NO_INDEX, value);
            break;
        case PARAM_SELECT_STATUS:
            value = getPokemonPrimaryStatus(pokemon);
            if (value == STATUS_DESCRIPTOR_NONE)
                value = delta + STATUS_DESCRIPTOR_POISON - 1;
            else
                value = value + delta;
            if (value < STATUS_DESCRIPTOR_POISON)
                value = STATUS_DESCRIPTOR_NONE;
            if (value > STATUS_DESCRIPTOR_SLEEP)
                value = STATUS_DESCRIPTOR_SLEEP;
            clearPokemonPrimaryStatus(pokemon);
            if (value != STATUS_DESCRIPTOR_NONE) {
                if (getPokemonStatusApplyResult(pokemon, value) == POKEMON_STATUS_APPLY_ALLOWED)
                    applyPokemonStatus(pokemon, value, POKEMON_STATUS_SOURCE_NONE);
            }
            if (attributesChanged != NULL)
                *attributesChanged = 1;
            break;
        case PARAM_SELECT_STATUS_DURATION:
            status = getPokemonPrimaryStatus(pokemon);
            if (status == STATUS_DESCRIPTOR_NONE)
                break;
            statusValue = getPokemonStatusDuration(pokemon, status);
            if (status != STATUS_DESCRIPTOR_BAD_POISON) {
                if (statusValue < 0)
                    break;
                statusValue = statusValue + delta;
                if (statusValue < 0)
                    statusValue = 0;
                if (statusValue > PARAM_MAX_STATUS_DURATION)
                    statusValue = PARAM_MAX_STATUS_DURATION;
                setPokemonStatusDuration(pokemon, status, statusValue);
                if (getPokemonStatusTurnsElapsed(pokemon, status) > statusValue)
                    setPokemonStatusTurnsElapsed(pokemon, status, statusValue);
            } else {
                statusValue = getPokemonStatusCounter(pokemon, status);
                statusValue = statusValue + delta;
                if (statusValue < 0)
                    statusValue = 0;
                if (statusValue > getStatusCounterLimit(status))
                    statusValue = getStatusCounterLimit(status);
                setPokemonStatusCounter(pokemon, status, statusValue);
            }
            if (attributesChanged != NULL)
                *attributesChanged = 1;
            break;
        case PARAM_SELECT_STATUS_TURNS_ELAPSED:
            status = getPokemonPrimaryStatus(pokemon);
            if (status == STATUS_DESCRIPTOR_NONE)
                break;
            statusValue = getPokemonStatusDuration(pokemon, status);
            if (status == STATUS_DESCRIPTOR_BAD_POISON)
                break;
            if (statusValue < 0)
                break;
            statusValue = getPokemonStatusTurnsElapsed(pokemon, status);
            statusValue = statusValue + delta;
            if (statusValue < 0)
                statusValue = 0;
            if (statusValue > getPokemonStatusDuration(pokemon, status))
                statusValue = getPokemonStatusDuration(pokemon, status);
            setPokemonStatusTurnsElapsed(pokemon, status, statusValue);
            if (attributesChanged != NULL)
                *attributesChanged = 1;
            break;
        case PARAM_SELECT_SHADOW_ID: {
            u32 shadowLimit;

            value = battlePokemonGetValue(pokemon, BATTLE_POKEMON_SPECIES_FROM_DATA, BATTLE_POKEMON_VALUE_SHADOW_ID, BATTLE_POKEMON_NO_INDEX);
            value = value + delta;
            if (value < 0)
                value = 0;
            shadowLimit = *shadowIdLimitPtr;
            if (value >= shadowLimit)
                value = shadowLimit - 1;
            if (value == 0) {
                clearPokemonShadowState(pokemon);
            } else {
                battlePokemonSetValue(pokemon, BATTLE_POKEMON_SPECIES_FROM_DATA, BATTLE_POKEMON_VALUE_SHADOW_ID, BATTLE_POKEMON_NO_INDEX, value);
                initializePokemonShadowState(pokemon, value);
            }
            if (attributesChanged != NULL)
                *attributesChanged = 1;
            break;
        }
        case PARAM_SELECT_HEART_GAUGE:
            shadowId = battlePokemonGetValue(pokemon, BATTLE_POKEMON_SPECIES_FROM_DATA, BATTLE_POKEMON_VALUE_SHADOW_ID, BATTLE_POKEMON_NO_INDEX);
            if (shadowId == 0)
                break;
            value = battlePokemonGetValue(pokemon, BATTLE_POKEMON_SPECIES_FROM_DATA, BATTLE_POKEMON_VALUE_HEART_GAUGE, BATTLE_POKEMON_NO_INDEX);
            if (delta == -POKEMON_PARAM_LIMIT_DELTA) {
                value = -1;
            } else if (delta == POKEMON_PARAM_LIMIT_DELTA) {
                value = PARAM_MAX_HEART_GAUGE;
            } else {
                if (menuInputNumberEx(value, &selectValue, MENU_NUMBER_SIGNED_DECIMAL, PARAM_INPUT_X, PARAM_INPUT_Y, MENU_INPUT_NUMBER_LEAVE_OPEN) == 0) {
                    menuPokemonSelectClose();
                    break;
                }
                value = selectValue;
                menuPokemonSelectClose();
                if (value < -1)
                    value = -1;
                if ((float)value > PARAM_MAX_HEART_GAUGE)
                    value = PARAM_MAX_HEART_GAUGE;
            }
            battlePokemonSetValue(pokemon, BATTLE_POKEMON_SPECIES_FROM_DATA, BATTLE_POKEMON_VALUE_HEART_GAUGE, BATTLE_POKEMON_NO_INDEX, value);
            if (attributesChanged != NULL)
                *attributesChanged = 1;
            break;
        case PARAM_SELECT_HYPER_MODE:
            if (pokemonIsShadow(pokemon) == 0)
                break;
            if (delta > 0)
                applyPokemonStatus(pokemon, STATUS_DESCRIPTOR_HYPER_MODE, POKEMON_STATUS_SOURCE_NONE);
            else
                clearPokemonStatus(pokemon, STATUS_DESCRIPTOR_HYPER_MODE);
            if (attributesChanged != NULL)
                *attributesChanged = 1;
            break;
        case PARAM_SELECT_SHADOW_EXPERIENCE:
            shadowId = battlePokemonGetValue(pokemon, BATTLE_POKEMON_SPECIES_FROM_DATA, BATTLE_POKEMON_VALUE_SHADOW_ID, BATTLE_POKEMON_NO_INDEX);
            if (shadowId == 0)
                break;
            value = battlePokemonGetValue(pokemon, BATTLE_POKEMON_SPECIES_FROM_DATA, BATTLE_POKEMON_VALUE_SHADOW_EXPERIENCE, BATTLE_POKEMON_NO_INDEX);
            if (delta == -POKEMON_PARAM_LIMIT_DELTA) {
                value = 0;
            } else if (delta == POKEMON_PARAM_LIMIT_DELTA) {
                value = PARAM_MAX_EXPERIENCE;
            } else {
                if (menuInputNumberEx(value, &selectValue, MENU_NUMBER_UNSIGNED_DECIMAL, PARAM_INPUT_X, PARAM_INPUT_Y, MENU_INPUT_NUMBER_LEAVE_OPEN) == 0) {
                    menuPokemonSelectClose();
                    break;
                }
                value = selectValue;
                menuPokemonSelectClose();
                if (value < 0)
                    value = 0;
                if (value > PARAM_MAX_EXPERIENCE)
                    value = PARAM_MAX_EXPERIENCE;
            }
            battlePokemonSetValue(pokemon, BATTLE_POKEMON_SPECIES_FROM_DATA, BATTLE_POKEMON_VALUE_SHADOW_EXPERIENCE, BATTLE_POKEMON_NO_INDEX, value);
            break;
        case PARAM_SELECT_SHADOW_FRIENDSHIP_GAIN:
            shadowId = battlePokemonGetValue(pokemon, BATTLE_POKEMON_SPECIES_FROM_DATA, BATTLE_POKEMON_VALUE_SHADOW_ID, BATTLE_POKEMON_NO_INDEX);
            if (shadowId == 0)
                break;
            value = battlePokemonGetValue(pokemon, BATTLE_POKEMON_SPECIES_FROM_DATA, BATTLE_POKEMON_VALUE_SHADOW_FRIENDSHIP_GAIN, BATTLE_POKEMON_NO_INDEX);
            value = value + delta;
            if (value < 0)
                value = 0;
            if (value > PARAM_MAX_SHADOW_FRIENDSHIP_GAIN)
                value = PARAM_MAX_SHADOW_FRIENDSHIP_GAIN;
            battlePokemonSetValue(pokemon, BATTLE_POKEMON_SPECIES_FROM_DATA, BATTLE_POKEMON_VALUE_SHADOW_FRIENDSHIP_GAIN, BATTLE_POKEMON_NO_INDEX, value);
            break;
        case PARAM_SELECT_TEMPLATE_UNK28:
            if (templateIndex == 0)
                break;
            if (updateTrainerData != 1)
                break;
            value = (u8)battleDiskGetValue(NULL, templateIndex, BATTLE_DISK_VALUE_UNK28, BATTLE_DISK_NO_INDEX);
            value = value + delta;
            if (value < 0)
                value = 0;
            if (value > PARAM_MAX_TEMPLATE_UNK28)
                value = PARAM_MAX_TEMPLATE_UNK28;
            battleDataSetField(NULL, templateIndex, BATTLE_DISK_VALUE_UNK28, BATTLE_DISK_NO_INDEX, (u8)value);
            break;
        case PARAM_SELECT_TEMPLATE_UNK29: {
            u32 selectionCount;

            if (templateIndex == 0)
                break;
            if (updateTrainerData != 1)
                break;
            value = (u16)battleDiskGetValue(NULL, templateIndex, BATTLE_DISK_VALUE_UNK29, BATTLE_DISK_NO_INDEX);
            value = value + delta;
            if (value < 0)
                value = 0;
            selectionCount = *pokemonSelectionCountPtr;
            if (value >= selectionCount)
                value = selectionCount - 1;
            battleDataSetField(NULL, templateIndex, BATTLE_DISK_VALUE_UNK29, BATTLE_DISK_NO_INDEX, (u16)value);
            break;
        }
        }
        if (changed == 1) {
            s32 experience;

            pokemonSetAbilitySlot(pokemon, (u8)battlePokemonGetValue(pokemon, BATTLE_POKEMON_SPECIES_FROM_DATA, BATTLE_POKEMON_VALUE_ABILITY_SLOT, BATTLE_POKEMON_NO_INDEX));
            if (selection == PARAM_SELECT_LEVEL)
                experience = pokemonGetExperienceForCurrentLevel(pokemon);
            else
                experience = battlePokemonGetValue(pokemon, BATTLE_POKEMON_SPECIES_FROM_DATA, BATTLE_POKEMON_VALUE_EXPERIENCE, BATTLE_POKEMON_NO_INDEX);
            pokemonSetExperienceAndRecalculateStats(pokemon, experience);
        }
    }

    menuWindowClose(MENU_WINDOW_YES_NO, MENU_WINDOW_CLOSE_ALL, MENU_WINDOW_WAIT_FOR_CLOSE);
    menuWindowClose(MENU_WINDOW_DEBUG_POKEMON_PARAM, MENU_WINDOW_CLOSE_ALL, MENU_WINDOW_WAIT_FOR_CLOSE);
    if (pokemonIsValid(pokemon) == 0) {
        pokemonInit(pokemon);
    } else {
        if (isItemIdValid(getPokemonHeldItemId(pokemon)) == 0)
            pokemonGiveOrTakeHeldItem(pokemon, ITEM_ID_NONE, POKEMON_ITEM_REMOVE_HELD_ITEM);
        if (templateIndex != 0 && updateTrainerData == 1) {
            value = battlePokemonGetValue(pokemon, BATTLE_POKEMON_SPECIES_FROM_DATA, BATTLE_POKEMON_VALUE_SPECIES, BATTLE_POKEMON_NO_INDEX);
            battleDataSetField(NULL, templateIndex, BATTLE_DISK_VALUE_TRAINER_POKEMON_SPECIES, BATTLE_DISK_NO_INDEX, value);
            battleDataSetField(NULL, templateIndex, BATTLE_DISK_VALUE_TRAINER_POKEMON_NAME_ID, BATTLE_DISK_NO_INDEX, battlePokemonGetValue(NULL, value, BATTLE_POKEMON_VALUE_SPECIES_NAME_MESSAGE_ID, BATTLE_POKEMON_NO_INDEX));
            battleDataSetField(NULL, templateIndex, BATTLE_DISK_VALUE_TRAINER_POKEMON_LEVEL, BATTLE_DISK_NO_INDEX, battlePokemonGetValue(pokemon, BATTLE_POKEMON_SPECIES_FROM_DATA, BATTLE_POKEMON_VALUE_LEVEL, BATTLE_POKEMON_NO_INDEX));
            {
                int i;

                for (i = 0; i < TRAINER_POKEMON_STAT_COUNT; i++)
                    battleDataSetField(NULL, templateIndex, BATTLE_DISK_VALUE_TRAINER_POKEMON_IV, i, battlePokemonGetValue(pokemon, BATTLE_POKEMON_SPECIES_FROM_DATA, ivFields[i], BATTLE_POKEMON_NO_INDEX));
            }
            {
                int i;

                for (i = 0; i < TRAINER_POKEMON_STAT_COUNT; i++)
                    battleDataSetField(NULL, templateIndex, BATTLE_DISK_VALUE_TRAINER_POKEMON_EV, i, battlePokemonGetValue(pokemon, BATTLE_POKEMON_SPECIES_FROM_DATA, evFields[i], BATTLE_POKEMON_NO_INDEX));
            }
            battleDataSetField(NULL, templateIndex, BATTLE_DISK_VALUE_TRAINER_POKEMON_ABILITY_INDEX, BATTLE_DISK_NO_INDEX, (u8)battlePokemonGetValue(pokemon, BATTLE_POKEMON_SPECIES_FROM_DATA, BATTLE_POKEMON_VALUE_ABILITY_SLOT, BATTLE_POKEMON_NO_INDEX));
            battleDataSetField(NULL, templateIndex, BATTLE_DISK_VALUE_TRAINER_POKEMON_ITEM, BATTLE_DISK_NO_INDEX, getPokemonHeldItemId(pokemon));
            battleDataSetField(NULL, templateIndex, BATTLE_DISK_VALUE_TRAINER_POKEMON_FRIENDSHIP, BATTLE_DISK_NO_INDEX, battlePokemonGetValue(pokemon, BATTLE_POKEMON_SPECIES_FROM_DATA, BATTLE_POKEMON_VALUE_FRIENDSHIP, BATTLE_POKEMON_NO_INDEX));
            battleDataSetField(NULL, templateIndex, BATTLE_DISK_VALUE_TRAINER_POKEMON_GENDER, BATTLE_DISK_NO_INDEX, battlePokemonGetValue(pokemon, BATTLE_POKEMON_SPECIES_FROM_DATA, BATTLE_POKEMON_VALUE_GENDER, BATTLE_POKEMON_NO_INDEX));
            battleDataSetField(NULL, templateIndex, BATTLE_DISK_VALUE_TRAINER_POKEMON_NATURE, BATTLE_DISK_NO_INDEX, battlePokemonGetValue(pokemon, BATTLE_POKEMON_SPECIES_FROM_DATA, BATTLE_POKEMON_VALUE_NATURE, BATTLE_POKEMON_NO_INDEX));
            {
                int i;

                for (i = 0; i < TRAINER_POKEMON_SUBRECORD_COUNT; i++) {
                    battleDataSetField(NULL, templateIndex, BATTLE_DISK_VALUE_TRAINER_POKEMON_MOVE, i, battlePokemonGetValue(pokemon, BATTLE_POKEMON_SPECIES_FROM_DATA, BATTLE_POKEMON_VALUE_MOVE, i));
                    battleDataSetField(NULL, templateIndex, BATTLE_DISK_VALUE_TRAINER_POKEMON_MOVE_PP_UPS, i, battlePokemonGetValue(pokemon, BATTLE_POKEMON_SPECIES_FROM_DATA, BATTLE_POKEMON_VALUE_MOVE_PP_UPS, i));
                }
            }
            battleDataSetField(NULL, templateIndex, BATTLE_DISK_VALUE_TRAINER_POKEMON_SPECIAL_POKEMON_ID, BATTLE_DISK_NO_INDEX, battlePokemonGetValue(pokemon, BATTLE_POKEMON_SPECIES_FROM_DATA, BATTLE_POKEMON_VALUE_SHADOW_ID, BATTLE_POKEMON_NO_INDEX));
        }
    }
    return 1;
}
