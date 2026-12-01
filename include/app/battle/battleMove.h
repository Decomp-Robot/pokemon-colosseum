#ifndef APP_BATTLE_BATTLEMOVE_H
#define APP_BATTLE_BATTLEMOVE_H

#include "app/pokemon/battleDisk.h"
#include "pokemon/battlePokemon.h"

typedef struct BattleMoveContext BattleMoveContext;

typedef enum MoveAttribute {
    MOVE_ATTRIBUTE_NONE,
    MOVE_ATTRIBUTE_NAME_MESSAGE,
    MOVE_ATTRIBUTE_BASE_PP,
    MOVE_ATTRIBUTE_TYPE,
    MOVE_ATTRIBUTE_PRIORITY,
    MOVE_ATTRIBUTE_TARGET,
    MOVE_ATTRIBUTE_ACCURACY,
    MOVE_ATTRIBUTE_POWER,
    MOVE_ATTRIBUTE_UNK_8,
    MOVE_ATTRIBUTE_UNK_9,
    MOVE_ATTRIBUTE_UNK_10,
    MOVE_ATTRIBUTE_UNK_11,
    MOVE_ATTRIBUTE_EFFECT_ACCURACY,
    MOVE_ATTRIBUTE_CONTACT_FLAG,
    MOVE_ATTRIBUTE_UNK_14,
    MOVE_ATTRIBUTE_UNK_15,
    MOVE_ATTRIBUTE_UNK_16,
    MOVE_ATTRIBUTE_UNK_17,
    MOVE_ATTRIBUTE_UNK_18,
    MOVE_ATTRIBUTE_UNK_19,
    MOVE_ATTRIBUTE_UNK_20,
    MOVE_ATTRIBUTE_UNK_21,
    MOVE_ATTRIBUTE_UNK_22,
    MOVE_ATTRIBUTE_UNK_23,
    MOVE_ATTRIBUTE_UNK_24,
    MOVE_ATTRIBUTE_UNK_25,
    MOVE_ATTRIBUTE_UNK_26,
    MOVE_ATTRIBUTE_UNK_27,
    MOVE_ATTRIBUTE_UNK_28,
    MOVE_ATTRIBUTE_UNK_29,
    MOVE_ATTRIBUTE_UNK_30,
    MOVE_ATTRIBUTE_UNK_31,
    MOVE_ATTRIBUTE_UNK_32,
    MOVE_ATTRIBUTE_UNK_33,
    MOVE_ATTRIBUTE_DESCRIPTION_MESSAGE,
    MOVE_ATTRIBUTE_UNK_35,
    MOVE_ATTRIBUTE_UNK_36,
    MOVE_ATTRIBUTE_UNK_37,
    MOVE_ATTRIBUTE_UNK_38,
    MOVE_ATTRIBUTE_UNK_39,
    MOVE_ATTRIBUTE_UNK_40,
    MOVE_ATTRIBUTE_UNK_41,
    MOVE_ATTRIBUTE_UNK_42,
    MOVE_ATTRIBUTE_UNK_43,
    MOVE_ATTRIBUTE_UNK_44,
    MOVE_ATTRIBUTE_UNK_45,
    MOVE_ATTRIBUTE_UNK_46,
    MOVE_ATTRIBUTE_UNK_47,
    MOVE_ATTRIBUTE_UNK_48,
    MOVE_ATTRIBUTE_UNK_49,
    MOVE_ATTRIBUTE_UNK_50,
    MOVE_ATTRIBUTE_UNK_51,
    MOVE_ATTRIBUTE_UNK_52,
} MoveAttribute;

u32 moveGetAttribute(BattleMoveContext *context, u16 moveId, MoveAttribute attribute, u16 index);

u16 battleMoveGetAdjustedType(BattleDiskFieldData *fieldData, u16 moveId, BattlePokemon *attacker);
s16 battleMoveGetBasePower(BattleDiskFieldData *fieldData, u16 moveId);
u16 battleMoveGetTypeEffectiveness(BattleDiskFieldData *fieldData, BattlePokemon *defender, u16 moveType, s16 power);

typedef enum MoveUseResult {
    MOVE_USE_SURE_HIT = -1,
    MOVE_USE_BLOCKED,
    MOVE_USE_ALLOWED,
} MoveUseResult;

MoveUseResult battleMoveCheckUse(BattleDiskFieldData *fieldData, BattlePokemon *attacker, u16 moveId,
                                BattlePokemon *defender, s32 checkMode);

#endif
