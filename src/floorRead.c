#include "app/floor/floorRead.h"

#include "app/floor/floorCommand.h"
#include "app/item/itemData.h"
#include "app/menu/menuTop.h"
#include "app/menu/menuWindow.h"
#include "app/message/message.h"
#include "app/pokemon/pokemon.h"
#include "app/pokemon/pokemonStats.h"

static const int kThreeDigitLevel = 100;
static const int kLevelDigitWidth = 15;

int floorReadShowHeldItemName(MenuWindow *window, FloorCommandEntry *entry)
{
    Pokemon *pokemon = menuTopGetSelectedPokemon();

    if (pokemon != 0) {
        u16 itemId = getPokemonHeldItemId(pokemon);

        if (itemId != ITEM_ID_NONE) {
            ItemData *itemData = getItemDataById(itemId);

            if (itemData != 0) {
                setMessageVariable(MESSAGE_VARIABLE_STRING,
                                   (u32)getMessageString(getItemNameMessage(itemData)));
                drawMessage(0, 0, MESSAGE_TEXT_COLOR_WHITE, MESSAGE_ID_STRING_TEMPLATE);
            }
        }
    }
    entry->messageId = MESSAGE_ID_NONE;
    return 0;
}

int floorReadSetAvailable(MenuWindow *window, FloorCommandEntry *entry)
{
    int available = 0;
    Pokemon *pokemon = menuTopGetSelectedPokemon();

    if (pokemon != 0) {
        if (getPokemonHeldItemId(pokemon) != ITEM_ID_NONE) {
            available = 1;
        }
    }
    floorCommandSetAvailable(entry, available);
    return 0;
}

int floorReadSetGenderMessage(MenuWindow *window, FloorCommandEntry *entry)
{
    MessageId messageId = MESSAGE_ID_NONE;
    Pokemon *pokemon = menuTopGetSelectedPokemon();

    if (pokemon != 0) {
        switch (getPokemonGender(pokemon)) {
        case POKEMON_GENDER_MALE:
            messageId = MESSAGE_ID_FLOOR_READ_GENDER_MALE;
            break;
        case POKEMON_GENDER_FEMALE:
            messageId = MESSAGE_ID_FLOOR_READ_GENDER_FEMALE;
            break;
        case POKEMON_GENDER_GENDERLESS:
            break;
        }
    }
    entry->messageId = messageId;
    return 0;
}

int floorReadShowSpeciesName(MenuWindow *window, FloorCommandEntry *entry)
{
    Pokemon *pokemon = menuTopGetSelectedPokemon();

    if (pokemon != 0) {
        const PokemonStats *stats = getPokemonStatsBySpecies(getPokemonSpeciesId(pokemon));

        setMessageVariable(MESSAGE_VARIABLE_STRING,
                           (u32)getMessageString(getPokemonSpeciesNameMessage(stats)));
        drawMessage(0, 0, MESSAGE_TEXT_COLOR_WHITE, MESSAGE_ID_STRING_TEMPLATE);
    }
    entry->messageId = MESSAGE_ID_NONE;
    return 0;
}

int floorReadShowLevel(MenuWindow *window, FloorCommandEntry *entry)
{
    int level;
    int digits;
    s32 offset;
    MessageId messageId = MESSAGE_ID_NONE;
    Pokemon *pokemon = menuTopGetSelectedPokemon();

    if (pokemon != 0) {
        level = getPokemonLevel(pokemon);
        if (level < kThreeDigitLevel) {
            digits = 2;
        } else {
            digits = 3;
        }
        offset = measureMessage(MESSAGE_ID_FLOOR_READ_LEVEL) >> 16;
        drawMessage(entry->textX - digits * kLevelDigitWidth - offset, 0,
                    MESSAGE_TEXT_COLOR_WHITE, MESSAGE_ID_FLOOR_READ_LEVEL);
        setMessageVariable(MESSAGE_VARIABLE_NUMBER, level);
        messageId = MESSAGE_ID_NUMBER_TEMPLATE;
    }
    entry->messageId = messageId;
    return 0;
}
