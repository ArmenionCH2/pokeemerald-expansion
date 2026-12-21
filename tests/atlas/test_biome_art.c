#include "global.h"
#include "atlas_world.h"
#include "atlas_foliage.h"
#include "atlas_plan.h"
#include "atlas_slope.h"
#include <assert.h>
#include <stdio.h>

static u16 map[35*34];

static void Check(s32 x, s32 y, unsigned biome)
{
    s32 cx = AtlasTerrain_FloorDiv(x,20), cy = AtlasTerrain_FloorDiv(y,20);
    AtlasStream_Reset();
    assert(AtlasStream_Load(map,cx,cy));
    unsigned hits = 0;
    for (int j = 7; j < 27; j++)
        for (int i = 7; i < 27; i++)
        {
            u16 actual[4], expected[4], cells[9], ignored;
            u16 entry = map[j*35+i], id = entry & 1023;
            if (AtlasSlope_Material(id) > 1) continue;
            s32 wx = cx*20+i-7, wy = cy*20+j-7;
            u8 b;
            for (int k = 0; k < 9; k++)
                cells[k] = AtlasTiles_Describe(wx+k%3-1,wy+k/3-1,&ignored);
            assert(AtlasTiles_DescribeBiome(wx,wy,&ignored,&b) == cells[4]);
            if (AtlasSlope_Select(AtlasSlope_Material(id),cells,expected)
                || AtlasFoliage_BankFlower(wx,wy,id,cells,expected)
                || AtlasFoliage_Regional(wx,wy,id,cells,expected)
                || AtlasGrove_At(wx,wy,id,cells,expected)) continue;
            bool8 hit = AtlasFoliage_Biome(wx-ATLAS_WORLD_WIDTH,wy,id,cells,b,expected);
            assert(AtlasStream_GroundOverlay(map,i,j,id,actual) == hit);
            if (!hit) continue;
            assert(b == biome && entry == AtlasTerrain_Tile(wx,wy) && !(entry & 0xc00));
            for (int q = 0; q < 4; q++) assert(actual[q] == expected[q]);
            if (b == ATLAS_WETLAND)
            {
                unsigned first = actual[0] >> 12 == 2 ? 0 : 4;
                unsigned flip = (actual[0] >> 10) & 1;
                for (unsigned q = 0; q < 4; q++)
                    assert(actual[q] == (gAtlasMarshWords[first + (q ^ flip)] ^ (flip << 10)));
                hits++;
                continue;
            }
            int row = actual[0] ? 0 : 2;
            assert(actual[row] == gAtlasBiomeWords[b == ATLAS_SAVANNA]);
            assert((actual[row] ^ 1024) == actual[row+1]);
            assert(!AtlasFoliage_Biome(wx,wy,id,cells,ATLAS_FOREST,expected));
            hits++;
        }
    assert(hits);
    printf("PASS biome %u with %u matched accents\n",biome,hits);
}

int main(void)
{
    assert(AtlasWorld_SetGeneration(32));
    assert(AtlasPlan_Begin(0));
    while (!AtlasPlan_Step(256)) {}
    Check(17141455,-1328325,ATLAS_JUNGLE);
    Check(23403173,2265964,ATLAS_SAVANNA);
    Check(24185888,703230,ATLAS_WETLAND);
    assert(AtlasWorld_SetGeneration(31));
    u16 cells[9] = {0}, out[4];
    for (int x = 0; x < 128; x++)
        assert(!AtlasFoliage_Biome(x,0,ATLAS_NATURE_GRASS_FIRST,cells,ATLAS_JUNGLE,out));
}
