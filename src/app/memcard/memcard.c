#include "app/battle/battleData.h"
#include "app/battle/battleMove.h"
#include "app/fight/fightAiData.h"
#include "pokemon/ability.h"
#include "pokemon/types.h"

u8 memcardMemFreeForSavedata(BattleDiskFieldData *fieldData, BattlePokemon *attacker, u16 moveId,
                            BattlePokemon *defender)
{
    return fightAiDataPokemonHasRefreshableStatus(fieldData, attacker) == 1;
}

u8 battleCanUseImprison(BattleDiskFieldData *fieldData, BattlePokemon *attacker, u16 moveId, BattlePokemon *defender)
{
    BattlePokemon *targets[BATTLE_EFFECT_TARGET_CAPACITY];
    u16 attackerMoves[FIGHT_AI_MOVE_LIST_CAPACITY];
    u16 targetMoves[FIGHT_AI_MOVE_LIST_CAPACITY];
    u16 attackerMoveCount;
    u16 targetMoveCount;
    u16 targetCount;
    u16 targetIndex;
    u16 attackerMoveIndex;
    u16 targetMoveIndex;

    attackerMoveCount = fightAiDataCollectPokemonMoves(fieldData, attacker, attackerMoves, 0, 0);
    targetCount = battleCollectEffectTargets(0, fieldData, targets, BATTLE_EFFECT_TARGET_OPPONENTS, 1);
    if (fightAiDataGetPokemonStatus(fieldData, attacker, STATUS_DESCRIPTOR_IMPRISON) == 1) {
        return 0;
    }
    for (targetIndex = 0; targetIndex < targetCount; targetIndex++) {
        if (targets[targetIndex] != 0) {
            targetMoveCount = fightAiDataCollectPokemonMoves(fieldData, targets[targetIndex], targetMoves, 0, 0);
            for (targetMoveIndex = 0; targetMoveIndex < targetMoveCount; targetMoveIndex++) {
                for (attackerMoveIndex = 0; attackerMoveIndex < attackerMoveCount; attackerMoveIndex++) {
                    if (targetMoves[targetMoveIndex] == attackerMoves[attackerMoveIndex]) {
                        return 1;
                    }
                }
            }
        }
    }
    return 0;
}

u8 battleCanUseSkillSwap(BattleDiskFieldData *fieldData, BattlePokemon *attacker, u16 moveId, BattlePokemon *defender)
{
    MoveUseResult useResult;

    useResult = battleMoveCheckUse(fieldData, attacker, moveId, defender, MOVE_USE_CHECK_LIMITED_WITH_LOCK_ON_CHECK);
    if (battleRulesBlockMove(moveId, attacker, defender) == 1) {
        return 0;
    }
    if (fightAiDataPokemonHasAbility(fieldData, attacker, ABILITY_ID_WONDER_GUARD) == 1) {
        return 0;
    }
    if (fightAiDataPokemonHasAbility(fieldData, defender, ABILITY_ID_WONDER_GUARD) == 1) {
        return 0;
    }
    if (useResult == MOVE_USE_BLOCKED) {
        return 0;
    }
    if (useResult == MOVE_USE_SURE_HIT) {
        return 1;
    }
    return 1;
}

static inline u8 canUseMoveAgainstTarget(BattleDiskFieldData *fieldData, BattlePokemon *attacker, u16 moveId,
                                         BattlePokemon *defender)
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

u8 battleCanUseEruption(BattleDiskFieldData *fieldData, BattlePokemon *attacker, u16 moveId, BattlePokemon *defender)
{
    return canUseMoveAgainstTarget(fieldData, attacker, moveId, defender);
}

u8 battleCanUseEndeavor(BattleDiskFieldData *fieldData, BattlePokemon *attacker, u16 moveId, BattlePokemon *defender)
{
    MoveUseResult useResult;
    u16 moveType;
    u16 attackerCurrentHp;
    u16 defenderCurrentHp;

    moveType = battleMoveGetAdjustedType(fieldData, moveId, attacker);
    attackerCurrentHp = fightAiDataGetPokemonCurrentHp(fieldData, attacker);
    defenderCurrentHp = fightAiDataGetPokemonCurrentHp(fieldData, defender);
    if (defenderCurrentHp <= attackerCurrentHp) {
        return 0;
    }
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

u8 battleCanUseKnockOff(BattleDiskFieldData *fieldData, BattlePokemon *attacker, u16 moveId, BattlePokemon *defender)
{
    return canUseMoveAgainstTarget(fieldData, attacker, moveId, defender);
}

u8 battleCanUseYawn(BattleDiskFieldData *fieldData, BattlePokemon *attacker, u16 moveId, BattlePokemon *defender)
{
    MoveUseResult useResult;

    if (fightAiDataPokemonHasAbility(fieldData, defender, ABILITY_ID_VITAL_SPIRIT) == 1) {
        return 0;
    }
    if (fightAiDataPokemonHasAbility(fieldData, defender, ABILITY_ID_INSOMNIA) == 1) {
        return 0;
    }
    if (fightAiDataGetPokemonStatus(fieldData, defender, STATUS_DESCRIPTOR_SUBSTITUTE) == 1) {
        return 0;
    }
    if (battleSideHasStatus(battleResolve(BATTLE_LOOKUP_OWN_SIDE, defender), STATUS_DESCRIPTOR_SAFEGUARD) == 1) {
        return 0;
    }
    useResult = battleMoveCheckUse(fieldData, attacker, moveId, defender, MOVE_USE_CHECK_DEFAULT);
    if (battleIsSleepBlockedByUproar(fieldData, defender) == 1) {
        return 0;
    }
    if (fightAiDataGetPokemonStatus(fieldData, defender, STATUS_DESCRIPTOR_YAWN) == 1) {
        return 0;
    }
    if (fightAiDataIsPokemonFreeOfMajorStatus(fieldData, defender) == 0) {
        return 0;
    }
    if (battleIsStatusClauseLimitReached(STATUS_DESCRIPTOR_SLEEP, defender) != 1) {
        return 0;
    }
    if (useResult == MOVE_USE_BLOCKED) {
        return 0;
    }
    if (useResult == MOVE_USE_SURE_HIT) {
        return 1;
    }
    return 1;
}
