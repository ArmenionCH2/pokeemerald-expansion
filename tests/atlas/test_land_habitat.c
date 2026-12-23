#include "global.h"
#include <assert.h>
#include <stdio.h>
#include "../../src/atlas_stream.c"

static u16 map[35*34],other[35*34];
int main(void)
{
    const unsigned ids[]={METATILE_General_TallGrass,ATLAS_UNDERGROWTH_FIRST,
        ATLAS_UNDERGROWTH_FIRST+1,ATLAS_NATURE_MARSH_GRASS,ATLAS_MARSH_ROOT};
    sMap=map;sActive=TRUE;sMapX=0;sMapY=0;sX=0;sY=0;
    int pos=Index(10,10),cell=10*35+10;
    for(unsigned i=0;i<sizeof(ids)/sizeof(ids[0]);i++)
    {
        u16 entry=PACK_ELEVATION(3)|ids[i];
        map[cell]=entry;sEntries[pos]=READY|SAMPLED|entry;sSemantics[pos]=0;
        assert(AtlasStream_LandFoodHabitat(map,10,10)==6);
        assert(!AtlasStream_LandFoodHabitat(other,10,10));
        sEntries[pos]=SAMPLED|entry;assert(!AtlasStream_LandFoodHabitat(map,10,10));
        sEntries[pos]=READY|SAMPLED|entry;sSemantics[pos]=ATLAS_RIVER;
        assert(!AtlasStream_LandFoodHabitat(map,10,10));sSemantics[pos]=4;
        assert(!AtlasStream_LandFoodHabitat(map,10,10));sSemantics[pos]=0;
        map[cell]=entry^1;assert(!AtlasStream_LandFoodHabitat(map,10,10));
        map[cell]=entry|PACK_COLLISION(1);sEntries[pos]=READY|SAMPLED|map[cell];
        assert(!AtlasStream_LandFoodHabitat(map,10,10));
    }
    const unsigned excluded[]={378,381,1022,1023,888,382,383,288,746,900+1};
    for(unsigned i=0;i<sizeof excluded/sizeof excluded[0];i++)
    {
        map[cell]=PACK_ELEVATION(3)|excluded[i];sEntries[pos]=READY|SAMPLED|map[cell];
        assert(!AtlasStream_LandFoodHabitat(map,10,10));
    }
    assert(!AtlasStream_LandFoodHabitat(map,-1,10) && !AtlasStream_LandFoodHabitat(map,35,10));
    sActive=FALSE;assert(!AtlasStream_LandFoodHabitat(map,10,10));
    puts("PASS actual stream land resource classifier, READY, exact map, semantic dry/green/collision and flower exclusions");
}
