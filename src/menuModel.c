#include "app/menu/menuModel.h"
#include "app/floor/floorObject.h"
#include "app/floor/floorStack.h"
#include "app/math/vec.h"
#include "app/model/modelCache.h"
#include "app/task/task.h"
#include "GSAPI/GSdebug.h"
#include "GSAPI/GSgfx/GSgfx.h"

#include <dolphin/gx/GXEnum.h>
#include <sysdolphin/baselib/math.h>
#include <sysdolphin/baselib/mobj.h>
#include <math.h>
#include <string.h>

static const u8 MENU_MODEL_LOAD_PRIORITY = 1;
static const u32 MENU_MODEL_LOAD_STACK_SIZE = 16384;
static const int MENU_MODEL_MAX_INSTANCES = 4;
static const int MENU_MODEL_MIN_SIZE = 256;
static const int MENU_MODEL_MAX_WIDTH = 640;
static const int MENU_MODEL_MAX_HEIGHT = 480;
static const float MENU_MODEL_RESOURCE_ANIMATION_SPEED = 0.5f;
static const float MENU_MODEL_PREVIEW_FOV = 35.0f;
static const float MENU_MODEL_PREVIEW_DISTANCE_SCALE = 0.8f;
static const int MENU_MODEL_PREVIEW_PITCH_DEGREES = -5;
static const int MENU_MODEL_PREVIEW_YAW_DEGREES = 15;

static u8 pokemonModelPoolInitialized;
static int menuModelCount;

static int menuModelFrameModel(MenuModel *model)
{
    static Vec cameraUp = { 0.0f, 1.0f, 0.0f };
    static Vec cameraTarget = { 0.0f, 0.0f, 0.0f };
    GSmodel *instance;
    GSmodelNode *node;
    Vec size;
    Vec eye;
    Vec anchor;
    float fov, aspect, nearPlane, farPlane;
    float speciesScale, yawRadians;
    float sizeScale;
    float extent;
    float halfFovTan;
    float distance;

    if (model == NULL) {
        return 0;
    }

    if (model->current.kind != MENU_MODEL_RESOURCE) {
        instance = pokemonModelGetInstance(model->activeModel.pokemon);
        switch (pokemonModelGetSize(model->activeModel.pokemon)) {
        case POKEMON_MODEL_SIZE_SMALLEST:
            sizeScale = 0.8f;
            break;
        case POKEMON_MODEL_SIZE_SMALL:
            sizeScale = 0.9f;
            break;
        case POKEMON_MODEL_SIZE_NORMAL:
            sizeScale = 1.0f;
            break;
        case POKEMON_MODEL_SIZE_LARGE:
            sizeScale = 1.1f;
            break;
        case POKEMON_MODEL_SIZE_LARGER:
            sizeScale = 1.15f;
            break;
        case POKEMON_MODEL_SIZE_LARGEST:
            sizeScale = 1.2f;
            break;
        default:
            sizeScale = 1.0f;
            break;
        }
        pokemonModelGetFramingParameters(model->current.species, &speciesScale, &yawRadians);
    } else {
        instance = model->activeModel.resource;
        sizeScale = 1.0f;
        speciesScale = 1.0f;
    }

    if (instance == NULL) {
        model->state = MENU_MODEL_STATE_IDLE;
        return 0;
    }

    GSmodelBeginNodeQuery(instance);
    node = GSmodelGetNode(instance, GSmodelGetNodeCount(instance) - 1);
    if (node != NULL) {
        GSmodelNodeGetTransform(node, &anchor, NULL, NULL);
        GSmodelNodeRelease(node);
    }
    GSmodelEndNodeQuery(instance);
    GSmodelBoundsGetSize(GSmodelGetBounds(instance), &size);

    if (model->camera == NULL) {
        return 0;
    }
    GScameraGetPerspective(model->camera, &fov, &aspect, &nearPlane, &farPlane);
    aspect = (float)model->width / model->height;
    fov = MENU_MODEL_PREVIEW_FOV;
    if (size.x > size.y) {
        extent = size.x;
    } else {
        extent = size.y;
    }
    halfFovTan = tan(fov * (HSD_DEG_TO_RAD_F * 0.5f));
    distance = MENU_MODEL_PREVIEW_DISTANCE_SCALE * (extent / sizeScale) / halfFovTan;
    distance *= speciesScale;
    vecSet(&eye, 1.0f, anchor.y, distance);
    GScameraSetEye(model->camera, &eye);
    GScameraSetPerspective(model->camera, fov, aspect, nearPlane, farPlane);
    vecSet(&cameraTarget, 0.0f, anchor.y, anchor.z);
    GScameraSetUpAndInterest(model->camera, &cameraUp, &cameraTarget);

    {
        Vec lightColor = { 255.0f, 255.0f, 255.0f };
        Vec lightPosition;

        memcpy(&lightPosition, &eye, sizeof(lightPosition));
        lightPosition.x -= 20.0f;
        lightPosition.y += 40.0f;
        GSlightSetKind(model->lights[MENU_MODEL_KEY_LIGHT], GS_LIGHT_POINT);
        GSlightSetColor(model->lights[MENU_MODEL_KEY_LIGHT], &lightColor);
        GSlightSetPosition(model->lights[MENU_MODEL_KEY_LIGHT], &lightPosition);
        GSlightSetInterest(model->lights[MENU_MODEL_KEY_LIGHT], &anchor);
        GSlightSetEnabled(model->lights[MENU_MODEL_KEY_LIGHT], TRUE);
    }
    return 1;
}

static int menuModelLoadThread(MenuModel *model)
{
    GSmodel *instance;
    Vec rotation;

    if (model == NULL) {
        return 0;
    }
    if (model->loading == 0) {
        return 0;
    }
    while (modelCacheIsLoading()) {
        waitFrame();
    }
    if (!pokemonModelPoolInitialized) {
        pokemonModelPoolInitialized = 1;
        pokemonModelPoolInit(MENU_MODEL_MAX_INSTANCES);
    }

    do {
        menuModelCancelLoad(model);
        model->state = MENU_MODEL_STATE_LOADING;
        model->loading = 0;
        model->current = model->requested;
        if (model->current.kind != MENU_MODEL_RESOURCE) {
            model->activeModel.pokemon = pokemonModelCreate(
                model->current.key.pokemon.modelId, model->current.animation.personality, model->current.shiny);
            if (model->activeModel.pokemon == NULL) {
                model->state = MENU_MODEL_STATE_IDLE;
                return 0;
            }
            instance = pokemonModelGetInstance(model->activeModel.pokemon);
            if (instance == NULL) {
                model->state = MENU_MODEL_STATE_IDLE;
                return 0;
            }
            GSmodelSetVisible(instance, FALSE);
            if (model->current.key.pokemon.wzxId != POKEMON_WZX_NONE &&
                pokemonModelLoadAnimation(model->activeModel.pokemon,
                                          model->current.key.pokemon.wzxId,
                                          POKEMON_ANIM_GROUP_WZX, 0)) {
                pokemonModelDisableAnimationEffects(model->activeModel.pokemon,
                                                    model->current.key.pokemon.wzxId,
                                                    POKEMON_ANIM_GROUP_WZX);
                pokemonModelPlayAnimation(model->activeModel.pokemon,
                                          model->current.key.pokemon.wzxId,
                                          POKEMON_ANIM_GROUP_WZX);
            }
        } else {
            model->activeModel.resource = floorOpenObject(model->current.key.modelId);
            if (model->activeModel.resource == NULL) {
                return 0;
            }
            if (GSmodelTexAnimIsEnabled(model->activeModel.resource)) {
                GSmodelSelectAnimation(model->activeModel.resource, model->current.animation.motion);
                GSmodelSetAnimationSpeed(model->activeModel.resource, MENU_MODEL_RESOURCE_ANIMATION_SPEED);
                GSmodelStartAnimation(model->activeModel.resource);
            }
            GSmodelSetVisible(model->activeModel.resource, FALSE);
            instance = model->activeModel.resource;
        }
        GSmodelSetAnimationLoop(instance, GS_MODEL_ANIMATION_LOOP);
        vecSet(&rotation, MENU_MODEL_PREVIEW_PITCH_DEGREES * HSD_DEG_TO_RAD_F,
               MENU_MODEL_PREVIEW_YAW_DEGREES * HSD_DEG_TO_RAD_F, 0.0f);
        GSmodelSetRotation(instance, &rotation);
        menuModelFrameModel(model);
        model->state = MENU_MODEL_STATE_LOADED;
    } while (model->loading == 1);

    model->request = NULL;
    return 1;
}

int menuModelInit(MenuModel *model, int width, int height)
{
    Vec eye = { 0.0f, 0.0f, 15.0f };
    Vec rotation = { 0.0f, 0.0f, 0.0f };
    Vec lightInterest = { 0.0f, 0.0f, 0.0f };
    Vec white = { 255.0f, 255.0f, 255.0f };
    const float ambientIntensity = 80.0f;
    Vec ambientColor = { ambientIntensity, ambientIntensity, ambientIntensity };
    int i;

    if (model == NULL) {
        return 0;
    }

    memset(model, 0, sizeof(*model));

    if (menuModelCount >= MENU_MODEL_MAX_INSTANCES) {
        GSdebugPrintfNoFloat("[%s] 参照回数上限オーバー\n", __FUNCTION__);
        return 0;
    }

    model->width = width;
    model->height = height;
    if (width < MENU_MODEL_MIN_SIZE) {
        width = MENU_MODEL_MIN_SIZE;
    }
    if (width > MENU_MODEL_MAX_WIDTH) {
        width = MENU_MODEL_MAX_WIDTH;
    }
    if (height < MENU_MODEL_MIN_SIZE) {
        height = MENU_MODEL_MIN_SIZE;
    }
    if (height > MENU_MODEL_MAX_HEIGHT) {
        height = MENU_MODEL_MAX_HEIGHT;
    }

    model->renderTarget = GStextureCreate(width, height, GS_TEXTURE_RGBA8, GS_TEXTURE_PALETTE_NONE, 0);
    if (model->renderTarget == NULL) {
        GSdebugPrintfNoFloat("[%s] テクスチャの確保に失敗\n", __FUNCTION__);
        return 0;
    }
    GStextureSetFilter(model->renderTarget, GS_TEXTURE_FILTER_LINEAR,
                       GS_TEXTURE_FILTER_LINEAR, GS_TEXTURE_MIP_NONE);
    model->camera = GScameraCreate();
    if (model->camera == NULL) {
        GSdebugPrintfNoFloat("[%s] カメラの確保に失敗\n", __FUNCTION__);
        return 0;
    }

    GScameraSetEye(model->camera, &eye);
    GScameraSetRotation(model->camera, &rotation);

    for (i = 0; i < MENU_MODEL_LIGHT_COUNT; i++) {
        GSlight *light = GSlightCreate();
        if (light == NULL) {
            continue;
        }
        switch (i) {
        case MENU_MODEL_AMBIENT_LIGHT:
            GSlightSetKind(light, GS_LIGHT_AMBIENT);
            GSlightSetColor(light, &ambientColor);
            break;
        case MENU_MODEL_FILL_LIGHT:
            GSlightSetKind(light, GS_LIGHT_POINT);
            GSlightSetColor(light, &white);
            GSlightSetPosition(light, &eye);
            GSlightSetInterest(light, &lightInterest);
            break;
        case MENU_MODEL_KEY_LIGHT:
            vecSet(&eye, 10.0f, 10.0f, 10.0f);
            GSlightSetKind(light, GS_LIGHT_POINT);
            GSlightSetColor(light, &white);
            GSlightSetPosition(light, &eye);
            GSlightSetInterest(light, &lightInterest);
            break;
        }
        GSlightSetEnabled(light, FALSE);
        model->lights[i] = light;
    }

    if (menuModelCount == 0) {
        pokemonModelPoolInitialized = 0;
    }
    menuModelCount++;
    return 1;
}

int menuModelTerm(MenuModel *model)
{
    int i;

    if (model == NULL) {
        return 0;
    }
    if (menuModelCount <= 0) {
        GSdebugPrintfNoFloat("[%s] 必要以上に開放しようとしました\n", __FUNCTION__);
        return 0;
    }

    model->loading = 0;

    while (1) {
        if (model->request == NULL) {
            break;
        }
        if (GSthreadGetRunning(model->request) == 0) {
            GSthreadRelease(model->request);
            break;
        }
        waitFrame();
    }

    menuModelCancelLoad(model);

    for (i = 0; i < MENU_MODEL_LIGHT_COUNT; i++) {
        if (model->lights[i] != NULL) {
            GSlightDestroy(model->lights[i]);
            model->lights[i] = NULL;
        }
    }
    if (model->camera != NULL) {
        GScameraDestroy(model->camera);
        model->camera = NULL;
    }
    if (model->renderTarget != NULL) {
        GStextureDestroy(model->renderTarget);
        model->renderTarget = NULL;
    }

    if (--menuModelCount == 0 && pokemonModelPoolInitialized != 0) {
        pokemonModelPoolTerm();
        pokemonModelPoolInitialized = 0;
    }
    return 1;
}

static inline u8 menuModelParamMatches(const MenuModelParam *param, const MenuModelParam *spec)
{
    if (param->kind == spec->kind) {
        if (param->kind != MENU_MODEL_RESOURCE) {
            if (param->key.pokemon.modelId == spec->key.pokemon.modelId &&
                param->key.pokemon.wzxId == spec->key.pokemon.wzxId &&
                param->animation.personality == spec->animation.personality &&
                param->shiny == spec->shiny) {
                return 1;
            }
        } else if (param->key.modelId == spec->key.modelId) {
            return 1;
        }
    }
    return 0;
}

static inline void menuModelParamFromPokemon(MenuModelParam *spec, BattlePokemon *pokemon)
{
    u16 species;

    spec->kind = MENU_MODEL_POKEMON;
    species = battlePokemonGetValue(pokemon, 0, BATTLE_POKEMON_VALUE_SPECIES, 0);
    spec->species = species;
    spec->key.pokemon.modelId =
        battlePokemonGetValue(NULL, species, BATTLE_POKEMON_VALUE_SPECIES_MODEL_ID, 0);
    if (battlePokemonGetValue(pokemon, 0, BATTLE_POKEMON_VALUE_IS_SHADOW, 0) != 0) {
        if (battlePokemonHasStatus(pokemon, STATUS_DESCRIPTOR_HYPER_MODE) == 1) {
            spec->key.pokemon.wzxId = POKEMON_WZX_HYPER_POKEMON;
        } else {
            spec->key.pokemon.wzxId = POKEMON_WZX_DARK_POKEMON;
        }
    } else {
        spec->key.pokemon.wzxId = POKEMON_WZX_NONE;
    }
    spec->animation.personality = battlePokemonGetValue(pokemon, 0, BATTLE_POKEMON_VALUE_PERSONALITY, 0);
    spec->shiny = battlePokemonGetValue(pokemon, 0, BATTLE_POKEMON_VALUE_IS_SHINY, 0);
}

static inline u8 menuModelMatchesResource(MenuModel *model, u32 modelId)
{
    MenuModelParam spec;

    if (model == NULL) {
        return 0;
    }
    spec.kind = MENU_MODEL_RESOURCE;
    spec.key.modelId = modelId;
    spec.animation.motion = 0;
    if (model->loading) {
        return menuModelParamMatches(&model->requested, &spec);
    }
    return menuModelParamMatches(&model->current, &spec);
}

u8 menuModelMatchesPokemon(MenuModel *model, BattlePokemon *pokemon)
{
    MenuModelParam spec;
    u8 result;

    if (model == NULL) {
        return 0;
    }
    menuModelParamFromPokemon(&spec, pokemon);
    if (model->loading) {
        result = menuModelParamMatches(&model->requested, &spec);
    } else {
        result = menuModelParamMatches(&model->current, &spec);
    }
    return result;
}

int menuModelSetResource(MenuModel *model, u32 modelId)
{
    if (model == NULL) {
        return 0;
    }
    if (menuModelMatchesResource(model, modelId) != 0) {
        return 0;
    }
    switch (model->state) {
    case MENU_MODEL_STATE_IDLE:
        model->state = MENU_MODEL_STATE_LOADING;
        break;
    case MENU_MODEL_STATE_LOADING:
    case MENU_MODEL_STATE_LOADED:
        break;
    }
    model->requested.kind = MENU_MODEL_RESOURCE;
    model->requested.key.modelId = modelId;
    model->loading = 1;

    if (model->request != NULL) {
        if (GSthreadGetRunning(model->request) != 0) {
            return 1;
        }
        GSthreadRelease(model->request);
    }
    model->request = GSthreadCreate(MENU_MODEL_LOAD_PRIORITY, floorStackGetThreadGroupID(),
                                    MENU_MODEL_LOAD_STACK_SIZE, TRUE, TRUE, menuModelLoadThread);
    if (model->request != NULL) {
        GSthreadSetArgs(model->request, 1, model);
    }
    return 0;
}

int menuModelSetPokemon(MenuModel *model, BattlePokemon *pokemon)
{
    if (model == NULL) {
        return 0;
    }
    if (menuModelMatchesPokemon(model, pokemon)) {
        return 0;
    }
    switch (model->state) {
    case MENU_MODEL_STATE_IDLE:
        model->state = MENU_MODEL_STATE_LOADING;
        break;
    case MENU_MODEL_STATE_LOADING:
    case MENU_MODEL_STATE_LOADED:
        break;
    }
    menuModelParamFromPokemon(&model->requested, pokemon);
    model->loading = 1;

    if (model->request != NULL) {
        if (GSthreadGetRunning(model->request) != 0) {
            return 1;
        }
        GSthreadRelease(model->request);
    }
    model->request = GSthreadCreate(MENU_MODEL_LOAD_PRIORITY, floorStackGetThreadGroupID(),
                                    MENU_MODEL_LOAD_STACK_SIZE, TRUE, TRUE, menuModelLoadThread);
    if (model->request != NULL) {
        GSthreadSetArgs(model->request, 1, model);
    }
    return 1;
}

int menuModelCancelLoad(MenuModel *model)
{
    if (model == NULL) {
        return 0;
    }
    model->loading = 0;
    if (model->current.kind != MENU_MODEL_RESOURCE) {
        if (model->activeModel.pokemon != NULL) {
            pokemonModelDestroy(model->activeModel.pokemon);
            model->activeModel.pokemon = NULL;
        }
    } else {
        if (model->activeModel.resource != NULL) {
            GSmodelDestroy(model->activeModel.resource);
            model->activeModel.resource = NULL;
        }
    }
    model->state = MENU_MODEL_STATE_IDLE;
    return 1;
}

u8 menuModelWait(MenuModel *model, u8 wait)
{
    if (model == NULL) {
        return 0;
    }
    while (1) {
        if (model->state != MENU_MODEL_STATE_LOADING) {
            return 0;
        }
        if (wait == 0) {
            break;
        }
        waitFrame();
    }
    return 1;
}

GStexture *menuModelRender(MenuModel *model)
{
    static HSD_PEDesc previewPE = {
        HSD_PE_COLOR_UPDATE | HSD_PE_ALPHA_UPDATE | HSD_PE_Z_TEST_ENABLE | HSD_PE_Z_WRITE_ENABLE,
        0, 0, 255,
        GX_BM_BLEND, GX_BL_SRCALPHA, GX_BL_INVSRCALPHA, GX_LO_SET,
        GX_LESS, GX_GREATER, GX_AOP_OR, GX_NEVER
    };

    GSmodel *instance;
    GScamera *savedCamera;
    u16 savedScissorLeft;
    u16 savedScissorTop;
    u16 savedScissorRight;
    u16 savedScissorBottom;
    u16 savedViewportLeft;
    u16 savedViewportTop;
    u16 savedViewportRight;
    u16 savedViewportBottom;
    u16 width;
    u16 height;
    int i;

    if (model == NULL) {
        return NULL;
    }
    if (model->renderTarget == NULL) {
        return NULL;
    }
    if (model->state != MENU_MODEL_STATE_LOADED) {
        return NULL;
    }

    if (model->current.kind != MENU_MODEL_RESOURCE) {
        instance = pokemonModelGetInstance(model->activeModel.pokemon);
    } else {
        instance = model->activeModel.resource;
    }
    if (instance == NULL) {
        return NULL;
    }

    GSmodelUpdate(instance);
    GSmodelSetPEDesc(instance, &previewPE);

    for (i = 0; i < MENU_MODEL_LIGHT_COUNT; i++) {
        if (model->lights[i] != NULL) {
            GSlightSetEnabled(model->lights[i], TRUE);
        }
    }

    savedCamera = GSgfxGetCamera();
    GSgfxSetRequestMode(GS_GFX_REQUEST_IMMEDIATE);
    GSgfxSetPixelFormat(GS_GFX_RGBA6_Z24);
    GSgfxGetScissor(&savedScissorLeft, &savedScissorTop, &savedScissorRight, &savedScissorBottom);
    GSgfxGetViewport(&savedViewportLeft, &savedViewportTop, &savedViewportRight, &savedViewportBottom);
    GSgfxSetCamera(model->camera);
    GSgfxSetCamera(model->camera);
    width = GStextureGetWidth(model->renderTarget) - 1;
    height = GStextureGetHeight(model->renderTarget) - 1;
    GSgfxSetScissor(0, 0, width, height);
    GSgfxSetViewport(0, 0, width, height);
    GSgfxUpdateCamera();
    GSgfxBeginRender(model->renderTarget, FALSE);

    if (model->current.kind != MENU_MODEL_RESOURCE) {
        pokemonModelSetVisible(model->activeModel.pokemon, TRUE);
        pokemonModelSetEffectParticlesVisible(model->activeModel.pokemon, TRUE);
        pokemonModelUpdateAll();
        pokemonModelDraw(model->activeModel.pokemon);
        pokemonModelSetVisible(model->activeModel.pokemon, FALSE);
        pokemonModelSetEffectParticlesVisible(model->activeModel.pokemon, FALSE);
    } else {
        GSmodelDraw(model->activeModel.resource, GS_MODEL_DRAW_ALL);
    }

    GSgfxEndRender();
    GSgfxSetPixelFormat(GS_GFX_RGB8_Z24);
    GSgfxSetCamera(savedCamera);
    GSgfxSetScissor(savedScissorLeft, savedScissorTop, savedScissorRight, savedScissorBottom);
    GSgfxSetViewport(savedViewportLeft, savedViewportTop, savedViewportRight, savedViewportBottom);
    GSgfxUpdateCamera();
    GSgfxSetRequestMode(GS_GFX_REQUEST_QUEUED);

    for (i = 0; i < MENU_MODEL_LIGHT_COUNT; i++) {
        if (model->lights[i] != NULL) {
            GSlightSetEnabled(model->lights[i], FALSE);
        }
    }

    GSmodelRestorePEDesc(instance);
    return model->renderTarget;
}

int menuModelSetMotion(MenuModel *model, int motion)
{
    if (model == NULL) {
        return 0;
    }
    if (model->loading) {
        if (model->requested.kind == MENU_MODEL_RESOURCE) {
            model->requested.animation.motion = motion;
        }
    } else if (model->current.kind == MENU_MODEL_RESOURCE) {
        model->current.animation.motion = motion;
        if (GSmodelTexAnimIsEnabled(model->activeModel.resource)) {
            GSmodelSelectAnimation(model->activeModel.resource, model->current.animation.motion);
            GSmodelSetAnimationSpeed(model->activeModel.resource, MENU_MODEL_RESOURCE_ANIMATION_SPEED);
            GSmodelStartAnimation(model->activeModel.resource);
        }
    }
    return 1;
}
