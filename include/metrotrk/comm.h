#ifndef METROTRK_COMM_H
#define METROTRK_COMM_H

#ifdef __cplusplus
extern "C" {
#endif

struct OSContext;
typedef void (*TRKCommCallback)(long channel, struct OSContext* context);

#ifdef __cplusplus
}
#endif

#endif
