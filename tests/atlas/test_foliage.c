#include "global.h"
#include "atlas_world.h"
#include "atlas_plan.h"
#include "atlas_vegetation.h"
#include "atlas_foliage.h"
#include "constants/metatile_labels.h"
#include <assert.h>
#include <stdio.h>

int main(void)
{
    for (unsigned word = 0; word < 65536; word++)
    {
        unsigned expected = (word >> 12) == 2 ? word & 4095 : word;
        assert(AtlasFoliage_WarmWord(word) == expected);
    }
    const u16 trees[] = {ATLAS_ALT_TREE_FIRST, ATLAS_NATURE_TREE_FIRST};
    unsigned total = 0, warm = 0, changes = 0;
    for (unsigned seed = 0; seed < 4; seed++)
    {
        AtlasTerrain_SetSeed(seed);
        for (s32 y = -32; y < 32; y++)
        {
            for (s32 x = -32; x < 32; x++)
            {
                bool8 shade = AtlasTerrain_WarmFoliage(x, y, METATILE_General_TallGrass);
                total++;
                warm += shade;
                changes += shade != AtlasTerrain_WarmFoliage(x + 1, y, METATILE_General_TallGrass);
                assert(shade == AtlasTerrain_WarmFoliage(x + ATLAS_WORLD_WIDTH, y, ATLAS_NATURE_GRASS_FIRST));
                assert(shade == AtlasTerrain_WarmFoliage(x - ATLAS_WORLD_WIDTH, y, ATLAS_UNDERGROWTH_FIRST));
                for (unsigned family = 0; family < 2; family++)
                    for (unsigned part = 0; part < 9; part++)
                        assert(shade == AtlasTerrain_WarmFoliage(x + (s32)(part % 3) - 1,
                            y + (s32)(part / 3) - 1, trees[family] + part));
                if (shade)
                {
                    assert(!AtlasTerrain_WarmFoliage(x, y, ATLAS_MARSH_ROOT));
                    assert(!AtlasTerrain_WarmFoliage(x, y, ATLAS_NATURE_MARSH_GRASS));
                    assert(!AtlasTerrain_WarmFoliage(x, y, ATLAS_NATURE_FLOWER_FIRST));
                    assert(!AtlasTerrain_WarmFoliage(x, y, ATLAS_NATURE_SAND_FIRST));
                }
            }
        }
    }
    unsigned tropical=0, polar=0;
    for (int x=0; x<2048; x++)
    {
        tropical+=AtlasTerrain_WarmFoliage(x,0,METATILE_General_TallGrass);
        polar+=AtlasTerrain_WarmFoliage(x,9000000,METATILE_General_TallGrass);
    }
    assert(tropical > polar && polar > 0 && tropical < 2048);
    printf("PASS latitude bias: %u warm near equator, %u at high latitude of 2048 each\n",tropical,polar);
    assert(warm > total / 4 && warm < 3 * total / 4);
    assert(changes > total / 20 && changes < total / 4);
    printf("PASS foliage: %u warm of %u positions, %u horizontal changes, both crowns intact\n", warm, total, changes);
}
