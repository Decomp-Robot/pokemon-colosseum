#include <libc/stddef.h>

#include "app/pokemon/trainer.h"

typedef struct FightOutPokemonReport {
    u8 targetId;
    u8 damage;
    u16 joutaiDataId;
    s32 iryoku;
    u8 isHit[4];
} FightOutPokemonReport;

static inline FightOutPokemonReport *fightOutPokemon_GetReport(FightOutPokemonReport *report)
{
    if (report == NULL) {
        report = trainerGetData(NULL, TRAINER_DATA_BATTLE_POKEMON_REPORT);
    }
    return report;
}

u8 fightOutPokemon_GetTargetId(FightOutPokemonReport *report)
{
    if (report == NULL) {
        report = trainerGetData(NULL, TRAINER_DATA_BATTLE_POKEMON_REPORT);
    }
    return report->targetId;
}

s32 fightOutPokemon_GetIryoku(FightOutPokemonReport *report)
{
    if (report == NULL) {
        report = trainerGetData(NULL, TRAINER_DATA_BATTLE_POKEMON_REPORT);
    }
    if (report->targetId != 0) {
        return report->iryoku;
    }
    return -1;
}

u8 fightOutPokemon_GetDamage(FightOutPokemonReport *report)
{
    if (report == NULL) {
        report = trainerGetData(NULL, TRAINER_DATA_BATTLE_POKEMON_REPORT);
    }
    if (report->targetId != 0) {
        return report->damage;
    }
    return 0xFF;
}

u8 *fightOutPokemon_GetIsHit(FightOutPokemonReport *report)
{
    if (report == NULL) {
        report = trainerGetData(NULL, TRAINER_DATA_BATTLE_POKEMON_REPORT);
    }
    return &report->isHit[0];
}

void fightOutPokemon_GetJoutaiDataId(FightOutPokemonReport *report)
{
    FightOutPokemonReport *joutai;

    report = fightOutPokemon_GetReport(report);
    if (report == NULL) {
        return;
    }
    joutai = fightOutPokemon_GetReport(report);
    if (joutai != NULL) {
        joutai->joutaiDataId = 0;
    }
    report->damage = 0;
    report->targetId = 0;
}
