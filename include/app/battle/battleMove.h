#ifndef APP_BATTLE_BATTLEMOVE_H
#define APP_BATTLE_BATTLEMOVE_H

#include "pokemon/types.h"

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

/*
 * Move values the battle modules share.  The adjusted type is the type a
 * move really has once battle effects have changed it; the match-up of that
 * type against the defender is reported as a TypeEffectiveness code.
 */
u16 zz_move_get_adjusted_type(void *battle, u16 move, void *pokemon);
s16 zz_80239500_(void *battle, u16 move);
u16 zz_8023793C_(void *battle, void *defender, u16 moveType, s16 power);

/*
 * Checks whether the battle allows the attacker to use the move against the
 * defender.  It reports -1, 0 or 1, and the callers treat 0 as forbidden and
 * both other results as usable.
 */
s32 zz_8025C264_(void *battle, void *attacker, u16 move, void *defender, s32 flags);

#endif
