/* Independently check Gen52's cache against fresh original Plan/Noise
 * interpolation. Include native source here to inspect exact cache bounds,
 * not to introduce a second production sampler. */
#include "../../src/atlas_plan.c"
#include "../../src/atlas_terrain.c"
#include <assert.h>
#include <stdio.h>

static unsigned sRawChecks,sRectChecks,sClearChecks,sWaveChecks;
static u32 sTestRandom=0x18A4721Bu;
static u32 Random52(void)
{
    sTestRandom^=sTestRandom<<13;
    sTestRandom^=sTestRandom>>17;
    sTestRandom^=sTestRandom<<5;
    return sTestRandom;
}

static s32 Wrap52(s32 x)
{
    x%=ATLAS_WORLD_WIDTH;
    return x<0?x+ATLAS_WORLD_WIDTH:x;
}

/* Direct, independent old Noise3 evaluator. No last-coordinate remainder
 * state, no use of sNoise; widened arithmetic computes true quantization
 * intervals including the actual short final longitude noise cell. */
static u32 ReferenceHash52(s32 x,s32 y)
{
    u32 h=gAtlasWorldSeed ^ 4u ^ (u32)x*0x9E3779B1u ^ (u32)y*0x85EBCA77u;
    h^=h>>16;h*=0x7FEB352Du;h^=h>>15;h*=0x846CA68Bu;
    return h^(h>>16);
}
static unsigned ReferenceSmooth52(unsigned f)
{
    return (f*f*(768-2*f))>>16;
}
static unsigned ReferenceNoise52(s32 x,s32 y)
{
    const s32 span=14000;
    s32 gx=x/span,gy=y/span;
    if(y%span<0)--gy;
    s32 x0=gx*span,x1=x0+span,y0=gy*span;
    if(x1>ATLAS_WORLD_WIDTH)x1=ATLAS_WORLD_WIDTH;
    s32 next=x1==ATLAS_WORLD_WIDTH?0:gx+1;
    unsigned fx=ReferenceSmooth52((u64)(x-x0)*256/(x1-x0));
    unsigned fy=ReferenceSmooth52((u64)(y-y0)*256/span);
    unsigned a=ReferenceHash52(gx,gy)&255,b=ReferenceHash52(next,gy)&255;
    unsigned c=ReferenceHash52(gx,gy+1)&255,d=ReferenceHash52(next,gy+1)&255;
    unsigned top=(a*(256-fx)+b*fx)>>8;
    unsigned bottom=(c*(256-fx)+d*fx)>>8;
    return (top*(256-fy)+bottom*fy)>>8;
}

/* SampleDetail is the historical uncached implementation; writing its
 * result to the normal cache at the same time avoids perturbing caller
 * state (or invalidating Gen52's revision) merely to check the oracle. */
static bool8 ReferenceRaw52(s32 x,s32 y,unsigned *sea)
{
    assert(x>=0 && x<ATLAS_WORLD_WIDTH);
    assert(y>=-ATLAS_WORLD_HALF_HEIGHT && y<ATLAS_WORLD_HALF_HEIGHT);
    SampleDetail(x,y,&sSample);
    sSampleValid=TRUE;
    if(sea)*sea=sSampleSeaContext;
    return !sSample.lake && (int)sSample.height+((int)ReferenceNoise52(x,y)-128)/16>=ATLAS_PLAN_SEA;
}
static void RawCheck52(s32 x,s32 y)
{
    x=Wrap52(x);
    struct BeachRaw52 a=*BeachRaw52(x,y);
    unsigned sea;
    assert(BeachContains52(&a,x,y));
    assert(a.dry==ReferenceRaw52(x,y,&sea));sRawChecks++;
    assert(a.seaContext==!!sea);
    assert(a.x0>=0 && a.x1<=ATLAS_WORLD_WIDTH);
    assert(a.y0>=-ATLAS_WORLD_HALF_HEIGHT && a.y1<=ATLAS_WORLD_HALF_HEIGHT);
    /* Check every corner and a midpoint of the exact stored rectangle.
     * These queries are deliberately unordered; the reference bypasses
     * both the Plan cache and all incremental noise arithmetic. */
    s32 corners[][2]={{a.x0,a.y0},{a.x1-1,a.y1-1},{a.x0,a.y1-1},
        {a.x1-1,a.y0},{a.x0+(a.x1-a.x0)/2,a.y0+(a.y1-a.y0)/2}};
    for(unsigned i=0;i<5;i++)
    {
        assert(a.dry==ReferenceRaw52(corners[i][0],corners[i][1],&sea));
        assert(a.seaContext==!!sea);sRectChecks++;
        const struct BeachRaw52 *hit=BeachRaw52(corners[i][0],corners[i][1]);
        assert(hit->dry==a.dry&&hit->seaContext==a.seaContext);
    }
}
static bool8 ReferenceCorner52(s32 x,s32 y)
{
    if(y<-ATLAS_WORLD_HALF_HEIGHT+16 || y>=ATLAS_WORLD_HALF_HEIGHT-16)return FALSE;
    x=Wrap52(x);
    if(!ReferenceRaw52(x,y,NULL))return FALSE;
    s32 wx,wy;
    AtlasCoast51_Warp(gAtlasWorldSeed,x,y,&wx,&wy);
    return ReferenceRaw52(wx,wy,NULL);
}
static bool8 ReferenceClear52(s32 x,s32 y,const struct AtlasCell *c,unsigned r)
{
    if(AtlasWorld_Generation()<52 || !gAtlasPlanReady || !c || c->moisture<105
       || r<1 || r>8 || !AtlasBeachCover51_Eligible(c)
       || y<-ATLAS_WORLD_HALF_HEIGHT+16 || y>=ATLAS_WORLD_HALF_HEIGHT-16)
        return FALSE;
    x=Wrap52(x);
    unsigned sea;
    if(!ReferenceRaw52(x,y,&sea)||!sea)return FALSE;
    return ReferenceCorner52(x-r,y-r)&&ReferenceCorner52(x+r,y-r)
        &&ReferenceCorner52(x-r,y+r)&&ReferenceCorner52(x+r,y+r);
}
static struct AtlasCell sCell={.elevation=121,.temperature=172,.moisture=130,
    .biome=ATLAS_GRASSLAND,.landform=ATLAS_COAST,.valley=255};
static void ClearCheck52(s32 x,s32 y,unsigned r)
{
    bool8 got=AtlasTerrain_BeachClear52(x,y,&sCell,r);
    assert(got==ReferenceClear52(x,y,&sCell,r));
    bool8 wrapped=AtlasTerrain_BeachClear52(x+ATLAS_WORLD_WIDTH,y,&sCell,r);
    assert(wrapped==got);
    sClearChecks++;
}
static void WaveCheck52(s32 axis,bool8 periodic)
{
    s32 want=AtlasCoast51_Wave(gAtlasWorldSeed,axis,
        periodic?0x48454144u:0x434F5645u,periodic);
    assert(BeachWave52(axis,periodic)==want);
    assert(BeachWave52(axis,periodic)==want);
    assert(want>=-16&&want<=16);sWaveChecks++;
}
static void CheckWorld52(u32 seed)
{
    assert(AtlasWorld_SetGeneration(52));
    assert(AtlasPlan_Begin(seed));
    assert(!AtlasTerrain_BeachClear52(10,10,&sCell,5));
    while(!AtlasPlan_Step(256)){}
    BeachReset52();
    /* A packed invalid sentinel and signed key must never alias y=-1. */
    WaveCheck52(-1,FALSE);
    for(unsigned i=0;i<2048;i++)
    {
        s32 y=Random52()%(2u*ATLAS_WORLD_HALF_HEIGHT)-ATLAS_WORLD_HALF_HEIGHT;
        s32 x=Random52()%ATLAS_WORLD_WIDTH;
        WaveCheck52(y,FALSE);WaveCheck52(x,TRUE);
        RawCheck52(x,y);ClearCheck52(x,y,1+Random52()%8);
    }
    /* Adjacent quantization boundaries, short final longitude cell,
     * signed negative-latitude floor division and polar endpoints. */
    const s32 last=ATLAS_WORLD_WIDTH/14000*14000;
    for(unsigned i=0;i<256;i++)
    {
        s32 x=last+(i*(ATLAS_WORLD_WIDTH-last)+255)/256;
        s32 y=-14000+(i*14000+255)/256;
        RawCheck52(x-1,y-1);RawCheck52(x,y);RawCheck52(x+1,y+1);
        ClearCheck52(x,y,3+i%4);
    }
    for(s32 i=0;i<32;i++)
    {
        RawCheck52(-i,-ATLAS_WORLD_HALF_HEIGHT+i);
        RawCheck52(ATLAS_WORLD_WIDTH-1-i,ATLAS_WORLD_HALF_HEIGHT-1-i);
        ClearCheck52(-i,-ATLAS_WORLD_HALF_HEIGHT+i,8);
        ClearCheck52(ATLAS_WORLD_WIDTH-1-i,ATLAS_WORLD_HALF_HEIGHT-1-i,8);
    }
    /* Exercise resident cache reuse over naturally surveyed real coasts,
     * in forward rows then random local coordinates, including dateline. */
    const s32 sites[][2]={{21524786,1915160},{11408747,2340755},
        {11107468,2340757},{0,104782}};
    for(unsigned s=0;s<sizeof(sites)/sizeof(*sites);s++)
    {
        for(int dy=-24;dy<24;dy++)for(int dx=-24;dx<24;dx++)
            ClearCheck52(sites[s][0]+dx,sites[s][1]+dy,3+(dx&3));
        for(unsigned i=0;i<1024;i++)
        {
            s32 x=sites[s][0]+(s32)(Random52()%65)-32;
            s32 y=sites[s][1]+(s32)(Random52()%65)-32;
            RawCheck52(x,y);ClearCheck52(x,y,3+i%4);
        }
    }
    /* Include actual lake-owned macro locations and fitted apron, whose
     * identity may change within the Plan cell despite equal raw heights. */
    unsigned lakes=0;
    for(unsigned i=0;i<ATLAS_PLAN_COUNT&&lakes<4;i++)
    {
        if(!(gAtlasPlan[i].basin&ATLAS_LAKE_FLAG))continue;
        s32 cx=(u64)(i%ATLAS_PLAN_WIDTH)*ATLAS_WORLD_WIDTH/ATLAS_PLAN_WIDTH;
        s32 cy=(u64)(i/ATLAS_PLAN_WIDTH)*(2u*ATLAS_WORLD_HALF_HEIGHT)/(ATLAS_PLAN_HEIGHT-1)-ATLAS_WORLD_HALF_HEIGHT;
        if(cy>=ATLAS_WORLD_HALF_HEIGHT)cy=ATLAS_WORLD_HALF_HEIGHT-1;
        if(cy< -ATLAS_WORLD_HALF_HEIGHT)cy=-ATLAS_WORLD_HALF_HEIGHT;
        for(unsigned j=0;j<128;j++)
        {
            s32 x=cx+(s32)(Random52()%50001)-25000;
            s32 y=cy+(s32)(Random52()%50001)-25000;
            if(y< -ATLAS_WORLD_HALF_HEIGHT||y>=ATLAS_WORLD_HALF_HEIGHT)continue;
            RawCheck52(x,y);ClearCheck52(x,y,5);
        }
        lakes++;
    }
    assert(lakes>0);
    /* Public revision and generation gates; Plan reset must invalidate
     * existing rectangle results even with an identical world seed. */
    AtlasPlan_ResetSample();ClearCheck52(11408747,2340755,5);
    assert(sBeachRevision52==gAtlasPlanSampleRevision);
    assert(AtlasWorld_SetGeneration(51));
    assert(!AtlasTerrain_BeachClear52(11408747,2340755,&sCell,5));
    assert(AtlasWorld_SetGeneration(52));
    ClearCheck52(11408747,2340755,5);
}
int main(void)
{
    setbuf(stdout,NULL);
    const u32 seeds[]={2928217779u,1571784640u,2928217779u};
    for(unsigned i=0;i<sizeof(seeds)/sizeof(*seeds);i++)CheckWorld52(seeds[i]);
    printf("PASS Gen52 raw-cache %u direct queries, %u stored rectangle corner/center checks, %u exact clearance queries and %u signed/seam wave memo checks, three plan rebuilds\n",
        sRawChecks,sRectChecks,sClearChecks,sWaveChecks);
    return 0;
}
