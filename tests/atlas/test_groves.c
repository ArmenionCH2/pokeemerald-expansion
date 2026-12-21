#include "global.h"
#include "atlas_world.h"
#include "atlas_plan.h"
#include "atlas_slope.h"
#include "atlas_foliage.h"
#include "atlas_vegetation.h"
#include <assert.h>
#include <stdio.h>

static u16 map[35*34];

static unsigned Check(u32 seed, s32 x, s32 y)
{
    assert(AtlasPlan_Begin(seed));
    while (!AtlasPlan_Step(256)) {}
    s32 cx = AtlasTerrain_FloorDiv(x,20), cy = AtlasTerrain_FloorDiv(y,20);
    AtlasStream_Reset();
    assert(AtlasStream_Load(map,cx,cy));
    unsigned seen = 0;
    for (int j = 7; j < 27; j++)
        for (int i = 7; i < 27; i++)
        {
            u16 id = map[j*35+i] & 1023;
            if (AtlasSlope_Material(id) != 0) continue;
            s32 wx = cx*20+i-7, wy = cy*20+j-7;
            u16 cells[9], ignored, actual[4], expected[4];
            for (int k = 0; k < 9; k++)
                cells[k] = AtlasTiles_Describe(wx+k%3-1,wy+k/3-1,&ignored);
            if (AtlasSlope_Select(0,cells,expected) || AtlasFoliage_BankFlower(wx,wy,id,cells,expected)) continue;
            bool8 hit = AtlasGrove_At(wx-ATLAS_WORLD_WIDTH,wy,id,cells,expected);
            struct AtlasCell cell;
            AtlasTerrain_Sample(wx,wy,&cell);
            if (!hit && AtlasFoliage_Biome(wx,wy,id,cells,cell.biome,expected))
            {
                assert(AtlasStream_GroundOverlay(map,i,j,id,actual));
                for (int q = 0; q < 4; q++) assert(expected[q] == actual[q]);
                continue;
            }
            assert(AtlasStream_GroundOverlay(map,i,j,id,actual) == hit);
            if (!hit) continue;
            assert(!AtlasStream_GroundOverlay(map+1,i,j,id,actual));
            bool8 tree = FALSE;
            for (int k = 0; k < 9; k++)
                tree |= AtlasVegetation_IsTree(map[(j+k/3-1)*35+i+k%3-1] & 1023);
            int count = 0;
            for (int q = 0; q < 4; q++)
            {
                assert(expected[q] == actual[q]);
                for (int n = 0; n < 3; n++)
                    if ((actual[q] & 1023) == (gAtlasGroveWords[n] & 1023))
                    {
                        assert(tree == (n < 2));
                        seen |= 1 << n;
                        count++;
                    }
            }
            assert(count == 1);
            cells[1] |= ATLAS_RIVER;
            assert(!AtlasGrove_At(wx,wy,id,cells,expected));
        }
    return seen;
}

int main(void)
{
    assert(AtlasWorld_SetGeneration(32));
    unsigned kinds = Check(1324312490,9601254,1489501);
    kinds |= Check(4138067915u,2087191,6171046);
    kinds |= Check(0,22116911,4044968);
    assert(kinds == 7);
    assert(AtlasWorld_SetGeneration(31));
    assert(!Check(1324312490,9601254,1489501));
    puts("PASS forest litter, meadow flowers, wrap, streaming and legacy generation");
}
