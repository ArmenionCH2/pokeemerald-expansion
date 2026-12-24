/* Frozen historical-policy assertions. Active ecological behavior is
 * qualified separately; do not change these baseline fingerprints. */
#ifndef ATLAS_HABITAT_LEGACY
#error "Historical habitat tests require ATLAS_HABITAT_LEGACY"
#endif
#include <assert.h>
#include <stdio.h>
#include "global.h"
#include "atlas_pokemon.h"
#include "atlas_aquatic.h"
#include "constants/species.h"
#include "constants/event_objects.h"
#include "../../src/data/atlas_habitats.h"

static struct AtlasCell Cell(u8 biome, u8 temperature, u8 moisture, u8 waterform, u8 landform, u8 elevation)
{
    struct AtlasCell cell = {0};
    cell.biome = biome;
    cell.temperature = temperature;
    cell.moisture = moisture;
    cell.waterform = waterform;
    cell.landform = landform;
    cell.elevation = elevation;
    return cell;
}

static void CheckStableAndWrap(void)
{
    struct AtlasCell cell = Cell(ATLAS_GRASSLAND, 140, 120, ATLAS_DRY, ATLAS_PLAIN, 130);
    struct AtlasPokemonSpawn a, b;
    s32 y, x;
    int seen = 0, different = 0;
    for (y = -40; y <= 40; y++)
    for (x = -40; x <= 40; x++)
    {
        bool8 first = AtlasPokemon_Select(x, y, 0xBEEFu, &cell, &a);
        bool8 again = AtlasPokemon_Select(x + ATLAS_WORLD_WIDTH, y, 0xBEEFu, &cell, &b);
        assert(first == again);
        assert(a.species == b.species && a.graphicsId == b.graphicsId && a.rarity == b.rarity);
        assert(first == AtlasPokemon_IsCandidate(x, y, 0xBEEFu));
        if (first)
        {
            seen++;
            assert(a.graphicsId == (OBJ_EVENT_MON | a.species) && a.graphicsId > 255);
            assert(a.species != SPECIES_NONE && a.graphicsId != 0);
            assert(a.rarity < 4);
        }
        if (AtlasPokemon_IsCandidate(x, y, 0xBEEFu) != AtlasPokemon_IsCandidate(x, y, 0xFACEu))
            different++;
    }
    assert(seen > 35 && seen < 115);
    assert(different > 50);
    assert(!AtlasPokemon_Select(0, 0, 1, NULL, &a));
    assert(!AtlasPokemon_Select(0, 0, 1, &cell, NULL));
    assert(a.species == SPECIES_NONE);
}

static bool8 Matches(enum LandPool habitat, struct AtlasPokemonSpawn spawn)
{
    assert(spawn.graphicsId == (OBJ_EVENT_MON | spawn.species) && spawn.species);
    assert(spawn.rarity < 4);
    const u16 *starts = sLandPoolStarts[habitat];
    for (u16 at=starts[spawn.rarity];at<starts[spawn.rarity+1];at++)
        if (sLandPools[at]==spawn.species) return TRUE;
    return FALSE;
}

static void CheckClimateAndGraphics(void)
{
    const struct AtlasCell grass = Cell(ATLAS_GRASSLAND, 140, 120, ATLAS_DRY, ATLAS_PLAIN, 130);
    const struct AtlasCell dry = Cell(ATLAS_DESERT, 200, 28, ATLAS_DRY, ATLAS_PLAIN, 130);
    const struct AtlasCell cold = Cell(ATLAS_TUNDRA, 40, 180, ATLAS_DRY, ATLAS_PLAIN, 130);
    const struct AtlasCell water = Cell(ATLAS_WETLAND, 150, 230, ATLAS_RIVER, ATLAS_PLAIN, 125);
    const struct AtlasCell coast = Cell(ATLAS_GRASSLAND, 180, 130, ATLAS_DRY, ATLAS_COAST, 125);
    const struct AtlasCell wet = Cell(ATLAS_WETLAND, 170, 210, ATLAS_DRY, ATLAS_PLAIN, 130);
    const struct AtlasCell high = Cell(ATLAS_GRASSLAND, 140, 120, ATLAS_DRY, ATLAS_MOUNTAIN, 210);
    struct AtlasPokemonSpawn result;
    u32 common = 0, uncommon = 0, rare = 0, veryRare = 0, coastCount = 0, wetCount = 0;
    s32 x;
    for (x = 0; x < 200000; x++)
    {
        s32 px = x % 1000, py = x / 1000;
        assert(AtlasPokemon_Select(px, py, 123, &dry, &result) == AtlasPokemon_IsCandidate(px, py, 123));
        assert(AtlasPokemon_Select(px, py, 123, &cold, &result) == AtlasPokemon_IsCandidate(px, py, 123));
        assert(AtlasPokemon_Select(px, py, 123, &water, &result) == AtlasPokemon_IsCandidate(px, py, 123));
        if (result.species) assert(AtlasAquatic_Species(result.species));
        assert(AtlasPokemon_Select(px, py, 123, &high, &result) == AtlasPokemon_IsCandidate(px, py, 123));
        if (AtlasPokemon_Select(px, py, 123, &grass, &result))
        {
            assert(Matches(POOL_GRASSLAND, result));
            if (result.rarity == ATLAS_POKEMON_COMMON) common++;
            else if (result.rarity == ATLAS_POKEMON_UNCOMMON) uncommon++;
            else if (result.rarity == ATLAS_POKEMON_RARE) rare++;
            else veryRare++;
        }
        if (AtlasPokemon_Select(px, py, 123, &coast, &result))
        {
            if (Matches(POOL_COAST, result)) coastCount++;
            else assert(Matches(POOL_GRASSLAND, result));
        }
        if (AtlasPokemon_Select(px, py, 123, &wet, &result))
        {
            wetCount++;
            assert(Matches(POOL_WETLAND, result));
        }
    }
    assert(common > 1250 && common < 1550);
    assert(uncommon > 390 && uncommon < 520);
    assert(rare > 90 && rare < 185);
    assert(veryRare > 7 && veryRare < 45);
    assert(coastCount > 1300 && coastCount < 1650 && wetCount > 1700);
    printf("PASS climate roster: grass=%u/%u/%u/%u coast=%u wetland=%u\n",
           common, uncommon, rare, veryRare, coastCount, wetCount);
}

static void CheckExpansionHabitats(void)
{
    static const enum LandPool rosters[] = {
        POOL_DESERT, POOL_TUNDRA, POOL_UPLAND, POOL_JUNGLE, POOL_FOREST, POOL_TAIGA, POOL_SAVANNA
    };
    const struct AtlasCell habitats[] = {
        Cell(ATLAS_DESERT, 200, 28, ATLAS_DRY, ATLAS_PLAIN, 130),
        Cell(ATLAS_TUNDRA, 40, 100, ATLAS_DRY, ATLAS_MOUNTAIN, 210),
        Cell(ATLAS_GRASSLAND, 100, 100, ATLAS_DRY, ATLAS_MOUNTAIN, 210),
        Cell(ATLAS_JUNGLE, 200, 190, ATLAS_DRY, ATLAS_PLAIN, 140),
        Cell(ATLAS_FOREST, 160, 190, ATLAS_DRY, ATLAS_PLAIN, 140),
        Cell(ATLAS_TAIGA, 60, 110, ATLAS_DRY, ATLAS_PLAIN, 140),
        Cell(ATLAS_SAVANNA, 180, 110, ATLAS_DRY, ATLAS_PLAIN, 140)
    };
    unsigned h, x;
    for (h = 0; h < sizeof(rosters)/sizeof(rosters[0]); h++)
    {
        unsigned seen = 0;
        for (x = 0; x < 200000; x++)
        {
            struct AtlasPokemonSpawn spawn, wrapped;
            if (!AtlasPokemon_Select(x, 0, 123, &habitats[h], &spawn)) continue;
            if (rosters[h] == POOL_UPLAND && Matches(POOL_GRASSLAND, spawn)) continue;
            assert(Matches(rosters[h], spawn));
            assert(spawn.graphicsId == (OBJ_EVENT_MON | spawn.species));
            assert(spawn.graphicsId > 255);
            assert(AtlasPokemon_Select(x + ATLAS_WORLD_WIDTH, 0, 123, &habitats[h], &wrapped));
            assert(wrapped.species == spawn.species && wrapped.graphicsId == spawn.graphicsId);
            seen |= 1u << spawn.rarity;
        }
        assert(seen == 15); /* Every rarity is reachable in each habitat. */
    }
    puts("PASS land habitats, cold precedence, full-width graphics and seam replay");
}
static void CheckRegionalDominance(void)
{
    struct AtlasCell forest = Cell(ATLAS_FOREST, 160, 150, ATLAS_DRY, ATLAS_PLAIN, 140);
    const u16 *species=&sLandPools[sLandPoolStarts[POOL_FOREST][0]];
    unsigned n=sLandPoolStarts[POOL_FOREST][1]-sLandPoolStarts[POOL_FOREST][0];
    bool8 winners[n];memset(winners,0,sizeof(winners));
    unsigned dominantSelections = 0, selections = 0;
    for (unsigned region = 0; region < 128; region++)
    {
        unsigned counts[n];memset(counts,0,sizeof(counts));
        unsigned total=0,dominant=0;
        for (unsigned i = 0; i < 65536; i++)
        {
            struct AtlasPokemonSpawn spawn;
            if (!AtlasPokemon_Select(region * 65536 + i, 0, 123, &forest, &spawn)
                || spawn.rarity != ATLAS_POKEMON_COMMON) continue;
            unsigned j=0;
            while(j<n && species[j]!=spawn.species)j++;
            assert(j<n);counts[j]++;total++;
        }
        for (unsigned j=0;j<n;j++)
        {
            /* At larger roster sizes, a non-dominant member may not appear
             * in a single finite region sample. Require winners across regions. */
            if(counts[j]*10>total*6)
            {
                dominant++;winners[j]=TRUE;
                dominantSelections += counts[j];
            }
        }
        assert(dominant==1);
        selections += total;
    }
    /* Each region has one clear local favourite; across independently
     * hashed regions the dominant share should approach 75% + 25% / n. */
    unsigned expectedPermille = 750 + 250 / n;
    assert(dominantSelections * 1000 > selections * (expectedPermille - 20));
    assert(dominantSelections * 1000 < selections * (expectedPermille + 20));
    for(unsigned j=0;j<n;j++)assert(winners[j]);
}

static void CheckWater(void)
{
    enum { ATLAS_OFFSHORE_SEA = ATLAS_LAKE + 1, ATLAS_DEEP_SEA, ATLAS_COLD_LAKE };
#include "../../src/data/atlas_water_habitats.h"
    bool8 covered[(sizeof(sWaterPools)/sizeof(*sWaterPools))] = {0};
    // Both sides of each basin and temperature boundary.
    static const struct { unsigned form, elevation, temperature, pool; } cases[] = {
        {ATLAS_SEA,112,140,1}, {ATLAS_SEA,111,140,4},
        {ATLAS_SEA,90,140,4}, {ATLAS_SEA,89,140,5},
        {ATLAS_RIVER,80,75,2}, {ATLAS_LAKE,140,135,3}, {ATLAS_LAKE,140,134,6}
    };
    for (unsigned i=0;i<sizeof(cases)/sizeof(cases[0]);i++)
    {
        unsigned w=cases[i].form;
        struct AtlasCell cell=Cell(w==ATLAS_SEA ? ATLAS_OCEAN : ATLAS_WETLAND,cases[i].temperature,255,w,ATLAS_PLAIN,cases[i].elevation);
        unsigned seen=0;
        for (unsigned layer = ATLAS_LAYER_SURFACE; layer <= ATLAS_LAYER_UNDERWATER; layer++)
        for (int x=-100000;x<100000;x++)
        {
            struct AtlasPokemonSpawn a,b;
            if (!AtlasPokemon_SelectBasinLayer(x,0,123,&cell,cases[i].elevation,layer,&a)) continue;
            assert(a.rarity<4 && AtlasAquatic_Species(a.species));
            unsigned begin = sWaterPoolStarts[cases[i].pool][a.rarity];
            unsigned end = sWaterPoolStarts[cases[i].pool][a.rarity+1];
            unsigned j = begin;
            while (j < end && sWaterPools[j] != a.species) j++;
            assert(j < end);
            covered[j] = TRUE;
            assert(a.graphicsId==(OBJ_EVENT_MON | a.species));
            assert(AtlasPokemon_SelectBasinLayer(x+ATLAS_WORLD_WIDTH,0,123,&cell,cases[i].elevation,layer,&b) && b.species==a.species && b.rarity==a.rarity);
            seen|=1u<<a.rarity;
        }
        assert(seen==15);
    }
    for (unsigned j = 0; j < (sizeof(sWaterPools)/sizeof(*sWaterPools)); j++) assert(covered[j]);
    assert((sizeof(sWaterPools)/sizeof(*sWaterPools))==48);
    assert(!AtlasAquatic_Species(SPECIES_WOOPER));
    puts("PASS aquatic habitat boundaries, both population layers and every expanded water species");
}

static u32 LayerLegacyMix(u32 v)
{
    v^=v>>16;v*=0x7FEB352Du;v^=v>>15;v*=0x846CA68Bu;return v^(v>>16);
}
static void CheckLayerSelection(void)
{
    const struct AtlasCell dry=Cell(ATLAS_FOREST,140,160,ATLAS_DRY,ATLAS_PLAIN,130);
    unsigned differences=0,seen=0;
    for (unsigned water=ATLAS_SEA;water<=ATLAS_LAKE;water++)
    {
        struct AtlasCell cell=Cell(water==ATLAS_SEA?ATLAS_OCEAN:ATLAS_WETLAND,150,255,water,ATLAS_PLAIN,120);
        for (int x=-8192;x<8192;x++)
        {
            struct AtlasPokemonSpawn a,b,c,d;
            s32 nx=(x<0 ? x+ATLAS_WORLD_WIDTH : x);
            u32 hash=LayerLegacyMix(123u ^ (u32)nx*0x9E3779B1u);
            bool8 legacy=LayerLegacyMix(hash^0xA341316Cu)%1000<10;
            assert(AtlasPokemon_IsCandidateLayer(x,0,123,ATLAS_LAYER_SURFACE)==legacy);
            assert(AtlasPokemon_SelectBasin(x,0,123,&cell,80,&a)==legacy);
            assert(AtlasPokemon_SelectBasinLayer(x,0,123,&cell,80,ATLAS_LAYER_SURFACE,&b)==legacy);
            assert(a.species==b.species && a.graphicsId==b.graphicsId && a.rarity==b.rarity);
            bool8 under=AtlasPokemon_SelectBasinLayer(x,0,123,&cell,80,ATLAS_LAYER_UNDERWATER,&c);
            assert(under==AtlasPokemon_IsCandidateLayer(x,0,123,ATLAS_LAYER_UNDERWATER));
            assert(AtlasPokemon_SelectBasinLayer(x+ATLAS_WORLD_WIDTH,0,123,&cell,80,ATLAS_LAYER_UNDERWATER,&d)==under);
            assert(c.species==d.species && c.graphicsId==d.graphicsId && c.rarity==d.rarity);
            if(under){seen++;assert(AtlasAquatic_Species(c.species));assert(c.graphicsId==(OBJ_EVENT_MON|c.species));}
            differences+=legacy!=under;
            assert(!AtlasPokemon_SelectBasinLayer(x,0,123,&dry,80,ATLAS_LAYER_UNDERWATER,&d));
            assert(!d.species && !d.graphicsId);
        }
    }
    struct AtlasPokemonSpawn invalid={.species=25,.graphicsId=25,.rarity=3};
    assert(!AtlasPokemon_IsCandidateLayer(0,0,123,2));
    assert(!AtlasPokemon_SelectBasinLayer(0,0,123,&dry,80,2,&invalid));
    assert(!invalid.species && !invalid.graphicsId && invalid.rarity==ATLAS_POKEMON_COMMON);
    assert(!AtlasPokemon_IsCandidateLayer(0,ATLAS_WORLD_HALF_HEIGHT,123,ATLAS_LAYER_UNDERWATER));
    assert(!AtlasPokemon_IsCandidateLayer(0,-ATLAS_WORLD_HALF_HEIGHT-1,123,ATLAS_LAYER_UNDERWATER));
    assert(seen>100 && differences>200);
    puts("PASS legacy surface hash, independent aquatic layer candidate/rarity, wrap and sentinels");
}

int main(void)
{
    CheckLayerSelection();
    CheckWater();
    CheckRegionalDominance();
    CheckStableAndWrap();
    CheckClimateAndGraphics();
    CheckExpansionHabitats();
    puts("PASS Atlas Expansion species graphics, climate gates, rarity, seam and deterministic seeds");
    return 0;
}
