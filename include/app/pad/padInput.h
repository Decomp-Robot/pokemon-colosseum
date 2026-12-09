#ifndef APP_PAD_PADINPUT_H
#define APP_PAD_PADINPUT_H

#include "pokemon/types.h"

typedef enum PadInputButton {
    PAD_INPUT_BUTTON_LEFT  = 0x0001,
    PAD_INPUT_BUTTON_RIGHT = 0x0002,
    PAD_INPUT_BUTTON_DOWN  = 0x0004,
    PAD_INPUT_BUTTON_UP    = 0x0008,
    PAD_INPUT_TRIGGER_Z    = 0x0010,
    PAD_INPUT_TRIGGER_R    = 0x0020,
    PAD_INPUT_TRIGGER_L    = 0x0040,
    PAD_INPUT_BUTTON_A     = 0x0100,
    PAD_INPUT_BUTTON_B     = 0x0200,
    PAD_INPUT_BUTTON_X     = 0x0400,
    PAD_INPUT_BUTTON_Y     = 0x0800,
    PAD_INPUT_BUTTON_START = 0x1000,
} PadInputButton;

u32 padGetButtons(u32 port);
u32 padGetButtonChanges(u32 port);

#endif
