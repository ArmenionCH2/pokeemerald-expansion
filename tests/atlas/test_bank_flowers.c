#include "global.h"
#include "atlas_world.h"
#include "atlas_plan.h"
#include "atlas_foliage.h"
#include "atlas_slope.h"
#include <assert.h>
#include <stdio.h>

static u16 map[35*34];

static unsigned CheckBank(u32 seed, s32 x, s32 y)
{
    assert(AtlasPlan_Begin(seed));
    while (!AtlasPlan_Step(256)) {}
    s32 cx=AtlasTerrain_FloorDiv(x,20), cy=AtlasTerrain_FloorDiv(y,20);
    AtlasStream_Reset();
    assert(AtlasStream_Load(map,cx,cy));
    unsigned flowers=0;
    for (int j=2;j<32;j++)
    {
        for (int i=2;i<33;i++)
        {
            u16 actual[4], expected[4], cells[9], ignored;
            u16 entry=map[j*35+i], id=entry&1023;
            if (!AtlasStream_GroundOverlay(map,i,j,id,actual)) continue;
            if (AtlasStream_Slope(map,i,j,id,expected))
            {
                for (int q=0;q<4;q++) assert(expected[q]==actual[q]);
                continue;
            }
            s32 wx=cx*20+i-7, wy=cy*20+j-7;
            assert(entry==AtlasTerrain_Tile(wx,wy) && !(entry&0xc00));
            assert(id>=ATLAS_NATURE_GRASS_FIRST && id<ATLAS_NATURE_GRASS_FIRST+4);
            for(int k=0;k<9;k++)
                cells[k]=AtlasTiles_Describe(wx+k%3-1,wy+k/3-1,&ignored);
            struct AtlasCell cell;
            AtlasTerrain_Sample(wx,wy,&cell);
            if (AtlasGrove_At(wx,wy,id,cells,expected)
                || AtlasFoliage_Biome(wx,wy,id,cells,cell.biome,expected))
            {
                for(int q=0;q<4;q++) assert(expected[q]==actual[q]);
                continue;
            }
            assert(AtlasFoliage_BankFlower(wx-ATLAS_WORLD_WIDTH,wy,id,cells,expected));
            for(int q=0;q<4;q++) assert(expected[q]==actual[q]);
            assert(!AtlasStream_GroundOverlay(map+1,i,j,id,actual));
            assert(!AtlasFoliage_BankFlower(wx,wy,ATLAS_MARSH_ROOT,cells,actual));
            assert(!AtlasFoliage_BankFlower(wx,wy,ATLAS_NATURE_TREE_FIRST,cells,actual));
            for(int k=0;k<9;k++)
                if ((cells[k]&3)==ATLAS_RIVER) cells[k]=ATLAS_SEA;
            assert(!AtlasFoliage_BankFlower(wx,wy,id,cells,actual));
            flowers++;
        }
    }
    return flowers;
}

int main(void)
{
    assert(AtlasWorld_SetGeneration(32));
    unsigned mild=CheckBank(3576916120u,4592108,-5958347);
    unsigned warm=CheckBank(2950288811u,7933484,-17);
    assert(mild && warm);
    assert(AtlasWorld_SetGeneration(31));
    assert(!CheckBank(3576916120u,4592108,-5958347));
    printf("PASS riverbank foreground: %u mild, %u warm, no legacy overlays\n",mild,warm);
}
