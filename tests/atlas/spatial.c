// Compare production queries to the original all-slot iterator. Both
// versions see the same frame layout and use the same perception rules.
#include "global.h"
#include "atlas_social.h"
#include <assert.h>
#include <stdio.h>
#include <stdlib.h>
#if ATLAS_INDEX_SOCIAL
#undef ATLAS_INDEX_SOCIAL
#define ATLAS_INDEX_SOCIAL 0
#define AtlasSocial_Observe LinearObserve
#define AtlasSocial_Audience LinearAudience
#include "../../src/atlas_social.c"
#undef AtlasSocial_Observe
#undef AtlasSocial_Audience

enum { COUNT = ATLAS_ACTOR_ROSTER_CAPACITY };

static bool Obstacle(int x, int y, void *context)
{
    unsigned *trace = context;
    *trace = *trace*31u + (unsigned)(x+8*y);
    return x == 2 && y == 0;
}

static void Compare(struct AtlasSocialFrame *frame, struct AtlasRelations *actual,
                    struct AtlasRelations *reference)
{
    AtlasSocial_Index(frame);
    for (unsigned i=0; i<COUNT; i++)
    {
        unsigned a=1, b=1;
        AtlasSocial_Observe(frame,i,actual,Obstacle,&a);
        LinearObserve(frame,i,reference,Obstacle,&b);
        assert(a==b);
        assert(memcmp(actual,reference,sizeof(*actual))==0);
        u32 listeners[COUNT], expected[COUNT];
        AtlasSocial_Audience(frame,i,actual,listeners);
        LinearAudience(frame,i,reference,expected);
        assert(memcmp(listeners,expected,sizeof(expected))==0);
    }
}

static void Boundaries(void)
{
    struct AtlasSocialFrame f={0};
    const int points[]={-32768,-32767,-65,-64,-63,-9,-8,-7,-1,0,1,7,8,9,63,64,65,32766,32767};
    unsigned length=sizeof(points)/sizeof(points[0]);
    for (unsigned offset=0; offset<length; offset++)
    {
        for (unsigned i=0; i<COUNT; i++)
            f.actors[i]=(struct AtlasSocialActor){
                .x=points[(i+offset)%length],.y=points[(i*7+offset)%length],.generation=i+1};
        AtlasSocial_Index(&f);
        for (unsigned i=0; i<COUNT; i++)
        {
            const struct AtlasSocialActor *a=&f.actors[i];
            for (int radius=0; radius<=9; radius++)
            {
                u64 mask=AtlasNearby_Query(&f.nearby,a->x,a->y,radius);
                for (unsigned j=0; j<COUNT; j++)
                {
                    const struct AtlasSocialActor *b=&f.actors[j];
                    if (abs(a->x-b->x)+abs(a->y-b->y)<=radius)
                        assert(mask & ((u64)1<<j));
                }
            }
        }
    }
}

static void Moving(void)
{
    struct AtlasSocialFrame f={0};
    struct AtlasRelations actual={0}, reference={0};
    for (unsigned tick=0; tick<240; tick++)
    {
        for (unsigned i=0; i<COUNT; i++)
        {
            // Begin crowded, separate beyond memory expiry, then bring
            // actors back through overlapping cells in a different order.
            int x=(int)(i%5)-2, y=(int)(i/5)%4-2;
            if (tick>=30 && tick<120) x=(int)i*24;
            if (tick>=120) x=(int)((tick+i*13)%32)-16;
            if (tick==130 && i%4==0)
            {
                AtlasRelations_Forget(&actual,i);
                AtlasRelations_Forget(&reference,i);
            }
            f.actors[i]=(struct AtlasSocialActor){
                .generation=(tick==130 && i%4==0) ? 0 : i+1+(tick>130 && i%4==0 ? COUNT : 0),
                .x=x,.y=y,.facingX=i%2 ? 1 : -1,
                .busy=(i+tick)%17==0,.distracted=(i+tick)%19==0};
        }
        if (tick==30)
        {
            *AtlasRelations_Write(&actual,0,1)=(struct Relation){.wary=9};
            *AtlasRelations_Write(&reference,0,1)=(struct Relation){.wary=9};
        }
        Compare(&f,&actual,&reference);
        if (tick==30)
        {
            const struct AtlasSocialActor *a=&f.actors[0];
            assert(!(AtlasNearby_Query(&f.nearby,a->x,a->y,4) & 2));
            assert(AtlasRelations_Read(&actual,0,1)->wary==8);
        }
        if (tick==113) assert(!AtlasRelations_Find(&actual,0,1));
    }
}

// Count candidate visits, including grid aliases. This is not CPU timing.
static void Measure(unsigned spacing)
{
    struct AtlasSocialFrame f={0};
    unsigned visits=0;
    for (unsigned i=0;i<COUNT;i++)
        f.actors[i]=(struct AtlasSocialActor){.generation=i+1,.x=(i%8)*spacing,.y=(i/8)*spacing};
    AtlasSocial_Index(&f);
    for (unsigned i=0;i<COUNT;i++)
    {
        const struct AtlasSocialActor *a=&f.actors[i];
        u64 mask=AtlasNearby_Query(&f.nearby,a->x,a->y,5);
        mask &= ~((u64)1<<i);
        visits+=__builtin_popcountll(mask);
    }
    assert(visits<=COUNT*(COUNT-1));
    if (spacing==6) assert(visits<COUNT*(COUNT-1)/2);
    printf("%u actors, %u tile spacing, %u / %u hearing candidates, %zu index bytes\n",
           COUNT,spacing,visits,COUNT*(COUNT-1),sizeof(f.nearby));
}

void CheckSpatial(void)
{
    Boundaries();
    Moving();
    Measure(1);
    Measure(3);
    Measure(6);
    puts("PASS spatial queries, moving observers, sight traces, social memory and audiences");
}
#else
void CheckSpatial(void) {}
#endif
