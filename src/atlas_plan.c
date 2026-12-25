#include "global.h"
#include "atlas_world.h"
#include "atlas_plan.h"
#include "atlas_climate.h"
#include "atlas_ocean.h"
#include "malloc.h"

/* Keep hot planner calls in ARM together: exact reciprocal/wrapped-neighbor
 * divisions use the ARM7 long multiplier without repeated interworking. */
#ifdef __arm__
#define ATLAS_MACRO_ARM __attribute__((target("arm"),noinline))
#else
#define ATLAS_MACRO_ARM
#endif

#ifndef __arm__
// Host contracts use ordinary memory; the GBA uses the scene reservation.
EWRAM_DATA struct AtlasPlanNode gAtlasPlan[ATLAS_PLAN_COUNT] = {{0}};
#endif
EWRAM_DATA bool8 gAtlasPlanReserved = FALSE;
void AtlasPlan_ReserveHeap(void)
{
#ifdef __arm__
    // Call only after the preceding scene has released its heap-owned UI.
    gAtlasPlanReserved = TRUE;
    InitHeap(gHeap, HEAP_SIZE);
#endif
}
EWRAM_DATA struct AtlasPlanStats gAtlasPlanStats = {0};
EWRAM_DATA u32 gAtlasWorldSeed = 0;
EWRAM_DATA bool8 gAtlasPlanReady = FALSE;
EWRAM_DATA static u8 sCanyonOpen[(ATLAS_PLAN_COUNT+7)/8]={0};
struct PlanScratch {
    u16 heap[ATLAS_PLAN_COUNT], order[ATLAS_PLAN_COUNT];
    /* Flood levels are dead during erosion; rebuild overwrites every level.
     * Final lake labels reuse scratch after all final flood levels are read. */
    union { u8 level[ATLAS_PLAN_COUNT]; u8 rain[ATLAS_PLAN_COUNT]; } phase;
    u16 heights[256];
    struct {u32 hash,invX,invY,invX2,invY2;s16 cx,cy,rx,ry;} cores[5];
    bool8 coresValid;
    u32 islandRank;
    u16 fallbackIsland,warpNode;
    s16 warpX,warpY;
    bool8 warpValid;
};
static EWRAM_DATA u16 sAtlasGenerationVersion = 0, sCoastalTies = 0;
static EWRAM_DATA u8 sSeaCutoff = 0;
static EWRAM_DATA u16 sOceans = 0;
static EWRAM_DATA bool8 sWaterPass = FALSE;
static EWRAM_DATA bool8 sEroded = FALSE, sEroding = FALSE;
static EWRAM_DATA bool8 sOceanReady = FALSE;
static EWRAM_DATA u16 sIslandCount=0;
static EWRAM_DATA struct {u16 component;bool8 valid,island;} sIslandClass={0};
u16 AtlasWorld_Generation(void) {return sAtlasGenerationVersion?sAtlasGenerationVersion:ATLAS_GENERATION_LEGACY;}
bool8 AtlasWorld_SetGeneration(u16 version)
{
    if (version<ATLAS_GENERATION_LEGACY || version>ATLAS_GENERATION_VERSION) return FALSE;
    sAtlasGenerationVersion=version;return TRUE;
}
EWRAM_DATA static struct PlanScratch *sScratch = {0};
EWRAM_DATA static u16 sAt = 0, sHeapSize = 0, sOrderSize = 0, sFlooded = 0, sQueueHead = 0, sQueueTail = 0;
EWRAM_DATA static u8 sStage = 0, sRainPass = 0;
EWRAM_DATA static u16 sWindAt = 0;
EWRAM_DATA static bool8 sDryRow = 0;
EWRAM_DATA static bool8 sLabeling = 0;
EWRAM_DATA static struct AtlasPlanSample sSample = {0};
EWRAM_DATA static s32 sSampleX0 = 0, sSampleX1 = 0, sSampleY0 = 0, sSampleY1 = 0;
EWRAM_DATA static bool8 sSampleValid = 0;
EWRAM_DATA static u8 sSampleSeaContext = 0;
EWRAM_DATA static u16 sSampleLakeNode = 0;

EWRAM_DATA u32 gAtlasPlanSampleRevision = 0;
void AtlasPlan_ResetSample(void) { sSampleValid = FALSE; ++gAtlasPlanSampleRevision; }

/* Last sample rectangle, already computed by the native interpolation.
 * Caller must read this immediately after SampleDetail. No resampling. */
u8 AtlasPlan_SampleBounds(s32 *x0,s32 *x1,s32 *y0,s32 *y1)
{
    *x0=sSampleX0; *x1=sSampleX1; *y0=sSampleY0; *y1=sSampleY1;
    return sSampleSeaContext;
}

static u32 Mix(u32 n)
{
    n ^= n >> 16; n *= 0x7FEB352D;
    n ^= n >> 15; n *= 0x846CA68B;
    return n ^ (n >> 16);
}
/* Exact unsigned division from a seed-only reciprocal. The product is at
 * most one quotient step low; one remainder correction preserves all older
 * generation rounding. Frame divisors are at least eight. */
static u32 FrameDivide(u32 value,u32 divisor,u32 inverse)
{
    u32 q=((u64)value*inverse)>>32;
    return q+(value-q*divisor>=divisor);
}
static s32 FrameSignedDivide(s32 value,u32 divisor,u32 inverse)
{
    u32 magnitude=value<0?0u-(u32)value:(u32)value;
    s32 q=FrameDivide(magnitude,divisor,inverse);
    return value<0?-q:q;
}
static u16 ATLAS_MACRO_ARM Neighbor(u16 id, u8 dir)
{
    u16 x = id % ATLAS_PLAN_WIDTH, y = id / ATLAS_PLAN_WIDTH;
    if (dir == 0) x = (x + 1) % ATLAS_PLAN_WIDTH;
    if (dir == 1) x = (x + ATLAS_PLAN_WIDTH - 1) % ATLAS_PLAN_WIDTH;
    if (dir == 2) { if (!y) return id; y--; }
    if (dir == 3) { if (y == ATLAS_PLAN_HEIGHT - 1) return id; y++; }
    return y * ATLAS_PLAN_WIDTH + x;
}
/* Three spare bits retain the lake spanning forest: 0 absent, 1 root,
 * 2..5 cardinal parent. */
static void SetLakeLink(u16 node,u8 link)
{
    gAtlasPlan[node].lakeLink=link;
}
u16 AtlasPlan_RiverRoot(u16 node)
{
    if(!gAtlasPlanReady || node>=ATLAS_PLAN_COUNT)return 0;
    for(unsigned step=0;step<ATLAS_PLAN_COUNT;step++)
    {
        const struct AtlasPlanNode *n=&gAtlasPlan[node];
        if(n->height<ATLAS_PLAN_SEA || (n->basin&ATLAS_LAKE_FLAG) || n->runoff<240
         || n->parent>=ATLAS_PLAN_COUNT || n->parent==node)return 0;
        u16 parent=n->parent,best=node;
        const struct AtlasPlanNode *p=&gAtlasPlan[parent];
        if(p->height<ATLAS_PLAN_SEA || (p->basin&ATLAS_LAKE_FLAG))return node+1;
        for(unsigned direction=0;direction<4;direction++)
        {
            u16 child=Neighbor(parent,direction);
            const struct AtlasPlanNode *c=&gAtlasPlan[child];
            if(child==parent || c->parent!=parent || c->height<ATLAS_PLAN_SEA
             || (c->basin&ATLAS_LAKE_FLAG) || c->runoff<240)continue;
            if(c->runoff>gAtlasPlan[best].runoff || (c->runoff==gAtlasPlan[best].runoff && child<best))best=child;
        }
        if(best!=node)return node+1;
        node=parent;
    }
    return 0;
}
static u16 LakeRoot(u16 node)
{
    for(unsigned step=0;node<ATLAS_PLAN_COUNT && step<ATLAS_PLAN_COUNT;step++)
    {
        unsigned link=gAtlasPlan[node].lakeLink;
        if(link==1)return node+1;
        if(link<2 || link>5)return 0;
        node=Neighbor(node,link-2);
    }
    return 0;
}
static bool8 Before(u16 a, u16 b)
{
    return sScratch->phase.level[a] < sScratch->phase.level[b]
        || (sScratch->phase.level[a] == sScratch->phase.level[b] && a < b);
}
static void ATLAS_MACRO_ARM Push(u16 id)
{
    u16 at = sHeapSize++;
    while (at && Before(id, sScratch->heap[(at - 1) / 2]))
    {
        sScratch->heap[at] = sScratch->heap[(at - 1) / 2]; at = (at - 1) / 2;
    }
    sScratch->heap[at] = id;
}
static u16 Pop(void)
{
    u16 result = sScratch->heap[0], value = sScratch->heap[--sHeapSize], at = 0, child;
    while ((child = at * 2 + 1) < sHeapSize)
    {
        if (child + 1 < sHeapSize && Before(sScratch->heap[child + 1], sScratch->heap[child])) child++;
        if (!Before(sScratch->heap[child], value)) break;
        sScratch->heap[at] = sScratch->heap[child]; at = child;
    }
    if (sHeapSize) sScratch->heap[at] = value;
    return result;
}
bool8 AtlasPlan_Begin(u32 seed)
{
    sEroded=sEroding=FALSE;
    sOceanReady=FALSE;
    sIslandCount=0;sIslandClass.valid=FALSE;
    AtlasPlan_ResetSample();
    AtlasStream_Reset();
    if (sScratch) Free(sScratch);
#ifdef __arm__
    sScratch = AllocZeroedUnchecked(sizeof(*sScratch));
#else
    sScratch = AllocZeroed(sizeof(*sScratch));
#endif
    if (!sScratch)
    {
        /* The old plan is no longer restartable after its scratch was freed.
         * Never expose its stale ready/progress state to later consumers. */
        gAtlasPlanReady = FALSE;
        sAt = sHeapSize = sOrderSize = sFlooded = sQueueHead = sQueueTail = 0;
        sStage = sRainPass = 0; sLabeling = FALSE;
        return FALSE;
    }
    memset(gAtlasPlan, 0, sizeof(gAtlasPlan));
    memset(sCanyonOpen,0,sizeof(sCanyonOpen));
    sScratch->islandRank=0xFFFFFFFFu;
    memset(&gAtlasPlanStats, 0, sizeof(gAtlasPlanStats));
    gAtlasWorldSeed = gAtlasPlanStats.seed = seed;
    AtlasTerrain_SetSeed(seed);
    AtlasWater_Reset();
    gAtlasPlanReady = FALSE;
    sSeaCutoff=0;sCoastalTies=0;sOceans=0;sWaterPass=FALSE;
    sAt = sHeapSize = sOrderSize = sFlooded = sQueueHead = sQueueTail = 0;
    sStage = sRainPass = 0; sLabeling = FALSE;
    return TRUE;
}
static u8 Mountain(u16 id)
{
    s32 x = (id % ATLAS_PLAN_WIDTH) * 256, y = (id / ATLAS_PLAN_WIDTH) * 256, best = 0;
    u32 i;
    for (i = 0; i < 12; i++)
    {
        u32 h = Mix(gAtlasWorldSeed ^ (i * 0x9E3779B1));
        s32 cx = (h % ATLAS_PLAN_WIDTH) * 256, cy = ((h >> 8) % ATLAS_PLAN_HEIGHT) * 256;
        s32 dx = x - cx, dy = y - cy, along, across, score;
        if (dx > ATLAS_PLAN_WIDTH * 128) dx -= ATLAS_PLAN_WIDTH * 256;
        if (dx < -ATLAS_PLAN_WIDTH * 128) dx += ATLAS_PLAN_WIDTH * 256;
        /* Slanted bounded range axes, with broad foothills. */
        if (h & 0x80000000) { along = dx; across = dy - dx / 3; }
        else { along = dy; across = dx + dy / 3; }
        if (along < 0) along = -along;
        if (across < 0) across = -across;
        score = 65 - across / 10 - along / 35;
        if (score > best) best = score;
    }
    return best;
}
static void Advance(void) { sStage++; sAt = 0; }
/* Five broad continental cores define the planetary wavelength. Longitude
 * distance is periodic; seeded offsets, aspect ratios and the former height
 * field give irregular coasts. This is a morphological model, not tectonics.
 * Evaluated only during macro creation, never during tile streaming. */
static u32 ATLAS_MACRO_ARM ContinentalFrame(u16 id,unsigned i,s32 *dx,s32 *dy,s32 *rx,s32 *ry)
{
    /* These descriptors depend only on the seed. Keep them in creation scratch
     * rather than repeating their hashes and divisions for every node/pass. */
    if(!sScratch->coresValid)
    {
        for(unsigned k=0;k<5;k++)
        {
            u32 h=Mix(gAtlasWorldSeed^(0x434F4E54u+k*0x9E3779B1u));
            sScratch->cores[k].hash=h;
            sScratch->cores[k].cx=(k*ATLAS_PLAN_WIDTH/5+(h%11)+ATLAS_PLAN_WIDTH-5)%ATLAS_PLAN_WIDTH;
            sScratch->cores[k].cy=8+(h>>8)%32;
            sScratch->cores[k].rx=11+(h>>16)%10;
            sScratch->cores[k].ry=8+(h>>24)%8;
            u32 rx=sScratch->cores[k].rx,ry=sScratch->cores[k].ry;
            sScratch->cores[k].invX=0xFFFFFFFFu/rx;
            sScratch->cores[k].invY=0xFFFFFFFFu/ry;
            sScratch->cores[k].invX2=0xFFFFFFFFu/(rx*rx);
            sScratch->cores[k].invY2=0xFFFFFFFFu/(ry*ry);
        }
        sScratch->coresValid=TRUE;
    }
    u32 h=sScratch->cores[i].hash;
    *rx=sScratch->cores[i].rx;*ry=sScratch->cores[i].ry;
    *dx=(s32)(id%ATLAS_PLAN_WIDTH)-sScratch->cores[i].cx;
    *dy=(s32)(id/ATLAS_PLAN_WIDTH)-sScratch->cores[i].cy;
    // Gen 33 keeps quarter-node offsets through both the coast and uplift
    // calculations. Stronger warp can bend a margin without snapping the
    // ridge axis back and forth by an entire ~420 km node.
    bool8 quarters=AtlasWorld_Generation()>=33;
    if(AtlasWorld_Generation()>=12)
    {
        if(!sScratch->warpValid || sScratch->warpNode!=id)
        {
            s32 wx=(s32)AtlasOcean_MacroNoise(id,0x57415258u)-128;
            s32 wy=(s32)AtlasOcean_MacroNoise(id,0x57415259u)-128;
            sScratch->warpX=quarters ? wx*3/16 : wx/32;
            sScratch->warpY=quarters ? wy*3/16 : wy/32;
            sScratch->warpNode=id;sScratch->warpValid=TRUE;
        }
        if (quarters) { *dx*=4; *dy*=4; }
        *dx+=sScratch->warpX;*dy+=sScratch->warpY;
    }
    s32 period=quarters ? ATLAS_PLAN_WIDTH*4 : ATLAS_PLAN_WIDTH;
    if (*dx>period/2) *dx-=period;
    if (*dx< -period/2) *dx+=period;
    *dx+=*dy*((h&1)?1:-1)/3;
    return h;
}
static u8 ContinentalHeight(u16 id,u8 detail)
{
    s32 best=-100000;
    s32 scale=AtlasWorld_Generation()>=33 ? 256 : 4096;
    unsigned i;
    for (i=0;i<5;i++)
    {
        s32 dx,dy,rx,ry,score;
        ContinentalFrame(id,i,&dx,&dy,&rx,&ry);
        score=220-(s32)(FrameDivide(dx*dx*scale,rx*rx,sScratch->cores[i].invX2)
            +FrameDivide(dy*dy*scale,ry*ry,sScratch->cores[i].invY2))/32;
        if (score>best) best=score;
    }
    best+=(detail-128)/3;
    return best<0?0:best>255?255:best;
}
/* Generation 8 ties curved uplift belts to the same seeded continental frames.
 * Vary their side/orientation; taper inland at their ends. This inexpensive
 * morphology is not plate motion, erosion or a geological history solver. */
static u8 ContinentalUplift(u16 id)
{
    s32 best=0;
    bool8 quarters=AtlasWorld_Generation()>=33;
    s32 scale=quarters ? 64 : 256;
    unsigned i;
    for (i=0;i<5;i++)
    {
        s32 dx,dy,rx,ry,along,across,curve,score;
        u32 h=ContinentalFrame(id,i,&dx,&dy,&rx,&ry);
        dx=FrameSignedDivide(dx*scale,rx,sScratch->cores[i].invX);
        dy=FrameSignedDivide(dy*scale,ry,sScratch->cores[i].invY);
        along=(h&2)?dx:dy;across=(h&2)?dy:dx;
        if (along<0) along=-along;
        if (along>=224) continue;
        // Center the crest slightly inland and widen its shoulders so a
        // diagonal range can cross adjacent land cells between bends.
        curve=(quarters ? 132 : 150)-along*along/512;
        across-=((h&4)?curve:-curve);
        if (across<0) across=-across;
        score=88+(s32)((h>>12)%33);
        score-=quarters ? across+across/2+along/4 : across*2+along/3;
        if (along>160) score=score*(224-along)/64;
        if (score>best) best=score;
    }
    return best;
}
bool8 AtlasPlan_ImportHeights(const u8 *heights)
{
    u16 i, land = 0;
    if (!sScratch || sStage || sAt || !heights) return FALSE;
    for (i = 0; i < ATLAS_PLAN_COUNT; i++)
        if (heights[i] >= ATLAS_PLAN_SEA) land++;
    /* Stage 3 has an exceptional forced-ocean correction on all-land worlds.
     * Their earlier climate cannot be recovered from final heights alone. */
    if (land == ATLAS_PLAN_COUNT) return FALSE;
    for (i = 0; i < ATLAS_PLAN_COUNT; i++)
    {
        gAtlasPlan[i].height = heights[i];
        gAtlasPlan[i].rain = 96;
        gAtlasPlan[i].parent = ATLAS_PARENT_NONE;
    }
    gAtlasPlanStats.land = land;
    /* Imported notes already contain final eroded heights. Reconstruct their
     * climate/drainage once; never erode a saved recipe for a second time. */
    sEroded=AtlasWorld_Generation()>=10;
    sOceanReady=AtlasWorld_Generation()>=11;
    sStage = 2;
    return TRUE;
}
bool8 ATLAS_MACRO_ARM AtlasPlan_Step(u16 work)
{
    if (gAtlasPlanReady) return TRUE;
    if (!sScratch) return FALSE;
    while (work--)
    {
        struct AtlasPlanNode *n = &gAtlasPlan[sAt];
        if (sStage == 0)
        {
            u8 detail;
            s32 x = (u32)(sAt % ATLAS_PLAN_WIDTH) * ATLAS_WORLD_WIDTH / ATLAS_PLAN_WIDTH;
            s32 y = (sAt / ATLAS_PLAN_WIDTH) * (2 * ATLAS_WORLD_HALF_HEIGHT / (ATLAS_PLAN_HEIGHT - 1)) - ATLAS_WORLD_HALF_HEIGHT;
            if (y >= ATLAS_WORLD_HALF_HEIGHT) y = ATLAS_WORLD_HALF_HEIGHT - 1;
            detail=AtlasTerrain_RawHeight(x,y);
            n->height = detail; n->rain = 96; n->parent = ATLAS_PARENT_NONE;
            if (AtlasWorld_Generation()>=5) n->height=ContinentalHeight(sAt,detail);
            if(AtlasWorld_Generation()>=12)
            {
                u32 rank=((u32)n->height<<24)|(Mix(gAtlasWorldSeed^sAt)&0xFFFFFFu);
                if(rank<sScratch->islandRank){sScratch->islandRank=rank;sScratch->fallbackIsland=sAt;}
                if(!n->height && sIslandCount<96 && AtlasOcean_IslandCandidate(sAt))
                {n->parent=ATLAS_PARENT_ISLAND;sIslandCount++;}
            }
            if (AtlasWorld_Generation()>=4 && n->parent!=ATLAS_PARENT_ISLAND) sScratch->heights[n->height]++;
            if (++sAt == ATLAS_PLAN_COUNT)
            {
                if (AtlasWorld_Generation()>=4)
                {
                    if(AtlasWorld_Generation()>=12 && !sIslandCount)
                    {
                        struct AtlasPlanNode *island=&gAtlasPlan[sScratch->fallbackIsland];
                        sScratch->heights[island->height]--;island->parent=ATLAS_PARENT_ISLAND;sIslandCount=1;
                    }
                    unsigned h,count=0,target=ATLAS_PLAN_COUNT*292u/1000-sIslandCount;
                    for (h=255;h>0;h--)
                    {
                        if (count+sScratch->heights[h]>=target) break;
                        count+=sScratch->heights[h];
                    }
                    sSeaCutoff=h;sCoastalTies=target-count;
                }
                Advance();
            }
        }
        else if (sStage == 1)
        {
            u16 id=sAt;
            s32 e;
            bool8 island=FALSE;
            if (AtlasWorld_Generation()>=4)
            {
                // Coprime traversal distributes quantile ties across the globe,
                // rather than assigning equal-height shoreline cells north-first.
                id=((u32)sAt*2053+gAtlasWorldSeed%ATLAS_PLAN_COUNT)%ATLAS_PLAN_COUNT;
                n=&gAtlasPlan[id];island=AtlasWorld_Generation()>=12 && n->parent==ATLAS_PARENT_ISLAND;
                e=island?ATLAS_PLAN_SEA+12+(s32)(Mix(gAtlasWorldSeed^id^0x49534C48u)&3):(s32)n->height-sSeaCutoff+ATLAS_PLAN_SEA;
                if (!island && n->height==sSeaCutoff)
                {
                    if (sCoastalTies) sCoastalTies--;
                    else e=ATLAS_PLAN_SEA-1;
                }
                if (e<0) e=0;
            }
            else e=n->height;
            if (e >= ATLAS_PLAN_SEA)
            {
                if(!island)
                {
                    if (AtlasWorld_Generation()>=8)
                        e=ATLAS_PLAN_SEA+(e-ATLAS_PLAN_SEA)*3/5+ContinentalUplift(id);
                    else e+=Mountain(id);
                }
                gAtlasPlanStats.land++;
            }
            if (e > 255) e = 255;
            n->height = e;
            n->parent=ATLAS_PARENT_NONE;
            if (++sAt == ATLAS_PLAN_COUNT) Advance();
        }
        else if (sStage == 2 && AtlasWorld_Generation()>=11 && !sOceanReady)
        {
            if(n->height<ATLAS_PLAN_SEA)n->height=AtlasOcean_Height(sAt);
            if(++sAt==ATLAS_PLAN_COUNT){sAt=0;sOceanReady=TRUE;}
        }
        else if (sStage == 2)
        {
            u16 row = sAt / ATLAS_PLAN_WIDTH, upstream;
            u8 upDir = row < ATLAS_PLAN_HEIGHT / 3 || row >= 2 * ATLAS_PLAN_HEIGHT / 3 ? 0 : 1;
            if (AtlasWorld_Generation()>=6) upDir=AtlasClimate_Upwind(row);
            s32 rain, rise, precipitation;
            /* Ocean cells reset vapor to 230. Walking downwind from one ocean
             * solves the periodic row exactly; an all-land row settles at 12.
             * This is the same fixed point as WIDTH Jacobi sweeps, in O(WIDTH). */
            if (sAt % ATLAS_PLAN_WIDTH == 0)
            {
                u16 x;
                sDryRow = TRUE;
                sWindAt = row * ATLAS_PLAN_WIDTH;
                for (x = 0; x < ATLAS_PLAN_WIDTH; x++)
                    if (gAtlasPlan[row * ATLAS_PLAN_WIDTH + x].height < ATLAS_PLAN_SEA)
                    {
                        sWindAt = row * ATLAS_PLAN_WIDTH + x;
                        sDryRow = FALSE;
                        break;
                    }
            }
            n = &gAtlasPlan[sWindAt];
            upstream = Neighbor(sWindAt, upDir);
            rise = (s32)n->height - gAtlasPlan[upstream].height;
            rain = n->height < ATLAS_PLAN_SEA ? 230 : gAtlasPlan[upstream].humidity - 3;
            if (n->height >= ATLAS_PLAN_SEA && rise > 0) rain -= rise / 2;
            if (rain < 12 || sDryRow) rain = 12;
            precipitation = 35 + rain / 2;
            if (rise > 0 && n->height >= ATLAS_PLAN_SEA) precipitation += rise;
            if (row > ATLAS_PLAN_HEIGHT * 2 / 5 && row < ATLAS_PLAN_HEIGHT * 3 / 5) precipitation += 35;
            if (precipitation > 255) precipitation = 255;
            if (AtlasWorld_Generation()>=6)
                AtlasClimate_TransportVersion(AtlasWorld_Generation(),row,n->height,
                    AtlasWorld_Generation()>=8 && gAtlasPlan[upstream].height<ATLAS_PLAN_SEA
                        ? ATLAS_PLAN_SEA : gAtlasPlan[upstream].height,
                    gAtlasPlan[upstream].humidity,sDryRow,&n->humidity,&n->rain);
            else {n->rain = precipitation;n->humidity = rain;}
            sWindAt = Neighbor(sWindAt, upDir ^ 1);
            if (++sAt % ATLAS_PLAN_WIDTH == 0) sRainPass++;
            if (sAt == ATLAS_PLAN_COUNT) Advance();
        }

        else if (sStage == 3)
        {
            sScratch->phase.level[sAt] = n->height < ATLAS_PLAN_SEA ? ATLAS_PLAN_SEA : n->height;
            if (n->height < ATLAS_PLAN_SEA) { n->parent = sAt; Push(sAt); }
            if (++sAt == ATLAS_PLAN_COUNT)
            {
                /* Extremely land-heavy seeds still have a deterministic ocean. */
                if (!sHeapSize) { gAtlasPlan[0].height = 0; gAtlasPlan[0].parent = 0; sScratch->phase.level[0] = ATLAS_PLAN_SEA; Push(0); }
                Advance();
            }
        }
        else if (sStage == 4)
        {
            u16 id = Pop();
            u8 d;
            sScratch->order[sOrderSize++] = id; sFlooded++;
            for (d = 0; d < 4; d++)
            {
                u16 other = Neighbor(id, d);
                if (gAtlasPlan[other].parent != ATLAS_PARENT_NONE) continue;
                gAtlasPlan[other].parent = id;
                sScratch->phase.level[other] = gAtlasPlan[other].height > sScratch->phase.level[id] ? gAtlasPlan[other].height : sScratch->phase.level[id];
                Push(other);
            }
            if (!sHeapSize) Advance();
        }
        else if (sStage == 5)
        {
            u16 id = sScratch->order[ATLAS_PLAN_COUNT - 1 - sAt], parent = gAtlasPlan[id].parent;
            u32 runoff = gAtlasPlan[id].runoff;
            if(AtlasWorld_Generation()>=10 && !sEroded)sScratch->phase.rain[id]=gAtlasPlan[id].height;
            if (gAtlasPlan[id].height >= ATLAS_PLAN_SEA)
            {
                // Loss applies to local rainfall only. Cooler highlands and
                // moist air retain more of it, while hot dry lowlands lose
                // more. Incoming tributaries keep their full discharge.
                unsigned loss = 60;
                if (AtlasWorld_Generation() >= 33)
                {
                    const struct AtlasPlanNode *source = &gAtlasPlan[id];
                    unsigned row = id / ATLAS_PLAN_WIDTH;
                    unsigned warmth = row < ATLAS_PLAN_HEIGHT / 2 ? row : ATLAS_PLAN_HEIGHT - 1 - row;
                    loss = 42 + warmth / 2 + (255 - source->humidity) / 8
                         - (source->height - ATLAS_PLAN_SEA) / 8;
                }
                runoff += gAtlasPlan[id].rain > loss ? gAtlasPlan[id].rain - loss : 1;
                if (runoff > 65535) runoff = 65535;
                gAtlasPlan[id].runoff = runoff;
                if (parent != id)
                {
                    runoff += gAtlasPlan[parent].runoff;
                    gAtlasPlan[parent].runoff = runoff > 65535 ? 65535 : runoff;
                }
                if (gAtlasPlan[id].runoff > 600) gAtlasPlanStats.rivers++;

            }
            if (++sAt == ATLAS_PLAN_COUNT)
            {
                if(AtlasWorld_Generation()>=10 && !sEroded)sEroding=TRUE;
                Advance();
            }
        }
        else if (sStage == 6 && sEroding)
        {
            unsigned height=sScratch->phase.rain[sAt],parent=n->parent;
            if(n->runoff>=600 && height>ATLAS_PLAN_SEA+1 && parent<ATLAS_PLAN_COUNT
             && height>sScratch->phase.rain[parent])
            {
                unsigned discharge=n->runoff/600,strength=0,depth,parentHeight=sScratch->phase.rain[parent],base;
                if(AtlasWorld_Generation()>=11 && parentHeight<ATLAS_PLAN_SEA)parentHeight=ATLAS_PLAN_SEA;
                base=parentHeight+1;
                while(discharge){strength++;discharge>>=1;}
                depth=1+(height-parentHeight)*strength/16;
                if(depth>12)depth=12;
                if(base<ATLAS_PLAN_SEA+1)base=ATLAS_PLAN_SEA+1;
                if(depth>height-base)depth=height-base;
                n->height=height-depth;
            }
            n->parent=ATLAS_PARENT_NONE;n->runoff=0;n->water=0;
            if(++sAt==ATLAS_PLAN_COUNT)
            {
                sEroding=FALSE;sEroded=TRUE;
                sAt=sHeapSize=sOrderSize=sFlooded=sQueueHead=sQueueTail=0;
                sStage=2;sRainPass=0;sLabeling=FALSE;
                gAtlasPlanStats.rivers=0;
            }
        }
        else if (sStage == 6)
        {
            u16 id = sScratch->order[sAt], parent = gAtlasPlan[id].parent;
            struct AtlasPlanNode *node = &gAtlasPlan[id];
            node->water = sScratch->phase.level[id];
            if (node->height >= ATLAS_PLAN_SEA)
            {
                if (gAtlasPlan[parent].height < ATLAS_PLAN_SEA)
                {
                    node->basin = id + 1; gAtlasPlanStats.basins++;
                }
                else node->basin = gAtlasPlan[parent].basin & ATLAS_BASIN_MASK;
                /* Retain wet depressions; a spill level alone does not create a lake. */
                if (node->water > node->height + 3 && node->runoff > 180 && node->rain > 65)
                    node->basin |= ATLAS_LAKE_FLAG;
                /* Flood order visits parents first. Never lower water on a
                 * route that enters a lake: its receiving plane stays intact. */
                if(AtlasWorld_Generation()>=24 && !(node->basin&ATLAS_LAKE_FLAG)
                 && (gAtlasPlan[parent].height<ATLAS_PLAN_SEA || (sCanyonOpen[parent/8]&(1<<(parent%8)))))
                    sCanyonOpen[id/8]|=1<<(id%8);
            }
            if (++sAt == ATLAS_PLAN_COUNT) { memset(sScratch->phase.rain, 0, sizeof(sScratch->phase.rain)); Advance(); }
        }
        else if (sStage == 7)
        {
            if (sLabeling)
            {
                u16 id = sScratch->heap[sQueueHead++]; u8 d;
                for (d = 0; d < 4; d++)
                {
                    u16 other = Neighbor(id, d);
                    if ((sWaterPass ? gAtlasPlan[other].height >= ATLAS_PLAN_SEA : gAtlasPlan[other].height < ATLAS_PLAN_SEA)
                     || gAtlasPlan[other].continent) continue;
                    gAtlasPlan[other].continent = sWaterPass ? ATLAS_OCEAN_COMPONENT | sOceans : gAtlasPlanStats.continents;
                    sScratch->heap[sQueueTail++] = other;
                }
                if (sQueueHead == sQueueTail) sLabeling = FALSE;
            }
            else
            {
                if ((sWaterPass ? n->height < ATLAS_PLAN_SEA : n->height >= ATLAS_PLAN_SEA) && !n->continent)
                {
                    n->continent = sWaterPass ? ATLAS_OCEAN_COMPONENT | ++sOceans : ++gAtlasPlanStats.continents;
                    sQueueHead = 0; sQueueTail = 1; sScratch->heap[0] = sAt; sLabeling = TRUE;
                }
                if (++sAt == ATLAS_PLAN_COUNT)
                {
                    if (sLabeling) sAt--;
                    else if (AtlasWorld_Generation()>=4 && !sWaterPass) {sWaterPass=TRUE;sAt=0;}
                    else Advance();
                }
            }
        }
        else if (sStage == 8)
        {
            if (sLabeling)
            {
                u16 id = sScratch->heap[sQueueHead++]; u8 d;
                for (d = 0; d < 4; d++)
                {
                    u16 other = Neighbor(id, d);
                    if (!(gAtlasPlan[other].basin & ATLAS_LAKE_FLAG) || sScratch->phase.rain[other]
                        || gAtlasPlan[other].water != gAtlasPlan[id].water) continue;
                    sScratch->phase.rain[other] = 1; SetLakeLink(other,(d^1)+2);
                    sScratch->heap[sQueueTail++] = other;
                }
                if (sQueueHead == sQueueTail) sLabeling = FALSE;
            }
            else
            {
                if ((n->basin & ATLAS_LAKE_FLAG) && !sScratch->phase.rain[sAt])
                {
                    gAtlasPlanStats.lakes++; sScratch->phase.rain[sAt] = 1; SetLakeLink(sAt,1);
                    sQueueHead = 0; sQueueTail = 1; sScratch->heap[0] = sAt; sLabeling = TRUE;
                }
                if (++sAt == ATLAS_PLAN_COUNT) { if (sLabeling) sAt--; else Advance(); }
            }
        }
        else if (sStage == 9)
        {
            struct AtlasHabitat habitat;
            s32 y = (sAt / ATLAS_PLAN_WIDTH) * (2 * ATLAS_WORLD_HALF_HEIGHT / (ATLAS_PLAN_HEIGHT - 1)) - ATLAS_WORLD_HALF_HEIGHT;
            u8 waterform = n->height < ATLAS_PLAN_SEA ? ATLAS_SEA : (n->basin & ATLAS_LAKE_FLAG) ? ATLAS_LAKE : ATLAS_DRY;
            AtlasHabitat_Sample(y, n->height, n->rain, n->humidity, waterform, &habitat);
            if (n->height >= ATLAS_PLAN_SEA)
            {
                if (habitat.temperature < 70) gAtlasPlanStats.cold++;
                if (habitat.moisture > 155) gAtlasPlanStats.wet++;
            }
            gAtlasPlanStats.habitatChecksum = Mix(gAtlasPlanStats.habitatChecksum
                ^ ((u32)habitat.temperature << 24) ^ ((u32)habitat.humidity << 16)
                ^ ((u32)habitat.moisture << 8) ^ habitat.seasonalRange);
            if (++sAt == ATLAS_PLAN_COUNT) Advance();
        }
        else
        {
            u32 h = gAtlasPlanStats.checksum;
            h = Mix(h ^ ((u32)n->height << 24) ^ ((u32)n->rain << 16) ^ n->parent);
            gAtlasPlanStats.checksum = Mix(h ^ n->runoff ^ ((u32)n->continent << 16));
            gAtlasPlanStats.checksum = Mix(gAtlasPlanStats.checksum ^ n->basin ^ ((u32)n->water << 16) ^ ((u32)n->humidity << 24));
            if (++sAt == ATLAS_PLAN_COUNT)
            {
                Free(sScratch); sScratch = NULL; gAtlasPlanReady = TRUE; sStage = ATLAS_PLAN_STAGES;
                return TRUE;
            }
        }
    }
    return FALSE;
}
u8 AtlasPlan_Stage(void) { return sStage; }
bool8 AtlasPlan_Eroding(void) { return sEroding; }
bool8 AtlasPlan_ShapingOceans(void) { return sStage==2 && AtlasWorld_Generation()>=11 && !sOceanReady; }
u8 AtlasPlan_Progress(void)
{
    unsigned percent;
    if (sStage >= ATLAS_PLAN_STAGES) return 100;
    if (sStage == 0) percent=(u32)sAt * 7 / ATLAS_PLAN_COUNT;
    else if (sStage == 1) percent=7 + (u32)sAt * 7 / ATLAS_PLAN_COUNT;
    else if (sStage == 2) percent=14 + sRainPass * 48 / ATLAS_PLAN_HEIGHT;
    else if (sStage == 7 && AtlasWorld_Generation()>=4)
        percent=78+(sWaterPass?2:0)+(u32)sAt*2/ATLAS_PLAN_COUNT;
    else percent=62 + (sStage - 3) * 4 + (u32)sAt * 4 / ATLAS_PLAN_COUNT;
    if(AtlasWorld_Generation()<10)return percent;
    if(sEroding)return 45+(u32)sAt*5/ATLAS_PLAN_COUNT;
    if(!sEroded)return percent<=14?percent:14+(percent-14)*31/60;
    return 50+(percent-14)*50/86;
}
static u8 Blend(u32 a, u32 b, u32 c, u32 d, u32 fx, u32 fy)
{
    return ((a * (256 - fx) + b * fx) * (256 - fy)
        + (c * (256 - fx) + d * fx) * fy) >> 16;
}
static void SampleDetail(s32 x, s32 y, struct AtlasPlanSample *sample)
{
    sSampleLakeNode=ATLAS_PLAN_COUNT;
    u32 sx = (u32)x * ATLAS_PLAN_WIDTH, sy = (u32)(y + ATLAS_WORLD_HALF_HEIGHT) * (ATLAS_PLAN_HEIGHT - 1);
    u32 col = sx / ATLAS_WORLD_WIDTH, row = sy / (2 * ATLAS_WORLD_HALF_HEIGHT);
    u32 fx = (sx % ATLAS_WORLD_WIDTH) / (ATLAS_WORLD_WIDTH / 256);
    u32 fy = (sy % (2 * ATLAS_WORLD_HALF_HEIGHT)) / (2 * ATLAS_WORLD_HALF_HEIGHT / 256);
    u32 next = (col + 1) % ATLAS_PLAN_WIDTH, lower = row < ATLAS_PLAN_HEIGHT - 1 ? row + 1 : row;
    struct AtlasPlanNode *a = &gAtlasPlan[row * ATLAS_PLAN_WIDTH + col], *b = &gAtlasPlan[row * ATLAS_PLAN_WIDTH + next];
    struct AtlasPlanNode *c = &gAtlasPlan[lower * ATLAS_PLAN_WIDTH + col], *d = &gAtlasPlan[lower * ATLAS_PLAN_WIDTH + next];
    struct AtlasPlanNode *corners[4];
    u16 ids[4]; u8 k, lake = 0, chosenLevel = ATLAS_PLAN_SEA;
    u32 nearest = 0xFFFFFFFF; s32 lakeFloor = 255;
    if (fx > 255) fx = 255;
    if (fy > 255) fy = 255;
    /* Exact interval of coordinates with identical integer interpolation
     * inputs. Lake fitting also depends only on these inputs, not raw x/y. */
    sSampleX0 = (col * ATLAS_WORLD_WIDTH + fx * (ATLAS_WORLD_WIDTH / 256) + ATLAS_PLAN_WIDTH - 1) / ATLAS_PLAN_WIDTH;
    sSampleX1 = (col * ATLAS_WORLD_WIDTH + (fx == 255 ? ATLAS_WORLD_WIDTH : (fx + 1) * (ATLAS_WORLD_WIDTH / 256)) + ATLAS_PLAN_WIDTH - 1) / ATLAS_PLAN_WIDTH;
    sSampleY0 = (row * (2 * ATLAS_WORLD_HALF_HEIGHT) + fy * (2 * ATLAS_WORLD_HALF_HEIGHT / 256) + ATLAS_PLAN_HEIGHT - 2) / (ATLAS_PLAN_HEIGHT - 1) - ATLAS_WORLD_HALF_HEIGHT;
    sSampleY1 = (row * (2 * ATLAS_WORLD_HALF_HEIGHT) + (fy == 255 ? 2 * ATLAS_WORLD_HALF_HEIGHT : (fy + 1) * (2 * ATLAS_WORLD_HALF_HEIGHT / 256)) + ATLAS_PLAN_HEIGHT - 2) / (ATLAS_PLAN_HEIGHT - 1) - ATLAS_WORLD_HALF_HEIGHT;
    sSampleSeaContext=Blend(a->height<ATLAS_PLAN_SEA?255:0,b->height<ATLAS_PLAN_SEA?255:0,
        c->height<ATLAS_PLAN_SEA?255:0,d->height<ATLAS_PLAN_SEA?255:0,fx,fy);
    sample->height = Blend(a->height,b->height,c->height,d->height,fx,fy);
    sample->rain = Blend(a->rain,b->rain,c->rain,d->rain,fx,fy);
    sample->humidity = Blend(a->humidity,b->humidity,c->humidity,d->humidity,fx,fy);
    corners[0]=a;corners[1]=b;corners[2]=c;corners[3]=d;
    ids[0]=row*ATLAS_PLAN_WIDTH+col;ids[1]=row*ATLAS_PLAN_WIDTH+next;
    ids[2]=lower*ATLAS_PLAN_WIDTH+col;ids[3]=lower*ATLAS_PLAN_WIDTH+next;
    /* Flat basin patches; different spill levels cannot overlap as water. */
    for(k=0;k<4;k++)
    {
        struct AtlasPlanNode *n=corners[k];
        s32 dx=(s32)fx-(k%2?256:0),dy=(s32)fy-(k/2?256:0);
        s32 depth=(s32)n->water-n->height, radius,rx,ry,floor;
        u16 other;u32 distance;
        if(!(n->basin&ATLAS_LAKE_FLAG))continue;
        radius=64+depth*3;if(radius>112)radius=112;
        rx=ry=radius;
        other=Neighbor(ids[k],dx<0?1:0);
        if((gAtlasPlan[other].basin&ATLAS_LAKE_FLAG)&&gAtlasPlan[other].water==n->water)rx=144;
        other=Neighbor(ids[k],dy<0?2:3);
        if((gAtlasPlan[other].basin&ATLAS_LAKE_FLAG)&&gAtlasPlan[other].water==n->water)ry=144;
        if(dx>rx*5/4||dx<-rx*5/4||dy>ry*5/4||dy<-ry*5/4)continue;
        distance=(u32)(dx*dx)*65536/(rx*rx)+(u32)(dy*dy)*65536/(ry*ry);
        if(distance>98304)continue;
        if(distance<65536)
        {
            floor=n->water-depth+(u32)depth*distance/65536;
            if(!lake||distance<nearest){chosenLevel=n->water;nearest=distance;sSampleLakeNode=ids[k];}
            if(!lake||floor<lakeFloor)lakeFloor=floor;
            lake=1;
        }
        else if(!lake)
        {
            floor=n->water+1;
            /* Taper the fitted bank into the unmodified surrounding relief. */
            floor=(floor*(98304-distance)+(u32)sample->height*(distance-65536))/32768;
            if(distance<nearest){lakeFloor=floor;chosenLevel=n->water;nearest=distance;sSampleLakeNode=ids[k];}
        }
    }
    if(lakeFloor<255 && lakeFloor>sample->height)sample->height=lakeFloor;
    sample->water=chosenLevel;sample->lake=lake?1:nearest!=0xFFFFFFFF?2:0;

}
void AtlasPlan_SampleDetail(s32 x, s32 y, struct AtlasPlanSample *sample)
{
    if (!sSampleValid || x < sSampleX0 || x >= sSampleX1 || y < sSampleY0 || y >= sSampleY1)
    {
        SampleDetail(x, y, &sSample);
        sSampleValid = TRUE;
    }
    *sample = sSample;
}
void AtlasPlan_Sample(s32 x, s32 y, u8 *height, u8 *rain)
{
    struct AtlasPlanSample s;
    AtlasPlan_SampleDetail(x,y,&s); *height = s.height; *rain = s.rain;
}
u16 AtlasPlan_LakeId(s32 x,s32 y)
{
    struct AtlasPlanSample sample;
    if(!gAtlasPlanReady || y< -ATLAS_WORLD_HALF_HEIGHT || y>=ATLAS_WORLD_HALF_HEIGHT)return 0;
    x%=ATLAS_WORLD_WIDTH;if(x<0)x+=ATLAS_WORLD_WIDTH;
    AtlasPlan_SampleDetail(x,y,&sample);
    return sample.lake?LakeRoot(sSampleLakeNode):0;
}
/* Coarse shoreline context from the same four interpolation corners. A low
 * inland basin is not a coast. This never prepares detailed water or changes
 * the interpolation cache and adds no permanent distance field. */
bool8 AtlasPlan_HasSea(s32 x,s32 y)
{
    u32 col,row,next,lower;
    if(!gAtlasPlanReady || y< -ATLAS_WORLD_HALF_HEIGHT || y>=ATLAS_WORLD_HALF_HEIGHT)return FALSE;
    x%=ATLAS_WORLD_WIDTH;if(x<0)x+=ATLAS_WORLD_WIDTH;
    col=(u32)x*ATLAS_PLAN_WIDTH/ATLAS_WORLD_WIDTH;
    row=(u32)(y+ATLAS_WORLD_HALF_HEIGHT)*(ATLAS_PLAN_HEIGHT-1)/(2*ATLAS_WORLD_HALF_HEIGHT);
    next=(col+1)%ATLAS_PLAN_WIDTH;lower=row+1<ATLAS_PLAN_HEIGHT?row+1:row;
    return gAtlasPlan[row*ATLAS_PLAN_WIDTH+col].height<ATLAS_PLAN_SEA
        || gAtlasPlan[row*ATLAS_PLAN_WIDTH+next].height<ATLAS_PLAN_SEA
        || gAtlasPlan[lower*ATLAS_PLAN_WIDTH+col].height<ATLAS_PLAN_SEA
        || gAtlasPlan[lower*ATLAS_PLAN_WIDTH+next].height<ATLAS_PLAN_SEA;
}
u8 AtlasPlan_SeaContext(s32 x,s32 y)
{
    if(!gAtlasPlanReady || y< -ATLAS_WORLD_HALF_HEIGHT || y>=ATLAS_WORLD_HALF_HEIGHT)return 0;
    x%=ATLAS_WORLD_WIDTH;if(x<0)x+=ATLAS_WORLD_WIDTH;
    struct AtlasPlanSample ignored;AtlasPlan_SampleDetail(x,y,&ignored);
    return sSampleSeaContext;
}
bool8 AtlasPlan_IsIsland(u16 component)
{
    if(!gAtlasPlanReady || !component || (component&ATLAS_OCEAN_COMPONENT))return FALSE;
    if(sIslandClass.valid && sIslandClass.component==component)return sIslandClass.island;
    unsigned count=0;
    for(unsigned i=0;i<ATLAS_PLAN_COUNT;i++)
        if(gAtlasPlan[i].continent==component && ++count>=32)break;
    sIslandClass.component=component;sIslandClass.valid=TRUE;sIslandClass.island=count>0 && count<32;
    return sIslandClass.island;
}

bool8 AtlasPlan_CanyonDrain(u16 node)
{
    return gAtlasPlanReady && AtlasWorld_Generation()>=24 && node<ATLAS_PLAN_COUNT
        && (sCanyonOpen[node/8]&(1<<(node%8)));
}
