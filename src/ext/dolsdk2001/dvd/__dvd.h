#ifndef _DOLPHIN_DVD_INTERNAL_H_
#define _DOLPHIN_DVD_INTERNAL_H_

#include <dolphin/dvd.h>

typedef enum DVDDriveError {
    DVD_DRIVE_ERROR_MOTOR_STOPPED = 0x00020400,
    DVD_DRIVE_ERROR_MEDIUM_CHANGED = 0x00062800,
    DVD_DRIVE_ERROR_NO_MEDIUM = 0x00023A00,
    DVD_DRIVE_ERROR_MEDIUM_REMOVAL_REQUEST = 0x000B5A01,
    DVD_DRIVE_ERROR_UNRECOVERED_READ = 0x00031100,
} DVDDriveError;

typedef enum DVDDriveStatus {
    DVD_DRIVE_STATUS_COVER_OPEN = 0x01000000,
    DVD_DRIVE_STATUS_COVER_CLOSED = 0x02000000,
    DVD_DRIVE_STATUS_NO_DISK = 0x03000000,
} DVDDriveStatus;

typedef enum DVDAudioStreamCommand {
    DVD_AUDIO_STREAM_START = 0,
    DVD_AUDIO_STREAM_CANCEL = 1 << 16,
} DVDAudioStreamCommand;

typedef enum DVDAudioStatusCommand {
    DVD_AUDIO_REQUEST_STATUS = 0,
    DVD_AUDIO_PLAY_ADDR = 1 << 16,
    DVD_AUDIO_START_ADDR = 2 << 16,
    DVD_AUDIO_LENGTH = 3 << 16,
} DVDAudioStatusCommand;

typedef enum DVDStoredError {
    DVD_ERROR_STORE_DRIVE_ERROR = 0x01234567,
    DVD_ERROR_STORE_TIMEOUT = 0x01234568,
} DVDStoredError;

// dvderror.c
void __DVDStoreErrorCode(u32 error);

// dvdFatal.c
#ifdef __cplusplus
extern "C" {
#endif
void __DVDPrintFatalMessage(void);
#ifdef __cplusplus
}
#endif

// dvd.c
void __DVDAudioBufferConfig(struct DVDCommandBlock * block, unsigned long enable, unsigned long size, void (* callback)(long, struct DVDCommandBlock *));

// dvdfs.c
extern struct OSThreadQueue __DVDThreadQueue;
extern unsigned long __DVDLongFileNameFlag;

void __DVDFSInit();

// dvdlow.c
void __DVDInitWA(void);
void __DVDInterruptHandler(short unused, struct OSContext * context);

// dvdqueue.c
void __DVDClearWaitingQueue();
int __DVDPushWaitingQueue(long prio, struct DVDCommandBlock * block);
struct DVDCommandBlock * __DVDPopWaitingQueue();
int __DVDCheckWaitingQueue();
int __DVDDequeueWaitingQueue(struct DVDCommandBlock * block);
int __DVDIsBlockInWaitingQueue(struct DVDCommandBlock * block);

// fstload.c
void __fstLoad();

#endif // _DOLPHIN_DVD_INTERNAL_H_
