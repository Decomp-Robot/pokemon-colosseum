#ifndef APP_FLOOR_FLOORCAMERA_H
#define APP_FLOOR_FLOORCAMERA_H

#include "pokemon/types.h"

typedef enum FloorCameraEditorMode {
    FLOOR_CAMERA_EDITOR_FOLLOW,
    FLOOR_CAMERA_EDITOR_UNK1,
    FLOOR_CAMERA_EDITOR_UNK2,
    FLOOR_CAMERA_EDITOR_UNK3,
    FLOOR_CAMERA_EDITOR_UNK4,
    FLOOR_CAMERA_EDITOR_ROTATE,
    FLOOR_CAMERA_EDITOR_MOVE,
} FloorCameraEditorMode;

#ifdef __cplusplus
extern "C" {
#endif

void floorCameraResetEditor(void);
u8 floorCameraSetEditorMode(u8 mode);

#ifdef __cplusplus
}
#endif

#endif
