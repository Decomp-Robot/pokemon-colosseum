#include "MWTrace.h"
#include "dispatch.h"
#include "dolphin_trk_glue.h"
#include "msgbuf.h"
#include "packet.h"

DSError TRKDispatchMessage(TRKBuffer* buffer) {
    DSError err = kDispatchError;
    const TRKPacketPrefix* header = (const TRKPacketPrefix*)buffer->data;

    TRKSetBufferPosition(buffer, 0);
    MWTRACE(kTRKTraceGeneral, "Dispatch command 0x%08x\n", (unsigned)header->command);

    switch (header->command) {
    case TRK_CMD_Connect:
        err = TRKDoConnect(buffer);
        break;
    case TRK_CMD_Disconnect:
        err = TRKDoDisconnect(buffer);
        break;
    case TRK_CMD_Reset:
        err = TRKDoReset(buffer);
        break;
    case TRK_CMD_Override:
        err = TRKDoOverride(buffer);
        break;
    case TRK_CMD_Versions:
        err = TRKDoVersions(buffer);
        break;
    case TRK_CMD_SupportMask:
        err = TRKDoSupportMask(buffer);
        break;
    case TRK_CMD_ReadMemory:
        err = TRKDoReadMemory(buffer);
        break;
    case TRK_CMD_WriteMemory:
        err = TRKDoWriteMemory(buffer);
        break;
    case TRK_CMD_ReadRegisters:
        err = TRKDoReadRegisters(buffer);
        break;
    case TRK_CMD_WriteRegisters:
        err = TRKDoWriteRegisters(buffer);
        break;
    case TRK_CMD_Continue:
        err = TRKDoContinue(buffer);
        break;
    case TRK_CMD_Step:
        err = TRKDoStep(buffer);
        break;
    case TRK_CMD_Stop:
        err = TRKDoStop(buffer);
        break;
    case TRK_CMD_SetOption:
        err = TRKDoSetOption(buffer);
        break;
    }

    MWTRACE(kTRKTraceGeneral, "Dispatch complete err = %ld\n", err);
    return err;
}

DSError TRKInitializeDispatcher(void) {
    return kNoError;
}
