#ifndef APP_MENU_MENUMODEL_H
#define APP_MENU_MENUMODEL_H

#include "GSAPI/GScamera/GScamera.h"
#include "GSAPI/GSlight/GSlight.h"
#include "GSAPI/GSmodel/GSmodel.h"
#include "GSAPI/GStexture/GStexture.h"
#include "GSAPI/GSthread/GSthread.h"
#include "pokemon/battlePokemon.h"
#include "pokemon/model.h"

typedef enum MenuModelKind {
    MENU_MODEL_RESOURCE,
    MENU_MODEL_POKEMON
} MenuModelKind;

typedef enum MenuModelState {
    MENU_MODEL_STATE_IDLE,
    MENU_MODEL_STATE_LOADING,
    MENU_MODEL_STATE_LOADED
} MenuModelState;

typedef enum MenuModelLight {
    MENU_MODEL_AMBIENT_LIGHT,
    MENU_MODEL_FILL_LIGHT,
    MENU_MODEL_KEY_LIGHT,
    MENU_MODEL_LIGHT_COUNT
} MenuModelLight;

typedef struct PokemonModelKey {
    u16 modelId;
    u16 wzxId;
} PokemonModelKey;

typedef union MenuModelKey {
    u32 modelId;
    PokemonModelKey pokemon;
} MenuModelKey;

typedef struct MenuModelParam {
    u8 kind;
    MenuModelKey key;
    union {
        u32 personality;
        u32 motion;
    } animation;
    u16 species;
    u8 shiny;
} MenuModelParam;

typedef struct MenuModel {
    u8 state;
    u8 loading;
    MenuModelParam requested;
    MenuModelParam current;
    union {
        PokemonModel *pokemon;
        GSmodel *resource;
    } activeModel;
    GSthread *request;
    int width;
    int height;
    GStexture *renderTarget;
    GScamera *camera;
    GSlight *lights[MENU_MODEL_LIGHT_COUNT];
} MenuModel;

#ifdef __cplusplus
extern "C" {
#endif

int menuModelInit(MenuModel *model, int width, int height);
int menuModelSetResource(MenuModel *model, u32 modelId);
int menuModelSetPokemon(MenuModel *model, BattlePokemon *pokemon);
int menuModelMatchesPokemon(MenuModel *model, BattlePokemon *pokemon);
int menuModelSetMotion(MenuModel *model, int motion);
int menuModelCancelLoad(MenuModel *model);
int menuModelWait(MenuModel *model, u8 wait);
GStexture *menuModelRender(MenuModel *model);
int menuModelTerm(MenuModel *model);

#ifdef __cplusplus
}
#endif

#endif
