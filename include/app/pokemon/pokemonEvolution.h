#ifndef APP_POKEMON_POKEMONEVOLUTION_H
#define APP_POKEMON_POKEMONEVOLUTION_H

#include "app/battle/battleData.h"
#include "pokemon/types.h"

#ifdef __cplusplus
extern "C" {
#endif

u8 pokemonEvolutionCheckAvailable(void *context);
u8 battleHasCommandTimeLimit(BattleData *battle);
u8 evolutionGetRefreshStatus(void);

#ifdef __cplusplus
}
#endif

#endif
