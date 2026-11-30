#include "app/floor/floor.h"
#include "app/menu/debugMenu.h"
#include "app/menu/pocket.h"
#include "app/menu/screenElement.h"
#include "app/menu/screenObject.h"
#include "app/menu/worldMap.h"
#include "app/task/task.h"
#include "gamedata/gsFlag.h"

static const int kPocketResultLimit = 5;
static const int kFieldRowHeight = 31;
static const int kPocketItemCountRightX = 195;
static const u32 kSelectionMenuModeFlag = 1;
static const u32 kFieldSelectionMenuMode = 0;

typedef struct WorldMapFieldCommands {
    ScreenElementId ids[WORLD_MAP_CHOICE_COUNT];
} WorldMapFieldCommands;

static inline void loadWorldMapItemLabelCommands(ScreenElementId *commands)
{
    const ScreenElementId labels[WORLD_MAP_CHOICE_COUNT] = {
        SCREEN_ELEMENT_FIELD_ITEM_LABEL_1, SCREEN_ELEMENT_FIELD_ITEM_LABEL_2,
        SCREEN_ELEMENT_FIELD_ITEM_LABEL_3, SCREEN_ELEMENT_FIELD_ITEM_LABEL_4,
    };
    int i;

    for (i = 0; i < WORLD_MAP_CHOICE_COUNT; i++) {
        commands[i] = labels[i];
    }
}

static inline WorldMapFieldCommands getWorldMapCursorCommands(void)
{
    WorldMapFieldCommands commands = {
        SCREEN_ELEMENT_FIELD_CURSOR_1, SCREEN_ELEMENT_FIELD_CURSOR_2,
        SCREEN_ELEMENT_FIELD_CURSOR_3, SCREEN_ELEMENT_FIELD_CURSOR_4,
    };
    return commands;
}

static inline WorldMapFieldCommands getWorldMapHighlightCommands(void)
{
    WorldMapFieldCommands commands = {
        SCREEN_ELEMENT_FIELD_HIGHLIGHT_1, SCREEN_ELEMENT_FIELD_HIGHLIGHT_2,
        SCREEN_ELEMENT_FIELD_HIGHLIGHT_3, SCREEN_ELEMENT_FIELD_HIGHLIGHT_4,
    };
    return commands;
}

static inline WorldMapFieldList *getFieldList(MenuWindow *window)
{
    return window->values[MENU_VALUE_SLOT_0].pointer;
}

u32 GetModelID__8WorldMapFl(u32 modelId)
{
    u32 model = runWorldMapSelection();

    worldMapSelectionResult = model;
    return model;
}

u32 GetNpcID__8WorldMapFl(u32 fieldId, u32 npcId, Trainer *trainer)
{
    selectedFieldIndex = fieldId;
    selectedTrainer = trainer;
    worldMapSelectionPending = 0;
    worldMapNpcId = npcId;
    return runWorldMapSelection();
}

#pragma peephole off

u16 setWorldMapFieldSelection(PocketFieldMode mode, s32 *resultOut, GamedataSaveBios *fieldData)
{
    s32 result = 0;

    if (mode == POCKET_FIELD_MODE_BATTLE_DISK) {
        fieldPokemonData = (BattleDiskFieldData *)fieldData;
        selectedTrainer = (Trainer *)gamedatasaveBiosGetplaydata(fieldData);
        result = *resultOut;

        pocketItemResult = result;
        if (result < 0 || result >= kPocketResultLimit) {
            pocketItemResult = 0;
        }
    } else {
        fieldPokemonData = 0;
        selectedTrainer = (Trainer *)fieldData;
        pocketItemResult = -1;
    }

    selectedFieldIndex = mode;
    worldMapSelectionPending = 1;
    GSflagSet(kSelectionMenuModeFlag, kFieldSelectionMenuMode);
    requestFloorOpen(ROOM_POKEMON_MENU);
    setFloorTransitionScripts(0, 0);
    waitFrame();

    if (worldMapSelectionResult == 0) {
        return 0;
    }
    if (resultOut != 0) {
        *resultOut = pocketItemResult;
    }
    return worldMapSelectionResult;
}

u8 getWorldMapFieldMode(void)
{
    return worldMapFieldMode;
}

s32 takeWorldMapSlotValue(s32 id)
{
    s32 i;
    s32 value = -1;

    for (i = 0; i < worldMapSlotValues.count; i++) {
        if (worldMapSlotValues.slots[i].id == (u16)id) {
            value = worldMapSlotValues.slots[i].value;
            break;
        }
    }
    worldMapSlotValues.count = 0;
    return value;
}

void addWorldMapSlotValue(s32 id, s32 value)
{
    if (worldMapSlotValues.count < WORLD_MAP_SLOT_COUNT) {
        worldMapSlotValues.slots[worldMapSlotValues.count].id = (u16)id;
        worldMapSlotValues.slots[worldMapSlotValues.count].value = value;
        worldMapSlotValues.count++;
    }
}

int refreshWorldMapCommandAlpha(MenuWindow *window, FloorCommandEntry *entry)
{
    WorldMapFieldList *list = getFieldList(window);
    s32 index;
    u8 available;
    s32 selection = window->cursor.pos.row;
    s32 count = list->count;
    WorldMapFieldCommands commands = getWorldMapHighlightCommands();
    index = selection + (WORLD_MAP_CHOICE_COUNT - count);

    if (index < 0 || index >= WORLD_MAP_CHOICE_COUNT) {
        return 0;
    }

    if (entry->command == commands.ids[index]) {
        available = 1;
    } else {
        available = 0;
    }
    floorCommandSetAvailable(entry, available);
    if (available) {
        entry->data.visual.alpha = (u8)(255.0f * (1.0f - worldMapSelectionEffectPhase));
    }
    return 0;
}

int refreshWorldMapCommandAvailability(MenuWindow *window, FloorCommandEntry *entry)
{
    WorldMapFieldCommands commands = getWorldMapCursorCommands();
    s32 index;
    u8 available;

    index = window->cursor.pos.row + (WORLD_MAP_CHOICE_COUNT - getFieldList(window)->count);

    if (index < 0 || index >= WORLD_MAP_CHOICE_COUNT) {
        return 0;
    }

    if (entry->command == commands.ids[index]) {
        available = 1;
    } else {
        available = 0;
    }
    floorCommandSetAvailable(entry, available);
    return 0;
}

int showWorldMapPocketItemCount(MenuWindow *window, FloorCommandEntry *entry)
{
    WorldMapFieldList *list = getFieldList(window);
    ScreenElementId commands[WORLD_MAP_CHOICE_COUNT];
    s32 position;
    MessageId messageId;
    u16 stackLimit;
    s32 total;
    s32 i;
    PocketItem *pocket;
    u16 itemId;
    u16 *field;
    s16 width;
    u16 itemCount;

    loadWorldMapItemLabelCommands(commands);
    for (position = 0; position < WORLD_MAP_CHOICE_COUNT; position++) {
        if (entry->command == commands[position]) {
            break;
        }
    }

    position -= WORLD_MAP_CHOICE_COUNT - list->count;
    if (position < 0 || position >= list->count) {
        return 0;
    }
    field = &list->fields[position];
    messageId = (*field == 0)
        ? MESSAGE_ID_CANCEL
        : getItemNameMessage(getItemDataById(*field));
    drawMessage(0, 0, -1, messageId);
    if (*field != 0) {
        getTrainerPocket(0,
            getItemKind(getItemDataById(*field)),
            0, &stackLimit, 0, 0);
        setMessageVariable(MESSAGE_VARIABLE_NUMBER, stackLimit);

        width = (s16)(measureMessage(MESSAGE_ID_POCKET_COUNT) >> 16);
        width += (s16)(measureMessage(MESSAGE_ID_POCKET_STACK_LIMIT) >> 16);
        drawMessage(kPocketItemCountRightX - width, 0, -1, MESSAGE_ID_POCKET_STACK_LIMIT);

        total = 0;
        itemId = *field;
        pocket = getTrainerPocket(0,
            getItemKind(getItemDataById(itemId)),
            &itemCount, 0, 0, 0);

        for (i = 0; i < itemCount; i++, pocket++) {
            if (isPocketItemValid(pocket) == 0) {
                continue;
            }
            if (getItemField(pocket, 0, ITEM_FIELD_POCKET_ITEM_ID, 0) != itemId) {
                continue;
            }
            total += getPocketItemCount(pocket);
        }

        setMessageVariable(MESSAGE_VARIABLE_NUMBER, total);
        drawMessage(kPocketItemCountRightX -
            (s16)(measureMessage(MESSAGE_ID_POCKET_COUNT) >> 16),
            0, -1, MESSAGE_ID_POCKET_COUNT);
    }
    return 0;
}

int storeWorldMapFieldSelection(MenuWindow *window, FloorCommandEntry *entry)
{
    entry->data.value = getFieldList(window)->selectedField;
    return 0;
}

int adjustWorldMapCommandOffsets(MenuWindow *window, FloorCommandEntry *entry)
{
    WorldMapFieldList *list = getFieldList(window);
    s32 i;
    s32 count;
    s32 shift;

    if (entry->command != SCREEN_ELEMENT_FIELD_PANEL) {
        entry->data.value = list->selectedField;
    }

    count = list->count;
    if (count < WORLD_MAP_CHOICE_COUNT) {
        for (i = 0; i < WORLD_MAP_COMMAND_OFFSET_COUNT; i++) {
            if (worldMapCommandOffsets[i].command == entry->command) {
                break;
            }
        }

        if (i < WORLD_MAP_COMMAND_OFFSET_COUNT) {
            shift = (WORLD_MAP_CHOICE_COUNT - count) * kFieldRowHeight;
            entry->offsetA = worldMapCommandOffsets[i].offsetA + shift;
            if (worldMapCommandOffsets[i].adjustOffsetB != 0) {
                entry->textY = worldMapCommandOffsets[i].offsetB - shift;
            }
        }
    }

    return 0;
}

int handleWorldMapSelectionInput(MenuWindow *window)
{
    WorldMapFieldList *list = getFieldList(window);
    const DbgMenuInput *input = dbgMenuGetInput();
    s32 count = list->count;
    s32 next;

    if ((input->held & DBG_MENU_BUTTON_DOWN) != 0) {
        next = window->cursor.pos.row + 1;
        if (next >= count) {
            next = count - 1;
        }
        window->cursor.pos.row = next;
    }
    if ((input->held & DBG_MENU_BUTTON_UP) != 0) {
        next = window->cursor.pos.row - 1;
        if (next < 0) {
            next = 0;
        }
        window->cursor.pos.row = next;
    }
    return 0;
}

int updateWorldMapSelectionEffect(MenuWindow *window)
{
    switch (window->mode) {
    case MENU_WINDOW_MODE_CREATE:
        if (window->actionDone == 0) {
            setScreenObjectMotion(SCREEN_OBJECT_WORLD_MAP_SELECTION, SCREEN_MOTION_MENU_SLIDE_IN);
            worldMapSelectionEffectPhase = 0.0f;
            window->actionDone = 1;
        }
        break;
    case MENU_WINDOW_MODE_ACTIVE:
        worldMapSelectionEffectPhase += 1.0f / 30.0f;
        if (worldMapSelectionEffectPhase > 1.0f) {
            worldMapSelectionEffectPhase = 0.0f;
        }
        break;
    case MENU_WINDOW_MODE_SUBMENU:
        if (window->actionDone == 0) {
            setScreenObjectMotion(SCREEN_OBJECT_WORLD_MAP_SELECTION, SCREEN_MOTION_MENU_SLIDE_OUT);
            window->actionDone = 1;
        }
        break;
    }
    return 0;
}
