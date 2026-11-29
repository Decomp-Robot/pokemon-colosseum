#ifndef APP_FLOOR_FLOOR_H
#define APP_FLOOR_FLOOR_H

#include "app/floor/floorRead.h"

typedef u32 FloorScriptId;

#ifdef __cplusplus
extern "C" {
#endif

void requestFloorOpen(enum RoomId roomId);
void setFloorTransitionScripts(FloorScriptId firstScript, FloorScriptId secondScript);

#ifdef __cplusplus
}
#endif

#endif
