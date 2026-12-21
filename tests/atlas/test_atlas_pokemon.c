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
    const u16 *pool = sLandPools[habitat];
    assert(spawn.graphicsId == (OBJ_EVENT_MON | spawn.species) && spawn.species);
    switch (spawn.rarity)
    {
    case ATLAS_POKEMON_COMMON:
        return spawn.species == pool[0] || spawn.species == pool[1] || spawn.species == pool[2];
    case ATLAS_POKEMON_UNCOMMON:
        return spawn.species == pool[3] || spawn.species == pool[4];
    case ATLAS_POKEMON_RARE:
        return spawn.species == pool[5];
    default:
        return spawn.rarity == ATLAS_POKEMON_VERY_RARE && spawn.species == pool[6];
    }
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
    unsigned winners = 0;
    for (unsigned region = 0; region < 16; region++)
    {
        unsigned counts[3] = {0};
        for (unsigned i = 0; i < 65536; i++)
        {
            struct AtlasPokemonSpawn spawn;
            if (!AtlasPokemon_Select(region * 65536 + i, 0, 123, &forest, &spawn)
                || spawn.rarity != ATLAS_POKEMON_COMMON) continue;
            if (spawn.species == SPECIES_CATERPIE) counts[0]++;
            else if (spawn.species == SPECIES_WEEDLE) counts[1]++;
            else if (spawn.species == SPECIES_WURMPLE) counts[2]++;
            else assert(0);
        }
        unsigned total = counts[0] + counts[1] + counts[2];
        unsigned dominant = 0;
        for (unsigned j = 0; j < 3; j++)
        {
            assert(counts[j] > 0);
            if (counts[j] * 4 > total * 3) dominant |= 1u << j;
        }
        assert(dominant);
        winners |= dominant;
    }
    assert(winners == 7);
}

static void CheckWater(void)
{
    static const u16 pools[][4] = {
        [ATLAS_SEA]={SPECIES_TENTACOOL,SPECIES_FINNEON,SPECIES_HORSEA,SPECIES_LAPRAS},
        [ATLAS_RIVER]={SPECIES_MAGIKARP,SPECIES_GOLDEEN,SPECIES_BARBOACH,SPECIES_FEEBAS},
        [ATLAS_LAKE]={SPECIES_POLIWAG,SPECIES_MARILL,SPECIES_LOTAD,SPECIES_DRATINI},
        [4]={SPECIES_REMORAID,SPECIES_WAILMER,SPECIES_MANTINE,SPECIES_SHARPEDO},
        [5]={SPECIES_CHINCHOU,SPECIES_CLAMPERL,SPECIES_LANTURN,SPECIES_RELICANTH},
        [6]={SPECIES_SPHEAL,SPECIES_SEEL,SPECIES_DEWGONG,SPECIES_CLOYSTER}
    };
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
        for (int x=-100000;x<100000;x++)
        {
            struct AtlasPokemonSpawn a,b;
            if (!AtlasPokemon_SelectBasin(x,0,123,&cell,cases[i].elevation,&a)) continue;
            assert(a.rarity<4 && a.species==pools[cases[i].pool][a.rarity] && AtlasAquatic_Species(a.species));
            assert(a.graphicsId==(OBJ_EVENT_MON | a.species));
            assert(AtlasPokemon_SelectBasin(x+ATLAS_WORLD_WIDTH,0,123,&cell,cases[i].elevation,&b) && b.species==a.species);
            seen|=1u<<a.rarity;
        }
        assert(seen==15);
    }
    assert(!AtlasAquatic_Species(SPECIES_WOOPER));
}

int main(void)
{
    CheckWater();
    CheckRegionalDominance();
    CheckStableAndWrap();
    CheckClimateAndGraphics();
    CheckExpansionHabitats();
    puts("PASS Atlas Expansion species graphics, climate gates, rarity, seam and deterministic seeds");
    return 0;
}
