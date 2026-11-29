#ifndef GSAPI_GSLIGHT_GSLIGHT_H
#define GSAPI_GSLIGHT_GSLIGHT_H

#include <dolphin/mtx.h>

typedef struct GSlight GSlight;

typedef enum GSlightKind {
    GS_LIGHT_AMBIENT,
    GS_LIGHT_INFINITE,
    GS_LIGHT_POINT,
    GS_LIGHT_SPOT
} GSlightKind;

#ifdef __cplusplus
extern "C" {
#endif

GSlight *GSlightCreate(void);
void GSlightDestroy(GSlight *light);
void GSlightSetEnabled(GSlight *light, u8 enabled);
void GSlightSetKind(GSlight *light, GSlightKind kind);
void GSlightSetColor(GSlight *light, const Vec *color);
void GSlightSetPosition(GSlight *light, const Vec *position);
void GSlightSetInterest(GSlight *light, const Vec *interest);

#ifdef __cplusplus
}
#endif

#endif
