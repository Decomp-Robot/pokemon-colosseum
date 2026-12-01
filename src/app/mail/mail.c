#include "app/mail/mail.h"

#include "app/battle/battleMove.h"
#include "app/hero/heroMove.h"

static inline s32 canUseMoveAgainstTarget(BattleDiskFieldData *fieldData, BattlePokemon *attacker, u16 moveId,
                                         BattlePokemon *defender)
{
    const s32 MOVE_USE_CHECK_DEFAULT = 0;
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

s32 battleCanUseRapidSpin(BattleDiskFieldData *fieldData, BattlePokemon *attacker, u16 moveId, BattlePokemon *defender)
{
    return canUseMoveAgainstTarget(fieldData, attacker, moveId, defender);
}

s32 battleCanUsePursuit(BattleDiskFieldData *fieldData, BattlePokemon *attacker, u16 moveId, BattlePokemon *defender)
{
    u16 moveType;
    s32 canHit;

    moveType = battleMoveGetAdjustedType(fieldData, moveId, attacker);
    canHit = battleMoveGetTypeEffectiveness(fieldData, defender, moveType,
                                           battleMoveGetBasePower(fieldData, moveId)) != EFF_IMMUNE;
    return canHit;
}

s32 mailGetNbMailInMailbox(BattleDiskFieldData *fieldData, BattlePokemon *attacker, u16 moveId, BattlePokemon *defender)
{
    u16 partySlot = 0;

    return heroFindAvailablePartyPokemon(fieldData, &partySlot) != (BattleDiskPokemon *)0;
}

s32 battleCanUseMagnitude(BattleDiskFieldData *fieldData, BattlePokemon *attacker, u16 moveId, BattlePokemon *defender)
{
    return canUseMoveAgainstTarget(fieldData, attacker, moveId, defender);
}
