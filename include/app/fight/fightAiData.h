#ifndef APP_FIGHT_FIGHTAIDATA_H
#define APP_FIGHT_FIGHTAIDATA_H

#include "app/pokemon/battleDisk.h"

/* Value the AI data of a fight reports for one of its Pokemon. */
u8 zz_fight_ai_data_get_pokemon_value(void *fight, void *pokemon);
u16 fightAiDataGetPokemonMaxHp(BattleDiskFieldData *fieldData, BattlePokemon *pokemon);
u8 fightAiDataGetPokemonStatus(BattleDiskFieldData *fieldData, BattlePokemon *pokemon,
                                  StatusDescriptor statusDescriptor);

#endif
