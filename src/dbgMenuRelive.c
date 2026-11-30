#include <libc/string.h>

#include "app/menu/debugMenu.h"

#define DBG_MENU_RELIVE_RECORD_SIZE 24

int dbgMenuReliveItemCreate(MenuWindow *window)
{
    if (window->mode == MENU_WINDOW_MODE_CREATE) {
        void *record = dbgMenuAllocateRecord(window, DBG_MENU_RELIVE_RECORD_SIZE);
        if (record != 0) {
            memcpy(record, window->values[MENU_VALUE_SLOT_0].pointer, DBG_MENU_RELIVE_RECORD_SIZE);
        }
    }
    return 0;
}
