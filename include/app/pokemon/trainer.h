#ifndef APP_POKEMON_TRAINER_H
#define APP_POKEMON_TRAINER_H

#include "app/pokemon/pokemon.h"

#define TRAINER_PARTY_CAPACITY 6

typedef struct Trainer Trainer;
typedef struct TrainerParty TrainerParty;

typedef enum TrainerDataKind {
    TRAINER_DATA_SELF,
    TRAINER_DATA_UNK_1,
    TRAINER_DATA_PARTY,
    TRAINER_DATA_UNK_3,
    TRAINER_DATA_FLAGS_LEVEL_0,
    TRAINER_DATA_FLAGS_LEVEL_1,
    TRAINER_DATA_FLAGS_LEVEL_2,
    TRAINER_DATA_FLAGS_LEVEL_0_WORD_COUNT,
    TRAINER_DATA_FLAGS_LEVEL_1_WORD_COUNT,
    TRAINER_DATA_FLAGS_LEVEL_2_WORD_COUNT,
    TRAINER_DATA_UNK_10,
    TRAINER_DATA_BATTLE_POKEMON_REPORT,
    TRAINER_DATA_UNK_12,
    TRAINER_DATA_UNK_13,
    TRAINER_DATA_UNK_14,
    TRAINER_DATA_UNK_15,
    TRAINER_DATA_UNK_16,
} TrainerDataKind;

typedef enum PokemonTrainerReferenceField {
    POKEMON_TRAINER_REFERENCE_NONE,
    POKEMON_TRAINER_REFERENCE_ADDRESS,
    POKEMON_TRAINER_REFERENCE_UNK2,
    POKEMON_TRAINER_REFERENCE_UNK3,
    POKEMON_TRAINER_REFERENCE_UNK4,
    POKEMON_TRAINER_REFERENCE_UNK5,
    POKEMON_TRAINER_REFERENCE_UNK6,
} PokemonTrainerReferenceField;

typedef enum TrainerValueKind {
    TRAINER_VALUE_UNK_0,
    TRAINER_VALUE_UNK_1,
    TRAINER_VALUE_UNK_2,
    TRAINER_VALUE_PARTY_POKEMON,
    TRAINER_VALUE_UNK_4,
    TRAINER_VALUE_UNK_5,
    TRAINER_VALUE_UNK_6,
    TRAINER_VALUE_UNK_7,
    TRAINER_VALUE_UNK_8,
    TRAINER_VALUE_UNK_9,
    TRAINER_VALUE_UNK_10,
    TRAINER_VALUE_UNK_11,
    TRAINER_VALUE_UNK_12,
    TRAINER_VALUE_UNK_13,
    TRAINER_VALUE_UNK_14,
    TRAINER_VALUE_UNK_15,
    TRAINER_VALUE_UNK_16,
    TRAINER_VALUE_UNK_17,
    TRAINER_VALUE_UNK_18,
    TRAINER_VALUE_UNK_19,
    TRAINER_VALUE_UNK_20,
    TRAINER_VALUE_UNK_21,
    TRAINER_VALUE_UNK_22,
    TRAINER_VALUE_UNK_23,
    TRAINER_VALUE_UNK_24,
    TRAINER_VALUE_UNK_25,
} TrainerValueKind;

#ifdef __cplusplus
extern "C" {
#endif

const PokemonTrainerReference *pokemonTrainerReferenceGetValue(const PokemonTrainerReference *reference,
                                                             PokemonTrainerReferenceField field);

extern Trainer *selectedTrainer;

void *trainerGetData(Trainer *trainer, u16 dataKind);
Pokemon *trainerPartyGetPokemon(TrainerParty *party, u16 slot);
u32 getTrainerValueAtIndex(Trainer *trainer, TrainerValueKind kind, int index);

#ifdef __cplusplus
}
#endif

#endif
