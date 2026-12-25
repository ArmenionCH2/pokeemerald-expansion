#include "global.h"
#include "atlas_world.h"
#include "atlas_plan.h"
#include "atlas_slope.h"
#include "atlas_foliage.h"
#include "atlas_vegetation.h"
#include "atlas_tiles.h"
#include "atlas_understory53.h"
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

/* Verify the new presentation against real complete map crowns. Include
 * nearby meadow, direct/wrapped query, mutation gate and floor safety. */
static unsigned layeredEligible, layeredCover, layeredShrubs, layeredPairs;
static void CheckLayered53(u32 seed,s32 x,s32 y)
{
    assert(AtlasPlan_Begin(seed));
    while(!AtlasPlan_Step(256)){}
    s32 cx=AtlasTerrain_FloorDiv(x,20),cy=AtlasTerrain_FloorDiv(y,20);
    AtlasStream_Reset();
    assert(AtlasStream_Load(map,cx,cy));
    bool8 witnessed=FALSE;
    for(int j=7;j<27;j++)for(int i=7;i<27;i++)
    {
        u16 id=map[j*35+i]&1023, cells[9],actual[4],expected[4],entry;
        if(id<ATLAS_NATURE_GRASS_FIRST || id>=ATLAS_NATURE_GRASS_FIRST+4)continue;
        s32 wx=cx*20+i-7,wy=cy*20+j-7;
        unsigned crowns=0;
        bool8 flat=TRUE;
        for(unsigned k=0;k<9;k++)
        {
            assert(AtlasStream_ReadLocalSemantics(map,i+k%3-1,j+k/3-1,&entry,&cells[k]));
            flat&=!(cells[k]&255);
            crowns+=AtlasVegetation_IsTree(entry&1023);
        }
        if(!flat || AtlasSlope_Select(0,cells,expected)
            || AtlasFoliage_BankFlower(wx,wy,id,cells,expected))continue;
        if(crowns)
        {
            layeredEligible++;
            assert(!(map[j*35+i]&0xc00));
        }
        bool8 hit=AtlasGrove_At(wx,wy,id,cells,expected);
        if(!crowns)
        {
            u32 h=Hash(wx,wy,seed);
            u32 patch=((u32)wx>>2)*0x85EBCA77u ^ ((u32)wy>>2)*0x9E3779B1u ^ seed;
            assert(hit==((h&15)<4 && !(patch>>30) && !(h&2)));
        }
        if(!hit)
        {
            if(crowns)assert((Hash(wx,wy,seed)&15)>=4);
            continue;
        }
        assert(AtlasStream_GroundOverlay(map,i,j,id,actual));
        for(unsigned k=0;k<4;k++)assert(expected[k]==actual[k]);
        assert(AtlasGrove_At(wx-ATLAS_WORLD_WIDTH,wy,id,cells,actual));
        for(unsigned k=0;k<4;k++)assert(expected[k]==actual[k]);
        if(!crowns)continue;
        layeredCover++;
        unsigned singles=0,shrub=0;
        for(unsigned q=0;q<4;q++)
        {
            if(!actual[q])continue;
            u16 word=actual[q]&1023;
            if(word==(gAtlasGroveWords[0]&1023) || word==(gAtlasGroveWords[1]&1023))
                singles++;
            else
            {
                assert(word==(gAtlasRegionalWords[2]&1023) || word==(gAtlasRegionalWords[3]&1023));
                shrub++;
            }
        }
        assert((singles==1 && !shrub) || (singles==2 && !shrub) || (!singles && shrub==2));
        if(shrub)
        {
            layeredShrubs++;
            unsigned row=actual[0]?0:2,flip=(actual[row]>>10)&1;
            assert(actual[row]==(gAtlasRegionalWords[2+flip]^(flip<<10)));
            assert(actual[row+1]==(gAtlasRegionalWords[2+(flip^1)]^(flip<<10)));
            assert(!actual[row^2] && !actual[(row^2)+1]);
            if(!witnessed && wx>=x-7 && wx<=x+7 && wy>=y-4 && wy<=y+4)
            {
                printf("Gen53 native shrub witness seed=%u x=%d y=%d\n",seed,wx,wy);
                witnessed=TRUE;
            }
        }
        else if(singles==2)layeredPairs++;
        u16 original=map[j*35+i];
        map[j*35+i]|=0x400;
        assert(!AtlasStream_GroundOverlay(map,i,j,id,actual));
        map[j*35+i]=original;
        cells[1]|=ATLAS_RIVER;
        assert(!AtlasGrove_At(wx,wy,id,cells,actual));
    }
}
int main(void)
{
    setvbuf(stdout,NULL,_IONBF,0);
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
    // Linear interpolation cannot change faster than 32 intensity units
    // per axis tile, even across the signed equator and wrapped meridian.
    for(u32 seed=0;seed<32;seed++)
        for(s32 n=-80;n<=80;n++)
        {
            int a=AtlasUnderstory_Clump53(ATLAS_WORLD_WIDTH-1,n,seed);
            int b=AtlasUnderstory_Clump53(0,n,seed);
            assert(a-b>=-32 && a-b<=32);
            u32 x=(u32)(n+80);
            a=AtlasUnderstory_Clump53(x,-1,seed);
            b=AtlasUnderstory_Clump53(x,0,seed);
            assert(a-b>=-32 && a-b<=32);
        }
    assert(AtlasWorld_SetGeneration(53));
    CheckLayered53(42,25046835,1489509);
    CheckLayered53(42,25046855,1489509);
    CheckLayered53(42,25046835,1489529);
    CheckLayered53(2928217779u,22959579,1489501);
    CheckLayered53(1571784640u,5844206,1489501);
    printf("PASS Gen53 understory: %u/%u decorated, %u complete shrubs, %u paired motifs\n",
        layeredCover,layeredEligible,layeredShrubs,layeredPairs);
    assert(layeredEligible>10 && layeredCover>layeredEligible/3
        && layeredCover<layeredEligible && layeredShrubs>0);
}
