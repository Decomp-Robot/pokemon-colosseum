#ifndef APP_FIGHT_FIGHTAIDATA_H
#define APP_FIGHT_FIGHTAIDATA_H

#include "app/pokemon/battleDisk.h"

#define FIGHT_AI_MOVE_LIST_CAPACITY 10

u16 fightAiDataCollectPokemonMoves(BattleDiskFieldData *fieldData, BattlePokemon *pokemon,
                                   u16 moves[FIGHT_AI_MOVE_LIST_CAPACITY], s16 moveSlots[FIGHT_AI_MOVE_LIST_CAPACITY],
                                   u8 usableOnly);
u8 fightAiDataPokemonHasRefreshableStatus(BattleDiskFieldData *fieldData, BattlePokemon *pokemon);
u8 fightAiDataIsPokemonFreeOfMajorStatus(BattleDiskFieldData *fieldData, BattlePokemon *pokemon);
u16 fightAiDataGetPokemonMaxHp(BattleDiskFieldData *fieldData, BattlePokemon *pokemon);
u16 fightAiDataGetPokemonCurrentHp(BattleDiskFieldData *fieldData, BattlePokemon *pokemon);
u8 fightAiDataGetPokemonStatus(BattleDiskFieldData *fieldData, BattlePokemon *pokemon,
                              StatusDescriptor statusDescriptor);
u8 fightAiDataPokemonHasAbility(BattleDiskFieldData *fieldData, BattlePokemon *pokemon, u16 abilityId);

#endif
