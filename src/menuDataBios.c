#include <dolphin/os.h>
#include <metrotrk/MWCriticalSection_gc.h>

void MWEnterCriticalSection(BOOL *section)
{
    *section = OSDisableInterrupts();
}
