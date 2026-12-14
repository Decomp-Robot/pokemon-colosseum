#include "app/pokemon/trainerPokemon.h"

static inline TrainerPokemonMoveSlot *getMoveSlot(TrainerPokemon *pokemon, u8 slotIndex)
{
    if (pokemon == 0) {
        return 0;
    }
    if (slotIndex >= MOVE_SLOT_COUNT) {
        return 0;
    }
    return &pokemon->moveSlots[slotIndex];
}

void trainerPokemonSetNature(TrainerPokemon *pokemon, s8 nature)
{
    if (pokemon == 0) {
        return;
    }
    pokemon->nature = nature;
}

void trainerPokemonSetGender(TrainerPokemon *pokemon, s8 gender)
{
    if (pokemon == 0) {
        return;
    }
    pokemon->gender = gender;
}

void trainerPokemonSetHappiness(TrainerPokemon *pokemon, s16 happiness)
{
    if (pokemon == 0) {
        return;
    }
    pokemon->happiness = happiness;
}

void trainerPokemonSetMovePpUps(TrainerPokemon *pokemon, u8 slotIndex, u8 ppUps)
{
    TrainerPokemonMoveSlot *slot;

    slot = getMoveSlot(pokemon, slotIndex);
    if (slot == 0) {
        return;
    }
    slot->ppUps = ppUps;
}

void trainerPokemonSetMoveId(TrainerPokemon *pokemon, u8 slotIndex, MoveId moveId)
{
    TrainerPokemonMoveSlot *slot;

    slot = getMoveSlot(pokemon, slotIndex);
    if (slot == 0) {
        return;
    }
    slot->moveId = moveId;
}

void trainerPokemonSetItem(TrainerPokemon *pokemon, ItemId itemId)
{
    if (pokemon == 0) {
        return;
    }
    pokemon->itemId = itemId;
}

void trainerPokemonSetSpecies(TrainerPokemon *pokemon, u16 species)
{
    if (pokemon == 0) {
        return;
    }
    pokemon->species = species;
}

void trainerPokemonSetAbilityIndex(TrainerPokemon *pokemon, s8 abilityIndex)
{
    if (pokemon == 0) {
        return;
    }
    pokemon->abilityIndex = abilityIndex;
}

void trainerPokemonSetShadowId(TrainerPokemon *pokemon, u8 shadowId)
{
    if (pokemon == 0) {
        return;
    }
    pokemon->shadowId = shadowId;
}

void trainerPokemonSetCatchBallId(TrainerPokemon *pokemon, u16 catchBallId)
{
    if (pokemon == 0) {
        return;
    }
    pokemon->catchBallId = catchBallId;
}

void trainerPokemonSetLevel(TrainerPokemon *pokemon, u8 level)
{
    if (pokemon == 0) {
        return;
    }
    pokemon->level = level;
}

void trainerPokemonSetEffortValue(TrainerPokemon *pokemon, u8 statIndex, s16 effortValue)
{
    if (pokemon == 0) {
        return;
    }
    if (statIndex >= TRAINER_POKEMON_STAT_COUNT) {
        return;
    }
    pokemon->effortValues[statIndex] = effortValue;
}

void trainerPokemonSetIndividualValue(TrainerPokemon *pokemon, u8 index, s8 value)
{
    if (pokemon == 0) {
        return;
    }
    if (index >= TRAINER_POKEMON_STAT_COUNT) {
        return;
    }
    pokemon->individualValues[index] = value;
}

void trainerPokemonSetNicknameMessageId(TrainerPokemon *pokemon, u32 nicknameMessageId)
{
    if (pokemon == 0) {
        return;
    }
    pokemon->nicknameMessageId = nicknameMessageId;
}

s8 trainerPokemonGetNature(TrainerPokemon *pokemon)
{
    if (pokemon == 0) {
        return -1;
    }
    return pokemon->nature;
}

s8 trainerPokemonGetGender(TrainerPokemon *pokemon)
{
    if (pokemon == 0) {
        return -1;
    }
    return pokemon->gender;
}

s16 trainerPokemonGetHappiness(TrainerPokemon *pokemon)
{
    if (pokemon == 0) {
        return -1;
    }
    return pokemon->happiness;
}

u8 trainerPokemonGetMovePpUps(TrainerPokemon *pokemon, u8 slotIndex)
{
    TrainerPokemonMoveSlot *slot;

    slot = getMoveSlot(pokemon, slotIndex);
    if (slot == 0) {
        return 0;
    }
    return slot->ppUps;
}

MoveId trainerPokemonGetMoveId(TrainerPokemon *pokemon, u8 slotIndex)
{
    TrainerPokemonMoveSlot *slot;

    slot = getMoveSlot(pokemon, slotIndex);
    if (slot == 0) {
        return -1;
    }
    return slot->moveId;
}

ItemId trainerPokemonGetItem(TrainerPokemon *pokemon)
{
    if (pokemon == 0) {
        return -1;
    }
    return pokemon->itemId;
}

u16 trainerPokemonGetSpecies(TrainerPokemon *pokemon)
{
    if (pokemon == 0) {
        return 0;
    }
    return pokemon->species;
}

s8 trainerPokemonGetAbilityIndex(TrainerPokemon *pokemon)
{
    if (pokemon == 0) {
        return -1;
    }
    return pokemon->abilityIndex;
}

u8 trainerPokemonGetShadowId(TrainerPokemon *pokemon)
{
    if (pokemon == 0) {
        return 0;
    }
    return pokemon->shadowId;
}

u16 trainerPokemonGetCatchBallId(TrainerPokemon *pokemon)
{
    if (pokemon == 0) {
        return 0;
    }
    return pokemon->catchBallId;
}

u8 trainerPokemonGetLevel(TrainerPokemon *pokemon)
{
    if (pokemon == 0) {
        return 0;
    }
    return pokemon->level;
}

s16 trainerPokemonGetEffortValue(TrainerPokemon *pokemon, u8 statIndex)
{
    if (pokemon == 0) {
        return -1;
    }
    if (statIndex >= TRAINER_POKEMON_STAT_COUNT) {
        return -1;
    }
    return pokemon->effortValues[statIndex];
}

s8 trainerPokemonGetIndividualValue(TrainerPokemon *pokemon, u8 index)
{
    if (pokemon == 0) {
        return -1;
    }
    if (index >= TRAINER_POKEMON_STAT_COUNT) {
        return -1;
    }
    return pokemon->individualValues[index];
}

u32 trainerPokemonGetNicknameMessageId(TrainerPokemon *pokemon)
{
    if (pokemon == 0) {
        return 0;
    }
    return pokemon->nicknameMessageId;
}
