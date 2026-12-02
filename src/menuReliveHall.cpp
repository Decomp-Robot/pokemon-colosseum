#include "app/menu/menuReliveHall.h"

#include "app/floor/floorEvent.h"
#include "app/menu/debugMenu.h"
#include "app/menu/menuWindow.h"

static const int kReliveHallPokemonCount = 6;

void menuReliveHallPokemonSelect(MenuWindow *window)
{
    if (window->cursor.pos.row < kReliveHallPokemonCount) {
        int selected = window->cursor.pos.row;

        if (dbgMenuGetInput()->pressed & DBG_MENU_BUTTON_A &&
            !reliveHallIsPokemonAvailable(selected)) {
            soundPlay(SOUND_ERROR);
            return;
        }
    }

    menuWindowSetChanged(window);
}
