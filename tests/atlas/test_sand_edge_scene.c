#include "global.h"
#include "atlas_world.h"
#include "atlas_plan.h"
#include "atlas_geo.h"
#include "atlas_tiles.h"
#include <assert.h>
#include <stdio.h>

static unsigned Borders(s32 x,s32 y)
{
    unsigned borders=0;
    for(s32 dy=-4;dy<=4;dy++)for(s32 dx=-6;dx<=6;dx++)
        borders+=AtlasTiles_IsSandBorder(AtlasTerrain_Tile(x+dx,y+dy)&1023);
    return borders;
}

int main(void)
{
    assert(AtlasWorld_SetGeneration(34));
    assert(AtlasPlan_Begin(1311718544u));
    while(!AtlasPlan_Step(256)){}
    // Native stock smoke used this exact seed. The second previous
    // successful landing was entirely sand despite its biome transition.
    assert(!Borders(23920257,3617540));
    for(unsigned i=0;i<2;i++)
    {
        unsigned steps=0;
        AtlasGeo_Begin(ATLAS_GEO_SAND_EDGE);
        while(steps<6000 && !AtlasGeo_Step())steps++;
        assert(steps<6000 && gAtlasGeoStatus==1);
        s32 x=gAtlasGeoResult.x,y=gAtlasGeoResult.y;
        if(!i)assert(x==38574795 && y==1915160);
        assert(Borders(x,y));
        for(s32 dy=-1;dy<=1;dy++)for(s32 dx=-1;dx<=1;dx++)
            assert(!(AtlasTerrain_Tile(x+dx,y+dy)&0xC00));
        printf("PASS seed 1311718544 sand destination %u: %d,%d, %u borders, %u steps\n",i+1,x,y,Borders(x,y),steps);
    }
    return 0;
}
