#ifndef POKEMON_ITEM_H
#define POKEMON_ITEM_H

#include "app/item/item.h"

u16 item_GetNum(Item *item);
s16 item_GetItemDataId(Item *item);

u16 itemParamGetFriend3Up(const Item *bios);
s16 itemParamGetFriend2Up(const Item *bios);
u16 itemParamGetFriend1Up(const Item *bios);
s16 itemBiosGetNum(const Item *bios);
u32 itemBiosGetItemDataId(const Item *bios);
u8 itemBallDataBiosGetSnatchSnatchWzxDataId(const Item *bios);
u8 itemBallDataBiosGetSnatchShakeWzxDataId(const Item *bios);
u8 itemBallDataBiosGetSnatchPokeoutWzxDataId(const Item *bios);
u8 itemBallDataBiosGetSnatchMissWzxDataId(const Item *bios);
u8 itemBallDataBiosGetSnatchBalllandWzxDataId(const Item *bios);
u8 itemBallDataBiosGetSnatchAttackWzxDataId(const Item *bios);
u8 itemBallDataBiosGetThrowWzxDataId(const Item *bios);
u8 itemBallDataBiosGetDowninWzxDataId(const Item *bios);
u8 itemBallDataBiosGetOutWzxDataId(const Item *bios);
u8 itemBallDataBiosGetOpenWzxDataId(const Item *bios);
u8 itemBallDataBiosGetInWzxDataId(const Item *bios);
u8 itemBallDataBiosGetFightKoukaDataId(const Item *bios);
u8 itemDataBiosGetBattleUseFunc(const Item *bios);
u8 itemDataBiosGetFieldUseFunc(const Item *bios);
u8 itemDataBiosGetItemEffectParam(const Item *bios);
u8 itemDataBiosGetBuff(const Item *bios);
u8 itemDataBiosGetFightUseKoukaDataId(const Item *bios);
u8 itemDataBiosGetItemSoubiDataId(const Item *bios);
u8 itemDataBiosGetDoc(const Item *bios);
u8 itemDataBiosGetCoupon(const Item *bios);
u8 itemDataBiosGetPrice(const Item *bios);
const u8 *itemDataBiosGetKind(const Item *bios);

#endif
