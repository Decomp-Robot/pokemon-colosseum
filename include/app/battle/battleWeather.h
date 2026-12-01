#ifndef APP_BATTLE_BATTLEWEATHER_H
#define APP_BATTLE_BATTLEWEATHER_H

#include "pokemon/types.h"

struct BattleState;

enum BattleWeather {
    BATTLE_WEATHER_NONE,
    BATTLE_WEATHER_SUN,
    BATTLE_WEATHER_RAIN,
    BATTLE_WEATHER_SANDSTORM,
    BATTLE_WEATHER_HAIL,
};

u8 battleGetWeather(u32 attacker, BattleState *battle, u8 checkAbilities);

#endif
