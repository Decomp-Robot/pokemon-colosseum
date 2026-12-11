#include "app/floor/floorDataBios.h"
#include "GSAPI/GSmem/GSmem.h"
#include "GSAPI/pslist/pslist.h"
#include "main.h"
#include <dolphin/os.h>
#include <sysdolphin/baselib/debug.h>

typedef enum GSdvdErrorState {
    GSDVD_ERROR_STATE_IDLE,
    GSDVD_ERROR_STATE_COVEROPEN,
    GSDVD_ERROR_STATE_COVEROPEN_WAIT,
    GSDVD_ERROR_STATE_NODISC,
    GSDVD_ERROR_STATE_NODISC_WAIT,
    GSDVD_ERROR_STATE_WRONGDISC,
    GSDVD_ERROR_STATE_WRONGDISC_WAIT,
    GSDVD_ERROR_STATE_RETRY,
    GSDVD_ERROR_STATE_RETRY_WAIT,
    GSDVD_ERROR_STATE_FATAL,
    GSDVD_ERROR_STATE_FATAL_WAIT
} GSdvdErrorState;

static FloorCharacterBios *floorCharacterBiosAllocSlots(u32 size);
static FloorCharacterBios *floorCharacterBiosClaimSlot(void);
static FloorCharacterBios *floorCharacterBiosGetSlotByFileInfo(DVDFileInfo *fileInfo);
static void floorCharacterBiosClearSlots(void);

static const int dvdMessageNone = 1;
int dvdFatalErrorMessageId = dvdMessageNone;
static const char *gameCode = "GC6J";
static const char *makerCode = "01";

static u32 slotCount;
static FloorCharacterBios *slotBase;
GSdvdErrorState dvdDriveState;

static const s32 slotPoolAlignment = 32;
static const u8 driveStatusPriority = 19;

#define GSDVD_ASSERT(line, cond) ((cond) ? (void)0 : HSD_AssertFail("GSdvd.c", (line), #cond))

FloorCharacterBios *floorDataBiosOpen(char *path)
{
    FloorCharacterBios *bios;

    bios = floorCharacterBiosClaimSlot();
    if (bios == NULL) {
        return NULL;
    }
    if (DVDOpen(path, &bios->fileInfo) == FALSE) {
        GSDVD_ASSERT(618, FALSE);
        floorCharacterBiosReleaseSlot(bios);
        return NULL;
    }
    return bios;
}

void floorDataBiosStartup(int argc, char **argv, u32 startupOption)
{
}

BOOL floorDataBiosInit(u32 count)
{
    DVDDiskID *diskId;
    u32 i;

    slotCount = count;
    slotBase = floorCharacterBiosAllocSlots(count * sizeof(FloorCharacterBios));
    if (slotBase == NULL) {
        return FALSE;
    }
    floorCharacterBiosClearSlots();
    DVDInit();
    if (getTargetKind() != TARGET_KIND_UNK4) {
        switch (getLanguageKind()) {
        case LANGUAGE_KIND_JAPANESE:
            gameCode = "GC6J";
            break;
        case LANGUAGE_KIND_ENGLISH:
            gameCode = "GC6E";
            break;
        case LANGUAGE_KIND_UNK2:
            gameCode = "GC6E";
            break;
        }

        diskId = DVDGetCurrentDiskID();
        for (i = 0; i < sizeof(diskId->gameName); i++) {
            diskId->gameName[i] = gameCode[i];
        }
        for (i = 0; i < sizeof(diskId->company); i++) {
            diskId->company[i] = makerCode[i];
        }
        diskId->diskNumber = 0;
        diskId->gameVersion = 0;
    }
    DVDSetAutoFatalMessaging(TRUE);
    pslistRegister(PSLIST_KIND_FRAME, driveStatusPriority, 0, floorCheckDriveStatus);
    return TRUE;
}

void floorCharacterBiosReadComplete(s32 result, DVDFileInfo *fileInfo)
{
    FloorCharacterBios *bios;

    bios = floorCharacterBiosGetSlotByFileInfo(fileInfo);
    if (bios != NULL && bios->callback != NULL) {
        bios->callback(result, bios);
    }
}

static FloorCharacterBios *floorCharacterBiosGetSlotByFileInfo(DVDFileInfo *fileInfo)
{
    u32 i;

    for (i = 0; i < slotCount; i++) {
        if (slotBase[i].inUse && &slotBase[i].fileInfo == fileInfo) {
            return slotBase + i;
        }
    }
    return NULL;
}

void floorCharacterBiosReleaseSlot(FloorCharacterBios *bios)
{
    BOOL enabled;

    enabled = OSDisableInterrupts();
    bios->inUse = FALSE;
    OSRestoreInterrupts(enabled);
}

static FloorCharacterBios *floorCharacterBiosClaimSlot(void)
{
    u32 i;
    FloorCharacterBios *bios;
    BOOL enabled;

    enabled = OSDisableInterrupts();
    bios = NULL;
    for (i = 0; i < slotCount; i++) {
        if (slotBase[i].inUse != TRUE) {
            slotBase[i].inUse = TRUE;
            bios = slotBase + i;
            break;
        }
    }
    OSRestoreInterrupts(enabled);
    return bios;
}

static void floorCharacterBiosClearSlots(void)
{
    u32 i;

    for (i = 0; i < slotCount; i++) {
        slotBase[i].inUse = FALSE;
    }
}

static FloorCharacterBios *floorCharacterBiosAllocSlots(u32 size)
{
    GSmemHandle handle;

    handle = GSmemAlloc(size, slotPoolAlignment);
    if (handle != 0) {
        return GSmemLock(handle);
    }
    return NULL;
}
