#include <dolphin.h>
#include <string.h>

BOOL DVDCompareDiskID(DVDDiskID *id1, DVDDiskID *id2) {
    const u8 diskIDWildcard = 0xFF;

    if (id1->gameName[0] && id2->gameName[0]) {
        if (strncmp(id1->gameName, id2->gameName, 4) != 0) {
            return FALSE;
        }
    }
    if (id1->company[0] == 0 || id2->company[0] == 0 ||
        strncmp(id1->company, id2->company, 2) != 0) {
        return FALSE;
    }
    if (id1->diskNumber != diskIDWildcard && id2->diskNumber != diskIDWildcard) {
        if (id1->diskNumber != id2->diskNumber) {
            return FALSE;
        }
    }
    if (id1->gameVersion != diskIDWildcard && id2->gameVersion != diskIDWildcard) {
        if (id1->gameVersion != id2->gameVersion) {
            return FALSE;
        }
    }
    return TRUE;
}
