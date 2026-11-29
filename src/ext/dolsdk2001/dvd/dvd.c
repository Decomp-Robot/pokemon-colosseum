#include <dolphin.h>
#include <dolphin/os.h>
#include <dolphin/dvd.h>
#include <dolphin/hw_regs.h>

#include "__os.h"
#include "__dvd.h"

typedef void (*DVDLowCallback)(unsigned long intType);
typedef void (*DVDCommandChecker)(DVDCommandBlock *block, DVDLowCallback callback);

#define DI_INTERRUPT_ENABLE_MASK 0x2A
#define DI_COVER_OPEN_BIT 0x01
#define DI_COVER_INTERRUPT_SHIFT 2

#define DVD_DRIVE_ERROR_MASK 0x00FFFFFF
#define DVD_DRIVE_STATUS_MASK 0xFF000000

typedef enum DVDErrorCategory {
    DVD_ERROR_HANDLE_STATUS,
    DVD_ERROR_FATAL,
    DVD_ERROR_STOP_AND_RETRY,
    DVD_ERROR_RETRY_STATE,
} DVDErrorCategory;

typedef enum DVDResumeState {
    DVD_RESUME_NONE,
    DVD_RESUME_WRONG_DISK,
    DVD_RESUME_RETRY,
    DVD_RESUME_NO_DISK,
    DVD_RESUME_COVER_OPEN,
    DVD_RESUME_FATAL,
    DVD_RESUME_COVER_CLOSED,
    DVD_RESUME_ABORT,
} DVDResumeState;

typedef enum DVDStreamPhase {
    DVD_STREAM_QUERY_STATUS,
    DVD_STREAM_STARTING,
} DVDStreamPhase;

#define DVD_BOOT_MAGIC_FST 0xE5207C22
#define DVD_BOOT_MAGIC_STANDARD 0x0D15EA5E

#define DVD_AUDIO_STATUS_PLAYING 0x01
#define DVD_AUDIO_DEFAULT_BUFFER_SIZE 10
#define DVD_AUDIO_ADDRESS_UNIT_BYTES 4
#define DVD_READ_CHUNK_LIMIT 524288
#define DVD_COMMAND_INVALID 0xFFFFFFFFu

static const u32 DVD_BB2_DISC_OFFSET = 1056;
static const u32 DVD_COVER_CLOSE_DELAY_MS = 1150;

static void defaultOptionalCommandChecker(DVDCommandBlock *block, DVDLowCallback callback);

static DVDBB2 BB2 ATTRIBUTE_ALIGN(32);
static DVDDiskID currID ATTRIBUTE_ALIGN(32);
static struct DVDCommandBlock DummyCommandBlock;
static OSAlarm Alarm;

const char *__DVDVersion = "<< Dolphin SDK - DVD\trelease build: Oct 29 2002 09:56:49 (0x2301) >>";
static int autoInvalidation = 1;
static DVDCommandChecker optionalCommandChecker = defaultOptionalCommandChecker;

static struct DVDCommandBlock *executing;
static DVDDiskID *IDShouldBe;
static OSBootInfo *bootInfo;
static volatile int PauseFlag;
static volatile int PausingFlag;
static int StopAtEndFlag;
static volatile int FatalErrorFlag;
static volatile u32 CurrCommand;
static volatile u32 CancelFlag;
static DVDCBCallback CancelCallback;
static volatile DVDResumeState ResumeFromHere;
static volatile int CancelLastError;
static u32 LastError;
static volatile int NumInternalRetry;
static int ResetRequired;
static int FirstTimeInBootrom;
static int DVDInitialized;
static void (*lastState)();

static void cbForStateGettingError(unsigned long intType);
static void stateReadingFST(void);
static void cbForStateReadingFST(unsigned long intType);
static void cbForStateError(unsigned long intType);
static void stateTimeout(void);
static void stateGettingError(void);
static DVDErrorCategory CategorizeError(u32 error);
static void cbForUnrecoveredError(unsigned long intType);
static void cbForUnrecoveredErrorRetry(unsigned long intType);
static void stateGoToRetry(void);
static void cbForStateGoToRetry(unsigned long intType);
static void stateCheckID(void);
static void stateCheckID3(DVDCommandBlock *block);
static void stateCheckID2a(DVDCommandBlock *block);
static void cbForStateCheckID2a(unsigned long intType);
static void stateCheckID2(DVDCommandBlock *block);
static void cbForStateCheckID1(unsigned long intType);
static void cbForStateCheckID2(unsigned long intType);
static void cbForStateCheckID3(unsigned long intType);
static void AlarmHandler(OSAlarm *alarm, OSContext *context);
static void stateCoverClosed(void);
static void stateReadingID(DVDCommandBlock *block);
static void cbForStateReadingID(unsigned long intType);
static void stateMotorStopped(void);
static void cbForStateMotorStopped(unsigned long intType);
static void stateReady(void);
static void stateBusy(DVDCommandBlock *block);
static void cbForStateBusy(unsigned long intType);
static void cbForCancelSync(s32 result, DVDCommandBlock *block);

static void defaultOptionalCommandChecker(DVDCommandBlock *block, DVDLowCallback callback) {
}

void DVDInit(void) {
    if (!DVDInitialized) {
        OSRegisterVersion(__DVDVersion);
        DVDInitialized = 1;
        __DVDFSInit();
        __DVDClearWaitingQueue();
        __DVDInitWA();
        bootInfo = OSPhysicalToCached(0);
        IDShouldBe = &bootInfo->DVDDiskID;
        __OSSetInterruptHandler(__OS_INTERRUPT_PI_DI, __DVDInterruptHandler);
        __OSUnmaskInterrupts(OS_INTERRUPTMASK_PI_DI);
        OSInitThreadQueue(&__DVDThreadQueue);
        __DIRegs[DI_REG_STATUS] = DI_INTERRUPT_ENABLE_MASK;
        __DIRegs[DI_REG_COVER] = 0;

        if (bootInfo->magic == DVD_BOOT_MAGIC_FST) {
            OSReport("load fst\n");
            __fstLoad();
        } else if (bootInfo->magic != DVD_BOOT_MAGIC_STANDARD) {
            FirstTimeInBootrom = 1;
        }
    }
}

static void stateReadingFST(void) {
    lastState = stateReadingFST;
    if (bootInfo->FSTMaxLength < BB2.FSTLength) {
        OSPanic(__FILE__, 647, "DVDChangeDisk(): FST in the new disc is too big.   ");
    }
    DVDLowRead(bootInfo->FSTLocation, OSRoundUp32B(BB2.FSTLength), BB2.FSTPosition, cbForStateReadingFST);
}

static void cbForStateReadingFST(unsigned long intType) {
    DVDCommandBlock *finished;

    if (intType == DVD_INTTYPE_TIMEOUT) {
        executing->state = DVD_STATE_FATAL_ERROR;
        stateTimeout();
    } else if (intType & DVD_INTTYPE_TC) {
        NumInternalRetry = 0;
        __DVDFSInit();
        finished = executing;
        executing = &DummyCommandBlock;
        finished->state = DVD_STATE_END;
        if (finished->callback) {
            finished->callback(DVD_RESULT_GOOD, finished);
        }
        stateReady();
    } else {
        stateGettingError();
    }
}

static void cbForStateError(unsigned long intType) {
    DVDCommandBlock *finished;

    if (intType == DVD_INTTYPE_TIMEOUT) {
        executing->state = DVD_STATE_FATAL_ERROR;
        stateTimeout();
    } else {
        __DVDPrintFatalMessage();
        finished = executing;
        FatalErrorFlag = 1;
        executing = &DummyCommandBlock;
        if (finished->callback) {
            finished->callback(DVD_RESULT_FATAL_ERROR, finished);
        }
        if (CancelFlag) {
            CancelFlag = 0;
            if (CancelCallback) {
                CancelCallback(DVD_RESULT_GOOD, finished);
            }
        }
        stateReady();
    }
}

static void stateTimeout(void) {
    __DVDStoreErrorCode(DVD_ERROR_STORE_TIMEOUT);
    DVDReset();
    cbForStateError(0);
}

static inline void stateGettingError(void) {
    DVDLowRequestError(cbForStateGettingError);
}

static DVDErrorCategory CategorizeError(u32 error) {
    if (error == DVD_DRIVE_ERROR_MOTOR_STOPPED) {
        LastError = error;
        return DVD_ERROR_FATAL;
    }

    error &= DVD_DRIVE_ERROR_MASK;
    if (error == DVD_DRIVE_ERROR_MEDIUM_CHANGED || error == DVD_DRIVE_ERROR_NO_MEDIUM ||
        error == DVD_DRIVE_ERROR_MEDIUM_REMOVAL_REQUEST) {
        return DVD_ERROR_HANDLE_STATUS;
    }

    NumInternalRetry++;
    if (NumInternalRetry == 2) {
        if (error == LastError) {
            LastError = error;
            return DVD_ERROR_FATAL;
        }
        LastError = error;
        return DVD_ERROR_STOP_AND_RETRY;
    }

    LastError = error;
    if (error == DVD_DRIVE_ERROR_UNRECOVERED_READ || executing->command == DVD_COMMAND_READID) {
        return DVD_ERROR_STOP_AND_RETRY;
    }
    return DVD_ERROR_RETRY_STATE;
}

static inline BOOL CheckCancel(DVDResumeState resume) {
    DVDCommandBlock *finished;

    if (CancelFlag) {
        ResumeFromHere = resume;
        finished = executing;
        CancelFlag = 0;
        executing = &DummyCommandBlock;
        finished->state = DVD_STATE_CANCELED;
        if (finished->callback) {
            finished->callback(DVD_RESULT_CANCELED, finished);
        }
        if (CancelCallback) {
            CancelCallback(DVD_RESULT_GOOD, finished);
        }
        stateReady();
        return TRUE;
    }
    return FALSE;
}

static void cbForStateGettingError(unsigned long intType) {
    DVDErrorCategory errorCategory;
    u32 error;
    u32 status;
    DVDResumeState resume;

    if (intType == DVD_INTTYPE_TIMEOUT) {
        executing->state = DVD_STATE_FATAL_ERROR;
        stateTimeout();
        return;
    }
    if (intType & DVD_INTTYPE_DE) {
        executing->state = DVD_STATE_FATAL_ERROR;
        __DVDStoreErrorCode(DVD_ERROR_STORE_DRIVE_ERROR);
        DVDLowStopMotor(cbForStateError);
        return;
    }

    error = __DIRegs[DI_REG_IMMEDIATE_RESULT];
    status = error & DVD_DRIVE_STATUS_MASK;
    errorCategory = CategorizeError(error);
    if ((u32)errorCategory == DVD_ERROR_FATAL) {
        executing->state = DVD_STATE_FATAL_ERROR;
        __DVDStoreErrorCode(error);
        DVDLowStopMotor(cbForStateError);
        return;
    }

    if (errorCategory == DVD_ERROR_STOP_AND_RETRY || errorCategory == DVD_ERROR_RETRY_STATE) {
        resume = DVD_RESUME_NONE;
    } else if (status == DVD_DRIVE_STATUS_COVER_OPEN) {
        resume = DVD_RESUME_COVER_OPEN;
    } else if (status == DVD_DRIVE_STATUS_COVER_CLOSED) {
        resume = DVD_RESUME_COVER_CLOSED;
    } else if (status == DVD_DRIVE_STATUS_NO_DISK) {
        resume = DVD_RESUME_NO_DISK;
    } else {
        resume = DVD_RESUME_FATAL;
    }

    if (CheckCancel(resume)) {
        return;
    }

    if ((u32)errorCategory == DVD_ERROR_STOP_AND_RETRY) {
        __DVDStoreErrorCode(error);
        stateGoToRetry();
    } else if ((u32)errorCategory == DVD_ERROR_RETRY_STATE) {
        if ((error & DVD_DRIVE_ERROR_MASK) == DVD_DRIVE_ERROR_UNRECOVERED_READ) {
            DVDLowSeek(executing->offset, cbForUnrecoveredError);
        } else {
            lastState(executing);
        }
    } else if (status == DVD_DRIVE_STATUS_COVER_OPEN) {
        executing->state = DVD_STATE_COVER_OPEN;
        stateMotorStopped();
    } else if (status == DVD_DRIVE_STATUS_COVER_CLOSED) {
        executing->state = DVD_STATE_COVER_CLOSED;
        stateCoverClosed();
    } else if (status == DVD_DRIVE_STATUS_NO_DISK) {
        executing->state = DVD_STATE_NO_DISK;
        stateMotorStopped();
    } else {
        executing->state = DVD_STATE_FATAL_ERROR;
        __DVDStoreErrorCode(DVD_ERROR_STORE_DRIVE_ERROR);
        DVDLowStopMotor(cbForStateError);
    }
}

static void cbForUnrecoveredError(unsigned long intType) {
    if (intType == DVD_INTTYPE_TIMEOUT) {
        executing->state = DVD_STATE_FATAL_ERROR;
        stateTimeout();
        return;
    }
    if (intType & DVD_INTTYPE_TC) {
        stateGoToRetry();
    } else {
        DVDLowRequestError(cbForUnrecoveredErrorRetry);
    }
}

static void cbForUnrecoveredErrorRetry(unsigned long intType) {
    if (intType == DVD_INTTYPE_TIMEOUT) {
        executing->state = DVD_STATE_FATAL_ERROR;
        stateTimeout();
        return;
    }
    executing->state = DVD_STATE_FATAL_ERROR;
    if (intType & DVD_INTTYPE_DE) {
        __DVDStoreErrorCode(DVD_ERROR_STORE_DRIVE_ERROR);
        DVDLowStopMotor(cbForStateError);
    } else {
        __DVDStoreErrorCode(__DIRegs[DI_REG_IMMEDIATE_RESULT]);
        DVDLowStopMotor(cbForStateError);
    }
}

static void stateGoToRetry(void) {
    DVDLowStopMotor(cbForStateGoToRetry);
}

static void cbForStateGoToRetry(unsigned long intType) {
    if (intType == DVD_INTTYPE_TIMEOUT) {
        executing->state = DVD_STATE_FATAL_ERROR;
        stateTimeout();
        return;
    }
    if (intType & DVD_INTTYPE_DE) {
        executing->state = DVD_STATE_FATAL_ERROR;
        __DVDStoreErrorCode(DVD_ERROR_STORE_DRIVE_ERROR);
        DVDLowStopMotor(cbForStateError);
        return;
    }

    NumInternalRetry = 0;
    if (CurrCommand == DVD_COMMAND_BSREAD || CurrCommand == DVD_COMMAND_READID ||
        CurrCommand == DVD_COMMAND_AUDIO_BUFFER_CONFIG || CurrCommand == DVD_COMMAND_BS_CHANGE_DISK) {
        ResetRequired = 1;
    }
    if (!CheckCancel(DVD_RESUME_RETRY)) {
        executing->state = DVD_STATE_RETRY;
        stateMotorStopped();
    }
}

static void stateCheckID(void) {
    switch (CurrCommand) {
    case DVD_COMMAND_CHANGE_DISK:
        if (DVDCompareDiskID(&currID, executing->id)) {
            memcpy(IDShouldBe, &currID, sizeof(DVDDiskID));
            executing->state = DVD_STATE_BUSY;
            DCInvalidateRange(&BB2, sizeof(BB2));
            lastState = stateCheckID2a;
            stateCheckID2a(executing);
        } else {
            DVDLowStopMotor(cbForStateCheckID1);
        }
        return;
    default:
        if (memcmp(&currID, IDShouldBe, sizeof(DVDDiskID))) {
            DVDLowStopMotor(cbForStateCheckID1);
            return;
        }
        lastState = stateCheckID3;
        stateCheckID3(executing);
        return;
    }
}

static void stateCheckID3(DVDCommandBlock *block) {
    DVDLowAudioBufferConfig(IDShouldBe->streaming, DVD_AUDIO_DEFAULT_BUFFER_SIZE, cbForStateCheckID3);
}

static void stateCheckID2a(DVDCommandBlock *block) {
    DVDLowAudioBufferConfig(IDShouldBe->streaming, DVD_AUDIO_DEFAULT_BUFFER_SIZE, cbForStateCheckID2a);
}

static void cbForStateCheckID2a(unsigned long intType) {
    if (intType == DVD_INTTYPE_TIMEOUT) {
        executing->state = DVD_STATE_FATAL_ERROR;
        stateTimeout();
        return;
    }
    if (intType & DVD_INTTYPE_TC) {
        NumInternalRetry = 0;
        stateCheckID2(executing);
    } else {
        stateGettingError();
    }
}

static void stateCheckID2(DVDCommandBlock *block) {
    DVDLowRead(&BB2, sizeof(BB2), DVD_BB2_DISC_OFFSET, cbForStateCheckID2);
}

static void cbForStateCheckID1(unsigned long intType) {
    if (intType == DVD_INTTYPE_TIMEOUT) {
        executing->state = DVD_STATE_FATAL_ERROR;
        stateTimeout();
        return;
    }
    if (intType & DVD_INTTYPE_DE) {
        executing->state = DVD_STATE_FATAL_ERROR;
        __DVDStoreErrorCode(DVD_ERROR_STORE_DRIVE_ERROR);
        DVDLowStopMotor(cbForStateError);
        return;
    }

    NumInternalRetry = 0;
    if (!CheckCancel(DVD_RESUME_WRONG_DISK)) {
        executing->state = DVD_STATE_WRONG_DISK;
        stateMotorStopped();
    }
}

static void cbForStateCheckID2(unsigned long intType) {
    if (intType == DVD_INTTYPE_TIMEOUT) {
        executing->state = DVD_STATE_FATAL_ERROR;
        stateTimeout();
        return;
    }
    if (intType & DVD_INTTYPE_TC) {
        NumInternalRetry = 0;
        stateReadingFST();
    } else {
        stateGettingError();
    }
}

static void cbForStateCheckID3(unsigned long intType) {
    if (intType == DVD_INTTYPE_TIMEOUT) {
        executing->state = DVD_STATE_FATAL_ERROR;
        stateTimeout();
        return;
    }
    if (intType & DVD_INTTYPE_TC) {
        NumInternalRetry = 0;
        if (!CheckCancel(DVD_RESUME_NONE)) {
            executing->state = DVD_STATE_BUSY;
            stateBusy(executing);
        }
    } else {
        stateGettingError();
    }
}

static void AlarmHandler(OSAlarm *alarm, OSContext *context) {
    DVDReset();
    DCInvalidateRange(&currID, sizeof(currID));
    lastState = stateReadingID;
    stateReadingID(executing);
}

static void stateCoverClosed(void) {
    DVDCommandBlock *finished;

    switch (CurrCommand) {
    case DVD_COMMAND_BSREAD:
    case DVD_COMMAND_READID:
    case DVD_COMMAND_AUDIO_BUFFER_CONFIG:
    case DVD_COMMAND_BS_CHANGE_DISK:
        __DVDClearWaitingQueue();
        finished = executing;
        executing = &DummyCommandBlock;
        if (finished->callback) {
            finished->callback(DVD_RESULT_COVER_CLOSED_ABORT, finished);
        }
        stateReady();
        return;
    }
    DVDReset();
    OSCreateAlarm(&Alarm);
    OSSetAlarm(&Alarm, OSMillisecondsToTicks(DVD_COVER_CLOSE_DELAY_MS), AlarmHandler);
}

static void stateReadingID(DVDCommandBlock *block) {
    DVDLowReadDiskID(&currID, cbForStateReadingID);
}

static void cbForStateReadingID(unsigned long intType) {
    if (intType == DVD_INTTYPE_TIMEOUT) {
        executing->state = DVD_STATE_FATAL_ERROR;
        stateTimeout();
        return;
    }
    if (intType & DVD_INTTYPE_TC) {
        NumInternalRetry = 0;
        stateCheckID();
    } else {
        stateGettingError();
    }
}

static void stateMotorStopped(void) {
    DVDLowWaitCoverClose(cbForStateMotorStopped);
}

static void cbForStateMotorStopped(unsigned long intType) {
    __DIRegs[DI_REG_COVER] = 0;
    executing->state = DVD_STATE_COVER_CLOSED;
    stateCoverClosed();
}

static void stateReady(void) {
    DVDCommandBlock *finished;

    if (__DVDCheckWaitingQueue() == 0) {
        executing = NULL;
        return;
    }
    if (PauseFlag) {
        PausingFlag = 1;
        executing = NULL;
        return;
    }

    executing = __DVDPopWaitingQueue();
    if (FatalErrorFlag) {
        executing->state = DVD_STATE_FATAL_ERROR;
        finished = executing;
        executing = &DummyCommandBlock;
        if (finished->callback) {
            finished->callback(DVD_RESULT_FATAL_ERROR, finished);
        }
        stateReady();
        return;
    }

    CurrCommand = executing->command;
    if ((u32)ResumeFromHere != DVD_RESUME_NONE) {
        switch (ResumeFromHere) {
        case DVD_RESUME_RETRY:
            executing->state = DVD_STATE_RETRY;
            stateMotorStopped();
            break;
        case DVD_RESUME_NO_DISK:
            executing->state = DVD_STATE_NO_DISK;
            stateMotorStopped();
            break;
        case DVD_RESUME_COVER_OPEN:
            executing->state = DVD_STATE_COVER_OPEN;
            stateMotorStopped();
            break;
        case DVD_RESUME_WRONG_DISK:
        case DVD_RESUME_COVER_CLOSED:
        case DVD_RESUME_ABORT:
            executing->state = DVD_STATE_COVER_CLOSED;
            stateCoverClosed();
            break;
        case DVD_RESUME_FATAL:
            executing->state = DVD_STATE_FATAL_ERROR;
            __DVDStoreErrorCode(CancelLastError);
            DVDLowStopMotor(cbForStateError);
            break;
        }
        ResumeFromHere = DVD_RESUME_NONE;
        return;
    }

    executing->state = DVD_STATE_BUSY;
    stateBusy(executing);
}

static void stateBusy(DVDCommandBlock *block) {
    lastState = stateBusy;
    switch (block->command) {
    case DVD_COMMAND_READID:
        __DIRegs[DI_REG_COVER] = __DIRegs[DI_REG_COVER];
        block->currTransferSize = sizeof(DVDDiskID);
        DVDLowReadDiskID(block->addr, cbForStateBusy);
        return;
    case DVD_COMMAND_READ:
    case DVD_COMMAND_BSREAD:
        if (block->length == 0) {
            DVDCommandBlock *finished = executing;

            executing = &DummyCommandBlock;
            finished->state = DVD_STATE_END;
            if (finished->callback) {
                finished->callback(DVD_RESULT_GOOD, finished);
            }
            stateReady();
            return;
        }
        __DIRegs[DI_REG_COVER] = __DIRegs[DI_REG_COVER];
        block->currTransferSize = (block->length - block->transferredSize > DVD_READ_CHUNK_LIMIT)
                                  ? DVD_READ_CHUNK_LIMIT : block->length - block->transferredSize;
        DVDLowRead((char *)block->addr + block->transferredSize,
                   block->currTransferSize, block->offset + block->transferredSize,
                   cbForStateBusy);
        return;
    case DVD_COMMAND_SEEK:
        __DIRegs[DI_REG_COVER] = __DIRegs[DI_REG_COVER];
        DVDLowSeek(block->offset, cbForStateBusy);
        return;
    case DVD_COMMAND_CHANGE_DISK:
        DVDLowStopMotor(cbForStateBusy);
        return;
    case DVD_COMMAND_BS_CHANGE_DISK:
        DVDLowStopMotor(cbForStateBusy);
        return;
    case DVD_COMMAND_INITSTREAM:
        __DIRegs[DI_REG_COVER] = __DIRegs[DI_REG_COVER];
        if (StopAtEndFlag) {
            executing->currTransferSize = DVD_STREAM_QUERY_STATUS;
            DVDLowRequestAudioStatus(DVD_AUDIO_REQUEST_STATUS, cbForStateBusy);
            return;
        }
        executing->currTransferSize = DVD_STREAM_STARTING;
        DVDLowAudioStream(DVD_AUDIO_STREAM_START, block->length, block->offset, cbForStateBusy);
        return;
    case DVD_COMMAND_CANCELSTREAM:
        __DIRegs[DI_REG_COVER] = __DIRegs[DI_REG_COVER];
        DVDLowAudioStream(DVD_AUDIO_STREAM_CANCEL, 0, 0, cbForStateBusy);
        return;
    case DVD_COMMAND_STOP_STREAM_AT_END:
        __DIRegs[DI_REG_COVER] = __DIRegs[DI_REG_COVER];
        StopAtEndFlag = 1;
        DVDLowAudioStream(DVD_AUDIO_STREAM_START, 0, 0, cbForStateBusy);
        return;
    case DVD_COMMAND_REQUEST_AUDIO_ERROR:
        __DIRegs[DI_REG_COVER] = __DIRegs[DI_REG_COVER];
        DVDLowRequestAudioStatus(DVD_AUDIO_REQUEST_STATUS, cbForStateBusy);
        return;
    case DVD_COMMAND_REQUEST_PLAY_ADDR:
        __DIRegs[DI_REG_COVER] = __DIRegs[DI_REG_COVER];
        DVDLowRequestAudioStatus(DVD_AUDIO_PLAY_ADDR, cbForStateBusy);
        return;
    case DVD_COMMAND_REQUEST_START_ADDR:
        __DIRegs[DI_REG_COVER] = __DIRegs[DI_REG_COVER];
        DVDLowRequestAudioStatus(DVD_AUDIO_START_ADDR, cbForStateBusy);
        return;
    case DVD_COMMAND_REQUEST_LENGTH:
        __DIRegs[DI_REG_COVER] = __DIRegs[DI_REG_COVER];
        DVDLowRequestAudioStatus(DVD_AUDIO_LENGTH, cbForStateBusy);
        return;
    case DVD_COMMAND_AUDIO_BUFFER_CONFIG:
        __DIRegs[DI_REG_COVER] = __DIRegs[DI_REG_COVER];
        DVDLowAudioBufferConfig(block->offset, block->length, cbForStateBusy);
        return;
    case DVD_COMMAND_INQUIRY:
        __DIRegs[DI_REG_COVER] = __DIRegs[DI_REG_COVER];
        block->currTransferSize = sizeof(DVDDriveInfo);
        DVDLowInquiry(block->addr, cbForStateBusy);
        return;
    case DVD_COMMAND_NONE:
    default:
        optionalCommandChecker(block, cbForStateBusy);
        return;
    }
}

static u32 ImmCommand[] = {DVD_COMMAND_INVALID, DVD_COMMAND_INVALID, DVD_COMMAND_INVALID};
static u32 DmaCommand[] = {DVD_COMMAND_INVALID};

static inline BOOL IsDmaCommand(u32 command) {
    unsigned int i;

    if (command == DVD_COMMAND_READ || command == DVD_COMMAND_BSREAD ||
        command == DVD_COMMAND_READID || command == DVD_COMMAND_INQUIRY) {
        return TRUE;
    }
    for (i = 0; i < sizeof(DmaCommand) / sizeof(DmaCommand[0]); ++i) {
        if (command == DmaCommand[i]) {
            return TRUE;
        }
    }
    return FALSE;
}

static inline BOOL IsImmediateCommand(u32 command) {
    unsigned int i;

    if (command == DVD_COMMAND_REQUEST_AUDIO_ERROR || command == DVD_COMMAND_REQUEST_PLAY_ADDR ||
        command == DVD_COMMAND_REQUEST_START_ADDR || command == DVD_COMMAND_REQUEST_LENGTH) {
        return TRUE;
    }
    for (i = 0; i < sizeof(ImmCommand) / sizeof(ImmCommand[0]); ++i) {
        if (command == ImmCommand[i]) {
            return TRUE;
        }
    }
    return FALSE;
}

static inline void FinishCommand(s32 result) {
    DVDCommandBlock *finished = executing;
    executing = &DummyCommandBlock;
    finished->state = DVD_STATE_END;
    if (finished->callback) {
        finished->callback(result, finished);
    }
    stateReady();
}

static void cbForStateBusy(unsigned long intType) {
    DVDCommandBlock *finished;
    u32 command;
    s32 result;

    if (intType == DVD_INTTYPE_TIMEOUT) {
        executing->state = DVD_STATE_FATAL_ERROR;
        stateTimeout();
        return;
    }

    if (CurrCommand == DVD_COMMAND_CHANGE_DISK || CurrCommand == DVD_COMMAND_BS_CHANGE_DISK) {
        if (intType & DVD_INTTYPE_DE) {
            executing->state = DVD_STATE_FATAL_ERROR;
            __DVDStoreErrorCode(DVD_ERROR_STORE_DRIVE_ERROR);
            DVDLowStopMotor(cbForStateError);
            return;
        }
        NumInternalRetry = 0;
        if (CurrCommand == DVD_COMMAND_BS_CHANGE_DISK) {
            ResetRequired = 1;
        }
        if (!CheckCancel(DVD_RESUME_ABORT)) {
            executing->state = DVD_STATE_MOTOR_STOPPED;
            stateMotorStopped();
        }
        return;
    }

    if (IsDmaCommand(CurrCommand)) {
        executing->transferredSize += executing->currTransferSize - __DIRegs[DI_REG_DMA_LENGTH];
    }

    if (intType & DVD_INTTYPE_BREAK) {
        finished = executing;
        CancelFlag = 0;
        executing = &DummyCommandBlock;
        finished->state = DVD_STATE_CANCELED;
        if (finished->callback) {
            finished->callback(DVD_RESULT_CANCELED, finished);
        }
        if (CancelCallback) {
            CancelCallback(DVD_RESULT_GOOD, finished);
        }
        stateReady();
        return;
    }

    if (intType & DVD_INTTYPE_TC) {
        NumInternalRetry = 0;
        if (CheckCancel(DVD_RESUME_NONE)) {
            return;
        }

        if (IsDmaCommand(CurrCommand)) {
            if (executing->transferredSize != executing->length) {
                stateBusy(executing);
                return;
            }
            finished = executing;
            executing = &DummyCommandBlock;
            finished->state = DVD_STATE_END;
            if (finished->callback) {
                finished->callback(finished->transferredSize, finished);
            }
            stateReady();
            return;
        }

        command = CurrCommand;
        if (IsImmediateCommand(command)) {
            if (CurrCommand == DVD_COMMAND_REQUEST_START_ADDR || CurrCommand == DVD_COMMAND_REQUEST_PLAY_ADDR) {
                result = __DIRegs[DI_REG_IMMEDIATE_RESULT] * DVD_AUDIO_ADDRESS_UNIT_BYTES;
            } else {
                result = __DIRegs[DI_REG_IMMEDIATE_RESULT];
            }
            finished = executing;
            executing = &DummyCommandBlock;
            finished->state = DVD_STATE_END;
            if (finished->callback) {
                finished->callback(result, finished);
            }
            stateReady();
            return;
        }

        if (CurrCommand == DVD_COMMAND_INITSTREAM) {
            if (executing->currTransferSize == DVD_STREAM_QUERY_STATUS) {
                if (__DIRegs[DI_REG_IMMEDIATE_RESULT] & DVD_AUDIO_STATUS_PLAYING) {
                    finished = executing;
                    executing = &DummyCommandBlock;
                    finished->state = DVD_STATE_IGNORED;
                    if (finished->callback) {
                        finished->callback(DVD_RESULT_IGNORED, finished);
                    }
                    stateReady();
                    return;
                }
                StopAtEndFlag = 0;
                executing->currTransferSize = DVD_STREAM_STARTING;
                DVDLowAudioStream(DVD_AUDIO_STREAM_START, executing->length, executing->offset, cbForStateBusy);
                return;
            }
            FinishCommand(DVD_RESULT_GOOD);
            return;
        }

        FinishCommand(DVD_RESULT_GOOD);
        return;
    }

    if (CurrCommand == DVD_COMMAND_INQUIRY) {
        executing->state = DVD_STATE_FATAL_ERROR;
        __DVDStoreErrorCode(DVD_ERROR_STORE_DRIVE_ERROR);
        DVDLowStopMotor(cbForStateError);
        return;
    }
    if ((CurrCommand == DVD_COMMAND_READ || CurrCommand == DVD_COMMAND_BSREAD ||
         CurrCommand == DVD_COMMAND_READID || CurrCommand == DVD_COMMAND_INQUIRY) &&
        executing->transferredSize == executing->length) {
        if (!CheckCancel(DVD_RESUME_NONE)) {
            finished = executing;
            executing = &DummyCommandBlock;
            finished->state = DVD_STATE_END;
            if (finished->callback) {
                finished->callback(finished->transferredSize, finished);
            }
            stateReady();
        }
        return;
    }
    stateGettingError();
}

static inline int issueCommand(DVDPriority prio, DVDCommandBlock *block) {
    BOOL enabled;
    int result;

    if (autoInvalidation && (block->command == DVD_COMMAND_READ ||
                            block->command == DVD_COMMAND_BSREAD ||
                            block->command == DVD_COMMAND_READID ||
                            block->command == DVD_COMMAND_INQUIRY)) {
        DCInvalidateRange(block->addr, block->length);
    }

    enabled = OSDisableInterrupts();
    block->state = DVD_STATE_WAITING;
    result = __DVDPushWaitingQueue(prio, block);
    if (executing == NULL && !PauseFlag) {
        stateReady();
    }
    OSRestoreInterrupts(enabled);
    return result;
}

int DVDReadAbsAsyncPrio(DVDCommandBlock *block, void *addr, long length, long offset, DVDCBCallback callback, long prio) {
    int queued;

    block->command = DVD_COMMAND_READ;
    block->addr = addr;
    block->length = length;
    block->offset = offset;
    block->transferredSize = 0;
    block->callback = callback;
    queued = issueCommand(prio, block);
    return queued;
}

int DVDSeekAbsAsyncPrio(DVDCommandBlock *block, long offset, DVDCBCallback callback, long prio) {
    int queued;

    block->command = DVD_COMMAND_SEEK;
    block->offset = offset;
    block->callback = callback;
    queued = issueCommand(prio, block);
    return queued;
}

int DVDReadAbsAsyncForBS(DVDCommandBlock *block, void *addr, long length, long offset, DVDCBCallback callback) {
    int queued;

    block->command = DVD_COMMAND_BSREAD;
    block->addr = addr;
    block->length = length;
    block->offset = offset;
    block->transferredSize = 0;
    block->callback = callback;
    queued = issueCommand(DVD_PRIO_NORMAL, block);
    return queued;
}

int DVDReadDiskID(DVDCommandBlock *block, DVDDiskID *diskID, DVDCBCallback callback) {
    int queued;

    block->command = DVD_COMMAND_READID;
    block->addr = diskID;
    block->length = sizeof(DVDDiskID);
    block->offset = 0;
    block->transferredSize = 0;
    block->callback = callback;
    queued = issueCommand(DVD_PRIO_NORMAL, block);
    return queued;
}

int DVDCancelStreamAsync(DVDCommandBlock *block, DVDCBCallback callback) {
    int queued;

    block->command = DVD_COMMAND_CANCELSTREAM;
    block->callback = callback;
    queued = issueCommand(DVD_PRIO_HIGH, block);
    return queued;
}

int DVDChangeDiskAsync(DVDCommandBlock *block, DVDDiskID *id, DVDCBCallback callback) {
    if (id->company[0] == '\0') {
        OSReport("DVDChangeDiskAsync(): You can't specify NULL to company name.  \n");
        OSPanic(__FILE__, __LINE__, "");
    }

    block->command = DVD_COMMAND_CHANGE_DISK;
    block->id = id;
    block->callback = callback;
    DCInvalidateRange(bootInfo->FSTLocation, bootInfo->FSTMaxLength);
    return issueCommand(DVD_PRIO_NORMAL, block);
}

int DVDInquiryAsync(DVDCommandBlock *block, DVDDriveInfo *info, DVDCBCallback callback) {
    int queued;

    block->command = DVD_COMMAND_INQUIRY;
    block->addr = info;
    block->length = sizeof(DVDDriveInfo);
    block->transferredSize = 0;
    block->callback = callback;
    queued = issueCommand(DVD_PRIO_NORMAL, block);
    return queued;
}

void DVDReset(void) {
    DVDLowReset();
    __DIRegs[DI_REG_STATUS] = DI_INTERRUPT_ENABLE_MASK;
    __DIRegs[DI_REG_COVER] = __DIRegs[DI_REG_COVER];
    ResetRequired = 0;
    ResumeFromHere = DVD_RESUME_NONE;
}

long DVDGetCommandBlockStatus(DVDCommandBlock *block) {
    BOOL enabled;
    s32 state;

    enabled = OSDisableInterrupts();
    state = block->state;
    state = state == DVD_STATE_COVER_CLOSED ? DVD_STATE_BUSY : state;
    OSRestoreInterrupts(enabled);
    return state;
}

long DVDGetDriveStatus(void) {
    BOOL enabled;
    s32 state;
    DVDCommandBlock *block;

    enabled = OSDisableInterrupts();
    if (FatalErrorFlag) {
        state = DVD_STATE_FATAL_ERROR;
    } else if (PausingFlag) {
        state = DVD_STATE_PAUSING;
    } else {
        block = executing;
        if (block == NULL) {
            state = DVD_STATE_END;
        } else if (block == &DummyCommandBlock) {
            state = DVD_STATE_END;
        } else {
            state = DVDGetCommandBlockStatus(block);
        }
    }
    OSRestoreInterrupts(enabled);
    return state;
}

int DVDSetAutoInvalidation(int autoInval) {
    int prev;

    prev = autoInvalidation;
    autoInvalidation = autoInval;
    return prev;
}

void DVDResume(void) {
    BOOL enabled;

    enabled = OSDisableInterrupts();
    PauseFlag = FALSE;
    if (PausingFlag) {
        PausingFlag = FALSE;
        stateReady();
    }
    OSRestoreInterrupts(enabled);
}

int DVDCancelAsync(DVDCommandBlock *block, DVDCBCallback callback) {
    BOOL enabled;
    DVDLowCallback old;
    s32 state;
    u32 command;

    enabled = OSDisableInterrupts();
    state = block->state;
    switch (state) {
    case DVD_STATE_FATAL_ERROR:
    case DVD_STATE_END:
    case DVD_STATE_CANCELED:
        if (callback) {
            callback(DVD_RESULT_GOOD, block);
        }
        break;
    case DVD_STATE_BUSY:
        if (CancelFlag) {
            OSRestoreInterrupts(enabled);
            return FALSE;
        }
        CancelFlag = TRUE;
        CancelCallback = callback;
        command = block->command;
        if (command == DVD_COMMAND_BSREAD || command == DVD_COMMAND_READ) {
            DVDLowBreak();
        }
        break;
    case DVD_STATE_WAITING:
        __DVDDequeueWaitingQueue(block);
        block->state = DVD_STATE_CANCELED;
        if (block->callback) {
            block->callback(DVD_RESULT_CANCELED, block);
        }
        if (callback) {
            callback(DVD_RESULT_GOOD, block);
        }
        break;
    case DVD_STATE_COVER_CLOSED:
        command = block->command;
        switch (command) {
        case DVD_COMMAND_BSREAD:
        case DVD_COMMAND_READID:
        case DVD_COMMAND_AUDIO_BUFFER_CONFIG:
        case DVD_COMMAND_BS_CHANGE_DISK:
            if (callback) {
                callback(DVD_RESULT_GOOD, block);
            }
            break;
        default:
            if (CancelFlag) {
                OSRestoreInterrupts(enabled);
                return FALSE;
            }
            CancelFlag = TRUE;
            CancelCallback = callback;
            break;
        }
        break;
    case DVD_STATE_NO_DISK:
    case DVD_STATE_COVER_OPEN:
    case DVD_STATE_WRONG_DISK:
    case DVD_STATE_MOTOR_STOPPED:
    case DVD_STATE_RETRY:
        old = DVDLowClearCallback();
        if (old != cbForStateMotorStopped) {
            OSRestoreInterrupts(enabled);
            return FALSE;
        }
        if (block->state == DVD_STATE_NO_DISK) {
            ResumeFromHere = DVD_RESUME_NO_DISK;
        }
        if (block->state == DVD_STATE_COVER_OPEN) {
            ResumeFromHere = DVD_RESUME_COVER_OPEN;
        }
        if (block->state == DVD_STATE_WRONG_DISK) {
            ResumeFromHere = DVD_RESUME_WRONG_DISK;
        }
        if (block->state == DVD_STATE_RETRY) {
            ResumeFromHere = DVD_RESUME_RETRY;
        }
        if (block->state == DVD_STATE_MOTOR_STOPPED) {
            ResumeFromHere = DVD_RESUME_ABORT;
        }
        executing = &DummyCommandBlock;
        block->state = DVD_STATE_CANCELED;
        if (block->callback) {
            block->callback(DVD_RESULT_CANCELED, block);
        }
        if (callback) {
            callback(DVD_RESULT_GOOD, block);
        }
        stateReady();
        break;
    }
    OSRestoreInterrupts(enabled);
    return TRUE;
}

long DVDCancel(volatile struct DVDCommandBlock *block) {
    s32 state;
    u32 command;
    BOOL enabled;

    if (DVDCancelAsync((struct DVDCommandBlock *)block, cbForCancelSync) == FALSE) {
        return DVD_RESULT_FATAL_ERROR;
    }
    enabled = OSDisableInterrupts();
    while (1) {
        state = block->state;
        if (state == DVD_STATE_END || state == DVD_STATE_FATAL_ERROR || state == DVD_STATE_CANCELED) {
            break;
        }
        if (state == DVD_STATE_COVER_CLOSED) {
            command = block->command;
            if (command == DVD_COMMAND_BSREAD || command == DVD_COMMAND_READID ||
                command == DVD_COMMAND_AUDIO_BUFFER_CONFIG || command == DVD_COMMAND_BS_CHANGE_DISK) {
                break;
            }
        }
        OSSleepThread(&__DVDThreadQueue);
    }
    OSRestoreInterrupts(enabled);
    return DVD_RESULT_GOOD;
}

static void cbForCancelSync(s32 result, DVDCommandBlock *block) {
#pragma unused(result, block)
    OSWakeupThread(&__DVDThreadQueue);
}

struct DVDDiskID *DVDGetCurrentDiskID(void) {
    return OSPhysicalToCached(0);
}

BOOL DVDCheckDisk(void) {
    BOOL enabled;
    BOOL result;
    s32 state;
    struct DVDCommandBlock *block;
    u32 cover;

    enabled = OSDisableInterrupts();
    if (FatalErrorFlag) {
        state = DVD_STATE_FATAL_ERROR;
    } else if (PausingFlag) {
        state = DVD_STATE_PAUSING;
    } else {
        block = executing;
        if (block == NULL) {
            state = DVD_STATE_END;
        } else if (block == &DummyCommandBlock) {
            state = DVD_STATE_END;
        } else {
            state = block->state;
        }
    }

    switch (state) {
    case DVD_STATE_BUSY:
    case DVD_STATE_WAITING:
    case DVD_STATE_IGNORED:
    case DVD_STATE_CANCELED:
        result = TRUE;
        break;
    case DVD_STATE_FATAL_ERROR:
    case DVD_STATE_COVER_CLOSED:
    case DVD_STATE_NO_DISK:
    case DVD_STATE_COVER_OPEN:
    case DVD_STATE_WRONG_DISK:
    case DVD_STATE_MOTOR_STOPPED:
    case DVD_STATE_RETRY:
        result = FALSE;
        break;
    case DVD_STATE_END:
    case DVD_STATE_PAUSING:
        cover = __DIRegs[DI_REG_COVER];
        if (((cover >> DI_COVER_INTERRUPT_SHIFT) & 1) || (cover & DI_COVER_OPEN_BIT)) {
            result = FALSE;
        } else if ((u32)ResumeFromHere != DVD_RESUME_NONE) {
            result = FALSE;
        } else {
            result = TRUE;
        }
        break;
    }
    OSRestoreInterrupts(enabled);
    return result;
}

static inline void CancelAllAsync(DVDCBCallback callback) {
    BOOL enabled;
    BOOL pauseEnabled;
    struct DVDCommandBlock *block;

    if (executing) {
        executing->callback = NULL;
    }
    enabled = OSDisableInterrupts();
    pauseEnabled = OSDisableInterrupts();
    PauseFlag = TRUE;
    if (executing == NULL) {
        PausingFlag = TRUE;
    }
    OSRestoreInterrupts(pauseEnabled);
    while ((block = __DVDPopWaitingQueue()) != NULL) {
        DVDCancelAsync(block, NULL);
    }
    if (executing) {
        DVDCancelAsync(executing, callback);
    } else if (callback) {
        callback(DVD_RESULT_GOOD, NULL);
    }
    DVDResume();
    OSRestoreInterrupts(enabled);
}

void __DVDPrepareResetAsync(DVDCBCallback callback) {
    BOOL enabled;

    enabled = OSDisableInterrupts();
    __DVDClearWaitingQueue();
    if (CancelFlag) {
        CancelCallback = callback;
    } else {
        CancelAllAsync(callback);
    }
    OSRestoreInterrupts(enabled);
}
