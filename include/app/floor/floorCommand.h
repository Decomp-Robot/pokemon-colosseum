#ifndef APP_FLOOR_FLOORCOMMAND_H
#define APP_FLOOR_FLOORCOMMAND_H

#include "app/message/message.h"

typedef struct FloorCommandVisual {
    u8 reserved[3];
    u8 alpha;
} FloorCommandVisual;

typedef union FloorCommandData {
    u32 value;
    FloorCommandVisual visual;
} FloorCommandData;

typedef struct FloorCommandEntry {
    u8 unk_00[6];
    s16 command;
    u8 unk_08[68];
    MessageId messageId; /* 0x4C */
    u8 unk_50[2];       /* 0x50 */
    s16 offsetA;
    s16 textX;          /* 0x54 */
    s16 textY;          /* 0x56 */
    u8 unk_58[12];
    FloorCommandData data;
} FloorCommandEntry;

void floorCommandSetAvailable(FloorCommandEntry *entry, u8 available);

#endif
