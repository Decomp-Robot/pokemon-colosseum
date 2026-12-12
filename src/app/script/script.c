#include "app/battle/battleMove.h"
#include "app/fight/fightAiData.h"

static inline s32 applySurfBonus(s32 damage, BattleDiskFieldData *fieldData, BattlePokemon *defender, u16 moveId)
{
    u8 underwater;

    underwater = fightAiDataGetPokemonStatus(fieldData, defender, STATUS_DESCRIPTOR_UNDERWATER);
    if (underwater == 1 && moveId == MOVE_ID_SURF) {
        damage *= 2;
    }
    return damage;
}

s32 scriptPlayPokemonNakigoe(BattleDiskFieldData *fieldData, BattlePokemon *attacker, u16 moveId,
                            BattlePokemon *defender)
{
    return -fightAiDataGetPokemonMaxHp(fieldData, attacker);
}

s32 battleMoveGetTriAttackDamage(BattleDiskFieldData *fieldData, BattlePokemon *attacker, u16 moveId,
                                BattlePokemon *defender)
{
    return applySurfBonus(battleMoveGetDamage(fieldData, moveId, attacker, defender, 0, 0, 0, 0), fieldData,
                          defender, moveId);
}

s32 battleMoveGetLightScreenDamage(BattleDiskFieldData *fieldData, BattlePokemon *attacker, u16 moveId, BattlePokemon *defender)
{
    return 0;
}

s32 battleMoveGetPayDayDamage(BattleDiskFieldData *fieldData, BattlePokemon *attacker, u16 moveId,
                                  BattlePokemon *defender)
{
    return applySurfBonus(battleMoveGetDamage(fieldData, moveId, attacker, defender, 0, 0, 0, 0), fieldData,
                          defender, moveId);
}
