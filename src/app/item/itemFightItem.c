#include "app/item/item.h"

u16 fightItem_GetBuff(Item *item)
{
    if (item == 0) {
        return 0;
    }
    return item->buff;
}

s16 fightItem_GetCount(Item *item)
{
    if (item == 0) {
        return 0;
    }
    return item->count;
}

u8 fightItem_GetTargetDataId(Item *item)
{
    if (item == 0) {
        return 0;
    }
    return item->targetDataId;
}

u16 fightItem_GetItemDataId(Item *item)
{
    if (item == 0) {
        return 0;
    }
    return item->fightItemDataId;
}

u16 fightItem_GetWorkValue(Item *item)
{
    if (item == 0) {
        return 0;
    }
    return item->workValue;
}

u8 fightItem_GetWorkFlag(Item *item)
{
    if (item == 0) {
        return 0;
    }
    return item->workFlag;
}

void fightItem_SetModel(Item *item, PokemonModel *model)
{
    if (item != 0) {
        item->model = model;
    }
}

PokemonModel *fightItem_GetModel(Item *item)
{
    if (item == 0) {
        return 0;
    }
    return item->model;
}

void fightItem_SetWorkCounter(Item *item, u16 counter)
{
    if (item != 0) {
        item->workCounter = counter;
    }
}

void fightItem_SetWorkState(Item *item, u16 state)
{
    if (item != 0) {
        item->workState = state;
    }
}

void fightItem_SetEvasionStage(Item *item, u8 stage)
{
    if (item != 0) {
        item->evasionStage = stage;
    }
}

void fightItem_SetAccuracyStage(Item *item, u8 stage)
{
    if (item != 0) {
        item->accuracyStage = stage;
    }
}

void fightItem_SetSpeedStage(Item *item, u8 stage)
{
    if (item != 0) {
        item->speedStage = stage;
    }
}

void fightItem_SetSpDefenseStage(Item *item, u8 stage)
{
    if (item != 0) {
        item->spDefenseStage = stage;
    }
}

void fightItem_SetSpAttackStage(Item *item, u8 stage)
{
    if (item != 0) {
        item->spAttackStage = stage;
    }
}

void fightItem_SetDefenseStage(Item *item, u8 stage)
{
    if (item != 0) {
        item->defenseStage = stage;
    }
}

void fightItem_SetAttackStage(Item *item, u8 stage)
{
    if (item != 0) {
        item->attackStage = stage;
    }
}

void fightItem_SetCount(Item *item, s32 count)
{
    if (item != 0) {
        item->unk_004 = count;
    }
}
