#include "GSAPI/GSgfx/GSgfx.h"
#include "app/floor/floor.h"
#include "app/task/task.h"
#include "gamedata/gsFlag.h"

static const u32 kSelectionMenuModeFlag = 1;
static const u32 kPokemonMenuMode = 1;

typedef struct PokemonMenuState {
    u8 mode;
    u8 flags;
    u8 dispatch;
    u8 transition;
    signed char itemMode;
    signed char field5;
    signed char field6;
    signed char field7;
    u32 field8;
    u32 selectionId;
    u8 source;
    u8 destination;
    u16 index;
    u8 field14;
    u8 field15;
    u32 fightData;
    u32 result;
} PokemonMenuState;

extern PokemonMenuState menuPokemonState;

enum PokemonMenuMode {
    MENU_MODE_UNK_0,
    MENU_MODE_UNK_1,
    MENU_MODE_FIGHT,
    MENU_MODE_UNK_3,
    MENU_MODE_UNK_4,
    MENU_MODE_GIVE_ITEM,
    MENU_MODE_UNK_6,
    MENU_MODE_UNK_7,
};

enum PokemonMenuDispatch {
    MENU_DISPATCH_DIRECT,
    MENU_DISPATCH_FLOOR,
};

enum PokemonMenuTransition {
    MENU_TRANSITION_PLAIN,
    MENU_TRANSITION_KEEP_SCRIPTS,
    MENU_TRANSITION_FADE,
};

extern const float menuPokemonFadeFrames;

extern void fadeOut(float duration);
extern void fadeIn(float duration);
extern void menuPokemonMain(u8 mode, u32 index, u32 selectionId);

extern int menuPokemonOpenCommon(u8 mode, u8 source, u8 destination, u16 index, u32 selectionId, u8 flags);

int menuPokemonOpenCommon(u8 mode, u8 source, u8 destination, u16 index, u32 selectionId, u8 flags)
{
    menuPokemonState.mode = mode;
    menuPokemonState.source = source;
    menuPokemonState.destination = destination;
    menuPokemonState.index = index;
    menuPokemonState.selectionId = selectionId;
    menuPokemonState.flags = flags;
    menuPokemonState.result = 0;
    menuPokemonState.field15 = 1;

    switch (menuPokemonState.mode) {
    case MENU_MODE_FIGHT:
    case MENU_MODE_UNK_4:
        menuPokemonState.field8 = 1;
        break;
    default:
        menuPokemonState.field8 = 0;
        break;
    }

    switch (menuPokemonState.mode) {
    case MENU_MODE_UNK_3:
    case MENU_MODE_UNK_4:
    case MENU_MODE_GIVE_ITEM:
        menuPokemonState.dispatch = MENU_DISPATCH_DIRECT;
        menuPokemonState.transition = MENU_TRANSITION_PLAIN;
        break;
    case MENU_MODE_UNK_1:
        menuPokemonState.dispatch = MENU_DISPATCH_FLOOR;
        menuPokemonState.transition = MENU_TRANSITION_PLAIN;
        break;
    case MENU_MODE_FIGHT:
        menuPokemonState.dispatch = MENU_DISPATCH_FLOOR;
        menuPokemonState.transition = MENU_TRANSITION_KEEP_SCRIPTS;
        if (index == 0) {
            menuPokemonState.field15 = 0;
        }
        /* fall through */
    case MENU_MODE_UNK_6:
    case MENU_MODE_UNK_7:
    default:
        fadeOut(menuPokemonFadeFrames / GSgfxGetFrameRate());
        menuPokemonState.dispatch = MENU_DISPATCH_FLOOR;
        menuPokemonState.transition = MENU_TRANSITION_FADE;
        break;
    }

    if (menuPokemonState.dispatch == MENU_DISPATCH_FLOOR) {
        GSflagSet(kSelectionMenuModeFlag, kPokemonMenuMode);
        requestFloorOpen(ROOM_POKEMON_MENU);
        if (menuPokemonState.transition != MENU_TRANSITION_KEEP_SCRIPTS) {
            setFloorTransitionScripts(0, 0);
        }
        waitFrame();
        if (menuPokemonState.transition == MENU_TRANSITION_FADE) {
            fadeIn(menuPokemonFadeFrames / GSgfxGetFrameRate());
        }
    } else {
        menuPokemonMain(mode, index, selectionId);
    }

    menuPokemonState.itemMode = 1;
    return menuPokemonState.result;
}

int menuPokemonOpenItemGive(u8 item, u8 from, u16 count, u32 data)
{
    menuPokemonState.itemMode = 1;
    return menuPokemonOpenCommon(MENU_MODE_GIVE_ITEM, item, from, count, data, 1);
}

int menuPokemonOpenItemUse(u8 mode, u8 useFlag, u16 item, u32 data)
{
    menuPokemonState.itemMode = 1;
    return menuPokemonOpenCommon(mode, 0, 0, item, data, useFlag);
}

int menuPokemonOpenFight(u8 battleKind, u8 slot, u32 pokemon, u32 data)
{
    if (battleKind == 1) {
        menuPokemonState.itemMode = 0;
    } else {
        menuPokemonState.itemMode = 1;
    }
    menuPokemonState.fightData = data;
    return menuPokemonOpenCommon(MENU_MODE_FIGHT, 0, 0, slot, pokemon, 1);
}

int menuPokemonOpen(u8 mode, u16 source, u32 index)
{
    menuPokemonState.itemMode = 1;
    return menuPokemonOpenCommon(mode, 0, 0, source, index, 1);
}
