#include "app/battle/battleRules.h"

#define SECONDS_PER_MINUTE 60

int _getSenderName(long)
{
    return battleRulesGetCurrent()->allowMultipleSleepingPokemon;
}

int _getSubject(long)
{
    return battleRulesGetCurrent()->commandTimeLimitSeconds;
}

int _getMailID(long)
{
    return battleRulesGetCurrent()->battleTimeLimitMinutes * SECONDS_PER_MINUTE;
}
