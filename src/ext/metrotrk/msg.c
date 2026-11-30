#include "MWTrace.h"
#include "dolphin_trk_glue.h"
#include "msgbuf.h"

DSError TRKMessageSend(TRKBuffer* buffer) {
    UARTError err = TRKWriteUARTN(buffer->data, buffer->length);

    MWTRACE(kTRKTraceGeneral, "MessageSend : cc_write returned %ld\n", (long)err);
    return kNoError;
}
