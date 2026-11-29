#ifndef GSAPI_GSMODEL_GSMODEL_H
#define GSAPI_GSMODEL_GSMODEL_H

#include <dolphin/mtx.h>

typedef struct GSmodel GSmodel;

/*
 * Texture animation state of a model, held in the model flag word. The model
 * update advances the texture animation while it runs; starting the animation
 * is ignored on models that are not set up with texture animation data.
 */
typedef enum GSmodelFlag {
    GSMODEL_FLAG_TEXANIM_ENABLED = 0x00000004,
    GSMODEL_FLAG_TEXANIM_PRESENT = 0x00000008, /* the model has texture animation data */
    GSMODEL_FLAG_TEXANIM_RUNNING = 0x00000040, /* the model update advances the animation */
    GSMODEL_FLAG_TEXANIM_LINKED = 0x00002000,
    GSMODEL_FLAG_TEXANIM_FINISHED = 0x00008000, /* the animation ran to the end of its range */
} GSmodelFlag;

typedef struct GSmodelNode GSmodelNode;
typedef struct GSmodelBounds GSmodelBounds;
struct _HSD_PEDesc;

typedef enum GSmodelDrawFlags {
    GS_MODEL_DRAW_OPAQUE = 0x10,
    GS_MODEL_DRAW_TEXEDGE = 0x1000,
    GS_MODEL_DRAW_TRANSLUCENT = 0x2000,
    GS_MODEL_DRAW_ALL = GS_MODEL_DRAW_OPAQUE | GS_MODEL_DRAW_TEXEDGE | GS_MODEL_DRAW_TRANSLUCENT
} GSmodelDrawFlags;

typedef enum GSmodelAnimationLoop {
    GS_MODEL_ANIMATION_ONCE,
    GS_MODEL_ANIMATION_LOOP
} GSmodelAnimationLoop;

#ifdef __cplusplus
extern "C" {
#endif

void GSmodelLinkTexAnimToAnim(GSmodel *model, u8 link);
u8 GSmodelTexAnimIsPresent(GSmodel *model);
u8 GSmodelTexAnimIsEnabled(GSmodel *model);
u8 GSmodelTexAnimIsFinished(GSmodel *model);
void GSmodelStopTexAnimation(GSmodel *model);
void GSmodelStartTexAnimation(GSmodel *model);

void GSmodelDestroy(GSmodel *model);
void GSmodelSelectAnimation(GSmodel *model, u32 motion);
void GSmodelSetAnimationSpeed(GSmodel *model, float speed);
void GSmodelStartAnimation(GSmodel *model);
void GSmodelSetAnimationLoop(GSmodel *model, GSmodelAnimationLoop loop);
void GSmodelSetVisible(GSmodel *model, u8 visible);
void GSmodelSetRotation(GSmodel *model, const Vec *rotation);
void GSmodelUpdate(GSmodel *model);
void GSmodelDraw(GSmodel *model, GSmodelDrawFlags flags);
void GSmodelSetPEDesc(GSmodel *model, const struct _HSD_PEDesc *desc);
void GSmodelRestorePEDesc(GSmodel *model);
u8 GSmodelBeginNodeQuery(GSmodel *model);
int GSmodelGetNodeCount(GSmodel *model);
GSmodelNode *GSmodelGetNode(GSmodel *model, int index);
void GSmodelNodeGetTransform(GSmodelNode *node, Vec *position, Vec *rotation, Vec *scale);
void GSmodelNodeRelease(GSmodelNode *node);
void GSmodelEndNodeQuery(GSmodel *model);
GSmodelBounds *GSmodelGetBounds(GSmodel *model);
void GSmodelBoundsGetSize(GSmodelBounds *bounds, Vec *size);

#ifdef __cplusplus
}
#endif

#endif
