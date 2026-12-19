#include "global.h"
#include "atlas_geo.h"
#include "atlas_plan.h"
#include "atlas_tile_rules.h"
#include <assert.h>
#include <stdio.h>

static void CheckCorner(unsigned type, u16 first)
{
    assert(AtlasPlan_Begin(0));
    while (!AtlasPlan_Step(256)) {}
    unsigned status = 2;
    for (unsigned retry = 0; retry < 3 && status == 2; retry++)
    {
        AtlasGeo_Begin(type);
        for (unsigned step = 0; step < ATLAS_GEO_SEARCH_STEPS && !AtlasGeo_Step(); step++) {}
        status = gAtlasGeoStatus;
    }
    assert(status == 1);

    s32 x = gAtlasGeoResult.x, y = gAtlasGeoResult.y;
    s32 cx = AtlasTerrain_FloorDiv(x, 20), cy = AtlasTerrain_FloorDiv(y, 20);
    u16 map[1190];
    AtlasStream_Reset();
    assert(AtlasStream_Load(map, cx, cy));

    unsigned checked = 0;
    for (s32 dy = -3; dy <= 3; dy++)
    {
        for (s32 dx = -5; dx <= 5; dx++)
        {
            s32 wx = x + dx, wy = y + dy;
            u16 tile = map[(wy - cy * 20 + 7) * 35 + wx - cx * 20 + 7];
            u16 id = tile & 1023;
            if (id < first || id >= first + ATLAS_GROUND_NOTCH_COUNT)
                continue;

            u16 cells[9], floors[9], replacement;
            for (unsigned i = 0; i < 9; i++)
                cells[i] = AtlasTiles_Describe(wx + (s32)(i % 3) - 1,
                                              wy + (s32)(i / 3) - 1, &floors[i]);
            assert(tile == AtlasTerrain_Tile(wx, wy));
            assert(AtlasRules_Dry(tile, floors[4], cells, &replacement) == ATLAS_TILE_OK);
            assert(replacement == tile);

            u16 stale = (tile & ~1023) | (id == first ? first + 1 : first);
            assert(AtlasRules_Inspect(stale).behavior == AtlasRules_Inspect(tile).behavior);
            assert(AtlasRules_Dry(stale, floors[4], cells, &replacement) == ATLAS_BAD_TRANSITION);
            assert(replacement == tile);
            checked++;
        }
    }
    assert(checked > 0);
}

int main(void)
{
    assert(AtlasWorld_SetGeneration(30));
    CheckCorner(ATLAS_GEO_ROCK_CORNER, ATLAS_ROCK_NOTCH_FIRST);
    CheckCorner(ATLAS_GEO_SNOW_CORNER, ATLAS_SNOW_NOTCH_FIRST);
    puts("PASS generation 30 streamed rock and snow corners and stale orientation repairs");
}
