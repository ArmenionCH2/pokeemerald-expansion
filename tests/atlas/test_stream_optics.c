/* Real ring/readiness implementation; fill real cache lanes with synthetic
 * terrain only. Native gameplay and timings have a separate read-only tour. */
#include "global.h"
#include "atlas_world.h"
#include <assert.h>
#include <stdio.h>
#include "../../src/atlas_stream.c"
u32 gAtlasWorldSeed;
u16 AtlasWorld_Generation(void){return ATLAS_GENERATION_VERSION;}
/* These inputs do not request macro terrain; assert if an optics read tries
 * to generate terrain instead of using the ready binding. */
bool8 gAtlasPlanReady;
void AtlasTerrain_Sample(s32 x,s32 y,struct AtlasCell *c){assert(FALSE);}
u16 AtlasTiles_At(s32 x,s32 y,const struct AtlasCell *c){assert(FALSE);return 0;}
void AtlasPlan_SampleDetail(s32 x,s32 y,struct AtlasPlanSample *p){assert(FALSE);}
s32 AtlasTerrain_FloorDiv(s32 n,s32 d){return n/d-(n%d<0);}
static u16 map[35*34];
static void Put(int x,int y,unsigned entry,bool8 ready)
{
    int i=Index(sMapX+x,sMapY+y);assert(i>=0);
    sEntries[i]=(ready?READY:0)|entry;sSemantics[i]=0;
    if ((unsigned)x<35 && (unsigned)y<34)map[y*35+x]=entry;
}
int main(void)
{
    sActive=1;sMap=map;sMapX=100;sMapY=100;sX=95;sY=95;
    Put(5,10,0x33ff,1);assert(AtlasStream_SightTile(map,5,10,0)==ATLAS_OPTIC_OPEN); // native alternate flowers
    Put(5,10,0x03ff,1);assert(AtlasStream_SightTile(map,5,10,0)==ATLAS_OPTIC_UNKNOWN);
    Put(8,10,0x3000|METATILE_General_TallGrass,1);assert(AtlasStream_SightTile(map,8,10,0)==ATLAS_OPTIC_COVER);
    Put(8,10,0x3c28,1);assert(AtlasStream_SightTile(map,8,10,0)==ATLAS_OPTIC_SOLID);
    Put(8,10,0x3c00|ATLAS_NATURE_WATER_FIRST,1);assert(AtlasStream_SightTile(map,8,10,0)==ATLAS_OPTIC_OPEN);
    assert(AtlasStream_SightTile(map,8,10,1)!=ATLAS_OPTIC_UNKNOWN);
    map[10*35+8]^=1;assert(AtlasStream_SightTile(map,8,10,0)==ATLAS_OPTIC_UNKNOWN);
    Put(38,10,0x3001,1);assert(AtlasStream_SightTile(map,38,10,0)==ATLAS_OPTIC_OPEN);
    assert(AtlasStream_SightTile(map,38,10,1)==ATLAS_OPTIC_UNKNOWN);
    Put(38,10,0x3001,0);assert(AtlasStream_SightTile(map,38,10,0)==ATLAS_OPTIC_UNKNOWN);
    assert(AtlasStream_SightTile(map,-6,0,0)==ATLAS_OPTIC_UNKNOWN);
    puts("PASS ready-ring optics: dry/wet, solid, cover, apron, pending, stale, unknown and rendered flower 1023");
    return 0;
}
