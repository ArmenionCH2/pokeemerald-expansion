#include "global.h"
#include "atlas_world.h"
#include "atlas_plan.h"
#include "atlas_ocean.h"
#include <assert.h>
#include <stdio.h>

// A single meridional continent isolates bathymetry from land generation.
// Its west coast crosses the longitude seam. All rings reach both poles.
static u8 legacy[ATLAS_PLAN_COUNT], modern[ATLAS_PLAN_COUNT];

int main(void)
{
    unsigned broad=0, steep=0, basins=0, rises=0;
    const u32 seeds[]={0,1,0xdeadbeefu,0xffffffffu};
    for(unsigned s=0;s<sizeof(seeds)/sizeof(*seeds);s++)
    {
        assert(AtlasWorld_SetGeneration(32));
        assert(AtlasPlan_Begin(seeds[s]));
        for(unsigned i=0;i<ATLAS_PLAN_COUNT;i++)
            gAtlasPlan[i].height=i%ATLAS_PLAN_WIDTH==0?155:0;
        for(unsigned i=0;i<ATLAS_PLAN_COUNT;i++)
            legacy[i]=AtlasOcean_Height(i);
        assert(AtlasWorld_SetGeneration(33));
        for(unsigned i=0;i<ATLAS_PLAN_COUNT;i++)
        {
            unsigned x=i%ATLAS_PLAN_WIDTH;
            unsigned d=x>ATLAS_PLAN_WIDTH/2?ATLAS_PLAN_WIDTH-x:x;
            unsigned h=modern[i]=AtlasOcean_Height(i);
            if(!d)assert(h==155);
            else assert(h>=6 && h<ATLAS_PLAN_SEA);
            if(d<=1)assert(h==legacy[i]);
            else if(d==2)
            {
                assert(h>=62 && h<=108);
                broad+=h>=99;
                steep+=h<75;
            }
            else
            {
                assert(h<=84);
                basins+=h<legacy[i];
                rises+=h>legacy[i];
            }
        }
        for(unsigned i=ATLAS_PLAN_COUNT;i--;)
        {
            gAtlasPlan[i].height=AtlasOcean_Height(i);
            assert(gAtlasPlan[i].height==modern[i]);
        }
    }
    assert(broad && steep && basins && rises);
    printf("PASS g33 shelf extremes %u/%u, deepened %u, raised %u, unchanged seam coast and order-independent floors\n",
           broad,steep,basins,rises);
}
