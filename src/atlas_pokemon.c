#include "global.h"
#include "atlas_pokemon.h"
#include "atlas_field_notes.h"
#include "atlas_plan.h"
#include "constants/event_objects.h"
#include "constants/species.h"
#include "data/atlas_habitats.h"
#include "atlas_water_suitability.h"
#ifndef ATLAS_HABITAT_LEGACY
#include "atlas_range.h"
#include "atlas_land_suitability.h"
#include "data/atlas_habitat_supplements.h"
#include "data/atlas_land_calibration.h"
#include "atlas_habitat_weight.h"
#endif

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

static u16 LegacyRegionalSpecies(s32 x, s32 y, u32 seed, const struct AtlasCell *cell, u32 hash, u8 rarity)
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

#include "data/atlas_water_habitats.h"

// A ROM-only marker used by historical controlled emulator fixtures. It
// cannot be enabled by gameplay, saved data, or a runtime setting. Fixtures
// explicitly substitute a disposable ROM's pool tables and this byte.
#ifndef ATLAS_HABITAT_LEGACY
static const u8 sAtlasHabitatFixtureMode __attribute__((used)) = 0;
#endif

static bool8 HistoricalHabitat(void)
{
#ifdef ATLAS_HABITAT_LEGACY
    return TRUE;
#else
    return *(const volatile u8 *)&sAtlasHabitatFixtureMode == 1;
#endif
}

bool8 AtlasPokemon_BirthTileAllowed(u16 species, u16 tile)
{
#ifdef ATLAS_HABITAT_LEGACY
    return TRUE;
#else
    return HistoricalHabitat() || AtlasLandSuitability_AllowsTile(species, tile);
#endif
}

static u16 LegacyWaterSpecies(const struct AtlasCell *cell, u8 basinHeight, u32 hash, u8 rarity, unsigned layer)
{
    const u16 *starts = sWaterPoolStarts[AtlasWaterSuitability_LegacyPool(cell, basinHeight, layer)];
    u16 begin = starts[rarity], count = starts[rarity + 1] - begin;
    if (!count)
        return SPECIES_NONE;
    if (count == 1)
        return sWaterPools[begin];
    return sWaterPools[begin + Mix(hash ^ 0x6A09E667u) % count];
}

#ifndef ATLAS_HABITAT_LEGACY
// Select uniformly over the eligible members of a single rarity span.
// No cross-rarity promotion or unsuitable fallbacks. A region with no
// compatible species in this tier simply has no birth for that draw.
// Two bounded passes over a small ROM span; no heap and no full Dex scan.
static u16 EcologicalPick(const u16 *pool, unsigned baseCount,
                          const u16 *extra, unsigned extraCount,
                          const struct AtlasRangeContext *range,
                          const struct AtlasCell *land, u32 pick)
{
    unsigned eligible = 0, count = baseCount + extraCount;
    // Use a bit mask for the current small pools; preserve correctness if a
    // future roster expands a span past 32 by using an explicit second pass.
    u32 mask = 0;
    for (unsigned i = 0; i < count; i++)
    {
        u16 member = i < baseCount ? pool[i] : extra[i - baseCount];
        if ((!land || AtlasLandSuitability_Allows(member, land))
          && AtlasRange_Allows(range, member))
        {
            eligible++;
            if (i < 32) mask |= 1u << i;
        }
    }
    if (!eligible)
        return SPECIES_NONE;
    unsigned rank = pick % eligible;
    for (unsigned i = 0; i < count; i++)
    {
        u16 member = i < baseCount ? pool[i] : extra[i - baseCount];
        bool8 allowed = i < 32 ? !!(mask & (1u << i))
             : ((!land || AtlasLandSuitability_Allows(member, land))
                  && AtlasRange_Allows(range, member));
        if (allowed && rank-- == 0)
            return member;
    }
    return SPECIES_NONE;
}

// Primary and old supplemental membership order remains unchanged.
// Additional reviewed memberships are appended only to their inherited
// rarity tier. The generator caps combined spans at 32 members.
static u16 LandMember(const u16 *base,unsigned baseCount,const u16 *extra,
                      unsigned extraCount,const u16 *calibrated,unsigned index)
{
    if(index<baseCount)return base[index];
    index-=baseCount;
    if(index<extraCount)return extra[index];
    return calibrated[index-extraCount];
}

static u16 WeightedLandPick(enum LandPool habitat,const u16 *base,unsigned baseCount,
                            const u16 *extra,unsigned extraCount,const u16 *calibrated,
                            unsigned calibratedCount,const struct AtlasRangeContext *range,
                            const struct AtlasCell *cell,u32 pick)
{
    unsigned count=baseCount+extraCount+calibratedCount;
    if(count>ATLAS_HABITAT_MAX_MEMBERS)return SPECIES_NONE;
    u32 eligible=0,one=0,four=0;
    for(unsigned i=0;i<count;i++)
    {
        u16 species=LandMember(base,baseCount,extra,extraCount,calibrated,i);
        unsigned weight=AtlasHabitatCalibration_LandWeight(habitat,species);
        if(!weight || !AtlasLandSuitability_Allows(species,cell)
           || !AtlasRange_Allows(range,species))continue;
        u32 bit=1u<<i;
        eligible|=bit;
        if(weight==1)one|=bit;
        else if(weight==4)four|=bit;
    }
    unsigned index=AtlasHabitatWeight_Choose(eligible,one,four,pick);
    return index<count ? LandMember(base,baseCount,extra,extraCount,calibrated,index) : SPECIES_NONE;
}

static u16 EcologicalLandSpecies(s32 x, s32 y, u32 seed, const struct AtlasCell *cell,
                                 u32 hash, u8 rarity, const struct AtlasRangeContext *range)
{
    u32 draw = Mix(hash ^ 0xDE97B31Du);
    enum LandPool habitat = LandPoolFor(cell, draw);
    const u16 *starts = sLandPoolStarts[habitat];
    unsigned begin = starts[rarity], count = starts[rarity + 1] - begin;
    u32 pick = draw >> 4;
    if (rarity < ATLAS_POKEMON_RARE && (draw & 12))
    {
        // Retain the local dominant-species behavior, but choose only
        // from species that actually inhabit this broader family range.
        x = CanonicalX(x);
        pick = Mix(seed ^ ((u32)x >> 16) * 0x9E3779B1u
                   ^ ((u32)(y + ATLAS_WORLD_HALF_HEIGHT) >> 16) * 0x85EBCA77u
                   ^ (u32)habitat * 0xC2B2AE35u ^ rarity);
    }
    unsigned extraCount,calibratedCount;
    const u16 *extra = AtlasHabitatSupplement_LandSpan(habitat, rarity, &extraCount);
    const u16 *calibrated = AtlasHabitatCalibration_LandSpan(habitat, rarity, &calibratedCount);
    return WeightedLandPick(habitat,sLandPools+begin,count,extra,extraCount,
                            calibrated,calibratedCount,range,cell,pick);
}

/* Five reviewed members of the existing roster, retaining their original
 * rarity tiers and family arcs. This small ROM-only overlay is independent
 * of the local biome's primary pool. It does not remove coarse desert/upland
 * membership, including in worlds predating volcanic terrain. Numel and
 * Torkoal favor the cone; Camerupt and Golem gain the actual crater; a small
 * authored preference places Turtonator on both. There is no lava model. */
static const struct
{
    u16 species;
    u8 rarity, slope, crater;
} sVolcanicSpecialists[] =
{
    {SPECIES_NUMEL,      ATLAS_POKEMON_UNCOMMON,  4, 2},
    {SPECIES_TORKOAL,    ATLAS_POKEMON_UNCOMMON,  2, 1},
    {SPECIES_CAMERUPT,   ATLAS_POKEMON_RARE,      0, 4},
    {SPECIES_GOLEM,      ATLAS_POKEMON_RARE,      0, 2},
    {SPECIES_TURTONATOR, ATLAS_POKEMON_VERY_RARE, 1, 1},
};

static u16 VolcanicSpecies(enum AtlasPokemonMicrohabitat zone, const struct AtlasCell *cell,
                           unsigned layer, u32 hash, u8 rarity, const struct AtlasRangeContext *range)
{
    // Keep ordinary residents: a quarter of slope draws and three quarters
    // of crater draws are eligible for this same-rarity local preference.
    // Independent coordinate salts preserve the candidate and rarity rolls.
    unsigned gate = zone == ATLAS_MICROHABITAT_VOLCANIC_CRATER ? 3
                  : zone == ATLAS_MICROHABITAT_VOLCANIC_SLOPE ? 1 : 0;
    if (!gate || rarity == ATLAS_POKEMON_COMMON || !AtlasPokemon_MicrohabitatCell(cell, layer)
        || (Mix(hash ^ 0xB7493A21u) & 3u) >= gate)
        return SPECIES_NONE;

    enum { SPECIALIST_COUNT = sizeof(sVolcanicSpecialists) / sizeof(sVolcanicSpecialists[0]) };
    _Static_assert(SPECIALIST_COUNT <= 32, "Bounded volcanic specialist eligibility mask");
    unsigned total = 0;
    u32 eligible = 0;
    for (unsigned i = 0; i < SPECIALIST_COUNT; i++)
    {
        unsigned weight = zone == ATLAS_MICROHABITAT_VOLCANIC_CRATER
            ? sVolcanicSpecialists[i].crater : sVolcanicSpecialists[i].slope;
        u16 species = sVolcanicSpecialists[i].species;
        if (!weight || sVolcanicSpecialists[i].rarity != rarity
            || !AtlasLandSuitability_Allows(species, cell) || !AtlasRange_Allows(range, species))
            continue;
        eligible |= 1u << i;
        total += weight;
    }
    if (!total)
        return SPECIES_NONE;
    unsigned rank = Mix(hash ^ 0x39B4D168u) % total;
    for (unsigned i = 0; i < SPECIALIST_COUNT; i++)
    {
        if (!(eligible & (1u << i))) continue;
        unsigned weight = zone == ATLAS_MICROHABITAT_VOLCANIC_CRATER
            ? sVolcanicSpecialists[i].crater : sVolcanicSpecialists[i].slope;
        if (rank < weight)
            return sVolcanicSpecialists[i].species;
        rank -= weight;
    }
    return SPECIES_NONE;
}

static u16 EcologicalWaterSpecies(const struct AtlasCell *cell, u8 basinHeight,
                                  u32 hash, u8 rarity, unsigned layer,
                                  const struct AtlasRangeContext *range)
{
    unsigned habitat = AtlasWaterSuitability_Pool(cell, basinHeight, layer);
    const u16 *starts = sWaterPoolStarts[habitat];
    unsigned begin = starts[rarity], count = starts[rarity + 1] - begin, extraCount;
    const u16 *extra = AtlasHabitatSupplement_WaterSpan(habitat, rarity, &extraCount);
    return EcologicalPick(sWaterPools + begin, count, extra, extraCount, range, NULL, Mix(hash ^ 0x6A09E667u));
}
#endif

#ifndef ATLAS_HABITAT_LEGACY
/* Existing reviewed wetland common residents are already appropriate on
 * a bank. Reuse the authoritative primary, supplemental and calibration
 * spans instead of inventing a fragile list of protected species. */
static bool8 WetlandCommonMember(u16 species)
{
    const u16 *starts=sLandPoolStarts[POOL_WETLAND];
    unsigned count=starts[1]-starts[0],extraCount,calibrationCount;
    const u16 *extra=AtlasHabitatSupplement_LandSpan(POOL_WETLAND,ATLAS_POKEMON_COMMON,&extraCount);
    const u16 *calibration=AtlasHabitatCalibration_LandSpan(POOL_WETLAND,ATLAS_POKEMON_COMMON,&calibrationCount);
    for (unsigned i=0;i<count+extraCount+calibrationCount;i++)
        if (LandMember(sLandPools+starts[0],count,extra,extraCount,calibration,i)==species)
            return TRUE;
    return FALSE;
}

static u16 FreshwaterAffinity(s32 x,s32 y,u32 seed,const struct AtlasCell *cell,unsigned layer)
{
    if (!AtlasPokemon_MicrohabitatCell(cell,layer) || cell->elevation>195
     || cell->landform==ATLAS_COAST || cell->landform==ATLAS_ROCK_COAST
     || HistoricalHabitat() || y < -ATLAS_WORLD_HALF_HEIGHT || y >= ATLAS_WORLD_HALF_HEIGHT)
        return SPECIES_NONE;

    u32 hash=LayerHash(x,y,seed,layer);
    if (Mix(hash ^ 0xA341316Cu)%1000 >= ATLAS_POKEMON_SPAWN_PER_MILLE
     || Mix(hash ^ 0xC8013EA4u)%1000 >= 700
     || (Mix(hash ^ 0xC20E7B15u)&3)!=3)
        return SPECIES_NONE;

    // Slowpoke already occurs in the common coastal pool. Add only its
    // independently evidenced warm noncoastal dry-bank niche. Preserve
    // family geography, three quarters of suitable ordinary terrestrial
    // draws and every existing reviewed wetland resident.
    struct AtlasRangeContext range;
    if (!AtlasRange_Init(&range,x,y,seed)) return SPECIES_NONE;
    return AtlasRange_Allows(&range,SPECIES_SLOWPOKE)?SPECIES_SLOWPOKE:SPECIES_NONE;
}
#endif

u16 AtlasPokemon_FreshwaterAffinity(s32 x,s32 y,u32 seed,
                                    const struct AtlasCell *cell,unsigned layer)
{
#ifndef ATLAS_HABITAT_LEGACY
    if (gAtlasPlanReady && seed==gAtlasWorldSeed && AtlasWorld_Generation()>=54)
    {
        u16 preferred=FreshwaterAffinity(x,y,seed,cell,layer);
        struct AtlasRangeContext range;
        if (preferred && AtlasRange_Init(&range,x,y,seed))
        {
            u16 ordinary=EcologicalLandSpecies(x,y,seed,cell,LayerHash(x,y,seed,layer),ATLAS_POKEMON_COMMON,&range);
            if (ordinary!=SPECIES_NONE && !WetlandCommonMember(ordinary))
                return preferred;
        }
    }
#endif
    return SPECIES_NONE;
}

bool8 AtlasPokemon_SelectHabitatLayer(s32 x, s32 y, u32 seed, const struct AtlasCell *cell, u8 basinHeight, unsigned layer, enum AtlasPokemonMicrohabitat microhabitat, struct AtlasPokemonSpawn *out)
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
     || cell->waterform > ATLAS_LAKE || (cell->landform > ATLAS_KNOLL
         && !(cell->waterform == ATLAS_DRY && AtlasLandform_IsOpenHydraulicShoulder(cell->landform))
         && !(microhabitat == ATLAS_MICROHABITAT_RECEIVING_WATER && !HistoricalHabitat()
              && AtlasPokemon_ReceivingWaterCell(cell, layer)))
     || (layer == ATLAS_LAYER_UNDERWATER && cell->waterform == ATLAS_DRY))
        return FALSE;

    hash = LayerHash(x, y, seed, layer);
    if (Mix(hash ^ 0xA341316Cu) % 1000 >= ATLAS_POKEMON_SPAWN_PER_MILLE)
        return FALSE;
    roll = Mix(hash ^ 0xC8013EA4u) % 1000;
    rarity = roll < 700 ? ATLAS_POKEMON_COMMON
           : roll < 920 ? ATLAS_POKEMON_UNCOMMON
           : roll < 990 ? ATLAS_POKEMON_RARE : ATLAS_POKEMON_VERY_RARE;

    if (HistoricalHabitat())
    {
        if (cell->waterform == ATLAS_DRY)
            species = LegacyRegionalSpecies(x, y, seed, cell, hash, rarity);
        else
        {
            species = LegacyWaterSpecies(cell, basinHeight, hash, rarity, layer);
            if (species == SPECIES_NONE) return FALSE;
        }
    }
#ifndef ATLAS_HABITAT_LEGACY
    else
    {
        struct AtlasRangeContext range;
        if (!AtlasRange_Init(&range, x, y, seed)) return FALSE;
        if (cell->waterform == ATLAS_DRY)
        {
            if (microhabitat==ATLAS_MICROHABITAT_FRESHWATER_BANK)
            {
                // A specialist is a secondary affinity, never a way to
                // fill an originally empty regional/rarity draw. This
                // preserves realized encounter density across all seeds.
                species = EcologicalLandSpecies(x, y, seed, cell, hash, rarity, &range);
                if (species != SPECIES_NONE && !WetlandCommonMember(species))
                {
                    u16 preferred=FreshwaterAffinity(x,y,seed,cell,layer);
                    if (preferred!=SPECIES_NONE) species=preferred;
                }
            }
            else
            {
                species = VolcanicSpecies(microhabitat, cell, layer, hash, rarity, &range);
                if (species == SPECIES_NONE)
                    species = EcologicalLandSpecies(x, y, seed, cell, hash, rarity, &range);
            }
        }
        else
            species = EcologicalWaterSpecies(cell, basinHeight, hash, rarity, layer, &range);
        if (species == SPECIES_NONE) return FALSE;
    }
#endif
    out->species = species;
    out->graphicsId = OBJ_EVENT_MON | species;
    out->rarity = rarity;
    return TRUE;
}

bool8 AtlasPokemon_SelectBasinLayer(s32 x, s32 y, u32 seed, const struct AtlasCell *cell, u8 basinHeight, unsigned layer, struct AtlasPokemonSpawn *out)
{
    return AtlasPokemon_SelectHabitatLayer(x,y,seed,cell,basinHeight,layer,ATLAS_MICROHABITAT_NONE,out);
}

bool8 AtlasPokemon_SelectBasin(s32 x, s32 y, u32 seed, const struct AtlasCell *cell, u8 basinHeight, struct AtlasPokemonSpawn *out)
{
    return AtlasPokemon_SelectBasinLayer(x,y,seed,cell,basinHeight,ATLAS_LAYER_SURFACE,out);
}

bool8 AtlasPokemon_Select(s32 x, s32 y, u32 seed, const struct AtlasCell *cell, struct AtlasPokemonSpawn *out)
{
    return AtlasPokemon_SelectBasin(x, y, seed, cell, ATLAS_PLAN_SEA, out);
}

/* Read-only modal guide, same authored spans and nonzero weight. No live
 * coordinate queries, selector mutation or guarantee. A narrow suitability
 * rule is returned separately, never invented from a regional roster. */
AtlasNoteHabitatProfile AtlasPokemon_NoteHabitats(u16 species,u16 generation)
{
    AtlasNoteHabitatProfile p={0};
    if (species==SPECIES_NONE || species>=NUM_SPECIES
        || generation<ATLAS_GENERATION_LEGACY || generation>ATLAS_GENERATION_VERSION)
        return p;
    p.historical=HistoricalHabitat();
    _Static_assert((int)POOL_GRASSLAND==(int)ATLAS_NOTE_GRASSLAND
        && (int)POOL_UPLAND==(int)ATLAS_NOTE_UPLAND
        && ATLAS_NOTE_RIVER-ATLAS_NOTE_SHORE_WATER==ATLAS_RIVER-ATLAS_SEA
        && ATLAS_NOTE_COLD_WATER-ATLAS_NOTE_SHORE_WATER==ATLAS_COLD_SEA-ATLAS_SEA,
        "Notes pool ordinal mapping");
    for (unsigned pool=0;pool<sizeof(sLandPoolStarts)/sizeof(sLandPoolStarts[0]);pool++)
    {
#ifndef ATLAS_HABITAT_LEGACY
        if (!p.historical && !AtlasHabitatCalibration_LandWeight(pool,species))
            continue;
#endif
        const u16 *starts=sLandPoolStarts[pool];
        for (unsigned tier=0;tier<4;tier++)
        {
            for (unsigned i=starts[tier];i<starts[tier+1];i++)
                if (sLandPools[i]==species) p.habitats|=1u<<pool;
#ifndef ATLAS_HABITAT_LEGACY
            if (!p.historical)
            {
                unsigned n;
                const u16 *span=AtlasHabitatSupplement_LandSpan(pool,tier,&n);
                for (unsigned i=0;i<n;i++)
                    if (span[i]==species) p.habitats|=1u<<pool;
                span=AtlasHabitatCalibration_LandSpan(pool,tier,&n);
                for (unsigned i=0;i<n;i++)
                    if (span[i]==species) p.habitats|=1u<<pool;
            }
#endif
        }
    }
    for (unsigned pool=ATLAS_SEA;pool<sizeof(sWaterPoolStarts)/sizeof(sWaterPoolStarts[0]);pool++)
    {
        const u16 *starts=sWaterPoolStarts[pool];
        unsigned bit=ATLAS_NOTE_SHORE_WATER+pool-ATLAS_SEA;
        for (unsigned tier=0;tier<4;tier++)
        {
            for (unsigned i=starts[tier];i<starts[tier+1];i++)
                if (sWaterPools[i]==species) p.habitats|=1u<<bit;
#ifndef ATLAS_HABITAT_LEGACY
            if (!p.historical)
            {
                unsigned n;
                const u16 *span=AtlasHabitatSupplement_WaterSpan(pool,tier,&n);
                for (unsigned i=0;i<n;i++)
                    if (span[i]==species) p.habitats|=1u<<bit;
            }
#endif
        }
    }
#ifndef ATLAS_HABITAT_LEGACY
    if (!p.historical && (p.habitats&ATLAS_NOTE_LAND_MASK))
    {
        p.terrainRule=AtlasLandSuitability_Rule(species);
        if (generation>=54 && species==SPECIES_SLOWPOKE)
            p.habitats|=ATLAS_NOTE_BIT(ATLAS_NOTE_BANK);
        if (generation>=13)
            for (unsigned i=0;i<sizeof(sVolcanicSpecialists)/sizeof(sVolcanicSpecialists[0]);i++)
                if (sVolcanicSpecialists[i].species==species
                    && (sVolcanicSpecialists[i].slope || sVolcanicSpecialists[i].crater))
                    p.habitats|=ATLAS_NOTE_BIT(ATLAS_NOTE_VOLCANIC);
    }
#endif
    return p;
}
