#ifndef GSAPI_GSCAMERA_GSCAMERA_H
#define GSAPI_GSCAMERA_GSCAMERA_H

#include <dolphin/mtx.h>

typedef struct GScamera GScamera;

#ifdef __cplusplus
extern "C" {
#endif

GScamera *GScameraCreate(void);
void GScameraDestroy(GScamera *camera);
void GScameraSetEye(GScamera *camera, const Vec *eye);
void GScameraSetRotation(GScamera *camera, const Vec *rotation);
void GScameraSetUpAndInterest(GScamera *camera, const Vec *up, const Vec *interest);
void GScameraGetPerspective(GScamera *camera, float *fov, float *aspect,
                            float *nearPlane, float *farPlane);
void GScameraSetPerspective(GScamera *camera, float fov, float aspect,
                            float nearPlane, float farPlane);

#ifdef __cplusplus
}
#endif

#endif
