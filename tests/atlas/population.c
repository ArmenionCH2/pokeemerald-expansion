// Host-only saturation test. Every actor broadcasts to every other actor.
#include "global.h"
#include "atlas_calls.h"
#include "atlas_social.h"
#include "atlas_roam.h"
#include "atlas_relations.h"
#include "atlas_schedule.h"
#include <assert.h>
#include <stdio.h>

enum { N = ATLAS_ACTOR_ROSTER_CAPACITY };

static struct AtlasActorHandle Actor(unsigned slot)
{
    return (struct AtlasActorHandle){.slot=slot, .generation=slot+1};
}

static bool Wall(int x, int y, void *context)
{
    return *(bool *)context && (x == 1 || x == -1) && y == 0;
}

// No native objects. Pairs face each other in separate lanes. An odd
// population leaves one observer alone at the end of the last lane.
static void CheckNeighbors(void)
{
    struct AtlasSocialFrame frame = {0};
    struct AtlasRelations memory = {0};
    struct AtlasCalls calls = {0};
    u32 audience[N];
    bool wall = true;
    for (unsigned i = 0; i < N; i++)
        frame.actors[i] = (struct AtlasSocialActor){
            .generation=i+1, .x=(i&1) ? 2 : 0, .y=8*(i/2), .facingX=(i&1) ? -1 : 1,
        };
    AtlasSocial_Index(&frame);
    for (unsigned tick = 0; tick < 2*FAMILIAR*ATLAS_SCHEDULE_TICKS; tick++)
    {
        wall = tick < FAMILIAR*ATLAS_SCHEDULE_TICKS;
        for (unsigned i = 0; i < N; i++)
        {
            if (!AtlasSchedule_Due(tick%ATLAS_SCHEDULE_TICKS,i,N)) continue;
            AtlasSocial_Observe(&frame,i,&memory,Wall,&wall);
            if (wall) assert(!AtlasRelations_Read(&memory,i,i^1)->calm);
        }
    }
    for (unsigned i = 0; i < N; i++)
    {
        AtlasSocial_Audience(&frame,i,&memory,audience);
        for (unsigned j = 0; j < N; j++)
            assert(audience[j] == (j == (i^1) ? j+1 : 0));
        AtlasCalls_Send(&calls,Actor(i),ATLAS_CALL_ALARM,36,audience);
    }
    for (unsigned i = 0; i < N; i++)
        for (unsigned j = 0; j < N; j++)
            assert(AtlasCalls_Receive(&calls,Actor(i),Actor(j),ATLAS_CALL_ALARM)
                   == (j == (i^1) ? 36 : 0));

    frame.actors[1].x = 5;
    AtlasSocial_Index(&frame);
    AtlasSocial_Audience(&frame,0,&memory,audience);
    assert(audience[1] == 2);
    frame.actors[1].x++;
    AtlasSocial_Index(&frame);
    AtlasSocial_Audience(&frame,0,&memory,audience);
    assert(!audience[1]);
    frame.actors[1].x = 2;
    frame.actors[1].generation = 0;
    AtlasSocial_Index(&frame);
    AtlasSocial_Audience(&frame,0,&memory,audience);
    assert(!audience[1]);
    AtlasRelations_Forget(&memory,1);
    frame.actors[1].generation = 99;
    AtlasSocial_Index(&frame);
    AtlasSocial_Audience(&frame,0,&memory,audience);
    assert(!audience[1]);
    printf("%u sprite-free pairs passed sight, recognition and hearing checks\n", N/2);
}

#if ATLAS_ACTOR_ROSTER_CAPACITY == 50
// Host-only combined workload. The ROM uses all 50 tracks for movement
// and the small native roster for social decisions.
static bool8 OpenGround(const struct AtlasTrack *t, s32 x, s32 y, bool8 trail, void *context)
{
    assert(!trail && !context && (t->x!=x || t->y!=y));
    return TRUE;
}

static void LivingPopulation(void)
{
    struct AtlasRoam pool={0};
    struct AtlasSocialFrame frame={0};
    struct AtlasRelations memory={0};
    struct AtlasCalls calls={0};
    unsigned decisions=0, deliveries=0, moves=0, snapshots=0;
    bool wall=false;
    for (unsigned i=0;i<N;i++)
    {
        struct AtlasActorSpawnKey key;
        assert(AtlasActor_MakeSpawnKey(&key,17,(int)(i%10)*2-10,(i/10)*3,1+i,34));
        struct AtlasTrack *t=AtlasRoam_Attach(&pool,&key,key.worldX,key.worldY);
        assert(t);
        t->live=FALSE;
        frame.actors[i]=(struct AtlasSocialActor){.generation=i+1,
            .x=AtlasRoam_Delta(t->x,0),.y=t->y,.facingX=(i&1) ? -1 : 1};
    }
    for (unsigned tick=0;tick<3600;tick++)
    {
        struct AtlasTrack *t=AtlasRoam_Next(&pool);
        struct AtlasSocialActor *a=&frame.actors[t-pool.tracks];
        AtlasRoam_Step(&pool,t,TRUE,ATLAS_TRACKS,OpenGround,NULL);
        int x=AtlasRoam_Delta(t->x,0);
        bool moved=x!=a->x || t->y!=a->y;
        if (moved)
        {
            a->facingX=x-a->x;
            a->facingY=t->y-a->y;
            a->x=x;
            a->y=t->y;
            for (unsigned j=0;j<N;j++)
                if (a!=&frame.actors[j])
                    assert(a->x!=frame.actors[j].x || a->y!=frame.actors[j].y);
            moves++;
        }
        if (moved || !tick)
        {
            AtlasSocial_Index(&frame);
            snapshots++;
        }
        AtlasCalls_Tick(&calls);
        for (unsigned i=0;i<N;i++)
        {
            if (!AtlasSchedule_Due(tick%ATLAS_SCHEDULE_TICKS,i,N)) continue;
            AtlasSocial_Observe(&frame,i,&memory,Wall,&wall);
            decisions++;
            for (unsigned j=0;j<N;j++)
                if (AtlasCalls_Receive(&calls,Actor(j),Actor(i),ATLAS_CALL_ALARM)) deliveries++;
            if ((tick/ATLAS_SCHEDULE_TICKS)%10==9)
            {
                u32 audience[N];
                AtlasSocial_Audience(&frame,i,&memory,audience);
                AtlasCalls_Send(&calls,Actor(i),ATLAS_CALL_ALARM,36,audience);
            }
        }
    }
    assert(decisions==15000 && moves && snapshots==moves+1 && deliveries);
    printf("PASS moving population: %u snapshots, %u decisions, %u moves, %u alarm deliveries\n",
           snapshots,decisions,moves,deliveries);
}
#endif

void CheckSpatial(void);

int main(void)
{
#if ATLAS_ACTOR_ROSTER_CAPACITY == 50
    LivingPopulation();
#endif
    CheckSpatial();
    CheckNeighbors();
    struct AtlasCalls calls = {0};
    struct AtlasRelations memory = {0};
    u32 audience[N];
    unsigned received = 0;
    for (unsigned i=0; i<N; i++) audience[i]=i+1;
    for (unsigned round=0; round<50; round++)
    {
        for (unsigned i=0; i<N; i++)
            AtlasCalls_Send(&calls,Actor(i),ATLAS_CALL_ALARM,36,audience);
        for (unsigned phase=0; phase<ATLAS_SCHEDULE_TICKS; phase++)
        {
            AtlasCalls_Tick(&calls);
            for (unsigned i=0; i<N; i++)
            {
                if (!AtlasSchedule_Due(phase,i,N)) continue;
                for (unsigned j=0; j<N; j++)
                {
                    if (i==j) continue;
                    assert(AtlasCalls_Receive(&calls,Actor(j),Actor(i),ATLAS_CALL_ALARM)==35-phase);
                    assert(!AtlasCalls_Receive(&calls,Actor(j),Actor(i),ATLAS_CALL_ALARM));
                    received++;
                    struct Relation *r=AtlasRelations_Write(&memory,i,j);
                    assert(r);
                    r->wary=MEMORY_TURNS;
                    assert(AtlasRelations_Read(&memory,i,j)->wary==MEMORY_TURNS);
                }
            }
        }
    }
    assert(received==50*N*(N-1));
    printf("%d slots, %u deliveries, %zu call bytes, %zu relationship bytes\n",
           N,received,sizeof(calls),sizeof(memory));
}
