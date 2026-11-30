#ifndef APP_MENU_DEBUGMENU_H
#define APP_MENU_DEBUGMENU_H

#include "app/menu/menuWindow.h"

struct BattlePokemon;
struct FloorCommandEntry;

typedef struct DbgMenuLogEntry {
    const u16 *moveName;
    const u16 *typeName;
    u16 typeIconId;
    u8 maxPP;
    u8 currentPP;
} DbgMenuLogEntry;

typedef struct DbgMenuLog {
    const u16 *pokemonName;
    DbgMenuLogEntry moves[4];
    u8 unk_34[12];
    struct BattlePokemon *battler;
    u8 canEvolve;
} DbgMenuLog;

typedef enum DbgMenuEvolveResult {
    DBG_MENU_EVOLVE_RESULT_NONE = -1,
    DBG_MENU_EVOLVE_RESULT_SELECT = 0,
    DBG_MENU_EVOLVE_RESULT_BACK = 2,
    DBG_MENU_EVOLVE_RESULT_EXIT = 3,
} DbgMenuEvolveResult;

typedef enum DbgMenuButton {
    DBG_MENU_BUTTON_UP = 1 << 0,
    DBG_MENU_BUTTON_DOWN = 1 << 1,
    DBG_MENU_BUTTON_LEFT = 1 << 2,
    DBG_MENU_BUTTON_RIGHT = 1 << 3,
    DBG_MENU_BUTTON_A = 1 << 4,
    DBG_MENU_BUTTON_B = 1 << 5,
    DBG_MENU_BUTTON_X = 1 << 6,
    DBG_MENU_BUTTON_Y = 1 << 7,
    DBG_MENU_BUTTON_Z = 1 << 8,
    DBG_MENU_BUTTON_L = 1 << 9,
    DBG_MENU_BUTTON_R = 1 << 10,
    DBG_MENU_BUTTON_START = 1 << 11,
} DbgMenuButton;

typedef struct DbgMenuInput {
    u8 reserved0[4];
    u16 pressed;
    u16 held;
    u8 reserved1[18];
} DbgMenuInput;

#ifdef __cplusplus
extern "C" {
#endif

void *dbgMenuAllocateRecord(MenuWindow *window, int size);
void *dbgMenuGetRecord(MenuWindow *window);
const DbgMenuInput *dbgMenuGetInput(void);

int dbgMenuEvolveItemCreate(MenuWindow *window);
void dbgMenuEvolveItemUpdate(MenuWindow *window);
int dbgMenuReliveItemCreate(MenuWindow *window);

void dbgMenuLogShow(MenuWindow *window, struct FloorCommandEntry *entry);

#ifdef __cplusplus
}
#endif

#endif
