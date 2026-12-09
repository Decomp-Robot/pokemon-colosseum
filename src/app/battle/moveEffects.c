#include "app/battle/battleAi.h"
#include "app/battle/battleData.h"
#include "app/battle/battleMove.h"
#include "app/message/message.h"

static const int MAX_EFFECT_TARGETS = 8;

s32 battleAiScoreMirrorCoat(BattleDiskFieldData *trainer, BattlePokemon *defender, u16 moveId, BattlePokemon *attacker)
{
    BattlePokemon *targets[MAX_EFFECT_TARGETS];
    u16 targetCount;
    u16 lastMove;
    u16 i;
    s32 score;

    score = 0;
    targetCount = battleCollectEffectTargets(0, trainer, targets, BATTLE_EFFECT_TARGET_OPPONENTS, 1);
    lastMove = battleAiGetLastMove(trainer, attacker);

    for (i = 0; i < targetCount; i++) {
        u16 attack;
        u16 specialAttack;

        attack = battleAiGetBaseAttack(trainer, targets[i]);
        specialAttack = battleAiGetBaseSpecialAttack(trainer, targets[i]);
        if (attack < specialAttack) {
            score = battleAiAddRuleScore(0, trainer, TRAINER_AI_RULE_MIRROR_COAT_FOE_SP_ATK_OVER_ATTACK);
            battleAiTraceRule(MESSAGE_ID_BATTLE_AI_RULE_TRACE, trainer, battlePokemonGetRecord(defender),
                              0, 0, moveId, 0, TRAINER_AI_RULE_MIRROR_COAT_FOE_SP_ATK_OVER_ATTACK);
            break;
        }
    }

    if (lastMove != MOVE_ID_EMPTY && lastMove != MOVE_ID_NONE &&
        lastMove != MOVE_ID_UNK357 && lastMove != MOVE_ID_UNUSED) {
        if (typeGetCategory(battleMoveGetAdjustedType(trainer, lastMove, attacker)) == CATEGORY_SPECIAL) {
            score = battleAiAddRuleScore(score, trainer, TRAINER_AI_RULE_MIRROR_COAT_TARGET_LAST_SPECIAL);
            battleAiTraceRule(MESSAGE_ID_BATTLE_AI_RULE_TRACE, trainer, battlePokemonGetRecord(defender),
                              0, 0, moveId, 0, TRAINER_AI_RULE_MIRROR_COAT_TARGET_LAST_SPECIAL);
        }
    }
    return score;
}

s32 battleAiScoreCounter(BattleDiskFieldData *trainer, BattlePokemon *defender, u16 moveId, BattlePokemon *attacker)
{
    BattlePokemon *targets[MAX_EFFECT_TARGETS];
    u16 targetCount;
    u16 lastMove;
    u16 i;
    s32 score;

    score = 0;
    targetCount = battleCollectEffectTargets(0, trainer, targets, BATTLE_EFFECT_TARGET_OPPONENTS, 1);
    lastMove = battleAiGetLastMove(trainer, attacker);

    for (i = 0; i < targetCount; i++) {
        u16 attack;
        u16 specialAttack;

        attack = battleAiGetBaseAttack(trainer, targets[i]);
        specialAttack = battleAiGetBaseSpecialAttack(trainer, targets[i]);
        if (attack > specialAttack) {
            score = battleAiAddRuleScore(0, trainer, TRAINER_AI_RULE_COUNTER_FOE_ATTACK_OVER_SP_ATK);
            battleAiTraceRule(MESSAGE_ID_BATTLE_AI_RULE_TRACE, trainer, battlePokemonGetRecord(defender),
                              0, 0, moveId, 0, TRAINER_AI_RULE_COUNTER_FOE_ATTACK_OVER_SP_ATK);
            break;
        }
    }

    if (lastMove != MOVE_ID_EMPTY && lastMove != MOVE_ID_NONE &&
        lastMove != MOVE_ID_UNK357 && lastMove != MOVE_ID_UNUSED) {
        if (typeGetCategory(battleMoveGetAdjustedType(trainer, lastMove, attacker)) == CATEGORY_PHYSICAL) {
            score = battleAiAddRuleScore(score, trainer, TRAINER_AI_RULE_COUNTER_TARGET_LAST_PHYSICAL);
            battleAiTraceRule(MESSAGE_ID_BATTLE_AI_RULE_TRACE, trainer, battlePokemonGetRecord(defender),
                              0, 0, moveId, 0, TRAINER_AI_RULE_COUNTER_TARGET_LAST_PHYSICAL);
        }
    }
    return score;
}
