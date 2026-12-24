#include "global.h"
#include "atlas_world.h"
#include "atlas_plan.h"
#include "atlas_slope.h"
#include "atlas_foliage.h"
#include "atlas_vegetation.h"
#include <assert.h>
#include <stdio.h>

static u16 map[35*34];
static unsigned forestEligible,forestOld,forestNew,meadowEligible,meadowHit;
static u32 Hash(s32 x,s32 y,u32 seed)
{
    u32 h=(u32)x*0x9E3779B1u ^ (u32)y*0x85EBCA77u ^ seed;
    h=(h^(h>>16))*0x7FEB352Du;
    return h^(h>>15);
}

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
            // Independent actual map stencil, not guessed tree proposals.
            bool8 flat=TRUE,tree=FALSE;
            unsigned crownEdges=0;
            for(int k=0;k<9;k++)
            {
                flat&=!(cells[k]&255);
                if(AtlasVegetation_IsTree(map[(j+k/3-1)*35+i+k%3-1]))
                    tree=TRUE,crownEdges|=1u<<k;
            }
            u32 canonical=(u32)((wx%ATLAS_WORLD_WIDTH+ATLAS_WORLD_WIDTH)%ATLAS_WORLD_WIDTH);
            u32 h=Hash(canonical,wy,seed);
            u32 patch=(canonical>>2)*0x85EBCA77u ^ ((u32)wy>>2)*0x9E3779B1u ^ seed;
            bool8 old=(AtlasWorld_Generation()>=32 && flat && (h&15)<4
                       && (tree || (!(patch>>30) && !(h&2))));
            if(AtlasWorld_Generation()>=32 && flat)
            {
                if(tree)
                {
                    forestEligible++;forestOld+=old;forestNew+=hit;
                    // An old eligible tree-edge accent never disappears.
                    assert(!old || hit);
                    if(hit)
                    {
                        bool8 facesTree=FALSE;
                        for(unsigned q=0;q<4;q++)if(expected[q])
                            for(unsigned k=0;k<9;k++)if(crownEdges&(1u<<k))
                            {
                                unsigned tx=k%3,ty=k/3;
                                if((tx==1 || (q&1)==(tx==2)) && (ty==1 || !!(q&2)==(ty==2)))facesTree=TRUE;
                            }
                        assert(facesTree);
                    }
                }
                else
                {
                    meadowEligible++;meadowHit+=hit;
                    assert(hit==old);
                    if(hit)assert(expected[(h>>4)&3]==(gAtlasGroveWords[2]^(h&1024)));
                }
            }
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
            if(count!=1)
            {
                assert(tree && count==0);
                unsigned row=actual[0]?0:2;
                assert(actual[row] && actual[row+1] && !actual[row^2] && !actual[(row^2)+1]);
                unsigned flip=(actual[row]>>10)&1;
                assert(actual[row]==(gAtlasRegionalWords[2+flip]^(flip<<10)));
                assert(actual[row+1]==(gAtlasRegionalWords[2+(1^flip)]^(flip<<10)));
                seen|=8;
            }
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
    assert(kinds == 15);
    assert(forestEligible>10 && forestNew>forestOld*2 && forestNew*4<forestEligible*3);
    assert(meadowEligible>10);
    printf("PASS forest edge ground accents: %u/%u old -> %u/%u new; %u/%u meadow outcomes unchanged\n",
           forestOld,forestEligible,forestNew,forestEligible,meadowHit,meadowEligible);
    assert(AtlasWorld_SetGeneration(31));
    assert(!Check(1324312490,9601254,1489501));
    puts("PASS forest litter, meadow flowers, wrap, streaming and legacy generation");
}
