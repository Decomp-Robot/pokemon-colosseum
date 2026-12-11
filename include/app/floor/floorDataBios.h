#ifndef APP_FLOOR_FLOORDATABIOS_H
#define APP_FLOOR_FLOORDATABIOS_H

#include "app/floor/floorCharacterBios.h"

#ifdef __cplusplus
extern "C" {
#endif

FloorCharacterBios *floorDataBiosOpen(char *path);
void floorDataBiosStartup(int argc, char **argv, u32 startupOption);
BOOL floorDataBiosInit(u32 count);
void floorCheckDriveStatus(u32 entryId, u32 data);

#ifdef __cplusplus
}
#endif

#endif
