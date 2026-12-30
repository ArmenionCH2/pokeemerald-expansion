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
    assert(pool.count==50 && sizeof(pool)==1260);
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

static void RideEast(struct AtlasRoam *p,struct AtlasTrack *t,unsigned n)
{
    assert(AtlasRoam_ExcursionBegin(p,t));
    for (unsigned i=0;i<n;i++) assert(AtlasRoam_ExcursionMove(p,t,t->x+1,t->y));
    assert(AtlasRoam_ExcursionRelease(p,t,t->x,t->y));
}

static void CheckDiveRetirement(void)
{
    struct AtlasRoam pool={0};
    struct AtlasActorSpawnKey surface=Birth(1234),deep=surface;
    deep.layer=ATLAS_LAYER_UNDERWATER;
    struct AtlasTrack *a=AtlasRoam_Attach(&pool,&surface,1234,0);
    struct AtlasTrack *b=AtlasRoam_Attach(&pool,&deep,1234,0);
    assert(a && b && a!=b && pool.count==2);
    struct AtlasTrack original=*a;
    assert(AtlasRoam_ExcursionBegin(&pool,b));
    // The carrier rides only in its original layer, even if the same
    // longitude has an independent surface individual.
    for (unsigned i=0;i<12;i++)
        assert(AtlasRoam_ExcursionMove(&pool,b,b->x+1,b->y));
    assert(b->x==1246 && AtlasRoam_ExcursionActive(&pool,b));
    assert(AtlasRoam_OccupiedLayer(&pool,1246,0,ATLAS_LAYER_UNDERWATER));
    assert(!AtlasRoam_OccupiedLayer(&pool,1246,0,ATLAS_LAYER_SURFACE));
    // Emergency surfacing retires at the last completed tile, not a
    // claimed destination. No new surface identity, no duplicate.
    assert(AtlasRoam_ExcursionRelease(&pool,b,b->x,b->y));b->live=FALSE;
    assert(!AtlasRoam_ExcursionActive(&pool,b) && AtlasRoam_ExcursionTracked(&pool,b));
    assert(!memcmp(a,&original,sizeof(*a)));
    assert(AtlasRoam_Find(&pool,&surface)==a && AtlasRoam_Find(&pool,&deep)==b);
    assert(!AtlasRoam_NearLayer(&pool,1246,0,ATLAS_LAYER_SURFACE));
    assert(AtlasRoam_NearLayer(&pool,1249,0,ATLAS_LAYER_UNDERWATER)==b);
    assert(!AtlasRoam_CanAttach(&pool,&deep,1234,0));
    assert(AtlasRoam_Attach(&pool,&deep,1246,0)==b);
    assert(pool.count==2);
    puts("PASS submerged excursion retirement preserves exact independent layers and last committed identity");
}

static void CheckExcursions(void)
{
    struct AtlasRoam p={0};
    struct AtlasActorSpawnKey key=Birth(-9),other=Birth(94);
    struct AtlasTrack *a=AtlasRoam_Attach(&p,&key,key.worldX,0),
                      *b=AtlasRoam_Attach(&p,&other,other.worldX,0);
    assert(a && b && AtlasRoam_ExcursionAvailable(&p,a));
    AtlasRoam_Record(a,a->x+1,0);
    assert(a->steps==1);
    struct AtlasRoam original=p;
    assert(AtlasRoam_ExcursionBegin(&p,a));
    assert(AtlasRoam_ExcursionTracked(&p,a) && AtlasRoam_ExcursionActive(&p,a));
    assert(!AtlasRoam_ExcursionBegin(&p,b) && !AtlasRoam_ExcursionAvailable(&p,b));
    assert(!AtlasRoam_CanAttach(&p,&key,a->x,0));
    assert(AtlasRoam_ExcursionCancel(&p,a));
    assert(!memcmp(&p,&original,sizeof(p)));

    assert(AtlasRoam_ExcursionBegin(&p,a));
    // Invalid steps cannot move the resident, consume its reservation, or
    // attach a replacement if a synchronous owner temporarily drops live.
    struct AtlasRoam reserved=p;
    assert(!AtlasRoam_ExcursionMove(&p,a,a->x+2,0));
    assert(!AtlasRoam_ExcursionMove(&p,a,a->x+1,1));
    assert(!AtlasRoam_ExcursionMove(&p,a,INT32_MIN,INT32_MIN));
    assert(!memcmp(&p,&reserved,sizeof(p)));
    a->live=FALSE;
    assert(!AtlasRoam_ExcursionMove(&p,a,a->x+1,0));
    assert(!AtlasRoam_Near(&p,a->x+3,0));
    bool8 open=TRUE;
    AtlasRoam_Step(&p,a,TRUE,180,Permit,&open);
    a->live=TRUE;
    assert(!memcmp(&p,&reserved,sizeof(p)));
    for (unsigned i=0;i<48;i++)
        assert(AtlasRoam_ExcursionMove(&p,a,a->x+1,0) && !a->steps && !a->trail);
    assert(a->x==40 && !AtlasRoam_ExcursionCancel(&p,a));
    assert(!AtlasRoam_ExcursionRelease(&p,a,a->x+2,0));
    assert(AtlasRoam_ExcursionRelease(&p,a,a->x,1));
    assert(a->x==40 && a->y==1 && !a->steps && !a->trail);
    assert(!AtlasRoam_ExcursionActive(&p,a) && AtlasRoam_ExcursionTracked(&p,a));
    assert(AtlasRoam_Find(&p,&key)==a);
    struct AtlasActorSpawnKey actual=AtlasRoam_Key(&p,a);
    assert(AtlasActor_SpawnKeyEquals(&actual,&key));
    assert(!AtlasRoam_CanAttach(&p,&key,key.worldX,key.worldY));
    assert(!AtlasRoam_CanAttach(&p,&key,a->x,a->y)); // still native owned
    assert(AtlasRoam_OccupiedLayer(&p,40,1,ATLAS_LAYER_SURFACE));
    assert(!AtlasRoam_OccupiedLayer(&p,key.worldX,key.worldY,ATLAS_LAYER_SURFACE));
    // Cancellation after re-reserving an already displaced resident retains
    // the original anchor and exact track state.
    struct AtlasRoam displaced=p;
    assert(AtlasRoam_ExcursionBegin(&p,a));
    assert(AtlasRoam_ExcursionCancel(&p,a));
    assert(!memcmp(&p,&displaced,sizeof(p)));
    a->live=FALSE;
    assert(AtlasRoam_CanAttach(&p,&key,a->x,a->y));
    assert(!AtlasRoam_Attach(&p,&key,key.worldX,key.worldY));
    assert(AtlasRoam_Near(&p,a->x+4,a->y)==a);
    assert(!AtlasRoam_Near(&p,key.worldX+3,key.worldY));
    assert(AtlasRoam_InRange(&p,a,46,1));assert(!AtlasRoam_InRange(&p,a,47,1));
    // A former ride is not proof of a traversable trail through unloaded
    // terrain; a detached relocated actor must not retrace it.
    for (unsigned i=0;i<200;i++) AtlasRoam_Step(&p,a,TRUE,180,Permit,NULL);
    assert(a->x==40 && a->y==1 && !a->steps);
    for (unsigned i=0;i<200;i++)
    {
        AtlasRoam_Step(&p,a,TRUE,180,Permit,&open);
        assert(AtlasRoam_ExcursionWithin(40,1,a->x,a->y,6));
        assert(AtlasRoam_Find(&p,&key)==a);
    }
    // Native normal local movement can leave the local radius briefly;
    // detached policy then permits only improvement toward new anchor.
    AtlasRoam_Record(a,49,1);assert(!a->steps);
    assert(AtlasRoam_InRange(&p,a,48,1));
    assert(!AtlasRoam_InRange(&p,a,50,1));
    assert(AtlasRoam_Attach(&p,&key,a->x,a->y)==a);
    assert(AtlasRoam_ExcursionBegin(&p,a));
    for (unsigned i=0;i<58;i++) assert(AtlasRoam_ExcursionMove(&p,a,a->x-1,a->y));
    assert(a->x==key.worldX);
    assert(AtlasRoam_ExcursionRelease(&p,a,a->x,0)); // near original home
    assert(!AtlasRoam_ExcursionTracked(&p,a));
    assert(AtlasActor_SpawnKeyEquals(&key,&actual));

    // Fill all four relocation anchors, preserve them indefinitely for this
    // session, and test the ordinary layer eviction floor under pressure.
    memset(&p,0,sizeof(p));
    struct AtlasActorSpawnKey keys[5];
    struct AtlasTrack *retained[4];
    for (unsigned i=0;i<5;i++)
    {
        keys[i]=Birth(1000+i*100);
        struct AtlasTrack *t=AtlasRoam_Attach(&p,&keys[i],keys[i].worldX,0);
        assert(t);
        if (i==4)
        {
            assert(!AtlasRoam_ExcursionAvailable(&p,t) && !AtlasRoam_ExcursionBegin(&p,t));
            t->live=FALSE;
        }
        else {retained[i]=t;RideEast(&p,t,20);t->live=FALSE;}
    }
    for (unsigned i=0;i<300;i++)
    {
        struct AtlasActorSpawnKey fresh;
        assert(AtlasActor_MakeSpawnKeyLayer(&fresh,7,5000+i*16,0,42,1,i%2));
        struct AtlasTrack *t=AtlasRoam_Attach(&p,&fresh,fresh.worldX,0);
        assert(t);t->live=FALSE;
        for (unsigned j=0;j<4;j++)
        {
            assert(AtlasRoam_Find(&p,&keys[j])==retained[j]);
            assert(AtlasRoam_ExcursionTracked(&p,retained[j]));
            assert(!AtlasRoam_CanAttach(&p,&keys[j],keys[j].worldX,0));
        }
    }
    assert(p.count==50);
    struct AtlasTrack *r=retained[0];
    assert(AtlasRoam_Attach(&p,&keys[0],r->x,r->y)==r);
    assert(AtlasRoam_ExcursionBegin(&p,r));
    assert(AtlasRoam_ExcursionMove(&p,r,r->x-1,r->y));
    assert(AtlasRoam_ExcursionRelease(&p,r,r->x,r->y)); // simulated abandon
    r->live=FALSE;
    assert(AtlasRoam_ExcursionTracked(&p,r));
    // Refuse native admission before external ownership commits if no
    // permitted track can be replaced. Four retained and 46 live records.
    for(unsigned i=0;i<p.count;i++) p.tracks[i].live=!AtlasRoam_ExcursionTracked(&p,&p.tracks[i]);
    struct AtlasActorSpawnKey fresh=Birth(30000);
    assert(!AtlasRoam_CanAttach(&p,&fresh,fresh.worldX,0) && !AtlasRoam_Attach(&p,&fresh,fresh.worldX,0));
    assert(AtlasRoam_Attach(&p,&keys[0],r->x,r->y)==r);
    assert(AtlasRoam_ExcursionBegin(&p,r));
    for(unsigned i=0;i<19;i++) assert(AtlasRoam_ExcursionMove(&p,r,r->x-1,0));
    assert(AtlasRoam_ExcursionRelease(&p,r,r->x,0) && !AtlasRoam_ExcursionTracked(&p,r));
    r->live=FALSE;
    assert(AtlasRoam_CanAttach(&p,&fresh,fresh.worldX,0));
    assert(AtlasRoam_Attach(&p,&fresh,fresh.worldX,0)==r);
    assert(!AtlasRoam_Find(&p,&keys[0]));
    for(unsigned i=1;i<4;i++) assert(AtlasRoam_Find(&p,&keys[i])==retained[i]);
    memset(&p,0,sizeof(p));assert(!AtlasRoam_Find(&p,&keys[1]));
    struct AtlasActorSpawnKey underwater=keys[0];underwater.layer=ATLAS_LAYER_UNDERWATER;
    r=AtlasRoam_Attach(&p,&underwater,underwater.worldX,0);
    assert(r && AtlasRoam_ExcursionAvailable(&p,r) && AtlasRoam_ExcursionBegin(&p,r));
    assert(AtlasRoam_ExcursionCancel(&p,r));
    r->layer=2;
    assert(!AtlasRoam_ExcursionAvailable(&p,r) && !AtlasRoam_ExcursionBegin(&p,r));
    puts("PASS four retained relocation anchors, immutable origin, no duplicate/eviction, transactional rollback, local wander, home return and bounded admission preflight");
}

static void CheckExcursionBoundary(void)
{
    unsigned checks=0;
    const s32 origins[]={0,1,ATLAS_WORLD_WIDTH-1,ATLAS_WORLD_WIDTH/2};
    const s32 latitudes[]={0,-ATLAS_WORLD_HALF_HEIGHT,ATLAS_WORLD_HALF_HEIGHT-1};
    for(unsigned i=0;i<sizeof(origins)/sizeof(*origins);i++)
    for(unsigned j=0;j<sizeof(latitudes)/sizeof(*latitudes);j++)
    for(int dx=-50;dx<=50;dx++)
    for(int dy=-50;dy<=50;dy++)
    {
        s32 x=origins[i]+dx,y=latitudes[j]+dy;
        bool8 expected=y>=-ATLAS_WORLD_HALF_HEIGHT && y<ATLAS_WORLD_HALF_HEIGHT && abs(dx)+abs(dy)<=48;
        assert(AtlasRoam_ExcursionWithin(origins[i],latitudes[j],x,y,48)==expected);
        checks++;
    }
    assert(!AtlasRoam_ExcursionWithin(0,INT32_MIN,0,0,48));
    assert(!AtlasRoam_ExcursionWithin(0,0,0,INT32_MAX,48));
    printf("PASS %u seam/pole/48-tile excursion boundary checks\n",checks);
}

static void CheckSpatialRelocation(void)
{
    struct AtlasRoam pool={0};
    struct AtlasActorSpawnKey key=Birth(ATLAS_WORLD_WIDTH-2);
    struct AtlasTrack *t=AtlasRoam_Attach(&pool,&key,key.worldX,0);
    struct AtlasActorSpawnKey other=Birth(4);
    assert(t && AtlasRoam_Attach(&pool,&other,4,0));
    assert(!AtlasRoam_SpatialCommit(&pool,t,1,0)); // no reservation
    assert(AtlasRoam_ExcursionBegin(&pool,t));
    struct AtlasRoam snapshot=pool;
    assert(!AtlasRoam_SpatialCommit(&pool,t,4,0)); // occupied
    assert(!AtlasRoam_SpatialCommit(&pool,t,-1,0)); // noncanonical
    assert(!AtlasRoam_SpatialCommit(&pool,t,100,0)); // beyond local envelope
    assert(!AtlasRoam_SpatialCommit(&pool,t,1,ATLAS_WORLD_HALF_HEIGHT));
    assert(!AtlasRoam_ExcursionMove(&pool,t,1,0)); // sky/ground still cardinal
    assert(!memcmp(&pool,&snapshot,sizeof(pool)));
    assert(AtlasRoam_ExcursionCancel(&pool,t));
    assert(!AtlasRoam_ExcursionTracked(&pool,t));
    assert(AtlasRoam_ExcursionBegin(&pool,t));
    assert(AtlasRoam_SpatialCommit(&pool,t,1,0));
    assert(!t->live && t->x==1 && t->y==0 && !t->trail && !t->steps);
    assert(AtlasRoam_ExcursionTracked(&pool,t) && !AtlasRoam_ExcursionActive(&pool,t));
    assert(!AtlasRoam_CanAttach(&pool,&key,key.worldX,key.worldY));
    assert(AtlasRoam_Find(&pool,&key)==t && AtlasRoam_CanAttach(&pool,&key,1,0));
    assert(AtlasRoam_Attach(&pool,&key,1,0)==t);
    AtlasRoam_SpatialArrived(&pool,t);
    assert(!AtlasRoam_ExcursionTracked(&pool,t));
    struct AtlasActorSpawnKey retained=AtlasRoam_Key(&pool,t);
    assert(AtlasActor_SpawnKeyEquals(&retained,&key));
    assert(AtlasRoam_ExcursionBegin(&pool,t) && AtlasRoam_SpatialCommit(&pool,t,20,0));
    assert(AtlasRoam_Attach(&pool,&key,20,0)==t);
    AtlasRoam_SpatialArrived(&pool,t);
    assert(AtlasRoam_ExcursionTracked(&pool,t)); // outlying territory retained
    memset(&pool,0,sizeof(pool));
    key.layer=ATLAS_LAYER_UNDERWATER;t=AtlasRoam_Attach(&pool,&key,key.worldX,0);
    assert(t && AtlasRoam_ExcursionBegin(&pool,t));
    assert(!AtlasRoam_SpatialCommit(&pool,t,1,0));
    assert(AtlasRoam_ExcursionCancel(&pool,t));
    puts("PASS spatial relocation reservation, wrap, occupied/out-of-range rejection, exact detached identity, no inferred trail and native re-admission");
}

static void CheckMealPhase(void)
{
    // Every resident slot and every nominal poll phase; time advances only
    // through actual scheduled active-field Next, not observation/pause.
    unsigned durations[]={1,24,72,144},checks=0;
    for(unsigned id=0;id<ATLAS_TRACKS;id++)
    for(unsigned phase=0;phase<ATLAS_TRACKS;phase++)
    for(unsigned d=0;d<sizeof(durations)/sizeof(durations[0]);d++) {
        struct AtlasRoam pool={.count=ATLAS_TRACKS,.phase=phase,.seed=7,.version=1};
        struct AtlasTrack *t=&pool.tracks[id];
        *t=(struct AtlasTrack){.homeX=16*id,.x=16*id,.species=42,.live=TRUE};
        unsigned rest=durations[d];
        AtlasRoam_NativeMealRest(&pool,t,rest);
        AtlasRoam_Next(&pool); // the real native scheduler finishes its tick
        assert(t->mealRest && AtlasRoam_MealRemaining(&pool,t)==rest);
        assert(AtlasRoam_MealRemaining(&pool,t)==rest); // pause/observation
        t->live=FALSE;
        for(unsigned elapsed=1;elapsed<=rest+ATLAS_TRACKS;elapsed++){
            if (AtlasRoam_Next(&pool)==t)
                AtlasRoam_Step(&pool,t,TRUE,ATLAS_TRACKS,Permit,NULL);
            assert(AtlasRoam_MealRemaining(&pool,t)==(elapsed<rest?rest-elapsed:0));
        }
        assert(!t->mealRest);checks++;
    }
    // Actual detached meal on its nominal poll and same-birth transfer at
    // every possible remaining tick, including past expiry.
    for(unsigned age=0;age<=ATLAS_DETACHED_MEAL_REST+ATLAS_TRACKS;age++){
        struct AtlasRoam p={0};struct AtlasActorSpawnKey k=Birth(8);
        struct AtlasTrack *t=AtlasRoam_Attach(&p,&k,8,0);assert(t);
        t->live=FALSE;assert(AtlasRoam_Next(&p)==t);
        AtlasRoam_DetachedMealRest(t);assert(t->wait==150 && t->mealRest);
        for(unsigned i=0;i<age;i++)if(AtlasRoam_Next(&p)==t)
            AtlasRoam_Step(&p,t,TRUE,ATLAS_TRACKS,Permit,NULL);
        unsigned remaining=age<150?150-age:0;
        assert(AtlasRoam_MealRemaining(&p,t)==remaining);
        unsigned previousWait=t->wait;
        assert(AtlasRoam_Attach(&p,&k,8,0)==t);
        if(remaining)assert(t->mealRest && t->wait==previousWait && AtlasRoam_MealRemaining(&p,t)==remaining);
        else assert(!t->mealRest && t->wait==ATLAS_RETRACE_TICKS);
        if(remaining){
            AtlasRoam_Record(t,9,0);assert(!t->mealRest && t->wait==ATLAS_RETRACE_TICKS);
        }
    }
    // Generic wait (even 150) is not meal memory. An evicted birth does
    // not confer a meal rest or deadline on an unrelated resident.
    struct AtlasRoam p={0};struct AtlasActorSpawnKey k=Birth(500);
    struct AtlasTrack *t=AtlasRoam_Attach(&p,&k,500,0);t->live=FALSE;t->wait=150;
    assert(AtlasRoam_Attach(&p,&k,500,0)==t && !t->mealRest && t->wait==ATLAS_RETRACE_TICKS);
    for(unsigned i=1;i<ATLAS_TRACKS;i++){
        struct AtlasActorSpawnKey a=Birth(500+16*i);assert(AtlasRoam_Attach(&p,&a,a.worldX,0));
    }
    t->live=FALSE;AtlasRoam_DetachedMealRest(t);
    struct AtlasActorSpawnKey other=Birth(20000);
    assert(AtlasRoam_Attach(&p,&other,20000,0)==t && !t->mealRest && t->wait==ATLAS_RETRACE_TICKS);
    assert(!AtlasRoam_Find(&p,&k));
    printf("PASS %u phase/slot/native-to-detached timelines; 201 detached returns, wrap/expiry/pause/move/replacement\n",checks);
}

int main(void)
{
    CheckMealPhase();
    CheckLayerPool();
    CheckExcursions();
    CheckDiveRetirement();
    CheckExcursionBoundary();
    CheckSpatialRelocation();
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
