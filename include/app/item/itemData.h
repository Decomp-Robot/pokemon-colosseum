#ifndef APP_ITEM_ITEMDATA_H
#define APP_ITEM_ITEMDATA_H

#include "app/message/message.h"
#include "pokemon/types.h"

typedef struct ItemData ItemData;
typedef int (*ItemUseFunc)(u32 item, u32 *result);

typedef enum ItemField {
    ITEM_FIELD_NONE,
    ITEM_FIELD_NAME_MESSAGE,
    ITEM_FIELD_KIND,
    ITEM_FIELD_PRICE,
    ITEM_FIELD_UNK_4,
    ITEM_FIELD_UNK_5,
    ITEM_FIELD_DESCRIPTION_MESSAGE,
    ITEM_FIELD_EFFECT_ID,
    ITEM_FIELD_UNK_8,
    ITEM_FIELD_UNK_9,
    ITEM_FIELD_UNK_10,
    ITEM_FIELD_UNK_11,
    ITEM_FIELD_UNK_12,
    ITEM_FIELD_UNK_13,
    ITEM_FIELD_UNK_14,
    ITEM_FIELD_UNK_15,
    ITEM_FIELD_UNK_16,
    ITEM_FIELD_UNK_17,
    ITEM_FIELD_UNK_18,
    ITEM_FIELD_UNK_19,
    ITEM_FIELD_UNK_20,
    ITEM_FIELD_UNK_21,
    ITEM_FIELD_UNK_22,
    ITEM_FIELD_UNK_23,
    ITEM_FIELD_UNK_24,
    ITEM_FIELD_UNK_25,
    ITEM_FIELD_UNK_26,
    ITEM_FIELD_POCKET_ITEM_ID,
    ITEM_FIELD_POCKET_ITEM_COUNT,
    ITEM_FIELD_UNK_29,
    ITEM_FIELD_UNK_30,
    ITEM_FIELD_UNK_31,
    ITEM_FIELD_UNK_32,
    ITEM_FIELD_UNK_33,
    ITEM_FIELD_COUNT,
} ItemField;

typedef enum ItemGiveIndex {
    ITEM_GIVE_INDEX_INVALID = 255,
} ItemGiveIndex;

typedef enum ItemUseResult {
    ITEM_USE_RESULT_NONE,
    ITEM_USE_RESULT_USED,
    ITEM_USE_RESULT_CANCELLED,
} ItemUseResult;

#ifdef __cplusplus
extern "C" {
#endif

ItemData *getItemDataById(u16 itemId);
u8 getItemGiveIndex(ItemData *data);
int getItemKind(ItemData *data);
MessageId getItemNameMessage(ItemData *data);
u32 getItemField(const void *record, u16 itemId, ItemField field, u32 argument);
ItemUseFunc getBattleUseItemFunc(ItemData *data);
ItemUseFunc getFieldUseItemFunc(ItemData *data);

#ifdef __cplusplus
}
#endif

#endif
