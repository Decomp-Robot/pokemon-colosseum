#ifndef APP_POKEMON_TRAINERPOKEMON_H
#define APP_POKEMON_TRAINERPOKEMON_H

#include "app/battle/battleMove.h"
#include "app/item/itemData.h"
#include "app/pokemon/pokemon.h"

#define TRAINER_POKEMON_STAT_COUNT 6

typedef struct TrainerPokemonMoveSlot {
    u8 ppUps;
    u8 pad[3];
    MoveId moveId;
} TrainerPokemonMoveSlot;

typedef struct TrainerPokemon {
    u8 abilityIndex;
    u8 gender;
    u8 nature;
    u8 shadowId;
    u8 level;
    u8 unk_05[3];
    s16 happiness;
    u16 species;
    u16 catchBallId;
    u16 unk_0E;
    ItemId itemId;
    u32 nicknameMessageId;
    u8 unk_18[4];
    u8 individualValues[TRAINER_POKEMON_STAT_COUNT];
    s16 effortValues[TRAINER_POKEMON_STAT_COUNT];
    u8 unk_2E[2];
    TrainerPokemonMoveSlot moveSlots[MOVE_SLOT_COUNT];
} TrainerPokemon;

void trainerPokemonSetNature(TrainerPokemon *pokemon, s8 nature);
void trainerPokemonSetGender(TrainerPokemon *pokemon, s8 gender);
void trainerPokemonSetHappiness(TrainerPokemon *pokemon, s16 happiness);
void trainerPokemonSetMovePpUps(TrainerPokemon *pokemon, u8 slotIndex, u8 ppUps);
void trainerPokemonSetMoveId(TrainerPokemon *pokemon, u8 slotIndex, MoveId moveId);
void trainerPokemonSetItem(TrainerPokemon *pokemon, ItemId itemId);
void trainerPokemonSetSpecies(TrainerPokemon *pokemon, u16 species);
void trainerPokemonSetAbilityIndex(TrainerPokemon *pokemon, s8 abilityIndex);
void trainerPokemonSetShadowId(TrainerPokemon *pokemon, u8 shadowId);
void trainerPokemonSetCatchBallId(TrainerPokemon *pokemon, u16 catchBallId);
void trainerPokemonSetLevel(TrainerPokemon *pokemon, u8 level);
void trainerPokemonSetEffortValue(TrainerPokemon *pokemon, u8 statIndex, s16 effortValue);
void trainerPokemonSetIndividualValue(TrainerPokemon *pokemon, u8 index, s8 value);
void trainerPokemonSetNicknameMessageId(TrainerPokemon *pokemon, u32 nicknameMessageId);

s8 trainerPokemonGetNature(TrainerPokemon *pokemon);
s8 trainerPokemonGetGender(TrainerPokemon *pokemon);
s16 trainerPokemonGetHappiness(TrainerPokemon *pokemon);
u8 trainerPokemonGetMovePpUps(TrainerPokemon *pokemon, u8 slotIndex);
MoveId trainerPokemonGetMoveId(TrainerPokemon *pokemon, u8 slotIndex);
ItemId trainerPokemonGetItem(TrainerPokemon *pokemon);
u16 trainerPokemonGetSpecies(TrainerPokemon *pokemon);
s8 trainerPokemonGetAbilityIndex(TrainerPokemon *pokemon);
u8 trainerPokemonGetShadowId(TrainerPokemon *pokemon);
u16 trainerPokemonGetCatchBallId(TrainerPokemon *pokemon);
u8 trainerPokemonGetLevel(TrainerPokemon *pokemon);
s16 trainerPokemonGetEffortValue(TrainerPokemon *pokemon, u8 statIndex);
s8 trainerPokemonGetIndividualValue(TrainerPokemon *pokemon, u8 index);
u32 trainerPokemonGetNicknameMessageId(TrainerPokemon *pokemon);

#endif
