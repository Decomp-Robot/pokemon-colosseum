#include "app/recovery/recoveryEvent.h"
#include "app/battle/battleWeather.h"

bool _recoveryEventSetSE(u32 attacker)
{
    return battleGetWeather(attacker, 0, false) != BATTLE_WEATHER_HAIL;
}
