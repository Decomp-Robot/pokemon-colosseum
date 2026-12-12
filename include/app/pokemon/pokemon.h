#ifndef APP_POKEMON_POKEMON_H
#define APP_POKEMON_POKEMON_H

#include "pokemon/types.h"

/* Gender of a Pokemon record, as reported by its gender accessor. */
typedef enum PokemonGender {
    POKEMON_GENDER_MALE,
    POKEMON_GENDER_FEMALE,
    POKEMON_GENDER_GENDERLESS,
    POKEMON_GENDER_UNKNOWN = 255,
} PokemonGender;

/*
 * A Pokemon record is 312 bytes. The record holds everything the game knows
 * about one Pokemon; its fields are read through the accessors of the
 * Pokemon modules.
 */
typedef struct Pokemon {
    u8 data[312];
} Pokemon;

typedef struct PokemonTrainerReference PokemonTrainerReference;

typedef enum PokemonMoveSlot {
    MOVE_SLOT_1,
    MOVE_SLOT_2,
    MOVE_SLOT_3,
    MOVE_SLOT_4,
    MOVE_SLOT_COUNT,
} PokemonMoveSlot;

typedef enum PokemonAbilitySlot {
    POKEMON_ABILITY_SLOT_FIRST,
    POKEMON_ABILITY_SLOT_SECOND,
} PokemonAbilitySlot;

typedef enum PokemonHeldItemOperation {
    POKEMON_ITEM_REMOVE_HELD_ITEM,
    POKEMON_ITEM_GIVE_HELD_ITEM,
} PokemonHeldItemOperation;

typedef enum PokemonMarking {
    POKEMON_MARKING_CIRCLE = 1 << 0,
    POKEMON_MARKING_SQUARE = 1 << 1,
    POKEMON_MARKING_TRIANGLE = 1 << 2,
    POKEMON_MARKING_HEART = 1 << 3,
} PokemonMarking;

#ifdef __cplusplus
extern "C" {
#endif

u16 getPokemonSpeciesId(Pokemon *pokemon);
u8 getPokemonLevel(Pokemon *pokemon);
u8 getPokemonGender(Pokemon *pokemon);
u16 getPokemonHeldItemId(Pokemon *pokemon);
u16 pokemonGetAbilityId(Pokemon *pokemon);
u8 getPokemonMarkings(Pokemon *pokemon);

extern u32 genderCount;

void pokemonInit(Pokemon *pokemon);
void pokemonGenerateWithLevel(Pokemon *pokemon, u16 species, u8 level,
                              const PokemonTrainerReference *trainerReference);
void pokemonSetOriginInfo(Pokemon *pokemon, u32 metLocation, u8 metLevel, u16 ball,
                          u8 otGender, u32 otId, const u16 *otName);
u32 pokemonGeneratePersonality(Pokemon *pokemon, s8 gender, s8 nature, s8 shiny, u32 trainerId);
u8 pokemonIsShiny(Pokemon *pokemon);
void pokemonSetAbilitySlot(Pokemon *pokemon, PokemonAbilitySlot slot);
void pokemonSetExperienceAndRecalculateStats(Pokemon *pokemon, u32 experience);
u32 pokemonGetExperienceForCurrentLevel(Pokemon *pokemon);
u16 pokemonGiveOrTakeHeldItem(Pokemon *pokemon, u16 itemId, PokemonHeldItemOperation operation);
u8 pokemonHasMoveInSlot(Pokemon *pokemon, PokemonMoveSlot slot);
u8 pokemonGetMoveMaxPP(Pokemon *pokemon, PokemonMoveSlot slot);
void pokemonSetMoveInSlot(Pokemon *pokemon, PokemonMoveSlot slot, u16 moveId);
void pokemonClearMoveSlot(Pokemon *pokemon, PokemonMoveSlot slot);
u8 pokemonIsShadow(Pokemon *pokemon);
void clearPokemonShadowState(Pokemon *pokemon);
void initializePokemonShadowState(Pokemon *pokemon, u16 shadowId);
u8 pokemonIsValid(Pokemon *pokemon);

#ifdef __cplusplus
}
#endif

#endif
