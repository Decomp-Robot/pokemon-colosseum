#ifndef APP_MODEL_MODELCACHE_H
#define APP_MODEL_MODELCACHE_H

#include "pokemon/types.h"

struct Pokemon;

typedef enum ModelCacheLoadStatus {
    MODEL_CACHE_MISSING = -1,
    MODEL_CACHE_PENDING,
    MODEL_CACHE_READY,
} ModelCacheLoadStatus;

#ifdef __cplusplus
extern "C" {
#endif

u8 modelCacheIsLoading(void);
int modelCacheLoadPokemon(struct Pokemon *pokemon, struct Pokemon *(*resolvePokemon)(void *), void *context);
int modelCacheGetPokemonModelId(struct Pokemon *pokemon);
s8 modelCacheGetModelLoadStatus(int modelId);

#ifdef __cplusplus
}
#endif

#endif
