#include "app/mail/mailMain.h"

#include "app/battle/battleMove.h"
#include "app/fight/fightAiData.h"

u8 battleCanUseStockpile(BattleDiskFieldData *fieldData, BattlePokemon *attacker, u16 moveId, BattlePokemon *defender)
{
    s16 stockpileCount;

    if (fightAiDataGetPokemonStatus(fieldData, attacker, STATUS_DESCRIPTOR_STOCKPILE) == 0) {
        stockpileCount = 0;
    } else {
        stockpileCount = battlePokemonGetStatusCounter(attacker, STATUS_DESCRIPTOR_STOCKPILE);
    }
    if (stockpileCount >= getStatusCounterLimit(STATUS_DESCRIPTOR_STOCKPILE)) {
        return 0;
    }
    return 1;
}

u8 battleCanUseUproar(BattleDiskFieldData *fieldData, BattlePokemon *attacker, u16 moveId, BattlePokemon *defender)
{
    MoveUseResult useResult;
    u16 moveType;

    moveType = battleMoveGetAdjustedType(fieldData, moveId, attacker);
    useResult = battleMoveCheckUse(fieldData, attacker, moveId, defender, MOVE_USE_CHECK_DEFAULT);
    if (battleMoveGetTypeEffectiveness(fieldData, defender, moveType,
                                      battleMoveGetBasePower(fieldData, moveId)) == EFF_IMMUNE) {
        useResult = MOVE_USE_BLOCKED;
    }
    if (useResult == MOVE_USE_BLOCKED) {
        return 0;
    }
    if (useResult == MOVE_USE_SURE_HIT) {
        return 1;
    }
    return 1;
}

u8 battleCanUseFakeOut(BattleDiskFieldData *fieldData, BattlePokemon *attacker, u16 moveId, BattlePokemon *defender)
{
    u16 entryTurnCountdown = battlePokemonGetValue(attacker, BATTLE_POKEMON_SPECIES_FROM_DATA,
                                                  BATTLE_POKEMON_VALUE_ENTRY_TURN_COUNTDOWN, BATTLE_POKEMON_NO_INDEX);

    return entryTurnCountdown != 0;
}
