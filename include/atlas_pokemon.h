#ifndef GUARD_ATLAS_POKEMON_H
#define GUARD_ATLAS_POKEMON_H

#include "atlas_world.h"
#include "atlas_actor_identity.h"
#include "atlas_plan.h"
#include "atlas_volcano.h"

enum AtlasPokemonRarity
{
    ATLAS_POKEMON_COMMON,
    ATLAS_POKEMON_UNCOMMON,
    ATLAS_POKEMON_RARE,
    ATLAS_POKEMON_VERY_RARE
};

/* Local morphology describes a prospective birthplace,
 * not a lava simulation, continuous movement constraint, or saved property. */
enum AtlasPokemonMicrohabitat
{
    ATLAS_MICROHABITAT_NONE,
    ATLAS_MICROHABITAT_VOLCANIC_SLOPE,
    ATLAS_MICROHABITAT_VOLCANIC_CRATER,
    ATLAS_MICROHABITAT_RECEIVING_WATER,
    ATLAS_MICROHABITAT_FRESHWATER_BANK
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
/* Pure explicit context selector. Ordinary synthetic and historical callers
 * retain the exact unrefined basin policy through SelectBasinLayer. */
bool8 AtlasPokemon_SelectHabitatLayer(s32 x, s32 y, u32 seed, const struct AtlasCell *cell, u8 basinHeight, unsigned layer, enum AtlasPokemonMicrohabitat microhabitat, struct AtlasPokemonSpawn *out);
/* Return the deterministic common affinity only in the matching prepared
 * current world. No terrain query. The caller must independently verify
 * the adjacent freshwater evidence before selecting this context. */
u16 AtlasPokemon_FreshwaterAffinity(s32 x,s32 y,u32 seed,
                                    const struct AtlasCell *cell,unsigned layer);


static inline bool8 AtlasPokemon_MicrohabitatCell(const struct AtlasCell *cell, unsigned layer)
{
    return cell && layer == ATLAS_LAYER_SURFACE && cell->waterform == ATLAS_DRY
        && cell->biome > ATLAS_OCEAN && cell->biome <= ATLAS_WETLAND
        && cell->biome != ATLAS_TUNDRA && cell->temperature >= 45
        && cell->landform <= ATLAS_KNOLL;
}

/* Only the two receiving-water roles are ordinary freshwater: other
 * hydraulic codes include the falling curtain, rapids, and unused values. */
static inline bool8 AtlasPokemon_ReceivingWaterCell(const struct AtlasCell *cell, unsigned layer)
{
    return cell && layer == ATLAS_LAYER_SURFACE && cell->waterform == ATLAS_RIVER
        && (cell->landform == ATLAS_SMALL_FALL_FOOT || cell->landform == ATLAS_PLUNGE_POOL);
}

/* Only actual candidate coordinates in the matching prepared world may
 * consult the cached geographic sampler. No seed or plan changes, terrain
 * generation, stream writes or new state. The terrain's own octagonal
 * distance and crater boundary define the two local preference zones. */
static inline enum AtlasPokemonMicrohabitat AtlasPokemon_WorldMicrohabitat(s32 x, s32 y, u32 seed, const struct AtlasCell *cell, unsigned layer)
{
#ifndef ATLAS_HABITAT_LEGACY
    /* The toe and the basin carry graphic roles but hold ordinary river
     * water. Do not open historical populations, unloaded worlds, the
     * waterfall itself, or a separate dive-layer habitat. */
    if (AtlasPokemon_ReceivingWaterCell(cell, layer)
        && gAtlasPlanReady && seed == gAtlasWorldSeed && AtlasWorld_Generation() >= 54)
        return ATLAS_MICROHABITAT_RECEIVING_WATER;
    if (AtlasPokemon_MicrohabitatCell(cell, layer) && gAtlasPlanReady
        && seed == gAtlasWorldSeed && AtlasWorld_Generation() >= 13
        && AtlasPokemon_IsCandidateLayer(x, y, seed, layer))
    {
        struct AtlasVolcano volcano;
        if ((u32)x >= ATLAS_WORLD_WIDTH)
        {
            x %= ATLAS_WORLD_WIDTH;
            if (x < 0) x += ATLAS_WORLD_WIDTH;
        }
        if (AtlasVolcano_Sample(x, y, &volcano) && volcano.radius
            && volcano.distance < volcano.radius)
            return volcano.distance < volcano.radius / 4
                ? ATLAS_MICROHABITAT_VOLCANIC_CRATER
                : ATLAS_MICROHABITAT_VOLCANIC_SLOPE;
    }
#else
    (void)x; (void)y; (void)seed; (void)cell; (void)layer;
#endif
    return ATLAS_MICROHABITAT_NONE;
}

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
    enum AtlasPokemonMicrohabitat microhabitat = out
        ? AtlasPokemon_WorldMicrohabitat(x, y, seed, cell, layer)
        : ATLAS_MICROHABITAT_NONE;
    return AtlasPokemon_SelectHabitatLayer(x, y, seed, cell, height, layer, microhabitat, out);
}

static inline bool8 AtlasPokemon_SelectWorld(s32 x, s32 y, u32 seed, const struct AtlasCell *cell, struct AtlasPokemonSpawn *out)
{
    return AtlasPokemon_SelectWorldLayer(x,y,seed,cell,ATLAS_LAYER_SURFACE,out);
}

bool8 AtlasPokemon_Select(s32 x, s32 y, u32 seed, const struct AtlasCell *cell, struct AtlasPokemonSpawn *out);

#endif
