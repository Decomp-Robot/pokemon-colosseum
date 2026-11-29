#include "app/floor/floorCommand.h"
#include "app/menu/menuTop.h"
#include "app/menu/menuWindow.h"
#include "app/pokemon/pokemon.h"

int agbCommunicationSetHeartMarkAvailable(MenuWindow *window, FloorCommandEntry *entry)
{
    int available = 0;
    Pokemon *pokemon = menuTopGetSelectedPokemon();

    if (pokemon != 0 && (getPokemonMarkings(pokemon) & POKEMON_MARKING_HEART) != 0) {
        available = 1;
    }
    floorCommandSetAvailable(entry, available);
    return 0;
}

int agbCommunicationSetTriangleMarkAvailable(MenuWindow *window, FloorCommandEntry *entry)
{
    int available = 0;
    Pokemon *pokemon = menuTopGetSelectedPokemon();

    if (pokemon != 0 && (getPokemonMarkings(pokemon) & POKEMON_MARKING_TRIANGLE) != 0) {
        available = 1;
    }
    floorCommandSetAvailable(entry, available);
    return 0;
}

int agbCommunicationSetSquareMarkAvailable(MenuWindow *window, FloorCommandEntry *entry)
{
    int available = 0;
    Pokemon *pokemon = menuTopGetSelectedPokemon();

    if (pokemon != 0 && (getPokemonMarkings(pokemon) & POKEMON_MARKING_SQUARE) != 0) {
        available = 1;
    }
    floorCommandSetAvailable(entry, available);
    return 0;
}

int agbCommunicationSetCircleMarkAvailable(MenuWindow *window, FloorCommandEntry *entry)
{
    int available = 0;
    Pokemon *pokemon = menuTopGetSelectedPokemon();

    if (pokemon != 0 && (getPokemonMarkings(pokemon) & POKEMON_MARKING_CIRCLE) != 0) {
        available = 1;
    }
    floorCommandSetAvailable(entry, available);
    return 0;
}
