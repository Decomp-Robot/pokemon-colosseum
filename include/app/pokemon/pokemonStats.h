#ifndef APP_POKEMON_POKEMONSTATS_H
#define APP_POKEMON_POKEMONSTATS_H

#include "pokemon/types.h"

typedef struct PokemonStats PokemonStats;

#ifdef __cplusplus
extern "C" {
#endif

extern u32 *speciesCountPtr;
extern u32 *natureCountPtr;
extern u32 *shadowIdLimitPtr;

PokemonStats *getPokemonStatsBySpecies(u16 speciesId);
u32 getPokemonSpeciesNameMessage(const PokemonStats *stats);

u16 pokemonStats_GetSpeciesEvolutionWithIndex(const PokemonStats *stats, u16 index);
u16 pokemonStats_GetConditionEvolutionWithIndex(const PokemonStats *stats, u16 index);
u8 pokemonStats_GetMethodEvolutionWithIndex(const PokemonStats *stats, u16 index);

#ifdef __cplusplus
}
#endif

#endif
