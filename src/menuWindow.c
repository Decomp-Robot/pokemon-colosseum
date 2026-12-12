#include "app/menu/menuWindow.h"
#include "app/menu/menuWindowManager.h"
#include "app/task/task.h"
#include "GSAPI/GSdebug.h"

#include <stdarg.h>
#include <stddef.h>

int menuCloseSync(MenuWindowId windowId, u8 waitUntilClosed) {
    if (waitUntilClosed) {
        while (1) {
            if (menuWindowGetById(windowId) == NULL) {
                return 0;
            }
            if (getCurrentTask() == NULL) {
                GSdebugPrintfNoFloat("%s(0x%08x)  スレッドから呼ぶようにしてください\n", __func__, windowId);
                break;
            }
            waitFrame();
        }
    } else {
        return menuWindowGetById(windowId) != NULL;
    }

    return 0;
}

void menuWindowReleaseForFloorTransition(void) {
    menuWindowRelease(NULL, MENU_WINDOW_CLOSE_KEEP_RESIDENT);
}

void menuWindowReleaseForModeCleanup(int unused) {
    (void)unused;
    menuWindowRelease(NULL, MENU_WINDOW_CLOSE_KEEP_RESIDENT);
}

void menuWindowCloseSingle(MenuWindowId windowId) {
    MenuWindow *window;

    if (windowId == MENU_WINDOW_NONE) {
        windowId = menuWindowGetCurrentId();
    }

    window = menuWindowGetById(windowId);
    if (window != NULL) {
        menuWindowRelease(window, MENU_WINDOW_CLOSE_ALL);
        menuCloseSync(windowId, MENU_WINDOW_DONT_WAIT_FOR_CLOSE);
    }
}

int menuWindowClose(MenuWindowId windowId, MenuWindowCloseMode closeMode, u8 waitUntilClosed) {
    MenuWindow *window;

    window = menuWindowGetById(windowId);
    if (window == NULL) {
        return 1;
    }

    menuWindowRelease(window, closeMode);
    menuCloseSync(windowId, waitUntilClosed);
    return 0;
}

u8 menuWindowIsOpen(MenuWindowId windowId) {
    return menuWindowGetById(windowId) != NULL;
}

int menuWindowOpen(MenuWindowId windowId, u8 waitForSelection) {
    return menuWindowOpenEx(windowId, menuWindowGetCurrentId(), NULL, MENU_WINDOW_NO_FLAGS, waitForSelection, 0);
}

int menuWindowOpenEx(MenuWindowId windowId, MenuWindowId parentId, int *selectionOut, u32 flags,
                     u8 waitForSelection, int valueCount, ...) {
    va_list args;
    MenuWindow *window;
    int selection = 0;

    va_start(args, valueCount);

    window = menuWindowCreate(selectionOut, windowId, parentId, flags, valueCount, args);
    va_end(args);
    if (waitForSelection) {
        MenuWindowData *data;
        int selectedRow;

        menuWindowSetWaitSelection(windowId, waitForSelection);
        selection = menuWindowGetSelection(windowId);

        data = getWindowData(windowId);
        if (data->cursorSlot != 0) {
            MenuCursor cursor = window->cursor;
            swapSavedMenuCursor(data->cursorSlot, &cursor);
        }

        if (selectionOut != NULL) {
            MenuWindow *found = menuWindowGetById(windowId);
            if (found != NULL) {
                selectedRow = found->cursor.pos.row + found->cursor.pos.top;
            } else {
                selectedRow = -1;
            }
            *selectionOut = selectedRow;
        }
    }

    if (flags & MENU_WINDOW_FLAG_AUTO_CLOSE) {
        window = menuWindowGetById(windowId);
        if (window != NULL) {
            menuWindowRelease(window, MENU_WINDOW_CLOSE_ALL);
            menuCloseSync(windowId, waitForSelection);
        }
    }

    return selection;
}

void menuWindowSetPosition(MenuWindowId windowId, u16 posX, u16 posY) {
    MenuWindow *window = menuWindowGetById(windowId);

    if (window != NULL) {
        window->posX = posX;
        window->posY = posY;
    }
}
