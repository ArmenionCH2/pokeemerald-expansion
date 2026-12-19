#include "global.h"
#include "atlas_world.h"
#include "atlas_plan.h"
#include "atlas_slope.h"
#include <stdio.h>
#include <assert.h>

static void CheckQuarters(void)
{
    const unsigned floor[] = {888,892,431,896};
    const unsigned bank[] = {2,7,8,9};
    for (unsigned material = 0; material < 4; material++)
    {
        for (int i = 0; i < 4; i++)
            assert(AtlasSlope_Material(floor[material]+i) == material);
        for (unsigned mask = 0; mask < 16; mask++)
        {
            unsigned painted = 0;
            for (unsigned q = 0; q < 4; q++)
            {
                u16 cells[9], out[4];
                for (int j = 0; j < 9; j++) cells[j] = (139<<8) | (material<<2);
                int start = q + (q>>1);
                for (int j = 0; j < 4; j++)
                    if ((mask>>j)&1) cells[start+j+j/2] += 256;
                AtlasSlope_Select(material,cells,out);
                assert(out[q] == gAtlasSlopeWords[material*64+mask*4+3-q]);
                if (out[q])
                {
                    assert((out[q]>>12)==bank[material]);
                    painted++;
                }
                cells[start] |= ATLAS_LAKE;
                AtlasSlope_Select(material,cells,out);
                assert(!out[q]);
            }
            assert(!!painted == (mask != 0 && mask != 15));
        }
    }
    for (int id = 0; id < 1024; id++)
        assert((AtlasSlope_Material(id)<4)==((id>=888 && id<900)||(id>=431 && id<435)));
    u16 cells[9], out[4];
    for (unsigned i=0;i<9;i++) cells[i]=(142<<8)|(i<6 ? 16 : 0);
    assert(AtlasSlope_Select(0,cells,out) && out[2] && out[3]);
    assert(!(AtlasTiles_Render(0x3000|888,cells)&0xC00));
    for (unsigned i=0;i<9;i++) cells[i]=(142<<8)|(i>=3 ? 16 : 0);
    assert(!AtlasSlope_Select(0,cells,out));
}

static void Prepare(unsigned generation)
{
    assert(AtlasWorld_SetGeneration(generation));
    assert(AtlasPlan_Begin(1));
    while (!AtlasPlan_Step(256)) {}
    for (unsigned i=0;i<ATLAS_PLAN_COUNT;i++)
        gAtlasPlan[i]=(struct AtlasPlanNode){.parent=i,.continent=1,.basin=1,.height=142,.rain=130,.humidity=150,.water=121};
    AtlasPlan_ResetSample();
    AtlasWater_Reset();
    AtlasStream_Reset();
}

int main(void)
{
    Prepare(31);
    static u8 before[64*64];
    struct AtlasPlanSample plan;
    for (int i=0;i<4096;i++)
        before[i]=AtlasTerrain_GroundHeight(10000+i%64,i/64,&plan);
    Prepare(32);
    CheckQuarters();
    unsigned up=0, down=0, visible=0;
    for (int i=0;i<4096;i++)
    {
        int x=10000+i%64, y=i/64;
        int h=AtlasTerrain_GroundHeight(x,y,&plan);
        int change=h-before[i];
        assert(change>=-4 && change<=4);
        assert(h==AtlasTerrain_GroundHeight(x-ATLAS_WORLD_WIDTH,y,&plan));
        struct AtlasCell c;
        AtlasTerrain_Sample(x,y,&c);
        assert(c.waterform==ATLAS_DRY && c.elevation==h);
        up+=change>0;
        down+=change<0;
    }
    assert(up && down);
    static u16 map[35*34];
    for (int chunk=500;chunk<=502;chunk++)
    {
        assert(AtlasStream_Load(map,chunk,1));
        for (int j=7;j<27;j++)
            for (int i=7;i<27;i++)
            {
                int x=chunk*20+i-7,y=20+j-7;
                u16 entry=map[j*35+i],id=entry&1023;
                u16 cells[9],ignored,expected[4],actual[4];
                for (int k=0;k<9;k++)
                    cells[k]=AtlasTiles_Describe(x+k%3-1,y+k/3-1,&ignored);
                bool8 grade=AtlasSlope_Select(AtlasSlope_Material(id),cells,expected);
                assert(grade==AtlasStream_Slope(map,i,j,id,actual));
                if (grade)
                {
                    assert(!(entry&0xC00));
                    assert(!memcmp(expected,actual,sizeof(actual)));
                    assert(!AtlasStream_Slope(map+1,i,j,id,actual));
                    visible++;
                }
                assert(map[j*35+i]==entry);
            }
        AtlasStream_Reset();
    }
    assert(visible);
    printf("PASS generation 32 controlled lowlands: %u higher and %u lower of 4096, %u walkable shaded tiles across three chunks\n",up,down,visible);
}
