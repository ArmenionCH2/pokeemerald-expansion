#include "global.h"
#include "atlas_pokemon.h"
#include "atlas_plan.h"
#include "constants/event_objects.h"
#include "constants/species.h"
#include "data/atlas_habitats.h"

/* Expansion's species graphics include directional walking frames and dynamic
 * palettes. Keep the full 16-bit graphics identity through native spawning. */
#define ATLAS_POKEMON_SPAWN_PER_MILLE 10

static u32 Mix(u32 value)
{
    value ^= value >> 16;
    value *= 0x7FEB352Du;
    value ^= value >> 15;
    value *= 0x846CA68Bu;
    return value ^ (value >> 16);
}

static inline s32 CanonicalX(s32 x)
{
    // Ordinary scan coordinates are already canonical. ARM7TDMI has no
    // integer divide instruction; reserve the modulo for seam/extended X.
    if ((u32)x >= ATLAS_WORLD_WIDTH)
    {
        x %= ATLAS_WORLD_WIDTH;
        if (x < 0)
            x += ATLAS_WORLD_WIDTH;
    }
    return x;
}

static u32 PositionHash(s32 x, s32 y, u32 seed)
{
    x = CanonicalX(x);
    return Mix(seed ^ (u32)x * 0x9E3779B1u ^ (u32)y * 0x85EBCA77u);
}

static u32 LayerHash(s32 x, s32 y, u32 seed, unsigned layer)
{
    u32 hash=PositionHash(x,y,seed);
    // Match the existing surface population byte-for-byte; underwater has
    // a separate deterministic birth stream at the same geographic tile.
    return layer == ATLAS_LAYER_UNDERWATER ? Mix(hash ^ 0xD1B54A35u) : hash;
}

bool8 AtlasPokemon_IsCandidateLayer(s32 x, s32 y, u32 seed, unsigned layer)
{
    /* Latitude is bounded; longitude remains cyclic. Do not propose
     * scenery actors beyond either pole, even with a synthetic cell. */
    if (!AtlasActor_LayerValid(layer) || y < -ATLAS_WORLD_HALF_HEIGHT || y >= ATLAS_WORLD_HALF_HEIGHT)
        return FALSE;
    return Mix(LayerHash(x, y, seed, layer) ^ 0xA341316Cu) % 1000 < ATLAS_POKEMON_SPAWN_PER_MILLE;
}

bool8 AtlasPokemon_IsCandidate(s32 x, s32 y, u32 seed)
{
    return AtlasPokemon_IsCandidateLayer(x,y,seed,ATLAS_LAYER_SURFACE);
}

static enum LandPool LandPoolFor(const struct AtlasCell *cell, u32 draw)
{
    // Cold beats altitude. Retain a quarter of local residents along
    // shores and high ridges rather than erasing the surrounding biome.
    if (cell->temperature < 45 || cell->biome == ATLAS_TUNDRA)
        return POOL_TUNDRA;
    if ((draw & 3) != 0)
    {
        if (cell->elevation > 195)
            return POOL_UPLAND;
        if (cell->landform == ATLAS_COAST || cell->landform == ATLAS_ROCK_COAST)
            return POOL_COAST;
    }
    switch (cell->biome)
    {
    case ATLAS_TAIGA: return POOL_TAIGA;
    case ATLAS_JUNGLE: return POOL_JUNGLE;
    case ATLAS_FOREST: return POOL_FOREST;
    case ATLAS_WETLAND: return POOL_WETLAND;
    case ATLAS_DESERT: return POOL_DESERT;
    case ATLAS_SAVANNA: return POOL_SAVANNA;
    default: return POOL_GRASSLAND;
    }
}

static u16 RegionalSpecies(s32 x, s32 y, u32 seed, const struct AtlasCell *cell, u32 hash, u8 rarity)
{
    u32 draw = Mix(hash ^ 0xDE97B31Du);
    enum LandPool habitat = LandPoolFor(cell, draw);
    const u16 *starts = sLandPoolStarts[habitat];
    u16 begin = starts[rarity], count = starts[rarity+1] - begin;
    if (count == 1)
        return sLandPools[begin];
    if (rarity >= ATLAS_POKEMON_RARE)
        return sLandPools[begin + ((draw >> 4) % count)];

    // Same dominant species throughout a 65,536-tile region. Three of
    // four draws use it. The rest sample the whole local tier uniformly.
    x = CanonicalX(x);
    u32 region = Mix(seed ^ ((u32)x >> 16) * 0x9E3779B1u
                     ^ ((u32)(y + ATLAS_WORLD_HALF_HEIGHT) >> 16) * 0x85EBCA77u
                     ^ (u32)habitat * 0xC2B2AE35u ^ rarity);
    u32 pick = (draw & 12) ? region : draw >> 4;
    return sLandPools[begin + pick % count];
}

enum { ATLAS_OFFSHORE_SEA = ATLAS_LAKE + 1, ATLAS_DEEP_SEA, ATLAS_COLD_LAKE };

// Birth habitat uses stable terrain, independent of the loaded camera window.
static unsigned WaterPool(const struct AtlasCell *cell, u8 basinHeight)
{
    if (cell->waterform == ATLAS_SEA)
    {
        int drop = ATLAS_PLAN_SEA - basinHeight;
        if (drop >= 32) return ATLAS_DEEP_SEA;
        if (drop >= 10) return ATLAS_OFFSHORE_SEA;
    }
    if (cell->waterform == ATLAS_LAKE && cell->temperature < 135)
        return ATLAS_COLD_LAKE;
    return cell->waterform;
}

#include "data/atlas_water_habitats.h"

static u16 WaterSpecies(const struct AtlasCell *cell, u8 basinHeight, u32 hash, u8 rarity)
{
    const u16 *starts = sWaterPoolStarts[WaterPool(cell, basinHeight)];
    u16 begin = starts[rarity], count = starts[rarity + 1] - begin;
    // The original four-tier catalog had one species in each span. Retain
    // its exact result when replayed; expanded spans draw independently
    // of the birth probability, rarity and surface/underwater hash.
    if (!count)
        return SPECIES_NONE;
    if (count == 1)
        return sWaterPools[begin];
    return sWaterPools[begin + Mix(hash ^ 0x6A09E667u) % count];
}

bool8 AtlasPokemon_SelectBasinLayer(s32 x, s32 y, u32 seed, const struct AtlasCell *cell, u8 basinHeight, unsigned layer, struct AtlasPokemonSpawn *out)
{
    u32 hash, roll;
    u8 rarity;
    u16 species = SPECIES_NONE;

    if (out == NULL)
        return FALSE;
    out->species = SPECIES_NONE;
    out->graphicsId = 0;
    out->rarity = ATLAS_POKEMON_COMMON;
    if (!AtlasActor_LayerValid(layer) || cell == NULL || y < -ATLAS_WORLD_HALF_HEIGHT
     || y >= ATLAS_WORLD_HALF_HEIGHT || cell->biome > ATLAS_WETLAND
     || cell->waterform > ATLAS_LAKE || cell->landform > ATLAS_KNOLL
     || (layer == ATLAS_LAYER_UNDERWATER && cell->waterform == ATLAS_DRY))
        return FALSE;

    hash = LayerHash(x, y, seed, layer);
    if (Mix(hash ^ 0xA341316Cu) % 1000 >= ATLAS_POKEMON_SPAWN_PER_MILLE)
        return FALSE;
    roll = Mix(hash ^ 0xC8013EA4u) % 1000;
    rarity = roll < 700 ? ATLAS_POKEMON_COMMON
           : roll < 920 ? ATLAS_POKEMON_UNCOMMON
           : roll < 990 ? ATLAS_POKEMON_RARE : ATLAS_POKEMON_VERY_RARE;

    if (cell->waterform == ATLAS_DRY)
        species = RegionalSpecies(x, y, seed, cell, hash, rarity);
    else
    {
        species = WaterSpecies(cell, basinHeight, hash, rarity);
        if (species == SPECIES_NONE) return FALSE;
    }
    out->species = species;
    out->graphicsId = OBJ_EVENT_MON | species;
    out->rarity = rarity;
    return TRUE;
}

bool8 AtlasPokemon_SelectBasin(s32 x, s32 y, u32 seed, const struct AtlasCell *cell, u8 basinHeight, struct AtlasPokemonSpawn *out)
{
    return AtlasPokemon_SelectBasinLayer(x,y,seed,cell,basinHeight,ATLAS_LAYER_SURFACE,out);
}

bool8 AtlasPokemon_Select(s32 x, s32 y, u32 seed, const struct AtlasCell *cell, struct AtlasPokemonSpawn *out)
{
    return AtlasPokemon_SelectBasin(x, y, seed, cell, ATLAS_PLAN_SEA, out);
}
