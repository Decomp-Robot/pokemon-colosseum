#ifndef APP_ITEM_ITEM_H
#define APP_ITEM_ITEM_H

#include "pokemon/model.h"
#include "pokemon/types.h"

typedef struct Item {
    u8 unk_000[4];
    s32 unk_004;
    u8 unk_008[1528];
    PokemonModel *model;
    u8 attackStage;
    u8 defenseStage;
    u8 spAttackStage;
    u8 spDefenseStage;
    u8 speedStage;
    u8 accuracyStage;
    u8 evasionStage;
    u8 unk_60B;
    u16 workState;
    u8 unk_60E[2];
    u16 workCounter;
    u8 unk_612[82];
    u8 kind[22];
    u8 workFlag;
    u8 unk_67B;
    u16 workValue;
    u8 targetDataId;
    u8 unk_67F;
    u16 fightItemDataId;
    s16 count;
    u16 buff;
    s16 itemDataId;
    u16 num;
    u8 price;
    u8 coupon;
    u8 doc;
    u8 itemSoubiDataId;
    u8 fightUseKoukaDataId;
    u8 itemBuff;
    u8 itemEffectParam;
    u8 fieldUseFunc;
    u8 battleUseFunc;
    u8 fightKoukaDataId;
    u8 inWzxDataId;
    u8 openWzxDataId;
    u8 outWzxDataId;
    u8 downinWzxDataId;
    u8 throwWzxDataId;
    u8 snatchAttackWzxDataId;
    u8 snatchBalllandWzxDataId;
    u8 snatchMissWzxDataId;
    u8 snatchPokeoutWzxDataId;
    u8 snatchShakeWzxDataId;
    u8 snatchSnatchWzxDataId;
    u8 unk_69F;
    u32 itemDataIdBios;
    s16 numBios;
    u16 friend1Up;
    s16 friend2Up;
    u16 friend3Up;
} Item;

#ifdef __cplusplus
extern "C" {
#endif

u16 fightItem_GetWorkValue(Item *item);
u8 fightItem_GetWorkFlag(Item *item);
void fightItem_SetModel(Item *item, PokemonModel *model);
PokemonModel *fightItem_GetModel(Item *item);
void fightItem_SetWorkCounter(Item *item, u16 counter);
void fightItem_SetWorkState(Item *item, u16 state);
void fightItem_SetEvasionStage(Item *item, u8 stage);
void fightItem_SetAccuracyStage(Item *item, u8 stage);
void fightItem_SetSpeedStage(Item *item, u8 stage);
void fightItem_SetSpDefenseStage(Item *item, u8 stage);
void fightItem_SetSpAttackStage(Item *item, u8 stage);
void fightItem_SetDefenseStage(Item *item, u8 stage);
void fightItem_SetAttackStage(Item *item, u8 stage);
void fightItem_SetCount(Item *item, s32 count);

#ifdef __cplusplus
}
#endif

#endif
