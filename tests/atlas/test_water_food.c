#include "global.h"
#include "atlas_water_food.h"
#include "atlas_plan.h"
#include <assert.h>
#include <stdio.h>

static const u8 sKinds[]={ATLAS_WATER_FOOD_ALGAE,ATLAS_WATER_FOOD_PLANKTON,ATLAS_WATER_FOOD_INVERTEBRATES};
static const unsigned sGrowth[]={600,300,900};

static void Regrowth(struct AtlasWaterFood *pool)
{
    for (unsigned i=0; i<3; i++)
    {
        s32 x;
        for (x=0; x<4096; x++)
            if (AtlasWaterFood_Kind(pool,x,0,ATLAS_LAYER_UNDERWATER,3)==sKinds[i]) break;
        assert(x<4096);
        assert(AtlasWaterFood_Pick(pool,x,0,ATLAS_LAYER_UNDERWATER,3,sKinds[i],FALSE));
        assert(!AtlasWaterFood_Pick(pool,x,0,ATLAS_LAYER_UNDERWATER,3,sKinds[i],FALSE));
        AtlasWaterFood_Tick(pool,0);
        assert(!AtlasWaterFood_Available(pool,x,0,ATLAS_LAYER_UNDERWATER,3,sKinds[i],FALSE));
        AtlasWaterFood_Tick(pool,sGrowth[i]-1);
        assert(!AtlasWaterFood_Available(pool,x,0,ATLAS_LAYER_UNDERWATER,3,sKinds[i],FALSE));
        AtlasWaterFood_Tick(pool,1);
        assert(AtlasWaterFood_Available(pool,x,0,ATLAS_LAYER_UNDERWATER,3,sKinds[i],FALSE));
    }
}

int main(void)
{
    enum { ALL = 7, MAX_DEPTH = 6 + ATLAS_PLAN_SEA*ATLAS_PLAN_SEA/2 };
    struct AtlasWaterFood pool={0}, differentSeed={0}, differentVersion={0};
    AtlasWaterFood_SetWorld(&pool,0x12345678u,34);
    AtlasWaterFood_SetWorld(&differentSeed,pool.seed+1,34);
    AtlasWaterFood_SetWorld(&differentVersion,pool.seed,33);
    s32 sites[9];
    unsigned count=0, kindSeen=0, midSeen=0, deepSeen=0, seedsDiffer=0, versionsDiffer=0;
    for (s32 x=0; x<4096; x++)
    {
        bool8 candidate=AtlasWaterFood_Candidate(&pool,x,0,ATLAS_LAYER_UNDERWATER);
        assert(candidate==AtlasWaterFood_Candidate(&pool,x+ATLAS_WORLD_WIDTH,0,ATLAS_LAYER_UNDERWATER));
        assert(candidate==AtlasWaterFood_Candidate(&pool,x-ATLAS_WORLD_WIDTH,0,ATLAS_LAYER_UNDERWATER));
        assert(!AtlasWaterFood_Candidate(&pool,x,0,ATLAS_LAYER_SURFACE));
        assert(!AtlasWaterFood_Candidate(&pool,x,0,ATLAS_LAYER_COUNT));
        seedsDiffer+=candidate!=AtlasWaterFood_Candidate(&differentSeed,x,0,ATLAS_LAYER_UNDERWATER);
        versionsDiffer+=candidate!=AtlasWaterFood_Candidate(&differentVersion,x,0,ATLAS_LAYER_UNDERWATER);
        if (!candidate) continue;
        u8 kind=AtlasWaterFood_Kind(&pool,x,0,ATLAS_LAYER_UNDERWATER,3);
        kindSeen|=kind;
        midSeen|=AtlasWaterFood_Kind(&pool,x,0,ATLAS_LAYER_UNDERWATER,9);
        u8 deep=AtlasWaterFood_Kind(&pool,x,0,ATLAS_LAYER_UNDERWATER,31);
        deepSeen|=deep;
        assert(kind && !(kind&(kind-1)));
        assert(!AtlasWaterFood_Kind(&pool,x,0,ATLAS_LAYER_UNDERWATER,2));
        assert(deep!=ATLAS_WATER_FOOD_ALGAE);
        assert(AtlasWaterFood_Kind(&pool,x,0,ATLAS_LAYER_UNDERWATER,MAX_DEPTH)==deep);
        assert(!AtlasWaterFood_Kind(&pool,x,0,ATLAS_LAYER_UNDERWATER,MAX_DEPTH+1));
        if (count<9) sites[count++]=x;
    }
    assert(count==9 && kindSeen==ALL && midSeen==ALL && deepSeen==(ALL^ATLAS_WATER_FOOD_ALGAE));
    assert(seedsDiffer && versionsDiffer);
    assert(!AtlasWaterFood_Candidate(&pool,0,ATLAS_WORLD_HALF_HEIGHT,ATLAS_LAYER_UNDERWATER));
    assert(!AtlasWaterFood_Candidate(&pool,0,-ATLAS_WORLD_HALF_HEIGHT-1,ATLAS_LAYER_UNDERWATER));
    assert(!AtlasWaterFood_Pick(&pool,sites[0],0,ATLAS_LAYER_SURFACE,3,ALL,FALSE));
    assert(!AtlasWaterFood_Pick(&pool,sites[0],0,ATLAS_LAYER_UNDERWATER,0,ALL,FALSE));
    assert(!AtlasWaterFood_Pick(&pool,sites[0],0,ATLAS_LAYER_UNDERWATER,3,0,FALSE));
    assert(!AtlasWaterFood_Pick(NULL,sites[0],0,ATLAS_LAYER_UNDERWATER,3,ALL,FALSE));
    Regrowth(&pool);

    for (unsigned i=0; i<6; i++)
    {
        u8 kind=AtlasWaterFood_Kind(&pool,sites[i],0,ATLAS_LAYER_UNDERWATER,3);
        assert(!AtlasWaterFood_Pick(&pool,sites[i],0,ATLAS_LAYER_UNDERWATER,3,ALL^kind,TRUE));
        assert(AtlasWaterFood_Available(&pool,sites[i],0,ATLAS_LAYER_UNDERWATER,3,ALL,TRUE));
        assert(AtlasWaterFood_Pick(&pool,sites[i],0,ATLAS_LAYER_UNDERWATER,3,ALL,TRUE));
        // Same site, different depth classification and a longitude alias.
        assert(!AtlasWaterFood_Pick(&pool,sites[i]+ATLAS_WORLD_WIDTH,0,ATLAS_LAYER_UNDERWATER,31,ALL,FALSE));
    }
    assert(!AtlasWaterFood_Available(&pool,sites[6],0,ATLAS_LAYER_UNDERWATER,3,ALL,TRUE));
    assert(AtlasWaterFood_Pick(&pool,sites[6],0,ATLAS_LAYER_UNDERWATER,3,ALL,FALSE));
    assert(AtlasWaterFood_Pick(&pool,sites[7],0,ATLAS_LAYER_UNDERWATER,3,ALL,FALSE));
    assert(!AtlasWaterFood_Pick(&pool,sites[8],0,ATLAS_LAYER_UNDERWATER,3,ALL,FALSE));
    AtlasWaterFood_SetWorld(&pool,pool.seed,pool.version);
    assert(!AtlasWaterFood_Available(&pool,sites[0],0,ATLAS_LAYER_UNDERWATER,3,ALL,FALSE));
    AtlasWaterFood_Tick(&pool,299);
    assert(!AtlasWaterFood_Pick(&pool,sites[0],0,ATLAS_LAYER_UNDERWATER,3,ALL,FALSE));
    AtlasWaterFood_Tick(&pool,0xffffffffu);
    assert(AtlasWaterFood_Available(&pool,sites[8],0,ATLAS_LAYER_UNDERWATER,3,ALL,TRUE));
    assert(AtlasWaterFood_Pick(&pool,sites[8],0,ATLAS_LAYER_UNDERWATER,3,ALL,TRUE));
    AtlasWaterFood_SetWorld(&pool,pool.seed+1,34);
    for (unsigned i=0; i<8; i++) assert(!pool.sites[i].remaining);
    AtlasWaterFood_SetWorld(&pool,pool.seed,0);
    assert(!AtlasWaterFood_Candidate(&pool,sites[0],0,ATLAS_LAYER_UNDERWATER));
    puts("PASS deterministic bounded underwater food, depth and diet gates, depletion, reserves and exact regrowth");
    return 0;
}
