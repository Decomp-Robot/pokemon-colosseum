#include <dolphin.h>
#include <dolphin/exi.h>
#include <dolphin/hw_regs.h>

typedef enum DBGCommand {
    DBG_CMD_READ_MEMORY = 0x20000000,
    DBG_CMD_READ_MAILBOX = 0x40000000,
    DBG_CMD_READ_STATUS = 0x60000000,
    DBG_CMD_WRITE_MEMORY = 0xa0000000,
    DBG_CMD_WRITE_MAILBOX = 0xc0000000
} DBGCommand;

typedef enum DBGMailboxFlags {
    DBG_MAIL_RECV_PENDING = 1 << 0,
    DBG_MAIL_SEND_BUSY = 1 << 1
} DBGMailboxFlags;

#define DBG_MAIL_PAYLOAD_MASK   0x1fffffffu
#define DBG_MAIL_TAG_MASK       0x1f000000u
#define DBG_MAIL_TAG            0x1f000000u
#define DBG_MAIL_LENGTH_MASK    0x7fffu
#define DBG_SEQUENCE_BUFFER_BIT (1u << 0)
#define DBG_MAIL_BUFFER_BIT     (DBG_SEQUENCE_BUFFER_BIT << 16)

static const u32 DBG_MEMORY_ADDRESS_MASK = 0x1fffc;
static const int DBG_MEMORY_ADDRESS_SHIFT = 8;

static const u32 DBG_SEND_BUFFER_BASE = 0x1c000;
static const u32 DBG_RECV_BUFFER_BASE = 0x1e000;
static const u32 DBG_BUFFER_STRIDE = 0x1000;

static const u32 PI_INTR_DEBUG = 1 << 12;

static MTRCallbackType MTRCallback;
typedef void (*DBGCallbackType)(u32, OSContext*);
static DBGCallbackType DBGCallback;

static u32 SendMailData;
static s32 RecvDataLeng;

static u8* pEXIInputFlag;
static u8 EXIInputFlag;

static u8 SendCount = 128;

#define IS_TRUE(x)         ((x) != FALSE)
#define IS_FALSE(x)        !IS_TRUE(x)
#define ROUND_UP(x, align) (((x) + (align)-1) & (-(align)))

#define EXI2_CSR  EXI_REG(EXI_CHAN_2, EXI_REG_CSR)
#define EXI2_CR   EXI_REG(EXI_CHAN_2, EXI_REG_CR)
#define EXI2_DATA EXI_REG(EXI_CHAN_2, EXI_REG_DATA)

void DBGEXIInit(void) {
    __OSMaskInterrupts(OS_INTERRUPTMASK_EXI_2);
    EXI2_CSR = 0;
}

static u32 DBGEXISelect(u32 frequency) {
    u32 regs = EXI2_CSR;
    regs &= EXI_CSR_SELECT_MASK;
    regs |= EXI_CSR_CS0 | (frequency << EXI_CSR_CLK_SHIFT);
    EXI2_CSR = regs;
    return TRUE;
}

BOOL DBGEXIDeselect(void) {
    EXI2_CSR &= EXI_CSR_SELECT_MASK;
    return TRUE;
}

static BOOL DBGEXISync(void) {
    while (EXI2_CR & EXI_CR_TSTART) {
    }

    return TRUE;
}

static BOOL DBGEXIImm(void* buffer, s32 bytecounter, u32 mode) {
    u32 value;
    int i;

    if (mode != EXI_READ) {
        value = 0;
        for (i = 0; i < bytecounter; i++) {
            u8* byte = ((u8*)buffer) + i;
            value |= *byte << ((3 - i) << 3);
        }
        EXI2_DATA = value;
    }

    EXI2_CR = EXI_CR_TSTART | (mode << EXI_CR_RW_SHIFT) | ((bytecounter - 1) << EXI_CR_TLEN_SHIFT);
    DBGEXISync();

    if (mode == EXI_READ) {
        u8* dst = buffer;
        value = EXI2_DATA;
        for (i = 0; i < bytecounter; i++) {
            *dst++ = value >> ((3 - i) << 3);
        }
    }

    return TRUE;
}

void DBGEXIClearInterrupts(void) {}

void DBGCheckID(void) {}

static BOOL DBGWriteMailbox(u32 mail) {
    u32 opcode = DBG_CMD_WRITE_MAILBOX;
    u32 command;
    u32 payload = mail & DBG_MAIL_PAYLOAD_MASK;
    BOOL total = FALSE;

    DBGEXISelect(EXI_FREQ_16M);
    command = payload | opcode;
    total |= IS_FALSE(DBGEXIImm(&command, sizeof(command), EXI_WRITE));
    total |= IS_FALSE(DBGEXISync());
    total |= IS_FALSE(DBGEXIDeselect());

    return IS_FALSE(total);
}

#pragma dont_inline on
static BOOL DBGReadStatus(u32* status) {
    BOOL total = FALSE;
    u32 command;

    DBGEXISelect(EXI_FREQ_16M);

    command = DBG_CMD_READ_STATUS;
    total |= IS_FALSE(DBGEXIImm(&command, 2, EXI_WRITE));
    total |= IS_FALSE(DBGEXISync());

    total |= IS_FALSE(DBGEXIImm(status, 4, EXI_READ));
    total |= IS_FALSE(DBGEXISync());

    total |= IS_FALSE(DBGEXIDeselect());

    return IS_FALSE(total);
}
#pragma dont_inline reset

static BOOL DBGRead(u32 address, u32* buffer, s32 size) {
    BOOL total = FALSE;
    u32* buf_p = buffer;
    u32 command;
    u32 v;

    DBGEXISelect(EXI_FREQ_16M);

    command = DBG_CMD_READ_MEMORY | ((address & DBG_MEMORY_ADDRESS_MASK) << DBG_MEMORY_ADDRESS_SHIFT);
    total |= IS_FALSE(DBGEXIImm(&command, sizeof(command), EXI_WRITE));
    total |= IS_FALSE(DBGEXISync());

    while (size != 0) {
        total |= IS_FALSE(DBGEXIImm(&v, sizeof(v), EXI_READ));
        total |= IS_FALSE(DBGEXISync());

        *buf_p++ = v;

        size -= 4;
        if (size < 0) {
            size = 0;
        }
    }

    total |= IS_FALSE(DBGEXIDeselect());
    return IS_FALSE(total);
}

static BOOL DBGWrite(u32 address, void* buffer, s32 size) {
    BOOL total = FALSE;
    u32* buf_p = buffer;
    u32 command;
    u32 v;

    DBGEXISelect(EXI_FREQ_16M);

    command = DBG_CMD_WRITE_MEMORY | ((address & DBG_MEMORY_ADDRESS_MASK) << DBG_MEMORY_ADDRESS_SHIFT);
    total |= IS_FALSE(DBGEXIImm(&command, sizeof(command), EXI_WRITE));
    total |= IS_FALSE(DBGEXISync());

    while (size != 0) {
        v = *buf_p++;

        total |= IS_FALSE(DBGEXIImm(&v, sizeof(v), EXI_WRITE));
        total |= IS_FALSE(DBGEXISync());

        size -= 4;
        if (size < 0) {
            size = 0;
        }
    }

    total |= IS_FALSE(DBGEXIDeselect());
    return IS_FALSE(total);
}

inline static BOOL _DBGReadMailbox(u32* value) {
    BOOL total = FALSE;
    u32 command;

    DBGEXISelect(EXI_FREQ_16M);

    command = DBG_CMD_READ_MAILBOX;
    total |= IS_FALSE(DBGEXIImm(&command, 2, EXI_WRITE));
    total |= IS_FALSE(DBGEXISync());

    total |= IS_FALSE(DBGEXIImm(value, 4, EXI_READ));
    total |= IS_FALSE(DBGEXISync());

    total |= IS_FALSE(DBGEXIDeselect());

    return IS_FALSE(total);
}

#pragma dont_inline on
static BOOL DBGReadMailbox(u32* value) {
    return _DBGReadMailbox(value);
}
#pragma dont_inline reset

static void MWCallback(u32 interrupt, OSContext* context) {
    EXIInputFlag = TRUE;
    if (MTRCallback != NULL) {
        MTRCallback(0);
    }
}

static void DBGHandler(__OSInterrupt interrupt, OSContext* context) {
    *__PIRegs = PI_INTR_DEBUG;
    if (DBGCallback != NULL) {
        DBGCallback(interrupt, context);
    }
}

void DBInitComm(u8** inputFlagPtr, MTRCallbackType mtrCallback) {
    BOOL interrupts = OSDisableInterrupts();
    pEXIInputFlag   = &EXIInputFlag;
    *inputFlagPtr   = pEXIInputFlag;
    MTRCallback     = mtrCallback;
    DBGEXIInit();
    OSRestoreInterrupts(interrupts);
}

void DBInitInterrupts(void) {
    __OSMaskInterrupts(OS_INTERRUPTMASK_EXI_2);
    __OSMaskInterrupts(OS_INTERRUPTMASK_PI_DEBUG);
    DBGCallback = &MWCallback;
    __OSSetInterruptHandler(__OS_INTERRUPT_PI_DEBUG, DBGHandler);
    __OSUnmaskInterrupts(OS_INTERRUPTMASK_PI_DEBUG);
}

static void CheckMailBox(void) {
    u32 mail;
    DBGReadMailbox(&mail);
    if ((mail & DBG_MAIL_RECV_PENDING) != FALSE) {
        DBGReadStatus(&mail);
        mail &= DBG_MAIL_PAYLOAD_MASK;

        if ((mail & DBG_MAIL_TAG_MASK) == DBG_MAIL_TAG) {
            SendMailData = mail;
            RecvDataLeng = mail & DBG_MAIL_LENGTH_MASK;
            EXIInputFlag = TRUE;
        }
    }
}

u32 DBQueryData(void) {
    EXIInputFlag = 0;
    if (RecvDataLeng == 0) {
        BOOL interrupts = OSDisableInterrupts();
        CheckMailBox();
        OSRestoreInterrupts(interrupts);
    }
    return RecvDataLeng;
}

BOOL DBRead(u32* buffer, s32 count) {
    BOOL interrupts = OSDisableInterrupts();
    u32 offset = (SendMailData & DBG_MAIL_BUFFER_BIT) != FALSE ? DBG_BUFFER_STRIDE : 0;

    DBGRead(offset + DBG_RECV_BUFFER_BASE, buffer, ROUND_UP(count, 4));

    RecvDataLeng = 0;
    EXIInputFlag = 0;

    OSRestoreInterrupts(interrupts);
    return FALSE;
}

BOOL DBWrite(void* src, u32 size) {
    u32 offset;
    u32 sequence;
    u32 busyFlag;
    BOOL interrupts = OSDisableInterrupts();

    do {
        _DBGReadMailbox(&busyFlag);
    } while (busyFlag & DBG_MAIL_SEND_BUSY);

    SendCount++;
    offset = (SendCount & DBG_SEQUENCE_BUFFER_BIT) != FALSE ? DBG_BUFFER_STRIDE : 0;

    while (!DBGWrite(offset | DBG_SEND_BUFFER_BASE, src, ROUND_UP(size, 4))) {
    }

    do {
        _DBGReadMailbox(&busyFlag);
    } while (busyFlag & DBG_MAIL_SEND_BUSY);

    sequence = SendCount;
    while (!DBGWriteMailbox(DBG_MAIL_TAG | (sequence << 16) | size)) {
    }

    do {
        while (!_DBGReadMailbox(&busyFlag)) {
        }
    } while (busyFlag & DBG_MAIL_SEND_BUSY);

    OSRestoreInterrupts(interrupts);
    return FALSE;
}

void DBOpen(void) {}

void DBClose(void) {}
