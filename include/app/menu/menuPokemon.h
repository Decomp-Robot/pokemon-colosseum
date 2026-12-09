#ifndef APP_MENU_MENUPOKEMON_H
#define APP_MENU_MENUPOKEMON_H

#include "pokemon/types.h"

typedef enum MenuNumberFormat {
    MENU_NUMBER_SIGNED_DECIMAL,
    MENU_NUMBER_UNSIGNED_DECIMAL,
    MENU_NUMBER_UNSIGNED_HEXADECIMAL,
} MenuNumberFormat;

u8 menuInputNumber(int initialValue, u32 *value);
u8 menuInputNumberEx(int initialValue, int *value, u8 format, u16 x, u16 y, u8 closeAfter);

u8 menuPokemonSelect(u32 initial, int *selection, char *(*getName)(u32 index));
void menuPokemonSelectClose(void);

extern u32 *pokemonSelectionCountPtr;

#endif
