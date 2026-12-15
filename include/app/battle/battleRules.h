#ifndef APP_BATTLE_BATTLERULES_H
#define APP_BATTLE_BATTLERULES_H

#include "pokemon/types.h"

typedef enum BattleRuleHeldItemMode {
    BATTLE_RULE_HELD_ITEM_ALLOW_VALID,
    BATTLE_RULE_HELD_ITEM_NONE_ONLY,
    BATTLE_RULE_HELD_ITEM_EXCLUSION_LIST,
} BattleRuleHeldItemMode;

typedef struct BattleRule {
    s16 minLevel;
    s16 maxLevel;
    s16 maxTotalLevel;
    s16 minPartyPokemon;
    BattleRuleHeldItemMode heldItemMode;
    u8 allowDuplicateSpecies;
    u8 allowDuplicateHeldItems;
    u8 allowMultipleSleepingPokemon;
    u8 allowMultipleFrozenPokemon;
    u8 allowSkillSwap;
    u8 useSelfKoClause;
    u8 allowLastPokemonDestinyBondAndPerishSong;
    u8 allowSonicBoomAndDragonRage;
    s16 battleTimeLimitMinutes;
    s16 commandTimeLimitSeconds;
    u8 heldItemExclusions[60];
} BattleRule;

#ifdef __cplusplus
extern "C" {
#endif

BattleRule *battleRulesGetCurrent(void);

#ifdef __cplusplus
}

int _getSenderName(long);
int _getSubject(long);
int _getMailID(long);
#endif

#endif
