/* Coastal meadow policy uses climate only after the ground material has
 * already been qualified green. It can never authorize new solid props. */
#include "global.h"
#include "atlas_beach_vegetation52.h"
#include <assert.h>
#include <stdio.h>

int main(void)
{
    struct AtlasCell c={.elevation=121,.temperature=190,.moisture=124,
        .biome=ATLAS_GRASSLAND,.landform=ATLAS_COAST,
        .waterform=ATLAS_DRY,.valley=255};
    unsigned checks=0;
    for(unsigned biome=0;biome<=ATLAS_WETLAND;biome++)
    for(unsigned elevation=119;elevation<=128;elevation++)
    for(unsigned moisture=0;moisture<=255;moisture++)
    for(unsigned temp=40;temp<=200;temp+=10)
    {
        c.biome=biome;c.elevation=elevation;c.moisture=moisture;c.temperature=temp;
        s32 threshold=-999;
        bool8 greenBiome=biome==ATLAS_JUNGLE || biome==ATLAS_FOREST
            || biome==ATLAS_GRASSLAND || biome==ATLAS_SAVANNA || biome==ATLAS_TAIGA;
        bool8 eligible=greenBiome && elevation>=121 && elevation<125 && moisture>=116 && temp>=70;
        assert(AtlasBeachVegetation52_LowTallThreshold(&c,&threshold)==eligible);
        if(eligible)
        {
            s32 upper=158+(145-(s32)moisture)/4;
            assert(threshold==upper+2*(125-(s32)elevation));
            assert(threshold>upper && threshold<=173 && threshold>=133);
        }
        else assert(threshold==-999);
        checks++;
    }
    c.elevation=121;c.temperature=190;c.moisture=124;c.biome=ATLAS_GRASSLAND;
    for(unsigned form=ATLAS_SEA;form<=ATLAS_LAKE;form++)
    {
        c.waterform=form;
        s32 threshold=-999;
        assert(!AtlasBeachVegetation52_LowTallThreshold(&c,&threshold));assert(threshold==-999);
        checks++;
    }
    c.waterform=ATLAS_DRY;
    for(unsigned landform=ATLAS_PLAIN;landform<=ATLAS_PLUNGE_POOL;landform++)
    {
        if(landform==ATLAS_COAST)continue;
        c.landform=landform;
        s32 threshold=-999;
        assert(!AtlasBeachVegetation52_LowTallThreshold(&c,&threshold));assert(threshold==-999);
        checks++;
    }
    c.landform=ATLAS_COAST;
    for(unsigned valley=0;valley<255;valley++)
    {
        c.valley=valley;
        s32 threshold=-999;
        assert(!AtlasBeachVegetation52_LowTallThreshold(&c,&threshold));assert(threshold==-999);
        checks++;
    }
    assert(!AtlasBeachVegetation52_LowTallThreshold(NULL,NULL));
    printf("PASS %u coastal meadow thresholds: genuine ordinary dry low green beach only, climate-sensitive lower density, no wet/protected inputs\n",checks);
    return 0;
}
