#include "global.h"
#include "atlas_roam.h"
#include <assert.h>
#include <stdio.h>
#include <stdlib.h>

static struct AtlasActorSpawnKey Birth(int x)
{
    struct AtlasActorSpawnKey key;
    assert(AtlasActor_MakeSpawnKey(&key,7,x,0,42,1));
    return key;
}

static bool8 Permit(const struct AtlasTrack *t, s32 x, s32 y, bool8 trail, void *context)
{
    return trail || (context && *(bool8 *)context);
}

static void Crowd(void)
{
    struct AtlasRoam pool={0};
    unsigned moves[ATLAS_TRACKS]={0};
    bool8 open=TRUE;
    for (int i=0; i<ATLAS_TRACKS; i++)
    {
        struct AtlasActorSpawnKey key=Birth(i*16);
        struct AtlasTrack *t=AtlasRoam_Attach(&pool,&key,key.worldX,key.worldY);
        assert(t && t->live);
    }
    assert(pool.count==50 && sizeof(pool)==1212);
    struct AtlasActorSpawnKey extra=Birth(1000);
    assert(!AtlasRoam_Attach(&pool,&extra,1000,0));
    for (unsigned i=3; i<ATLAS_TRACKS; i++) pool.tracks[i].live=FALSE;
    // The last track remains discoverable despite the eight-record scan cap.
    int target=pool.tracks[49].x+3;
    for (int i=0;i<6;i++) assert(!AtlasRoam_Near(&pool,target,0));
    assert(AtlasRoam_Near(&pool,target,0)==&pool.tracks[49]);
    for (unsigned tick=0;tick<18000;tick++)
    {
        struct AtlasTrack *t=AtlasRoam_Next(&pool);
        unsigned i=t-pool.tracks;
        assert(i==tick%ATLAS_TRACKS);
        int x=t->x,y=t->y;
        AtlasRoam_Step(&pool,t,i!=3,ATLAS_TRACKS,Permit,i==4 ? NULL : &open);
        if (x!=t->x || y!=t->y)
        {
            assert(abs(AtlasRoam_Delta(x,t->x))+abs(y-t->y)==1);
            assert(abs(AtlasRoam_Delta(t->x,t->homeX))+abs(t->y)<=6);
            moves[i]++;
        }
    }
    for (unsigned i=0;i<ATLAS_TRACKS;i++)
        assert(moves[i]==(i<5 ? 0 : 100));
    puts("PASS 50 tracks over 18000 ticks, 4500 independent moves, 3 live, 1 fainted, 1 blocked");
}

static void CheckLayerPool(void)
{
    struct AtlasRoam pool={0};
    struct AtlasActorSpawnKey s=Birth(2),d;
    assert(AtlasActor_MakeSpawnKeyLayer(&d,7,1,0,42,1,ATLAS_LAYER_UNDERWATER));
    struct AtlasTrack *a=AtlasRoam_Attach(&pool,&s,2,0),*b=AtlasRoam_Attach(&pool,&d,1,0);
    assert(a && b && a!=b && pool.count==2);
    assert(AtlasRoam_Find(&pool,&s)==a && AtlasRoam_Find(&pool,&d)==b);
    assert(!AtlasRoam_OccupiedLayer(&pool,1,0,ATLAS_LAYER_SURFACE));
    assert(AtlasRoam_OccupiedLayer(&pool,1,0,ATLAS_LAYER_UNDERWATER));
    a->live=FALSE;a->steps=1;a->trail=0;a->wait=1;
    AtlasRoam_Step(&pool,a,TRUE,1,Permit,NULL);
    assert(a->x==1 && a->y==0 && !a->steps);
    assert(AtlasRoam_OccupiedLayer(&pool,1,0,ATLAS_LAYER_SURFACE));
    b->live=FALSE;
    assert(AtlasRoam_NearLayer(&pool,4,0,ATLAS_LAYER_SURFACE)==a);
    assert(AtlasRoam_NearLayer(&pool,4,0,ATLAS_LAYER_UNDERWATER)==b);
    struct AtlasActorSpawnKey same=s;same.layer=ATLAS_LAYER_UNDERWATER;
    struct AtlasTrack *c=AtlasRoam_Attach(&pool,&same,2,0);
    assert(c && c!=a && AtlasRoam_Find(&pool,&same)==c);
    same.layer=2;
    assert(!AtlasRoam_Attach(&pool,&same,2,0) && !AtlasRoam_Find(&pool,&same));
    assert(AtlasRoam_OccupiedLayer(&pool,2,0,2) && !AtlasRoam_NearLayer(&pool,2,0,2));
    memset(&pool,0,sizeof(pool));
    for (unsigned i=0;i<50;i++)
    {
        struct AtlasActorSpawnKey k=Birth(i*16);
        struct AtlasTrack *t=AtlasRoam_Attach(&pool,&k,i*16,0);
        assert(t); t->live=i<3;
    }
    for (unsigned i=0;i<30;i++)
    {
        struct AtlasActorSpawnKey k;
        assert(AtlasActor_MakeSpawnKeyLayer(&k,7,1000+i*16,0,42,1,ATLAS_LAYER_UNDERWATER));
        struct AtlasTrack *t=AtlasRoam_Attach(&pool,&k,k.worldX,0);
        assert(t);t->live=FALSE;
        unsigned deep=0;for(unsigned j=0;j<pool.count;j++)deep+=pool.tracks[j].layer==ATLAS_LAYER_UNDERWATER;
        assert(pool.count==50 && deep==(i<10?i+1:10));
        for(unsigned j=0;j<3;j++){struct AtlasActorSpawnKey live=Birth(j*16);assert(AtlasRoam_Find(&pool,&live)->live);}
    }
    puts("PASS same XY layers, layer-filtered occupancy/return and 40+10 bounded retention");
}

int main(void)
{
    CheckLayerPool();
    Crowd();
    struct AtlasRoam pool = {0};
    struct AtlasActorSpawnKey key = Birth(-1);
    AtlasRoam_Attach(&pool,&key,-1,0);
    struct AtlasTrack *t = AtlasRoam_Find(&pool,&key);
    assert(t && t->live && t->x == ATLAS_WORLD_WIDTH-1);
    AtlasRoam_Record(t,0,0);
    AtlasRoam_Record(t,0,1);
    assert(t->steps == 2 && !AtlasRoam_Near(&pool,4,0));
    t->live = FALSE;
    assert(!AtlasRoam_Near(&pool,0,0));
    assert(!AtlasRoam_Near(&pool,8,0));
    assert(AtlasRoam_Near(&pool,4,0) == t);
    for (int i=0; i<500; i++) AtlasRoam_Step(&pool,t,FALSE,1,Permit,NULL);
    assert(t->y == 1 && t->wait == ATLAS_RETRACE_TICKS);
    struct AtlasActorSpawnKey other = Birth(0);
    AtlasRoam_Attach(&pool,&other,0,0);
    for (int i=0; i<ATLAS_RETRACE_TICKS; i++) AtlasRoam_Step(&pool,t,TRUE,1,Permit,NULL);
    assert(t->steps == 2 && t->y == 1);
    AtlasRoam_Record(AtlasRoam_Find(&pool,&other),1,0);
    for (int i=1; i<ATLAS_RETRACE_TICKS; i++) AtlasRoam_Step(&pool,t,TRUE,1,Permit,NULL);
    assert(t->y == 1);
    AtlasRoam_Step(&pool,t,TRUE,1,Permit,NULL);
    assert(!t->y && t->steps == 1);
    for (int i=0; i<ATLAS_RETRACE_TICKS; i++) AtlasRoam_Step(&pool,t,TRUE,1,Permit,NULL);
    assert(!t->steps && t->x == ATLAS_WORLD_WIDTH-1);
    AtlasRoam_Attach(&pool,&key,t->x,t->y);
    assert(AtlasRoam_Find(&pool,&key) == t && t->live);
    for (int i=0; i<9; i++) AtlasRoam_Record(t,i,0);
    assert(t->steps == 4);
    AtlasRoam_Record(t,100,0);
    assert(!t->steps);
    for (int i=1; i<ATLAS_TRACKS+10; i++)
    {
        struct AtlasActorSpawnKey fresh = Birth(i);
        AtlasRoam_Attach(&pool,&fresh,i,0);
        AtlasRoam_Find(&pool,&fresh)->live = FALSE;
    }
    assert(AtlasRoam_Find(&pool,&key) == t && t->species == key.species);
    assert(AtlasRoam_Find(&pool,&other));
    struct AtlasActorSpawnKey evicted = Birth(1);
    assert(!AtlasRoam_Find(&pool,&evicted));
    struct AtlasActorSpawnKey rebuilt=AtlasRoam_Key(&pool,t);
    assert(AtlasActor_SpawnKeyEquals(&key,&rebuilt));
    rebuilt.generationVersion++;
    assert(!AtlasRoam_Attach(&pool,&rebuilt,0,0));
    key.worldSeed++;
    assert(!AtlasRoam_Attach(&pool,&key,0,0));
    assert(!AtlasRoam_Find(&pool,&key));
    puts("PASS roaming seam, culling, occupied path, faint pause, trail bound and eviction");
}
