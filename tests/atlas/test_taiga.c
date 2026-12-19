#include "global.h"
#include "atlas_world.h"
#include "atlas_plan.h"
#include "atlas_geo.h"
#include "atlas_vegetation.h"
#include "atlas_foliage.h"
#include <assert.h>
#include <stdio.h>

static u16 map[35 * 34];

static void CheckGrove(u32 seed)
{
    assert(AtlasPlan_Begin(seed));
    while (!AtlasPlan_Step(256)) {}
    AtlasGeo_Begin(ATLAS_GEO_TAIGA);
    for (unsigned n = 0; !AtlasGeo_Step(); n++) assert(n < 1000000);
    assert(gAtlasGeoStatus == 1);
    s32 x = gAtlasGeoResult.x, y = gAtlasGeoResult.y;
    s32 cx = AtlasTerrain_FloorDiv(x, 20), cy = AtlasTerrain_FloorDiv(y, 20);
    struct AtlasCell c;
    AtlasTerrain_Sample(x, y, &c);
    assert(c.biome == ATLAS_TAIGA && !c.waterform);
    assert(AtlasStream_Load(map, cx, cy));
    unsigned found = 0;
    for (int dy = -3; dy <= 3; dy++)
    {
        for (int dx = -5; dx <= 5; dx++)
        {
            u16 tile = AtlasTerrain_Tile(x + dx, y + dy);
            if (dx >= -1 && dx <= 1 && dy >= -1 && dy <= 1) assert(!(tile & 0xc00));
            if (!AtlasVegetation_IsTree(tile) || AtlasVegetation_Part(tile) != 4) continue;
            AtlasTerrain_Sample(x + dx, y + dy, &c);
            if (c.biome != ATLAS_TAIGA) continue;
            for (int j = 0; j < 9; j++)
            {
                int wx = x + dx + j % 3 - 1, wy = y + dy + j / 3 - 1;
                int mx = wx - cx * 20 + 7, my = wy - cy * 20 + 7;
                u16 id = AtlasVegetation_First(tile) + j, actual[4], expected[4];
                assert((AtlasTerrain_Tile(wx, wy) & 1023) == id);
                assert(AtlasFoliage_Pine(id, y + dy, c.elevation, expected));
                assert(!AtlasStream_Pine(map + 1, mx, my, id, actual));
                assert(AtlasStream_Pine(map, mx, my, id, actual));
                for (int q = 0; q < 4; q++) assert(actual[q] == expected[q]);
            }
            found++;
        }
    }
    assert(found);
    AtlasStream_Reset();
}

int main(void)
{
    assert(ATLAS_GEO_TAIGA == 49);
    AtlasWorld_SetGeneration(6);
    AtlasGeo_Begin(ATLAS_GEO_TAIGA);
    assert(AtlasGeo_Step() == 3);
    AtlasWorld_SetGeneration(32);
    for (int j = 0; j < 9; j++)
    {
        u16 a[4], b[4];
        int mirror = j / 3 * 3 + 2 - j % 3;
        assert(!AtlasFoliage_Pine(ATLAS_NATURE_TREE_FIRST + j, 0, 140, a));
        assert(!AtlasFoliage_Pine(ATLAS_NATURE_TREE_FIRST + j, 10000000, 140, a));
        assert(AtlasFoliage_Pine(ATLAS_NATURE_TREE_FIRST + j, 9000000, 140, a));
        assert(AtlasFoliage_Pine(ATLAS_ALT_TREE_FIRST + mirror, 9000000, 140, b));
        for (int q = 0; q < 4; q++) assert(b[q ^ 1] == (a[q] ? a[q] ^ 1024 : 0));
    }
    for (unsigned i = 0; i < 8; i++) CheckGrove(i * 4220706268u);
    puts("PASS taiga landing, complete streamed crowns and mirrored art across eight seeds");
}
