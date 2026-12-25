#include "global.h"
#include "atlas_world.h"
#include "atlas_plan.h"
#include "atlas_dune.h"
#include "atlas_water.h"
#include "atlas_waterfall_profile.h"
#include "atlas_landscape.h"
#include "atlas_gorge_profile.h"

/* Cache only short river pieces intersecting a 4 km tile-query neighborhood. */
#define WATER_BUCKET 4096
#define WATER_MARGIN 480
/* Sixteen candidate owners, each with four base pieces, at most one shore
 * split and one flare. Generations 15–17 retain all 96 possible main pieces.
 * Local creeks add at most 32 pieces: near a macro grid vertex at most four
 * cardinal corridors approach a bucket, each considering six nearby branches.
 * Between vertices at most two adjacent parts approach it. Geometry is culled
 * before validation. New generation21 banks reserve 96 main and 96 local slots;
 * at most 32 local parents and two children apiece fit without evicting main
 * channels. Generation26 adds two checked distributaries beside a retained flare:
 * at most 128 main + 96 local pieces, without evicting main channels.
 * Older generation21-25 admission retains 192 and generation18-20 retains 128.
 * Generations3-14 retain their original 24-piece admission cap. */
#define WATER_SEGMENTS 224
#define LEGACY_HEADWATER_SEGMENTS 192
#define DISTRIBUTARY_FLAG 0x4000
#define LEGACY_CREEK_SEGMENTS 128
#define HEADWATER_FLAG 0x80
#define CREEK_FLAG 0x8000
#define SMALL_FALL_MASK 0x70
#define GORGE_NEGATIVE_RAMP 1
#define GORGE_POSITIVE_RAMP 2
#define OUTLET_NEGATIVE_RAMP 3
#define OUTLET_POSITIVE_RAMP 4
#define OUTLET_CAPACITY 16
#define OUTLET_RAMP_OFFSET 12
#define WATER_T_ONE 16777216
#define COAST_ONE 1048576u
#define COAST_QUARTER (COAST_ONE / 4)
/* widthB's high bit marks a constant-width local creek. Bits 8–14 encode
 * its flat receiving fraction /128. Low bit 0x80 marks generation21 children;
 * bits 4..6 of flagged creek records (unused by their width1..10) retain
 * a validated compact-waterfall anchor variant in gen41; in gen42
 * they describe an independently admitted gorge and its ramp side.
 * TipWidth reads the separate physical width and never treats flags as width. */
struct RiverPiece { s16 ax, ay, bx, by; u16 ha, hb, width, widthB; };
EWRAM_DATA static struct RiverPiece sPieceBank[4][WATER_SEGMENTS] = {{{0}}};
/* A bank has exactly sixteen macro candidate owners. Retain their local slot
 * in four bits per piece, rather than a 16-bit global node per piece (448 B). */
EWRAM_DATA static u8 sOwnerSlots[4][(WATER_SEGMENTS+1)/2] = {{0}};
/* Retained by prepared bucket, not by world tile. Local full-piece ownership
 * means cache eviction/rebuild and neighboring buckets cannot disagree. */
struct RockOutlet {s16 x,y;u8 width,rows,top,bottom;};
_Static_assert(sizeof(struct RockOutlet)==8,"compact bedrock outlet");
EWRAM_DATA static struct RockOutlet sOutlets[4][OUTLET_CAPACITY]={{{0}}};
struct OutletPreparation {struct RockOutlet fall;s32 lastLip;u8 upper[4],gap[2],rowIndex,columnIndex;};
struct CreekLine {s32 ax,ay,bx,by;u16 ha,hb;u8 width,join;};
_Static_assert(sizeof(struct AtlasSmallFall)<=sizeof(struct CreekLine), "Small waterfall shares existing preparation scratch");
_Static_assert(sizeof(struct OutletPreparation)<=sizeof(struct CreekLine),"outlet shares existing preparation scratch");
struct GorgePreparation {u8 negativeGap,positiveGap;};
struct WaterBucket {
    s32 x,y,col,row;u32 stamp,coastLo,coastHi;u16 coastNode;
    u8 count,cursor,coastPhase,coastPart;bool8 valid,ready;
    union {struct CreekLine creek;struct AtlasSmallFall smallFall;struct GorgePreparation gorge;struct OutletPreparation outlet;};
    u8 microSlot,microProbe,microPass,startOrOutletCount,microEnd; /* reused after headwater preparation */
    u8 deltaProbe,deltaSea,deltaValid;
};
_Static_assert(sizeof(struct WaterBucket)==68,"preserve water cache ABI and historical observers");
EWRAM_DATA static struct WaterBucket sBuckets[4] = {{0}};
EWRAM_DATA static u8 sActive = 0;
EWRAM_DATA static u32 sClock = 0;
#define sPieces (sPieceBank[sActive])
#define sBucketX (sBuckets[sActive].x)
#define sBucketY (sBuckets[sActive].y)
#define sPieceCount (sBuckets[sActive].count)
static u32 Mix(u32 n)
{
    n ^= n >> 16; n *= 0x7FEB352D; n ^= n >> 15; n *= 0x846CA68B; return n ^ (n >> 16);
}
void AtlasWater_Reset(void) { memset(sBuckets, 0, sizeof(sBuckets)); sActive = 0; sClock = 0; }
static u8 ChannelLevel(u16 node)
{
    unsigned level=gAtlasPlan[node].water;
    if(AtlasWorld_Generation()>=24 && AtlasPlan_CanyonDrain(node) && level>ATLAS_PLAN_SEA+8)
    {
        unsigned cut=(level-ATLAS_PLAN_SEA-8)*3/4;if(cut>24)cut=24;
        level-=cut;
    }
    return level;
}
// The native waterfall animation flows south. Keep other directions, deltas,
// lakes, small creeks and level channels on their original profiles.
u8 AtlasWater_Drop(u16 node)
{
    if (AtlasWorld_Generation() < 28 || !gAtlasPlanReady || node >= ATLAS_PLAN_COUNT - ATLAS_PLAN_WIDTH)
        return 0;
    const struct AtlasPlanNode *n = &gAtlasPlan[node];
    if (n->parent != node + ATLAS_PLAN_WIDTH || (n->runoff < 600 && !AtlasWater_IsSmallRiver(node))
        || n->height < ATLAS_PLAN_SEA || gAtlasPlan[n->parent].height < ATLAS_PLAN_SEA
        || ((n->basin | gAtlasPlan[n->parent].basin) & ATLAS_LAKE_FLAG))
        return 0;
    int high = ChannelLevel(node), low = ChannelLevel(n->parent);
    if (low <= ATLAS_PLAN_SEA || high < low + 2)
        return 0;
    return high >= low + 6 ? 2 : 1;
}

void AtlasWater_Point(u16 node, u8 part, s32 *x, s32 *y, u16 *height)
{
    u16 parent = gAtlasPlan[node].parent;
    s32 ax = (u32)(node % ATLAS_PLAN_WIDTH) * ATLAS_WORLD_WIDTH / ATLAS_PLAN_WIDTH;
    s32 ay = (node / ATLAS_PLAN_WIDTH) * (2 * ATLAS_WORLD_HALF_HEIGHT / (ATLAS_PLAN_HEIGHT - 1)) - ATLAS_WORLD_HALF_HEIGHT;
    s32 bx = (u32)(parent % ATLAS_PLAN_WIDTH) * ATLAS_WORLD_WIDTH / ATLAS_PLAN_WIDTH;
    s32 by = (parent / ATLAS_PLAN_WIDTH) * (2 * ATLAS_WORLD_HALF_HEIGHT / (ATLAS_PLAN_HEIGHT - 1)) - ATLAS_WORLD_HALF_HEIGHT;
    s32 dx = bx - ax, dy = by - ay, jitter;
    if (dx > ATLAS_WORLD_WIDTH / 2) dx -= ATLAS_WORLD_WIDTH;
    if (dx < -ATLAS_WORLD_WIDTH / 2) dx += ATLAS_WORLD_WIDTH;
    *x = ax + dx * part / 4; *y = ay + dy * part / 4;
    if (part && part < 4)
    {
        jitter = (s32)(Mix(gAtlasWorldSeed ^ node ^ ((u32)part * 0x9E3779B1)) % 257) - 128;
        if (dx) *y += jitter * (ATLAS_WORLD_WIDTH / ATLAS_PLAN_WIDTH / 24) / 128;
        else *x += jitter * (2 * ATLAS_WORLD_HALF_HEIGHT / (ATLAS_PLAN_HEIGHT - 1) / 24) / 128;
    }
    if (*y < -ATLAS_WORLD_HALF_HEIGHT) *y = -ATLAS_WORLD_HALF_HEIGHT;
    if (*y >= ATLAS_WORLD_HALF_HEIGHT) *y = ATLAS_WORLD_HALF_HEIGHT - 1;
    *height = ((u32)ChannelLevel(node) * (4 - part) + (u32)ChannelLevel(parent) * part) * 64;

}
static s32 ClipParameter(s32 distance, s32 delta)
{
    s64 t = (s64)distance * WATER_T_ONE / delta;
    if (t < -WATER_T_ONE) return -WATER_T_ONE;
    if (t > 2 * WATER_T_ONE) return 2 * WATER_T_ONE;
    return t;
}
static bool8 ClipAxis(s32 start, s32 delta, s32 low, s32 high, s32 *first, s32 *last)
{
    s32 a, b, swap;
    if (!delta) return start >= low && start <= high;
    a = ClipParameter(low - start, delta);
    b = ClipParameter(high - start, delta);
    if (a > b) { swap = a; a = b; b = swap; }
    if (a > *first) *first = a;
    if (b < *last) *last = b;
    return *first <= *last;
}
static void AddTaper(s32 ax, s32 ay, s32 bx, s32 by, u16 ha, u16 hb, u16 width,u16 widthB)
{
    s32 first = 0, last = WATER_T_ONE, dx = bx - ax, dy = by - ay;
    struct RiverPiece *piece;
    s32 cacheMargin=AtlasWorld_Generation()>=17?2000:WATER_MARGIN;
    if (sPieceCount >= (AtlasWorld_Generation()>=26?WATER_SEGMENTS:AtlasWorld_Generation()>=21?LEGACY_HEADWATER_SEGMENTS:AtlasWorld_Generation()>=18?LEGACY_CREEK_SEGMENTS:AtlasWorld_Generation()>=15?96:24)) return;
    ax -= sBucketX * WATER_BUCKET; bx -= sBucketX * WATER_BUCKET;
    ay -= sBucketY * WATER_BUCKET; by -= sBucketY * WATER_BUCKET;
    /* Reject before fixed-point clipping, keeping parameter calculations bounded. */
    if ((ax < -cacheMargin && bx < -cacheMargin) || (ax > WATER_BUCKET + cacheMargin && bx > WATER_BUCKET + cacheMargin)
        || (ay < -cacheMargin && by < -cacheMargin) || (ay > WATER_BUCKET + cacheMargin && by > WATER_BUCKET + cacheMargin)) return;
    /* Short tapers retain their original endpoints. Re-clipping and rounding
     * their width ramp independently in adjacent buckets would create seams. */
    if(widthB)
    {
        s32 limit=AtlasWorld_Generation()>=18?16384:3000;
        if(dx< -limit || dx>limit || dy< -limit || dy>limit)return;
    }
    else if (!ClipAxis(ax, dx, -cacheMargin, WATER_BUCKET + cacheMargin, &first, &last)
        || !ClipAxis(ay, dy, -cacheMargin, WATER_BUCKET + cacheMargin, &first, &last)) return;
    piece = &sPieces[sPieceCount++];
    piece->ax = ax + (s64)dx * first / WATER_T_ONE; piece->ay = ay + (s64)dy * first / WATER_T_ONE;
    piece->bx = ax + (s64)dx * last / WATER_T_ONE; piece->by = ay + (s64)dy * last / WATER_T_ONE;
    piece->ha = ha + (s64)((s32)hb - ha) * first / WATER_T_ONE;
    piece->hb = ha + (s64)((s32)hb - ha) * last / WATER_T_ONE;
    piece->width=width;piece->widthB=0;
    if(widthB)
    {
        piece->width=width+(s64)((s32)widthB-width)*first/WATER_T_ONE;
        piece->widthB=width+(s64)((s32)widthB-width)*last/WATER_T_ONE;
    }
}
static void AddPiece(s32 ax,s32 ay,s32 bx,s32 by,u16 ha,u16 hb,u16 width)
{AddTaper(ax,ay,bx,by,ha,hb,width,0);}
static void UseBucket(s32 x, s32 y)
{
    s32 bx = x / WATER_BUCKET, by = AtlasTerrain_FloorDiv(y, WATER_BUCKET);
    s32 anchorX = bx*WATER_BUCKET+WATER_BUCKET/2, anchorY = by*WATER_BUCKET+WATER_BUCKET/2;
    u8 i, best = 0;
    for (i = 0; i < 4; i++)
    {
        if (sBuckets[i].valid && sBuckets[i].x == bx && sBuckets[i].y == by)
        { sActive = i; sBuckets[i].stamp = ++sClock; return; }
        if (!sBuckets[i].valid || sBuckets[i].stamp < sBuckets[best].stamp) best = i;
    }
    sActive = best;
    memset(&sBuckets[best], 0, sizeof(sBuckets[best]));
    sBucketX = bx; sBucketY = by;
    /* Candidate ownership belongs to the bucket, never its first visitor. */
    if(anchorX>=ATLAS_WORLD_WIDTH)anchorX=ATLAS_WORLD_WIDTH-1;
    if(anchorY>=ATLAS_WORLD_HALF_HEIGHT)anchorY=ATLAS_WORLD_HALF_HEIGHT-1;
    if(anchorY< -ATLAS_WORLD_HALF_HEIGHT)anchorY= -ATLAS_WORLD_HALF_HEIGHT;
    sBuckets[best].col = (u32)anchorX * ATLAS_PLAN_WIDTH / ATLAS_WORLD_WIDTH;
    sBuckets[best].row = (u32)(anchorY + ATLAS_WORLD_HALF_HEIGHT) * (ATLAS_PLAN_HEIGHT - 1) / (2 * ATLAS_WORLD_HALF_HEIGHT);
    sBuckets[best].valid = TRUE; sBuckets[best].stamp = ++sClock;
}
/* Receiving-shore fitting is bucket work, never a recursive water query. Each
 * step evaluates one point of the existing ground field. Keeping its scalar
 * bracket in the bucket lets neighboring frontiers interleave safely. */
static void CoastPoint(u16 node, u32 t, s32 *x, s32 *y)
{
    u8 part = t / COAST_QUARTER;
    s32 ax,ay,bx,by;u16 unused;
    if(part==4){part=3;}
    t-=part*COAST_QUARTER;
    AtlasWater_Point(node,part,&ax,&ay,&unused);
    AtlasWater_Point(node,part+1,&bx,&by,&unused);
    *x=ax+(s64)(bx-ax)*t/COAST_QUARTER;
    *y=ay+(s64)(by-ay)*t/COAST_QUARTER;
}
static bool8 ReceiverStep(struct WaterBucket *b,u16 node)
{
    u32 t;s32 x,y;struct AtlasPlanSample plan;u8 ground;
    struct AtlasPlanNode *parent=&gAtlasPlan[gAtlasPlan[node].parent];
    if(!b->coastPhase || b->coastNode!=node)
    {b->coastNode=node;b->coastPhase=1;b->coastPart=0;b->coastLo=0;b->coastHi=COAST_ONE;
     b->deltaProbe=b->deltaSea=b->deltaValid=0;}
    if(b->coastPhase==3)return TRUE;
    t=b->coastPhase==1?b->coastPart*COAST_QUARTER:b->coastLo+(b->coastHi-b->coastLo)/2;
    CoastPoint(node,t,&x,&y);
    ground=AtlasTerrain_GroundHeight(x,y,&plan);
    if(parent->height<ATLAS_PLAN_SEA ? ground<ATLAS_PLAN_SEA
        : plan.lake==1 && plan.water==parent->water && ground+1<plan.water)
    {
        b->coastHi=t;
        if(b->coastPhase==1)b->coastPhase=b->coastPart?2:3;
    }
    else
    {
        b->coastLo=t;
        if(b->coastPhase==1 && ++b->coastPart==5)b->coastPhase=3;
    }
    if(b->coastPhase==2 && b->coastHi-b->coastLo<=1)b->coastPhase=3;
    return FALSE;
}
u8 AtlasWater_MouthStep(u16 node,s32 *x,s32 *y,s32 *dx,s32 *dy)
{
    s32 ax,ay;u16 unused;struct WaterBucket *b;
    if(node>=ATLAS_PLAN_COUNT || gAtlasPlan[node].parent==node
        || gAtlasPlan[node].parent>=ATLAS_PLAN_COUNT
        || gAtlasPlan[gAtlasPlan[node].parent].height>=ATLAS_PLAN_SEA)return 2;
    AtlasWater_Point(node,0,&ax,&ay,&unused);
    UseBucket(ax,ay);b=&sBuckets[sActive];
    if(!ReceiverStep(b,node))return 0;
    if(!b->coastHi || b->coastLo>=COAST_ONE)return 2;
    CoastPoint(node,b->coastLo,x,y);
    {
        u8 part=b->coastLo/COAST_QUARTER;
        s32 bx,by,length;
        AtlasWater_Point(node,part,&ax,&ay,&unused);
        AtlasWater_Point(node,part+1,&bx,&by,&unused);
        *dx=bx-ax;*dy=by-ay;
        length=*dx<0?-*dx:*dx;
        if((*dy<0?-*dy:*dy)>length)length=*dy<0?-*dy:*dy;
        if(length){*dx=*dx*512/length;*dy=*dy*512/length;}
    }
    return 1;
}
static u16 ReceiverLevel(u16 node,u32 t,u32 coast)
{
    struct AtlasPlanNode *parent=&gAtlasPlan[gAtlasPlan[node].parent];
    u32 base=(parent->height<ATLAS_PLAN_SEA?ATLAS_PLAN_SEA:parent->water)*256u;
    u32 rise=ChannelLevel(node)*256u-base;
    if(t>=coast)return base;
    return base+(s64)rise*(coast-t)/coast;
}
/* Flared lowland river outlets; this does not simulate tides or salinity. */
bool8 AtlasWater_IsEstuary(u16 id)
{
    if(AtlasWorld_Generation()<15 || id>=ATLAS_PLAN_COUNT)return FALSE;
    const struct AtlasPlanNode *n=&gAtlasPlan[id];
    return n->height>=ATLAS_PLAN_SEA && n->water<=ATLAS_PLAN_SEA+30 && n->runoff>=600
        && n->parent<ATLAS_PLAN_COUNT && n->parent!=id
        && gAtlasPlan[n->parent].height<ATLAS_PLAN_SEA
        && Mix(gAtlasWorldSeed^id^0x45535455u)%3!=0;
}
/* Canonical two-way mouth split. Whole short endpoints are retained in every
 * bucket, just like local creeks. The parent stays intact and owns the junction.
 * These are low-gradient coastal channels, not simulated deposited delta land. */
static bool8 DistributaryLine(const struct WaterBucket *b,u16 id,u8 side,struct CreekLine *line)
{
    if(AtlasWorld_Generation()<26 || !AtlasWater_IsEstuary(id) || !b->coastHi || b->coastLo>=COAST_ONE)return FALSE;
    u32 coast=b->coastHi,start=(coast-1)/COAST_QUARTER*COAST_QUARTER;
    s32 cx,cy,ax,ay;CoastPoint(id,coast,&cx,&cy);CoastPoint(id,start,&ax,&ay);
    s32 dx=cx-ax,dy=cy-ay,length=dx<0?-dx:dx;
    if((dy<0?-dy:dy)>length)length=dy<0?-dy:dy;
    if(length<1800)return FALSE;
    u32 root=coast-(s64)(coast-start)*1600/length;
    /* Half a height bin of clearance keeps the canonical main-channel root
     * at the same integer receiving plane after bucket clipping/rounding. */
    if(ReceiverLevel(id,root,coast)>ATLAS_PLAN_SEA*256+128)return FALSE;
    s32 sign=side?1:-1;
    line->ax=cx-(s64)dx*1600/length;line->ay=cy-(s64)dy*1600/length;
    line->bx=cx+(s64)dx*512/length-(s64)dy*640*sign/length;
    line->by=cy+(s64)dy*512/length+(s64)dx*640*sign/length;
    if(line->ay<=-ATLAS_WORLD_HALF_HEIGHT+16 || line->ay>=ATLAS_WORLD_HALF_HEIGHT-16
     || line->by<=-ATLAS_WORLD_HALF_HEIGHT+16 || line->by>=ATLAS_WORLD_HALF_HEIGHT-16)return FALSE;
    unsigned width=(24+gAtlasPlan[id].runoff/128)/3;if(width>48)width=48;
    line->width=width;line->ha=line->hb=ATLAS_PLAN_SEA*256;return TRUE;
}
/* One canonical ground probe per warm step. Both complete branches must pass;
 * neither a bucket's first visitor nor its clipped local view can admit one. */
static bool8 DistributaryStep(struct WaterBucket *b,u16 id)
{
    struct CreekLine line;
    if(AtlasWorld_Generation()<26 || !AtlasWater_IsEstuary(id) || b->deltaProbe==35)return TRUE;
    unsigned side=b->deltaProbe/17,probe=b->deltaProbe%17;
    if(!DistributaryLine(b,id,side,&line))goto reject;
    s32 x=line.ax+(s64)(line.bx-line.ax)*probe/16,y=line.ay+(s64)(line.by-line.ay)*probe/16;
    struct AtlasPlanSample plan;unsigned height=AtlasTerrain_GroundHeight(x,y,&plan);
    if(plan.lake || height>ATLAS_PLAN_SEA+12 || (!probe && height<ATLAS_PLAN_SEA)
     || (probe==16 && height>=ATLAS_PLAN_SEA) || (b->deltaSea && height>=ATLAS_PLAN_SEA))goto reject;
    if(height<ATLAS_PLAN_SEA)b->deltaSea=TRUE;
    if(++b->deltaProbe==17)b->deltaSea=FALSE;
    if(b->deltaProbe==34){b->deltaProbe=35;b->deltaValid=TRUE;}
    return FALSE;
reject:
    b->deltaProbe=35;b->deltaValid=FALSE;return TRUE;
}
bool8 AtlasWater_IsTributary(u16 id)
{
    struct AtlasPlanNode *n,*parent;
    if(id>=ATLAS_PLAN_COUNT)return FALSE;
    n=&gAtlasPlan[id];if(n->parent>=ATLAS_PLAN_COUNT)return FALSE;
    parent=&gAtlasPlan[n->parent];
    /* Older worlds reveal only the first tier beside a main channel. New
     * worlds retain qualifying upstream tributaries throughout that graph. */
    return n->height>=ATLAS_PLAN_SEA && n->runoff>=240 && n->runoff<600
        && n->parent!=id && parent->height>=ATLAS_PLAN_SEA && parent->runoff>=(AtlasWorld_Generation()>=16?240:600);
}
bool8 AtlasWater_IsSmallRiver(u16 id)
{
    if(AtlasWorld_Generation()<16)return AtlasWater_IsTributary(id);
    if(id>=ATLAS_PLAN_COUNT)return FALSE;
    const struct AtlasPlanNode *n=&gAtlasPlan[id];
    if(n->height<ATLAS_PLAN_SEA || n->runoff<240 || n->runoff>=600
     || n->parent>=ATLAS_PLAN_COUNT || n->parent==id)return FALSE;
    /* Every selected edge continues into another qualifying small/main edge,
     * a receiving lake, or the sea. No isolated random stream is fabricated. */
    return gAtlasPlan[n->parent].height<ATLAS_PLAN_SEA
        || gAtlasPlan[n->parent].runoff>=240;
}
static s32 BankReach(s32 width);
static u8 PieceHeight(const struct RiverPiece *p,s32 dot,s32 length);
bool8 AtlasWater_CreekSource(u16 id)
{
    if(AtlasWorld_Generation()<18 || !gAtlasPlanReady || id>=ATLAS_PLAN_COUNT)return FALSE;
    const struct AtlasPlanNode *n=&gAtlasPlan[id];
    if(n->height<ATLAS_PLAN_SEA || n->rain<80 || n->parent>=ATLAS_PLAN_COUNT || n->parent==id
     || (n->runoff<600 && !AtlasWater_IsSmallRiver(id)))return FALSE;
    const struct AtlasPlanNode *parent=&gAtlasPlan[n->parent];
    return parent->height>=ATLAS_PLAN_SEA
        && !(n->basin&ATLAS_LAKE_FLAG) && !(parent->basin&ATLAS_LAKE_FLAG);
}
/* A shared, seed-only branch geometry. Preparation and inspection use the same
 * root identity; bucket position never changes its shape or validation points. */
static bool8 CreekGeometry(u16 id,u8 part,s32 index,u8 side,struct CreekLine *line)
{
    if(!AtlasWater_CreekSource(id) || part>=4 || index<1 || index>16)return FALSE;
    s32 ax,ay,bx,by,dx,dy,length;u16 ha,hb;
    AtlasWater_Point(id,part,&ax,&ay,&ha);AtlasWater_Point(id,part+1,&bx,&by,&hb);
    dx=bx-ax;dy=by-ay;length=dx<0?-dx:dx;
    if((dy<0?-dy:dy)>length)length=dy<0?-dy:dy;
    s32 at=index*8192;
    if(at>=length-1024)return FALSE;
    u32 h=Mix(gAtlasWorldSeed^id*0x9E3779B1u^part*0x85EBCA77u^index*0xC2B2AE3Du^side*0x27D4EB2Fu);
    if((h>>24)>gAtlasPlan[id].rain)return FALSE;
    s32 branch=4096+(h&4095),up=(h>>12)&2047,sign=side?1:-1;
    line->bx=ax+(s64)dx*at/length;line->by=ay+(s64)dy*at/length;
    line->ax=line->bx+(s64)(-dy)*branch*sign/length-(s64)dx*up/length;
    line->ay=line->by+(s64)dx*branch*sign/length-(s64)dy*up/length;
    if(line->ay<=-ATLAS_WORLD_HALF_HEIGHT+16 || line->ay>=ATLAS_WORLD_HALF_HEIGHT-16
     || line->by<=-ATLAS_WORLD_HALF_HEIGHT+16 || line->by>=ATLAS_WORLD_HALF_HEIGHT-16)return FALSE;
    line->hb=ha+(s64)((s32)hb-ha)*at/length;line->ha=0;
    unsigned width=2+gAtlasPlan[id].runoff/512;if(width>10)width=10;
    line->width=width;
    unsigned parentWidth=gAtlasPlan[id].runoff<600?8+gAtlasPlan[id].runoff/32:24+gAtlasPlan[id].runoff/128;
    if(parentWidth>400)parentWidth=400;
    unsigned join=(parentWidth+BankReach(parentWidth)+64)*128/branch;
    line->join=join>64?64:join;
    return TRUE;
}
bool8 AtlasWater_CreekProbe(u16 node,u8 attempt,s32 *x,s32 *y)
{
    struct CreekLine line;
    if(!x || !y || attempt>=128 || !CreekGeometry(node,attempt/32,(attempt%32)/2+1,attempt&1,&line))return FALSE;
    *x=line.bx+(line.ax-line.bx)/2;*y=line.by+(line.ay-line.by)/2;return TRUE;
}
bool8 AtlasWater_SmallFallSearchProbe(u16 node,u8 attempt,u8 part,s32 *x,s32 *y)
{
    struct CreekLine line;
    if(!x || !y || attempt>=128 || part>=3
        || !CreekGeometry(node,attempt/32,(attempt%32)/2+1,attempt&1,&line))
        return FALSE;
    /* Midpoint first, then the two deterministic child-joining points. */
    unsigned numerator=part==0 ? 1 : part,denominator=part==0 ? 2 : 3;
    *x=line.ax+(s64)(line.bx-line.ax)*numerator/denominator;
    *y=line.ay+(s64)(line.by-line.ay)*numerator/denominator;
    s32 wx=*x%ATLAS_WORLD_WIDTH;if(wx<0)wx+=ATLAS_WORLD_WIDTH;
    for(unsigned prior=0;prior<part;prior++)
    {
        numerator=prior==0?1:prior;denominator=prior==0?2:3;
        s32 xx=line.ax+(s64)(line.bx-line.ax)*numerator/denominator;
        s32 yy=line.ay+(s64)(line.by-line.ay)*numerator/denominator;
        xx%=ATLAS_WORLD_WIDTH;if(xx<0)xx+=ATLAS_WORLD_WIDTH;
        if(xx/WATER_BUCKET==wx/WATER_BUCKET
            && AtlasTerrain_FloorDiv(yy,WATER_BUCKET)==AtlasTerrain_FloorDiv(*y,WATER_BUCKET))
            return FALSE;
    }
    return TRUE;
}
/* Match the existing channel's integer receiving surface in the root's own
 * canonical bucket, independent of the bucket currently preparing the creek. */
static bool8 CreekRootLevel(u16 id,u8 part,s32 shift,struct CreekLine *line)
{
    s32 ax,ay,bx,by;u16 ha,hb;
    AtlasWater_Point(id,part,&ax,&ay,&ha);AtlasWater_Point(id,part+1,&bx,&by,&hb);
    s32 raw=line->bx-shift,x=raw%ATLAS_WORLD_WIDTH;if(x<0)x+=ATLAS_WORLD_WIDTH;
    s32 wrap=x-raw,originX=x/WATER_BUCKET*WATER_BUCKET;
    s32 originY=AtlasTerrain_FloorDiv(line->by,WATER_BUCKET)*WATER_BUCKET;
    ax+=wrap-originX;bx+=wrap-originX;ay-=originY;by-=originY;
    s32 dx=bx-ax,dy=by-ay,first=0,last=WATER_T_ONE;
    if(!ClipAxis(ax,dx,-2000,WATER_BUCKET+2000,&first,&last)
     || !ClipAxis(ay,dy,-2000,WATER_BUCKET+2000,&first,&last))return FALSE;
    struct RiverPiece p={0};
    p.ax=ax+(s64)dx*first/WATER_T_ONE;p.ay=ay+(s64)dy*first/WATER_T_ONE;
    p.bx=ax+(s64)dx*last/WATER_T_ONE;p.by=ay+(s64)dy*last/WATER_T_ONE;
    p.ha=ha+(s64)((s32)hb-ha)*first/WATER_T_ONE;p.hb=ha+(s64)((s32)hb-ha)*last/WATER_T_ONE;
    dx=p.bx-p.ax;dy=p.by-p.ay;
    s32 px=x-originX-p.ax,py=line->by-originY-p.ay;
    line->hb=PieceHeight(&p,px*dx+py*dy,dx*dx+dy*dy)*256;
    return TRUE;
}
/* At most one ground probe per preparation step. All main pieces are complete
 * before this second pass, so an added creek never takes their water ownership. */
static bool8 CreekStep(struct WaterBucket *b,u16 id,u8 part,s32 shift)
{
    s32 ax,ay,bx,by;u16 unused;
    AtlasWater_Point(id,part,&ax,&ay,&unused);AtlasWater_Point(id,part+1,&bx,&by,&unused);
    s32 dx=bx-ax,dy=by-ay;bool8 horizontal=(dx<0?-dx:dx)>(dy<0?-dy:dy);
    s32 offset=horizontal?b->x*WATER_BUCKET+WATER_BUCKET/2-ax-shift:b->y*WATER_BUCKET+WATER_BUCKET/2-ay;
    if(horizontal?dx<0:dy<0)offset=-offset;
    s32 nearest=AtlasTerrain_FloorDiv(offset,8192);
    while(b->microSlot<6)
    {
        struct CreekLine *line=&b->creek;
        if(!b->microProbe)
        {
            s32 index=nearest-1+b->microSlot/2;
            if(!CreekGeometry(id,part,index,b->microSlot&1,line)){b->microSlot++;continue;}
            line->ax+=shift;line->bx+=shift;
            s32 margin=line->width+BankReach(line->width);
            if(AtlasWorld_Generation()>=21 && margin<1900)margin=1900;
            s32 left=b->x*WATER_BUCKET-margin,right=(b->x+1)*WATER_BUCKET+margin;
            s32 top=b->y*WATER_BUCKET-margin,bottom=(b->y+1)*WATER_BUCKET+margin;
            if((line->ax<left && line->bx<left) || (line->ax>right && line->bx>right)
             || (line->ay<top && line->by<top) || (line->ay>bottom && line->by>bottom))
            {b->microSlot++;continue;}
            if(!CreekRootLevel(id,part,shift,line)){b->microSlot++;continue;}
            b->microProbe=17;
        }
        unsigned probe=b->microProbe;
        if(probe==17)
        {
            struct AtlasPlanSample rootPlan;
            unsigned height=AtlasTerrain_GroundHeight(line->bx,line->by,&rootPlan);
            if(rootPlan.lake || AtlasDune_Envelope(line->bx,line->by,&rootPlan) || height*256<line->hb){b->microProbe=0;b->microSlot++;}
            else b->microProbe=16;
            return FALSE;
        }
        s32 x=line->bx+(s64)(line->ax-line->bx)*probe/16;
        s32 y=line->by+(s64)(line->ay-line->by)*probe/16;
        struct AtlasPlanSample plan;unsigned height=AtlasTerrain_GroundHeight(x,y,&plan);
        if(probe==16 && height>=2)
        {
            u32 head=(height-2)*256,limit=line->hb+6*256;
            line->ha=head<limit?head:limit;
        }
        unsigned along=probe*128,flat=line->join*16;
        u32 surface=line->hb;
        if(along>flat && line->ha>=line->hb)
            surface+=(u32)(line->ha-line->hb)*(along-flat)/((128-line->join)*16);
        if(plan.lake || AtlasDune_Envelope(x,y,&plan) || line->ha<line->hb+64 || height*256<surface+512)
        {b->microProbe=0;b->microSlot++;return FALSE;}
        if(!--b->microProbe)
        {
            unsigned before=sPieceCount;
            AddTaper(line->ax,line->ay,line->bx,line->by,line->ha,line->hb,line->width,line->width);
            if(sPieceCount>before)sPieces[before].widthB=CREEK_FLAG|((u16)line->join<<8)|line->width;
            b->microSlot++;
        }
        return FALSE;
    }
    b->microSlot=0;return TRUE;
}
/* A second, bounded tributary level. Parent endpoints are retained whole,
 * so root identity, receiving height and validation points agree in every bank. */
static bool8 HeadwaterGeometry(s32 ox,s32 oy,const struct RiverPiece *parent,u8 slot,struct CreekLine *line)
{
    s32 dx=parent->bx-parent->ax,dy=parent->by-parent->ay;
    s32 length=dx<0?-dx:dx;if((dy<0?-dy:dy)>length)length=dy<0?-dy:dy;
    if(!length || slot>=2 || !(parent->widthB&CREEK_FLAG))return FALSE;
    s32 lx=parent->ax+dx*(slot+1)/3,ly=parent->ay+dy*(slot+1)/3;
    line->bx=ox+lx;line->by=oy+ly;
    s32 wrapped=line->bx%ATLAS_WORLD_WIDTH;if(wrapped<0)wrapped+=ATLAS_WORLD_WIDTH;
    u32 hash=Mix(gAtlasWorldSeed^(u32)wrapped*0x9E3779B1u^(u32)line->by*0x85EBCA77u^0x48454144u);
    if((hash>>24)>=224)return FALSE;
    s32 branch=512+(hash&1023),up=(hash>>10)&255,sign=(hash&0x10000)?1:-1;
    /* Upstream is -parent direction: A is its head and B its receiver. */
    line->ax=line->bx-(s64)dy*branch*sign/length-(s64)dx*up/length;
    line->ay=line->by+(s64)dx*branch*sign/length-(s64)dy*up/length;
    if(line->ay<=-ATLAS_WORLD_HALF_HEIGHT+16 || line->ay>=ATLAS_WORLD_HALF_HEIGHT-16)return FALSE;
    s32 dot=(lx-parent->ax)*dx+(ly-parent->ay)*dy;
    line->hb=PieceHeight(parent,dot,dx*dx+dy*dy)*256;line->ha=0;
    line->width=1+parent->width/4;if(line->width>3)line->width=3;
    unsigned join=(parent->width+BankReach(parent->width)+16)*128/branch;
    line->join=join>64?64:join;return TRUE;
}
/* GEO43 can skip thousands of unrelated buckets without knowing or
 * registering a destination: derive the child's real uncut endpoints
 * with the identical seed/owner geometry as native preparation. The
 * cheap macro envelope is deliberately broader than the rock sill, to
 * allow local noise. Full bucket ownership, bedrock and collision are
 * still verified by exactly the normal gameplay path. */
bool8 AtlasWater_OutletSearchProbe(u16 node,u8 attempt,u8 slot,s32 *x,s32 *y)
{
    struct CreekLine parent,child;
    if (!x || !y || slot>=2 || attempt>=128 || AtlasWorld_Generation()<43
        || !CreekGeometry(node,attempt/32,(attempt%32)/2+1,attempt&1,&parent)
        || parent.width>=8) return FALSE;
    s32 ox=AtlasTerrain_FloorDiv(parent.ax,WATER_BUCKET)*WATER_BUCKET;
    s32 oy=AtlasTerrain_FloorDiv(parent.ay,WATER_BUCKET)*WATER_BUCKET;
    struct RiverPiece piece={(s16)(parent.ax-ox),(s16)(parent.ay-oy),
        (s16)(parent.bx-ox),(s16)(parent.by-oy),parent.ha,parent.hb,parent.width,
        CREEK_FLAG|((u16)parent.join<<8)|parent.width};
    if(!HeadwaterGeometry(ox,oy,&piece,slot,&child))return FALSE;
    int dx=child.bx-child.ax,dy=child.by-child.ay;
    if(dy<128 || (dx<0?-dx:dx)*2>dy) return FALSE;
    s32 wx=child.ax+dx/2,wy=child.ay+dy/2;
    wx%=ATLAS_WORLD_WIDTH;if(wx<0)wx+=ATLAS_WORLD_WIDTH;
    s32 bx=wx/WATER_BUCKET*WATER_BUCKET,by=AtlasTerrain_FloorDiv(wy,WATER_BUCKET)*WATER_BUCKET;
    s32 shift=wx-(child.ax+dx/2);
    if(child.ax+shift-bx<100 || child.ax+shift-bx>=WATER_BUCKET-100
        || child.bx+shift-bx<100 || child.bx+shift-bx>=WATER_BUCKET-100
        || child.ay-by<100 || child.by-by>=WATER_BUCKET-100) return FALSE;
    struct AtlasPlanSample sample;AtlasPlan_SampleDetail(wx,wy,&sample);
    if(sample.height<146 || sample.height>188)return FALSE;
    /* Same end-cap inequalities used later by CreekStep/HeadwaterStep:
     * narrow away flat, flooded or impossible tributaries before warming
     * a whole 4km bank. This does not manufacture or authorize an outlet. */
    if(!CreekRootLevel(node,attempt/32,0,&parent))return FALSE;
    unsigned h=AtlasTerrain_GroundHeight(parent.ax,parent.ay,&sample);
    if(sample.lake || h<2 || (h-2)*256<parent.hb+64u)return FALSE;
    unsigned head=(h-2)*256,cap=parent.hb+6u*256;
    piece.ha=head<cap?head:cap;piece.hb=parent.hb;
    s32 px=child.bx-parent.ax,py=child.by-parent.ay;
    int vx=parent.bx-parent.ax,vy=parent.by-parent.ay;
    unsigned receiving=PieceHeight(&piece,px*vx+py*vy,vx*vx+vy*vy);
    h=AtlasTerrain_GroundHeight(child.ax,child.ay,&sample);
    if(sample.lake || h<receiving+4)return FALSE;
    *x=wx;*y=wy;return TRUE;
}

static void HeadwaterAdvance(struct WaterBucket *b)
{
    b->microProbe=0;
    if(++b->microSlot==2){b->microSlot=0;b->cursor++;}
}
static void SmallFallPrepare(struct WaterBucket *b);
static void GorgePrepare(struct WaterBucket *b);
static void OutletPrepare(struct WaterBucket *b);
static void HeadwaterStep(struct WaterBucket *b)
{
    while(b->cursor<b->microEnd)
    {
        struct CreekLine *line=&b->creek;
        if(!b->microProbe)
        {
            if(!HeadwaterGeometry(b->x*WATER_BUCKET,b->y*WATER_BUCKET,&sPieces[b->cursor],b->microSlot,line))
            {HeadwaterAdvance(b);continue;}
            s32 margin=line->width+BankReach(line->width);
            s32 left=b->x*WATER_BUCKET-margin,right=(b->x+1)*WATER_BUCKET+margin;
            s32 top=b->y*WATER_BUCKET-margin,bottom=(b->y+1)*WATER_BUCKET+margin;
            if((line->ax<left && line->bx<left) || (line->ax>right && line->bx>right)
             || (line->ay<top && line->by<top) || (line->ay>bottom && line->by>bottom))
            {HeadwaterAdvance(b);continue;}
            b->microProbe=17;
        }
        unsigned probe=b->microProbe;struct AtlasPlanSample plan;
        if(probe==17)
        {
            unsigned height=AtlasTerrain_GroundHeight(line->bx,line->by,&plan);
            if(plan.lake || plan.rain<96 || AtlasDune_Envelope(line->bx,line->by,&plan) || height*256<line->hb)
                HeadwaterAdvance(b);
            else b->microProbe=16;
            return;
        }
        s32 x=line->bx+(s64)(line->ax-line->bx)*probe/16;
        s32 y=line->by+(s64)(line->ay-line->by)*probe/16;
        unsigned height=AtlasTerrain_GroundHeight(x,y,&plan);
        if(probe==16 && height>=2)
        {
            u32 head=(height-2)*256,limit=line->hb+3*256;
            line->ha=head<limit?head:limit;
        }
        unsigned along=probe*128,flat=line->join*16;
        u32 surface=line->hb;
        if(along>flat && line->ha>=line->hb)
            surface+=(u32)(line->ha-line->hb)*(along-flat)/((128-line->join)*16);
        if(plan.lake || AtlasDune_Envelope(x,y,&plan) || line->ha<line->hb+64 || height*256<surface+512)
        {HeadwaterAdvance(b);return;}
        if(!--b->microProbe)
        {
            unsigned before=sPieceCount;
            AddTaper(line->ax,line->ay,line->bx,line->by,line->ha,line->hb,line->width,line->width);
            if(sPieceCount>before)sPieces[before].widthB=CREEK_FLAG|HEADWATER_FLAG|((u16)line->join<<8)|line->width;
            HeadwaterAdvance(b);
        }
        return;
    }
    if(AtlasWorld_Generation()>=41)
    {
        b->microPass=3;
        b->cursor=b->microEnd;
        b->microSlot=1;
        b->microProbe=0;
    }
    else b->ready=TRUE;
}
static void PreparePart(void)
{
    struct WaterBucket *b = &sBuckets[sActive];
    if(b->microPass==4){OutletPrepare(b);return;}
    if(b->microPass==3)
    {
        if(AtlasWorld_Generation()>=42)GorgePrepare(b);
        else SmallFallPrepare(b);
        return;
    }
    if(b->microPass==2){HeadwaterStep(b);return;}
    u8 cursor = b->cursor, part = cursor % 4, node = cursor / 4;
    s32 gx = b->col + node % 4 - 1, gy = b->row + node / 4 - 1, shift = 0;
    u16 id, width;bool8 fit;
    if (gy < 0 || gy >= ATLAS_PLAN_HEIGHT) goto next;
    if (gx < 0) { gx += ATLAS_PLAN_WIDTH; shift = -ATLAS_WORLD_WIDTH; }
    if (gx >= ATLAS_PLAN_WIDTH) { gx -= ATLAS_PLAN_WIDTH; shift = ATLAS_WORLD_WIDTH; }
    id = gy * ATLAS_PLAN_WIDTH + gx;
    if (gAtlasPlan[id].height < ATLAS_PLAN_SEA || (gAtlasPlan[id].runoff < 600 && !AtlasWater_IsSmallRiver(id)) || gAtlasPlan[id].parent >= ATLAS_PLAN_COUNT || gAtlasPlan[id].parent == id) goto next;
    if(b->microPass)
    {
        if(AtlasWater_CreekSource(id) && !CreekStep(b,id,part,shift))return;
        goto next;
    }
    fit=gAtlasPlan[gAtlasPlan[id].parent].height<ATLAS_PLAN_SEA
        || ((gAtlasPlan[gAtlasPlan[id].parent].basin&ATLAS_LAKE_FLAG)
            && gAtlasPlan[id].water>gAtlasPlan[gAtlasPlan[id].parent].water);
    if(fit && !ReceiverStep(b,id))return;
    width = gAtlasPlan[id].runoff<600?8+gAtlasPlan[id].runoff/32:24+gAtlasPlan[id].runoff/128;
    if (width > 400) width = 400;
    {
        s32 ax, ay, bx, by; u16 ha, hb;bool8 distribute=FALSE;
        unsigned ownerStart=sPieceCount;
        AtlasWater_Point(id,part,&ax,&ay,&ha); AtlasWater_Point(id,part+1,&bx,&by,&hb);
        if(fit)
        {
            u32 start=part*COAST_QUARTER,end=start+COAST_QUARTER,coast=b->coastHi;
            ha=ReceiverLevel(id,start,coast);hb=ReceiverLevel(id,end,coast);
            if(coast>start && coast<end)
            {
                if(!DistributaryStep(b,id))return;
                distribute=b->deltaValid;
                s32 cx=ax+(s64)(bx-ax)*(coast-start)/COAST_QUARTER;
                s32 cy=ay+(s64)(by-ay)*(coast-start)/COAST_QUARTER;
                if(AtlasWater_IsEstuary(id))
                {
                    s32 dx=cx-ax,dy=cy-ay,length=dx<0?-dx:dx;
                    if((dy<0?-dy:dy)>length)length=dy<0?-dy:dy;
                    if(length>=128)
                    {
                        s32 span=length<3000?length:3000;
                        s32 ux=cx-(s64)dx*span/length,uy=cy-(s64)dy*span/length;
                        u32 t=coast-(s64)(coast-start)*span/length;
                        unsigned mouth=width*4;if(mouth>400)mouth=400;
                        AddTaper(ux+shift,uy,cx+shift,cy,ReceiverLevel(id,t,coast),hb,width,mouth);
                    }
                }
                AddPiece(ax+shift,ay,cx+shift,cy,ha,hb,width);
                ax=cx;ay=cy;ha=hb;
            }
        }
        AddPiece(ax+shift,ay,bx+shift,by,ha,hb,width);
        if(distribute)for(unsigned side=0;side<2;side++)
        {
            struct CreekLine line;
            if(DistributaryLine(b,id,side,&line))
            {
                unsigned before=sPieceCount;
                AddTaper(line.ax+shift,line.ay,line.bx+shift,line.by,line.ha,line.hb,line.width,line.width);
                if(sPieceCount>before)sPieces[before].widthB=DISTRIBUTARY_FLAG|line.width;
            }
        }
        for(unsigned i=ownerStart;i<sPieceCount;i++)
        {
            unsigned shift=(i&1)*4;
            sOwnerSlots[sActive][i/2]=(sOwnerSlots[sActive][i/2]&~(15u<<shift))|(node<<shift);
        }
    }
next:
    if (++b->cursor == 64)
    {
        if(AtlasWorld_Generation()>=18 && !b->microPass)
        {b->cursor=0;b->microPass=1;b->startOrOutletCount=b->count;}
        else if(AtlasWorld_Generation()>=21 && b->microPass==1)
        {b->microEnd=b->count;b->cursor=b->startOrOutletCount;b->microPass=2;b->microSlot=b->microProbe=0;}
        else b->ready=TRUE;
    }
}
static void Prepare(s32 x, s32 y)
{
    UseBucket(x, y);
    while (!sBuckets[sActive].ready) PreparePart();
}
bool8 AtlasWater_Prewarm(s32 x, s32 y)
{
    if (!gAtlasPlanReady || y < -ATLAS_WORLD_HALF_HEIGHT || y >= ATLAS_WORLD_HALF_HEIGHT) return TRUE;
    x %= ATLAS_WORLD_WIDTH; if (x < 0) x += ATLAS_WORLD_WIDTH;
    UseBucket(x, y);
    if (sBuckets[sActive].ready) return TRUE;
    PreparePart();
    return FALSE;
}
static u8 PieceHeight(const struct RiverPiece *p,s32 dot,s32 length)
{
    if ((p->ha ^ p->hb) < 256) return p->ha >> 8;
    if (dot <= 0 || !length) return p->ha >> 8;
    if(p->widthB&CREEK_FLAG)
    {
        unsigned join=(p->widthB>>8)&127;
        length=(s64)length*(128-join)/128;if(!length)length=1;
    }
    if (dot >= length) return p->hb >> 8;
    if ((p->ha >> 8) == (p->hb >> 8) + 1)
        return (s64)(p->ha-p->hb)*dot < (s64)((p->ha&255)+1)*length ? p->ha >> 8 : p->hb >> 8;
    return (p->ha + (s64)((s32)p->hb - p->ha)*dot/length) >> 8;
}
static u16 TipWidth(const struct RiverPiece *p)
{return (p->widthB&(CREEK_FLAG|DISTRIBUTARY_FLAG))?p->width:p->widthB;}
static s32 BankReach(s32 width)
{
    if(AtlasWorld_Generation()<17)return 80;
    s32 reach=width*16;
    return reach<80?80:reach>1600?1600:reach;
}

/* First compact-fall carrier: naturally narrow headwaters, not a
 * reduced-width main river. All changed portions of the short uncut
 * piece, including its bank fitting, must lie within one actual cache
 * bucket. This makes complete peer validation possible before publication
 * without relying on another bucket's admission order or adding RAM. */
static bool8 SmallFallCarrier(const struct WaterBucket *b,const struct RiverPiece *p)
{
    if((p->widthB&(CREEK_FLAG|HEADWATER_FLAG))!=(CREEK_FLAG|HEADWATER_FLAG)
        || p->width<1 || p->width>2 || (p->ha>>8)<(p->hb>>8)+2
        || (p->ha>>8)>(p->hb>>8)+3 || (p->hb>>8)<=ATLAS_PLAN_SEA)
        return FALSE;
    int dx=p->bx-p->ax,dy=p->by-p->ay;
    if(dy<128 || (dx<0?-dx:dx)*5>dy) return FALSE;
    /* BankReach is 80 for these widths; keep extra room for the ordinary
     * stencil and ensure the terminal partial bucket and polar rows are
     * not mistaken for full dry geometry. */
    const int margin=100;
    s32 originX=b->x*WATER_BUCKET,originY=b->y*WATER_BUCKET;
    return p->ax>=margin && p->bx>=margin && p->ay>=margin && p->by>=margin
        && p->ax<WATER_BUCKET-margin && p->bx<WATER_BUCKET-margin
        && p->ay<WATER_BUCKET-margin && p->by<WATER_BUCKET-margin
        && originX+p->ax<ATLAS_WORLD_WIDTH-margin && originX+p->bx<ATLAS_WORLD_WIDTH-margin
        && originY+p->ay> -ATLAS_WORLD_HALF_HEIGHT+margin
        && originY+p->by<ATLAS_WORLD_HALF_HEIGHT-margin;
}

/* Exact wet capsule test in cache-local integer coordinates. Used only
 * for narrow-feature qualification and the bounded prepared probe. */
static bool8 PieceNear(const struct RiverPiece *p,int x,int y,unsigned radius)
{
    int dx=p->bx-p->ax,dy=p->by-p->ay;
    int minX=p->ax<p->bx?p->ax:p->bx,maxX=p->ax>p->bx?p->ax:p->bx;
    int minY=p->ay<p->by?p->ay:p->by,maxY=p->ay>p->by?p->ay:p->by;
    int r=radius;
    if(x<minX-r || x>maxX+r || y<minY-r || y>maxY+r)return FALSE;
    s64 px=x-p->ax,py=y-p->ay,len=(s64)dx*dx+(s64)dy*dy;
    s64 dot=px*dx+py*dy;
    if(dot<=0 || !len)return px*px+py*py<=(s64)r*r;
    if(dot>=len){px=x-p->bx;py=y-p->by;return px*px+py*py<=(s64)r*r;}
    s64 cross=px*dy-py*dx;
    return cross*cross<=(s64)r*r*len;
}

/* Incised highland streams are not required to face south or be
 * waterfalls. The conservative whole-piece containment preserves the
 * same geometry in every cache and prevents the localized profile from
 * reaching another bucket or the longitude/polar boundary. */
static bool8 GorgeCarrier(const struct WaterBucket *b,const struct RiverPiece *p)
{
    if((p->widthB&(CREEK_FLAG|HEADWATER_FLAG))!=(CREEK_FLAG|HEADWATER_FLAG)
        || p->width<1 || p->width>2 || p->ha<=p->hb || (p->hb>>8)<=ATLAS_PLAN_SEA)
        return FALSE;
    int dx=p->bx-p->ax,dy=p->by-p->ay;
    int length=dx<0?-dx:dx;if((dy<0?-dy:dy)>length)length=dy<0?-dy:dy;
    unsigned flow=128-((p->widthB>>8)&127);
    if(length*(int)flow/128<144)return FALSE;
    const int margin=100;
    s32 ox=b->x*WATER_BUCKET,oy=b->y*WATER_BUCKET;
    return p->ax>=margin && p->bx>=margin && p->ay>=margin && p->by>=margin
        && p->ax<WATER_BUCKET-margin && p->bx<WATER_BUCKET-margin
        && p->ay<WATER_BUCKET-margin && p->by<WATER_BUCKET-margin
        && ox+p->ax<ATLAS_WORLD_WIDTH-margin && ox+p->bx<ATLAS_WORLD_WIDTH-margin
        && oy+p->ay> -ATLAS_WORLD_HALF_HEIGHT+margin && oy+p->by> -ATLAS_WORLD_HALF_HEIGHT+margin
        && oy+p->ay<ATLAS_WORLD_HALF_HEIGHT-margin && oy+p->by<ATLAS_WORLD_HALF_HEIGHT-margin;
}

static unsigned GorgeSide(const struct RiverPiece *p)
{
    unsigned code=(p->widthB&SMALL_FALL_MASK)>>4;
    if((p->widthB&(CREEK_FLAG|HEADWATER_FLAG))!=(CREEK_FLAG|HEADWATER_FLAG))return 0;
    if(AtlasWorld_Generation()>=43 && code>=OUTLET_NEGATIVE_RAMP && code<=OUTLET_POSITIVE_RAMP)return code-2;
    return code>=GORGE_NEGATIVE_RAMP && code<=GORGE_POSITIVE_RAMP?code:0;
}

static void GorgeAnchor(const struct RiverPiece *p,s32 *x,s32 *y)
{
    int flow=128-((p->widthB>>8)&127);
    *x=p->ax+(p->bx-p->ax)*flow/384;
    *y=p->ay+(p->by-p->ay)*flow/384;
}
static int GorgeLength(const struct RiverPiece *p)
{
    int dx=p->bx-p->ax,dy=p->by-p->ay;
    if(dx<0)dx=-dx;
    if(dy<0)dy=-dy;
    return dx>dy?dx:dy;
}
static bool8 GorgeClearAt(const struct RiverPiece *p,unsigned own,s32 x,s32 y)
{
    int dx=p->bx-p->ax,dy=p->by-p->ay,len=GorgeLength(p);
    for(int d=-24;d<=24;d+=24)
    {
        int cx=x+dx*d/len,cy=y+dy*d/len;
        for(unsigned i=0;i<sPieceCount;i++)
        {
            if(i==own)continue;
            const struct RiverPiece *other=&sPieces[i];
            unsigned radius=TipWidth(other);
            if(radius<other->width)radius=other->width;
            if(PieceNear(other,cx,cy,radius+48))return FALSE;
        }
    }
    return TRUE;
}

/* Independently qualify a raised landscape on both sides of the river
 * at three sections across a 48-cell corridor. Each preparation call
 * performs at most one pure pre-water terrain query. Near and far flank
 * samples verify that a real underlying highland supports the incision.
 * The ordinary channel's full original grade and width are untouched. */
static void GorgePrepare(struct WaterBucket *b)
{
    while(b->cursor<sPieceCount && !GorgeCarrier(b,&sPieces[b->cursor]))
    {b->cursor++;b->microProbe=0;}
    if(b->cursor>=sPieceCount)
    {
        if(AtlasWorld_Generation()<43)b->ready=TRUE;
        else {b->microPass=4;b->cursor=b->microEnd;b->startOrOutletCount=0;b->microSlot=b->microProbe=0;b->outlet.lastLip=-1;}
        return;
    }
    struct RiverPiece *p=&sPieces[b->cursor];
    if(!b->microProbe)
    {
        s32 x,y;GorgeAnchor(p,&x,&y);
        if(!GorgeClearAt(p,b->cursor,x,y)){b->cursor++;return;}
        b->gorge=(struct GorgePreparation){0};
    }
    unsigned probe=b->microProbe,section=probe/4,side=probe&1;
    int dx=p->bx-p->ax,dy=p->by-p->ay,len=GorgeLength(p);
    s32 x,y;GorgeAnchor(p,&x,&y);
    int along=(int)section*24-24;
    int across=(p->width+((probe&2)?8:4))*(side?1:-1);
    x+=dx*along/len+dy*across/len;
    y+=dy*along/len-dx*across/len;
    int dot=(x-p->ax)*dx+(y-p->ay)*dy,length=dx*dx+dy*dy;
    unsigned bed=PieceHeight(p,dot,length);
    struct AtlasGroundProfile ground;
    if(!AtlasTerrain_PreWaterProfile(b->x*WATER_BUCKET+x,b->y*WATER_BUCKET+y,&ground)
        || !ground.highland || ground.height<166 || ground.height<bed+ATLAS_GORGE_WALL_RISE
        || ground.height>bed+32)
    {b->cursor++;b->microProbe=0;return;}
    if(section==1 && (probe&2))
    {
        if(side)b->gorge.positiveGap=ground.height-bed;
        else b->gorge.negativeGap=ground.height-bed;
    }
    if(++b->microProbe==12)
    {
        /* Prefer the supported flank with the lesser grade change.
         * Equal slopes use the canonical upstream endpoint as tie-break. */
        unsigned chosen=b->gorge.negativeGap<b->gorge.positiveGap?GORGE_NEGATIVE_RAMP
            :b->gorge.positiveGap<b->gorge.negativeGap?GORGE_POSITIVE_RAMP
            :1+(((u32)(b->x*WATER_BUCKET+p->ax)^(u32)(b->y*WATER_BUCKET+p->ay)^gAtlasWorldSeed)&1);
        p->widthB|=(u16)chosen<<4;
        b->cursor++;b->microProbe=0;
    }
}

static const struct RockOutlet *Outlet(unsigned bucket,unsigned i)
{
    const struct RiverPiece *p=&sPieceBank[bucket][i];
    unsigned code=(p->widthB&SMALL_FALL_MASK)>>4;
    if((p->widthB&(CREEK_FLAG|HEADWATER_FLAG))!=(CREEK_FLAG|HEADWATER_FLAG)
        || code<OUTLET_NEGATIVE_RAMP || code>OUTLET_POSITIVE_RAMP || AtlasWorld_Generation()<43)return NULL;
    unsigned slot=(sOwnerSlots[bucket][i/2]>>((i&1)*4))&15;
    return slot<sBuckets[bucket].startOrOutletCount?&sOutlets[bucket][slot]:NULL;
}
static int AxisAt(const struct RiverPiece *p,int y)
{
    int dx=p->bx-p->ax,dy=p->by-p->ay,off=dx*(y-p->ay);
    return p->ax+(off+(off<0?-dy/2:dy/2))/dy;
}
static void NaturalSpan(const struct RiverPiece *p,int y,int *left,int *right)
{
    int cx=AxisAt(p,y);
    int lo=cx-p->width-1,hi=cx+p->width+1;
    while(lo<cx && !PieceNear(p,lo,y,p->width))lo++;
    while(hi>cx && !PieceNear(p,hi,y,p->width))hi--;
    *left=lo;*right=hi;
}
/* Integer raster of the natural capsule, before a short bedrock throat.
 * It may change by one cell between rows even for a near-vertical stream.
 * Align a tiny stretch through a proven step; reconnect both untouched
 * upstream and downstream banks. At most eight neighboring rows per join. */
static bool8 OutletSpan(const struct RiverPiece *p,const struct RockOutlet *f,
                        int y,int *left,int *right)
{
    if(!f)return FALSE;
    int row=y-f->y;
    if(row<=-12 || row>=f->rows+11)return FALSE;
    *left=f->x-(int)f->width/2;*right=*left+f->width-1;
    int natural=row< -3?-3-row:row>=(int)f->rows+3?row-f->rows-2:0;
    if(natural)
    {
        int lo,hi;NaturalSpan(p,y,&lo,&hi);
        /* Weighted integer nearest, symmetric for either bending direction. */
        *left=(*left*(9-natural)+lo*natural+4)/9;
        *right=(*right*(9-natural)+hi*natural+4)/9;
    }
    if(AtlasWorld_Generation()>=44 && row>f->rows)
    {
        /* A receiving scour basin broadens from the actual waterfall foot.
         * Shape the physical wet capsule, not just its painted color. It
         * rejoins the original channel before the established uphill ramp.
         * Unequal shoulder rows spread the outflow instead of stamping a
         * symmetric rectangle. Every wet tile is qualified before publish. */
        static const u8 shape[2][10]={{0,1,2,3,3,3,2,2,1,0},
                                     {1,2,3,3,3,2,2,1,1,0}};
        unsigned after=row-f->rows-1;
        unsigned mirror=(Mix((u32)f->x*0x9e3779b1u^(u32)f->y^gAtlasWorldSeed)>>29)&1;
        *left-=shape[mirror][after];
        *right+=shape[mirror^1][after];
    }
    return TRUE;
}
/* Near-bank ecology, cartography and physical collision use the same width.
 * Blend the adjusted cross-section back to the exact capsule at distance
 * 24 instead of changing the entire surrounding floodplain on one row.
 * The GBA only does the blend inside a short, already nominated outlet. */
static s64 OutletMetric(const struct RiverPiece *p,const struct RockOutlet *f,
                        int x,int y,s64 original,s64 unit)
{
    if(!f || y<=f->y-12 || y>=f->y+f->rows+11
        || x<f->x-32 || x>f->x+32)return original;
    int left,right;
    if(!OutletSpan(p,f,y,&left,&right))return original;
    int d=x<left?left-x:x>right?x-right:0;
    if(d>=24)return original;
    s64 fitted=d?(p->width+d)*(p->width+d)*unit:0;
    if(d<=8)return fitted;
    return (fitted*(24-d)+original*(d-8))/16;
}
static bool8 OutletCarrier(const struct WaterBucket *b,const struct RiverPiece *p)
{
    int dx=p->bx-p->ax,dy=p->by-p->ay;
    if(dy<128 || (dx<0?-dx:dx)*2>dy || !GorgeCarrier(b,p))return FALSE;
    int drop=(p->ha>>8)-(p->hb>>8);
    return drop>=2 && drop<=3;
}
static void OutletAdvance(struct WaterBucket *b)
{
    b->microSlot=0;
    if(++b->microProbe==255){b->cursor++;b->microProbe=0;b->outlet.lastLip=-1;}
}
/* Search only entire natural inclined headwaters. Probe the separate
 * foothill geology, then validate both exposed banks rather than demanding
 * that four sub-tile line intersections already rasterize as a rectangle.
 * One pure pre-water query per preparation call. No continuation through
 * another river, special landform or lowland. */
/* Validate the whole changed region incrementally before publication.
 * rowIndex/columnIndex live only in the reused preparation scratch.
 * Include the natural rows immediately OUTSIDE the two taper joins and
 * their cardinal overlap. The physical bed must actually lie underneath
 * every wet cell; every exposed wall beside the falling face has real
 * rock support. Original carrier grade samples are checked once more
 * with this proposed bed (raising upstream to the lip, never uphill). */
static void OutletPrepare(struct WaterBucket *b)
{
    while(b->cursor<sPieceCount && !OutletCarrier(b,&sPieces[b->cursor]))
    {b->cursor++;b->microProbe=b->microSlot=0;b->outlet.lastLip=-1;}
    if(b->cursor>=sPieceCount || b->startOrOutletCount>=OUTLET_CAPACITY){b->ready=TRUE;return;}
    struct RiverPiece *p=&sPieces[b->cursor];
    int ox=b->x*WATER_BUCKET,oy=b->y*WATER_BUCKET;
    int until=p->ay+(p->by-p->ay)*(128-((p->widthB>>8)&127))/128;
    struct OutletPreparation *op=&b->outlet;
    struct RockOutlet *f=&op->fall;
    struct AtlasGroundProfile ground;
    if(!b->microSlot)
    {
        int cy=p->ay+48+b->microProbe*24;
        if(cy+32>=until){b->cursor++;b->microProbe=0;op->lastLip=-1;return;}
        int cx=AxisAt(p,cy);
        if(!AtlasTerrain_PreWaterProfile(ox+cx,oy+cy,&ground) || !ground.bedrockDrop)
        {OutletAdvance(b);return;}
        int lip=ground.lipY-oy;
        if(op->lastLip==lip || lip<p->ay+32 || lip+40>until)
        {OutletAdvance(b);return;}
        op->lastLip=lip;cx=AxisAt(p,lip);
        if(!GorgeClearAt(p,b->cursor,cx,lip)){OutletAdvance(b);return;}
        unsigned top=p->ha>>8,bottom=p->hb>>8;
        *f=(struct RockOutlet){cx,lip,p->width==1?3:4,top-bottom+1,top,bottom};
        b->microSlot=1;return;
    }
    if(b->microSlot<=10)
    {
        unsigned at=b->microSlot-1,side=at&1,band=(at>>1)&1;
        int edge=f->x-(int)f->width/2+(side?f->width-1:0);
        int offset=band?5:1;
        int y=at<4?f->y-1:at<8?f->y+f->rows+1:f->y+f->rows+OUTLET_RAMP_OFFSET;
        int x=at>=8?AxisAt(p,y)+(side?1:-1)*(p->width+8):edge+(side?offset:-offset);
        unsigned bed=at<4?f->top:f->bottom;
        if(!AtlasTerrain_PreWaterProfile(ox+x,oy+y,&ground) || !ground.localRelief
            || ground.height<bed+ATLAS_GORGE_WALL_RISE || ground.height>bed+32
            || (at<8 && (!ground.bedrockDrop || ground.lipY!=oy+f->y)))
        {OutletAdvance(b);return;}
        if(at<4)op->upper[at]=ground.height;
        else if(at<8 && op->upper[at-4]<ground.height+f->top-f->bottom)
        {OutletAdvance(b);return;}
        else if(at>=8)op->gap[side]=ground.height-bed;
        if(++b->microSlot==11){op->rowIndex=0;op->columnIndex=0;}
        return;
    }
    if(b->microSlot==11)
    {
        int row=op->rowIndex-12,y=f->y+row,left,right;
        if(!OutletSpan(p,f,y,&left,&right))NaturalSpan(p,y,&left,&right);
        if(op->rowIndex && !op->columnIndex)
        {
            int pl,pr;
            if(!OutletSpan(p,f,y-1,&pl,&pr))NaturalSpan(p,y-1,&pl,&pr);
            if(left>pr || right<pl){OutletAdvance(b);return;}
        }
        bool8 face=row>=0 && row<f->rows;
        int x=left+op->columnIndex-(face?1:0);
        bool8 wall=x<left || x>right;
        int bed=row<0?f->top:row>=f->rows?f->bottom:f->top-row;
        if(!AtlasTerrain_PreWaterProfile(ox+x,oy+y,&ground) || !ground.localRelief
            || ground.height<bed+(wall?ATLAS_GORGE_WALL_RISE:1))
        {OutletAdvance(b);return;}
        if(++op->columnIndex>=right-left+1+(face?2:0))
        {
            op->columnIndex=0;
            if(++op->rowIndex>f->rows+23){b->microSlot=12;op->rowIndex=0;}
        }
        return;
    }
    {
        unsigned i=op->rowIndex;
        int x=p->ax+(p->bx-p->ax)*(int)i/16,y=p->ay+(p->by-p->ay)*(int)i/16;
        int row=y-f->y;
        unsigned bed=row<0?f->top:row>=f->rows?f->bottom:f->top-row;
        struct AtlasPlanSample plan;
        if(AtlasTerrain_GroundHeight(ox+x,oy+y,&plan)<bed || plan.lake)
        {OutletAdvance(b);return;}
        if(++op->rowIndex<=16)return;
        unsigned side=op->gap[0]<=op->gap[1]?OUTLET_NEGATIVE_RAMP:OUTLET_POSITIVE_RAMP;
        unsigned slot=b->startOrOutletCount++,shift=(b->cursor&1)*4;
        sOutlets[sActive][slot]=*f;
        sOwnerSlots[sActive][b->cursor/2]=(sOwnerSlots[sActive][b->cursor/2]&~(15u<<shift))|(slot<<shift);
        p->widthB=(p->widthB&~SMALL_FALL_MASK)|(side<<4);
        b->cursor++;b->microProbe=b->microSlot=0;op->lastLip=-1;
    }
}

/* Full connected incision through the verified cross sections and a
 * longitudinal blend back into the old bank shape. The metric derives
 * from actual uncut endpoints, not a camera-relative rectangle. */
static unsigned GorgeBlend(const struct RiverPiece *p,const struct RockOutlet *outlet,s32 dot,s32 length,int *along)
{
    int flow=128-((p->widthB>>8)&127);
    s32 middle;
    if(outlet)
    {
        int y=outlet->y+outlet->rows+OUTLET_RAMP_OFFSET;
        middle=(AxisAt(p,y)-p->ax)*(p->bx-p->ax)+(y-p->ay)*(p->by-p->ay);
    }
    else middle=(s64)length*flow/384;
    s64 scaled=(s64)(dot-middle)*GorgeLength(p);
    if(scaled<=-(s64)length*40 || scaled>=(s64)length*40)return 0;
    *along=scaled/length;
    int distance=*along<0?-*along:*along;
    return distance<=24?16:distance>=40?0:40-distance;
}

/* At the side of a cut ramp only, check its actual cardinally adjacent
 * pass strip. Its upper-bound height is the fitted water shelf plus the
 * permitted radial ramp grade; a raw flank exceeding that bound is a
 * real steep boundary regardless of the neighboring raw ground. No
 * terrain recursion or arbitrary collision on a gentle upper exit. */
static u8 GorgeRampBorder(const struct RiverPiece *p,const struct RockOutlet *outlet,s32 dot,s32 length,s64 cross,
                          unsigned width,unsigned shell,u8 ground,u8 *height,unsigned side)
{
    int dx=p->bx-p->ax,dy=p->by-p->ay;
    static const s8 offX[]={1,-1,0,0},offY[]={0,0,1,-1};
    for(unsigned k=0;k<4;k++)
    {
        s32 ndot=dot+offX[k]*dx+offY[k]*dy;
        s64 ncross=cross+(s64)offX[k]*dy-(s64)offY[k]*dx;
        int along;
        if(ndot<=0 || ndot>=length || !GorgeBlend(p,outlet,ndot,length,&along)
            || along< -2 || along>2
            || (ncross<0?GORGE_NEGATIVE_RAMP:GORGE_POSITIVE_RAMP)!=side)
            continue;
        s64 metric=ncross*ncross;
        if(metric<=(s64)width*width*length)continue;  // Actual wet cell.
        unsigned d=shell>1?shell-1:1;
        while(d<=shell+1)
        {
            unsigned r=width+d;
            if(metric<=(s64)r*r*length)break;
            d++;
        }
        if(d>shell+1)continue;
        u8 bed=outlet?outlet->bottom:PieceHeight(p,ndot,length);
        u8 role=AtlasGorge_RampBorder(ground,bed,d,height);
        if(role)return role;
    }
    return 0;
}

/* Anchor variant is stored only after preparation proved the whole
 * scene. Reconstruct the two exact integer edges from the retained
 * uncut headwater line; no per-tile object or extra graphics cache. */
static int SmallFallY(const struct RiverPiece *p,unsigned variant)
{
    unsigned join=(p->widthB>>8)&127;
    int descend=(p->by-p->ay)*(128-join)/128;
    return p->ay+descend*(4+variant*4)/128;
}
static bool8 SmallFallShape(const struct WaterBucket *b,const struct RiverPiece *p,unsigned variant,struct AtlasSmallFall *fall)
{
    if(!variant || variant>7 || !SmallFallCarrier(b,p))return FALSE;
    int dx=p->bx-p->ax,dy=p->by-p->ay;
    unsigned join=(p->widthB>>8)&127;
    int descend=dy*(128-join)/128;
    int cy=SmallFallY(p,variant);
    int cx=p->ax+dx*(cy-p->ay)/dy;
    int left=cx-4,right=cx+4;
    while(left<=right && !PieceNear(p,left,cy,p->width))left++;
    while(right>=left && !PieceNear(p,right,cy,p->width))right--;
    unsigned width=right-left+1;
    unsigned top=p->ha>>8,bottom=p->hb>>8,rows=top-bottom+1;
    if(width<2 || width>5 || cy<p->ay+8 || cy+(int)rows+8>p->ay+descend)return FALSE;
    *fall=(struct AtlasSmallFall){b->x*WATER_BUCKET+left+width/2,b->y*WATER_BUCKET+cy,width,rows,top,bottom};
    return TRUE;
}

static bool8 SmallFallClear(const struct WaterBucket *b,unsigned own,const struct AtlasSmallFall *fall)
{
    const struct RiverPiece *p=&sPieces[own];
    int cx=fall->x-b->x*WATER_BUCKET,cy=fall->y-b->y*WATER_BUCKET;
    int left=cx-fall->width/2,right=left+fall->width-1;
    /* Native face rows must share the same real wet cross-section as
     * the upper and lower joins. Do not widen or narrow any wet cell. */
    for(int row=-3;row<(int)fall->rows+3;row++)
    {
        if(!PieceNear(p,left,cy+row,p->width) || !PieceNear(p,right,cy+row,p->width)
            || PieceNear(p,left-1,cy+row,p->width) || PieceNear(p,right+1,cy+row,p->width))
            return FALSE;
    }
    for(unsigned i=0;i<sPieceCount;i++)
    {
        if(i==own)continue;
        const struct RiverPiece *other=&sPieces[i];
        unsigned radius=TipWidth(other);
        if(radius<other->width)radius=other->width;
        /* Exclude real receiving/overlapping water and the nearby large
         * hydraulic bank envelope, conservatively, before any physical
         * walls are proposed. */
        if(PieceNear(other,cx,cy,radius+64))return FALSE;
    }
    return TRUE;
}

static void SmallFallAdvance(struct WaterBucket *b)
{
    b->microProbe=0;
    if(++b->microSlot>7){b->cursor++;b->microSlot=1;}
}

/* One independent ground read per preparation call, just as creek and
 * headwater admission. Every cell of the small bounded scene is
 * qualified, not just the previously sampled coarse headwater line.
 * Failed descriptors leave the original stream entirely unchanged. */
static void SmallFallPrepare(struct WaterBucket *b)
{
    while(b->cursor<sPieceCount && !SmallFallCarrier(b,&sPieces[b->cursor]))
    {b->cursor++;b->microProbe=0;b->microSlot=1;}
    if(b->cursor>=sPieceCount){b->ready=TRUE;return;}
    struct RiverPiece *p=&sPieces[b->cursor];
    if(!b->microProbe
        && (!SmallFallShape(b,p,b->microSlot,&b->smallFall)
            || !SmallFallClear(b,b->cursor,&b->smallFall)))
    {SmallFallAdvance(b);return;}
    /* Validated candidate uses the exhausted CreekLine's scratch storage
     * during this phase, avoiding repeated shape reconstruction. */
    const struct AtlasSmallFall *fall=&b->smallFall;
    unsigned at=b->microProbe;
    s32 x=fall->x+(int)(at%21)-10,y=fall->y+(int)(at/21)-3;
    struct AtlasPlanSample plan;
    unsigned ground=AtlasTerrain_GroundHeight(x,y,&plan);
    u8 height,role=AtlasSmallFall_Bank(fall,x,y,&height);
    if(plan.lake || ground<=ATLAS_PLAN_SEA || AtlasDune_Envelope(x,y,&plan)
        || (role==ATLAS_HYDRAULIC_WALL && ground+2<height))
    {SmallFallAdvance(b);return;}
    if(++b->microProbe==21*(fall->rows+6))
    {
        p->widthB|=(u16)b->microSlot<<4;
        b->cursor++;b->microProbe=0;b->microSlot=1;
    }
}

static const struct WaterBucket *SmallFallBucket(s32 x,s32 y,unsigned *bucket)
{
    if(!gAtlasPlanReady || AtlasWorld_Generation()<41
        || y< -ATLAS_WORLD_HALF_HEIGHT || y>=ATLAS_WORLD_HALF_HEIGHT)return NULL;
    x%=ATLAS_WORLD_WIDTH;if(x<0)x+=ATLAS_WORLD_WIDTH;
    s32 bx=x/WATER_BUCKET,by=AtlasTerrain_FloorDiv(y,WATER_BUCKET);
    for(unsigned i=0;i<4;i++)
    {
        const struct WaterBucket *b=&sBuckets[i];
        if(b->valid && b->ready && b->x==bx && b->y==by){*bucket=i;return b;}
    }
    return NULL;
}
unsigned AtlasWater_SmallFallCandidates(s32 x,s32 y)
{
    unsigned bucket;
    const struct WaterBucket *b=SmallFallBucket(x,y,&bucket);
    return b?b->count:0;
}
bool8 AtlasWater_SmallFallProbe(s32 x,s32 y,unsigned index,struct AtlasSmallFall *out)
{
    unsigned bucket;
    const struct WaterBucket *b=SmallFallBucket(x,y,&bucket);
    if(!out || !b || index>=b->count)return FALSE;
    if(AtlasWorld_Generation()>=43)
    {
        const struct RockOutlet *f=Outlet(bucket,index);
        if(!f)return FALSE;
        *out=(struct AtlasSmallFall){b->x*WATER_BUCKET+f->x,b->y*WATER_BUCKET+f->y,
                                     f->width,f->rows,f->top,f->bottom};
        return TRUE;
    }
    if(AtlasWorld_Generation()!=41)return FALSE;
    const struct RiverPiece *p=&sPieceBank[bucket][index];
    return SmallFallShape(b,p,(p->widthB&SMALL_FALL_MASK)>>4,out);
}
bool8 AtlasWater_GorgeProbe(s32 x,s32 y,unsigned index,struct AtlasGorge *out)
{
    unsigned bucket;
    const struct WaterBucket *b=SmallFallBucket(x,y,&bucket);
    if(AtlasWorld_Generation()<42 || !out || !b || index>=b->count)return FALSE;
    const struct RiverPiece *p=&sPieceBank[bucket][index];
    unsigned side=GorgeSide(p);
    if(!side)return FALSE;
    s32 ax,ay;const struct RockOutlet *f=Outlet(bucket,index);
    if(f){ay=f->y+f->rows+OUTLET_RAMP_OFFSET;ax=AxisAt(p,ay);}
    else GorgeAnchor(p,&ax,&ay);
    s32 ox=b->x*WATER_BUCKET,oy=b->y*WATER_BUCKET;
    *out=(struct AtlasGorge){ox+ax,oy+ay,ox+p->ax,oy+p->ay,ox+p->bx,oy+p->by,p->width,p->ha>>8,p->hb>>8,side};
    return TRUE;
}

// Reserve one or two contour intervals for a historical transverse ledge;
// generation37 uses two or four for its connected extended profile.
// Use world Y and the original reach owner, never clipped bucket endpoints.
// Dry bank fitting and channel queries must see the same bed level.
enum { BANK_UPPER_EDGE=0x80, BANK_UPPER_CAP, BANK_LOWER_SKIRT, BANK_RAPID_MID, BANK_RAPID_APRON,
       BANK_UPPER_TERRACE, BANK_UPPER_TAPER, BANK_RAPID_TERRACE };
static u8 BedHeight(u8 index, s32 y, s32 dot, s32 length, u8 *feature, bool8 dryRock)
{
    const struct RiverPiece *piece = &sPieces[index];
    u8 level = PieceHeight(piece, dot, length);
    const struct RockOutlet *outlet=Outlet(sActive,index);
    if(outlet || ((piece->widthB&CREEK_FLAG) && (piece->widthB&SMALL_FALL_MASK)
        && AtlasWorld_Generation()==41))
    {
        int row=y-sBucketY*WATER_BUCKET-(outlet?outlet->y:SmallFallY(piece,(piece->widthB&SMALL_FALL_MASK)>>4));
        int top=piece->ha>>8,bottom=piece->hb>>8,rows=top-bottom+1;
        if(row<0)return level<top?top:level;
        if(row>=rows)
        {
            if(!dryRock && feature)
            {
                if(row==rows)*feature=ATLAS_SMALL_FALL_FOOT;
                else if(outlet && AtlasWorld_Generation()>=44 && row<=rows+10)
                    *feature=ATLAS_PLUNGE_POOL;
            }
            return level>bottom?bottom:level;
        }
        if(!dryRock && feature)*feature=row?ATLAS_SMALL_FALL_FACE:ATLAS_SMALL_FALL_LIP;
        return top-row;
    }
    if (piece->widthB || AtlasWorld_Generation() < 28)
        return level;
    unsigned slot = (sOwnerSlots[sActive][index / 2] >> ((index & 1) * 4)) & 15;
    const struct WaterBucket *b = &sBuckets[sActive];
    s32 row = b->row + slot / 4 - 1, col = b->col + slot % 4 - 1;
    if (row < 0 || row >= ATLAS_PLAN_HEIGHT - 1)
        return level;
    if (col < 0) col += ATLAS_PLAN_WIDTH;
    if (col >= ATLAS_PLAN_WIDTH) col -= ATLAS_PLAN_WIDTH;
    u16 node = row * ATLAS_PLAN_WIDTH + col;
    u8 drop = AtlasWater_Drop(node);
    if (!drop)
        return level;

    const s32 pitch = 2 * ATLAS_WORLD_HALF_HEIGHT / (ATLAS_PLAN_HEIGHT - 1);
    s32 offset = y + ATLAS_WORLD_HALF_HEIGHT - row * pitch - pitch / 2;
    bool8 extended = AtlasWorld_Generation() >= 37;
    unsigned span = extended ? drop * 2 : drop;
    int top = (ChannelLevel(node) + ChannelLevel(gAtlasPlan[node].parent) + span) / 2;
    int bottom = top - span;
    if (extended)
    {
        // A real profile follows the native waterfall grammar: upper
        // river, lip, three connected face rows, foam, lower river.
        // Rapids have a smaller three-row descending bed. Classification
        // guarantees at least six/two ordinal units between the owner
        // and receiver, so both profiles fit within those endpoints.
        // Dry-bank fitting uses this same cap, not a decorative overlay.
        int half = drop;
        if (offset < -half)
        {
            if (dryRock && feature)
            {
                if (AtlasWorld_Generation() >= 39)
                {
                    if (drop == 2 && offset >= -half-10)
                        *feature = offset < -half-7 ? BANK_UPPER_TAPER : BANK_UPPER_TERRACE;
                    else if (drop == 1 && offset >= -half-3)
                        *feature = BANK_RAPID_TERRACE;
                }
                else if (drop == 2 && offset == -half-1) *feature = BANK_UPPER_EDGE;
                else if (drop == 2 && offset == -half-2) *feature = BANK_UPPER_CAP;
                else if (drop == 1 && offset == -half-1) *feature = BANK_RAPID_APRON;
            }
            return level < top ? top : level;
        }
        if (offset > half)
        {
            if (dryRock && feature && (offset == half+1
                || (AtlasWorld_Generation() >= 39 && offset <= half+3)))
                *feature = drop == 2 ? BANK_LOWER_SKIRT : BANK_RAPID_APRON;
            return level > bottom ? bottom : level;
        }
        if (feature)
            *feature = drop == 1 ? (dryRock && !offset ? BANK_RAPID_MID : ATLAS_RAPID)
                : offset == -half ? ATLAS_FALL_LIP
                : offset == half ? ATLAS_FALL_FOAM : ATLAS_FALL_FACE;
        return top - (offset + half);
    }
    if (feature)
    {
        if (drop == 2 && offset >= -1 && offset <= 1)
            *feature = ATLAS_FALL_FACE + offset;
        else if (drop == 1 && offset == 0)
            *feature = ATLAS_RAPID;
    }
    if (offset < 0)
        return level < top ? top : level;
    if (!offset)
        return top - 1;
    return level > bottom ? bottom : level;
}

static u8 Sample(s32 x, s32 y, u8 terrainHeight, const struct AtlasPlanSample *plan, u8 *surface, u8 *valley,struct AtlasBankProfile *bank)
{
    s32 localX, localY; u8 i;
    /* Do not publish dry rock candidates until every capsule and receiving
     * water plane has been considered. A later overlapping wet owner wins. */
    u8 rockRole = 0, rockHeight = 0;
    u8 smallRole = 0, smallHeight = 0;
    u8 gorgeRole=0;
    bool8 ordinaryBank=FALSE;
    bool8 rockyBanks = bank && AtlasWorld_Generation() >= 38;
    bool8 escarpment = rockyBanks && AtlasWorld_Generation() >= 39;
    bool8 gorgeGeneration=AtlasWorld_Generation()>=42;
    *valley=255;
    if(bank){bank->height=terrainHeight;bank->wetness=bank->canyon=bank->flood=bank->cascade=0;}
    UseBucket(x, y);
    if (!sBuckets[sActive].ready) Prepare(x,y);
    localX = x - sBucketX * WATER_BUCKET; localY = y - sBucketY * WATER_BUCKET;
    for (i = 0; i < sPieceCount; i++)
    {
        struct RiverPiece *p = &sPieces[i];
        s32 minX = p->ax < p->bx ? p->ax : p->bx, maxX = p->ax > p->bx ? p->ax : p->bx;
        s32 minY = p->ay < p->by ? p->ay : p->by, maxY = p->ay > p->by ? p->ay : p->by;
        u16 tip=TipWidth(p);
        s32 width=p->width,maximum=tip>p->width?tip:p->width;
        s32 margin = maximum, dx, dy, px, py, length, dot;
        s64 metric, unit;
        u8 cap;
        /* Once a previous piece has supplied a floor, only water can change
         * the answer. Reject remote pieces before any distance products. */
        if (terrainHeight > 155 && *valley) margin += 48;
        if(bank && margin<maximum+BankReach(maximum))margin=maximum+BankReach(maximum);
        const struct RockOutlet *outlet=Outlet(sActive,i);
        if(outlet)margin+=AtlasWorld_Generation()>=44?7:3;
        if (localX < minX - margin || localX > maxX + margin
            || localY < minY - margin || localY > maxY + margin) continue;
        dx = p->bx - p->ax; dy = p->by - p->ay;
        px = localX - p->ax; py = localY - p->ay;
        length = dx*dx + dy*dy; dot = px*dx + py*dy;
        if (dot <= 0 || !length)
        { metric = px*px + py*py; unit = 1; }
        else if (dot >= length)
        {
            s32 ex = localX - p->bx, ey = localY - p->by;
            metric = ex*ex + ey*ey; unit = 1;
        }
        else
        {
            s32 cross = px*dy - py*dx;
            metric = (s64)cross*cross; unit = length;
        }
        if(tip && tip!=p->width)
        {
            if(dot>=length && length)width=tip;
            else if(dot>0 && length)width+=(s64)((s32)tip-p->width)*dot/length;
        }
        if(outlet)metric=OutletMetric(p,outlet,localX,localY,metric,unit);
        unsigned gorgeSide=0,gorgeWeight=0;
        int gorgeAlong=0;
        if(gorgeGeneration && length && (gorgeSide=GorgeSide(p)))
            gorgeWeight=GorgeBlend(p,outlet,dot,length,&gorgeAlong);
        /* Water and its valley use the same capsule distance. A wet tile is
         * necessarily inside the innermost valley band. Preserve first-water
         * ownership and the minimum cap from preceding overlapping pieces. */
        if (metric > (s64)width*width*unit)
        {
            unsigned gorgeBench=ATLAS_GORGE_BENCH_WIDTH,gorgeWall=ATLAS_GORGE_WALL_WIDTH;
            if(gorgeWeight && outlet && AtlasWorld_Generation()>=44)
            {
                bool8 east=(s64)px*dy-(s64)py*dx>=0;
                unsigned pattern=Mix((u32)(sBucketX*WATER_BUCKET+outlet->x)
                    ^ (u32)(sBucketY*WATER_BUCKET+outlet->y)*0x9E3779B1u ^ gAtlasWorldSeed);
                AtlasGorge_Section44(localY-outlet->y,outlet->rows,gorgeAlong,east,
                    (east?GORGE_POSITIVE_RAMP:GORGE_NEGATIVE_RAMP)==gorgeSide,
                    pattern,&gorgeBench,&gorgeWall);
            }
            if(bank && terrainHeight>=ATLAS_PLAN_SEA)
            {
                if((p->widthB&CREEK_FLAG) && (p->widthB&SMALL_FALL_MASK)
                    && AtlasWorld_Generation()==41
                    && localY>=SmallFallY(p,(p->widthB&SMALL_FALL_MASK)>>4)-3
                    && localY<=SmallFallY(p,(p->widthB&SMALL_FALL_MASK)>>4)+6
                    && metric<=(s64)(width+12)*(width+12)*unit)
                {
                    struct AtlasSmallFall fall;
                    u8 height;
                    if(SmallFallShape(&sBuckets[sActive],p,(p->widthB&SMALL_FALL_MASK)>>4,&fall))
                    {
                        u8 role=AtlasSmallFall_Bank(&fall,x,y,&height);
                        if(role && (!smallRole || (role==ATLAS_HYDRAULIC_WALL && smallRole!=role)
                            || (role==smallRole && height>smallHeight)))
                        {smallRole=role;smallHeight=height;}
                    }
                }
                unsigned band;
                s32 reach=BankReach(width);
                /* River-scaled floodplains fit inside the creation epoch's
                 * cache apron. Older worlds retain their 80-tile profile. */
                for(band=1;band<=8;band++)
                {
                    s32 radius=width+reach*band/8;
                    if(metric<=(s64)radius*radius*unit)
                    {
                        u8 feature=0;
                        // Generation39 uses a landscape-scale escarpment
                        // within the existing floodplain apron. Bound all
                        // extra phase work to its largest possible radius.
                        s32 rockRadius = width + (escarpment ? 36 : 6);
                        bool8 localRock = rockyBanks && metric <= (s64)rockRadius*rockRadius*unit;
                        unsigned bed=BedHeight(i,y,dot,length,localRock ? &feature : NULL,localRock),target=terrainHeight;
                        /* A transverse rock ledge is part of the dry bank,
                         * not an overlay on water. The source capsule and
                         * its phase define both banks without a second
                         * geographic query. The fall's central curtain has
                         * a deeper rock wall; its pools and the narrower
                         * rapid retain a shallow outer apron. */
                        if (feature)
                        {
                            unsigned ledge, apron, rise, shoulderRise = 1;
                            if (escarpment)
                            {
                                // A continuous transverse cliff carries the
                                // waterfall across the entire adjoining
                                // raised landscape, rather than making an
                                // outlined stone island at each end.
                                unsigned span = 12 + (width/2 < 20 ? width/2 : 20);
                                unsigned rapidSpan = 6 + (width/4 < 8 ? width/4 : 8);
                                switch (feature)
                                {
                                case ATLAS_FALL_LIP:   ledge=span; apron=4; rise=4; shoulderRise=4; break;
                                case ATLAS_FALL_FACE:  ledge=span; apron=4; rise=4; shoulderRise=2; break;
                                case BANK_UPPER_TERRACE: ledge=0; apron=span+4; rise=0; shoulderRise=4; break;
                                case BANK_UPPER_TAPER:   ledge=0; apron=span+4; rise=0; shoulderRise=2; break;
                                case ATLAS_FALL_FOAM:
                                case BANK_LOWER_SKIRT:  ledge=0; apron=span+4; rise=0; break;
                                case BANK_RAPID_TERRACE: ledge=0; apron=rapidSpan+3; rise=0; shoulderRise=3; break;
                                case BANK_RAPID_APRON: ledge=0; apron=rapidSpan+3; rise=0; break;
                                default:               ledge=rapidSpan; apron=3; rise=3; shoulderRise=2; break;
                                }
                            }
                            else switch (feature)
                            {
                            case ATLAS_FALL_FACE:  ledge=4; apron=2; rise=6; break;
                            case ATLAS_FALL_LIP:   ledge=2; apron=2; rise=4; break;
                            case BANK_UPPER_EDGE:  ledge=2; apron=2; rise=4; break;
                            case BANK_UPPER_CAP:   ledge=1; apron=2; rise=3; break;
                            case ATLAS_FALL_FOAM:  ledge=0; apron=4; rise=0; break;
                            case BANK_LOWER_SKIRT: ledge=0; apron=2; rise=0; break;
                            case BANK_RAPID_MID:   ledge=2; apron=2; rise=4; break;
                            case BANK_RAPID_APRON: ledge=0; apron=2; rise=0; break;
                            default:               ledge=1; apron=2; rise=3; break;
                            }
                            s32 inner = width + ledge;
                            s32 outer = inner + apron;
                            if (metric <= (s64)outer*outer*unit)
                            {
                                /* Route119's foam meets the lower pool
                                 * beside walkable ground, not another
                                 * row of cliff. End the ledge here. */
                                u8 role = ledge && metric <= (s64)inner*inner*unit
                                    ? ATLAS_HYDRAULIC_WALL : ATLAS_HYDRAULIC_SHOULDER;
                                unsigned height = bed + (role == ATLAS_HYDRAULIC_SHOULDER ? shoulderRise : rise);
                                if (height > 255) height = 255;
                                // Prefer a real wall over an overlapping
                                // walkable shoulder. Ties take the higher
                                // intended ledge, independent of order.
                                if (!rockRole || (role == ATLAS_HYDRAULIC_WALL && rockRole != role))
                                { rockRole = role; rockHeight = height; }
                                else if (role == rockRole && rockHeight < height)
                                    rockHeight = height;
                            }
                        }
                        bool8 canyon=AtlasWorld_Generation()>=24 && !(p->widthB&CREEK_FLAG)
                            && width>=16 && width<=96 && terrainHeight>=145
                            && bed>=ATLAS_PLAN_SEA+8 && terrainHeight>=bed+16;
                        static const u8 section[8]={1,2,3,4,16,40,60,64};
                        unsigned weight=band*band;
                        unsigned strength=canyon?terrainHeight-bed-15:0;if(strength>16)strength=16;
                        if(canyon)weight=((16-strength)*weight+strength*section[band-1])/16;
                        if(terrainHeight>bed+1)target=bed+1+(terrainHeight-bed-1)*weight/64;
                        u8 flood=ATLAS_BANK_NONE,wetness=8-band;
                        bool8 lowland=AtlasWorld_Generation()>=25 && !(p->widthB&CREEK_FLAG)
                            && !plan->lake && width>=24 && width<=128 && terrainHeight<=155
                            && bed>=ATLAS_PLAN_SEA+2 && terrainHeight>=bed+4 && terrainHeight<=bed+16
                            && plan->rain>=96 && plan->humidity>=80;
                        if(lowland)
                        {
                            canyon=FALSE;
                            static const u8 floor[8]={3,2,1,1,1,0,0,0};
                            static const u8 damp[8]={4,6,7,7,7,4,1,0};
                            if(band<=5){target=bed+floor[band-1];flood=band==1?ATLAS_BANK_LEVEE:ATLAS_BANK_BACKSWAMP;}
                            else target=bed+1+(terrainHeight-bed-1)*(band-5)*(band-5)/9;
                            wetness=damp[band-1];
                        }
                        bool8 carved=canyon && strength>=1 && band<8 && target<terrainHeight;
                        u8 gorge=0;
                        if(gorgeWeight)
                        {
                            /* Exact first enclosing dry shell. Bounded
                             * binary search uses the same capsule metric
                             * as wet and ordinary bank ownership. */
                            unsigned lo=1,hi=reach;
                            while(lo<hi)
                            {
                                unsigned mid=(lo+hi)/2,r=width+mid;
                                if(metric<=(s64)r*r*unit)hi=mid;
                                else lo=mid+1;
                            }
                            s64 cross=(s64)px*dy-(s64)py*dx;
                            bool8 ramp=gorgeAlong>=-2 && gorgeAlong<=2
                                && (cross<0?GORGE_NEGATIVE_RAMP:GORGE_POSITIVE_RAMP)==gorgeSide;
                            u8 fit;
                            gorge=AtlasGorge_BankSized(terrainHeight,bed,lo,gorgeBench,gorgeWall,ramp,&fit);
                            if(outlet && lo<=gorgeBench && localY>=outlet->y && localY<outlet->y+outlet->rows
                                && terrainHeight>=bed+ATLAS_GORGE_WALL_RISE)
                            {
                                /* Expose true transverse rock at the sill. End it in
                                 * stair-shaped returns into a dry lower-viewing shelf. */
                                int remaining=outlet->y+outlet->rows-localY;
                                if(lo==1 || (remaining==2 && lo==2) || remaining>=3)
                                {gorge=ATLAS_GORGE_WALL;fit=terrainHeight;}
                            }
                            if(outlet && AtlasWorld_Generation()>=44 && gorgeWeight<=4
                                && gorge==ATLAS_GORGE_WALL)
                                gorge=ATLAS_GORGE_FLANK;
                            if(gorge==ATLAS_GORGE_FLANK && gorgeWeight==16
                                && (gorgeAlong== -3 || gorgeAlong==3)
                                && (cross<0?GORGE_NEGATIVE_RAMP:GORGE_POSITIVE_RAMP)==gorgeSide)
                            {
                                u8 border=GorgeRampBorder(p,outlet,dot,length,cross,width,lo,terrainHeight,&fit,gorgeSide);
                                if(border)gorge=border;
                            }
                            if(gorge)
                            {
                                target=(target*(16-gorgeWeight)+(unsigned)fit*gorgeWeight+8)/16;
                                /* At the fading ends, do not retain a solid
                                 * wall if its actual height above the shelf
                                 * is too small to support a steep cliff. */
                                if(gorge==ATLAS_GORGE_WALL && target<bed+ATLAS_GORGE_WALL_RISE)
                                    gorge=ATLAS_GORGE_FLANK;
                                carved=FALSE;flood=ATLAS_BANK_NONE;
                            }
                        }
                        /* Lowest fitted floor owns its material. Ties combine
                         * labels, so overlap order cannot change the result. */
                        if(target<bank->height)
                        {
                            bank->height=target;bank->canyon=carved;bank->flood=flood;
                            gorgeRole=gorge;ordinaryBank=!gorge;
                        }
                        else if(target==bank->height)
                        {
                            if(carved)bank->canyon=TRUE;
                            if(flood>bank->flood)bank->flood=flood;
                            /* Earlier/later ordinary *incision* gets the
                             * same conservative priority at equal height.
                             * An unchanged raw-height apron is not a claim
                             * that should suppress a real raised flank. */
                            if(!gorge && (target<terrainHeight || carved || flood))
                            {ordinaryBank=TRUE;gorgeRole=0;}
                            else if(gorge && !ordinaryBank
                                && (!gorgeRole || (gorgeRole==ATLAS_GORGE_WALL && gorge!=ATLAS_GORGE_WALL)
                                    || (gorgeRole!=ATLAS_GORGE_WALL && gorge!=ATLAS_GORGE_WALL && gorge>gorgeRole)))
                                gorgeRole=gorge;
                        }
                        if(wetness>bank->wetness)bank->wetness=wetness;
                        break;
                    }
                }
            }
            if(terrainHeight>155 && gorgeWeight)
            {
                if(metric<=(s64)(width+gorgeBench)*(width+gorgeBench)*unit)*valley=0;
            }
            else if (terrainHeight > 155 && !gorgeWeight)
                for (cap = 0; cap < 4 && cap < *valley; cap++)
                {
                    s32 radius = width + (cap == 0 ? 8 : cap == 1 ? 18 : cap == 2 ? 30 : 48);
                    if (metric <= (s64)radius*radius*unit) { *valley = cap; break; }
                }
            continue;
        }
        if (terrainHeight > 155) *valley = 0;
        /* Every interpolated value remains between these endpoints. If
         * both occupy one output-height bin, the byte result is constant:
         * avoid the software 64-bit divide without changing its rounding. */
        *surface=BedHeight(i,y,dot,length,bank ? &bank->cascade : NULL,FALSE);
        /* A receiving plane owns the junction once the river has reached
         * that level. Never force an upstream channel down to a noisy sea
         * pocket: that can make the following river tile flow uphill. */
        if (plan->lake == 1 && terrainHeight + 1 < plan->water && *surface == plan->water)
            return ATLAS_LAKE;
        if (terrainHeight < ATLAS_PLAN_SEA && *surface == ATLAS_PLAN_SEA) return ATLAS_SEA;
        return ATLAS_RIVER;
    }
    if (plan->lake == 1 && plan->water > ATLAS_PLAN_SEA && terrainHeight + 1 < plan->water)
    {
        *surface = plan->water; return ATLAS_LAKE;
    }
    if (terrainHeight < ATLAS_PLAN_SEA) { *surface = ATLAS_PLAN_SEA; return ATLAS_SEA; }
    if (rockRole)
    {
        bank->cascade = rockRole;
        if (bank->height < rockHeight) bank->height = rockHeight;
    }
    if(smallRole)
    {
        /* The qualified compact scene owns its actual lower/upper
         * terraces as well as the solid rock face. A maximum-height
         * decorative overlay would retain the former high bank through
         * the proposed lower landing. Only final dry cells reach here. */
        bank->cascade=smallRole;
        bank->height=smallHeight;
    }
    if(gorgeRole && !rockRole && !smallRole)
        bank->cascade=gorgeRole;
    return ATLAS_DRY;
}
u8 AtlasWater_Sample(s32 x,s32 y,u8 terrainHeight,const struct AtlasPlanSample *plan,u8 *surface,u8 *valley)
{
    return Sample(x,y,terrainHeight,plan,surface,valley,NULL);
}
u8 AtlasWater_SampleBank(s32 x,s32 y,u8 terrainHeight,const struct AtlasPlanSample *plan,u8 *surface,u8 *valley,struct AtlasBankProfile *bank)
{
    return Sample(x,y,terrainHeight,plan,surface,valley,bank);
}

/* Minimum-width cartographic stroke from prepared local channel geometry.
 * A bounded footprint prevents narrow rivers aliasing out of a close atlas.
 * No LRU touch, preparation, terrain query, or exploration write is allowed. */
static u16 RiverNear(s32 x,s32 y,u8 padding,u8 creekOnly)
{
    if(!gAtlasPlanReady || padding>80 || y< -ATLAS_WORLD_HALF_HEIGHT || y>=ATLAS_WORLD_HALF_HEIGHT)return FALSE;
    x%=ATLAS_WORLD_WIDTH;if(x<0)x+=ATLAS_WORLD_WIDTH;
    s32 bx=x/WATER_BUCKET,by=AtlasTerrain_FloorDiv(y,WATER_BUCKET);
    for(unsigned bucket=0;bucket<4;bucket++)
    {
        const struct WaterBucket *b=&sBuckets[bucket];
        if(!b->valid || !b->ready || b->x!=bx || b->y!=by)continue;
        x-=bx*WATER_BUCKET;y-=by*WATER_BUCKET;
        u16 chosen=0;
        for(unsigned i=0;i<b->count;i++)
        {
            const struct RiverPiece *p=&sPieceBank[bucket][i];
            if((creekOnly==1 || creekOnly==2) && !(p->widthB&CREEK_FLAG))continue;
            if(creekOnly==2 && !(p->widthB&HEADWATER_FLAG))continue;
            if(creekOnly==3 && !(p->widthB&DISTRIBUTARY_FLAG))continue;
            if(creekOnly==4 && (p->widthB&(CREEK_FLAG|DISTRIBUTARY_FLAG)))continue;
            u16 tip=TipWidth(p);
            s32 maximum=tip>p->width?tip:p->width;
            const struct RockOutlet *outlet=Outlet(bucket,i);
            s32 margin=maximum+padding+(outlet?(AtlasWorld_Generation()>=44?7:3):0);
            if(x<(p->ax<p->bx?p->ax:p->bx)-margin || x>(p->ax>p->bx?p->ax:p->bx)+margin
             || y<(p->ay<p->by?p->ay:p->by)-margin || y>(p->ay>p->by?p->ay:p->by)+margin)continue;
            s32 dx=p->bx-p->ax,dy=p->by-p->ay,px=x-p->ax,py=y-p->ay;
            s32 length=dx*dx+dy*dy,dot=px*dx+py*dy,width=p->width;
            s64 metric,unit;
            if(dot<=0 || !length){metric=px*px+py*py;unit=1;}
            else if(dot>=length)
            {px=x-p->bx;py=y-p->by;metric=px*px+py*py;unit=1;if(tip)width=tip;}
            else
            {
                s32 cross=px*dy-py*dx;metric=(s64)cross*cross;unit=length;
                if(tip && tip!=p->width)width+=(s64)((s32)tip-p->width)*dot/length;
            }
            if(outlet)metric=OutletMetric(p,outlet,x,y,metric,unit);
            width+=padding;
            if(metric<=(s64)width*width*unit)
            {
                if(creekOnly!=4)return TRUE;
                unsigned slot=(sOwnerSlots[bucket][i/2]>>((i&1)*4))&15;
                s32 col=b->col+slot%4-1,row=b->row+slot/4-1;
                if(row<0 || row>=ATLAS_PLAN_HEIGHT)continue;
                if(col<0)col+=ATLAS_PLAN_WIDTH;
                if(col>=ATLAS_PLAN_WIDTH)col-=ATLAS_PLAN_WIDTH;
                u16 node=row*ATLAS_PLAN_WIDTH+col;
                if(gAtlasPlan[node].basin&ATLAS_LAKE_FLAG)
                {
                    /* A lake node's outgoing edge extends beyond its fitted
                     * water patch. Its dry downstream node owns that outflow. */
                    u16 parent=gAtlasPlan[node].parent;
                    if(parent>=ATLAS_PLAN_COUNT || gAtlasPlan[parent].height<ATLAS_PLAN_SEA
                     || (gAtlasPlan[parent].basin&ATLAS_LAKE_FLAG) || gAtlasPlan[parent].runoff<240)continue;
                    node=parent;
                }
                /* The larger river owns a confluence's overlapping bank. */
                if(!chosen || gAtlasPlan[node].runoff>gAtlasPlan[chosen-1].runoff
                 || (gAtlasPlan[node].runoff==gAtlasPlan[chosen-1].runoff && node<chosen-1))chosen=node+1;
            }
        }
        return creekOnly==4?chosen:FALSE;
    }
    return FALSE;
}

/* Coastline sculpt is a final terrain operation, not a water re-fitter.
 * SampleBank has prepared the canonical bucket already. Respect the
 * original 80-tile guard exactly; extend only this read-only query to a
 * 128-tile radius, well inside Gen17+'s clipped 2000-tile apron.
 * Use the same capsule metric, endpoint width interpolation and optional
 * outlet adjustment as RiverNear. Compute the minimum permitted weight
 * across every piece, with a bounded integer radial search; do not touch
 * LRU, prepare a shifted bucket, allocate or modify water ownership. */
u8 AtlasWater_CoastWarpWeight(s32 x,s32 y)
{
    if(!gAtlasPlanReady || y< -ATLAS_WORLD_HALF_HEIGHT || y>=ATLAS_WORLD_HALF_HEIGHT)return 0;
    x%=ATLAS_WORLD_WIDTH;if(x<0)x+=ATLAS_WORLD_WIDTH;
    s32 bx=x/WATER_BUCKET,by=AtlasTerrain_FloorDiv(y,WATER_BUCKET);
    for(unsigned bucket=0;bucket<4;bucket++)
    {
        const struct WaterBucket *b=&sBuckets[bucket];
        if(!b->valid || !b->ready || b->x!=bx || b->y!=by)continue;
        x-=bx*WATER_BUCKET;y-=by*WATER_BUCKET;
        unsigned clearance=48;
        for(unsigned i=0;i<b->count;i++)
        {
            const struct RiverPiece *p=&sPieceBank[bucket][i];
            u16 tip=TipWidth(p);
            s32 maximum=tip>p->width?tip:p->width;
            const struct RockOutlet *outlet=Outlet(bucket,i);
            s32 margin=maximum+80+clearance+(outlet?(AtlasWorld_Generation()>=44?7:3):0);
            if(x<(p->ax<p->bx?p->ax:p->bx)-margin || x>(p->ax>p->bx?p->ax:p->bx)+margin
             || y<(p->ay<p->by?p->ay:p->by)-margin || y>(p->ay>p->by?p->ay:p->by)+margin)continue;
            s32 dx=p->bx-p->ax,dy=p->by-p->ay,px=x-p->ax,py=y-p->ay;
            s32 length=dx*dx+dy*dy,dot=px*dx+py*dy,width=p->width;
            s64 metric,unit;
            if(dot<=0 || !length){metric=px*px+py*py;unit=1;}
            else if(dot>=length)
            {px=x-p->bx;py=y-p->by;metric=px*px+py*py;unit=1;if(tip)width=tip;}
            else
            {
                s32 cross=px*dy-py*dx;metric=(s64)cross*cross;unit=length;
                if(tip && tip!=p->width)width+=(s64)((s32)tip-p->width)*dot/length;
            }
            if(outlet)metric=OutletMetric(p,outlet,x,y,metric,unit);
            s32 lowRadius=width+80, highRadius=lowRadius+clearance;
            if(metric<=(s64)lowRadius*lowRadius*unit)return 0;
            if(metric>(s64)highRadius*highRadius*unit)continue;
            // Floor the actual radial excess below the first containing
            // integer radius. This preserves the original 80-pad veto
            // and conservatively begins at the edge of the next ring.
            unsigned lo=0,hi=clearance;
            while(hi-lo>1)
            {
                unsigned mid=(lo+hi)/2;
                s32 radius=lowRadius+mid;
                if(metric<=(s64)radius*radius*unit)hi=mid;
                else lo=mid;
            }
            clearance=lo;
            if(!clearance)return 0;
        }
        // Smoothstep over the 48-cell outer transition, quantized to
        // sixteenth-strength so weighted shears stay small and bounded.
        return clearance*clearance*(144-2*clearance)*16/(48*48*48);
    }
    return 0;
}

bool8 AtlasWater_RiverNear(s32 x,s32 y,u8 padding)
{return RiverNear(x,y,padding,FALSE);}
u16 AtlasWater_RiverNameId(s32 x,s32 y,u8 padding)
{u16 owner=RiverNear(x,y,padding,4);return owner?AtlasPlan_RiverRoot(owner-1):0;}
bool8 AtlasWater_CreekNear(s32 x,s32 y,u8 padding)
{return AtlasWorld_Generation()>=18 && RiverNear(x,y,padding,TRUE);}

bool8 AtlasWater_HeadwaterNear(s32 x,s32 y,u8 padding)
{return AtlasWorld_Generation()>=21 && RiverNear(x,y,padding,2);}
bool8 AtlasWater_DistributaryNear(s32 x,s32 y,u8 padding)
{return AtlasWorld_Generation()>=26 && RiverNear(x,y,padding,3);}
bool8 AtlasWater_DistributaryProbe(s32 x,s32 y,s32 *outX,s32 *outY)
{
    if(AtlasWorld_Generation()<26 || !outX || !outY)return FALSE;
    x%=ATLAS_WORLD_WIDTH;if(x<0)x+=ATLAS_WORLD_WIDTH;
    s32 bx=x/WATER_BUCKET,by=AtlasTerrain_FloorDiv(y,WATER_BUCKET);
    for(unsigned bucket=0;bucket<4;bucket++)
    {
        const struct WaterBucket *b=&sBuckets[bucket];
        if(!b->valid || !b->ready || b->x!=bx || b->y!=by)continue;
        for(unsigned i=0;i<b->count;i++)
        {
            const struct RiverPiece *p=&sPieceBank[bucket][i];
            if(!(p->widthB&DISTRIBUTARY_FLAG))continue;
            s32 dx=p->bx-p->ax,dy=p->by-p->ay,length=dx<0?-dx:dx;
            if((dy<0?-dy:dy)>length)length=dy<0?-dy:dy;
            if(!length)continue;
            *outX=bx*WATER_BUCKET+(p->ax+p->bx)/2;
            *outY=by*WATER_BUCKET+(p->ay+p->by)/2;
            return TRUE;
        }
    }
    return FALSE;
}
/* Read only the resident bucket. The caller yields to prepare the returned
 * destination before asking for its final terrain or walking patch. */
bool8 AtlasWater_HeadwaterProbe(s32 x,s32 y,s32 *outX,s32 *outY)
{
    if(AtlasWorld_Generation()<21 || !outX || !outY)return FALSE;
    x%=ATLAS_WORLD_WIDTH;if(x<0)x+=ATLAS_WORLD_WIDTH;
    s32 bx=x/WATER_BUCKET,by=AtlasTerrain_FloorDiv(y,WATER_BUCKET);
    for(unsigned bucket=0;bucket<4;bucket++)
    {
        const struct WaterBucket *b=&sBuckets[bucket];
        if(!b->valid || !b->ready || b->x!=bx || b->y!=by)continue;
        for(unsigned i=0;i<b->count;i++)
        {
            const struct RiverPiece *p=&sPieceBank[bucket][i];
            if((p->widthB&(CREEK_FLAG|HEADWATER_FLAG))!=(CREEK_FLAG|HEADWATER_FLAG))continue;
            s32 dx=p->bx-p->ax,dy=p->by-p->ay,length=dx<0?-dx:dx;
            if((dy<0?-dy:dy)>length)length=dy<0?-dy:dy;
            if(!length)continue;
            s32 offset=p->width+3;
            *outX=bx*WATER_BUCKET+(p->ax+p->bx)/2-(s64)dy*offset/length;
            *outY=by*WATER_BUCKET+(p->ay+p->by)/2+(s64)dx*offset/length;
            return TRUE;
        }
    }
    return FALSE;
}
