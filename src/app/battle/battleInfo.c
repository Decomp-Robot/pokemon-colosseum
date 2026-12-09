#include "app/battle/battleInfo.h"

int battleInfoGetField(const BattleInfo *battleInfo)
{
    if (battleInfo == 0) {
        return 0;
    }
    return battleInfo->field;
}

u8 battleInfoGetStyle(const BattleInfo *battleInfo)
{
    if (battleInfo == 0) {
        return 0;
    }
    return battleInfo->style;
}

u8 battleInfoGetType(const BattleInfo *battleInfo)
{
    if (battleInfo == 0) {
        return 0;
    }
    return battleInfo->type;
}
