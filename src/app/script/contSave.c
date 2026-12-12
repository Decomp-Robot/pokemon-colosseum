#include "app/battle/battleMove.h"
#include "app/fight/fightAiData.h"

s32 battleMoveGetHalfHpRecoveryDamage(BattleDiskFieldData *fieldData, BattlePokemon *attacker,
                                      u16 moveId, BattlePokemon *defender)
{
    return -(fightAiDataGetPokemonMaxHp(fieldData, attacker) / 2);
}
