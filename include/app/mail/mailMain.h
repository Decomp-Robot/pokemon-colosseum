#ifndef APP_MAIL_MAILMAIN_H
#define APP_MAIL_MAILMAIN_H

#include "app/pokemon/battleDisk.h"
#include "pokemon/battlePokemon.h"

u8 battleCanUseStockpile(BattleDiskFieldData *fieldData, BattlePokemon *attacker, u16 moveId, BattlePokemon *defender);
u8 battleCanUseUproar(BattleDiskFieldData *fieldData, BattlePokemon *attacker, u16 moveId, BattlePokemon *defender);
u8 battleCanUseFakeOut(BattleDiskFieldData *fieldData, BattlePokemon *attacker, u16 moveId, BattlePokemon *defender);

#endif
