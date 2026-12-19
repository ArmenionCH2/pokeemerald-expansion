#include "global.h"
#include "atlas_world.h"
#include "atlas_plan.h"
#include "atlas_vegetation.h"
#include <assert.h>
#include <stdio.h>
#include "stream_walk.h"

int main(void)
{
    // Every possible eight-cell column, resolved in either ring direction.
    const u16 grass = 0x3000 | ATLAS_NATURE_GRASS_FIRST;
    const u16 blade = 0x3000 | ATLAS_NATURE_MARSH_GRASS;
    const u16 root = 0x3000 | ATLAS_MARSH_ROOT;
    for (unsigned mask = 0; mask < 256; mask++)
    {
        for (unsigned reverse = 0; reverse < 2; reverse++)
        {
            u16 column[10] = {0};
            for (unsigned i = 1; i <= 8; i++)
                column[i] = (mask & (1 << (i-1))) ? blade : grass;
            for (unsigned j = 1; j <= 8; j++)
            {
                unsigned i = reverse ? 9-j : j;
                if (column[i] == blade)
                    column[i] = AtlasVegetation_Marsh(column[i], column[i-1], column[i+1]);
            }
            for (unsigned i = 1; i <= 8; i++)
            {
                unsigned bit = 1 << (i-1);
                u16 expected = !(mask & bit) ? grass : (mask & (bit << 1)) ? blade
                               : (mask & (bit >> 1)) ? root : grass;
                assert(column[i] == expected);
            }
        }
    }
    // Same wetland and chunk boundary as the emulator comparison.
    assert(AtlasWorld_SetGeneration(27));
    assert(AtlasPlan_Begin(0x6821d2d2u));
    while (!AtlasPlan_Step(256));
    const s32 cx = 209300, cy = 42558;
    AtlasStream_Reset();
    assert(AtlasStream_Load(map, cx, cy));
    unsigned blades = 0, roots = 0;
    for (s32 y = -6; y < 26; y++)
    {
        u16 row[35];
        AtlasTiles_FillRow(row, cx*20-7, cy*20+y, 35);
        for (s32 x = -7; x < 28; x++)
        {
            u16 tile = row[x+7];
            assert(tile == AtlasTerrain_Tile(cx*20+x,cy*20+y));
            assert(tile == map[(y+7)*35+x+7]);
            if (tile == blade)
            {
                assert(AtlasVegetation_IsMarsh(AtlasTerrain_Tile(cx*20+x,cy*20+y+1)));
                blades++;
            }
            if (tile == root)
            {
                assert(AtlasTerrain_Tile(cx*20+x,cy*20+y-1) == blade);
                assert(!AtlasVegetation_IsMarsh(AtlasTerrain_Tile(cx*20+x,cy*20+y+1)));
                roots++;
            }
        }
    }
    assert(blades && roots);
    Walk(cx*20,cy*20+13,TRUE);
    printf("PASS marsh groups: %u blades, %u roots, both render orders, row/point/ring and vertical streaming\n",blades,roots);
}
