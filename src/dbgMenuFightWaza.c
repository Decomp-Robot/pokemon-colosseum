#include "app/menu/dbgMenuFightWaza.h"

#include "app/battle/battleMove.h"
#include "pokemon/battlePokemon.h"
#include "app/floor/floorCommand.h"
#include "app/menu/debugMenu.h"
#include "app/menu/menuWindow.h"
#include "app/menu/screenElement.h"
#include "app/message/message.h"

void dbgMenuFightWaza(MenuWindow *window, FloorCommandEntry *entry)
{
    MenuWindowId subjectId;
    MenuWindow *subject;
    const DbgMenuLog *record;
    const s32 *selectedMoveIndex;
    Pokemon *pokemon;
    u32 color;
    MessageId description;
    u32 accuracy;
    u32 power;
    s16 ppLabelWidth;
    s16 ppRowWidth;
    s16 currentPpWidth;
    u16 moveId;
    s32 indicatorIndex = -1;

    subjectId = menuValueGet(window, MENU_VALUE_SLOT_0);
    subject = menuWindowGetById(subjectId);
    if (subject == 0) {
        return;
    }
    record = dbgMenuGetRecord(subject);
    if (record == 0) {
        return;
    }
    selectedMoveIndex = (const s32 *)menuValueGet(window, MENU_VALUE_SLOT_1);
    if (*selectedMoveIndex < 0) {
        return;
    }
    pokemon = battlePokemonGetRecord(record->battler);
    if (pokemon == 0) {
        return;
    }
    moveId = battlePokemonGetValue(pokemon, 0, BATTLE_POKEMON_VALUE_MOVE,
                                   *selectedMoveIndex);
    color = getMenuEntryColor(window, entry);

    switch (entry->command) {
    case SCREEN_ELEMENT_FIGHT_WAZA_SELECT_MOVE_1:
    case SCREEN_ELEMENT_FIGHT_WAZA_SELECT_MOVE_2:
    case SCREEN_ELEMENT_FIGHT_WAZA_SELECT_MOVE_3:
    case SCREEN_ELEMENT_FIGHT_WAZA_SELECT_MOVE_4:
        switch (entry->command) {
        case SCREEN_ELEMENT_FIGHT_WAZA_SELECT_MOVE_1:
            indicatorIndex = 0;
            break;
        case SCREEN_ELEMENT_FIGHT_WAZA_SELECT_MOVE_2:
            indicatorIndex = 1;
            break;
        case SCREEN_ELEMENT_FIGHT_WAZA_SELECT_MOVE_3:
            indicatorIndex = 2;
            break;
        case SCREEN_ELEMENT_FIGHT_WAZA_SELECT_MOVE_4:
            indicatorIndex = 3;
            break;
        }
        if (indicatorIndex == *selectedMoveIndex) {
            floorCommandSetAvailable(entry, 1);
        } else {
            floorCommandSetAvailable(entry, 0);
        }
        break;
    case SCREEN_ELEMENT_FIGHT_WAZA_TYPE_ICON:
        showMenuMessage(0, 0, window, record->moves[*selectedMoveIndex].typeIconId, 0);
        break;
    case SCREEN_ELEMENT_FIGHT_WAZA_DESCRIPTION:
        description = moveGetAttribute(0, moveId, MOVE_ATTRIBUTE_DESCRIPTION_MESSAGE, 0);
        drawMessageWithVariables(0, 0, entry->textX, entry->textY, color, description);
        break;
    case SCREEN_ELEMENT_FIGHT_WAZA_ACCURACY:
        accuracy = moveGetAttribute(0, moveId, MOVE_ATTRIBUTE_ACCURACY, 0);
        if (accuracy <= 1) {
            messageDrawRightAligned(0, 0, entry->textX, entry->textY, color,
                                    MESSAGE_ID_THREE_DASHES);
        } else {
            setMessageVariable(MESSAGE_VARIABLE_NUMBER, accuracy);
            messageDrawRightAligned(0, 0, entry->textX, entry->textY, color,
                                    MESSAGE_ID_INSERT_NUMBER);
        }
        break;
    case SCREEN_ELEMENT_FIGHT_WAZA_POWER:
        power = moveGetAttribute(0, moveId, MOVE_ATTRIBUTE_POWER, 0);
        if (power <= 1) {
            messageDrawRightAligned(0, 0, entry->textX, entry->textY, color,
                                    MESSAGE_ID_THREE_DASHES);
        } else {
            setMessageVariable(MESSAGE_VARIABLE_NUMBER, power);
            messageDrawRightAligned(0, 0, entry->textX, entry->textY, color,
                                    MESSAGE_ID_INSERT_NUMBER);
        }
        break;
    case SCREEN_ELEMENT_FIGHT_WAZA_NAME:
        setMessageTextVariable(record->moves[*selectedMoveIndex].moveName);
        drawMessage(0, 0, color, MESSAGE_ID_INSERT_TEXT);
        break;
    case SCREEN_ELEMENT_FIGHT_WAZA_PP:
        ppLabelWidth = measureMessage(MESSAGE_ID_PP) >> 16;
        ppRowWidth = entry->textX - ppLabelWidth;
        drawMessage(0, 0, color, MESSAGE_ID_PP);
        currentPpWidth = (ppRowWidth - (s16)(measureMessage(MESSAGE_ID_SLASH) >> 16)) / 2;
        drawMessage(ppLabelWidth + currentPpWidth, 0, color, MESSAGE_ID_SLASH);
        setMessageVariable(MESSAGE_VARIABLE_NUMBER, record->moves[*selectedMoveIndex].currentPP);
        drawMessageWithVariables(ppLabelWidth, 0, currentPpWidth, entry->textY, color,
                                 MESSAGE_ID_NUMBER_TEMPLATE);
        setMessageVariable(MESSAGE_VARIABLE_NUMBER, record->moves[*selectedMoveIndex].maxPP);
        drawMessageWithVariables(ppLabelWidth, 0, ppRowWidth, entry->textY, color,
                                 MESSAGE_ID_NUMBER_TEMPLATE);
        break;
    }
}
