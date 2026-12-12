#include "GSAPI/GSprim/text.h"
#include "app/menu/debugMenu.h"
#include "app/menu/menuPokemon.h"
#include "app/menu/menuWindow.h"
#include "app/menu/menuWindowManager.h"
#include "app/pad/padInput.h"
#include "app/pokemon/pokemon.h"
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
        printText(*listWidthPtr + FLAG_LIST_LEFT, y, color, "%d", GSflagGet(getFlagEntryId(row + dbgFlagListState.top)));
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
