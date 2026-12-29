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

// Independently replay the historical selector. Neither new layer
// identity nor floating food may change a single old underwater draw.
static u32 LegacyHash(u32 seed,unsigned version,s32 x,s32 y)
{
    x%=ATLAS_WORLD_WIDTH;
    if(x<0)x+=ATLAS_WORLD_WIDTH;
    u32 h=seed ^ (u32)x*0x9E3779B1u ^ (u32)y*0x85EBCA77u
        ^ (u32)version*0xC2B2AE35u ^ 0x3D1AD8CFu;
    h=(h^(h>>16))*0x7FEB352Du;
    h=(h^(h>>15))*0x846CA68Bu;
    return h^(h>>16);
}
static unsigned LegacyKind(u32 h,unsigned depth)
{
    if((h&15) || depth<3 || depth>6+ATLAS_PLAN_SEA*ATLAS_PLAN_SEA/2)return 0;
    unsigned roll=(h>>4)&7;
    if(depth<=8)return roll<4 ? 1 : roll<6 ? 2 : 4;
    if(depth<=30)return roll<2 ? 1 : roll<5 ? 2 : 4;
    return roll<3 ? 2 : 4;
}

static void Surface(void)
{
    enum { SURFACE=ATLAS_LAYER_SURFACE, UNDER=ATLAS_LAYER_UNDERWATER, ALL=7,
           MAX_DEPTH=6+ATLAS_PLAN_SEA*ATLAS_PLAN_SEA/2 };
    const unsigned versions[]={1,34,53,54,55}, depths[]={0,1,2,3,8,9,30,31,MAX_DEPTH,MAX_DEPTH+1};
    struct AtlasWaterFood p={0},before;
    unsigned oldChecks=0,newChecks=0,found=0,layerDifferences=0;
    unsigned kindSeen=0;
    s32 same=-1,sites[9];unsigned layers[9],used=0;
    for(unsigned v=0;v<sizeof(versions)/sizeof(*versions);v++)
      for(unsigned seed=0;seed<3;seed++)
      {
        AtlasWaterFood_SetWorld(&p,seed*0xb5u,versions[v]);
        for(int n=-512;n<512;n++)
        {
            s32 x=n*7931,y=-140+n;
            u32 hash=LegacyHash(p.seed,p.version,x,y);
            bool8 under=!(hash&15);
            assert(under==AtlasWaterFood_Candidate(&p,x,y,UNDER));
            bool8 surface=AtlasWaterFood_Candidate(&p,x,y,SURFACE);
            if(versions[v]<54)assert(!surface);
            else {found+=surface;layerDifferences+=(surface!=under);}
            for(unsigned d=0;d<sizeof(depths)/sizeof(*depths);d++)
            {
                unsigned depth=depths[d];
                unsigned old=LegacyKind(hash,depth);
                assert(old==AtlasWaterFood_Kind(&p,x,y,UNDER,depth));
                assert(old==AtlasWaterFood_Kind(&p,x+ATLAS_WORLD_WIDTH,y,UNDER,depth));
                oldChecks+=2;
                unsigned kind=AtlasWaterFood_Kind(&p,x,y,SURFACE,depth);
                assert((kind!=0)==(surface && depth>0 && depth<=MAX_DEPTH));
                assert(kind!=ATLAS_WATER_FOOD_INVERTEBRATES);
                assert(!kind || kind==ATLAS_WATER_FOOD_ALGAE || kind==ATLAS_WATER_FOOD_PLANKTON);
                assert(kind==AtlasWaterFood_Kind(&p,x-ATLAS_WORLD_WIDTH,y,SURFACE,depth));
                newChecks+=2;kindSeen|=kind;
            }
        }
      }
    assert(found>250 && found<550 && layerDifferences>0 && kindSeen==3);
    AtlasWaterFood_SetWorld(&p,17,54);
    for(s32 x=0;x<100000;x++)
    {
        unsigned s=AtlasWaterFood_Kind(&p,x,0,SURFACE,1);
        unsigned u=AtlasWaterFood_Kind(&p,x,0,UNDER,3);
        if(s==2 && u==1 && same<0)same=x;
        unsigned layer=used&1 ? SURFACE : UNDER;
        if(used<9 && (layer==SURFACE?s:u))
        {
            sites[used]=x;layers[used++]=layer;
        }
        if(used==9 && same>=0)break;
    }
    assert(same>=0 && used==9);
    assert(!AtlasWaterFood_Candidate(&p,same,0,ATLAS_LAYER_COUNT));
    assert(!AtlasWaterFood_Candidate(&p,same,ATLAS_WORLD_HALF_HEIGHT,SURFACE));
    assert(!AtlasWaterFood_Candidate(&p,same,-ATLAS_WORLD_HALF_HEIGHT-1,SURFACE));
    assert(!AtlasWaterFood_Pick(&p,same,0,SURFACE,1,ATLAS_WATER_FOOD_INVERTEBRATES,FALSE));
    assert(!AtlasWaterFood_Pick(&p,same,0,SURFACE,0,ALL,FALSE));
    assert(!AtlasWaterFood_Pick(&p,same,0,SURFACE,MAX_DEPTH+1,ALL,TRUE));
    assert(!AtlasWaterFood_Pick(NULL,same,0,SURFACE,1,ALL,FALSE));
    assert(AtlasWaterFood_Pick(&p,same,0,SURFACE,1,2,FALSE));
    assert(p.sites[0].x==same && p.sites[0].layer==SURFACE && p.sites[0].remaining==300);
    // Same longitude alias, coordinate, different medium. Both stocks
    // deplete independently; changing classification cannot revive one.
    assert(AtlasWaterFood_Pick(&p,same+ATLAS_WORLD_WIDTH,0,UNDER,3,1,FALSE));
    assert(p.sites[1].x==same && p.sites[1].layer==UNDER && p.sites[1].remaining==600);
    assert(!AtlasWaterFood_Available(&p,same-ATLAS_WORLD_WIDTH,0,SURFACE,MAX_DEPTH,ALL,FALSE));
    assert(!AtlasWaterFood_Pick(&p,same,0,UNDER,31,ALL,FALSE));
    AtlasWaterFood_Tick(&p,299);
    assert(!AtlasWaterFood_Available(&p,same,0,SURFACE,4,ALL,TRUE));
    AtlasWaterFood_SetWorld(&p,17,54);
    AtlasWaterFood_Tick(&p,1);
    assert(AtlasWaterFood_Available(&p,same,0,SURFACE,4,2,TRUE));
    assert(!AtlasWaterFood_Available(&p,same,0,UNDER,3,ALL,TRUE));
    assert(AtlasWaterFood_Pick(&p,same,0,SURFACE,4,ALL,TRUE));
    AtlasWaterFood_Tick(&p,300);
    assert(AtlasWaterFood_Available(&p,same,0,UNDER,3,ALL,TRUE));
    assert(AtlasWaterFood_Available(&p,same,0,SURFACE,4,ALL,TRUE));
    // Shared capacity across the two layers. No active countdown may
    // be evicted, including via a competing layer or remote consumer.
    for(unsigned i=0;i<8;i++)
    {
        unsigned layer=layers[i];
        assert(!AtlasWaterFood_Pick(&p,sites[i],0,layer,3,0,FALSE));
        if(i>=6)assert(!AtlasWaterFood_Pick(&p,sites[i],0,layer,3,ALL,TRUE));
        assert(AtlasWaterFood_Pick(&p,sites[i],0,layer,3,ALL,i<6));
        assert(!AtlasWaterFood_Pick(&p,sites[i]+ATLAS_WORLD_WIDTH,0,layer,3,ALL,FALSE));
    }
    before=p;
    assert(!AtlasWaterFood_Pick(&p,sites[8],0,layers[8],3,ALL,FALSE));
    assert(!memcmp(&before,&p,sizeof p));
    AtlasWaterFood_Tick(&p,900);
    assert(AtlasWaterFood_Pick(&p,sites[8],0,layers[8],3,ALL,TRUE));
    AtlasWaterFood_SetWorld(&p,17,53);
    for(unsigned i=0;i<8;i++)assert(!p.sites[i].remaining);
    assert(!AtlasWaterFood_Candidate(&p,same,0,SURFACE));
    printf("PASS %u historical underwater and %u floating surface checks; independent same-coordinate layers, exact mixed countdowns and 6+2 shared capacity\n",oldChecks,newChecks);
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
    Surface();
    return 0;
}
