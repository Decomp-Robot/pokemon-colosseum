#ifndef APP_MENU_MENUWINDOWMANAGER_H
#define APP_MENU_MENUWINDOWMANAGER_H

#include "app/menu/menuWindow.h"

#include <stdarg.h>

#ifdef __cplusplus
extern "C" {
#endif

MenuWindow *menuWindowCreate(int *selectionOut, MenuWindowId windowId, MenuWindowId parentId, u32 flags,
                             int valueCount, va_list args);
int menuWindowGetSelection(MenuWindowId windowId);
int menuWindowSetWaitSelection(MenuWindowId windowId, u8 waitForSelection);
MenuWindowId menuWindowGetCurrentId(void);
int menuWindowRelease(MenuWindow *window, MenuWindowCloseMode closeMode);
MenuWindowData *getWindowData(MenuWindowId windowId);
u8 menuWindowGetVisibleRows(MenuWindowId windowId);
MenuCursor swapSavedMenuCursor(u16 slot, MenuCursor *cursor);

#ifdef __cplusplus
}
#endif

#endif
