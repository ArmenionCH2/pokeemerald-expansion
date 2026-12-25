#include "global.h"
#include "atlas_world.h"
#include "atlas_hydraulic_banks.h"
#include "atlas_plan.h"
#include "atlas_volcano.h"
#include "atlas_mesa.h"
#include "atlas_karst.h"
#include "atlas_landscape.h"

/* Continuous periodic fields, not one independent mound per owner cell.
 * Macro elevation bounds the relief; existing rivers carve its cross-section.
 * Tiers are ordinal visual terraces, not metres or native GBA Z codes. */
static s32 Abs(s32 n){return n<0?-n:n;}
static s32 ReliefScore(s32 x,s32 y,u8 elevation)
{
    s32 local=AtlasTerrain_ReliefNoise(x,y,FALSE),broad=AtlasTerrain_ReliefNoise(x,y,TRUE);
    s32 height=(128-Abs(local-128))*3/2+(broad-128)/4;
    /* Continuous amplitude envelope over the existing physical height field.
     * High uplands retain full strength; plains taper to no raised surface. */
    if(elevation<205)height=height*(elevation-155)/50;
    return height;
}
/* Generation 35: one shared local mountain field for visible terraces,
 * their traversable grades, and GEO probes. One sample per existing noise
 * channel keeps the streaming caches useful: the 20-tile field bends the
 * 128-tile ridge and contributes smaller rounded spurs; the 1024-tile
 * field supplies the slow envelope and saddle corridor. No per-region
 * random seed, world-sized map or new cache. */
struct MountainField35
{
    s32 raw;
    s32 crestDistance;
    s32 saddleDistance;
};

static struct MountainField35 MountainField35(s32 x,s32 y)
{
    x%=ATLAS_WORLD_WIDTH;
    if(x<0)x+=ATLAS_WORLD_WIDTH;
    if(y< -ATLAS_WORLD_HALF_HEIGHT)y= -ATLAS_WORLD_HALF_HEIGHT;
    if(y>=ATLAS_WORLD_HALF_HEIGHT)y=ATLAS_WORLD_HALF_HEIGHT-1;
    s32 broad=AtlasTerrain_ReliefNoise(x,y,TRUE);
    // Double the short field's sampling density and shear it across the
    // larger ridge rather than aligning every small hill to a map row.
    // X is canonical, Noise wraps the transformed longitude, so the
    // field repeats at the date line without a separate seam.
    s32 scree=AtlasTerrain_ScreeNoise(2*x+y/2,2*y);
    /* Small domain warp winds the long ridge along a genuinely continuous
     * local field. Slow cross-axis drift avoids imposing another independent
     * grid on a drainage basin. Existing noise readers wrap longitude. */
    s32 local=AtlasTerrain_ReliefNoise(x+(scree-128)/10,y+(broad-128)/10,FALSE);
    s32 crestDistance=Abs(local-128),saddleDistance=Abs(broad-128);
    /* Long ridge support and short, smooth hills form larger connected
     * masses with alternating steep sides and wider shoulders. The short
     * field contributes real local elevation (not a texture or collision
     * stamp). Its gradient makes nearby successive tier contours possible. */
    s32 ridge=128-crestDistance;
    return (struct MountainField35){ridge/2+3*scree/4+(broad-128)/8-24,crestDistance,saddleDistance};
}

static s32 MountainHeight35(struct MountainField35 f,u8 elevation)
{
    s32 h=f.raw;
    if(h<0 || elevation<=165)return 0;
    /* A single amplitude envelope controls both the contour thresholds
     * and the continuous local surface. A low saddle reduces the actual
     * height rather than merely chopping off a mismatching terrace tier. */
    if(elevation<205)
    {
        h=h*(elevation-155)/50;
        // At the actual mountain foot, rise from the surrounding height
        // without an abrupt jump; above it retain ample lower shoulders.
        s32 foot=(elevation-165)*6;
        if(h>foot)h=foot;
    }
    // A multiplicative saddle envelope retains the winding local ridge
    // shape. A hard minimum creates straight constant-height bands.
    // The broad byte can advance by two on adjacent native samples;
    // use a shallow envelope so its quantization never chops two tiers
    // off the same physical step. The wide deliberate pass still opens
    // any contour inside the low saddle.
    if(f.saddleDistance<12)h=h*(18+f.saddleDistance)/30;
    return h;
}

/* Gen48 ordinary highlands use the slow connected ridge field rather than
 * the former high-amplitude 20-tile scree component. The broad field
 * bends the crest, varies the shoulders, and lowers a wide saddle; scree
 * remains a material detail in tiles.c, not an elevation oscillator.
 * Derive each nested tier and native walking height from this one field. */
static struct MountainField35 MountainField48(s32 x,s32 y)
{
    x%=ATLAS_WORLD_WIDTH;if(x<0)x+=ATLAS_WORLD_WIDTH;
    if(y< -ATLAS_WORLD_HALF_HEIGHT)y= -ATLAS_WORLD_HALF_HEIGHT;
    if(y>=ATLAS_WORLD_HALF_HEIGHT)y=ATLAS_WORLD_HALF_HEIGHT-1;
    s32 broad=AtlasTerrain_ReliefNoise(x,y,TRUE);
    // Twice the 128-tile smooth carrier gives camera-scale shoulders,
    // still several times the former scree-driven contour wavelength.
    // World longitude wrapping keeps the transformed ridge periodic.
    s32 local=AtlasTerrain_ReliefNoise(2*x+(broad-128)/8,2*y+(broad-128)/12,FALSE);
    s32 crest=Abs(local-128),saddle=Abs(broad-128);
    s32 ridge=128-crest;
    return (struct MountainField35){ridge*7/4+(broad-128)/8-16,crest,saddle};
}

static s32 MountainHeight48(struct MountainField35 f)
{
    s32 h=f.raw;
    if(h<0)return 0;
    // Feather the low saddle without introducing a second steep contour.
    if(f.saddleDistance<16)h=h*(40+f.saddleDistance)/56;
    return h;
}

static s32 MountainRise48(struct MountainField35 f,u8 elevation)
{
    enum { FADE=18 };
    s32 h=MountainHeight48(f);
    unsigned weight=elevation>179?elevation-179:0;
    return weight<FADE?h*(s32)weight/FADE:h;
}

/* Connected saddle routes. A shared control point at each parcel boundary
 * supplies the center of a three-tile-wide traversable channel. Blending
 * the offset between the two endpoints makes its turn gentle (at most one
 * tile per cardinal step), including at the short date-line parcel. The
 * winding lanes cross ridge contours; they do not change the height field
 * or place road art across low ground. Only eligible raised mountain
 * cells acquire a pass flag, with the actual grade judged by the engine. */
static unsigned TrailAnchor48(unsigned col,s32 row,u32 salt)
{
    u32 h=gAtlasWorldSeed^(u32)col*0x9e3779b1u^(u32)row*0x85ebca77u^salt;
    h=(h^(h>>16))*0x7feb352du;h^=h>>15;
    return 20+h%24;
}

static unsigned TrailBend48(unsigned a,unsigned b,unsigned offset,unsigned span)
{
    unsigned t=offset*256/span;
    unsigned smooth=(t*t*(768-2*t))>>16;
    return (a*(256-smooth)+b*smooth)>>8;
}

static bool8 MountainTrail48(s32 x,s32 y)
{
    enum { CELL=64 };
    x%=ATLAS_WORLD_WIDTH;if(x<0)x+=ATLAS_WORLD_WIDTH;
    unsigned col=x/CELL,lx=x%CELL;
    s32 row=AtlasTerrain_FloorDiv(y,CELL);
    unsigned ly=y-row*CELL;
    // Most cells cannot be within either lane. Avoid any anchor work on
    // those ordinary rock slopes and preserve the streaming budget.
    if(lx>=19 && lx<=44)
    {
        unsigned a=TrailAnchor48(col,row,0x54525648u),b=TrailAnchor48(col,row+1,0x54525648u);
        if(Abs((s32)lx-(s32)TrailBend48(a,b,ly,CELL))<=1)return TRUE;
    }
    if(ly>=19 && ly<=44)
    {
        unsigned span=ATLAS_WORLD_WIDTH-col*CELL;
        if(span>CELL)span=CELL;
        unsigned next=(col*CELL+span==ATLAS_WORLD_WIDTH)?0:col+1;
        unsigned a=TrailAnchor48(col,row,0x54524848u),b=TrailAnchor48(next,row,0x54524848u);
        if(Abs((s32)ly-(s32)TrailBend48(a,b,lx,span))<=1)return TRUE;
    }
    return FALSE;
}

static bool8 OrdinaryMountain35(const struct AtlasCell *c)
{
    return AtlasWorld_Generation()>=35 && c->waterform==ATLAS_DRY
        && c->elevation>165 && c->valley==255 && (c->landform==ATLAS_MOUNTAIN || c->landform==ATLAS_HILL);
}

// Each 64-tile square reserves a short potential crossing, far enough from
// its edges to keep both approaches in the same square. Only actual terrace
// boundaries use it. TRUE means east-west, FALSE means north-south.
bool8 AtlasMountain_PassAxis(s32 x, s32 y, s32 *cx, s32 *cy)
{
    s32 left = x & ~63, top = y & ~63;
    u32 h = gAtlasWorldSeed ^ (u32)left * 0x9e3779b1u ^ (u32)top * 0x85ebca6bu;
    h ^= h >> 16;
    h *= 0x7feb352du;
    h ^= h >> 15;
    *cx = left + 24 + (h & 15);
    // The last longitude square is only 56 tiles wide.
    if (*cx > ATLAS_WORLD_WIDTH - 21) *cx = ATLAS_WORLD_WIDTH - 21;
    *cy = top + 24 + ((h >> 4) & 15);
    return (h >> 8) & 1;
}

/* Independent foothill bedrock: a short exposed shelf with a connected
 * crest, unequal shoulders and weathered returns. It is sampled identically
 * on dry land and before a river is selected. No river/cache/GEO dependency. */
static void BedrockTerrace43(s32 x,s32 y,struct AtlasGroundProfile *out)
{
    enum { CELL=96, DROP=6 };
    if(AtlasWorld_Generation()<43 || !out->localRelief)return;
    x%=ATLAS_WORLD_WIDTH;if(x<0)x+=ATLAS_WORLD_WIDTH;
    s32 col=x/CELL,row=AtlasTerrain_FloorDiv(y,CELL),west=col*CELL,north=row*CELL;
    if(west+CELL>ATLAS_WORLD_WIDTH || north< -ATLAS_WORLD_HALF_HEIGHT || north+CELL>ATLAS_WORLD_HALF_HEIGHT)return;
    u32 h=gAtlasWorldSeed^0x4244524Bu^(u32)col*0x9e3779b1u^(u32)row*0x85ebca6bu;
    h^=h>>16;h*=0x7feb352du;h^=h>>15;h*=0x846ca68bu;h^=h>>16;
    if(h%3)return;
    s32 center=west+48+(int)((h>>8)&7)-3,lip=north+48+(int)((h>>11)&7)-3;
    unsigned core=18+((h>>14)&3),distance=Abs(x-center);
    bool8 east=x>=center;
    unsigned extent=31+((h>>(east?19:16))&7);
    if(distance>=extent)return;
    unsigned sideWeight=16;
    if(distance>core)
    {
        unsigned over=distance-core;sideWeight=16*(extent-distance)/(extent-core);
        s32 bend=(over+3)/4;lip+=((h>>(east?23:22))&1)?bend:-bend;
    }
    s32 along=y-lip,length=30+((h>>25)&7);
    if(along< -length || along>28)return;
    unsigned amplitude=2*(out->base-155);
    if(amplitude>2*(179u-out->base))amplitude=2*(179u-out->base);
    if(amplitude>DROP)amplitude=DROP;
    if(amplitude==DROP && distance<=core && along>=-28)
    {out->bedrockDrop=DROP;out->lipY=lip;}
    s32 rise=amplitude;
    if(along>0)rise=along*2>=rise?0:rise-along*2;
    else if(along< -18)rise=rise*(length+along)/(length-18);
    rise=rise*(int)sideWeight/16;
    if(!rise)return;
    out->height+=rise;
    unsigned total=out->height-out->base;
    unsigned tier=total>=22?3:total>=14?2:total>=6?1:0;
    bool8 pass=out->relief&0x80;
    if(!pass && tier)
    {
        s32 cx,cy;bool8 horizontal=AtlasMountain_PassAxis(x,y,&cx,&cy);
        pass=horizontal?Abs(x-cx)<=20&&Abs(y-cy)<=1:Abs(y-cy)<=20&&Abs(x-cx)<=1;
    }
    out->relief=(tier<<4)|(pass?0x80:0);
}
/* Generation 42 uses the existing continuous ridge/saddle field BEFORE
 * hydrology. Keep the macro height as a datum; add only bounded local
 * physical relief, rather than the legacy normalized visual surface
 * (165 + compressed base + score/4). Smoothly fade the lower foothills
 * into the old lowland terrain. A contour tier corresponds to actual
 * local uplift and cannot appear merely because a waterfall is present. */
void AtlasMountain_PreWaterProfile(s32 x,s32 y,u8 base,struct AtlasGroundProfile *out)
{
    *out=(struct AtlasGroundProfile){.height=base,.base=base};
    if(AtlasWorld_Generation()<42 || base<=155)return;
    struct MountainField35 f=MountainField35(x,y);
    out->highland=TRUE;
    out->potential=f.raw<0?0:f.raw>255?255:f.raw;
    /* Preserve established high mountain terrain outside the foothill
     * transition. The local physical envelope fades at both ends, and
     * its maximum is ten ordinal units, independent of any stream. */
    if(base>=179)return;
    unsigned envelope=base-155;
    if(envelope>179u-base)envelope=179-base;
    if(envelope>10)envelope=10;
    unsigned shape=out->potential>160?160:out->potential;
    unsigned rise=shape*envelope/160;
    if(f.saddleDistance<12)rise=rise*(18+f.saddleDistance)/30;
    unsigned tier=rise>=22?3:rise>=14?2:rise>=6?1:0;
    bool8 pass=(f.saddleDistance<=2 && tier) || (tier && f.crestDistance<=4);
    if(!pass && tier)
    {
        s32 cx,cy;
        x%=ATLAS_WORLD_WIDTH;if(x<0)x+=ATLAS_WORLD_WIDTH;
        bool8 horizontal=AtlasMountain_PassAxis(x,y,&cx,&cy);
        pass=horizontal ? Abs(x-cx)<=20 && Abs(y-cy)<=1
                        : Abs(y-cy)<=20 && Abs(x-cx)<=1;
    }
    out->height=base+rise;
    out->relief=(tier<<4)|(pass?0x80:0);
    out->localRelief=TRUE;
    BedrockTerrace43(x,y,out);
}

u8 AtlasMountain_Relief(s32 x,s32 y,const struct AtlasCell *c)
{
    return AtlasMountain_Profile(x,y,c,NULL);
}

u8 AtlasMountain_Profile(s32 x,s32 y,const struct AtlasCell *c,u8 *surface)
{
    return AtlasMountain_ProfileArt48(x,y,c,surface,NULL);
}

u8 AtlasMountain_ProfileArt48(s32 x,s32 y,const struct AtlasCell *c,u8 *surface,bool8 *ordinary)
{
    if (surface) *surface = 0; // No local override on protected landforms.
    if (ordinary) *ordinary = FALSE;
    s32 local,broad,height,d;
    u8 tier,cap;
    bool8 pass;
    struct AtlasVolcano volcano;
    if(c->waterform!=ATLAS_DRY)return 0;
    if(AtlasWorld_Generation()>=42)
    {
        if(c->landform==ATLAS_GORGE_WALL)return ATLAS_GORGE_WALL_RELIEF;
        if(c->landform==ATLAS_GORGE_BENCH)return 0;
        if(c->landform==ATLAS_GORGE_RAMP || (c->elevation>155
            && (c->landform==ATLAS_HILL || c->landform==ATLAS_MOUNTAIN)))
        {
            struct AtlasGroundProfile ground;
            bool8 ramp=c->landform==ATLAS_GORGE_RAMP;
            if(AtlasTerrain_PreWaterProfile(x,y,&ground) && (ground.localRelief || ramp))
            {
                /* River fitting may lower a physical terrace. Derive its
                 * remaining relief from the same pre-water datum; never add
                 * the ridge score a second time, and don't remove a raised
                 * bank solely because its soil is wet. */
                unsigned rise=c->elevation>ground.base?c->elevation-ground.base:0;
                unsigned tier=rise>=22?3:rise>=14?2:rise>=6?1:0;
                if(surface)*surface=c->elevation;
                return (tier<<4)|((ramp || (ground.relief&0x80)
                    || (!tier && c->valley==0))?0x80:0);
            }
            if(ramp)return 0x80;
        }
    }
    if(c->landform==ATLAS_HYDRAULIC_WALL)
        return AtlasWorld_Generation() >= 39 ? ATLAS_HYDRAULIC_ESCARPMENT_RELIEF : ATLAS_HYDRAULIC_WALL_RELIEF;
    if(c->landform==ATLAS_HYDRAULIC_SHOULDER)return 0;
    if(c->landform==ATLAS_BACKSWAMP || c->landform==ATLAS_LEVEE)return 0;
    if(c->landform==ATLAS_CANYON)
    {
        unsigned saddle=AtlasTerrain_ReliefNoise(x,y,TRUE);
        return 0x70|((c->valley==0 || (saddle>=126 && saddle<=130))?0x80:0);
    }
    if(c->landform==ATLAS_SINKHOLE){struct AtlasKarst karst;return AtlasKarst_Sample(x,y,&karst)?karst.relief:0;}
    if(c->landform==ATLAS_ROCK_COAST)return 0x60;
    if(c->landform==ATLAS_DUNE || c->landform==ATLAS_DUNE_CREST)return c->landform==ATLAS_DUNE_CREST?0x50:0x40;
    if(c->valley==255 && AtlasVolcano_Sample(x,y,&volcano))return volcano.relief;
    struct AtlasMesa mesa;
    if(c->valley==255 && AtlasMesa_Sample(x,y,&mesa))return mesa.relief;
    if(AtlasWorld_Generation()>=27 && c->landform==ATLAS_KNOLL)return 0x10;
    if(c->elevation<=155)return 0;
    if(c->valley==0)return 0x80;
    if (OrdinaryMountain35(c))
    {
        bool8 massif=AtlasWorld_Generation()>=48 && c->elevation>=179;
        struct MountainField35 f;
        if(massif)
        {
            /* The true macro and pre-water cell heights remain unchanged.
             * Start on the actual 179-unit foothill datum and fade in the
             * entire ridge rise, rather than inheriting the older abrupt
             * compressed surface near the 178/179 boundary. */
            f=MountainField48(x,y);
            height=MountainRise48(f,c->elevation);
            if(ordinary)*ordinary=TRUE;
        }
        else
        {
            f=MountainField35(x,y);
            height=MountainHeight35(f,c->elevation);
        }
        tier=height>=132?3:height>=88?2:height>=48?1:0;
        // Preserve a smoothly sloped, traversable saddle. Its pass bit
        // indicates the same deliberate opening used by existing GEO.
        pass=massif?(tier && (f.saddleDistance<=4 || f.crestDistance<=3))
            :((f.saddleDistance<=2 && f.raw>=48) || (tier && f.crestDistance<=4));
        if(!pass && tier && c->landform==ATLAS_MOUNTAIN)
        {
            s32 cx,cy;
            x%=ATLAS_WORLD_WIDTH;
            if(x<0)x+=ATLAS_WORLD_WIDTH;
            bool8 horizontal=AtlasMountain_PassAxis(x,y,&cx,&cy);
            unsigned span=massif?32:20;
            pass=horizontal ? Abs(x-cx)<=(s32)span && Abs(y-cy)<=1
                            : Abs(y-cy)<=(s32)span && Abs(x-cx)<=1;
        }
        if(!pass && tier && massif)pass=MountainTrail48(x,y);
        if(surface && c->elevation>165)
            *surface=massif?179+(c->elevation-179)/4+height/4
                :165+(c->elevation-165)/4+height/4;
        return (tier<<4)|(pass?0x80:0);
    }
    local=AtlasTerrain_ReliefNoise(x,y,FALSE);
    broad=AtlasTerrain_ReliefNoise(x,y,TRUE);
    height=(128-Abs(local-128))*3/2+(broad-128)/4;
    if(c->elevation<205)height=height*(c->elevation-155)/50;
    tier=height>=160?3:height>=112?2:height>=56?1:0;
    // Keep the continuous ridge score between the cliff thresholds.
    // A shorter wavelength breaks up the long benches. Fade into the
    // mountain foot and cap the grade at the broad saddle approaches.
    if (surface && AtlasWorld_Generation() >= 34 && c->valley == 255
        && c->elevation > 165 && (c->landform == ATLAS_MOUNTAIN || c->landform == ATLAS_HILL))
    {
        s32 rise = height;
        s32 limit = Abs(broad-128)*20;
        if (rise > limit) rise = limit;
        if (rise < 0) rise = 0;
        rise = (3*rise + (s32)AtlasTerrain_ScreeNoise(x,y) - 128)/12;
        if (rise < 0) rise = 0;
        if (c->elevation < 185) rise = rise*(c->elevation-165)/20;
        *surface = 165 + (c->elevation-165)/4 + rise;
    }
    if(!tier)return 0;
    /* Broad dry saddles and narrow crest approaches provide connectors.
     * A connector yields only cliff collision; water is always protected. */
    d=Abs(broad-128);
    cap=d<=2?0:d<=5?1:d<=8?2:3;
    if(tier>cap)tier=cap;
    if(c->valley<tier)tier=c->valley;
    pass=Abs(local-128)<=4 || d<=2;
    if (!pass && tier && c->landform == ATLAS_MOUNTAIN && c->valley == 255 && AtlasWorld_Generation() >= 29)
    {
        s32 cx, cy;
        if (x < 0) x += ATLAS_WORLD_WIDTH;
        if (x >= ATLAS_WORLD_WIDTH) x -= ATLAS_WORLD_WIDTH;
        bool8 horizontal = AtlasMountain_PassAxis(x, y, &cx, &cy);
        pass = horizontal ? Abs(x - cx) <= 20 && Abs(y - cy) <= 1
                          : Abs(y - cy) <= 20 && Abs(x - cx) <= 1;
    }
    return (tier<<4)|(pass?0x80:0);
}
bool8 AtlasMountain_Probe(s32 x,s32 y,u8 kind)
{
    if (AtlasWorld_Generation()>=35)
    {
        struct MountainField35 f=AtlasWorld_Generation()>=48 && (kind==1 || kind==3)
            ? MountainField48(x,y):MountainField35(x,y);
        if(kind==2)return (f.raw>=80 && f.raw<=210)
            || (AtlasWorld_Generation()>=48 && MountainField48(x,y).raw>=48);
        if(kind==3)return f.raw>=60 && f.saddleDistance>=3;
        if(kind)return f.raw>=132 && f.crestDistance>6 && f.saddleDistance>8;
        return f.saddleDistance<=2 && f.crestDistance<=28;
    }
    s32 local=AtlasTerrain_ReliefNoise(x,y,FALSE),broad=AtlasTerrain_ReliefNoise(x,y,TRUE);
    if(kind)
    {
        s32 height=(128-Abs(local-128))*3/2+(broad-128)/4;
        if(kind==2)return height>=96 && height<=176;
        return height>=166 && height<=176 && Abs(local-128)>6 && Abs(broad-128)>8;
    }
    return Abs(broad-128)<=2 && Abs(local-128)<=28;
}
void AtlasMountain_Center(s32 x,s32 y,s32 *cx,s32 *cy)
{
    *cx=x;*cy=y;
}

bool8 AtlasMountain_Foothill(s32 x,s32 y,const struct AtlasCell *c)
{
    s32 score;
    if(c->waterform || c->elevation<168
        || c->elevation>(AtlasWorld_Generation()>=48?194:189))return FALSE;
    if(AtlasWorld_Generation()>=48 && c->elevation>=179)
    {
        bool8 ordinary;
        AtlasMountain_ProfileArt48(x,y,c,NULL,&ordinary);
        if(ordinary)
        {
            score=MountainRise48(MountainField48(x,y),c->elevation);
            // As before, find the low first contour, not a summit with
            // merely the correct broad geographical elevation.
            return score>=48 && score<88;
        }
    }
    if(OrdinaryMountain35(c))
    {
        score=MountainHeight35(MountainField35(x,y),c->elevation);
        return score>=49 && score<=54;
    }
    score=ReliefScore(x,y,c->elevation);
    /* Inspection needs the first contour inside the camera, not a point
     * deep inside a raised tier. Leave room for a safe 3x3 landing as well. */
    return score>=58 && score<=61;
}
