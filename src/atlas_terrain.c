#include "global.h"
#include "atlas_world.h"
#include "atlas_foliage.h"
#include "atlas_slope.h"
#include "atlas_plan.h"
#include "atlas_vegetation.h"
#include "atlas_grove53.h"
#include "atlas_canopy54.h"
#include "atlas_biome_fringe54.h"
#include "atlas_volcano.h"
#include "atlas_dune.h"
#include "atlas_mesa.h"
#include "atlas_coast.h"
#include "atlas_coast_shape51.h"
#include "atlas_karst.h"
#include "atlas_landscape.h"
#include "atlas_mountain_cover49.h"
#include "atlas_beach_cover51.h"
#include "atlas_beach_vegetation52.h"
#include "constants/metatile_labels.h"

/* Geographic generation 1 for box 3, not the missing historical generator. */
struct NoiseCache {
    s32 x0, x1, y0, y1;
    s32 lastX, lastY;
    u32 rawX, rawY, remX, remY;
    u16 a, b, c, d;
    bool8 valid;
};
EWRAM_DATA static struct NoiseCache sNoise[14] = {{0}};
static EWRAM_DATA struct {
    s32 x0,x1,y0,y1,cx,cy;
    u16 node,radius;
    u8 peak;
    bool8 valid,active;
} sVolcanoCache={0},sMesaCache={0},sKarstCache={0};
static EWRAM_DATA struct {s32 x,y;struct AtlasMesa value;bool8 valid;} sMesaLast={0};
static EWRAM_DATA struct {s32 x,y;struct AtlasKarst value;bool8 valid,active;} sKarstLast={0};

/* Gen52 beach clearance memoizes only the exact raw datum, never the final
 * land/water geometry or a prepared river state. Every value has a verified
 * half-open coordinate rectangle; misses use the old conservative probe.
 * The two shear arrays pack signed coordinate keys and shifts in one word.
 * No per-cell distance field, save state, or streamer ownership change. */
enum { BEACH_RAW52_COUNT=8, BEACH_XWAVE52_COUNT=64, BEACH_YWAVE52_COUNT=16 };
struct BeachRaw52 {s32 x0,x1,y0,y1; bool8 dry, seaContext;};
static EWRAM_DATA struct BeachRaw52 sBeachRaw52[BEACH_RAW52_COUNT]={0};
static EWRAM_DATA u32 sBeachXWave52[BEACH_XWAVE52_COUNT]={0};
static EWRAM_DATA u32 sBeachYWave52[BEACH_YWAVE52_COUNT]={0};
static EWRAM_DATA u32 sBeachRevision52=0,sBeachSeed52=0;
static EWRAM_DATA u16 sBeachGeneration52=0;
static EWRAM_DATA u8 sBeachRawCount52=0,sBeachReplace52=0,sBeachLast52=0;
static void BeachReset52(void)
{
    sBeachRawCount52=sBeachReplace52=sBeachLast52=0;
    memset(sBeachXWave52,0xff,sizeof(sBeachXWave52));
    memset(sBeachYWave52,0xff,sizeof(sBeachYWave52));
    sBeachRevision52=gAtlasPlanSampleRevision;
    sBeachSeed52=gAtlasWorldSeed;
    sBeachGeneration52=AtlasWorld_Generation();
}

void AtlasTerrain_SetSeed(u32 seed)
{
    gAtlasWorldSeed = seed;
    memset(sNoise, 0, sizeof(sNoise));
    sVolcanoCache.valid=sMesaCache.valid=sMesaLast.valid=sKarstCache.valid=sKarstLast.valid=FALSE;
    AtlasTiles_Reset();
    AtlasPlan_ResetSample();
    BeachReset52();
}
static const s32 sScales[14] = {2000000, 350000, 160000, 14000, 600000, 1200, 96, 128, 1024, 256, 80000, 20000, 32, 20};
s32 AtlasTerrain_FloorDiv(s32 n, s32 d)
{
    s32 q = n / d;
    return n % d < 0 ? q - 1 : q;
}
static s32 Wrap(s32 n)
{
    n %= ATLAS_WORLD_WIDTH;
    return n < 0 ? n + ATLAS_WORLD_WIDTH : n;
}
static u32 Hash(s32 x, s32 y, u32 salt)
{
    u32 h = gAtlasWorldSeed ^ salt ^ (u32)x * 0x9E3779B1u ^ (u32)y * 0x85EBCA77u;
    h ^= h >> 16; h *= 0x7FEB352Du;
    h ^= h >> 15; h *= 0x846CA68Bu;
    return h ^ (h >> 16);
}
/* Sites are rare dry lower uplands, separated by the macro grid. A cone's
 * kilometre-scale footprint is tiny relative to its ~420 km owner spacing.
 * Site selection reads final notes only: it cannot recurse into water/terrain. */
bool8 AtlasVolcano_Site(u16 node,struct AtlasVolcano *out)
{
    if(!out || !gAtlasPlanReady || AtlasWorld_Generation()<13 || node>=ATLAS_PLAN_COUNT)return FALSE;
    const struct AtlasPlanNode *n=&gAtlasPlan[node];
    u32 h=Hash(node,0,0x564F4C43u);
    if(n->height<140 || n->height>155 || n->water>n->height || n->runoff>=600 || h%29)return FALSE;
    out->x=(u32)(node%ATLAS_PLAN_WIDTH)*ATLAS_WORLD_WIDTH/ATLAS_PLAN_WIDTH;
    out->y=(node/ATLAS_PLAN_WIDTH)*(2*ATLAS_WORLD_HALF_HEIGHT/(ATLAS_PLAN_HEIGHT-1))-ATLAS_WORLD_HALF_HEIGHT;
    out->radius=2048+((h>>8)&3)*1024;out->distance=0;
    out->uplift=48+((h>>12)&15);out->relief=0;
    return TRUE;
}
bool8 AtlasVolcano_Region(s32 x,s32 y,struct AtlasVolcano *out)
{
    struct AtlasVolcano site={0};
    s32 dx,dy,r,small,rim;
    if(!out || !gAtlasPlanReady || AtlasWorld_Generation()<13 || y< -ATLAS_WORLD_HALF_HEIGHT || y>=ATLAS_WORLD_HALF_HEIGHT)return FALSE;
    x=Wrap(x);
    if(!sVolcanoCache.valid || x<sVolcanoCache.x0 || x>=sVolcanoCache.x1 || y<sVolcanoCache.y0 || y>=sVolcanoCache.y1)
    {
        u32 col=((u32)x*ATLAS_PLAN_WIDTH+ATLAS_WORLD_WIDTH/2)/ATLAS_WORLD_WIDTH;
        u32 row=((u32)(y+ATLAS_WORLD_HALF_HEIGHT)*(ATLAS_PLAN_HEIGHT-1)+ATLAS_WORLD_HALF_HEIGHT)/(2*ATLAS_WORLD_HALF_HEIGHT);
        sVolcanoCache.node=row*ATLAS_PLAN_WIDTH+col%ATLAS_PLAN_WIDTH;
        sVolcanoCache.cx=col*ATLAS_WORLD_WIDTH/ATLAS_PLAN_WIDTH;
        sVolcanoCache.cy=row*(2*ATLAS_WORLD_HALF_HEIGHT/(ATLAS_PLAN_HEIGHT-1))-ATLAS_WORLD_HALF_HEIGHT;
        sVolcanoCache.x0=sVolcanoCache.cx-ATLAS_WORLD_WIDTH/ATLAS_PLAN_WIDTH/2;
        sVolcanoCache.x1=sVolcanoCache.cx+ATLAS_WORLD_WIDTH/ATLAS_PLAN_WIDTH/2;
        sVolcanoCache.y0=sVolcanoCache.cy-ATLAS_WORLD_HALF_HEIGHT/(ATLAS_PLAN_HEIGHT-1);
        sVolcanoCache.y1=sVolcanoCache.cy+ATLAS_WORLD_HALF_HEIGHT/(ATLAS_PLAN_HEIGHT-1);
        sVolcanoCache.active=AtlasVolcano_Site(sVolcanoCache.node,&site);
        if(sVolcanoCache.active){sVolcanoCache.radius=site.radius;sVolcanoCache.peak=site.uplift;}
        sVolcanoCache.valid=TRUE;
    }
    if(!sVolcanoCache.active)return FALSE;
    site.x=Wrap(sVolcanoCache.cx);site.y=sVolcanoCache.cy;
    site.radius=sVolcanoCache.radius;site.uplift=sVolcanoCache.peak;
    dx=x-sVolcanoCache.cx;dy=y-site.y;
    if(dx<0)dx=-dx;
    if(dy<0)dy=-dy;
    r=dx>dy?dx:dy;small=dx>dy?dy:dx;
    r+=small/2; /* bounded octagonal distance, no square root on the GBA */
    if(r>=site.radius)
    {
        site.distance=r>65535?65535:r;site.uplift=site.relief=0;
        *out=site;return TRUE;
    }
    rim=site.radius/4;
    site.distance=r;
    site.uplift=r<rim?site.uplift-24+24*r/rim:site.uplift*(site.radius-r)/(site.radius-rim);
    site.relief=(site.uplift>=48?3:site.uplift>=32?2:site.uplift>=16?1:0)<<4;
    /* A ten-tile-wide radial erosion gap joins outside, rim and crater floor.
     * Prepared cliff stencils retain their usual collision on either side. */
    if(dx<=5)site.relief|=0x80;
    *out=site;return TRUE;
}
bool8 AtlasVolcano_Sample(s32 x,s32 y,struct AtlasVolcano *out)
{
    struct AtlasVolcano site;
    if(!out || !AtlasVolcano_Region(x,y,&site) || site.distance>=site.radius)return FALSE;
    *out=site;return TRUE;
}
bool8 AtlasVolcano_Bare(s32 x,s32 y)
{
    struct AtlasVolcano v;
    return AtlasWorld_Generation()>=14 && AtlasVolcano_Sample(x,y,&v)
        && v.distance<v.radius*3/4;
}
static u32 Smooth(u32 f) { return (f * f * (768 - 2 * f)) >> 16; }
static s32 Noise(s32 x, s32 y, u32 channel)
{
    struct NoiseCache *n = &sNoise[channel];
    s32 scale = sScales[channel];
    u32 fx, fy, top, bottom;
    if (!n->valid || x < n->x0 || x >= n->x1 || y < n->y0 || y >= n->y1)
    {
        s32 gx = x / scale, gy = AtlasTerrain_FloorDiv(y, scale), next;
        n->x0 = gx * scale; n->x1 = n->x0 + scale;
        if (n->x1 > ATLAS_WORLD_WIDTH) n->x1 = ATLAS_WORLD_WIDTH;
        n->y0 = gy * scale; n->y1 = n->y0 + scale;
        next = n->x1 == ATLAS_WORLD_WIDTH ? 0 : gx + 1;
        n->a = Hash(gx, gy, channel + 1) & 255;
        n->b = Hash(next, gy, channel + 1) & 255;
        n->c = Hash(gx, gy + 1, channel + 1) & 255;
        n->d = Hash(next, gy + 1, channel + 1) & 255;
        n->lastX = -2; n->lastY = -0x7FFFFFFF;
        n->rawX = n->rawY = n->remX = n->remY = 0;
        n->valid = TRUE;
    }
    if (x == n->lastX + 1)
    {
        n->remX += 256;
        while (n->remX >= (u32)(n->x1 - n->x0)) { n->rawX++; n->remX -= n->x1 - n->x0; }
    }
    else if (x != n->lastX)
    {
        u32 v = (u32)(x - n->x0) * 256;
        n->rawX = v / (u32)(n->x1 - n->x0); n->remX = v - n->rawX * (n->x1 - n->x0);
    }
    if (y == n->lastY + 1)
    {
        n->remY += 256;
        while (n->remY >= (u32)scale) { n->rawY++; n->remY -= scale; }
    }
    else if (y != n->lastY)
    {
        u32 v = (u32)(y - n->y0) * 256;
        n->rawY = v / (u32)scale; n->remY = v - n->rawY * scale;
    }
    n->lastX = x; n->lastY = y;
    fx = Smooth(n->rawX); fy = Smooth(n->rawY);
    top = (n->a * (256 - fx) + n->b * fx) >> 8;
    bottom = (n->c * (256 - fx) + n->d * fx) >> 8;
    return (top * (256 - fy) + bottom * fy) >> 8;
}
u8 AtlasCoast_Rise(s32 x,s32 y,const struct AtlasPlanSample *plan,u8 ground)
{
    if(!gAtlasPlanReady || AtlasWorld_Generation()<22 || !plan || plan->lake
     || ground<ATLAS_PLAN_SEA || ground>=136 || y< -ATLAS_WORLD_HALF_HEIGHT || y>=ATLAS_WORLD_HALF_HEIGHT)return 0;
    x=Wrap(x);unsigned context=AtlasPlan_SeaContext(x,y);if(!context)return 0;
    s32 exposure=Noise(x,y,11)-176;if(exposure<=0)return 0;
    unsigned gain=exposure/3;if(gain>24)gain=24;
    if(context<32)gain=gain*context/32;
    return gain*(136-ground)/(136-ATLAS_PLAN_SEA);
}
bool8 AtlasMesa_Site(u16 node,struct AtlasMesa *out)
{
    if(!out || !gAtlasPlanReady || AtlasWorld_Generation()<20 || node>=ATLAS_PLAN_COUNT)return FALSE;
    const struct AtlasPlanNode *n=&gAtlasPlan[node];
    if(n->height<156 || n->height>185 || n->water>n->height || n->runoff>=600)return FALSE;
    u32 hash=Hash(node,0,0x4D455341u);if(hash%5)return FALSE;
    s32 y=(node/ATLAS_PLAN_WIDTH)*(2*ATLAS_WORLD_HALF_HEIGHT/(ATLAS_PLAN_HEIGHT-1))-ATLAS_WORLD_HALF_HEIGHT;
    struct AtlasHabitat habitat;AtlasHabitat_Sample(y,n->height,n->rain,n->humidity,ATLAS_DRY,&habitat);
    if(habitat.temperature<155 || habitat.moisture>=110)return FALSE;
    out->x=(u32)(node%ATLAS_PLAN_WIDTH)*ATLAS_WORLD_WIDTH/ATLAS_PLAN_WIDTH;out->y=y;
    out->radius=2048+((hash>>8)&3)*1024;out->distance=0;
    out->uplift=24+((hash>>18)&15);out->relief=0;return TRUE;
}
static bool8 MesaResult(s32 x,s32 y,const struct AtlasMesa *site,struct AtlasMesa *out)
{
    sMesaLast.x=x;sMesaLast.y=y;sMesaLast.value=*site;sMesaLast.valid=TRUE;
    *out=*site;return TRUE;
}
bool8 AtlasMesa_Region(s32 x,s32 y,struct AtlasMesa *out)
{
    struct AtlasMesa site={0};
    if(!out || !gAtlasPlanReady || AtlasWorld_Generation()<20 || y< -ATLAS_WORLD_HALF_HEIGHT || y>=ATLAS_WORLD_HALF_HEIGHT)return FALSE;
    x=Wrap(x);
    if(sMesaLast.valid && sMesaLast.x==x && sMesaLast.y==y){*out=sMesaLast.value;return TRUE;}
    if(!sMesaCache.valid || x<sMesaCache.x0 || x>=sMesaCache.x1 || y<sMesaCache.y0 || y>=sMesaCache.y1)
    {
        u32 col=((u32)x*ATLAS_PLAN_WIDTH+ATLAS_WORLD_WIDTH/2)/ATLAS_WORLD_WIDTH;
        u32 row=((u32)(y+ATLAS_WORLD_HALF_HEIGHT)*(ATLAS_PLAN_HEIGHT-1)+ATLAS_WORLD_HALF_HEIGHT)/(2*ATLAS_WORLD_HALF_HEIGHT);
        sMesaCache.node=row*ATLAS_PLAN_WIDTH+col%ATLAS_PLAN_WIDTH;
        sMesaCache.cx=col*ATLAS_WORLD_WIDTH/ATLAS_PLAN_WIDTH;
        sMesaCache.cy=row*(2*ATLAS_WORLD_HALF_HEIGHT/(ATLAS_PLAN_HEIGHT-1))-ATLAS_WORLD_HALF_HEIGHT;
        sMesaCache.x0=sMesaCache.cx-ATLAS_WORLD_WIDTH/ATLAS_PLAN_WIDTH/2;
        sMesaCache.x1=sMesaCache.cx+ATLAS_WORLD_WIDTH/ATLAS_PLAN_WIDTH/2;
        sMesaCache.y0=sMesaCache.cy-ATLAS_WORLD_HALF_HEIGHT/(ATLAS_PLAN_HEIGHT-1);
        sMesaCache.y1=sMesaCache.cy+ATLAS_WORLD_HALF_HEIGHT/(ATLAS_PLAN_HEIGHT-1);
        sMesaCache.active=AtlasMesa_Site(sMesaCache.node,&site);
        if(sMesaCache.active){sMesaCache.radius=site.radius;sMesaCache.peak=site.uplift;}
        sMesaCache.valid=TRUE;
    }
    if(!sMesaCache.active)return FALSE;
    site.x=Wrap(sMesaCache.cx);site.y=sMesaCache.cy;site.radius=sMesaCache.radius;
    site.uplift=site.relief=0;
    s32 dx=x-sMesaCache.cx,dy=y-site.y,axis=dx<0?-dx:dx;
    s32 ax=dx<0?-dx:dx,ay=dy<0?-dy:dy;
    s32 far=(ax>ay?ax:ay)+(ax>ay?ay:ax)/2;
    if(far>=site.radius*2+384)
    {site.distance=far>65535?65535:far;return MesaResult(x,y,&site,out);}
    /* Existing smooth relief fields perturb the outline, not the cap height. */
    dx+=(Noise(x,y,8)-128)*2;dy+=(Noise(Wrap(x+17777),y,8)-128)*2;
    if(dx<0)dx=-dx;
    if(dy<0)dy=-dy;
    s32 r=(dx>dy?dx:dy)+(dx>dy?dy:dx)/2;
    site.distance=r>65535?65535:r;
    if(r<site.radius)
    {
        s32 cap=site.radius/2;
        site.uplift=r<=cap?sMesaCache.peak:sMesaCache.peak*(site.radius-r)/(site.radius-cap);
        site.relief=(site.uplift>=36?3:site.uplift>=24?2:site.uplift>=12?1:0)<<4;
        /* A narrow natural approach crosses the surrounding contours. */
        if(axis<=5)site.relief|=0x80;
    }
    return MesaResult(x,y,&site,out);
}
bool8 AtlasMesa_Sample(s32 x,s32 y,struct AtlasMesa *out)
{
    struct AtlasMesa site;
    if(!out || !AtlasMesa_Region(x,y,&site) || site.distance>=site.radius)return FALSE;
    *out=site;return TRUE;
}
bool8 AtlasKarst_Site(u16 node,struct AtlasKarst *out)
{
    if(!out || !gAtlasPlanReady || AtlasWorld_Generation()<23 || node>=ATLAS_PLAN_COUNT)return FALSE;
    const struct AtlasPlanNode *n=&gAtlasPlan[node];
    if(n->height<145 || n->height>175 || n->water>n->height || n->runoff>=240 || n->rain<132)return FALSE;
    u32 hash=Hash(node,0,0x4B415253u);if(hash%5)return FALSE;
    s32 y=(node/ATLAS_PLAN_WIDTH)*(2*ATLAS_WORLD_HALF_HEIGHT/(ATLAS_PLAN_HEIGHT-1))-ATLAS_WORLD_HALF_HEIGHT;
    struct AtlasHabitat habitat;AtlasHabitat_Sample(y,n->height,n->rain,n->humidity,ATLAS_DRY,&habitat);
    if(habitat.temperature<100 || habitat.moisture<128)return FALSE;
    /* Dormant cones retain their own floor and rim ownership. Dry mesas have
     * incompatible climate, but the explicit exclusion preserves that contract. */
    struct AtlasVolcano volcano;struct AtlasMesa mesa;
    if(AtlasVolcano_Site(node,&volcano) || AtlasMesa_Site(node,&mesa))return FALSE;
    out->x=(u32)(node%ATLAS_PLAN_WIDTH)*ATLAS_WORLD_WIDTH/ATLAS_PLAN_WIDTH;out->y=y;
    out->radius=512+((hash>>8)&3)*256;out->cut=16+((hash>>18)&15);out->relief=0;return TRUE;
}
bool8 AtlasKarst_Sample(s32 x,s32 y,struct AtlasKarst *out)
{
    if(!out || !gAtlasPlanReady || AtlasWorld_Generation()<23 || y< -ATLAS_WORLD_HALF_HEIGHT || y>=ATLAS_WORLD_HALF_HEIGHT)return FALSE;
    x=Wrap(x);
    if(sKarstLast.valid && sKarstLast.x==x && sKarstLast.y==y)
    {if(sKarstLast.active)*out=sKarstLast.value;return sKarstLast.active;}
    struct AtlasKarst site={0};bool8 active=FALSE;
    if(!sKarstCache.valid || x<sKarstCache.x0 || x>=sKarstCache.x1 || y<sKarstCache.y0 || y>=sKarstCache.y1)
    {
        u32 col=((u32)x*ATLAS_PLAN_WIDTH+ATLAS_WORLD_WIDTH/2)/ATLAS_WORLD_WIDTH;
        u32 row=((u32)(y+ATLAS_WORLD_HALF_HEIGHT)*(ATLAS_PLAN_HEIGHT-1)+ATLAS_WORLD_HALF_HEIGHT)/(2*ATLAS_WORLD_HALF_HEIGHT);
        sKarstCache.node=row*ATLAS_PLAN_WIDTH+col%ATLAS_PLAN_WIDTH;
        sKarstCache.cx=col*ATLAS_WORLD_WIDTH/ATLAS_PLAN_WIDTH;
        sKarstCache.cy=row*(2*ATLAS_WORLD_HALF_HEIGHT/(ATLAS_PLAN_HEIGHT-1))-ATLAS_WORLD_HALF_HEIGHT;
        sKarstCache.x0=sKarstCache.cx-ATLAS_WORLD_WIDTH/ATLAS_PLAN_WIDTH/2;
        sKarstCache.x1=sKarstCache.cx+ATLAS_WORLD_WIDTH/ATLAS_PLAN_WIDTH/2;
        sKarstCache.y0=sKarstCache.cy-ATLAS_WORLD_HALF_HEIGHT/(ATLAS_PLAN_HEIGHT-1);
        sKarstCache.y1=sKarstCache.cy+ATLAS_WORLD_HALF_HEIGHT/(ATLAS_PLAN_HEIGHT-1);
        sKarstCache.active=AtlasKarst_Site(sKarstCache.node,&site);
        if(sKarstCache.active){sKarstCache.radius=site.radius;sKarstCache.peak=site.cut;}
        sKarstCache.valid=TRUE;
    }
    if(sKarstCache.active)
    {
        s32 dx=x-sKarstCache.cx,dy=y-sKarstCache.cy,axis=dx<0?-dx:dx;
        s32 ax=axis,ay=dy<0?-dy:dy;
        if(ax+ay<2*sKarstCache.radius+256)
        {
            dx+=(Noise(x,y,8)-128)/2;dy+=(Noise(Wrap(x+17777),y,8)-128)/2;
            if(dx<0)dx=-dx;
            if(dy<0)dy=-dy;
            s32 r=(dx>dy?dx:dy)+(dx>dy?dy:dx)/2;
            if(r<sKarstCache.radius)
            {
                site.x=Wrap(sKarstCache.cx);site.y=sKarstCache.cy;site.radius=sKarstCache.radius;
                unsigned core=site.radius/4;
                site.cut=r<=(s32)core?sKarstCache.peak:sKarstCache.peak*(site.radius-r)/(site.radius-core);
                site.relief=0x70|(axis<=5?0x80:0);active=site.cut>0;
            }
        }
    }
    sKarstLast.x=x;sKarstLast.y=y;sKarstLast.value=site;sKarstLast.active=active;sKarstLast.valid=TRUE;
    if(active)*out=site;
    return active;
}
static u8 KarstCut(s32 x,s32 y,u8 height)
{
    struct AtlasKarst karst;
    if(height<=ATLAS_PLAN_SEA+8 || !AtlasKarst_Sample(x,y,&karst))return 0;
    unsigned room=height-ATLAS_PLAN_SEA-8;
    return karst.cut>room?room:karst.cut;
}
/* Coherent erg availability is independent of humidity noise. A smooth
 * envelope fades the local relief at its substrate/climate margins. */
u8 AtlasDune_Envelope(s32 x,s32 y,const struct AtlasPlanSample *plan)
{
    if(!gAtlasPlanReady || AtlasWorld_Generation()<19 || !plan || plan->lake
     || plan->height<132 || plan->height>165 || y< -ATLAS_WORLD_HALF_HEIGHT || y>=ATLAS_WORLD_HALF_HEIGHT)return 0;
    struct AtlasHabitat habitat;
    AtlasHabitat_Sample(y,plan->height,plan->rain,plan->humidity,ATLAS_DRY,&habitat);
    if(habitat.temperature<190 || habitat.moisture>=85)return 0;
    s32 weight=(Noise(Wrap(x),y,10)-96)*4;
    if(weight<=0)return 0;
    if(weight>128)weight=128;
    if(AtlasWorld_Generation()>=22)
    {
        u8 coastBase=plan->height+(Noise(Wrap(x),y,3)-128)/16;
        if(AtlasCoast_Rise(x,y,plan,coastBase))return 0;
    }
    s32 edge=(habitat.temperature-189)*64;if(weight>edge)weight=edge;
    edge=(85-habitat.moisture)*32;if(weight>edge)weight=edge;
    edge=(plan->height-131)*64;if(weight>edge)weight=edge;
    edge=(166-plan->height)*64;if(weight>edge)weight=edge;
    struct AtlasVolcano site;
    if(AtlasVolcano_Region(x,y,&site) && site.distance<site.radius*2)
    {
        if(site.distance<=site.radius)return 0;
        edge=(site.distance-site.radius)*128/site.radius;
        if(weight>edge)weight=edge;
    }
    struct AtlasMesa mesa;
    if(AtlasMesa_Region(x,y,&mesa) && mesa.distance<mesa.radius*2)
    {
        if(mesa.distance<=mesa.radius)return 0;
        edge=(mesa.distance-mesa.radius)*128/mesa.radius;
        if(weight>edge)weight=edge;
    }
    return weight;
}
static unsigned DuneScore(s32 x,s32 y)
{
    x=Wrap(x);
    s32 warp=(Noise(x,y,8)-128)*2;
    unsigned n=Noise(Wrap(x+y/6+warp),AtlasTerrain_FloorDiv(y,8),9);
    s32 d=(s32)n*2-255;if(d<0)d=-d;
    return 255-d;
}
u8 AtlasDune_Rise(s32 x,s32 y,const struct AtlasPlanSample *plan)
{
    unsigned weight=AtlasDune_Envelope(x,y,plan);
    return weight?DuneScore(x,y)*6*weight/(254*128):0;
}
bool8 AtlasDune_Probe(s32 x,s32 y)
{
    if(!gAtlasPlanReady || AtlasWorld_Generation()<19 || y< -ATLAS_WORLD_HALF_HEIGHT || y>=ATLAS_WORLD_HALF_HEIGHT)return FALSE;
    x=Wrap(x);
    struct AtlasPlanSample plan;AtlasPlan_SampleDetail(x,y,&plan);
    unsigned weight=AtlasDune_Envelope(x,y,&plan);
    if(weight<64)return FALSE;
    unsigned here=DuneScore(x,y)*6*weight/(254*128);
    if(here!=2 && here!=3)return FALSE;
    static const s8 delta[4][2]={{-6,0},{6,0},{0,-4},{0,4}};
    for(unsigned i=0;i<4;i++)
        if((here>=3)!=(DuneScore(x+delta[i][0],y+delta[i][1])*6*weight/(254*128)>=3))return TRUE;
    return FALSE;
}
static u8 Clamp(s32 n) { return n < 0 ? 0 : n > 255 ? 255 : n; }
u8 AtlasTerrain_ReliefNoise(s32 x,s32 y,bool8 broad)
{
    return Noise(Wrap(x),y,broad?8:7);
}
u8 AtlasTerrain_ScreeNoise(s32 x, s32 y)
{
    return Noise(Wrap(x),y,13);
}
u8 AtlasTerrain_RawHeight(s32 x,s32 y)
{
    s32 e,ridge;
    x=Wrap(x);
    e=(Noise(x,y,0)*3+Noise(x,y,1))/4;
    ridge=Noise(x,y,2)-128;if(ridge<0)ridge=-ridge;
    ridge=255-ridge*2;
    if(e>132 && ridge>140)e+=(ridge-140)*(e-132)/150;
    return Clamp(e+(Noise(x,y,3)-128)/12);
}
/* Screen-scale positive relief on inland low ground. This same profile feeds
 * hydrology's terrain fitting and the final playable cell; no render-only hill. */
u8 AtlasTerrain_KnollRise(s32 x,s32 y,const struct AtlasPlanSample *plan,u8 ground)
{
    if(AtlasWorld_Generation()<27 || !plan || plan->lake || plan->height<=132
     || plan->height>=160 || ground>=164)return 0;
    x=Wrap(x);
    if(ground!=Clamp(plan->height+(Noise(x,y,3)-128)/16))return 0;
    s32 weight=plan->height-132,upper=160-plan->height;
    if(weight>upper)weight=upper;
    if(weight>8)weight=8;
    s32 score=Noise(x,y,12)-104;
    if(score<=0)return 0;
    unsigned rise=score*weight/80;
    if(rise>10)rise=10;
    if(rise>164u-ground)rise=164u-ground;
    return rise;
}
// Low swells stay within the walkable lowland band. Keep lake beds,
// sculpted landforms, coastal ground and established hill tiers intact.
// Both the river fitter and final terrain call this before carving water.
static s32 RollingGround(s32 x, s32 y, const struct AtlasPlanSample *plan, s32 base, u8 knoll)
{
    if (AtlasWorld_Generation() < 32 || plan->lake || base <= 128 || base >= 155
        || knoll >= 3 || base + knoll >= 155 || base != plan->height + (Noise(x,y,3)-128)/16)
        return base + knoll;
    s32 roll = (Noise(x,y,13) - 128) / 27;
    // Fade the swells into hill shoulders rather than cutting them off.
    if (knoll) roll = roll * (3 - knoll) / 3;
    if (roll < 128 - base) roll = 128 - base;
    if (roll > 155 - base - knoll) roll = 155 - base - knoll;
    return base + knoll + roll;
}

/* One pre-water landscape for both fitting and actual terrain. The flags
 * retain the existing special landform classifications; mountains do not
 * reshape a lake, volcano, mesa, coastal escarpment, dune, karst or knoll.
 * No water owner or rendering state is used here. */
struct GroundShape42
{
    struct AtlasGroundProfile profile;
    bool8 mesa,rockCoast,dune,karst,coastClean;
    u8 duneRise,knollRise;
};
static void GroundShape42(s32 x,s32 y,struct AtlasPlanSample *plan,struct GroundShape42 *out)
{
    AtlasPlan_SampleDetail(x,y,plan);
    *out=(struct GroundShape42){0};
    s32 e=plan->lake?plan->height:Clamp(plan->height+(Noise(x,y,3)-128)/16);
    bool8 protected=plan->lake!=0;
    struct AtlasVolcano volcano;
    if(!plan->lake && AtlasVolcano_Sample(x,y,&volcano))
        {e=Clamp(e+volcano.uplift);protected=TRUE;}
    struct AtlasMesa mesa;
    if(!plan->lake && AtlasMesa_Sample(x,y,&mesa))
        {e=Clamp(e+mesa.uplift);out->mesa=mesa.uplift>0;protected=TRUE;}
    unsigned coastRise=AtlasCoast_Rise(x,y,plan,e);
    out->rockCoast=coastRise>=8;e=Clamp(e+coastRise);
    protected|=coastRise!=0;
    unsigned duneWeight=AtlasDune_Envelope(x,y,plan);
    out->dune=duneWeight>0;
    if(out->dune)
    {
        out->duneRise=DuneScore(x,y)*6*duneWeight/(254*128);
        e=Clamp(e+out->duneRise);protected=TRUE;
    }
    if(!plan->lake)
    {
        unsigned cut=KarstCut(x,y,e);
        out->karst=cut>0;e-=cut;protected|=out->karst;
    }
    out->knollRise=AtlasTerrain_KnollRise(x,y,plan,e);
    e=RollingGround(x,y,plan,e,out->knollRise);
    out->profile.height=out->profile.base=e;
    // Only the untouched ordinary pre-water datum can participate in a
    // Gen51 coast warp. Even low exposure rises and small protected
    // features retain their established physical coastline.
    out->coastClean=!protected && !out->knollRise;
    if(!protected && out->knollRise<3 && plan->height>=150)
        AtlasMountain_PreWaterProfile(x,y,e,&out->profile);
}
/* Final marine sculpt, after the actual water owner has prepared the
 * current bucket. GroundHeight/PreWaterProfile intentionally remain the
 * historical datum for river fitting; lowering/raising this ordinary
 * marine margin is analogous to a final bank carve. The same final Cell
 * feeds direct/row/stream collision, art, habitat and discovery.
 *
 * Source and warped target must be ordinary unspecialized coast. A
 * single read of the freshly prepared local bucket protects all actual
 * hydraulic geometry within80, smoothly tapering to full warp beyond128.
 * No requery of a water owner and no preparation at the shifted point.
 */
static bool8 CoastShape51(s32 x,s32 y,const struct AtlasPlanSample *plan,
                         u8 oldHeight,u8 *shaped)
{
    if(plan->lake || oldHeight<119 || oldHeight>125
        || y< -ATLAS_WORLD_HALF_HEIGHT+ATLAS_COAST51_DISPLACEMENT
        || y>=ATLAS_WORLD_HALF_HEIGHT-ATLAS_COAST51_DISPLACEMENT
        || !AtlasPlan_SeaContext(x,y))
        return FALSE;
    s32 wx,wy;
    AtlasCoast51_Warp(gAtlasWorldSeed,x,y,&wx,&wy);
    if(wx==x && wy==y)return FALSE;

    // Most coastal pixels lie on exactly the same integer plateau.
    // Check the fitted plan and raw height before repeating expensive
    // protected-feature probes and the ready hydraulic-corridor guard.
    struct AtlasPlanSample target;
    AtlasPlan_SampleDetail(wx,wy,&target);
    if(target.lake)return FALSE;
    s32 raw=Clamp(target.height+(Noise(wx,wy,3)-128)/16);
    if(raw==oldHeight || raw<119 || raw>125 || !AtlasPlan_SeaContext(wx,wy))
        return FALSE;
    u8 weight=AtlasWater_CoastWarpWeight(x,y);
    if(!weight)return FALSE;
    if(weight<16)
    {
        AtlasCoast51_WarpWeighted(gAtlasWorldSeed,x,y,weight,&wx,&wy);
        if(wx==x && wy==y)return FALSE;
        AtlasPlan_SampleDetail(wx,wy,&target);
        if(target.lake)return FALSE;
        raw=Clamp(target.height+(Noise(wx,wy,3)-128)/16);
        if(raw==oldHeight || raw<119 || raw>125 || !AtlasPlan_SeaContext(wx,wy))
            return FALSE;
    }
    struct GroundShape42 ground;
    GroundShape42(wx,wy,&target,&ground);
    if(!ground.coastClean || ground.profile.height!=raw)return FALSE;
    *shaped=raw;
    return TRUE;
}
bool8 AtlasTerrain_PreWaterProfile(s32 x,s32 y,struct AtlasGroundProfile *out)
{
    if(!out)return FALSE;
    *out=(struct AtlasGroundProfile){0};
    if(!gAtlasPlanReady || y< -ATLAS_WORLD_HALF_HEIGHT || y>=ATLAS_WORLD_HALF_HEIGHT)return FALSE;
    struct AtlasPlanSample plan;
    if(AtlasWorld_Generation()<42)
    {
        out->height=out->base=AtlasTerrain_GroundHeight(x,y,&plan);
        return TRUE;
    }
    struct GroundShape42 ground;
    GroundShape42(Wrap(x),y,&plan,&ground);
    *out=ground.profile;
    return TRUE;
}

u8 AtlasTerrain_GroundHeight(s32 x,s32 y,struct AtlasPlanSample *plan)
{
    x=Wrap(x);
    if(y< -ATLAS_WORLD_HALF_HEIGHT)y= -ATLAS_WORLD_HALF_HEIGHT;
    if(y>=ATLAS_WORLD_HALF_HEIGHT)y=ATLAS_WORLD_HALF_HEIGHT-1;
    if(AtlasWorld_Generation()>=42)
    {
        struct GroundShape42 ground;
        GroundShape42(x,y,plan,&ground);
        return ground.profile.height;
    }
    AtlasPlan_SampleDetail(x,y,plan);
    s32 height=plan->lake?plan->height:Clamp(plan->height+(Noise(x,y,3)-128)/16);
    struct AtlasVolcano volcano;
    if(!plan->lake && AtlasVolcano_Sample(x,y,&volcano))height=Clamp(height+volcano.uplift);
    struct AtlasMesa mesa;
    if(!plan->lake && AtlasMesa_Sample(x,y,&mesa))height=Clamp(height+mesa.uplift);
    if(!plan->lake && AtlasWorld_Generation()>=22)height=Clamp(height+AtlasCoast_Rise(x,y,plan,height));
    if(!plan->lake)height=Clamp(height+AtlasDune_Rise(x,y,plan));
    if(!plan->lake && AtlasWorld_Generation()>=23)height-=KarstCut(x,y,height);
    return RollingGround(x, y, plan, height, AtlasTerrain_KnollRise(x,y,plan,height));
}
void AtlasTerrain_Sample(s32 x, s32 y, struct AtlasCell *cell)
{
    s32 e, rain, vapor, t, m;
    struct AtlasHabitat habitat;
    u8 water = ATLAS_DRY, surface = 0;
    struct AtlasBankProfile bank={0};
    bool8 coastalGround=TRUE,coastClean=FALSE;
    bool8 lakeBank=FALSE,dune=FALSE,mesaGround=FALSE,rockCoast=FALSE,karstGround=FALSE;
    u8 duneRise=0,knollRise=0;
    if (!cell) return;
    cell->valley = 255;
    x = Wrap(x);
    if (y < -ATLAS_WORLD_HALF_HEIGHT || y >= ATLAS_WORLD_HALF_HEIGHT)
    {
        memset(cell, 0, sizeof(*cell)); cell->moisture = cell->humidity = 255;
        cell->biome = ATLAS_OCEAN; cell->waterform = ATLAS_SEA; return;
    }
    if (gAtlasPlanReady)
    {
        struct AtlasPlanSample plan;
        if (AtlasWorld_Generation()>=42)
        {
            struct GroundShape42 ground;
            GroundShape42(x,y,&plan,&ground);
            e=ground.profile.height;coastClean=ground.coastClean;
            mesaGround=ground.mesa;rockCoast=ground.rockCoast;dune=ground.dune;
            karstGround=ground.karst;duneRise=ground.duneRise;knollRise=ground.knollRise;
        }
        else
        {
            AtlasPlan_SampleDetail(x,y,&plan);
            e = plan.lake ? plan.height : Clamp(plan.height + (Noise(x,y,3)-128)/16);
            struct AtlasVolcano volcano;
            if(!plan.lake && AtlasVolcano_Sample(x,y,&volcano))e=Clamp(e+volcano.uplift);
            struct AtlasMesa mesa;
            if(!plan.lake && AtlasMesa_Sample(x,y,&mesa)){e=Clamp(e+mesa.uplift);mesaGround=mesa.uplift>0;}
            unsigned coastRise=AtlasWorld_Generation()>=22?AtlasCoast_Rise(x,y,&plan,e):0;rockCoast=coastRise>=8;e=Clamp(e+coastRise);
            unsigned duneWeight=AtlasDune_Envelope(x,y,&plan);dune=duneWeight>0;
            if(dune){duneRise=DuneScore(x,y)*6*duneWeight/(254*128);e=Clamp(e+duneRise);}
            if(!plan.lake && AtlasWorld_Generation()>=23){unsigned cut=KarstCut(x,y,e);karstGround=cut>0;e-=cut;}
            knollRise = AtlasTerrain_KnollRise(x, y, &plan, e);
            e = RollingGround(x, y, &plan, e, knollRise);
        }
        rain = Clamp(plan.rain + (Noise(x, y, 4) - 128) / 8); vapor = plan.humidity;
        if(AtlasWorld_Generation()>=9)
        {
            coastalGround=e>=ATLAS_PLAN_SEA && e<128 && AtlasPlan_HasSea(x,y);
            water=AtlasWater_SampleBank(x,y,e,&plan,&surface,&cell->valley,&bank);
            // Preserve every actual fitted channel, bank, outlet and
            // protected ground role. Only an ordinary dry/sea margin
            // can follow the locally curved marine datum.
            u8 shaped;
            if(AtlasWorld_Generation()>=51 && coastClean
                && (water==ATLAS_DRY || water==ATLAS_SEA)
                && cell->valley==255 && bank.height==e && !bank.wetness
                && !bank.canyon && !bank.flood && !bank.cascade
                && CoastShape51(x,y,&plan,e,&shaped))
            {
                e=shaped;bank.height=shaped;
                water=e<ATLAS_PLAN_SEA?ATLAS_SEA:ATLAS_DRY;
                surface=water==ATLAS_SEA?ATLAS_PLAN_SEA:0;
                coastalGround=water==ATLAS_DRY;
            }
            if(water==ATLAS_DRY)
            {
                e=bank.height;
                if(AtlasWorld_Generation()>=42
                    && (bank.cascade==ATLAS_GORGE_FLANK || bank.cascade==ATLAS_GORGE_RAMP))
                    cell->valley=255; // Preserve the genuine retained hillside.
                else if(cell->valley==255 && bank.wetness>=6)cell->valley=0;
                /* Lake fitting already identifies its dry shoreline apron.
                 * Wetness follows height above that lake, not sea level. */
                if(plan.lake==2 && e>=plan.water && e-plan.water<=3)
                {
                    unsigned wetness=4-(e-plan.water);
                    lakeBank=TRUE;
                    if(wetness>bank.wetness)bank.wetness=wetness;
                }
            }
        }
        else water = AtlasWater_Sample(x, y, e, &plan, &surface, &cell->valley);
        if (water != ATLAS_DRY) e = surface;
    }
    else
    {
        e=AtlasTerrain_RawHeight(x,y);
        rain = vapor = Noise(x, y, 4);
        if (e < ATLAS_PLAN_SEA) water = ATLAS_SEA;
    }
    AtlasHabitat_Sample(y, e, rain, vapor, water, &habitat);
    t = habitat.temperature; m = habitat.moisture;
    if(water==ATLAS_DRY && bank.wetness)m+=(255-m)*bank.wetness/8;
    cell->elevation = e; cell->temperature = t; cell->moisture = m;
    cell->humidity = habitat.humidity; cell->seasonalRange = habitat.seasonalRange; cell->waterform = water;
    cell->landform = coastalGround && e < 128 && e >= 121 ? ATLAS_COAST : e > 185 ? ATLAS_MOUNTAIN : e > 155 ? ATLAS_HILL : ATLAS_PLAIN;
    if (water == ATLAS_RIVER && bank.cascade) cell->landform = bank.cascade;
    if (water == ATLAS_SEA) cell->biome = ATLAS_OCEAN;
    else if (water != ATLAS_DRY) cell->biome = ATLAS_WETLAND;
    else if (t < 45) cell->biome = ATLAS_TUNDRA;
    else if (t < 85) cell->biome = ATLAS_TAIGA;
    else if ((e < 132 || lakeBank) && m > 160) cell->biome = ATLAS_WETLAND;
    else if (t > 160 && m < 98) cell->biome = ATLAS_DESERT;
    else if (t > 175 && m > 155) cell->biome = ATLAS_JUNGLE;
    else if (m > 132) cell->biome = ATLAS_FOREST;
    else if (t > 150 && m < 125) cell->biome = ATLAS_SAVANNA;
    else cell->biome = ATLAS_GRASSLAND;
    if(dune && water==ATLAS_DRY && !bank.wetness && cell->valley==255)
        cell->landform=duneRise>=3?ATLAS_DUNE_CREST:ATLAS_DUNE;
    if(mesaGround && water==ATLAS_DRY && !bank.wetness && cell->valley==255)cell->landform=ATLAS_MESA;
    if(karstGround && water==ATLAS_DRY && !bank.wetness && cell->valley==255)cell->landform=ATLAS_SINKHOLE;
    if(rockCoast && water==ATLAS_DRY && !bank.wetness && cell->valley==255)cell->landform=ATLAS_ROCK_COAST;
    if(water==ATLAS_DRY && bank.flood)
    {
        cell->landform=bank.flood==ATLAS_BANK_LEVEE?ATLAS_LEVEE:ATLAS_BACKSWAMP;
        if(bank.flood==ATLAS_BANK_BACKSWAMP && t>=85)cell->biome=ATLAS_WETLAND;
    }
    if(water==ATLAS_DRY && bank.canyon)cell->landform=ATLAS_CANYON;
    if(knollRise>=3 && water==ATLAS_DRY && cell->valley==255 && !bank.wetness
     && cell->biome!=ATLAS_DESERT && (cell->landform==ATLAS_PLAIN || cell->landform==ATLAS_HILL))
        cell->landform=ATLAS_KNOLL;
    if (water == ATLAS_DRY && AtlasWorld_Generation() >= 38
     && (bank.cascade == ATLAS_HYDRAULIC_WALL || bank.cascade == ATLAS_HYDRAULIC_SHOULDER))
        cell->landform = bank.cascade;
    if(water==ATLAS_DRY && AtlasWorld_Generation()>=42)
    {
        if(bank.cascade==ATLAS_GORGE_WALL || bank.cascade==ATLAS_GORGE_BENCH
            || bank.cascade==ATLAS_GORGE_RAMP)
            cell->landform=bank.cascade;
        else if(bank.cascade==ATLAS_GORGE_FLANK)
            // Internal fitting ownership, not an unfamiliar wildlife biome.
            cell->landform=e>185?ATLAS_MOUNTAIN:e>155?ATLAS_HILL:ATLAS_PLAIN;
    }
}

/* Blend the four nearest cover samples on already wrapped longitude.
 * A four-tile interval lets the GBA use integer weights directly. The
 * existing large-scale noise cache would step 64 times per tile here. */
static u32 LocalCover(s32 x, s32 y, u32 salt)
{
    s32 gx = x / 4, gy = AtlasTerrain_FloorDiv(y, 4);
    s32 east = gx + 1 == ATLAS_WORLD_WIDTH / 4 ? 0 : gx + 1;
    u32 u = x % 4, v = y - gy * 4;
    u32 top = (4-u) * (Hash(gx, gy, salt) >> 24)
            + u * (Hash(east, gy, salt) >> 24);
    u32 bottom = (4-u) * (Hash(gx, gy+1, salt) >> 24)
               + u * (Hash(east, gy+1, salt) >> 24);
    return (4-v) * top + v * bottom;
}

bool8 AtlasTerrain_WarmFoliage(s32 x, s32 y, u16 id)
{
    if (AtlasVegetation_IsTree(id))
    {
        // All nine parts sample the center, even across the longitude seam.
        unsigned part = AtlasVegetation_Part(id);
        x += 1 - (s32)(part % 3);
        y += 1 - (s32)(part / 3);
    }
    else if (id != METATILE_General_TallGrass
          && (id < ATLAS_UNDERGROWTH_FIRST || id >= ATLAS_UNDERGROWTH_FIRST + ATLAS_UNDERGROWTH_COUNT)
          && (id < ATLAS_NATURE_GRASS_FIRST || id >= ATLAS_NATURE_GRASS_FIRST + 4))
        return FALSE;

    // Smooth four-tile patches. No terrain queries or mutable noise cache.
    if ((u32)x >= ATLAS_WORLD_WIDTH) x = Wrap(x);
    // Keep warmer crowns more common at low latitudes. A crown samples
    // latitude at the same center as its local field, even at a band edge.
    unsigned latitude = (y < 0 ? -y : y);
    unsigned threshold = 125 + (latitude >> 18);
    return LocalCover(x, y, 0x4C454146u) > 16 * threshold;
}

bool8 AtlasFoliage_BankFlower(s32 x, s32 y, u16 id, const u16 cells[9], u16 out[4])
{
    if (id < ATLAS_NATURE_GRASS_FIRST || id >= ATLAS_NATURE_GRASS_FIRST + 4
        || (cells[4] & 255) || (cells[4] >> 8) >= 165 || AtlasWorld_Generation() < 32)
        return FALSE;
    // Keep inland grass and diagonally glimpsed channels clear. Reject
    // mixed banks, cliffs and protected approaches in the same stencil.
    if ((cells[1] & 3) != ATLAS_RIVER && (cells[3] & 3) != ATLAS_RIVER
        && (cells[5] & 3) != ATLAS_RIVER && (cells[7] & 3) != ATLAS_RIVER)
        return FALSE;
    for (unsigned i = 0; i < 9; i++)
        if ((cells[i] & 255) && (cells[i] & 3) != ATLAS_RIVER)
            return FALSE;

    // Coherent patches with occasional gaps rather than a continuous hedge.
    if ((u32)x >= ATLAS_WORLD_WIDTH) x = Wrap(x);
    // Break long straight ribbons once per four tiles along the bank.
    bool8 alongY = (cells[3] & 3) == ATLAS_RIVER || (cells[5] & 3) == ATLAS_RIVER;
    unsigned along = alongY ? y : x;
    if (((along + Hash(alongY ? x : y, 0, 0x47415053u)) & 3) == 0) return FALSE;
    u32 detail = Hash(x, y, 0x424C4F4Du);
    if ((detail & 3) == 0 || LocalCover(x, y, 0x42414E4Bu) < 16 * 152)
        return FALSE;
    struct AtlasHabitat habitat;
    AtlasHabitat_Sample(y, cells[4] >> 8, 0, 0, ATLAS_DRY, &habitat);
    if (habitat.temperature < 85) return FALSE;
    unsigned mirror = (detail >> 8) & 1;
    const u16 *flower = habitat.temperature >= 160
        ? gAtlasPrimaryMetatiles + (ATLAS_WARM_FLOWER_FIRST + mirror) * 8
        : gAtlasNatureMetatiles + (ATLAS_NATURE_FLOWER_FIRST - 512 + mirror) * 8;
    for (unsigned q = 0; q < 4; q++)
        out[q] = flower[q + 4];
    return TRUE;
}

static bool8 MarshCover(s32 x, s32 y, u32 detail)
{
    // Keep about five eighths of flat marsh covered, with slight edge variation.
    return LocalCover(x, y, 0x52454544u) > 16 * (109 + ((detail >> 24) & 7));
}

static bool8 TallCover(s32 x, s32 y, s32 threshold, u32 detail)
{
    s32 regional = Noise(x, y, 6);
    if (AtlasWorld_Generation() < 31)
        return regional > threshold + (s32)((detail >> 4) & 31);

    // Large habitat fields govern density. Only sparse areas can skip the
    // second scale. A small fringe breaks up the contours without using
    // the per-cell roll to scatter unrelated encounter tiles.
    s32 margin = regional - threshold - 11;
    if (margin < -72) return FALSE;
    // Leave openings even in high-density areas.
    if (margin > 9) margin = 9;
    s32 local = (s32)LocalCover(x, y, 0x54414C4Cu) - 2048;
    s32 fringe = (s32)((detail >> 4) & 15) - 8;
    return (margin + fringe) * 32 + local > 0;
}

/* Exact raw classification cache. Noise raw fractional bins are integer
 * intervals; intersect with the planner's actual quantized sample rectangle.
 * Use original unwarped coordinates (already wrapped) for the lookup.
 * Even if the underlying height coincidentally repeats, no range is guessed. */
static inline bool8 BeachContains52(const struct BeachRaw52 *r,s32 x,s32 y)
{
    return x>=r->x0 && x<r->x1 && y>=r->y0 && y<r->y1;
}

static const struct BeachRaw52 *BeachRaw52(s32 x,s32 y)
{
    if(sBeachRawCount52 && BeachContains52(&sBeachRaw52[sBeachLast52],x,y))
        return &sBeachRaw52[sBeachLast52];
    for(unsigned i=0;i<sBeachRawCount52;i++)
        if(i!=sBeachLast52 && BeachContains52(&sBeachRaw52[i],x,y))
        {
            sBeachLast52=i; return &sBeachRaw52[i];
        }
    unsigned i;
    if(sBeachRawCount52<BEACH_RAW52_COUNT)
        i=sBeachRawCount52++;
    else
        {i=sBeachReplace52; sBeachReplace52=(i+1)%BEACH_RAW52_COUNT;}
    struct BeachRaw52 *r=&sBeachRaw52[i];
    struct AtlasPlanSample p;
    AtlasPlan_SampleDetail(x,y,&p);
    r->seaContext=!!AtlasPlan_SampleBounds(&r->x0,&r->x1,&r->y0,&r->y1);
    int raw=(int)p.height+(Noise(x,y,3)-128)/16;
    const struct NoiseCache *n=&sNoise[3];
    unsigned wx=n->x1-n->x0,wy=sScales[3];
    s32 nx0=n->x0+(s32)((n->rawX*wx+255)>>8);
    s32 nx1=n->x0+(s32)(((n->rawX+1)*wx+255)>>8);
    s32 ny0=n->y0+(s32)((n->rawY*wy+255)>>8);
    s32 ny1=n->y0+(s32)(((n->rawY+1)*wy+255)>>8);
    if(nx0>r->x0)r->x0=nx0;
    if(nx1<r->x1)r->x1=nx1;
    if(ny0>r->y0)r->y0=ny0;
    if(ny1<r->y1)r->y1=ny1;
    r->dry=!p.lake && raw>=ATLAS_PLAN_SEA;
    sBeachLast52=i;
    return r;
}

/* A direct memo of the two seed-keyed shear functions. It is only an
 * optimization: misses evaluate the same Gen51 full wave exactly. */
static inline s32 BeachWave52(s32 axis,bool8 periodic)
{
    u32 *slot=periodic?&sBeachXWave52[(unsigned)axis&(BEACH_XWAVE52_COUNT-1)]
        :&sBeachYWave52[(unsigned)axis&(BEACH_YWAVE52_COUNT-1)];
    u32 key=(u32)axis<<6,word=*slot;
    if((word&~63u)==key && (word&63)<=32)return (int)(word&63)-16;
    s32 shift=AtlasCoast51_Wave(gAtlasWorldSeed,axis,
        periodic?0x48454144u:0x434F5645u,periodic);
    *slot=key|(shift+16);
    return shift;
}

static bool8 BeachCorner52(s32 x,s32 y)
{
    if(y< -ATLAS_WORLD_HALF_HEIGHT+16 || y>=ATLAS_WORLD_HALF_HEIGHT-16)
        return FALSE;
    x=Wrap(x);
    const struct BeachRaw52 *r=BeachRaw52(x,y);
    if(!r->dry)return FALSE;
    // The entire possible shear displacement is already in the same dry
    // plateau. No wave evaluation, second query, or new terrain sampling.
    if(BeachContains52(r,x-16,y-16) && BeachContains52(r,x+16,y+16))
        return TRUE;
    s32 wx=x+BeachWave52(y,FALSE);
    if(wx<0)wx+=ATLAS_WORLD_WIDTH;
    if(wx>=ATLAS_WORLD_WIDTH)wx-=ATLAS_WORLD_WIDTH;
    s32 wy=y+BeachWave52(wx,TRUE);
    return BeachRaw52(wx,wy)->dry;
}

bool8 AtlasTerrain_BeachClear52(s32 x,s32 y,const struct AtlasCell *c,unsigned r)
{
    if(AtlasWorld_Generation()<52 || !gAtlasPlanReady || !c || c->moisture<105
        || r<1 || r>8 || !AtlasBeachCover51_Eligible(c)
        || y< -ATLAS_WORLD_HALF_HEIGHT+16 || y>=ATLAS_WORLD_HALF_HEIGHT-16)
        return FALSE;
    x=Wrap(x);
    if(!sBeachRawCount52 || sBeachRevision52!=gAtlasPlanSampleRevision
        || sBeachSeed52!=gAtlasWorldSeed || sBeachGeneration52!=AtlasWorld_Generation())BeachReset52();
    const struct BeachRaw52 *center=BeachRaw52(x,y);
    if(!center->dry || !center->seaContext)return FALSE;
    // Common inland plateau: one exact dry rectangle proves all original
    // and all possible sheared halo corners, with no off-center probes.
    s32 halo=r+16;
    if(y-(s32)r>= -ATLAS_WORLD_HALF_HEIGHT+16 && y+(s32)r<ATLAS_WORLD_HALF_HEIGHT-16
        && BeachContains52(center,x-halo,y-halo) && BeachContains52(center,x+halo,y+halo))
        return TRUE;
    return BeachCorner52(x-r,y-r) && BeachCorner52(x+r,y-r)
        && BeachCorner52(x-r,y+r) && BeachCorner52(x+r,y+r);
}

/* Local soil/snow cover is not a second biome classifier. Keep climate and
 * hydrology exactly as sampled; only feather the visual ground at the
 * margins where either cover is plausible. The existing 96- and 20-tile
 * smooth fields yield connected tongues of each material, not a random
 * per-tile checkerboard. Deep desert, frozen ground and special landforms
 * remain distinct. No new lattice or terrain queries are needed. */
static unsigned GroundEcotone(s32 x, s32 y, const struct AtlasCell *c)
{
    if (AtlasWorld_Generation() < 36) return 4;
    if (AtlasWorld_Generation()>=51 && AtlasBeachCover51_Eligible(c))
    {
        if (c->elevation<=122)
        {
            if(AtlasWorld_Generation()>=52 && c->moisture>=105 && gAtlasPlanReady)
            {
                unsigned local=Noise(x,y,13),broad=Noise(x,y,6);
                unsigned radius=3+(local>=96)+(local>=160)+(broad>=144);
                if(AtlasTerrain_BeachClear52(x,y,c,radius))return 0;
            }
            return 1;
        }
        return AtlasBeachCover51_Material(c,Noise(x,y,6),Noise(x,y,13));
    }
    if (c->landform == ATLAS_COAST && c->biome != ATLAS_WETLAND
        && c->biome != ATLAS_TUNDRA && c->biome != ATLAS_DESERT
        && c->moisture >= 100 && c->elevation >= 124)
    {
        // Retain the low wet beach. Irregular grass fingers occupy the
        // upper dry beach; the existing rounded sand-edge masks join them.
        s32 fringe = (Noise(x, y, 6) - 128) + (Noise(x, y, 13) - 128);
        return (s32)(c->elevation - 125) * 48 + fringe > 24 ? 0 : 1;
    }
    if ((c->landform != ATLAS_PLAIN && c->landform != ATLAS_HILL)
        || c->valley != 255 || c->biome == ATLAS_WETLAND)
        return 4;
    if (c->temperature >= 34 && c->temperature <= 57)
    {
        s32 shift = (Noise(x, y, 6) - 128) / 16
                  + (Noise(x, y, 13) - 128) / 24;
        return c->temperature < 45 + shift ? 3 : 0;
    }
    if (c->temperature >= 149 && c->moisture <= 111
        && (c->moisture >= 86 || c->temperature <= 172)
        && (c->biome == ATLAS_DESERT || c->biome == ATLAS_SAVANNA || c->biome == ATLAS_GRASSLAND))
    {
        s32 shift = (Noise(x, y, 6) - 128) / 16
                  + (Noise(x, y, 13) - 128) / 24;
        return c->temperature + shift > 160 && c->moisture < 98 + shift ? 1 : 0;
    }
    return 4; // Outside a plausible ecotone, preserve the usual cover policy.
}

/* Use the same hashed complete-crown proposal for placement and solid
 * object clearance. This is independent of sampling or render order. */
static u16 GroveFloorPolicy(s32 x,s32 y,unsigned density,unsigned cap)
{
    s32 cy = AtlasTerrain_FloorDiv(y,5);
    s32 groveX=x;
    if (AtlasWorld_Generation()>=31)
    {
        groveX+=(Hash(0,cy,0x42414E44u)>>16)%5;
        if(groveX>=ATLAS_WORLD_WIDTH)groveX-=ATLAS_WORLD_WIDTH;
    }
    s32 cx=groveX/5;
    u32 grove=Hash(cx,cy,0x54524545u);
    s32 ox=groveX-cx*5-(s32)(grove&1),oy=y-cy*5-(s32)((grove>>1)&1);
    if (AtlasWorld_Generation()>=53 && cap && ox>=0 && ox<3 && oy>=0 && oy<3)
        density=AtlasGrove53_Density(gAtlasWorldSeed,cx,cy,density,cap);
    if ((grove>>8)%100<density && ox>=0 && ox<3 && oy>=0 && oy<3)
        return PACK_METATILE(((grove>>17)&1?ATLAS_ALT_TREE_FIRST:ATLAS_NATURE_TREE_FIRST)+oy*3+ox)|PACK_ELEVATION(3);
    return 0;
}
static u16 GroveFloorCapped(s32 x,s32 y,unsigned density,unsigned cap)
{
    return GroveFloorPolicy(x,y,density,cap);
}
static u16 GroveFloor(s32 x,s32 y,unsigned density)
{
    return GroveFloorPolicy(x,y,density,0);
}
bool8 AtlasTerrain_GroveClearance(s32 x,s32 y)
{
    // Preserve the exact historical maximum-density clearance decision.
    // Gen53 coherent plain/coastal proposals never exceed this 75% cap,
    // so existing meadow boulders and all crown bypasses stay protected.
    for(s32 dy=-1;dy<=1;dy++)for(s32 dx=-1;dx<=1;dx++)
        if(GroveFloor(Wrap(x+dx),y+dy,75))return FALSE;
    return TRUE;
}
static u16 BaseTileLegacy(s32 x, s32 y, const struct AtlasCell *c, bool8 clearCover)
{
    u16 id;
    u32 detail;
    u8 variant;
    if (c->waterform != ATLAS_DRY)
    {
        unsigned water=AtlasTiles_Water(255,0,c->waterform);
        if (c->waterform == ATLAS_RIVER && c->landform >= ATLAS_FALL_LIP && c->landform <= ATLAS_RAPID)
            water = ATLAS_FALL_FIRST + c->landform - ATLAS_FALL_LIP;
        if (AtlasWorld_Generation()>=41 && c->waterform==ATLAS_RIVER
            && (c->landform==ATLAS_SMALL_FALL_LIP || c->landform==ATLAS_SMALL_FALL_FACE))
            water=ATLAS_FALL_FIRST+(c->landform==ATLAS_SMALL_FALL_FACE);
        if(c->temperature<65 && (c->waterform==ATLAS_SEA || c->waterform==ATLAS_LAKE)
         && (Hash(Wrap(x),y,0x49434546u)&31)==0)
            water=c->waterform==ATLAS_SEA?ATLAS_ICE_SEA:ATLAS_ICE_LAKE;
        return PACK_METATILE(water)|PACK_COLLISION(1)|PACK_ELEVATION(3);
    }
    x = Wrap(x);
    /* Stateless native floor detail; no new lattice, cache or geographic query. */
    detail = Hash(x, y, 0x47524E44);
    // Solid ledges carry native collision from the raw floor onwards.
    // The renderer uses that marker to draw a face against actual water.
    if ((AtlasWorld_Generation() >= 38 && c->landform == ATLAS_HYDRAULIC_WALL)
        || (AtlasWorld_Generation()>=42 && c->landform==ATLAS_GORGE_WALL))
        return PACK_METATILE(ATLAS_ROCK_FLOOR_FIRST) | PACK_COLLISION(1) | PACK_ELEVATION(3);
    if(AtlasWorld_Generation()>=42 && (c->landform==ATLAS_GORGE_BENCH || c->landform==ATLAS_GORGE_RAMP))
    {
        // Real open approach floor. No obstacle proposals may seal a ramp.
        unsigned first=c->biome==ATLAS_TUNDRA?ATLAS_NATURE_SNOW_FIRST
            : c->biome==ATLAS_DESERT?ATLAS_NATURE_SAND_FIRST
            : c->elevation>205?ATLAS_ROCK_FLOOR_FIRST:ATLAS_NATURE_GRASS_FIRST;
        return PACK_METATILE(first+((detail&15)<4?(detail&3):0))|PACK_ELEVATION(3);
    }
    if (AtlasWorld_Generation() >= 38 && c->landform == ATLAS_HYDRAULIC_SHOULDER)
    {
        // The old small rock apron stays frozen for generation38. A real
        // terrace is ordinary landscape above/below the cliff, not a
        // detached gray mound. The biome's native material remains visible.
        unsigned first = ATLAS_ROCK_FLOOR_FIRST;
        if (AtlasWorld_Generation() >= 39)
            first = c->biome == ATLAS_TUNDRA ? ATLAS_NATURE_SNOW_FIRST
                : c->biome == ATLAS_DESERT ? ATLAS_NATURE_SAND_FIRST
                : ATLAS_NATURE_GRASS_FIRST;
        return PACK_METATILE(first+((detail&15)<4?(detail&3):0)) | PACK_ELEVATION(3);
    }
    if(AtlasWorld_Generation()>=14 && c->biome!=ATLAS_TUNDRA
     && (c->elevation>205 || c->landform==ATLAS_MESA || (c->landform==ATLAS_CANYON && c->valley!=0)
      || (c->landform==ATLAS_ROCK_COAST && c->moisture<110) || AtlasVolcano_Bare(x,y)))
        return PACK_METATILE(ATLAS_ROCK_FLOOR_FIRST+((detail&15)<4?(detail&3):0))|PACK_ELEVATION(3);
    unsigned ecotone = GroundEcotone(x, y, c);
    if (ecotone == 1 || ecotone == 3 || (ecotone == 0 && c->landform == ATLAS_COAST))
    {
        unsigned first = ecotone == 1 ? ATLAS_NATURE_SAND_FIRST
            : ecotone == 3 ? ATLAS_NATURE_SNOW_FIRST : ATLAS_NATURE_GRASS_FIRST;
        // A humid green beach carries coherent low meadow cover, never
        // disjoint trees or solid objects in the sand. Clear-cover queries
        // see the same underlying grass, so border inspections agree.
        // Gen53: only the newly green low inland beach shoulders may
        // propose a sparse complete native grove. The cached clearance
        // check filters proposals before the physical 5x5 halo validator.
        if (AtlasWorld_Generation()>=53 && !ecotone && !clearCover
            && c->elevation<=122 && c->temperature>=70 && c->moisture>=116
            && (c->biome==ATLAS_FOREST || c->biome==ATLAS_JUNGLE
                || c->biome==ATLAS_TAIGA || c->biome==ATLAS_GRASSLAND
                || c->biome==ATLAS_SAVANNA))
        {
            u16 grove=GroveFloorCapped(x,y,35,35);
            if (grove && AtlasTerrain_BeachClear52(x,y,c,8)) return grove;
        }
        s32 threshold=158+(145-(s32)c->moisture)/4;
        if (!ecotone && !clearCover && c->moisture >= 116
            && (c->elevation>=125 || (AtlasWorld_Generation()>=52
                && AtlasBeachVegetation52_LowTallThreshold(c,&threshold)))
            && TallCover(x,y,threshold,detail))
            return PACK_METATILE(METATILE_General_TallGrass) | PACK_ELEVATION(3);
        return PACK_METATILE(first + ((detail & 15) < 4 ? detail & 3 : 0)) | PACK_ELEVATION(3);
    }
    if (AtlasWorld_Generation()>=7 && !clearCover && c->elevation<186
     && c->landform!=ATLAS_COAST && c->landform!=ATLAS_ROCK_COAST && c->landform!=ATLAS_SINKHOLE && c->landform!=ATLAS_CANYON && c->landform!=ATLAS_BACKSWAMP && c->landform!=ATLAS_LEVEE
     && (c->biome==ATLAS_FOREST || c->biome==ATLAS_JUNGLE || c->biome==ATLAS_TAIGA))
    {
        unsigned density=c->biome==ATLAS_JUNGLE?75:c->biome==ATLAS_FOREST?55:40;
        // Keep the existing raised terrain proposal decisions byte-exact.
        // A rejected legacy low-hill crown may otherwise conceal a real
        // grade/cliff, whereas ordinary plain crowns never own relief.
        u16 grove=(AtlasWorld_Generation()>=54 && c->landform==ATLAS_PLAIN
            && c->elevation>=123 && c->valley==255)
            ?AtlasCanopy54_At(gAtlasWorldSeed,x,y,density)
            :c->landform==ATLAS_PLAIN?GroveFloorCapped(x,y,density,75):GroveFloor(x,y,density);
        if(grove)return grove;
    }
    variant = (detail & 15) < 4 ? detail & 3 : 0;
    id = ATLAS_NATURE_GRASS_FIRST + variant;
    if (c->biome == ATLAS_TUNDRA && ecotone != 0) id = ATLAS_NATURE_SNOW_FIRST + variant;
    else if (ecotone != 0 && (c->landform==ATLAS_DUNE || c->landform==ATLAS_DUNE_CREST || c->biome == ATLAS_DESERT || (c->landform == ATLAS_COAST && c->biome != ATLAS_WETLAND))) id = ATLAS_NATURE_SAND_FIRST + variant;
    else if (!clearCover && (c->biome == ATLAS_JUNGLE || c->biome == ATLAS_FOREST || c->biome == ATLAS_TAIGA || c->biome == ATLAS_GRASSLAND))
    {
        s32 threshold = c->biome == ATLAS_JUNGLE ? 125 : c->biome == ATLAS_TAIGA ? 165 : c->biome == ATLAS_FOREST ? 145 : 160;
        if (AtlasWorld_Generation()>=54) AtlasBiomeFringe54_TallThreshold(c,&threshold);
        if (TallCover(x, y, threshold, detail)) id = METATILE_General_TallGrass;
    }
    else if (!clearCover && c->biome == ATLAS_WETLAND && c->landform!=ATLAS_LEVEE)
    {
        // The renderer still reserves the last eligible cell for roots.
        if (MarshCover(x, y, detail))
            id = ATLAS_NATURE_MARSH_GRASS;
    }
    else if (ecotone != 0 && !clearCover && c->biome == ATLAS_SAVANNA)
    {
        if (Noise(x,y,6)<85) id=ATLAS_NATURE_SAND_FIRST+variant;
        else if (AtlasWorld_Generation()>=54)
        {
            s32 threshold;
            if (AtlasBiomeFringe54_TallThreshold(c,&threshold) && TallCover(x,y,threshold,detail))
                id=METATILE_General_TallGrass;
        }
    }

    // Reuse native pass-floor details on sparse, walkable high ground. Preserve tall
    // grass, sand, water and every collision/elevation bit; no new sampler.
    if (c->elevation>=175 && ((detail>>16)&63)==0
     && ((id>=ATLAS_NATURE_GRASS_FIRST && id<ATLAS_NATURE_GRASS_FIRST+4)
      || (id>=ATLAS_NATURE_SNOW_FIRST && id<ATLAS_NATURE_SNOW_FIRST+4)))
        id=ATLAS_NATURE_PASS_FIRST+(c->biome==ATLAS_TUNDRA && ecotone!=0)+(((detail>>22)&1)<<1);

    /* Small understory clumps share the existing cover field. Preserve grove
     * footprints, tall grass, mountain approaches and every collision bit. */
    if(!clearCover && c->elevation<175 && c->temperature>=85
     && id>=ATLAS_NATURE_GRASS_FIRST && id<ATLAS_NATURE_GRASS_FIRST+4)
    {
        bool8 nativeUnder=c->moisture>=132 && (c->biome==ATLAS_FOREST || c->biome==ATLAS_JUNGLE);
        if (nativeUnder || (AtlasWorld_Generation()>=54 && c->biome==ATLAS_GRASSLAND
                        && c->moisture>=120 && c->moisture<=132 && AtlasBiomeFringe54_Eligible(c)))
        {
            unsigned regional=Noise(x,y,6),threshold=nativeUnder?(regional>=96?4u:1u):0u;
            if (AtlasWorld_Generation()>=54) AtlasBiomeFringe54_ShrubThreshold(c,regional,&threshold);
            if (((detail>>8)&31)<threshold) id=ATLAS_UNDERGROWTH_FIRST+((detail>>13)&1);
        }
    }

    if (!clearCover && c->elevation<175 && c->temperature>=85 && c->moisture>=100
     && id>=ATLAS_NATURE_GRASS_FIRST && id<ATLAS_NATURE_GRASS_FIRST+4
     && ((detail>>16)&31)==0)
    {
        unsigned first=ATLAS_NATURE_FLOWER_FIRST;
        if(c->temperature>=160 && c->moisture>=155)first=ATLAS_WARM_FLOWER_FIRST;
        else if(c->temperature>=150 && c->moisture<155)first=ATLAS_WARM_FLOWER_FIRST+2;
        id=first+((detail>>22)&1);
    }

    return PACK_METATILE(id) | PACK_ELEVATION(3);
}

// The material selector already proved ordinary mountain ownership and
// selected a soil cover. Green shoulders can carry entire native vegetation
// proposals; rocky scree, dry sand, snow and passes carry only their floor.
// No new field, object, sprite or terrain lookup is required here.
u16 AtlasTerrain_BaseTileMaterial49(s32 x,s32 y,const struct AtlasCell *c,bool8 clearCover,u8 material)
{
    if(AtlasWorld_Generation()<49 || material>=4 || c->waterform || c->valley!=255
        || (c->landform!=ATLAS_MOUNTAIN && c->landform!=ATLAS_HILL))
        return BaseTileLegacy(x,y,c,clearCover);
    x=Wrap(x);
    u32 detail=Hash(x,y,0x47524E44);
    unsigned variant=(detail&15)<4?detail&3:0;
    static const u16 first[]={ATLAS_NATURE_GRASS_FIRST,ATLAS_NATURE_SAND_FIRST,
                              ATLAS_ROCK_FLOOR_FIRST,ATLAS_NATURE_SNOW_FIRST};
    u16 floor=PACK_METATILE(first[material]+variant)|PACK_ELEVATION(3);
    if(material!=0 || clearCover)return floor;

    bool8 woods=(c->biome==ATLAS_FOREST || c->biome==ATLAS_JUNGLE || c->biome==ATLAS_TAIGA);
    if(woods && c->temperature>=45 && c->moisture>=90)
    {
        // Preserve the released raised-terrain density field. Only plain
        // and verified dry green coast owners gain new stand clustering;
        // raised hill/cliff and cave stencils remain untouched.
        unsigned density=c->biome==ATLAS_JUNGLE?65:c->biome==ATLAS_FOREST?55:40;
        unsigned regional=Noise(x,y,6);
        if(regional<104)density/=3;
        else if(regional>=152)density+=10;
        u16 grove=GroveFloor(x,y,density);
        if(grove)return grove;
    }
    if(c->moisture>=100 && c->temperature>=45 && (woods || c->biome==ATLAS_GRASSLAND))
    {
        s32 threshold=c->biome==ATLAS_JUNGLE?137:c->biome==ATLAS_FOREST?150:
                      c->biome==ATLAS_TAIGA?165:172;
        if(TallCover(x,y,threshold,detail))return PACK_METATILE(METATILE_General_TallGrass)|PACK_ELEVATION(3);
        // Native low shrubs cluster in the humid understory, leaving
        // grassy approach lanes open without inventing solid obstacles.
        if((c->biome==ATLAS_FOREST || c->biome==ATLAS_JUNGLE)
            && c->temperature>=85 && c->moisture>=132
            && ((detail>>8)&31)<(Noise(x,y,6)>=96?4u:1u))
            return PACK_METATILE(ATLAS_UNDERGROWTH_FIRST+((detail>>13)&1))|PACK_ELEVATION(3);
    }
    return floor;
}

u16 AtlasTerrain_BaseTile(s32 x,s32 y,const struct AtlasCell *c,bool8 clearCover)
{
    if(AtlasWorld_Generation()>=49 && !c->waterform && c->valley==255
        && (c->landform==ATLAS_HILL || c->landform==ATLAS_MOUNTAIN))
    {
        u8 surface;
        bool8 ordinary;
        u8 relief=AtlasMountain_ProfileArt48(x,y,c,&surface,&ordinary);
        u8 material=AtlasMountainCover49_Select(c,surface,relief,ordinary,AtlasTerrain_ScreeNoise(x,y));
        if(material!=ATLAS_COVER49_KEEP)
            return AtlasTerrain_BaseTileMaterial49(x,y,c,clearCover || (relief&0x80)
                || !(relief&0x70) || (relief&0x70)>0x20,material);
    }
    return BaseTileLegacy(x,y,c,clearCover);
}
u16 AtlasTerrain_Tile(s32 x, s32 y)
{
    struct AtlasCell c;
    AtlasTerrain_Sample(x, y, &c);
    return AtlasTiles_At(x, y, &c);
}
bool8 AtlasTerrain_Fill(u16 *map, s32 width, s32 height, s32 chunkX, s32 chunkY)
{
    s32 y, bx, by;
    if (!map || width != 35 || height != 34
        || chunkX < -ATLAS_WORLD_WIDTH / 20 || chunkX >= ATLAS_WORLD_WIDTH / 20
        || chunkY < -ATLAS_WORLD_HALF_HEIGHT / 20 || chunkY >= ATLAS_WORLD_HALF_HEIGHT / 20)
        return FALSE;
    bx = chunkX * 20 - 7; by = chunkY * 20 - 7;
    for (y = 0; y < height; y++)
        AtlasTiles_FillRow(map + y * width, bx, by + y, width);
    return TRUE;
}
/* New games only. Follow the sampled channel to its actual eastern bank.
 * Width estimates and chunk snapping can leave the water off screen. Keep
 * the original landing search for old worlds, repairs and difficult seeds. */
static bool8 TryRiverLanding(s32 center, s32 y, s32 *x)
{
    struct AtlasCell cell;
    s32 wet = 0, dry = 16, dx, dy, shore;

    if (y < -ATLAS_WORLD_HALF_HEIGHT + 5 || y >= ATLAS_WORLD_HALF_HEIGHT - 5)
        return FALSE;
    AtlasTerrain_Sample(center, y, &cell);
    if (cell.waterform != ATLAS_RIVER || cell.temperature < 85)
        return FALSE;

    // Bracket a wet-to-dry transition, even on a diagonal or flared reach.
    for (; dry <= 256; dry *= 2)
    {
        AtlasTerrain_Sample(Wrap(center + dry), y, &cell);
        if (cell.waterform != ATLAS_RIVER)
            break;
        wet = dry;
    }
    if (dry > 256)
        return FALSE;
    while (dry - wet > 1)
    {
        s32 mid = (dry + wet) / 2;
        AtlasTerrain_Sample(Wrap(center + mid), y, &cell);
        if (cell.waterform == ATLAS_RIVER)
            wet = mid;
        else
            dry = mid;
    }

    // Leave two columns of river in the 15-tile view. Reject thin slivers.
    shore = Wrap(center + wet);
    AtlasTerrain_Sample(Wrap(shore - 1), y, &cell);
    if (cell.waterform != ATLAS_RIVER)
        return FALSE;
    // A rounded river endpoint may touch the landing row at a single
    // one-tile inlet. Require a continuous bank in the starting view.
    // Reject only this candidate, leaving the actual watercourse intact.
    if (AtlasWorld_Generation() >= 31)
    {
        for (dy = -2; dy <= 2; dy++)
        {
            if (!dy) continue;
            AtlasTerrain_Sample(Wrap(shore - 1), y + dy, &cell);
            if (cell.waterform != ATLAS_RIVER) return FALSE;
            if (dy == -1 || dy == 1)
            {
                AtlasTerrain_Sample(shore, y + dy, &cell);
                if (cell.waterform != ATLAS_RIVER) return FALSE;
            }
        }
    }
    center = Wrap(shore + 6);
    AtlasTerrain_Sample(center, y, &cell);
    if (cell.waterform != ATLAS_DRY || cell.temperature < 85 || cell.elevation > 185)
        return FALSE;
    // A clear path to the water, a full 9x9 clearing and an exit to the east.
    for (dx = -5; dx <= 25; dx++)
        if (AtlasTerrain_Tile(Wrap(center + dx), y) & 0x0C00)
            return FALSE;
    for (dy = -4; dy <= 4; dy++)
    {
        if (!dy)
            continue;
        for (dx = -4; dx <= 4; dx++)
            if (AtlasTerrain_Tile(Wrap(center + dx), y + dy) & 0x0C00)
                return FALSE;
    }
    *x = center;
    return TRUE;
}

// TryRiverLanding has already checked steps 1..25. A two-chunk
// destination gives the player a second clearing without carving terrain.
static bool8 HasOpeningRoute(s32 x, s32 y)
{
    const s32 distance = 2 * ATLAS_CHUNK_SIZE;
    for (s32 dx = 26; dx <= distance + 1; dx++)
        if (AtlasTerrain_Tile(Wrap(x + dx), y) & 0x0C00)
            return FALSE;
    for (s32 dx = distance - 1; dx <= distance + 1; dx++)
        for (s32 dy = -1; dy <= 1; dy += 2)
            if (AtlasTerrain_Tile(Wrap(x + dx), y + dy) & 0x0C00)
                return FALSE;
    return TRUE;
}

bool8 AtlasTerrain_FindNewGameSpawn(s32 *x, s32 *y)
{
    if (!x || !y)
        return FALSE;
    if (gAtlasPlanReady && AtlasWorld_Generation() >= 27)
    {
        u16 start = Hash(0, 0, 123) % ATLAS_PLAN_COUNT;
        unsigned i, attempts = 0, banks = 0;
        s32 firstX = 0, firstY = 0;
        for (i = 0; i < ATLAS_PLAN_COUNT && attempts < 24; i++)
        {
            u16 node = (start + i) % ATLAS_PLAN_COUNT;
            const struct AtlasPlanNode *p = &gAtlasPlan[node];
            s32 wx, wy;
            u16 level;
            if (p->height < ATLAS_PLAN_SEA || p->runoff < 600 || p->runoff > 6000
                || p->parent >= ATLAS_PLAN_COUNT || p->parent == node)
                continue;
            attempts++;
            AtlasWater_Point(node, 2, &wx, &wy, &level);
            s32 bankX;
            if (!TryRiverLanding(Wrap(wx), wy, &bankX))
                continue;
            if (AtlasWorld_Generation() < 32 || HasOpeningRoute(bankX, wy))
            {
                *x = bankX;
                *y = wy;
                return TRUE;
            }
            // Keep the original safe bank and the existing 24-reach limit.
            // Test at most two more full routes during synchronous setup.
            if (banks++ == 0)
            {
                firstX = bankX;
                firstY = wy;
            }
            if (banks == 3)
                break;
        }
        if (banks)
        {
            *x = firstX;
            *y = firstY;
            return TRUE;
        }
    }
    return AtlasTerrain_FindSpawn(x, y);
}

bool8 AtlasTerrain_FindSpawn(s32 *x, s32 *y)
{
    s32 i, dx, dy, wx, wy;
    if (!x || !y) return FALSE;
    /* Prefer existing riverbanks so the new geography can be inspected on foot. */
    if (gAtlasPlanReady)
    {
        /* Normalize the seed offset before adding i: u32 wrap would skip nodes.
         * The bounded index is a full permutation of the 96x48 plan. */
        u16 start = Hash(0,0,123) % ATLAS_PLAN_COUNT;
        for (i = 0; i < ATLAS_PLAN_COUNT; i++)
        {
            u16 node = (i + start) % ATLAS_PLAN_COUNT;
            u16 width, level; s32 ax,ay,bx,by;
            if (gAtlasPlan[node].height < ATLAS_PLAN_SEA || gAtlasPlan[node].runoff < 600 || gAtlasPlan[node].runoff > 6000) continue;
            /* AtlasWater_Point reads the parent node; skip malformed plan links. */
            if (gAtlasPlan[node].parent >= ATLAS_PLAN_COUNT) continue;
            width = 24 + gAtlasPlan[node].runoff / 128; if (width > 400) width = 400;
            AtlasWater_Point(node,1,&ax,&ay,&level); AtlasWater_Point(node,3,&bx,&by,&level);
            {
                struct AtlasCell cell; bool8 safe = TRUE;
                AtlasWater_Point(node,2,&wx,&wy,&level);
                if (bx - ax > by - ay && bx - ax > ay - by) wy += (width + 6);
                else if (ax - bx > by - ay && ax - bx > ay - by) wy += (width + 6);
                else wx += (width + 6);
                wx = Wrap(wx); wx = AtlasTerrain_FloorDiv(wx,20)*20+10; wy = AtlasTerrain_FloorDiv(wy,20)*20+10;
                AtlasTerrain_Sample(wx,wy,&cell);
                if (cell.temperature < 85 || cell.waterform != ATLAS_DRY || cell.elevation > 185) continue;
                for (dy=-4;dy<=4&&safe;dy++)for(dx=-4;dx<=4;dx++)
                    if(AtlasTerrain_Tile(wx+dx,wy+dy)&0xC00){safe=FALSE;break;}
                for(dx=0;dx<=25&&safe;dx++)if(AtlasTerrain_Tile(wx+dx,wy)&0xC00)safe=FALSE;
                if(safe){*x=wx;*y=wy;return TRUE;}
            }
        }
    }
    for (i = 0; i < 4096; i++)
    {
        struct AtlasCell cell;
        bool8 safe = TRUE;
        wx = 33453850 + (i % 64) * 223; wy = 4307290 + (i / 64) * 197;
        AtlasTerrain_Sample(wx, wy, &cell);
        if (cell.biome == ATLAS_OCEAN || cell.biome == ATLAS_DESERT || cell.landform == ATLAS_MOUNTAIN) continue;
        for (dy = -4; dy <= 4 && safe; dy++)
            for (dx = -4; dx <= 4; dx++)
                if (AtlasTerrain_Tile(wx + dx, wy + dy) & 0x0C00) { safe = FALSE; break; }
        if (safe) { *x = wx; *y = wy; return TRUE; }
    }
    /* Global fallback surveys real land; no artificial starting terrain. */
    for (i = 0; i < 4096; i++)
    {
        wx = (s32)(Hash(i, 0, 99) % ATLAS_WORLD_WIDTH);
        wy = (s32)(Hash(i, 1, 99) % (2u * ATLAS_WORLD_HALF_HEIGHT)) - ATLAS_WORLD_HALF_HEIGHT;
        {
            bool8 safe = TRUE;
            for (dy = -4; dy <= 4 && safe; dy++)
                for (dx = -4; dx <= 4; dx++)
                    if (AtlasTerrain_Tile(wx + dx, wy + dy) & 0x0C00) { safe = FALSE; break; }
            if (safe) { *x = wx; *y = wy; return TRUE; }
        }
    }
    return FALSE;
}

/* Terrain revisions can cover an old standing tile with a new small channel.
 * Reject wet candidates with one sample instead of compiling nine neighbors. */
bool8 AtlasTerrain_RepairLanding(s32 *x,s32 *y)
{
    s32 dx,dy,r,baseX; s64 yy; struct AtlasCell c;
    if(!x || !y)return FALSE;
    if(!(AtlasTerrain_Tile(*x,*y)&0xC00))return TRUE;
    /* Normalize before adding the search offset: saved x may be extreme. */
    baseX=Wrap(*x);
    for(r=1;r<=32;r++)for(dy=-r;dy<=r;dy++)for(dx=-r;dx<=r;dx++)
    {
        if(dx!=-r && dx!=r && dy!=-r && dy!=r)continue;
        /* Widen before addition; a malformed old latitude must not overflow. */
        yy=(s64)*y+dy;
        if(yy<=-ATLAS_WORLD_HALF_HEIGHT || yy>=ATLAS_WORLD_HALF_HEIGHT)continue;
        AtlasTerrain_Sample(baseX+dx,(s32)yy,&c);
        if(c.waterform || (AtlasTerrain_Tile(baseX+dx,(s32)yy)&0xC00))continue;
        *x=Wrap(baseX+dx);*y=(s32)yy;return TRUE;
    }
    /* An isthmus can disappear into connected water on both sides. Prefer a
     * verified spawn over leaving an older save immobilized inside that water. */
    return AtlasTerrain_FindSpawn(x,y);
}

// Called after grades have claimed their quarters. Keep a full plain
// neighborhood, except for sand that directly adjoins the sea.
bool8 AtlasFoliage_Regional(s32 x, s32 y, u16 id, const u16 cells[9], u16 out[4])
{
    unsigned material = AtlasSlope_Material(id);
    if (!material || material >= 4 || AtlasWorld_Generation() < 32
        || (cells[4] & 143) != (material << 2)) return FALSE;
    if ((u32)x >= ATLAS_WORLD_WIDTH) x = Wrap(x);
    u32 detail = Hash(x,y,0xD730B465u);
    if ((detail & 31) >= 5) return FALSE;
    u32 patch = Hash(x >> 2, (u32)y >> 2, 0x21AB6B91u);
    if ((patch & 3) < 2 && (detail & 31)) return FALSE;

    unsigned kind = material;
    if (material == 1 && (cells[4] >> 8) < 128) kind = 0;
    for (int i = 0; i < 9; i++)
    {
        if (material == 1 && (cells[i] & 3) == ATLAS_SEA)
            kind = 0;
        else if ((cells[i] ^ cells[4]) & 255)
            return FALSE;
    }
    unsigned row = (detail >> 7) & 2;
    unsigned flip = (detail >> 6) & 1;
    out[0] = out[1] = out[2] = out[3] = 0;
    for (unsigned q = 0; q < 2; q++)
        out[row+q] = gAtlasRegionalWords[2*kind + (q ^ flip)] ^ (flip << 10);
    return TRUE;
}
