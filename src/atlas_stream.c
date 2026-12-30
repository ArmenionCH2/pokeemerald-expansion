#include "global.h"
#include "atlas_ford.h"
#include "atlas_lily.h"
#include "atlas_swim.h"
#include "atlas_bed_geometry.h"
#include "atlas_bed_art.h"
#include "atlas_hydraulic.h"
#include "atlas_surface_depth.h"
#include "atlas_surface_depth50.h"
#include "atlas_climb.h"
#include "atlas_gorge_ramp_art.h"
#include "atlas_cave.h"
#include "atlas_cave_art.h"
#include "atlas_cave_facade_art.h"
#include "atlas_world.h"
#include "atlas_understory53.h"
#include "atlas_foliage.h"
#include "atlas_plan.h"
#include "atlas_slope.h"
#include "atlas_tile_rules.h"
#include "atlas_mountain_art48.h"
#include "atlas_mountain_art49.h"

/* One world-coordinate ring replaces three independently generated chunks.
 * 10,205 bytes: final/native entries and compact geographic semantics.
 * Only the off-screen apron can be pending; an incoming camera strip must be
 * ready before a new step starts. No whole terrain fill on a warm rebase. */
#define SIDE 49
#define HALF 24
#define SAMPLED 0x4000
#define READY 0x8000
EWRAM_DATA static u16 sEntries[SIDE * SIDE] = {0};
EWRAM_DATA static u16 sSemantics[SIDE * SIDE] = {0};
EWRAM_DATA u32 gAtlasCacheHits = 0;
EWRAM_DATA u32 gAtlasCacheMisses = 0;
EWRAM_DATA u32 gAtlasStreamWaits = 0;
EWRAM_DATA static s32 sX = 0, sY = 0, sCenterX = 0, sCenterY = 0, sMapX = 0, sMapY = 0;
EWRAM_DATA static u16 *sMap = NULL;
EWRAM_DATA static u8 sPX = 0, sPY = 0, sEdge = 0;
EWRAM_DATA static u16 sAt = 0;
// Number of sampled hydraulic slots, including pending frontier samples.
// The common ordinary-water ring keeps the historical fast wet perimeter.
// The count follows exactly the same sampled-entry publication/invalidation
// lifecycle; it is transient and never saved.
EWRAM_DATA static u16 sHydraulicCount = 0;
EWRAM_DATA static s32 sLeft = 0, sRight = 0, sTop = 0, sBottom = 0;
EWRAM_DATA static bool8 sActive = 0;
// Two bits per ring slot. A slot is read only after its sampled bit is
// published, so invalidation and wrap follow the existing entry lifecycle.
EWRAM_DATA static u8 sAccent[(SIDE*SIDE+3)/4] = {0};

static inline bool8 HydraulicSemantic(u16 semantic)
{
    return AtlasHydraulic_Hazard(semantic);
}

static void PublishSemantic(s32 index,u16 semantic)
{
    sSemantics[index]=semantic;
    if (HydraulicSemantic(semantic)) sHydraulicCount++;
}

static void InvalidateSlot(s32 index)
{
    if ((sEntries[index]&SAMPLED) && HydraulicSemantic(sSemantics[index]))
        sHydraulicCount--;
    sEntries[index]=0;
}

bool8 AtlasStream_HasHydraulics(void)
{
    return sActive && sHydraulicCount!=0;
}

static void SampleSlot(s32 index, s32 x, s32 y, u16 *floor)
{
    u8 tag;
    PublishSemantic(index,AtlasTiles_DescribeStream(x,y,floor,&tag));
    unsigned shift = (index & 3)*2;
    u8 *byte = &sAccent[index >> 2];
    *byte = (*byte & ~(3 << shift)) | (tag << shift);
}

bool8 AtlasFoliage_Biome(s32 x, s32 y, u16 id, const u16 cells[9], u8 biome, u16 out[4])
{
    unsigned material = AtlasSlope_Material(id);
    if ((biome != ATLAS_JUNGLE && biome != ATLAS_SAVANNA && biome != ATLAS_WETLAND)
        || material > (unsigned)(biome == ATLAS_SAVANNA)
        || AtlasWorld_Generation() < 32) return FALSE;
    for (int i = 0; i < 9; i++)
        if ((cells[i] & 255) != (material << 2)) return FALSE;
    if (x < 0) x += ATLAS_WORLD_WIDTH;
    if (x >= ATLAS_WORLD_WIDTH) x -= ATLAS_WORLD_WIDTH;
    u32 h = (u32)x*0x85EBCA77u ^ (u32)y*0x9E3779B1u ^ gAtlasWorldSeed;
    h = (h ^ (h >> 16))*0x7FEB352Du;
    if ((h >> 28) >= 3) return FALSE;
    if (biome == ATLAS_WETLAND)
    {
        // Group the blooms by patch. Mirror whole plants, including stems.
        u32 patch = ((u32)x >> 2)*0x9E3779B1u ^ ((u32)y >> 2)*0x85EBCA77u ^ gAtlasWorldSeed;
        unsigned first = (patch >> 30) == 0 ? 4 : 0;
        unsigned flip = (h >> 12) & 1;
        for (int i = 0; i < 4; i++)
            out[i] = gAtlasMarshWords[first + (i ^ flip)] ^ (flip << 10);
        return TRUE;
    }
    unsigned q = (h >> 12) & 2;
    out[0] = out[1] = out[2] = out[3] = 0;
    out[q] = gAtlasBiomeWords[biome == ATLAS_SAVANNA];
    out[q+1] = out[q] ^ 1024;
    return TRUE;
}
static s32 Unwrap(s32 x)
{
    if (x - sCenterX > ATLAS_WORLD_WIDTH / 2) x -= ATLAS_WORLD_WIDTH;
    if (x - sCenterX < -ATLAS_WORLD_WIDTH / 2) x += ATLAS_WORLD_WIDTH;
    return x;
}
static void CanonicalizeX(void)
{
    s32 offset;
    if (sCenterX >= 0 && sCenterX < ATLAS_WORLD_WIDTH) return;
    /* Keep keys near the canonical planet after each seam crossing. Moving
     * the keys together preserves physical slots and unfinished frontier
     * work, and prevents coordinates accumulating across repeated laps. */
    offset = sCenterX < 0 ? -ATLAS_WORLD_WIDTH : ATLAS_WORLD_WIDTH;
    sCenterX -= offset; sX -= offset; sMapX -= offset;
    sLeft -= offset; sRight -= offset;
}
static s32 Index(s32 x, s32 y)
{
    s32 dx = x - sX, dy = y - sY;
    if (dx < 0 || dx >= SIDE || dy < 0 || dy >= SIDE) return -1;
    dx += sPX; if (dx >= SIDE) dx -= SIDE;
    dy += sPY; if (dy >= SIDE) dy -= SIDE;
    return dy * SIDE + dx;
}
/* Backup-grid coordinates include the seven-cell apron. The ready ring is
 * authoritative only for the current surface binding. Never wait, sample,
 * or use pending placeholders to reconstruct a tile during a camera draw. */
static u16 ReadyEntry(s32 x, s32 y)
{
    s32 index = Index(sMapX + x, sMapY + y);
    if (index < 0 || !(sEntries[index] & READY)) return 0;
    return sEntries[index] & 0x3FFF;
}

bool8 AtlasStream_Swimmable(const u16 *map, s32 x, s32 y)
{
    if (!sActive || !map || map != sMap || (u32)x >= 35 || (u32)y >= 34)
        return FALSE;
    if ((sMapY+y < -ATLAS_WORLD_HALF_HEIGHT || sMapY+y >= ATLAS_WORLD_HALF_HEIGHT)
        && AtlasWorld_Generation() >= 37) return FALSE;
    s32 at = Index(sMapX+x,sMapY+y);
    if (at < 0 || !(sEntries[at] & READY)) return FALSE;
    u16 entry = sEntries[at] & 0x3FFF;
    return map[y*35+x] == entry && AtlasSwim_Water(entry)
        && (!sHydraulicCount || !HydraulicSemantic(sSemantics[at]));
}

/* A read-only ray may use the ready surface apron outside the playable map,
 * never a warm-up placeholder. Inside it, reject stale native cells. Underwater
 * obstruction needs the actual seabed; do not guess outside its native grid. */
u8 AtlasStream_SightTile(const u16 *map,s32 x,s32 y,bool8 submerged)
{
    if (!sActive || !map || map!=sMap || x < -48 || x>82 || y < -48 || y>81
     || sMapY+y < -ATLAS_WORLD_HALF_HEIGHT || sMapY+y>=ATLAS_WORLD_HALF_HEIGHT) return ATLAS_OPTIC_UNKNOWN;
    s32 at=Index(sMapX+x,sMapY+y);
    if (at<0 || !(sEntries[at]&READY)) return ATLAS_OPTIC_UNKNOWN;
    u16 entry=sEntries[at]&0x3FFF;
    bool8 local=(u32)x<35 && (u32)y<34;
    if (local && map[y*35+x]!=entry) return ATLAS_OPTIC_UNKNOWN;
    if (submerged) return !local?ATLAS_OPTIC_UNKNOWN:
            AtlasStream_SubmergedPassable(map,x,y)?ATLAS_OPTIC_OPEN:ATLAS_OPTIC_SOLID;
    if ((entry&0x0c00) && (!AtlasSwim_Water(entry) || (sHydraulicCount && HydraulicSemantic(sSemantics[at]))))
        return ATLAS_OPTIC_SOLID;
    unsigned id=entry&1023;
    if (entry==0x03ff) return ATLAS_OPTIC_UNKNOWN; // undefined WORD; metatile 1023 at ground elevation is valid
    return id==METATILE_General_TallGrass || id==ATLAS_NATURE_MARSH_GRASS ||
        (id>=ATLAS_UNDERGROWTH_FIRST && id<ATLAS_UNDERGROWTH_FIRST+ATLAS_UNDERGROWTH_COUNT)
        ?ATLAS_OPTIC_COVER:ATLAS_OPTIC_OPEN;
}

u8 AtlasStream_HydraulicRole(const u16 *map,s32 x,s32 y)
{
    u16 entry,semantic;
    if (!AtlasStream_ReadLocalSemantics(map,x,y,&entry,&semantic))
        return ATLAS_HYDRAULIC_NONE;
    return AtlasHydraulic_Role(semantic);
}

// Depth and camera overlays can inspect the ready apron without a map
// lookup. No terrain sampling or dependence on a fallback bank's tile ID.
static bool8 ReadyWet(s32 x,s32 y)
{
    if ((sMapY+y < -ATLAS_WORLD_HALF_HEIGHT || sMapY+y >= ATLAS_WORLD_HALF_HEIGHT)
        && AtlasWorld_Generation() >= 37) return FALSE;
    s32 at=Index(sMapX+x,sMapY+y);
    return at>=0 && (sEntries[at]&READY) && AtlasSwim_Water(sEntries[at])
        && (!sHydraulicCount || !HydraulicSemantic(sSemantics[at]));
}

// Resource sites must be real ready vegetation, not camera-only overlay art,
// dry-looking placeholders or terrain awaiting a stream rebase.
u8 AtlasStream_LandFoodHabitat(const u16 *map,s32 x,s32 y)
{
    if (!sActive || !map || map!=sMap || (u32)x>=35 || (u32)y>=34) return 0;
    s32 at=Index(sMapX+x,sMapY+y);
    if (at<0 || !(sEntries[at]&READY)) return 0;
    u16 entry=sEntries[at]&0x3FFF;
    if (map[y*35+x]!=entry || (entry&0xFC00)!=PACK_ELEVATION(3)
        || (sSemantics[at]&0x0F)) return 0;
    unsigned id=entry&1023,behavior=AtlasRules_Attributes(entry)&255;
    if ((id==METATILE_General_TallGrass && behavior==MB_TALL_GRASS)
     || (id>=ATLAS_UNDERGROWTH_FIRST && id<ATLAS_UNDERGROWTH_FIRST+ATLAS_UNDERGROWTH_COUNT && behavior==MB_NORMAL)
     || (id==ATLAS_NATURE_MARSH_GRASS && behavior==MB_ATLAS_REEDS)
     || (id==ATLAS_MARSH_ROOT && behavior==MB_NORMAL))
        return 6; // leaf/seed and ambient invertebrate; same runtime diet bits
    return 0;
}

// A seeded row per twelve-tile band keeps neighboring crossings separated.
// Every tile of a span uses the same row, including across the longitude seam.
s32 AtlasFord_Row(s32 y)
{
    s32 band = AtlasTerrain_FloorDiv(y, 12);
    u32 key = (u32)band * 0x9E3779B9u ^ gAtlasWorldSeed;
    key = (key ^ (key >> 16)) * 0x85EBCA6Bu;
    return band * 12 + 2 + (key >> 29);
}

enum FordCell { FORD_STOP, FORD_BANK, FORD_WATER };

static enum FordCell FordCellAt(s32 x, s32 y, bool8 streamed)
{
    u16 tile;
    unsigned water, hydraulic=0;
    if (streamed)
    {
        s32 at = Index(x, y);
        if (at < 0 || !(sEntries[at] & READY)) return FORD_STOP;
        tile = sEntries[at] & 0x3FFF;
        water = sSemantics[at] & 3;
        hydraulic = AtlasHydraulic_Hazard(sSemantics[at])
            || AtlasHydraulic_Code(sSemantics[at])==ATLAS_HYDRAULIC_SMALL_FOOT
            || AtlasHydraulic_Code(sSemantics[at])==ATLAS_HYDRAULIC_PLUNGE_POOL;
    }
    else
    {
        struct AtlasCell cell;
        if (x < 0) x += ATLAS_WORLD_WIDTH;
        if (x >= ATLAS_WORLD_WIDTH) x -= ATLAS_WORLD_WIDTH;
        AtlasTerrain_Sample(x, y, &cell);
        water = cell.waterform;
        hydraulic = AtlasHydraulic_LandformCode(&cell);
        tile = AtlasTiles_At(x, y, &cell);
    }
    if (water == ATLAS_DRY && !(tile & 0xC00)) return FORD_BANK;
    if (water == ATLAS_RIVER && !hydraulic && AtlasSwim_Water(tile)) return FORD_WATER;
    return FORD_STOP;
}

// Check the entire run from any member. No isolated fragments beside
// blocked banks, ice, falls, river mouths or interrupted channels.
static bool8 FordSpan(s32 x, s32 y, bool8 streamed)
{
    if (AtlasWorld_Generation() < 32 || y <= -ATLAS_WORLD_HALF_HEIGHT + 1
        || y >= ATLAS_WORLD_HALF_HEIGHT - 1 || AtlasFord_Row(y) != y
        || FordCellAt(x, y, streamed) != FORD_WATER)
        return FALSE;
    unsigned width = 1;
    for (int dir = -1; dir <= 1; dir += 2)
    {
        s32 wx = x;
        for (;;)
        {
            if ((wx != x || dir == -1) && (FordCellAt(wx, y-1, streamed) != FORD_WATER
                || FordCellAt(wx, y+1, streamed) != FORD_WATER)) return FALSE;
            wx += dir;
            enum FordCell cell = FordCellAt(wx, y, streamed);
            if (cell == FORD_BANK) break;
            if (cell != FORD_WATER || ++width > 7) return FALSE;
        }
    }
    return TRUE;
}

bool8 AtlasFord_At(s32 x, s32 y)
{
    x %= ATLAS_WORLD_WIDTH;
    if (x < 0) x += ATLAS_WORLD_WIDTH;
    return FordSpan(x, y, FALSE);
}

bool8 AtlasStream_Ford(const u16 *map, s32 x, s32 y, u16 out[4])
{
    if (!AtlasStream_Swimmable(map, x, y)) return FALSE;
    s32 wx = sMapX + x, wy = sMapY + y;
    if (!FordSpan(wx, wy, TRUE)) return FALSE;
    if (out)
    {
        unsigned variant = ((u32)wx ^ (u32)wy ^ gAtlasWorldSeed) & 1;
        for (unsigned q = 0; q < 4; q++) out[q] = gAtlasFordWords[4*variant + q];
    }
    return TRUE;
}

/* Wet square perimeter in the authoritative coordinate ring. Precompute
 * circular row/column positions once, instead of rebuilding/unwrapping
 * a world index for each cell during water-heavy camera draws. An apron
 * outside the retained ring is still a conservative bank, exactly as
 * ReadyEntry; READY is checked on every sample. */
// A ready ordinary-water entry must have READY and an ID in the native
// water interval. Ignore collision/elevation flags here, as the legacy
// perimeter did; the real water semantic has no dry relief/pass bits.
// Combining the ID/READY range into one unsigned compare avoids repeated
// halfword loads and branches on the ARM7 Thumb hot path.
static inline bool8 DepthPackedWet(u16 entry,u16 semantic)
{
    return (u16)((entry & (READY|1023))-(READY|ATLAS_NATURE_WATER_FIRST))
        < ATLAS_NATURE_WATER_COUNT && !HydraulicSemantic(semantic);
}

// Split wrapped lines into at most two contiguous runs. The inner loop
// then advances two pointers, without reconstructing world keys, multiplying
// row indices or testing ring wrap for every sampled cell.
static bool8 DepthRunWet(unsigned at,unsigned count,unsigned stride)
{
    for (unsigned i=0;i<count;i++,at+=stride)
        if (!DepthPackedWet(sEntries[at],sSemantics[at])) return FALSE;
    return TRUE;
}

static bool8 DepthLineWet(unsigned fixed,unsigned first,unsigned count,bool8 vertical)
{
    unsigned length=SIDE-first;
    if(length>count)length=count;
    unsigned base=vertical?fixed:fixed*SIDE;
    unsigned stride=vertical?SIDE:1;
    if(!DepthRunWet(base+first*stride,length,stride))return FALSE;
    return length==count || DepthRunWet(base,count-length,stride);
}

static __attribute__((noinline)) bool8 DepthRingWetHydraulic(s32 x,s32 y,unsigned radius)
{
    int r=radius;
    int lx=sMapX+x-sX-r,ly=sMapY+y-sY-r;
    int rx=lx+2*r,ry=ly+2*r;
    if (lx<0 || ly<0 || rx>=SIDE || ry>=SIDE)return FALSE;
    unsigned left=lx+sPX,right=rx+sPX,top=ly+sPY,bottom=ry+sPY;
    if (left>=SIDE)left-=SIDE;
    if (right>=SIDE)right-=SIDE;
    if (top>=SIDE)top-=SIDE;
    if (bottom>=SIDE)bottom-=SIDE;
    unsigned span=radius*2+1;
    if (!DepthLineWet(top,left,span,FALSE) || !DepthLineWet(bottom,left,span,FALSE))
        return FALSE;
    if (++top==SIDE) top=0;
    return DepthLineWet(left,top,span-2,TRUE) && DepthLineWet(right,top,span-2,TRUE);
}

static inline bool8 LegacyDepthEntryWet(u16 entry)
{
    // Unsigned subtraction combines readiness and complete ID range in one
    // compare, without narrowing/wrapping a pending entry back into range.
    return (u32)(entry & (READY|1023)) - (READY|ATLAS_NATURE_WATER_FIRST)
        < ATLAS_NATURE_WATER_COUNT;
}

static bool8 DepthRingWet(s32 x,s32 y,unsigned radius)
{
    int r=radius;
    if ((sMapY+y-r < -ATLAS_WORLD_HALF_HEIGHT || sMapY+y+r >= ATLAS_WORLD_HALF_HEIGHT)
        && AtlasWorld_Generation() >= 37) return FALSE;
    if (sHydraulicCount) return DepthRingWetHydraulic(x,y,radius);
    int lx=sMapX+x-sX-r,ly=sMapY+y-sY-r;
    int rx=lx+2*r,ry=ly+2*r;
    if (lx<0 || ly<0 || rx>=SIDE || ry>=SIDE)return FALSE;
    unsigned left=lx+sPX,right=rx+sPX,top=ly+sPY,bottom=ry+sPY;
    if (left>=SIDE)left-=SIDE;
    if (right>=SIDE)right-=SIDE;
    if (top>=SIDE)top-=SIDE;
    if (bottom>=SIDE)bottom-=SIDE;
    const u16 *north=sEntries+top*SIDE,*south=sEntries+bottom*SIDE;
    unsigned col=left;
    for (unsigned n=0;n<=radius*2;n++)
    {
        if (!LegacyDepthEntryWet(north[col]) || !LegacyDepthEntryWet(south[col]))return FALSE;
        if (++col==SIDE)col=0;
    }
    unsigned row=top;
    for (unsigned n=1;n<radius*2;n++)
    {
        if (++row==SIDE)row=0;
        const u16 *edge=sEntries+row*SIDE;
        if (!LegacyDepthEntryWet(edge[left]) || !LegacyDepthEntryWet(edge[right]))return FALSE;
    }
    return TRUE;
}

// Gameplay meters. Inspect the ready ring, including across chunk edges.
// A missing sample is a conservative bank. Never sample terrain in a draw.
static u16 BankDistance(const u16 *map, s32 x, s32 y, unsigned limit)
{
    if (!AtlasStream_Swimmable(map,x,y)) return 0;
    s32 wx=sMapX+x, wy=sMapY+y;
    unsigned form=sSemantics[Index(wx,wy)] & 3;
    // Already validated the center. A ford cannot occur in sea or lake
    // water, or on a hazardous river. Avoid another public swim check.
    if (form==ATLAS_DRY || (form==ATLAS_RIVER && FordSpan(wx,wy,TRUE))) return 0;
    unsigned radius;
    for (radius=1; radius<limit; radius++)
        if (!DepthRingWet(x,y,radius))return radius;
    return limit;
}

bool8 AtlasStream_Diveable(const u16 *map, s32 x, s32 y)
{
    return BankDistance(map,x,y,ATLAS_DIVE_MIN_METERS)==ATLAS_DIVE_MIN_METERS;
}

u16 AtlasStream_Depth(const u16 *map, s32 x, s32 y)
{
    unsigned distance=BankDistance(map,x,y,6);
    if (distance<6 || !gAtlasPlanReady) return distance;
    s32 wx=sMapX+x, wy=sMapY+y;
    unsigned form=sSemantics[Index(wx,wy)] & 3;
    if (form==ATLAS_RIVER) return 6;
    struct AtlasPlanSample plan;
    wx%=ATLAS_WORLD_WIDTH;
    if (wx<0) wx+=ATLAS_WORLD_WIDTH;
    AtlasPlan_SampleDetail(wx,wy,&plan);
    if (form==ATLAS_LAKE)
        return 6 + (plan.water>plan.height ? (plan.water-plan.height)*3 : 0);
    // Shelves deepen gradually, then open into ocean basins.
    unsigned drop=plan.height<ATLAS_PLAN_SEA ? ATLAS_PLAN_SEA-plan.height : 0;
    return 6 + drop*drop/2;
}

_Static_assert((unsigned)ATLAS_SURFACE_DIVE_RADIUS==(unsigned)ATLAS_DIVE_MIN_METERS, "Depth presentation must match dive policy");

/* Camera-only surface words. One shared bank-distance probe, not nine full
 * depth queries: for a depth threshold the eight neighboring samples only
 * add the outer ring to the already-proven wet square. No plan sampling,
 * cache mutation, new memory, or native metatile/attribute replacement. */
bool8 AtlasStream_SurfaceWater(const u16 *map,s32 x,s32 y,u16 out[4])
{
    if (!out)return FALSE;
    unsigned distance=BankDistance(map,x,y,ATLAS_SURFACE_BROAD_RADIUS);
    unsigned tier=AtlasSurfaceDepth_Class(distance);
    if (!tier)return FALSE; // dry, ice, cascades, stale/pending map or ford
    u8 lower=0;
    if (tier>ATLAS_SURFACE_DEPTH_SHALLOW)
    {
        unsigned radius=tier==ATLAS_SURFACE_DEPTH_OPEN?ATLAS_SURFACE_DIVE_RADIUS:ATLAS_SURFACE_BROAD_RADIUS;
        // A center farther than the threshold has a proven wet outer ring.
        // At the threshold inspect the extra ring once, even in the apron.
        if (distance==radius && (radius==ATLAS_SURFACE_DIVE_RADIUS || !DepthRingWet(x,y,radius)))
        {
            int r=radius;
            for (int d=-r;d<r;d++)
            {
                if (!ReadyWet(x+d,y-r))lower|=AtlasSurfaceDepth_LowerMask(radius,d,-r);
                if (!ReadyWet(x+r,y+d))lower|=AtlasSurfaceDepth_LowerMask(radius,r,d);
                if (!ReadyWet(x-d,y+r))lower|=AtlasSurfaceDepth_LowerMask(radius,-d,r);
                if (!ReadyWet(x-r,y-d))lower|=AtlasSurfaceDepth_LowerMask(radius,-r,-d);
            }
        }
        // A passable ford is shallow even inside wet river banks. Only the
        // three seeded rows of adjacent centers can add such a contour; a
        // 7-tile maximum ford cannot border a six-tile-wide bank-free core.
        if (tier==ATLAS_SURFACE_DEPTH_OPEN && AtlasWorld_Generation()>=32)
        {
            s32 wx=sMapX+x,wy=sMapY+y;
            static const s8 ox[]={0,1,0,-1,1,1,-1,-1};
            static const s8 oy[]={-1,0,1,0,-1,1,1,-1};
            bool8 row[3];
            // Selected rows are always 2..9 inside a twelve-row band.
            // Across a band seam neither adjacent 0/11 edge can be a ford,
            // so all three probes can use one bounded row calculation.
            s32 fordRow=AtlasFord_Row(wy);
            for (int d=-1;d<=1;d++)row[d+1]=fordRow==wy+d;
            for (unsigned i=0;i<8;i++)
            {
                if ((lower&(1u<<i)) || !row[oy[i]+1])continue;
                s32 sx=wx+ox[i],sy=wy+oy[i],at=Index(sx,sy);
                if (at>=0 && (sEntries[at]&READY) && (sSemantics[at]&3)==ATLAS_RIVER
                    && FordSpan(sx,sy,TRUE))lower|=1u<<i;
            }
        }
    }
    // Native rounded lake/sea depth motifs, on the same verified ready
    // band and never over a river, waterfall or an unsupported stencil.
    if (AtlasWorld_Generation()>=50)
    {
        s32 at=Index(sMapX+x,sMapY+y);
        if(at>=0 && (sEntries[at]&READY) && (sSemantics[at]&3)!=ATLAS_RIVER)
            return AtlasSurfaceDepth50_Words(tier,lower,gAtlasSurfaceDepthFirst,out);
    }
    return AtlasSurfaceDepth_Words(tier,lower,gAtlasSurfaceDepthFirst,out);
}

/* All current-generation layer users derive from the same ready
 * surface water and deterministic seabed. The existing macro interpolation
 * cache provides true ocean-floor height (surface semantics store sea
 * level, not bottom relief). No hydrology preparation, map mutation,
 * persistent bed records, or new streaming cache. */
static s32 BedWorldX40(s32 x)
{
    s32 wx=sMapX+x;
    if (wx<0 || wx>=ATLAS_WORLD_WIDTH)
    {
        wx%=ATLAS_WORLD_WIDTH;
        if (wx<0)wx+=ATLAS_WORLD_WIDTH;
    }
    return wx;
}
static unsigned BedFloorHeight40(s32 wx,s32 wy,unsigned form)
{
    if (form==ATLAS_SEA && gAtlasPlanReady)
    {
        struct AtlasPlanSample plan;
        AtlasPlan_SampleDetail(wx,wy,&plan);
        return plan.height;
    }
    return ATLAS_PLAN_SEA;
}
static struct AtlasBedCell BedClassify40(s32 x,s32 y,unsigned form,unsigned distance)
{
    s32 wx=BedWorldX40(x),wy=sMapY+y;
    if(AtlasWorld_Generation()>=46)
        return AtlasBed_Classify46(gAtlasWorldSeed,wx,wy,form,distance,BedFloorHeight40(wx,wy,form));
    return AtlasBed_Classify(gAtlasWorldSeed,wx,wy,form,distance,BedFloorHeight40(wx,wy,form));
}
static bool8 BedSolidGeometry40(s32 x,s32 y,unsigned form)
{
    s32 wx=BedWorldX40(x),wy=sMapY+y;
    if(AtlasWorld_Generation()>=46)
    {
        if(wy< -ATLAS_WORLD_HALF_HEIGHT || wy>=ATLAS_WORLD_HALF_HEIGHT
           || form==ATLAS_DRY || form>ATLAS_LAKE)return FALSE;
        unsigned bx=wx,by=wy+ATLAS_WORLD_HALF_HEIGHT;
        int lx=bx%ATLAS_BED46_GRID,ly=by%ATLAS_BED46_GRID;
        if(!AtlasBed46_Interior(lx,ly))return FALSE;
        u32 h=AtlasBed_Hash(gAtlasWorldSeed,bx/ATLAS_BED46_GRID,by/ATLAS_BED46_GRID,0x5350494Eu);
        return AtlasBed46_PotentialSolid(h,form)
            && AtlasBed46_SolidCore(h,lx,ly,form,wy,BedFloorHeight40(wx,wy,form));
    }
    // No reef can occupy the four-wide parcel corridor, so avoid the
    // cached macro query as well on the majority of open cell edges.
    unsigned lx=(u32)wx%ATLAS_BED_GRID,ly=(u32)(wy+ATLAS_WORLD_HALF_HEIGHT)%ATLAS_BED_GRID;
    if (lx<2 || lx>=ATLAS_BED_GRID-2 || ly<2 || ly>=ATLAS_BED_GRID-2)return FALSE;
    return AtlasBed_SolidAt(gAtlasWorldSeed,wx,wy,form,5,BedFloorHeight40(wx,wy,form));
}

bool8 AtlasStream_BedGeometry(const u16 *map,s32 x,s32 y,struct AtlasBedCell *bed)
{
    if (AtlasWorld_Generation()<40 || !bed) return FALSE;
    unsigned distance=BankDistance(map,x,y,5);
    if (!distance) return FALSE;
    s32 at=Index(sMapX+x,sMapY+y);
    *bed=BedClassify40(x,y,sSemantics[at]&3,distance);
    return TRUE;
}

/* The pure solid predicate is invariant for any bank distance >=3.
 * Probe a candidate before the bounded dive-depth perimeter; no extra
 * 4-ring camera depth scans for ordinary movement through open sediment. */
static bool8 BedSolidCandidate40(const u16 *map,s32 x,s32 y)
{
    u16 entry,semantic;
    return AtlasStream_ReadLocalSemantics(map,x,y,&entry,&semantic)
        && AtlasHydraulic_Swimmable(entry,semantic)
        && BedSolidGeometry40(x,y,semantic&3);
}

bool8 AtlasStream_BedSolid(const u16 *map,s32 x,s32 y)
{
    return AtlasWorld_Generation()>=40
        && BedSolidCandidate40(map,x,y) && AtlasStream_Diveable(map,x,y);
}

bool8 AtlasStream_SubmergedPassable(const u16 *map,s32 x,s32 y)
{
    if (!AtlasStream_Diveable(map,x,y)) return FALSE;
    return AtlasWorld_Generation()<40 || !BedSolidCandidate40(map,x,y);
}

// Camera-only bottom view. The gameplay grid remains authoritative for
// collision, actors, escape to the shallows and surface restoration.
extern const u16 gAtlasBedWords[36];

static u32 BedHash(u32 x, u32 y)
{
    u32 h=gAtlasWorldSeed ^ x*0x9E3779B1u ^ y*0x85EBCA77u;
    h=(h^(h>>16))*0x7FEB352Du;
    return h^(h>>15);
}

// Visual shelves retain the rendered window bound. In generation37 reuse
// the indexed ready perimeter so an ordinary bank with hydraulic semantics
// is a real shelf boundary; avoid per-cell public stream/map checks. Older
// worlds keep the original direct-window presentation exactly.
static unsigned BedDistance(const u16 *map, int x, int y)
{
    const u16 *center = map + y*35 + x;
    bool8 hydraulicGeneration=sHydraulicCount!=0;
    for (int r=1; r<=4; r++)
    {
        if (x<r || x+r>=35 || y<r || y+r>=34) return r;
        if (hydraulicGeneration)
        {
            if (!DepthRingWet(x,y,r)) return r;
            continue;
        }
        for (int d=-r; d<r; d++)
            if (!AtlasSwim_Water(center[d-35*r]) || !AtlasSwim_Water(center[r+35*d])
             || !AtlasSwim_Water(center[35*r-d]) || !AtlasSwim_Water(center[-r-35*d]))
                return r;
    }
    return 5;
}

/* Four mirrored native corner masks, using actual ready submerged
 * obstruction, never decorative per-tile random outlines. Outside a
 * ready wet aperture the existing coastal cliff is also an obstruction. */
static bool8 BedWall40(s32 x,s32 y)
{
    // The rendered window's neighboring cell can lie in the ready
    // apron. Use the exact same ready-water/depth/core predicate there
    // without indexing the smaller native window beyond its bounds.
    if (!ReadyWet(x,y)) return TRUE;
    s32 at=Index(sMapX+x,sMapY+y);
    unsigned form=sSemantics[at]&3;
    if (!BedSolidGeometry40(x,y,form)) return FALSE;
    if (form==ATLAS_RIVER && FordSpan(sMapX+x,sMapY+y,TRUE)) return FALSE;
    return DepthRingWet(x,y,1) && DepthRingWet(x,y,2);
}

static unsigned BedCorner40(unsigned walls,unsigned q)
{
    static const u8 a[]={0,0,2,2},b[]={3,1,3,1},diagonal[]={7,4,6,5};
    unsigned edge=(!(walls&(1u<<a[q]))) | (!(walls&(1u<<b[q]))<<1);
    if (!edge && !(walls&(1u<<diagonal[q])))edge=4;
    return edge;
}

static void BedWords40(const u16 *map,s32 x,s32 y,u16 out[8],bool8 wet)
{
    struct AtlasBedCell bed={ATLAS_BED_STONE,ATLAS_BED_BARE,0,0};
    bool8 geometry=wet && AtlasStream_BedGeometry(map,x,y,&bed);
    bool8 solid=!wet || (geometry && AtlasBed_Solid(bed));
    if (wet && !geometry) // A shallow ford is an ordinary escape route.
        bed=(struct AtlasBedCell){ATLAS_BED_SAND,ATLAS_BED_BARE,3,0};
    unsigned walls=0;
    if (solid || bed.relief || bed.tone==3)
    {
        static const s8 dx[]={0,1,0,-1,1,1,-1,-1},dy[]={-1,0,1,0,-1,1,1,-1};
        for (unsigned i=0;i<8;i++)
        {
            bool8 wall=solid || bed.relief ? BedWall40(x+dx[i],y+dy[i])
                : !ReadyWet(x+dx[i],y+dy[i]);
            if (wall)walls|=1u<<i;
        }
    }
    // Actual Emerald Underwater palette banks: shallow/middle/deep
    // use the source's native purple depth ramps. Substrate detail is
    // carried by complete native texture quadrants, not land colors.
    static const u8 floorPalettes[4]={10,9,10,11};
    unsigned floorPalette=floorPalettes[bed.tone];
    for (unsigned q=0;q<4;q++)
    {
        unsigned base=bed.substrate*4+q,overlay=0;
        if (solid)
        {
            unsigned edge=BedCorner40(walls,q);
            base=edge ? ATLAS_BED40_REEF_EDGE-1+edge : ATLAS_BED40_REEF_CORE+q;
            out[q]=gAtlasBedWords40[base] ^ (edge ? q<<10 : 0);
            if (geometry && bed.feature==ATLAS_BED_ROCK && !(walls&15))
                overlay=ATLAS_BED40_BOULDER+q;
        }
        else
        {
            // The open side of a contour uses the very same obstruction
            // mask, inverted: light, traversable native shelf trim rather
            // than an opaque solid face on a passable tile.
            unsigned edge=BedCorner40(walls^255,q);
            if (edge && (bed.relief || bed.tone==3))
                out[q]=gAtlasBedWords40[ATLAS_BED40_SHELF-1+edge]^(q<<10);
            else out[q]=gAtlasBedWords40[base];
            out[q]=(out[q]&0x0FFF)|(floorPalette<<12);
            if (bed.feature==ATLAS_BED_EELGRASS || bed.feature==ATLAS_BED_KELP)
                overlay=ATLAS_BED40_KELP+q;
            else if (bed.feature==ATLAS_BED_CORAL)
                overlay=ATLAS_BED40_CORAL+q;
        }
        out[q+4]=overlay ? gAtlasBedWords40[overlay] : 0;
    }
}

/* Only used inside a confirmed deep center's ready radius-4 square.
 * The center's BankDistance==5 has already tested every tile in it.
 * A target one/two cardinal cells away and both its depth rings lie
 * inside that square, so BedWall40's readiness and radius1/2 tests
 * would be identical true. Preserve the exact per-target geometry,
 * latitude/macro-height and river-ford predicates; do not approximate
 * target depth using the center's sample at interpolation boundaries. */
static bool8 BedDeepWall47(s32 x,s32 y)
{
    s32 at=Index(sMapX+x,sMapY+y);
    if(at<0)return FALSE;
    unsigned form=sSemantics[at]&3;
    return BedSolidGeometry40(x,y,form)
        && (form!=ATLAS_RIVER || !FordSpan(sMapX+x,sMapY+y,TRUE));
}

/* Deep troughs in the authored Emerald ocean place a traversable,
 * darker directional shelf beneath a blocked raised plateau. Follow
 * the real low apron first, then the dark open sediment immediately
 * beyond it. The second visual tier requires a cardinal physical core
 * exactly two cells away via a ready open cell; no separate speculative
 * height map, no phantom walls and no extra persistent state. A bare
 * unsupported abyss remains flat 0x256. */
static void BedDeepWords47(s32 x,s32 y,unsigned walls,u16 out[8])
{
    unsigned farWalls=0;
    if(!(walls&15))
    {
        static const s8 dx[]={0,1,0,-1},dy[]={-1,0,1,0};
        for(unsigned i=0;i<4;i++)
        {
            s32 sx=x+dx[i],sy=y+dy[i],tx=sx+dx[i],ty=sy+dy[i];
            if(BedDeepWall47(tx,ty) && !BedDeepWall47(sx,sy))
                farWalls|=1u<<i;
        }
    }
    for(unsigned q=0;q<4;q++)
    {
        unsigned palette;
        unsigned base=AtlasBed47_DeepGlyph(walls,farWalls,q,&palette);
        out[q]=(gAtlasBedWords46[base]&1023)|(palette<<12);
        out[q+4]=0;
    }
}

/* Gen46 retains the genuine physical bed and the original 36 slots,
 * but reads the native seabed as rock plateaus with directional faces,
 * open violet sediment and large complete native grass beds. No
 * passable cell can receive a solid cliff glyph. */
static void BedWords46(const u16 *map,s32 x,s32 y,u16 out[8],bool8 wet,unsigned form)
{
    struct AtlasBedCell bed={ATLAS_BED_STONE,ATLAS_BED_BARE,0,0};
    bool8 geometry=wet && AtlasStream_BedGeometry(map,x,y,&bed);
    bool8 solid=!wet || (geometry && AtlasBed_Solid(bed));
    if(wet && !geometry) // A ford or shallow escape is always open.
        bed=(struct AtlasBedCell){ATLAS_BED_SAND,ATLAS_BED_BARE,3,0};
    unsigned walls=0;
    if(solid || bed.relief==1)
    {
        static const s8 dx[]={0,1,0,-1},dy[]={-1,0,1,0};
        for(unsigned i=0;i<4;i++)
            if(BedWall40(x+dx[i],y+dy[i]))walls|=1u<<i;
    }
    // Distance alone does not make inland waterways or a sunlit shelf
    // abyssal. The true marine macro depth distinguishes the stock flat
    // abyss (0x256) from normal violet sea floor (0x216 / 0x2A9).
    bool8 dark=wet && !solid && form==ATLAS_SEA && bed.tone==1;
    bool8 abyss=dark && BedFloorHeight40(BedWorldX40(x),sMapY+y,form)<ATLAS_PLAN_SEA-32;
    if(abyss && AtlasWorld_Generation()>=47)
    {
        // Only genuine physical low relief may display a directional
        // passable face. No extra palette uploads or graphics slots.
        BedDeepWords47(x,y,bed.relief==1?walls:0,out);
        return;
    }
    unsigned floorPalette=abyss?9:dark?10:11;
    for(unsigned q=0;q<4;q++)
    {
        unsigned overlay=0,overlayPalette=11;
        if(solid)
        {
            // Original native N/S and E/W are different art; their
            // asymmetrical lighting stays upright through camera moves.
            out[q]=gAtlasBedWords46[AtlasBed46_WallGlyph(walls,q)];
            if(geometry && bed.feature==ATLAS_BED_ROCK && !(walls&15))
            {
                overlay=ATLAS_BED46_BOULDER+q;
                overlayPalette=7;
            }
        }
        else
        {
            unsigned base=abyss?ATLAS_BED46_ABYSS:
                AtlasBed46_FloorGlyph(bed.substrate,q),flags=0;
            unsigned edge=AtlasBed46_Exposure(walls^15,q);
            if(!dark && bed.relief==1 && edge)
            {
                // These are actual open sediment transitions in the
                // authored maps, not decorative collision-looking rock.
                base=ATLAS_BED46_LOW_RIM-1+edge;
                if(edge==1)flags=(q&2)<<10;
                else if(edge==2)flags=((q&1)^1)<<10;
                else flags=q<<10;
            }
            out[q]=(gAtlasBedWords46[base]&1023)|flags|(floorPalette<<12);
            if(!dark && (bed.feature==ATLAS_BED_EELGRASS || bed.feature==ATLAS_BED_KELP))
            {
                overlay=ATLAS_BED46_WEED+q;
                overlayPalette=bed.feature==ATLAS_BED_KELP?6:8;
            }
            else if(!dark && bed.feature==ATLAS_BED_CORAL)
                overlay=ATLAS_BED46_CORAL+q;
        }
        out[q+4]=overlay?(gAtlasBedWords46[overlay]&1023)|(overlayPalette<<12):0;
    }
}

bool8 AtlasStream_Bed(const u16 *map, s32 x, s32 y, u16 out[8])
{
    if (!sActive || !map || map!=sMap || !out || (u32)x>=35 || (u32)y>=34)
        return FALSE;
    s32 wx=sMapX+x, wy=sMapY+y;
    s32 at=Index(wx,wy);
    if (at<0 || !(sEntries[at]&READY) || map[y*35+x]!=ReadyEntry(x,y))
        return FALSE;
    if (wx<0 || wx>=ATLAS_WORLD_WIDTH)
    {
        wx%=ATLAS_WORLD_WIDTH;
        if (wx<0) wx+=ATLAS_WORLD_WIDTH;
    }
    u32 hash=BedHash(wx,wy);
    unsigned form=sSemantics[at]&3;
    bool8 wet=AtlasHydraulic_Swimmable(map[y*35+x],sSemantics[at]);
    if (AtlasWorld_Generation()>=46)
    {
        BedWords46(map,x,y,out,wet,form);
        return TRUE;
    }
    if (AtlasWorld_Generation()>=40)
    {
        BedWords40(map,x,y,out,wet);
        return TRUE;
    }
    unsigned tone=0, decoration=0;
    if (wet)
    {
        // Contiguous shelves follow distance to the nearest obstruction.
        unsigned distance=BedDistance(map,x,y);
        tone=distance<3 ? 3 : distance<5 ? 2 : 1;
        if (distance>=3)
        {
            unsigned patch=BedHash((u32)wx/4,(u32)(wy+ATLAS_WORLD_HALF_HEIGHT)/4)&7;
            unsigned roll=hash>>24;
            if (roll<14) decoration=20;
            else if (roll<19) decoration=32;
            else if (patch<3 && roll<115)
                decoration=form==ATLAS_SEA && patch==0 ? 28 : 24;
            else if (form==ATLAS_SEA && roll<32) decoration=28;
        }
    }
    for (unsigned q=0; q<4; q++)
    {
        unsigned bits=hash>>(q*5);
        unsigned variant=(bits&7)<5 ? 0 : (bits&7)-4;
        u16 word=gAtlasBedWords[4*tone+variant] ^ ((bits&24)<<7);
        if (wet && tone==3)
        {
            int dx=(q&1) ? 1 : -1, dy=(q&2) ? 1 : -1;
            unsigned edge=(!ReadyWet(x,y+dy))
                        | (!ReadyWet(x+dx,y)<<1);
            if (!edge && !ReadyWet(x+dx,y+dy)) edge=4;
            if (edge) word=gAtlasBedWords[15+edge] ^ (q<<10);
        }
        out[q]=word;
        out[q+4]=decoration ? gAtlasBedWords[decoration+q] : 0;
    }
    return TRUE;
}

// Full water has an empty BG2 above the animated bed. Keep partial
// masks, stone rows and cold water clear. Never sample terrain in the camera.
static bool8 WaterPlant(s32 x, s32 y, bool8 streamed, bool8 sea, u16 out[4])
{
    if (AtlasWorld_Generation() < 32 || y < -ATLAS_WORLD_HALF_HEIGHT + 4
        || y >= ATLAS_WORLD_HALF_HEIGHT - 4 || (!sea && AtlasFord_Row(y) == y))
        return FALSE;
    u32 wx = x < 0 ? x + ATLAS_WORLD_WIDTH : x >= ATLAS_WORLD_WIDTH ? x - ATLAS_WORLD_WIDTH : x;
    u32 patch = (wx >> 2) * 0x9E3779B9u ^ ((u32)y >> 2) * 0x85EBCA6Bu ^ gAtlasWorldSeed;
    patch = (patch ^ (patch >> 16)) * 0x7FEB352Du;
    u32 detail = (wx * 0x85EBCA6Bu + (u32)y * 0xC2B2AE35u) ^ patch;
    detail = (detail ^ (detail >> 16)) * 0x9E3779B9u;
    if ((patch >> 29) < 3 || (detail >> 28) >= 5) return FALSE;

    struct AtlasHabitat habitat;
    u16 ignored;
    u16 center = streamed ? sSemantics[Index(x,y)] : AtlasTiles_Describe(wx, y, &ignored);
    if (sea ? (center & 3) != ATLAS_SEA : ((center & 3) != ATLAS_RIVER && (center & 3) != ATLAS_LAKE)) return FALSE;
    if ((center&3)==ATLAS_RIVER && (center&0xF0)) return FALSE;
    AtlasHabitat_Sample(y, center >> 8, 0, 0, ATLAS_DRY, &habitat);
    if (habitat.temperature < (sea ? 110 : 85)) return FALSE;
    bool8 nearBank = FALSE;
    for (int d = 0; d < 4 && !nearBank; d++)
    {
        for (int r = 2; r <= 4; r++)
        {
            s32 px = x + (d == 0 ? r : d == 1 ? -r : 0);
            s32 py = y + (d == 2 ? r : d == 3 ? -r : 0);
            u16 cell;
            if (streamed)
            {
                s32 at = Index(px,py);
                if (at < 0 || !(sEntries[at] & SAMPLED)) return FALSE;
                cell = sSemantics[at];
            }
            else cell = AtlasTiles_Describe(px,py,&ignored);
            if ((cell & 3) == ATLAS_DRY)
            {
                nearBank = sea ? (cell & 0xFC) == 4 : !(cell & 0xFC);
                break;
            }
            if ((cell & 3) != (center & 3)) break;
        }
    }
    if (!nearBank) return FALSE;
    if (sea)
    {
        unsigned first = habitat.temperature >= 160 && (detail & 1) ? 0 : 4;
        unsigned flip = (detail >> 12) & 1;
        for (unsigned q = 0; q < 4; q++)
            out[q] = gAtlasReefWords[first + (q ^ flip)] ^ (flip << 10);
        return TRUE;
    }
    unsigned variant = (detail & 7) < 3 ? 1 + ((detail >> 8) & 1) : 0;
    unsigned flip = (detail >> 12) & 1;
    for (unsigned q = 0; q < 4; q++)
        out[q] = gAtlasLilyWords[4*variant + (q ^ flip)] ^ (flip << 10);
    return TRUE;
}

bool8 AtlasLily_At(s32 x, s32 y, u16 out[4])
{
    x %= ATLAS_WORLD_WIDTH;
    if (x < 0) x += ATLAS_WORLD_WIDTH;
    return (AtlasTerrain_Tile(x,y) & 1023) == ATLAS_LILY_WATER && WaterPlant(x,y,FALSE,FALSE,out);
}

bool8 AtlasStream_Lily(const u16 *map, s32 x, s32 y, u16 out[4])
{
    return AtlasStream_Swimmable(map,x,y) && (map[y*35+x] & 1023) == ATLAS_LILY_WATER
        && WaterPlant(sMapX+x,sMapY+y,TRUE,FALSE,out);
}

bool8 AtlasReef_At(s32 x, s32 y, u16 out[4])
{
    x %= ATLAS_WORLD_WIDTH;
    if (x < 0) x += ATLAS_WORLD_WIDTH;
    return (AtlasTerrain_Tile(x,y) & 1023) == ATLAS_REEF_WATER && WaterPlant(x,y,FALSE,TRUE,out);
}

bool8 AtlasStream_Reef(const u16 *map, s32 x, s32 y, u16 out[4])
{
    return AtlasStream_Swimmable(map,x,y) && (map[y*35+x] & 1023) == ATLAS_REEF_WATER
        && WaterPlant(sMapX+x,sMapY+y,TRUE,TRUE,out);
}

static bool8 RestoreCrown(s32 x, s32 y, u16 ready)
{
    unsigned first = AtlasVegetation_First(ready);
    unsigned part = AtlasVegetation_Part(ready);
    x -= (s32)(part % 3);
    y -= (s32)(part / 3);
    if (x < 0 || x > 32 || y < 0 || y > 31) return FALSE;

    // Validate the entire stamp before publishing any change. The nine
    // cached parts must agree on the same anchor and family.
    for (s32 i = 0; i < 9; i++)
    {
        s32 px = x + i % 3, py = y + i / 3;
        u16 expected = PACK_ELEVATION(3) | PACK_COLLISION(1) | (first + i);
        u16 current = sMap[py * 35 + px];
        if (ReadyEntry(px, py) != expected
            || (current != expected && !AtlasRules_CanRestore(current, expected))) return FALSE;
    }
    for (s32 i = 0; i < 9; i++)
        sMap[(y + i / 3) * 35 + x + i % 3] = PACK_ELEVATION(3) | PACK_COLLISION(1) | (first + i);
    return TRUE;
}

s8 AtlasStream_Grade(const u16 *map, s32 x, s32 y, s32 nextX, s32 nextY)
{
    if (!sActive || !map || map != sMap || (u32)x >= 35 || (u32)y >= 34
        || (u32)nextX >= 35 || (u32)nextY >= 34)
        return 0;
    int dx = nextX - x, dy = nextY - y;
    if (dx * dx + dy * dy != 1) return 0;
    u16 from = ReadyEntry(x, y), to = ReadyEntry(nextX, nextY);
    if (!from || !to || map[y * 35 + x] != from || map[nextY * 35 + nextX] != to)
        return 0;
    return AtlasClimb_Grade(from, to, sSemantics[Index(sMapX+x, sMapY+y)],
                            sSemantics[Index(sMapX+nextX, sMapY+nextY)], dy);
}

// Look only at resolved trees, since rejected nine-part crowns leave
// grass behind. Camera draws must never generate a missing neighbor.
static bool8 Grove(s32 x, s32 y, u16 id, const u16 cells[9], bool8 streamed, u16 out[4])
{
    if (id < ATLAS_NATURE_GRASS_FIRST || id >= ATLAS_NATURE_GRASS_FIRST + 4
        || AtlasWorld_Generation() < 32) return FALSE;
    u32 wx = x < 0 ? x + ATLAS_WORLD_WIDTH : x >= ATLAS_WORLD_WIDTH ? x - ATLAS_WORLD_WIDTH : x;
    u32 h = wx * 0x9E3779B1u ^ (u32)y * 0x85EBCA77u ^ gAtlasWorldSeed;
    h = (h ^ (h >> 16)) * 0x7FEB352Du;
    h ^= h >> 15;
    // Increase only the floor detail beside complete resolved crowns.
    // Four-cell patches alternate thin and lush forest-floor accents.
    // Keep the old meadow density exactly; no new metatile or collision.
    u32 patch = (wx >> 2) * 0x85EBCA77u ^ ((u32)y >> 2) * 0x9E3779B1u ^ gAtlasWorldSeed;
    u32 grovePatch=(patch^(patch>>16))*0x7FEB352Du;
    grovePatch^=grovePatch>>15;
    unsigned threshold=8+((grovePatch>>29)&3);
    bool8 layered=AtlasWorld_Generation()>=53;
    if ((h & 15) >= (layered?15:threshold)) return FALSE;
    for (int i = 0; i < 9; i++)
        if (cells[i] & 255) return FALSE;

    // Rotate the search order to favor different canopy edges in dense
    // stands. Missing ready neighbors fail closed; only actual complete
    // tree entries, never proposals, can authorize forest floor accents.
    static const u8 around[8]={0,1,2,5,8,7,6,3};
    unsigned tree=9, crowns=0;
    for (unsigned n=0;n<8;n++)
    {
        unsigned i=around[(n+(h>>12))&7];
        s32 px=x+(s32)(i%3)-1,py=y+(s32)(i/3)-1;
        bool8 actual;
        if (streamed)
        {
            s32 at = Index(px,py);
            if (at < 0 || !(sEntries[at] & READY)) return FALSE;
            u16 ready=sEntries[at]&0x3fff;
            actual = AtlasVegetation_IsTree(ready & 1023);
            if(layered)
            {
                s32 lx=px-sMapX,ly=py-sMapY;
                if((u32)lx<35 && (u32)ly<34 && sMap[ly*35+lx]!=ready)
                    return FALSE;
            }
        }
        else actual = AtlasVegetation_IsTree(AtlasTerrain_Tile(px,py) & 1023);
        if(actual)
        {
            if(tree==9)tree=i;
            if(!layered)break;
            crowns++;
        }
    }
    unsigned quadrant=(h>>4)&3,kind=2;
    if(tree==9)
    {
        // Preserve all original open meadow outcomes exactly.
        if((h&15)>=4 || (patch>>30) || (h&2))return FALSE;
    }
    else
    {
        // A complete low green shrub stamp supplies substantial ground
        // cover without drawing a new obstacle. The other patches retain
        // small mushrooms and leaf litter. Never emit either shrub half
        // alone; both quarters occupy one row toward the canopy.
        unsigned tx=tree%3,ty=tree/3;
        if(tx!=1)quadrant=(quadrant&2)|(tx==2);
        if(ty!=1)quadrant=(quadrant&1)|((ty==2)<<1);
        unsigned detail=(h>>8)&3;
        if(layered)
        {
            unsigned clump=AtlasUnderstory_Clump53(wx,y,gAtlasWorldSeed);
            // Thin clearings stay visibly clear; heavily sheltered edges
            // receive more full shrubs. Keep every old four-in-sixteen
            // tree-edge accent, but allow heterogeneous denser patches.
            threshold=5+(clump>>5)+(crowns>=3?3:0);
            if((h&15)>=threshold)return FALSE;
            if(clump>112 && ((h>>13)&1))detail|=2;
            if(detail<2 && crowns>=2 && clump>=88 && ((h>>11)&1))
            {
                // Two independently complete quarter motifs, not halves
                // of a plant. No extra walkable obstacle/collision.
                out[0]=out[1]=out[2]=out[3]=0;
                out[quadrant]=gAtlasGroveWords[detail]^(h&1024);
                out[quadrant^1]=gAtlasGroveWords[1-detail]^((h>>1)&1024);
                return TRUE;
            }
        }
        if(detail>=2)
        {
            unsigned row=quadrant&2,flip=(h>>10)&1;
            out[0]=out[1]=out[2]=out[3]=0;
            for(unsigned q=0;q<2;q++)
                out[row+q]=gAtlasRegionalWords[2+(q^flip)]^(flip<<10);
            return TRUE;
        }
        kind=detail;
    }
    out[0] = out[1] = out[2] = out[3] = 0;
    out[quadrant] = gAtlasGroveWords[kind] ^ (h & 1024);
    return TRUE;
}

bool8 AtlasGrove_At(s32 x, s32 y, u16 id, const u16 cells[9], u16 out[4])
{
    return Grove(x,y,id,cells,FALSE,out);
}

static bool8 GroundOverlay(const u16 *map, s32 x, s32 y, u16 id, u16 out[4], bool8 flowers)
{
    unsigned material = AtlasSlope_Material(id);
    if (material >= 4 || !sActive || !map || map != sMap || (u32)x >= 35 || (u32)y >= 34)
        return FALSE;
    // Reuse sampled geography, including the apron. No waiting or new jobs.
    u16 cells[9];
    for (int j = 0; j < 3; j++)
        for (int i = 0; i < 3; i++)
        {
            s32 index = Index(sMapX + x + i - 1, sMapY + y + j - 1);
            if (index < 0 || !(sEntries[index] & SAMPLED)) return FALSE;
            cells[3*j+i] = sSemantics[index];
        }
    if (AtlasGorgeRamp_Art(map,x,y,id,material,cells,out)) return TRUE;
    if (AtlasSlope_Select(material, cells, out)) return TRUE;
    if (!flowers || map[y*35+x] != ReadyEntry(x,y) || (map[y*35+x] & 1023) != id)
        return FALSE;
    s32 wx = sMapX+x, wy = sMapY+y;
    if (material == 0 ? AtlasFoliage_BankFlower(wx,wy,id,cells,out) || Grove(wx,wy,id,cells,TRUE,out)
                      : AtlasFoliage_Regional(wx,wy,id,cells,out))
        return TRUE;
    unsigned at = Index(wx,wy);
    unsigned tag = (sAccent[at >> 2] >> (2*(at & 3))) & 3;
    static const u8 biomes[] = {0, ATLAS_JUNGLE, ATLAS_SAVANNA, ATLAS_WETLAND};
    return tag && AtlasFoliage_Biome(wx,wy,id,cells,biomes[tag],out);
}

/* Physical admission uses only sampled data so a preview cannot depend on
 * whether either wall has already published its final native tile. */
static bool8 ReadCaveFrame45(s32 x,s32 y,u16 halo[25],u16 jambs[2],unsigned *ready)
{
    *ready=0;
    for(unsigned i=0;i<25;i++)
    {
        s32 at=Index(x+(s32)(i%5)-2,y+(s32)(i/5)-2);
        if(at<0 || !(sEntries[at]&SAMPLED))return FALSE;
        halo[i]=sSemantics[at];
        if(i==11 || i==13)
        {
            unsigned side=i==13;
            jambs[side]=sEntries[at]&0x3FFF;
            if(sEntries[at]&READY)*ready|=1u<<side;
        }
    }
    return TRUE;
}
static bool8 CaveFrame45(s32 x,s32 y,bool8 *qualified)
{
    u16 halo[25],jambs[2];unsigned ready;
    if(!ReadCaveFrame45(x,y,halo,jambs,&ready))return FALSE;
    *qualified=AtlasCaveArt_Frame45(x,y,halo,jambs,ready);
    return TRUE;
}
/* Return FALSE only for missing sampled dependencies. A raw mouth
 * proposal is not enough: use the same Gen45 frame certificate. */
static bool8 CaveCrown45(s32 x,s32 y,bool8 *eligible)
{
    *eligible=FALSE;
    s32 cap=Index(x,y),mouth=Index(x,y+1);
    if(cap<0 || mouth<0 || !(sEntries[cap]&SAMPLED) || !(sEntries[mouth]&SAMPLED))return FALSE;
    if(!AtlasCaveArt_Proposal(sEntries[mouth]))return TRUE;
    bool8 qualified;
    if(!CaveFrame45(x,y+1,&qualified))return FALSE;
    if(!qualified)return TRUE;
    u16 halo[25];
    for(unsigned i=0;i<25;i++)
    {
        s32 at=Index(x+(s32)(i%5)-2,y+(s32)(i/5)-2);
        if(at<0 || !(sEntries[at]&SAMPLED))return FALSE;
        halo[i]=sSemantics[at];
    }
    *eligible=AtlasCaveArt_Crown45(x,y,halo,sEntries[cap]&0x3fff,!!(sEntries[cap]&READY));
    return TRUE;
}
bool8 AtlasStream_CaveRoof45(const u16 *map,s32 mouthX,s32 mouthY)
{
    if(AtlasWorld_Generation()<45 || !sActive || !map || map!=sMap
        || (u32)mouthX>=35 || (u32)mouthY>=34
        || ReadyEntry(mouthX,mouthY)!=(0x3400|ATLAS_CAVE_MOUTH)
        || map[mouthY*35+mouthX]!=(0x3400|ATLAS_CAVE_MOUTH))return FALSE;
    s32 wx=sMapX+mouthX,wy=sMapY+mouthY;
    u16 halo[25],jambs[2];unsigned ready;
    s32 north=Index(wx,wy-1);
    if(north<0 || !(sEntries[north]&SAMPLED) || !ReadCaveFrame45(wx,wy,halo,jambs,&ready)
        || !AtlasCaveArt_Frame45(wx,wy,halo,jambs,ready))return FALSE;
    bool8 cap=FALSE;
    return AtlasCaveArt_Roof45(wx,wy,halo,sEntries[north]&0x3fff,!!(sEntries[north]&READY))
        || (CaveCrown45(wx,wy-1,&cap) && cap);
}

bool8 AtlasStream_CaveArt(const u16 *map, s32 x, s32 y, u16 *base)
{
    if (!base || !sActive || !map || map != sMap || (u32)x >= 35 || (u32)y >= 34)
        return FALSE;
    u16 mouth = PACK_METATILE(ATLAS_CAVE_MOUTH) | PACK_COLLISION(1) | PACK_ELEVATION(3);
    if (map[y*35+x] != mouth || ReadyEntry(x,y) != mouth)
        return FALSE;
    u16 cells[9];
    for (int j = 0; j < 3; j++)
        for (int i = 0; i < 3; i++)
        {
            s32 at = Index(sMapX+x+i-1,sMapY+y+j-1);
            if (at < 0 || !(sEntries[at] & SAMPLED)) return FALSE;
            cells[3*j+i] = sSemantics[at];
        }
    if (!AtlasCaveArt_Cliff(cells, base)) return FALSE;
    if (AtlasWorld_Generation() >= 38) *base = AtlasCaveArt_RockBase(*base);
    return TRUE;
}

/* Resolve only an already sampled, ordinary local cell. Camera prefetch
 * can see a ready rock jamb just before its neighboring mouth/roof is
 * published; recomposing sampled physical data yields the same answer
 * without a cache repair, terrain query or new map write. Pending cover
 * (tree crowns, marsh and boulders) cannot prove an open or solid edge. */
static bool8 CaveFacadeCell45(s32 wx,s32 wy,u16 *entry,u16 *sem)
{
    s32 at=Index(wx,wy);
    if(at<0 || !(sEntries[at]&SAMPLED))return FALSE;
    *sem=sSemantics[at];
    *entry=sEntries[at]&0x3FFF;
    if(sEntries[at]&READY)return TRUE;
    if(AtlasVegetation_IsTree(*entry) || AtlasVegetation_IsMarsh(*entry)
        || AtlasVegetation_IsBoulder(*entry))return FALSE;
    u16 cells[9];
    for(unsigned i=0;i<9;i++)
    {
        s32 n=Index(wx+(s32)(i%3)-1,wy+(s32)(i/3)-1);
        if(n<0 || !(sEntries[n]&SAMPLED))return FALSE;
        cells[i]=sSemantics[n];
    }
    *entry=AtlasTiles_Render(*entry,cells);
    bool8 cap=FALSE;
    if(AtlasCaveArt_CapCandidate(*entry,*sem) && CaveCrown45(wx,wy,&cap) && cap)
        *entry=AtlasCaveArt_CrownEntry45();
    return TRUE;
}

/* The ±6 interval can cross two native 16-cell cave-column strips,
 * or their shortened longitude-seam neighbor. Hash only the center and
 * two endpoints instead of scanning each coordinate of every cliff. */
static unsigned CaveFacadeColumns45(s32 wx,s8 offsets[3])
{
    unsigned count=0;
    if(wx<0)wx+=ATLAS_WORLD_WIDTH;
    if(wx>=ATLAS_WORLD_WIDTH)wx-=ATLAS_WORLD_WIDTH;
    static const s8 reach[]={0,-ATLAS_CAVE45_SIDE_REACH,ATLAS_CAVE45_SIDE_REACH};
    for(unsigned i=0;i<3;i++)
    {
        s32 sample=wx+reach[i];
        if(sample<0)sample+=ATLAS_WORLD_WIDTH;
        if(sample>=ATLAS_WORLD_WIDTH)sample-=ATLAS_WORLD_WIDTH;
        s32 candidate=AtlasCave_Column(sample,gAtlasWorldSeed);
        if(candidate>=ATLAS_WORLD_WIDTH)continue;
        s32 delta=candidate-wx;
        if(delta>ATLAS_WORLD_WIDTH/2)delta-=ATLAS_WORLD_WIDTH;
        if(delta< -ATLAS_WORLD_WIDTH/2)delta+=ATLAS_WORLD_WIDTH;
        if(delta< -ATLAS_CAVE45_SIDE_REACH || delta>ATLAS_CAVE45_SIDE_REACH)continue;
        bool8 duplicate=FALSE;
        for(unsigned j=0;j<count;j++)if(offsets[j]==delta)duplicate=TRUE;
        if(!duplicate)offsets[count++]=delta;
    }
    // Few candidates; prefer the smallest absolute coordinate distance.
    for(unsigned i=1;i<count;i++)
    {
        s8 d=offsets[i]; unsigned j=i;
        while(j && (offsets[j-1]<0?-offsets[j-1]:offsets[j-1])>(d<0?-d:d))
        { offsets[j]=offsets[j-1]; j--; }
        offsets[j]=d;
    }
    return count;
}

bool8 AtlasStream_CaveFacade45(const u16 *map,s32 x,s32 y,struct AtlasCaveFacade45 *out)
{
    u16 entry,sem;
    if(AtlasWorld_Generation()<45 || !out
        || !AtlasStream_ReadLocalSemantics(map,x,y,&entry,&sem))return FALSE;
    bool8 self=(entry==(0x3400|ATLAS_CAVE_MOUTH));
    if(!self && !AtlasCaveArt_Face(entry,sem))return FALSE;
    s32 wx=sMapX+x,wy=sMapY+y;
    // Nearest candidate column first. Bound the true same-row face
    // farther than the old ±2 recolor, otherwise a long genuine cliff
    // abruptly changes back to the thin gray contour next to its mouth.
    // The scan walks only sampled geometry; a gap ends this owner.
    s8 offsets[3]={0};
    unsigned count=self?1:CaveFacadeColumns45(wx,offsets);
    for(unsigned lane=0;lane<count;lane++)
    {
        s32 dx=offsets[lane];
        unsigned width=(dx<0?-dx:dx)+1;
        s32 step=dx<0?-1:1;
        for(unsigned dy=0;dy<=(!self && width<=3);dy++)
        {
            if(!self && !dx && !dy)continue;
            s32 mx=wx+dx,my=wy+dy,at=Index(mx,my);
            if(at<0 || !(sEntries[at]&SAMPLED))continue;
            u16 proposal=sEntries[at]&0x3FFF;
            if(!AtlasCaveArt_Proposal(proposal))continue;
            // A READY owner must still be the original native doorway,
            // never a stale changed map cell or rejected physical proposal.
            if(sEntries[at]&READY)
            {
                s32 lx=mx-sMapX,ly=my-sMapY;
                if(proposal!=(0x3400|ATLAS_CAVE_MOUTH)
                    || ((u32)lx<35 && (u32)ly<34 && map[ly*35+lx]!=proposal))continue;
            }
            u16 halo[25],jambs[2];unsigned ready;
            if(!ReadCaveFrame45(mx,my,halo,jambs,&ready)
                || !AtlasCaveArt_Frame45(mx,my,halo,jambs,ready))continue;
            s32 north=Index(mx,my-1);
            bool8 cap=FALSE;
            bool8 roof=(north>=0 && (sEntries[north]&SAMPLED)
                && AtlasCaveArt_Roof45(mx,my,halo,sEntries[north]&0x3FFF,!!(sEntries[north]&READY)))
                || (CaveCrown45(mx,my-1,&cap) && cap);
            if(!dx && dy && !roof)continue;

            // Same bounded cardinal connectivity as the physical rock
            // conversion. Both a natural wall and the entrance are solid
            // center proposals; no diagonal-only or unrelated boulder arm.
            unsigned end=width*(dy+1)-1,solid=1u|(1u<<end);
            for(unsigned p=1;p<end;p++)
            {
                s32 px=wx+(s32)(p%width)*step,py=wy+(s32)(p/width);
                u16 v,s;
                if((roof && px==mx && py==my-1)
                    || (CaveFacadeCell45(px,py,&v,&s) && AtlasCaveArt_Face(v,s)))
                    solid|=1u<<p;
            }
            if(dy ? !AtlasCaveArt_LinkedFace(width,dy+1,solid)
                  : solid!=((1u<<width)-1))continue;

            struct AtlasCaveFacade45 f={0};
            f.dx=-dx;f.dy=-(s32)dy;f.material=(halo[12]>>2)&3;f.roof=roof;
            // Interior shoulders share the doorway's exposed stone colors;
            // farther connected face transitions with the real local material.
            if(width>3)f.material=(sem>>2)&3;
            static const s8 sx[]={0,1,0,-1},sy[]={-1,0,1,0};
            for(unsigned d=0;d<4;d++)
            {
                s32 px=wx+sx[d],py=wy+sy[d];
                if(px==mx && (py==my || (roof && py==my-1)))
                {f.solid|=1u<<d;continue;}
                u16 v,s;
                if(!CaveFacadeCell45(px,py,&v,&s))continue;
                if(AtlasCaveArt_Face(v,s))f.solid|=1u<<d;
                else if(!(v&0xC00) && !(s&3))
                {
                    f.dry|=1u<<d;
                    f.floor[d]=(s>>2)&3;
                }
            }
            *out=f;
            return TRUE;
        }
    }
    return FALSE;
}

bool8 AtlasStream_CaveCapArt(const u16 *map,s32 x,s32 y)
{
    if (AtlasWorld_Generation()!=38 || !sActive || !map || map!=sMap || (u32)x>=35 || (u32)y>=33) return FALSE;
    u16 cap=PACK_METATILE(ATLAS_SOLID_ROCK_BOULDER)|PACK_COLLISION(1)|PACK_ELEVATION(3),base;
    return map[y*35+x]==cap && ReadyEntry(x,y)==cap && AtlasStream_CaveArt(map,x,y+1,&base);
}

bool8 AtlasStream_Slope(const u16 *map, s32 x, s32 y, u16 id, u16 out[4])
{
    return GroundOverlay(map, x, y, id, out, FALSE);
}

bool8 AtlasStream_GroundOverlay(const u16 *map, s32 x, s32 y, u16 id, u16 out[4])
{
    return GroundOverlay(map, x, y, id, out, TRUE);
}

bool8 AtlasFoliage_Pine(u16 id, s32 centerY, u8 elevation, u16 out[4])
{
    if (!AtlasVegetation_IsTree(id)) return FALSE;
    // Tree placement already excludes tundra and water. Temperature is
    // independent of rain and vapor. Use the same model as biome selection.
    struct AtlasHabitat habitat;
    AtlasHabitat_Sample(centerY, elevation, 0, 0, ATLAS_DRY, &habitat);
    if (habitat.temperature < 45 || habitat.temperature >= 85) return FALSE;
    unsigned part = AtlasVegetation_Part(id);
    bool8 mirror = AtlasVegetation_First(id) == ATLAS_ALT_TREE_FIRST;
    if (mirror) part = part / 3 * 3 + 2 - part % 3;
    for (unsigned q = 0; q < 4; q++)
    {
        u16 word = gAtlasPineWords[part * 4 + (q ^ mirror)];
        out[q] = mirror && word ? word ^ 0x400 : word;
    }
    return TRUE;
}

bool8 AtlasStream_Pine(const u16 *map, s32 x, s32 y, u16 id, u16 out[4])
{
    if (!AtlasVegetation_IsTree(id) || !sActive || !map || map != sMap
        || (u32)x >= 35 || (u32)y >= 34 || (ReadyEntry(x,y) & 1023) != id)
        return FALSE;
    unsigned part = AtlasVegetation_Part(id);
    s32 cx = sMapX + x + 1 - (s32)(part % 3);
    s32 cy = sMapY + y + 1 - (s32)(part / 3);
    s32 at = Index(cx, cy);
    if (at < 0 || !(sEntries[at] & SAMPLED)) return FALSE;
    return AtlasFoliage_Pine(id, cy, sSemantics[at] >> 8, out);
}

bool8 AtlasStream_WarmFoliage(const u16 *map, s32 x, s32 y, u16 id)
{
    return sActive && map && map == sMap && (u32)x < 35 && (u32)y < 34
        && AtlasTerrain_WarmFoliage(sMapX + x, sMapY + y, id);
}

bool8 AtlasStream_RestoreArt(u16 *map, s32 x, s32 y)
{
    if (!sActive || !map || map != sMap || (u32)x >= 35 || (u32)y >= 34) return FALSE;
    u16 ready = ReadyEntry(x, y);
    u16 *entry = &map[y * 35 + x];
    if (!ready || *entry == ready || !AtlasRules_CanRestore(*entry, ready)) return FALSE;
    if (AtlasVegetation_IsTree(ready)) return RestoreCrown(x, y, ready);
    *entry = ready;
    return TRUE;
}

static bool8 IsReady(s32 x, s32 y)
{
    s32 i = Index(x,y);
    return i >= 0 && (sEntries[i] & READY);
}
bool8 AtlasStream_ReadSemantics(s32 x,s32 y,u16 *out)
{
    s32 index;
    if (!sActive || !out || y < -ATLAS_WORLD_HALF_HEIGHT || y >= ATLAS_WORLD_HALF_HEIGHT) return FALSE;
    x%=ATLAS_WORLD_WIDTH;if (x<0) x+=ATLAS_WORLD_WIDTH;
    index=Index(Unwrap(x),y);
    if (index<0 || !(sEntries[index]&READY)) return FALSE;
    *out=sSemantics[index];return TRUE;
}
bool8 AtlasStream_ReadLocalSemantics(const u16 *map,s32 x,s32 y,u16 *entry,u16 *semantics)
{
    if (!sActive || !map || map != sMap || !entry || !semantics
        || (u32)x >= 35 || (u32)y >= 34
        || sMapY+y < -ATLAS_WORLD_HALF_HEIGHT || sMapY+y >= ATLAS_WORLD_HALF_HEIGHT)
        return FALSE;
    s32 at = Index(sMapX+x,sMapY+y);
    if (at < 0 || !(sEntries[at]&READY)) return FALSE;
    u16 ready = sEntries[at]&0x3FFF;
    if (map[y*35+x] != ready) return FALSE;
    *entry = ready;
    *semantics = sSemantics[at];
    return TRUE;
}
/* The ordinary profile owner was tagged at SampleSlot publication.
 * Never recalculate geography during camera drawing. Outside the native
 * map's 35x34 window, the ready stream's existing apron remains valid;
 * if a visible map cell has changed, the stale tag cannot authorize art. */
static bool8 MountainRead48(const u16 *map,s32 x,s32 y,struct AtlasMountainNeighbor48 *out)
{
    if(sMapY+y< -ATLAS_WORLD_HALF_HEIGHT || sMapY+y>=ATLAS_WORLD_HALF_HEIGHT)return FALSE;
    s32 at=Index(sMapX+x,sMapY+y);
    if(at<0 || !(sEntries[at]&READY))return FALSE;
    u16 entry=sEntries[at]&0x3FFF;
    if((u32)x<35 && (u32)y<34 && map[y*35+x]!=entry)return FALSE;
    out->entry=entry;
    out->semantic=sSemantics[at];
    out->ordinary=AtlasMountainArt48_TagContext(out->semantic)
        && (((sAccent[at>>2]>>(2*(at&3)))&3)==1);
    return TRUE;
}

static bool8 MountainCrownRead(const u16 *map,s32 x,s32 y,u16 id,struct AtlasMountainArt48 *art)
{
    struct AtlasMountainNeighbor48 center,near[4];
    if(!MountainRead48(map,x,y,&center) || (center.entry&1023)!=id
       || !center.ordinary || (center.entry&0xC00)
       || ((center.semantic>>4)&7)<2)return FALSE;
    static const s8 dx[]={0,1,0,-1},dy[]={-1,0,1,0};
    for(unsigned i=0;i<4;i++)
        if(!MountainRead48(map,x+dx[i],y+dy[i],&near[i]))return FALSE;
    return AtlasWorld_Generation()>=49?AtlasMountainArt49_Crown(center,near,art):
                                       AtlasMountainArt48_Crown(center,near,art);
}

bool8 AtlasStream_MountainArt48(const u16 *map,s32 x,s32 y,u16 id,struct AtlasMountainArt48 *art)
{
    if(AtlasWorld_Generation()<48 || !sActive || !map || map!=sMap
       || (u32)x>=35 || (u32)y>=34 || !art || !AtlasTiles_IsCliff(id))return FALSE;
    struct AtlasMountainNeighbor48 center,near[4];
    if(!MountainRead48(map,x,y,&center) || (center.entry&1023)!=id
       || !AtlasMountainArt48_Wall(center))return FALSE;
    static const s8 dx[]={0,1,0,-1},dy[]={-1,0,1,0};
    for(unsigned i=0;i<4;i++)
        if(!MountainRead48(map,x+dx[i],y+dy[i],&near[i]))return FALSE;
    // A genuine connected face can be 1–4 physically solid cells wide
    // down the screen. Trace only the same owned adjacent cliff, and
    // insist on a real lower end before selecting its native front.
    bool8 terminal=FALSE;
    struct AtlasMountainNeighbor48 prev=center,next=near[2];
    for(unsigned d=1;d<=4;d++)
    {
        if(AtlasMountainArt48_Lower(prev,next)){terminal=TRUE;break;}
        if(d==4 || !AtlasMountainArt48_Connected(prev,next))break;
        prev=next;
        if(!MountainRead48(map,x,y+d+1,&next))break;
    }
    if(!AtlasMountainArt48_Select(center,near,terminal,art))return FALSE;
    if(AtlasWorld_Generation()>=49 && (art->floorMaterial==2 || art->floorMaterial==3))
    {
        // The transparent cliff joins the exact lower side, not an
        // unrelated neighbor or a speculative terrain sample.
        unsigned d=AtlasMountainArt49_LowerDirection(art->native);
        if(d<4 && AtlasMountainArt48_CrownId(near[d].entry&1023))
        {
            struct AtlasMountainArt48 crown;
            if(MountainCrownRead(map,x+dx[d],y+dy[d],near[d].entry&1023,&crown))
                art->floorMaterial|=ATLAS_MOUNTAIN_CROWN_FLOOR49;
        }
    }
    return TRUE;
}

bool8 AtlasStream_MountainCrown48(const u16 *map,s32 x,s32 y,u16 id,struct AtlasMountainArt48 *art)
{
    if(AtlasWorld_Generation()<48 || !sActive || !map || map!=sMap
       || (u32)x>=35 || (u32)y>=34 || !art
       || !(AtlasWorld_Generation()>=49?AtlasMountainArt49_CrownId(id):AtlasMountainArt48_CrownId(id)))return FALSE;
    return MountainCrownRead(map,x,y,id,art);
}

/* Read only sampled stencil data, with identical results before and
 * after intermediate faces become READY. No extra terrain sampling.
 * FALSE means defer: an unapplied ring edge cannot establish continuity. */
static bool8 CaveFace39(s32 x,s32 y,bool8 *linked)
{
    s32 dx=AtlasCaveArt_ColumnOffset(x);
    *linked=FALSE;
    if (dx==3) return TRUE;
    unsigned w=(dx<0?-dx:dx)+1;
    s32 step=dx<0?-1:1;
    for (unsigned dy=0;dy<=1;dy++)
    {
        if (!dx && !dy) continue;
        s32 mx=x+dx,my=y+dy,at=Index(mx,my);
        if (at<0 || !(sEntries[at]&SAMPLED)) return FALSE;
        if (!AtlasCaveArt_Proposal(sEntries[at])) continue;
        u16 cells[9];
        for (unsigned i=0;i<9;i++)
        {
            s32 n=Index(mx+(s32)(i%3)-1,my+(s32)(i/3)-1);
            if (n<0 || !(sEntries[n]&SAMPLED)) return FALSE;
            cells[i]=sSemantics[n];
        }
        if (!AtlasCaveArt_Mouth(sEntries[at],cells)) continue;
        if(AtlasWorld_Generation()>=45)
        {
            bool8 qualified;
            if(!CaveFrame45(mx,my,&qualified))return FALSE;
            if(!qualified)continue;
        }
        unsigned end=w*(dy+1)-1,solid=1|(1u<<end);
        for (unsigned p=1;p<end;p++)
        {
            s32 px=x+(s32)(p%w)*step,py=y+(s32)(p/w),v=Index(px,py);
            if (v<0 || !(sEntries[v]&SAMPLED)) return FALSE;
            u16 floor=sEntries[v]&0x3FFF;
            if (sEntries[v]&READY)
            {
                /* The original unpromoted contour still owns side-face
                 * material, just as in the raw direct renderer. The new
                 * crown itself owns its rock independently. */
                if(AtlasWorld_Generation()>=45 && floor==AtlasCaveArt_CrownEntry45())
                {
                    bool8 cap;
                    if(!CaveCrown45(px,py,&cap))return FALSE;
                    if(cap)continue;
                }
                if (AtlasCaveArt_Face(floor,sSemantics[v])) solid|=1u<<p;
                continue;
            }
            for (unsigned i=0;i<9;i++)
            {
                s32 n=Index(px+(s32)(i%3)-1,py+(s32)(i/3)-1);
                if (n<0 || !(sEntries[n]&SAMPLED)) return FALSE;
                cells[i]=sSemantics[n];
            }
            if (AtlasCaveArt_RawFace(floor,cells)) solid|=1u<<p;
        }
        if (AtlasCaveArt_LinkedFace(w,dy+1,solid))
        {
            *linked=TRUE;
            return TRUE;
        }
    }
    return TRUE;
}

static void Render(s32 x, s32 y)
{
    s32 index = Index(x,y), dx,dy,i,col,row,c,r;
    u16 cells[9], entry, center;
    if (index < 0 || !(sEntries[index] & SAMPLED) || (sEntries[index] & READY)) return;
    if(x<=sX || x>=sX+SIDE-1 || y<=sY || y>=sY+SIDE-1)return;
    entry=sEntries[index]&0x3FFF;
    center=sSemantics[index];
    if (AtlasVegetation_IsMarsh(entry))
    {
        // The ring margin above guarantees both indices are in bounds.
        s32 north = Index(x, y-1), south = Index(x, y+1);
        if (!(sEntries[north] & SAMPLED) || !(sEntries[south] & SAMPLED)) return;
        entry = AtlasVegetation_Marsh(entry, sEntries[north], sEntries[south]);
        goto ready;
    }
    if (AtlasVegetation_IsTree(entry))
    {
        u16 floors[9],semantics[9],part=AtlasVegetation_Part(entry);
        s32 ax=x-part%3,ay=y-part/3;
        /* Visit the same nine cells in row-major order without Thumb's
         * software division/remainder calls for each small stencil index. */
        for (dy=0,i=0;dy<3;dy++)
            for (dx=0;dx<3;dx++,i++)
            {
                s32 at=Index(ax+dx,ay+dy);
                if (at<0 || !(sEntries[at]&SAMPLED)) return;
                floors[i]=sEntries[at]&0x3FFF;semantics[i]=sSemantics[at];
            }
        bool8 valid=AtlasVegetation_Valid(floors,semantics);
        bool8 coastal=AtlasVegetation_CoastalFootprint53(semantics);
        if((valid && coastal) || (!valid && AtlasVegetation_HillFootprint(floors,semantics)))
        {
            u16 halo[25];
            for(s32 hy=-1;hy<=3;hy++)for(s32 hx=-1;hx<=3;hx++)
            {
                s32 at=Index(ax+hx,ay+hy);
                if(at<0 || !(sEntries[at]&SAMPLED))return;
                halo[(hy+1)*5+hx+1]=sSemantics[at];
            }
            valid=coastal?AtlasVegetation_CoastalHalo53(halo):AtlasVegetation_HillHalo(halo);
        }
        if(valid || (!coastal && !AtlasVegetation_HighlandHaloRequired49(center)))
        {
            entry=AtlasVegetation_Result(entry,valid);
            goto ready;
        }
        // A rejected coastal or raised crown is a ground-floor proposal.
        // Resolve the real material border, cliff and cave stencil below;
        // never publish an open grassy face or lose its cave owner bit.
        entry=AtlasVegetation_RejectRaised49(entry);
    }
    if (AtlasVegetation_IsBoulder(entry))
    {
        u16 halo[25];
        for(s32 hy=-2;hy<=2;hy++)for(s32 hx=-2;hx<=2;hx++)
        {
            s32 at=Index(x+hx,y+hy);
            if(at<0 || !(sEntries[at]&SAMPLED))return;
            halo[(hy+2)*5+hx+2]=sSemantics[at];
        }
        if(AtlasVegetation_BoulderHalo(entry,halo))
            entry|=PACK_COLLISION(1);
        else
        {
            for(unsigned i=0;i<9;i++)cells[i]=halo[(1+i/3)*5+1+i%3];
            entry=AtlasTiles_Render(AtlasVegetation_BoulderBase(entry),cells);
        }
        goto ready;
    }
    /* Material borders also read the prepared stencil. This adds no sampling;
     * ordinary flat grass still takes the neighbor-free fast path. */
    if((center&3) || ((center&0x80)?(entry&3):(center&0x70)) || AtlasTiles_GroundEdge(entry,center))
    {
        col=sPX+x-sX;if(col>=SIDE)col-=SIDE;
        row=sPY+y-sY;if(row>=SIDE)row-=SIDE;
        for (dy=-1;dy<=1;dy++)
        {
            r=row+dy;if(r<0)r+=SIDE;else if(r>=SIDE)r-=SIDE;
            for(dx=-1;dx<=1;dx++)
            {
                c=col+dx;if(c<0)c+=SIDE;else if(c>=SIDE)c-=SIDE;
                i=r*SIDE+c;
                if(!(sEntries[i]&SAMPLED))return;
                cells[(dy+1)*3+dx+1]=sSemantics[i];
            }
        }
        u16 raw=entry;
        entry=AtlasTiles_Render(entry,cells);
        if(AtlasWorld_Generation()>=45 && (entry&1023)==ATLAS_CAVE_MOUTH)
        {
            bool8 qualified;
            if(!CaveFrame45(x,y,&qualified))return;
            if(!qualified)entry=AtlasTiles_Render(raw&~PACK_COLLISION(2),cells);
            else
            {
                /* Resolve the optional upper crown before publishing its
                 * threshold. Otherwise camera prefetch could permanently
                 * retain the single-row aperture as the roof arrives. */
                bool8 crown;
                if(!CaveCrown45(x,y-1,&crown))return;
            }
        }
        if(AtlasWorld_Generation()>=45 && AtlasCaveArt_CapCandidate(entry,center))
        {
            s32 south=Index(x,y+1);
            if(south<0 || !(sEntries[south]&SAMPLED))return;
            if(AtlasCaveArt_Proposal(sEntries[south]))
            {
                bool8 cap;
                if(!CaveCrown45(x,y,&cap))return;
                if(cap)entry=AtlasCaveArt_CrownEntry45();
            }
        }
        if (AtlasWorld_Generation() == 38 && AtlasCaveArt_CapCandidate(entry,center))
        {
            s32 south=Index(x,y+1);
            if (south<0 || !(sEntries[south]&SAMPLED)) return;
            if (AtlasCaveArt_Proposal(sEntries[south]))
            {
                u16 mouthCells[9];
                for (unsigned z=0;z<6;z++) mouthCells[z]=cells[z+3];
                for (unsigned z=6;z<9;z++)
                {
                    s32 n=Index(x+(s32)z-7,y+2);
                    if (n<0 || !(sEntries[n]&SAMPLED)) return;
                    mouthCells[z]=sSemantics[n];
                }
                if (AtlasCaveArt_Mouth(sEntries[south],mouthCells))
                {
                    u16 halo[25];
                    for (unsigned z=0;z<25;z++)
                    {
                        s32 n=Index(x+(s32)(z%5)-2,y+(s32)(z/5)-2);
                        if (n<0 || !(sEntries[n]&SAMPLED)) return;
                        halo[z]=sSemantics[n];
                    }
                    if (AtlasCaveArt_Cap(x,y,halo))
                        entry=PACK_METATILE(ATLAS_SOLID_ROCK_BOULDER)|PACK_COLLISION(1)|PACK_ELEVATION(3);
                }
            }
        }
        if (AtlasWorld_Generation() >= 39 && AtlasCaveArt_Shoulder(entry,center))
        {
            bool8 linked;
            if (!CaveFace39(x,y,&linked)) return;
            if (linked) entry=AtlasCaveArt_RockShoulder(entry);
        }
        else if (AtlasWorld_Generation() == 38 && AtlasCaveArt_Shoulder(entry,center))
        {
            static const u8 candidates[]={3,5,6,7,8};
            for (unsigned j=0;j<sizeof(candidates);j++)
            {
                unsigned k=candidates[j];
                s32 nx=x+(s32)(k%3)-1,ny=y+(s32)(k/3)-1;
                s32 at=Index(nx,ny);
                if (at<0 || !(sEntries[at]&SAMPLED)) return;
                if (!AtlasCaveArt_Proposal(sEntries[at])) continue;
                u16 mouthCells[9];
                for (unsigned z=0;z<9;z++)
                {
                    s32 n=Index(nx+(s32)(z%3)-1,ny+(s32)(z/3)-1);
                    if (n<0 || !(sEntries[n]&SAMPLED)) return;
                    mouthCells[z]=sSemantics[n];
                }
                if (AtlasCaveArt_Mouth(sEntries[at],mouthCells))
                {
                    entry=AtlasCaveArt_RockShoulder(entry);
                    break;
                }
            }
        }
    }
ready:
    sEntries[index]=entry|SAMPLED|READY;
    if(sMap && x>=sMapX && x<sMapX+35 && y>=sMapY && y<sMapY+34)
        sMap[(y-sMapY)*35+x-sMapX]=entry;
}
void AtlasStream_Reset(void)
{
    memset(sEntries, 0, sizeof(sEntries));
    sHydraulicCount=0;
    sActive = FALSE; sMap = NULL; sPX = sPY = 0; sEdge = 4; sAt = 0;
    gAtlasCacheHits = gAtlasCacheMisses = gAtlasStreamWaits = 0;
}
static void Cold(s32 x,s32 y)
{
    s32 dx,dy,index=0;
    u16 floor;
    memset(sEntries, 0, sizeof(sEntries)); sHydraulicCount=0; sPX = sPY = 0;
    sCenterX = x; sCenterY = y; sX = x-HALF; sY = y-HALF;
    for (dy=0;dy<SIDE;dy++) for(dx=0;dx<SIDE;dx++,index++)
    {
        SampleSlot(index,sX+dx,sY+dy,&floor);
        sEntries[index] = floor | SAMPLED;
    }
    sMap = NULL;
    for(dy=1;dy<SIDE-1;dy++)for(dx=1;dx<SIDE-1;dx++)Render(sX+dx,sY+dy);
    sLeft=sX;sRight=sX+SIDE;sTop=sY;sBottom=sY+SIDE;
    sEdge=4;sAt=0;sActive=TRUE;
}
bool8 AtlasStream_Load(u16 *map, s32 x, s32 y)
{
    s32 dx,dy,bx,row,col,left,right,worldY;
    u16 *source,*end;
    u16 value;
    if (!map || y < -ATLAS_WORLD_HALF_HEIGHT/20 || y >= ATLAS_WORLD_HALF_HEIGHT/20) return FALSE;
    x %= ATLAS_WORLD_WIDTH/20; if(x<0)x+=ATLAS_WORLD_WIDTH/20;
    bx = sActive ? Unwrap(x*20) : x*20;
    if (!sActive || bx+10-sCenterX > 40 || bx+10-sCenterX < -40 || y*20+10-sCenterY > 40 || y*20+10-sCenterY < -40)
    { Cold(bx+10,y*20+10); gAtlasCacheMisses++; }
    else gAtlasCacheHits++;
    sMap = map; sMapX = bx-7; sMapY = y*20-7;
    left=sMapX<sX?sX-sMapX:0;
    right=sX+SIDE-sMapX;if(right>35)right=35;
    for(dy=0;dy<34;dy++)
    {
        worldY=sMapY+dy-sY;
        if(worldY<0 || worldY>=SIDE || left>=right)
        {for(dx=0;dx<35;dx++)map[dy*35+dx]=0x3401;continue;}
        row=sPY+worldY;if(row>=SIDE)row-=SIDE;
        col=sPX+sMapX+left-sX;if(col>=SIDE)col-=SIDE;
        source=sEntries+row*SIDE+col;end=sEntries+(row+1)*SIDE;
        for(dx=0;dx<left;dx++)map[dy*35+dx]=0x3401;
        for(;dx<right;dx++)
        {
            value=*source++;if(source==end)source-=SIDE;
            map[dy*35+dx]=(value&READY)?value&0x3FFF:0x3401;
        }
        for(;dx<35;dx++)map[dy*35+dx]=0x3401;
    }
    return TRUE;
}
static void Shift(s32 x,s32 y)
{
    s32 i, col, row;
    while(sX < x-HALF)
    {
        for(i=0;i<SIDE;i++)InvalidateSlot(i*SIDE+sPX);
        if(++sPX==SIDE)sPX=0;
        sX++;
    }
    while(sX > x-HALF)
    {
        if(!sPX)sPX=SIDE;
        sPX--; sX--;
        for(i=0;i<SIDE;i++)InvalidateSlot(i*SIDE+sPX);
    }
    while(sY < y-HALF)
    {
        row=sPY*SIDE;for(i=0;i<SIDE;i++)InvalidateSlot(row+i);
        if(++sPY==SIDE)sPY=0;
        sY++;
    }
    while(sY > y-HALF)
    {
        if(!sPY)sPY=SIDE;
        sPY--;sY--;
        row=sPY*SIDE;for(col=0;col<SIDE;col++)InvalidateSlot(row+col);
    }
    sCenterX=x;sCenterY=y;sEdge=4;sAt=0;
    if(sLeft<sX)sLeft=sX;
    if(sRight>sX+SIDE)sRight=sX+SIDE;
    if(sTop<sY)sTop=sY;
    if(sBottom>sY+SIDE)sBottom=sY+SIDE;
}
static bool8 Job(s32 *x,s32 *y)
{
    s32 distance=0x7FFFFFFF;
    if(sEdge==4)
    {
        if(sLeft>sX){distance=sCenterX-sLeft;sEdge=0;}
        if(sRight<sX+SIDE && sRight-sCenterX<distance){distance=sRight-sCenterX;sEdge=1;}
        if(sTop>sY && sCenterY-sTop<distance){distance=sCenterY-sTop;sEdge=2;}
        if(sBottom<sY+SIDE && sBottom-sCenterY<distance)sEdge=3;
        sAt=0;
    }
    if(sEdge==4)return FALSE;
    if(sEdge<2){*x=sEdge?sRight:sLeft-1;*y=sTop+sAt;}
    else{*x=sLeft+sAt;*y=sEdge==2?sTop-1:sBottom;}
    return TRUE;
}
static void Advance(void)
{
    if(++sAt < (sEdge<2?sBottom-sTop:sRight-sLeft))return;
    if(sEdge==0)sLeft--;
    if(sEdge==1)sRight++;
    if(sEdge==2)sTop--;
    if(sEdge==3)sBottom++;
    sEdge=4;sAt=0;
}
void AtlasStream_Tick(s32 x,s32 y,s32 localX,s32 localY)
{
    s32 wx,wy,index,dx,dy;
    s64 rawX,rawY;
    u16 floor;
    u8 work=8;
    if(!sActive)return;

    /* Saved chunk coordinates can be malformed after a failed restore.
     * Load rejects out-of-range latitude; Tick must not bypass that gate. */
    if(y < -ATLAS_WORLD_HALF_HEIGHT/ATLAS_CHUNK_SIZE ||
       y >= ATLAS_WORLD_HALF_HEIGHT/ATLAS_CHUNK_SIZE)return;
    x %= ATLAS_WORLD_WIDTH/ATLAS_CHUNK_SIZE;
    if(x < 0)x += ATLAS_WORLD_WIDTH/ATLAS_CHUNK_SIZE;

    /* Widen before composing saved chunk and local position. A corrupted
     * local position must not overflow Unwrap or drive a huge Shift loop. */
    rawX=(s64)x*ATLAS_CHUNK_SIZE+localX;
    rawY=(s64)y*ATLAS_CHUNK_SIZE+localY;
    if(rawX < -ATLAS_CHUNK_SIZE ||
       rawX > ATLAS_WORLD_WIDTH+ATLAS_CHUNK_SIZE ||
       rawY < -ATLAS_WORLD_HALF_HEIGHT-ATLAS_CHUNK_SIZE ||
       rawY > ATLAS_WORLD_HALF_HEIGHT+ATLAS_CHUNK_SIZE)return;
    wx=Unwrap((s32)rawX);wy=(s32)rawY;

    /* A valid warm camera rebase is at most 40 tiles from its center.
     * Large jumps must go through Load's bounded cold path, not Shift's
     * per-tile while loops (which can otherwise run millions of times). */
    if(wx-sCenterX > 40 || wx-sCenterX < -40 ||
       wy-sCenterY > 40 || wy-sCenterY < -40)return;
    if(wx!=sCenterX || wy!=sCenterY)Shift(wx,wy);
    CanonicalizeX();
    while(work && Job(&wx,&wy))
    {
        index=Index(wx,wy);
        if(!(sEntries[index]&SAMPLED))
        {
            work--;
            if(!AtlasWater_Prewarm(wx,wy))continue;
            SampleSlot(index,wx,wy,&floor);
            sEntries[index]=floor|SAMPLED;
            s32 reach=AtlasWorld_Generation()>=27?3:2;
            for(dy=-reach;dy<=reach;dy++)for(dx=-reach;dx<=reach;dx++)Render(wx+dx,wy+dy);
            /* A gen45 shoulder two columns from a verified mouth can
             * depend on a sample two further columns across that mouth.
             * Only when the deterministic mouth column is exactly two
             * away is this fourth lateral column needed at all. Its
             * six possible rows are the original 0..1 shoulder/mouth
             * offset and the new ±2 qualification halo. Preserve the
             * ordinary 7x7 render fan everywhere else. */
            if(AtlasWorld_Generation()>=45)
            {
                s32 offset=AtlasCaveArt_ColumnOffset(wx);
                if(offset==-2 || offset==2)
                    for(dy=-3;dy<=2;dy++)Render(wx+2*offset,wy+dy);
            }
        }
        Advance();
    }
}
bool8 AtlasStream_CanStep(u8 direction)
{
    s32 i,x=sCenterX,y=sCenterY;
    if(!sActive || !direction)return TRUE;
    /* Camera apron may be READY outside the physical latitude domain.
     * It must never authorize an outward player step at either pole. */
    if((direction==1 && y>=ATLAS_WORLD_HALF_HEIGHT-1) ||
       (direction==2 && y<=-ATLAS_WORLD_HALF_HEIGHT))return FALSE;
    if(direction==1)y++;
    if(direction==2)y--;
    if(direction==3)x--;
    if(direction==4)x++;
    if(direction==1 || direction==2)
    {
        y+=direction==1?8:-8;
        for(i=-10;i<=10;i++)if(!IsReady(x+i,y)){gAtlasStreamWaits++;return FALSE;}
    }
    else
    {
        x+=direction==4?10:-10;
        for(i=-8;i<=8;i++)if(!IsReady(x,y+i)){gAtlasStreamWaits++;return FALSE;}
    }
    return TRUE;
}
