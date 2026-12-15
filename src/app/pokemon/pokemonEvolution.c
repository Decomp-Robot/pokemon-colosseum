#include "app/pokemon/pokemonEvolution.h"
#include "app/battle/battleData.h"
#include "app/battle/battleRules.h"

void battleJudgeTimeout(BattleData *battle)
{
    u32 enemyCurrentHp;
    u32 playerCurrentHp;
    u16 enemyUsableCount;
    u16 playerUsableCount;
    BattleTrainerList *enemySide;
    u32 enemyHpPercent;
    u32 playerHpPercent;
    BattleTrainerList *playerSide;
    u16 trainerCount;
    u16 partyPokemonCount;
    u32 playerMaxHp;
    u32 enemyMaxHp;

    if (battleGetEndStatus() == BATTLE_END_ABORTED) {
        return;
    }

    trainerCount = battleDataGetValue(battle, 0, BATTLE_DATA_VALUE_TRAINERS_PER_SIDE, 0);
    partyPokemonCount = battleDataGetValue(battle, 0, BATTLE_DATA_VALUE_PARTY_POKEMON_PER_TRAINER, 0);

    playerSide = (BattleTrainerList *)battleResolve(BATTLE_LOOKUP_PLAYER_SIDE, 0);
    playerUsableCount = battleSideCountUsablePokemon(playerSide, trainerCount, partyPokemonCount);
    playerCurrentHp = battleSideSumCurrentHp(playerSide, trainerCount, partyPokemonCount);
    playerMaxHp = battleSideSumMaxHp(playerSide, trainerCount, partyPokemonCount);
    playerHpPercent = playerCurrentHp * HP_PERCENT_SCALE / playerMaxHp;

    enemySide = (BattleTrainerList *)battleResolve(BATTLE_LOOKUP_ENEMY_SIDE, 0);
    enemyUsableCount = battleSideCountUsablePokemon(enemySide, trainerCount, partyPokemonCount);
    enemyCurrentHp = battleSideSumCurrentHp(enemySide, trainerCount, partyPokemonCount);
    enemyMaxHp = battleSideSumMaxHp(enemySide, trainerCount, partyPokemonCount);
    enemyHpPercent = enemyCurrentHp * HP_PERCENT_SCALE / enemyMaxHp;

    battleTrySetEndStatus(battle, BATTLE_END_NONE);

    if (playerUsableCount > enemyUsableCount) {
        battleTrySetEndStatus(battle, BATTLE_END_WIN);
    }
    if (playerUsableCount < enemyUsableCount) {
        battleTrySetEndStatus(battle, BATTLE_END_LOSS);
    }

    if (battleGetEndStatus() != BATTLE_END_NONE) {
        return;
    }

    if (playerHpPercent >= enemyHpPercent) {
        battleTrySetEndStatus(battle, BATTLE_END_WIN);
    }
    if (playerHpPercent <= enemyHpPercent) {
        battleTrySetEndStatus(battle, BATTLE_END_LOSS);
    }
}

u8 battleHasCommandTimeLimit(BattleData *battle)
{
    u8 ruleMode;
    u32 ruleModeValue;
    int commandTimeLimit;

    ruleMode = ruleModeValue = battleDataGetValue(battle, 0, BATTLE_DATA_VALUE_RULE_MODE, 0);
    commandTimeLimit = _getSubject(ruleModeValue);
    if (ruleMode == BATTLE_RULE_MODE_USE_CURRENT_RULES && commandTimeLimit > 0) {
        return 1;
    }
    return 0;
}
