#ifndef GUARD_ATLAS_POKEMON_H
#define GUARD_ATLAS_POKEMON_H

#include "atlas_world.h"
#include "atlas_actor_identity.h"
#include "atlas_plan.h"

enum AtlasPokemonRarity
{
    ATLAS_POKEMON_COMMON,
    ATLAS_POKEMON_UNCOMMON,
    ATLAS_POKEMON_RARE,
    ATLAS_POKEMON_VERY_RARE
};

struct AtlasPokemonSpawn
{
    u16 species;
    u16 graphicsId;
    u8 rarity;
};

/* Fast deterministic prefilter: sample expensive geographic data only for
 * candidate coordinates. X wraps at Atlas's dateline. */
bool8 AtlasPokemon_IsCandidate(s32 x, s32 y, u32 seed);
/* Final birth-site art check on a ready native tile, not a movement restriction. */
bool8 AtlasPokemon_BirthTileAllowed(u16 species, u16 tile);
bool8 AtlasPokemon_SelectBasin(s32 x, s32 y, u32 seed, const struct AtlasCell *cell, u8 basinHeight, struct AtlasPokemonSpawn *out);
bool8 AtlasPokemon_IsCandidateLayer(s32 x, s32 y, u32 seed, unsigned layer);
bool8 AtlasPokemon_SelectBasinLayer(s32 x, s32 y, u32 seed, const struct AtlasCell *cell, u8 basinHeight, unsigned layer, struct AtlasPokemonSpawn *out);

/* Sample only candidate sea births. A terrain cell reports the waterline,
 * while the plan retains the basin height used for ocean depth. */
static inline bool8 AtlasPokemon_SelectWorldLayer(s32 x, s32 y, u32 seed, const struct AtlasCell *cell, unsigned layer, struct AtlasPokemonSpawn *out)
{
    u8 height = ATLAS_PLAN_SEA;
    if (AtlasActor_LayerValid(layer) && cell && cell->waterform == ATLAS_SEA && gAtlasPlanReady)
    {
        struct AtlasPlanSample plan;
        s32 wx = x % ATLAS_WORLD_WIDTH;
        if (wx < 0) wx += ATLAS_WORLD_WIDTH;
        AtlasPlan_SampleDetail(wx, y, &plan);
        height = plan.height;
    }
    return AtlasPokemon_SelectBasinLayer(x, y, seed, cell, height, layer, out);
}

static inline bool8 AtlasPokemon_SelectWorld(s32 x, s32 y, u32 seed, const struct AtlasCell *cell, struct AtlasPokemonSpawn *out)
{
    return AtlasPokemon_SelectWorldLayer(x,y,seed,cell,ATLAS_LAYER_SURFACE,out);
}

bool8 AtlasPokemon_Select(s32 x, s32 y, u32 seed, const struct AtlasCell *cell, struct AtlasPokemonSpawn *out);

#endif
