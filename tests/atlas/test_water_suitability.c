#include "global.h"
#include "atlas_water_suitability.h"
#include "constants/species.h"
#include "../../src/data/atlas_water_habitats.h"
#include <assert.h>
#include <stdio.h>

static unsigned SpeciesPool(u16 species, unsigned *rarity)
{
    unsigned matches = 0, result = ATLAS_DRY;
    for (unsigned pool = ATLAS_SEA; pool <= ATLAS_COLD_SEA; pool++)
        for (unsigned tier = 0; tier < 4; tier++)
            for (unsigned i = sWaterPoolStarts[pool][tier];
                 i < sWaterPoolStarts[pool][tier+1]; i++)
                if (sWaterPools[i] == species)
                {
                    matches++;
                    result = pool;
                    *rarity = tier;
                }
    assert(matches == 1);
    return result;
}

static void Classification(void)
{
    struct AtlasCell cell = {0};
    assert(AtlasWaterSuitability_Pool(NULL, 121, ATLAS_LAYER_SURFACE) == ATLAS_DRY);
    assert(AtlasWaterSuitability_Pool(&cell, 121, ATLAS_LAYER_COUNT) == ATLAS_DRY);
    // Exhaust all independent byte-valued climate and basin signals, both
    // layers, and every legal waterform, plus invalid input.
    for (unsigned water = 0; water <= ATLAS_LAKE+1; water++)
        for (unsigned layer = 0; layer <= ATLAS_LAYER_COUNT; layer++)
            for (unsigned temp = 0; temp < 256; temp++)
                for (unsigned basin = 0; basin < 256; basin++)
                {
                    cell.temperature = temp;
                    cell.waterform = water;
                    unsigned active = AtlasWaterSuitability_Pool(&cell,basin,layer);
                    unsigned historical = AtlasWaterSuitability_LegacyPool(&cell,basin,layer);
                    if (water > ATLAS_LAKE || layer >= ATLAS_LAYER_COUNT)
                    {
                        assert(active == ATLAS_DRY && historical == ATLAS_DRY);
                        continue;
                    }
                    unsigned expected = water, old = water;
                    // Use literal basin thresholds rather than deriving
                    // these from the selector constants.
                    if (water == ATLAS_SEA)
                    {
                        if (basin <= 89 && layer == ATLAS_LAYER_UNDERWATER)
                            expected = ATLAS_DEEP_SEA;
                        else if (temp < 135)
                            expected = ATLAS_COLD_SEA;
                        else if (basin <= 111)
                            expected = ATLAS_OFFSHORE_SEA;
                        old = basin <= 89 ? ATLAS_DEEP_SEA
                            : basin <= 111 ? ATLAS_OFFSHORE_SEA : ATLAS_SEA;
                    }
                    else if (water == ATLAS_LAKE && temp < 135)
                        old = ATLAS_COLD_LAKE;
#ifdef ATLAS_HABITAT_LEGACY
                    (void)expected;
                    assert(active == old);
#else
                    assert(active == expected);
                    if (active == ATLAS_DEEP_SEA) assert(layer == ATLAS_LAYER_UNDERWATER);
                    if (active == ATLAS_COLD_SEA) assert(water == ATLAS_SEA);
#endif
                    assert(historical == old);
                }
}

static void Membership(void)
{
    unsigned rarity;
    unsigned count = sizeof(sWaterPools)/sizeof(*sWaterPools);
    assert(count == 72);
    for (unsigned pool = ATLAS_SEA; pool <= ATLAS_COLD_SEA; pool++)
    {
        assert(sWaterPoolStarts[pool][0] == sWaterPoolStarts[pool-1][4]);
        for (unsigned tier = 0; tier < 4; tier++)
            assert(sWaterPoolStarts[pool][tier] < sWaterPoolStarts[pool][tier+1]);
    }
    assert(sWaterPoolStarts[ATLAS_COLD_SEA][4] == count);
    for (unsigned i = 0; i < count; i++)
    {
        assert(sWaterPools[i] != SPECIES_NONE);
        SpeciesPool(sWaterPools[i],&rarity);
    }
    const u16 cold[] = {
        SPECIES_SPHEAL, SPECIES_SHELLDER, SPECIES_SEEL, SPECIES_SEALEO,
        SPECIES_DEWGONG, SPECIES_CLOYSTER, SPECIES_WALREIN,
        SPECIES_TENTACRUEL, SPECIES_STARYU
    };
    const u16 deep[] = {
        SPECIES_CHINCHOU, SPECIES_FRILLISH, SPECIES_CLAMPERL, SPECIES_LUMINEON,
        SPECIES_LANTURN, SPECIES_HUNTAIL, SPECIES_RELICANTH, SPECIES_JELLICENT,
        SPECIES_KINGDRA, SPECIES_GOREBYSS
    };
    for (unsigned i=0; i<sizeof(cold)/sizeof(*cold); i++)
        assert(SpeciesPool(cold[i],&rarity) == ATLAS_COLD_SEA);
    for (unsigned i=0; i<sizeof(deep)/sizeof(*deep); i++)
        assert(SpeciesPool(deep[i],&rarity) == ATLAS_DEEP_SEA);
#ifdef ATLAS_HABITAT_LEGACY
    assert(SpeciesPool(SPECIES_FLOATZEL,&rarity) == ATLAS_COLD_LAKE);
#else
    assert(SpeciesPool(SPECIES_FLOATZEL,&rarity) == ATLAS_RIVER);
    assert(SpeciesPool(SPECIES_BUIZEL,&rarity) == ATLAS_RIVER && rarity == 0);
    assert(sWaterPoolStarts[ATLAS_RIVER][4] - sWaterPoolStarts[ATLAS_RIVER][0] >= 9);
    assert(sWaterPoolStarts[ATLAS_COLD_SEA][4] - sWaterPoolStarts[ATLAS_COLD_SEA][0] >= 7);
#endif
    assert(SpeciesPool(SPECIES_FLOATZEL,&rarity) != ATLAS_DRY && rarity == 2);
}

int main(void)
{
    Classification();
    Membership();
    puts("Water suitability: 72 unique species, all salinity/depth/climate boundaries and legacy classifier");
}
