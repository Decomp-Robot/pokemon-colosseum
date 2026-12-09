#include <libc/string.h>

#include "app/battle/battleData.h"
#include "app/menu/debugMenu.h"
#include "app/pokemon/pokemonEvolution.h"

#define DBG_MENU_EVOLVE_RECORD_SIZE 72

int dbgMenuEvolveItemCreate(MenuWindow *window)
{
    if (window->mode == MENU_WINDOW_MODE_CREATE) {
        void *record = dbgMenuAllocateRecord(window, DBG_MENU_EVOLVE_RECORD_SIZE);
        if (record != 0) {
            memcpy(record, window->values[MENU_VALUE_SLOT_0].pointer, DBG_MENU_EVOLVE_RECORD_SIZE);
        }
    }
    dbgMenuGetRecord(window);
    return 0;
}

static inline u8 dbgMenuEvolveItemCheck(void)
{
    if (pokemonEvolutionCheckAvailable(0) != 0) {
        if (pokemonEvolutionCheckSubject(0) == 1 && evolutionGetRefreshStatus() == 1) {
            return 1;
        }
        if (battleGetEndStatus() == BATTLE_END_UNK1) {
            return 1;
        }
    }
    return 0;
}

void dbgMenuEvolveItemUpdate(MenuWindow *window)
{
    DbgMenuButton buttons = dbgMenuGetInput()->pressed;
    DbgMenuEvolveResult result = DBG_MENU_EVOLVE_RESULT_NONE;

    if (buttons & DBG_MENU_BUTTON_A) {
        result = DBG_MENU_EVOLVE_RESULT_SELECT;
    } else if (buttons & DBG_MENU_BUTTON_B) {
        result = DBG_MENU_EVOLVE_RESULT_BACK;
    } else if (buttons & DBG_MENU_BUTTON_START) {
        result = DBG_MENU_EVOLVE_RESULT_EXIT;
    } else if (buttons & DBG_MENU_BUTTON_L) {
        window->changed = 1;
        window->refreshPending = 1;
        window->fixedSelection = DBG_MENU_EVOLVE_RESULT_NONE;
    }

    if (result >= DBG_MENU_EVOLVE_RESULT_SELECT) {
        window->changed = 1;
        window->fixedSelection = result;
    }

    if (dbgMenuEvolveItemCheck() != 0) {
        window->changed = 1;
        window->refreshPending = 1;
    }
}
