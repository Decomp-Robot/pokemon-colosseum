#ifndef APP_MAIL_MAIL_H
#define APP_MAIL_MAIL_H

#include "app/pokemon/battleDisk.h"
#include "pokemon/battlePokemon.h"

s32 battleCanUseRapidSpin(BattleDiskFieldData *fieldData, BattlePokemon *attacker, u16 moveId, BattlePokemon *defender);
s32 battleCanUsePursuit(BattleDiskFieldData *fieldData, BattlePokemon *attacker, u16 moveId, BattlePokemon *defender);
s32 mailGetNbMailInMailbox(BattleDiskFieldData *fieldData, BattlePokemon *attacker, u16 moveId, BattlePokemon *defender);
s32 battleCanUseMagnitude(BattleDiskFieldData *fieldData, BattlePokemon *attacker, u16 moveId, BattlePokemon *defender);

#endif
