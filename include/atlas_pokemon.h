#ifndef GUARD_ATLAS_POKEMON_H
#define GUARD_ATLAS_POKEMON_H

#include "atlas_world.h"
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
bool8 AtlasPokemon_SelectBasin(s32 x, s32 y, u32 seed, const struct AtlasCell *cell, u8 basinHeight, struct AtlasPokemonSpawn *out);

/* Sample only candidate sea births. A terrain cell reports the waterline,
 * while the plan retains the basin height used for ocean depth. */
static inline bool8 AtlasPokemon_SelectWorld(s32 x, s32 y, u32 seed, const struct AtlasCell *cell, struct AtlasPokemonSpawn *out)
{
    u8 height = ATLAS_PLAN_SEA;
    if (cell && cell->waterform == ATLAS_SEA && gAtlasPlanReady)
    {
        struct AtlasPlanSample plan;
        s32 wx = x % ATLAS_WORLD_WIDTH;
        if (wx < 0) wx += ATLAS_WORLD_WIDTH;
        AtlasPlan_SampleDetail(wx, y, &plan);
        height = plan.height;
    }
    return AtlasPokemon_SelectBasin(x, y, seed, cell, height, out);
}

bool8 AtlasPokemon_Select(s32 x, s32 y, u32 seed, const struct AtlasCell *cell, struct AtlasPokemonSpawn *out);

#endif
