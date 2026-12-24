#include "global.h"
#include "atlas_transport_terrain.h"
#include "atlas_world.h"
#include "atlas_plan.h"
#include "atlas_cave.h"
#include "atlas_climb.h"
#include "atlas_swim.h"
#include "atlas_ford.h"
#include <assert.h>
#include <limits.h>
#include <stdio.h>

static u16 map[35*34],copy[35*34];
int main(void)
{
    assert(AtlasWorld_SetGeneration(34));
    assert(AtlasPlan_Begin(4138067915u));
    while (!AtlasPlan_Step(256)) {}
    s32 x,y;
    assert(AtlasTerrain_FindNewGameSpawn(&x,&y));
    s32 cx=AtlasTerrain_FloorDiv(x,20),cy=AtlasTerrain_FloorDiv(y,20);
    assert(AtlasStream_Load(map,cx,cy));
    memcpy(copy,map,sizeof(map));
    struct AtlasTransportReadout r;
    int dry=0,swim=0,known=0,unknown=0,level=0,corridor=0;
    for(int py=7;py<27;py++) for(int px=7;px<27;px++)
    {
        assert(AtlasTransportTerrain_Sample(map,FALSE,px-1,py,px,py,&r));
        assert(r.entry==map[py*35+px]);
        assert(r.flags&ATLAS_TRANSPORT_READ_VALID);
        assert(!!(r.flags&ATLAS_TRANSPORT_READ_BLOCKED)==!!(r.entry&0xC00));
        if(r.flags&ATLAS_TRANSPORT_READ_SWIM)
        {
            swim++;
            assert(r.flags&ATLAS_TRANSPORT_READ_DEPTH_KNOWN);
            assert(!(r.flags&ATLAS_TRANSPORT_READ_FLOOR_KNOWN));
            assert(r.depthMeters==AtlasStream_Depth(map,px,py));
            assert(!!(r.flags&ATLAS_TRANSPORT_READ_FORD)==AtlasStream_Ford(map,px,py,NULL));
        }
        if(r.flags&ATLAS_TRANSPORT_READ_DRY)
        {
            dry++;
            assert(r.flags&ATLAS_TRANSPORT_READ_FLOOR_KNOWN);
            assert(!(r.flags&ATLAS_TRANSPORT_READ_BLOCKED));
            if(r.flags&ATLAS_TRANSPORT_READ_GRADE_KNOWN)
            {
                known++;
                assert(r.grade==AtlasStream_Grade(map,px-1,py,px,py));
            }
            else unknown++;
            if(r.flags&ATLAS_TRANSPORT_READ_LEVEL_MODEL) level++;
            if(r.flags&ATLAS_TRANSPORT_READ_CORRIDOR_KNOWN)
            {
                u16 north,northSem,south,southSem;
                assert(AtlasStream_ReadLocalSemantics(map,px,py-1,&north,&northSem));
                assert(AtlasStream_ReadLocalSemantics(map,px,py+1,&south,&southSem));
                assert(r.corridorWidth==1+(!(north&0xC00) && !(northSem&3))+(!(south&0xC00) && !(southSem&3)));
                corridor++;
            }
        }
    }
    assert(dry && known && unknown && level && corridor);
    assert(!memcmp(map,copy,sizeof(map)));
    assert(!AtlasTransportTerrain_Sample(copy,FALSE,10,10,11,10,&r));
    assert(!r.flags);
    u16 backup=map[10*35+11];
    map[10*35+11]^=0x400;
    assert(!AtlasTransportTerrain_Sample(map,FALSE,10,10,11,10,&r));
    map[10*35+11]=backup;
    assert(!AtlasTransportTerrain_Sample(map,FALSE,0,0,INT_MAX,INT_MIN,&r));
    assert(AtlasTransportTerrain_Sample(map,FALSE,10,10,10,10,&r));
    assert(!(r.flags&ATLAS_TRANSPORT_READ_GRADE_KNOWN));
    assert(AtlasTransportTerrain_Sample(map,FALSE,INT_MAX,INT_MIN,10,10,&r));
    assert(!(r.flags&ATLAS_TRANSPORT_READ_GRADE_KNOWN));
    assert(!AtlasTransportTerrain_Sample(map,FALSE,10,10,10,10,NULL));
    AtlasStream_Reset();
    assert(!AtlasTransportTerrain_Sample(map,FALSE,10,10,10,10,&r));
    assert(AtlasPlan_Begin(3833228140u));
    while (!AtlasPlan_Step(256)) {}
    assert(AtlasStream_Load(map,AtlasTerrain_FloorDiv(6731316,20),AtlasTerrain_FloorDiv(260424,20)));
    for(int py=7;py<27;py++) for(int px=7;px<27;px++)
    {
        assert(AtlasTransportTerrain_Sample(map,FALSE,px-1,py,px,py,&r));
        if(!AtlasStream_Swimmable(map,px,py)) continue;
        swim++;
        assert(r.flags&ATLAS_TRANSPORT_READ_SWIM);
        assert(r.flags&ATLAS_TRANSPORT_READ_DEPTH_KNOWN);
        assert(!(r.flags&ATLAS_TRANSPORT_READ_FLOOR_KNOWN));
        assert(r.depthMeters==AtlasStream_Depth(map,px,py));
    }
    assert(swim);
    // A real rugged ascent witness from the existing generation-34 tests.
    assert(AtlasPlan_Begin(0));
    while (!AtlasPlan_Step(256)) {}
    assert(AtlasStream_Load(map,AtlasTerrain_FloorDiv(32978489,20),AtlasTerrain_FloorDiv(3617412,20)));
    int climbs=0,faces=0;
    for(int py=7;py<27;py++) for(int px=7;px<27;px++)
    {
        assert(AtlasTransportTerrain_Sample(map,FALSE,px-1,py,px,py,&r));
        if(AtlasTiles_IsCliff(r.entry&1023))
        {
            faces++;
            assert(r.flags&ATLAS_TRANSPORT_READ_BLOCKED);
            assert(!(r.flags&ATLAS_TRANSPORT_READ_DRY));
        }
        s8 grade=AtlasStream_Grade(map,px-1,py,px,py);
        if(!grade) continue;
        climbs++;
        assert(r.flags&ATLAS_TRANSPORT_READ_GRADE_KNOWN);
        assert(r.grade==grade);
        assert(!(r.flags&ATLAS_TRANSPORT_READ_LEVEL_MODEL));
        assert(AtlasTransportTerrain_Sample(map,FALSE,px,py,px-1,py,&r));
        assert((r.flags&ATLAS_TRANSPORT_READ_GRADE_KNOWN) && r.grade==-grade);
    }
    assert(climbs && faces);
    // Ring apron outside valid pole latitude is not a physical destination.
    assert(AtlasStream_Load(map,0,-ATLAS_WORLD_HALF_HEIGHT/20));
    assert(!AtlasTransportTerrain_Sample(map,FALSE,8,7,8,6,&r));
    AtlasStream_Reset();
    struct AtlasCave cave;
    AtlasCave_Generate(&cave,42,x,y);
    AtlasCave_Fill(map,42,x,y);
    int open=0,blocked=0,narrow=0,wide=0;
    for(int py=0;py<20;py++) for(int px=0;px<20;px++)
    {
        assert(AtlasTransportTerrain_Sample(map,TRUE,px+6,py+7,px+7,py+7,&r));
        bool8 walk=AtlasCave_Open(&cave,px,py);
        assert(!!(r.flags&ATLAS_TRANSPORT_READ_DRY)==!!walk);
        assert(r.flags&ATLAS_TRANSPORT_READ_CAVE);
        assert(!(r.flags&(ATLAS_TRANSPORT_READ_DEPTH_KNOWN|ATLAS_TRANSPORT_READ_FLOOR_KNOWN|ATLAS_TRANSPORT_READ_GRADE_KNOWN)));
        if(walk)
        {
            open++;
            if(AtlasCave_Open(&cave,px-1,py))
            {
                assert(r.flags&ATLAS_TRANSPORT_READ_CORRIDOR_KNOWN);
                assert(r.corridorWidth==1+!!AtlasCave_Open(&cave,px,py-1)+!!AtlasCave_Open(&cave,px,py+1));
                narrow+=r.corridorWidth==1;
                wide+=r.corridorWidth==3;
            }
        }
        else {blocked++;assert(r.flags&ATLAS_TRANSPORT_READ_BLOCKED);}
    }
    assert(open && blocked && narrow && wide);
    assert(!AtlasTransportTerrain_Sample(map,TRUE,0,0,35,0,&r));
    map[10*35+11]=0x3401;
    assert(!AtlasTransportTerrain_Sample(map,TRUE,10,10,11,10,&r));
    printf("Native terrain readout: %d dry, %d swim, %d known/%d unknown grade; %d equal model floor/%d corridors; %d reversible grades, %d cliffs; cave %d open, %d blocked, %d narrow/%d wide.\n",dry,swim,known,unknown,level,corridor,climbs,faces,open,blocked,narrow,wide);
}
