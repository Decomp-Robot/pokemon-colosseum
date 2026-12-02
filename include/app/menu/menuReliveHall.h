#ifndef APP_MENU_MENURELIVEHALL_H
#define APP_MENU_MENURELIVEHALL_H

#include "pokemon/types.h"

struct MenuWindow;

u8 reliveHallIsPokemonAvailable(int slot);
void menuReliveHallPokemonSelect(MenuWindow *window);

#endif
