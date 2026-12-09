#ifndef APP_BATTLE_BATTLEDISPLAY_H
#define APP_BATTLE_BATTLEDISPLAY_H

#include "pokemon/types.h"

struct BattleDiskFieldData;
struct BattlePokemon;
struct PokemonModel;

#ifdef __cplusplus
extern "C" {
#endif

void battleGridReplacePokemon(struct PokemonModel *oldModel, struct PokemonModel *newModel);
void battleGridLayoutPokemon(void);
int battlePokemonRefreshDisplay(struct BattlePokemon *pokemon, u16 battleStyle, u8 showStatus);
int battleTrainerRefreshDisplay(struct BattleDiskFieldData *trainer, u16 battleStyle);

#ifdef __cplusplus
}
#endif

#endif
