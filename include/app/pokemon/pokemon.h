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
u8 pokemonIsValid(Pokemon *pokemon);

#ifdef __cplusplus
}
#endif

#endif
