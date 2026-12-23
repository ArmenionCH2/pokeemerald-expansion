#include "global.h"
#include "atlas_discovery.h"
#include <assert.h>
#include <stdio.h>
#include <stdlib.h>

struct Fixture
{
    u8 visited[13][13],tiles[13][13];
    unsigned marks;
    bool8 solidTarget;
};

static enum AtlasDiscoveryTile Tile(s32 dx,s32 dy,void *arg)
{
    struct Fixture *f=arg;
    assert(dx>=-6 && dx<=6 && dy>=-6 && dy<=6);
    return f->tiles[dy+6][dx+6];
}

static enum AtlasDiscoverySight Sight(s32 dx,s32 dy,void *arg)
{
    struct Fixture *f=arg;
    return AtlasDiscovery_CheckSight(dx,dy,f->solidTarget,Tile,arg);
}

static void Mark(s32 dx,s32 dy,void *arg)
{
    struct Fixture *f=arg;
    assert(dx>=-6 && dx<=6 && dy>=-6 && dy<=6);
    assert(!f->visited[dy+6][dx+6]);
    f->visited[dy+6][dx+6]=TRUE;
    f->marks++;
}

static void Init(struct Fixture *f)
{
    memset(f,0,sizeof(*f));
    memset(f->tiles,ATLAS_DISCOVERY_TILE_OPEN,sizeof(f->tiles));
    f->solidTarget=TRUE;
}

int main(void)
{
    s32 occupiedX,occupiedY;
    // Camera/save may describe either actual step endpoint. The destination
    // is never counted until native movement makes previous==current.
    assert(AtlasDiscovery_OccupiedTile(14,15,15,15,14,15,TRUE,FALSE,&occupiedX,&occupiedY));
    assert(occupiedX==14 && occupiedY==15);
    assert(AtlasDiscovery_OccupiedTile(14,15,15,15,15,15,TRUE,FALSE,&occupiedX,&occupiedY));
    assert(occupiedX==14 && occupiedY==15);
    assert(AtlasDiscovery_OccupiedTile(15,15,15,15,15,15,TRUE,FALSE,&occupiedX,&occupiedY));
    assert(occupiedX==15 && occupiedY==15); // held next-step boundary
    assert(AtlasDiscovery_OccupiedTile(6,7,7,7,7,7,TRUE,FALSE,&occupiedX,&occupiedY));
    assert(occupiedX==6 && occupiedY==7); // previous is in chunk apron
    assert(!AtlasDiscovery_OccupiedTile(10,10,11,11,11,11,TRUE,FALSE,&occupiedX,&occupiedY));
    assert(!AtlasDiscovery_OccupiedTile(5,5,12,12,12,12,TRUE,FALSE,&occupiedX,&occupiedY)); // warp
    assert(!AtlasDiscovery_OccupiedTile(5,5,6,5,6,5,FALSE,TRUE,&occupiedX,&occupiedY)); // not a stride
    assert(!AtlasDiscovery_OccupiedTile(5,5,6,5,13,13,TRUE,TRUE,&occupiedX,&occupiedY)); // stale binding
    assert(AtlasDiscovery_OccupiedTile(10,10,10,10,10,10,FALSE,TRUE,&occupiedX,&occupiedY));
    assert(!AtlasDiscovery_OccupiedTile(10,10,10,10,10,10,FALSE,FALSE,&occupiedX,&occupiedY));
    assert(AtlasDiscovery_Radius(ATLAS_DISCOVERY_WALK,179)==3);
    assert(AtlasDiscovery_Radius(ATLAS_DISCOVERY_WALK,180)==5);
    assert(AtlasDiscovery_Radius(ATLAS_DISCOVERY_WALK,200)==6);
    assert(AtlasDiscovery_Radius(ATLAS_DISCOVERY_SWIM,220)==4);
    assert(AtlasDiscovery_Radius(ATLAS_DISCOVERY_DIVE,220)==2);
    assert(AtlasDiscovery_Radius(ATLAS_DISCOVERY_INSIDE_CAVE,220)==2);
    for(unsigned radius=0;radius<=ATLAS_DISCOVERY_RADIUS_MAX;radius++)
    {
        struct AtlasDiscoveryCursor c={0};
        struct AtlasDiscoverySite site={.seed=19,.radius=radius};
        struct Fixture f;
        Init(&f);
        assert(AtlasDiscovery_Poll(&c,&site,TRUE,Sight,Mark,&f)==1 && f.marks==1 && f.visited[6][6]);
        assert(AtlasDiscovery_Poll(&c,&site,TRUE,Sight,Mark,&f)==0);
        for(unsigned frames=0;frames<14;frames++)
            assert(AtlasDiscovery_Poll(&c,&site,FALSE,Sight,Mark,&f)<=ATLAS_DISCOVERY_FRAME_BUDGET);
        assert(f.marks==1+2*radius*(radius+1));
        for(int y=-6;y<=6;y++) for(int x=-6;x<=6;x++)
            assert(f.visited[y+6][x+6]==(abs(x)+abs(y)<=(int)radius));
        assert(AtlasDiscovery_Poll(&c,&site,FALSE,Sight,Mark,&f)==0);
        // Remote positions and each layer start fresh at center, never draw an
        // edge/path between positions or resume an old layer's iterator.
        site.x+=40000000;Init(&f);
        assert(AtlasDiscovery_Poll(&c,&site,TRUE,Sight,Mark,&f)==1 && f.marks==1);
        site.layer++;Init(&f);
        assert(AtlasDiscovery_Poll(&c,&site,TRUE,Sight,Mark,&f)==1 && f.marks==1);
        site.caveX++;Init(&f);
        assert(AtlasDiscovery_Poll(&c,&site,TRUE,Sight,Mark,&f)==1 && f.marks==1);
    }
    struct Fixture f;
    Init(&f);
    f.tiles[6][7]=ATLAS_DISCOVERY_TILE_SOLID;
    assert(Sight(1,0,&f)==ATLAS_DISCOVERY_VISIBLE); // wall face
    assert(Sight(2,0,&f)==ATLAS_DISCOVERY_HIDDEN); // behind wall
    assert(Sight(1,1,&f)==ATLAS_DISCOVERY_HIDDEN); // corner leak prevented
    f.solidTarget=FALSE;
    assert(Sight(1,0,&f)==ATLAS_DISCOVERY_HIDDEN); // underwater land excluded
    f.tiles[6][7]=ATLAS_DISCOVERY_TILE_PENDING;
    assert(Sight(2,0,&f)==ATLAS_DISCOVERY_PENDING);
    f.tiles[6][7]=ATLAS_DISCOVERY_TILE_VOID;
    assert(Sight(1,0,&f)==ATLAS_DISCOVERY_HIDDEN);
    struct AtlasDiscoveryCursor c={0};
    struct AtlasDiscoverySite s={.seed=1,.radius=2};
    Init(&f);f.tiles[6][6]=ATLAS_DISCOVERY_TILE_PENDING;
    assert(AtlasDiscovery_Poll(&c,&s,FALSE,Sight,Mark,&f)==1 && c.next==0 && f.marks==0);
    f.tiles[6][6]=ATLAS_DISCOVERY_TILE_OPEN;
    assert(AtlasDiscovery_Poll(&c,&s,FALSE,Sight,Mark,&f)==8 && c.next==8 && f.marks==8);
    puts("PASS bounded discovery rings, movement/layer/cave restart, lock, wall occlusion, pending stream and dynamic radius");
}
