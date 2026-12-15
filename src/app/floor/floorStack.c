#include "app/floor/floorStack.h"
#include "app/script/script.h"
#include "GSAPI/GSthread/GSthread.h"

static inline void floorStackSuspendEntryScript(FloorStackEntry *entry)
{
    GSthread *thread;

    if (entry != 0) {
        entry->scriptRunEnabled = 0;
        thread = scriptGetTaskThread(entry->scriptTaskHandle);
        if (thread != 0) {
            GSthreadSuspend(thread);
        }
    }
}

void floorStackSuspendEntryScripts(void)
{
    s32 i;
    FloorStackEntry *entry;

    for (i = 0; i < floorStackGetEntryCapacity(); i++) {
        entry = floorStackGetEntryAt(i);
        if (entry->inUse) {
            floorStackSuspendEntryScript(entry);
        }
    }
}

void floorStackRemoveAllEntries(u8 freeWalkList)
{
    s32 i;
    FloorStackEntry *entry;

    for (i = 0; i < floorStackGetEntryCapacity(); i++) {
        entry = floorStackGetEntryAt(i);
        if (entry->inUse) {
            floorStackRemoveEntry(entry, freeWalkList);
        }
    }
}
