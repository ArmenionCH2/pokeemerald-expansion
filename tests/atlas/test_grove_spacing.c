#include "global.h"
#include "atlas_world.h"
#include "atlas_plan.h"
#include "atlas_vegetation.h"
#include <assert.h>
#include <stdio.h>

static void CheckCrown(s32 x, s32 y, const struct AtlasCell *cell, u16 first)
{
    for (s32 dy = -1; dy <= 3; dy++)
    {
        for (s32 dx = -1; dx <= 3; dx++)
        {
            u16 tile = AtlasTerrain_BaseTile(x + dx, y + dy, cell, FALSE);
            if (dx >= 0 && dx < 3 && dy >= 0 && dy < 3)
                assert(tile == (PACK_METATILE(first + dy * 3 + dx) | PACK_ELEVATION(3)));
            else
                assert(!AtlasVegetation_IsTree(tile));
        }
    }
}

static void CheckGroveSpacing(u8 biome, u16 generation)
{
    const struct AtlasCell cell = {
        .elevation = 140,
        .temperature = 180,
        .moisture = 180,
        .biome = biome,
        .waterform = ATLAS_DRY,
        .landform = ATLAS_PLAIN,
        .valley = 255,
    };
    struct AtlasCell protected = cell;
    unsigned parts = 0;
    unsigned crowns = 0;
    unsigned seamCrowns = 0;
    unsigned columnResidues = 0;
    protected.landform = ATLAS_LEVEE;

    assert(AtlasWorld_SetGeneration(generation));
    for (s32 y = -100; y < 100; y++)
    {
        s32 bandRow = (y % 5 + 5) % 5;
        for (s32 x = -30; x < 30; x++)
        {
            s32 column = (x % 5 + 5) % 5;
            u16 tile = AtlasTerrain_BaseTile(x, y, &cell, FALSE);
            assert(tile == AtlasTerrain_BaseTile(x + ATLAS_WORLD_WIDTH, y, &cell, FALSE));
            if (!AtlasVegetation_IsTree(tile))
                continue;

            assert(bandRow != 4);
            if (generation == 30)
                assert(column != 4);
            assert(!AtlasVegetation_IsTree(AtlasTerrain_BaseTile(x, y, &cell, TRUE)));
            assert(!AtlasVegetation_IsTree(AtlasTerrain_BaseTile(x, y, &protected, FALSE)));
            columnResidues |= 1u << column;

            unsigned part = AtlasVegetation_Part(tile);
            s32 crownX = x - (s32)(part % 3);
            s32 crownY = y - (s32)(part / 3);
            u16 first = AtlasVegetation_First(tile);
            if (part == 0)
            {
                CheckCrown(crownX, crownY, &cell, first);
                crowns++;
                if (crownX < 0 && crownX + 2 >= 0)
                    seamCrowns++;
            }
            u16 anchor = AtlasTerrain_BaseTile(crownX, crownY, &cell, FALSE);
            assert(anchor == (PACK_METATILE(first) | PACK_ELEVATION(3)));
            parts++;
        }
    }

    assert(parts > 0 && crowns > 0);
    if (generation == 30)
    {
        assert(columnResidues == 0x0F && seamCrowns == 0);
    }
    else
    {
        assert(columnResidues == 0x1F && seamCrowns > 0);
    }
}

int main(void)
{
    AtlasTerrain_SetSeed(0);
    CheckGroveSpacing(ATLAS_FOREST, 30);
    CheckGroveSpacing(ATLAS_JUNGLE, 30);
    CheckGroveSpacing(ATLAS_FOREST, 31);
    CheckGroveSpacing(ATLAS_JUNGLE, 31);
    puts("PASS grove spacing: crown footprints, clear lanes, seam wrap and protected ground");
    return 0;
}
