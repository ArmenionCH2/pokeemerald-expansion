#include "global.h"
#include "atlas_world.h"
#include "atlas_plan.h"
#include "atlas_water.h"
#include "atlas_geo.h"
#include "atlas_cave.h"
#include "atlas_place.h"
#include "atlas_tiles.h"
#include "atlas_swim.h"
#include "atlas_hydraulic.h"
#include "atlas_climb.h"
#include "atlas_ford.h"
#include "atlas_region.h"
#include "atlas_vegetation.h"
#include "atlas_volcano.h"
#include "atlas_dune.h"
#include "atlas_mesa.h"
#include "atlas_karst.h"
#include "atlas_bed_geometry.h"

EWRAM_DATA struct AtlasGeoResult gAtlasGeoResult = {0};
EWRAM_DATA u8 gAtlasGeoStatus = 0;
EWRAM_DATA static u16 sNext[ATLAS_GEO_COUNT] = {0}, sVisited = 0, sNode = 0, sLastLand = 0, sTrial = 0;
EWRAM_DATA static u16 sWork=0;
EWRAM_DATA static u16 sGeneration = 0;
EWRAM_DATA static u8 sType = 0, sPhase = 0, sDirection = 0, sCheck = 0, sAttempt = 0;
EWRAM_DATA static s32 sCX = 0, sCY = 0, sWX = 0, sWY = 0, sDX = 0, sDY = 0, sLX = 0, sLY = 0;
EWRAM_DATA static s32 sCornerX = 0, sCornerY = 0;
EWRAM_DATA static s32 sMouthDX = 0, sMouthDY = 0;
EWRAM_DATA static u32 sSeed = 0;
EWRAM_DATA static bool8 sInitialized = 0;
EWRAM_DATA static u8 sSceneAt = 0, sSceneWalls = 0, sSceneTarget = 0;
static s32 Abs(s32 n){return n<0?-n:n;}
static s32 Wrap(s32 x){x%=ATLAS_WORLD_WIDTH;return x<0?x+ATLAS_WORLD_WIDTH:x;}
static bool8 SwimTarget(void){return sType==ATLAS_GEO_SWIM || sType==ATLAS_GEO_SWIM_NS;}
// Offsets increase east or south. Wrap only when sampling longitude.
static s32 CrossingX(s32 offset){return sCX + (sType==ATLAS_GEO_SWIM_NS ? 0 : offset);}
static s32 CrossingY(s32 offset){return sCY + (sType==ATLAS_GEO_SWIM_NS ? offset : 0);}
static bool8 CascadeTarget(void){return sType==ATLAS_GEO_WATERFALL || sType==ATLAS_GEO_RAPIDS;}
static bool8 SmallFallTarget(void){return sType==ATLAS_GEO_WATERFALL && AtlasWorld_Generation()==41;}
static bool8 ElevatedFallTarget(void){return sType==ATLAS_GEO_ELEVATED_WATERFALL;}
static bool8 PolishedFallTarget(void){return ElevatedFallTarget() && AtlasWorld_Generation()>=44;}
static bool8 GorgeTarget(void){return sType==ATLAS_GEO_GORGE;}
static bool8 TrenchTarget(void){return sType==ATLAS_GEO_DEEP_TRENCH;}

/* A prepared gorge descriptor is canonical and cannot cross a bucket seam.
 * The two vectors describe its actual axial direction; inspect the shared
 * physical field rather than assuming every headwater flows due south. */
static void GorgePoint(s32 across,s32 along,s32 *x,s32 *y)
{
    s32 span=Abs(sDX)>Abs(sDY)?Abs(sDX):Abs(sDY);
    s32 nx=sDY*across+sDX*along,ny=-sDX*across+sDY*along;
    *x=sCX+(nx+(nx<0?-span/2:span/2))/span;
    *y=sCY+(ny+(ny<0?-span/2:span/2))/span;
}
static bool8 GroveTarget(void){return sType==ATLAS_GEO_GROVE || sType==ATLAS_GEO_TAIGA;}
static bool8 HillsTarget(void){return sType==ATLAS_GEO_LOW_HILLS || sType==ATLAS_GEO_WOODED_HILLS;}
static bool8 BloomTarget(void){return sType>=ATLAS_GEO_BLOOMS && sType<=ATLAS_GEO_GOLD_BLOOMS;}
static bool8 WetPlain(void){return sType==ATLAS_GEO_BACKSWAMP || sType==ATLAS_GEO_LEVEE;}
static bool8 MouthTarget(void){return sType==ATLAS_GEO_MOUTH || sType==ATLAS_GEO_ESTUARY;}
static bool8 ReliefTarget(void){return sType==ATLAS_GEO_MOUNTAIN || sType==ATLAS_GEO_RIDGE || sType==ATLAS_GEO_FOOTHILLS;}
static bool8 Sand(const struct AtlasCell *c)
{
    return !c->waterform && c->biome!=ATLAS_TUNDRA
        && (c->biome==ATLAS_DESERT || (c->landform==ATLAS_COAST && c->biome!=ATLAS_WETLAND));
}
static bool8 Green(const struct AtlasCell *c)
{
    return !c->waterform && c->elevation<175 && c->biome!=ATLAS_TUNDRA && !Sand(c);
}
static bool8 CornerTarget(void){return sType>=ATLAS_GEO_SAND_CORNER && sType<=ATLAS_GEO_SNOW_CORNER;}
static u16 CornerFirst(void){return sType==ATLAS_GEO_ROCK_CORNER?ATLAS_ROCK_NOTCH_FIRST:sType==ATLAS_GEO_SNOW_CORNER?ATLAS_SNOW_NOTCH_FIRST:ATLAS_SAND_NOTCH_FIRST;}
static bool8 SandBoundary(void){return sType==ATLAS_GEO_SAND_EDGE || sType==ATLAS_GEO_SAND_CORNER;}
static bool8 GroundBoundary(void)
{return SandBoundary() || sType==ATLAS_GEO_ROCK_CORNER || sType==ATLAS_GEO_SNOW_CORNER || sType==ATLAS_GEO_ROCK_EDGE || sType==ATLAS_GEO_SNOW_EDGE || sType==ATLAS_GEO_ROCK_SAND || sType==ATLAS_GEO_ROCK_SNOW;}
static bool8 BoundaryMaterial(s32 x,s32 y,const struct AtlasCell *c)
{
    if(SandBoundary() && AtlasWorld_Generation()<36)return Sand(c);
    if(c->waterform)return FALSE;
    u16 id=AtlasTerrain_BaseTile(x,y,c,TRUE)&1023;
    unsigned first=SandBoundary()?ATLAS_NATURE_SAND_FIRST
        :(sType==ATLAS_GEO_ROCK_CORNER || sType==ATLAS_GEO_ROCK_EDGE || sType==ATLAS_GEO_ROCK_SAND || sType==ATLAS_GEO_ROCK_SNOW)?ATLAS_ROCK_FLOOR_FIRST:ATLAS_NATURE_SNOW_FIRST;
    return id>=first && id<first+4;
}
static bool8 BoundaryGreen(s32 x,s32 y,const struct AtlasCell *c)
{
    if(SandBoundary() && AtlasWorld_Generation()<36)return Green(c);
    if(c->waterform)return FALSE;
    u16 id=AtlasTerrain_BaseTile(x,y,c,TRUE)&1023;
    if(sType==ATLAS_GEO_ROCK_SNOW)return id>=ATLAS_NATURE_SNOW_FIRST && id<ATLAS_NATURE_SNOW_FIRST+4;
    if(sType==ATLAS_GEO_ROCK_SAND)return id>=ATLAS_NATURE_SAND_FIRST && id<ATLAS_NATURE_SAND_FIRST+4;
    return id>=ATLAS_NATURE_GRASS_FIRST && id<ATLAS_NATURE_GRASS_FIRST+4;
}
static void SandDirection(void)
{
    s32 distance=ATLAS_WORLD_WIDTH/ATLAS_PLAN_WIDTH;
    sWX=sCX;sWY=sCY;sDX=sCX;sDY=sCY;
    if(sDirection==0)sDX+=distance;
    if(sDirection==1)sDX-=distance;
    if(sDirection==2)sDY+=distance;
    if(sDirection==3)sDY-=distance;
    sTrial=0;sPhase=sDirection<4?21:0;
}
static void CornerNext(void)
{
    /* Follow the prepared snowline one tile at a time. Only inspect a new
     * camera when the straight boundary shifts; stop after 128 tiles each way. */
    if(sType==ATLAS_GEO_SNOW_CORNER && sTrial<256)
    {
        sTrial++;
        s32 along=sTrial<=128?sTrial:-(s32)(sTrial-128);
        s32 nx=sDirection==0?1:sDirection==1?-1:0;
        s32 ny=sDirection==2?1:sDirection==3?-1:0;
        sWX=sCornerX+(ny?along:0);sWY=sCornerY+(nx?along:0);
        sDX=sWX+nx;sDY=sWY+ny;sPhase=47;return;
    }
    if(++sDirection<4)SandDirection();else sPhase=0;
}
static bool8 Warm(s32 x,s32 y)
{
    u8 i;
    for(i=0;i<8;i++)if(AtlasWater_Prewarm(x,y))return TRUE;
    return FALSE;
}
static bool8 ReadyPoint(s32 x,s32 y)
{
    return Warm(x-1,y-1) && Warm(x+1,y-1) && Warm(x-1,y+1) && Warm(x+1,y+1);
}
/* Small deterministic path witness for the natural gorge inspector.
 * All positions are in the already prepared real channel neighborhood.
 * No extra resident BFS arrays or unbounded native work: projected
 * cardinal/diagonal samples validate at most four physical tiles/call. */
struct GorgeWalkCell {u16 tile,semantic;u8 height,role;};
static u8 GorgeRead(s32 x,s32 y,struct GorgeWalkCell *out)
{
    if(!ReadyPoint(x,y))return 0;
    struct AtlasCell c;u16 floor;
    AtlasTerrain_Sample(x,y,&c);
    out->tile=AtlasTerrain_Tile(x,y);
    out->semantic=AtlasTiles_Describe(x,y,&floor);
    out->height=c.elevation;out->role=c.landform;
    return c.waterform||(out->tile&0xc00)?2:1;
}
static bool8 GorgeEdge(const struct GorgeWalkCell *a,const struct GorgeWalkCell *b,s32 dy,u8 *grade)
{
    if(Abs((s32)b->height-a->height)>3)return FALSE;
    if(b->height>a->height && (a->role==ATLAS_GORGE_RAMP || b->role==ATLAS_GORGE_RAMP)
        && AtlasClimb_Grade(a->tile,b->tile,a->semantic,b->semantic,dy)>0)
        *grade=1;
    return TRUE;
}
static u8 GorgeWalkStep(s32 ax,s32 ay,s32 bx,s32 by,struct GorgeWalkCell *end,u8 *grade)
{
    struct GorgeWalkCell a;
    u8 status=GorgeRead(ax,ay,&a);if(status!=1)return status;
    status=GorgeRead(bx,by,end);if(status!=1)return status;
    s32 dx=bx-ax,dy=by-ay;
    if(Abs(dx)>1||Abs(dy)>1)return 2;
    if(!dx||!dy)return GorgeEdge(&a,end,dy,grade)?1:2;
    // A rounded projection can move diagonally. Test the two actual
    // cardinal routes and prefer one with verified native uphill grade.
    bool8 valid=FALSE;
    for(unsigned i=0;i<2;i++){
        s32 mx=i?ax:bx,my=i?by:ay;
        struct GorgeWalkCell mid;
        status=GorgeRead(mx,my,&mid);if(!status)return 0;
        if(status!=1)continue;
        u8 climbed=0;
        if(GorgeEdge(&a,&mid,my-ay,&climbed)
            && GorgeEdge(&mid,end,by-my,&climbed))
        {
            valid=TRUE;
            if(climbed){*grade=1;return 1;}
        }
    }
    return valid?1:2;
}
static const s8 sGorgeLandingOffsets[]={-8,8,-6,6,-12,12};

static bool8 Wet(s32 x,s32 y)
{
    struct AtlasCell c;
    AtlasTerrain_Sample(x,y,&c);
    return c.waterform==(sType==ATLAS_GEO_LAKE?ATLAS_LAKE:(sType==ATLAS_GEO_RIVER || sType==ATLAS_GEO_VALLEY || sType==ATLAS_GEO_FLOODPLAIN || sType==ATLAS_GEO_CANYON || sType==ATLAS_GEO_CREEK || sType==ATLAS_GEO_DISTRIBUTARY || MouthTarget() || sType==ATLAS_GEO_TRIBUTARY)?ATLAS_RIVER:ATLAS_SEA);
}
static void Direction(void)
{
    s32 distance = (sType==ATLAS_GEO_RIVER || sType==ATLAS_GEO_VALLEY || sType==ATLAS_GEO_FLOODPLAIN || sType==ATLAS_GEO_CANYON || sType==ATLAS_GEO_CREEK || sType==ATLAS_GEO_DISTRIBUTARY || MouthTarget() || sType==ATLAS_GEO_TRIBUTARY)?512:ATLAS_WORLD_WIDTH/ATLAS_PLAN_WIDTH;
    if(MouthTarget())sTrial=0;
    sDX=sCX;sDY=sCY;sWX=sCX;sWY=sCY;
    if(sDirection==0)sDX+=distance;
    if(sDirection==1)sDX-=distance;
    if(sDirection==2)sDY+=distance;
    if(sDirection==3)sDY-=distance;
    sPhase=2;
}
void AtlasGeo_Begin(u8 type)
{
    if(!sInitialized || sSeed!=gAtlasWorldSeed || sGeneration!=AtlasWorld_Generation())
    {
        u8 i;
        for(i=0;i<ATLAS_GEO_COUNT;i++)sNext[i]=ATLAS_PLAN_WIDTH*(ATLAS_PLAN_HEIGHT/2)+(gAtlasWorldSeed%ATLAS_PLAN_WIDTH)+i*13;
        /* Start the rare-feature survey near the equator, where the nominal
         * atlas origin lies, rather than inheriting menu-ID dependent latitude. */
        sNext[ATLAS_GEO_ELEVATED_WATERFALL]=ATLAS_PLAN_WIDTH*(ATLAS_PLAN_HEIGHT/2-2)
            +gAtlasWorldSeed%ATLAS_PLAN_WIDTH;
        sNext[ATLAS_GEO_DEEP_TRENCH]=ATLAS_PLAN_WIDTH*(ATLAS_PLAN_HEIGHT/2)
            +gAtlasWorldSeed%ATLAS_PLAN_WIDTH;
        sLastLand=0;sSeed=gAtlasWorldSeed;sGeneration=AtlasWorld_Generation();sInitialized=TRUE;
    }
    sType=type;sPhase=0;sVisited=0;sDirection=0;sWork=0;
    gAtlasGeoStatus=type<ATLAS_GEO_COUNT && type!=ATLAS_GEO_RETURN?0:3;
    if(TrenchTarget() && AtlasWorld_Generation()<47)gAtlasGeoStatus=3;
    if(ElevatedFallTarget() && AtlasWorld_Generation()<43)gAtlasGeoStatus=3;
    if(type==ATLAS_GEO_GORGE && AtlasWorld_Generation()<42)gAtlasGeoStatus=3;
    if(type==ATLAS_GEO_FORD && AtlasWorld_Generation()<32)gAtlasGeoStatus=3;
    if(type==ATLAS_GEO_CAVE && AtlasWorld_Generation()<30)gAtlasGeoStatus=3;
    if(type==ATLAS_GEO_PASS && AtlasWorld_Generation()<29)gAtlasGeoStatus=3;
    if(CascadeTarget() && AtlasWorld_Generation()<28)gAtlasGeoStatus=3;
    if((type==ATLAS_GEO_LOW_HILLS || type==ATLAS_GEO_WOODED_HILLS) && AtlasWorld_Generation()<27)gAtlasGeoStatus=3;
    if(type==ATLAS_GEO_DISTRIBUTARY && AtlasWorld_Generation()<26)gAtlasGeoStatus=3;
    if(WetPlain() && AtlasWorld_Generation()<25)gAtlasGeoStatus=3;
    if(type==ATLAS_GEO_CANYON && AtlasWorld_Generation()<24)gAtlasGeoStatus=3;
    if(type==ATLAS_GEO_SINKHOLE && AtlasWorld_Generation()<23)gAtlasGeoStatus=3;
    if(type==ATLAS_GEO_SEA_CLIFF && AtlasWorld_Generation()<22)gAtlasGeoStatus=3;
    if(type==ATLAS_GEO_HEADWATER && AtlasWorld_Generation()<21)gAtlasGeoStatus=3;
    if(type==ATLAS_GEO_MESA && AtlasWorld_Generation()<20)gAtlasGeoStatus=3;
    if((type==ATLAS_GEO_ROCK_CORNER || type==ATLAS_GEO_ROCK_EDGE || type==ATLAS_GEO_ROCK_SAND || type==ATLAS_GEO_ROCK_SNOW) && AtlasWorld_Generation()<14)gAtlasGeoStatus=3;
    if(type==ATLAS_GEO_DUNES && AtlasWorld_Generation()<19)gAtlasGeoStatus=3;
    if(type==ATLAS_GEO_CREEK && AtlasWorld_Generation()<18)gAtlasGeoStatus=3;
    if(type==ATLAS_GEO_FLOODPLAIN && AtlasWorld_Generation()<17)gAtlasGeoStatus=3;
    if(type==ATLAS_GEO_ESTUARY && AtlasWorld_Generation()<15)gAtlasGeoStatus=3;
    if (type==ATLAS_GEO_VOLCANO && AtlasWorld_Generation()<13) gAtlasGeoStatus=3;
    if (GroveTarget() && AtlasWorld_Generation()<7) gAtlasGeoStatus=3;
    if (type==ATLAS_GEO_ISLAND && AtlasWorld_Generation()<12) gAtlasGeoStatus=3;
}
static bool8 Candidate(u16 id)
{
    struct AtlasPlanNode *n=&gAtlasPlan[id];
    if(sType==ATLAS_GEO_PASS || sType==ATLAS_GEO_CAVE)return n->height>=196 && !(n->basin&ATLAS_LAKE_FLAG) && n->runoff<240;
    if(ElevatedFallTarget())
    {
        /* Parent runoff governs child width; the individual child probe
         * checks its true orientation, not the macro river's compass point. */
        return AtlasWater_CreekSource(id) && n->rain>=96 && n->height>=150
            && n->runoff<3072;
    }
    if(GorgeTarget())
        // A high macro source is only a search hint, not a physical claim.
        // Probe real prepared narrow carriers rather than all atlas cells.
        return AtlasWater_CreekSource(id) && n->rain>=96 && n->height>=155;
    if(SmallFallTarget())
        // A two-tile-radius child of a four-to-seven-radius creek is the
        // likely 3--4-cell native curtain. The creek initially branches
        // roughly across its main reach and the child across the creek;
        // prefer the north/south owner before spending time warming sites.
        // Authoritative admission is still the prepared geometry.
        return AtlasWater_CreekSource(id) && n->rain>=96
            && n->runoff>=1024 && n->runoff<3072
            && n->parent%ATLAS_PLAN_WIDTH==id%ATLAS_PLAN_WIDTH;
    if(CascadeTarget())return AtlasWater_Drop(id)==(sType==ATLAS_GEO_WATERFALL ? 2 : 1);
    if(HillsTarget())
    {
        struct AtlasHabitat h;
        s32 y=(id/ATLAS_PLAN_WIDTH)*(2*ATLAS_WORLD_HALF_HEIGHT/(ATLAS_PLAN_HEIGHT-1))-ATLAS_WORLD_HALF_HEIGHT;
        AtlasHabitat_Sample(y,n->height,n->rain,n->humidity,ATLAS_DRY,&h);
        return n->height>=134 && n->height<=155 && !(n->basin&ATLAS_LAKE_FLAG)
            && n->runoff<240 && (h.temperature<=160 || h.moisture>=110)
            && (sType!=ATLAS_GEO_WOODED_HILLS || (h.temperature>=85 && h.moisture>=145));
    }
    if(sType==ATLAS_GEO_DUNES)
    {
        struct AtlasPlanSample plan={n->height,n->rain,n->humidity,n->water,(n->basin&ATLAS_LAKE_FLAG)?1:0};
        s32 x=(u32)(id%ATLAS_PLAN_WIDTH)*ATLAS_WORLD_WIDTH/ATLAS_PLAN_WIDTH;
        s32 y=(id/ATLAS_PLAN_WIDTH)*(2*ATLAS_WORLD_HALF_HEIGHT/(ATLAS_PLAN_HEIGHT-1))-ATLAS_WORLD_HALF_HEIGHT;
        return AtlasDune_Envelope(x,y,&plan)>=64;
    }
    if(sType==ATLAS_GEO_ICE_SHORE)
    {
        struct AtlasHabitat h;
        s32 y=(id/ATLAS_PLAN_WIDTH)*(2*ATLAS_WORLD_HALF_HEIGHT/(ATLAS_PLAN_HEIGHT-1))-ATLAS_WORLD_HALF_HEIGHT;
        AtlasHabitat_Sample(y,ATLAS_PLAN_SEA,n->rain,n->humidity,ATLAS_SEA,&h);
        return n->height>=ATLAS_PLAN_SEA && n->height<145 && h.temperature<65;
    }
    if(BloomTarget())
    {
        struct AtlasHabitat h;s32 y=(id/ATLAS_PLAN_WIDTH)*(2*ATLAS_WORLD_HALF_HEIGHT/(ATLAS_PLAN_HEIGHT-1))-ATLAS_WORLD_HALF_HEIGHT;
        AtlasHabitat_Sample(y,n->height,n->rain,n->humidity,ATLAS_DRY,&h);
        return n->height>=ATLAS_PLAN_SEA && n->height<170 && h.temperature>=145 && h.moisture>=95
            && (sType!=ATLAS_GEO_PURPLE_BLOOMS || (h.temperature>=150 && h.moisture>=145))
            && (sType!=ATLAS_GEO_GOLD_BLOOMS || h.moisture<170);
    }
    if(sType==ATLAS_GEO_DISTRIBUTARY)return AtlasWater_IsEstuary(id);
    if(WetPlain())return n->height>=125 && n->height<=155 && n->rain>=96 && n->humidity>=80
        && n->runoff>=512 && (n->runoff>=600 || AtlasWater_IsSmallRiver(id)) && n->parent<ATLAS_PLAN_COUNT && n->parent!=id;
    if(sType==ATLAS_GEO_CANYON)return n->height>=132 && (n->runoff>=600 || AtlasWater_IsSmallRiver(id)) && n->runoff<=9200 && n->parent<ATLAS_PLAN_COUNT && n->parent!=id;
    if(sType==ATLAS_GEO_CREEK || sType==ATLAS_GEO_HEADWATER || sType==ATLAS_GEO_FORD)return AtlasWater_CreekSource(id);
    if(sType==ATLAS_GEO_FLOODPLAIN)return n->height>=132 && n->height<155
        && n->parent<ATLAS_PLAN_COUNT && n->parent!=id && gAtlasPlan[n->parent].height>=ATLAS_PLAN_SEA
        && (n->runoff>=600 || AtlasWater_IsSmallRiver(id));
    if(sType==ATLAS_GEO_ESTUARY)return AtlasWater_IsEstuary(id);
    if(sType==ATLAS_GEO_VOLCANO){struct AtlasVolcano v;return AtlasVolcano_Site(id,&v);}
    if(sType==ATLAS_GEO_ISLAND)return n->height>=ATLAS_PLAN_SEA && AtlasPlan_IsIsland(n->continent);
    if(sType==ATLAS_GEO_SEA_CLIFF)return n->height>=ATLAS_PLAN_SEA && n->height<136 && !(n->basin&ATLAS_LAKE_FLAG);
    if(sType==ATLAS_GEO_SINKHOLE){struct AtlasKarst karst;return AtlasKarst_Site(id,&karst);}
    if(sType==ATLAS_GEO_MESA){struct AtlasMesa mesa;return AtlasMesa_Site(id,&mesa);}
    if(sType==ATLAS_GEO_ROCK_SAND)
    {struct AtlasVolcano volcano;struct AtlasMesa mesa;return n->height>205 || AtlasVolcano_Site(id,&volcano) || AtlasMesa_Site(id,&mesa);}
    if(sType==ATLAS_GEO_ROCK_CORNER || sType==ATLAS_GEO_ROCK_EDGE || sType==ATLAS_GEO_ROCK_SNOW)
    {struct AtlasVolcano volcano;return n->height>205 || AtlasVolcano_Site(id,&volcano);}
    if(sType==ATLAS_GEO_SNOW_EDGE || sType==ATLAS_GEO_SNOW_CORNER)
    {
        struct AtlasHabitat habitat;
        s32 y=(id/ATLAS_PLAN_WIDTH)*(2*ATLAS_WORLD_HALF_HEIGHT/(ATLAS_PLAN_HEIGHT-1))-ATLAS_WORLD_HALF_HEIGHT;
        AtlasHabitat_Sample(y,n->height,n->rain,n->humidity,ATLAS_DRY,&habitat);
        return n->height>=ATLAS_PLAN_SEA && habitat.temperature<75;
    }
    if (SandBoundary()) return n->height>=121 && n->height<128;
    if (sType==ATLAS_GEO_PLATEAU) return n->height>=170 && n->height<230;
    if (sType>=ATLAS_GEO_FOREST)
    {
        struct AtlasHabitat habitat;
        s32 y=(id/ATLAS_PLAN_WIDTH)*(2*ATLAS_WORLD_HALF_HEIGHT/(ATLAS_PLAN_HEIGHT-1))-ATLAS_WORLD_HALF_HEIGHT;
        if (n->height<ATLAS_PLAN_SEA || n->height>180) return FALSE;
        if (GroveTarget() && n->height>165) return FALSE;
        AtlasHabitat_Sample(y,n->height,n->rain,n->humidity,ATLAS_DRY,&habitat);
        if (sType==ATLAS_GEO_TAIGA) return habitat.temperature>=45 && habitat.temperature<85;
        if (sType==ATLAS_GEO_FOREST || sType==ATLAS_GEO_GROVE) return habitat.temperature>=85 && habitat.moisture>125;
        if (sType==ATLAS_GEO_DESERT) return habitat.temperature>155 && habitat.moisture<105;
        if (sType==ATLAS_GEO_TUNDRA) return habitat.temperature<60;
        return habitat.temperature>75 && habitat.moisture>150 && n->height<140;
    }
    if(sType==ATLAS_GEO_LAND)return n->height>125 && n->height<180 && n->continent && n->continent!=sLastLand;
    if(sType==ATLAS_GEO_MOUNTAIN)return n->height>=195;
    if(sType==ATLAS_GEO_RIDGE)return n->height>=218;
    if(sType==ATLAS_GEO_FOOTHILLS)return AtlasWorld_Generation()>=48
        ? n->height>=172 && n->height<=196 : n->height>=172 && n->height<=184;
    if(sType==ATLAS_GEO_TRIBUTARY)return AtlasWater_IsSmallRiver(id);
    if(MouthTarget())return n->height>=ATLAS_PLAN_SEA && n->runoff>=600 && n->parent!=id && n->parent<ATLAS_PLAN_COUNT && gAtlasPlan[n->parent].height<ATLAS_PLAN_SEA;
    if(sType==ATLAS_GEO_VALLEY)return n->height>=(AtlasWorld_Generation()>=9?ATLAS_PLAN_SEA:175) && n->runoff>=600 && n->parent!=id && n->parent<ATLAS_PLAN_COUNT;
    if(sType==ATLAS_GEO_LAKE)return (n->basin&ATLAS_LAKE_FLAG) && n->water>ATLAS_PLAN_SEA && n->water>n->height+2;
    if (SwimTarget())
    {
        if (n->runoff > 3500) return FALSE;
        // Skip drainage links parallel to the proposed swim.
        if (sType == ATLAS_GEO_SWIM_NS)
        {
            if (n->parent % ATLAS_PLAN_WIDTH == id % ATLAS_PLAN_WIDTH) return FALSE;
        }
        else if (n->parent / ATLAS_PLAN_WIDTH == id / ATLAS_PLAN_WIDTH) return FALSE;
    }
    if(sType==ATLAS_GEO_RIVER || SwimTarget())return n->height>=ATLAS_PLAN_SEA && n->runoff>=600 && n->parent!=id && n->parent<ATLAS_PLAN_COUNT;
    return n->height>=ATLAS_PLAN_SEA && n->height<145;
}

/* A deep-ocean inspection is a surface arrival, not a fabricated dive
 * state. Sea-level terrain, native collision exceptions, normal breath
 * and GEO Return remain authoritative. The existing Gen46 physical bed
 * offers two-cell open parcel margins. Inspect their connected channel
 * against both nearby rock shoulders, then validate the actual ordinary
 * water ring from which a player can enter that channel with A. */
static void TrenchNext(void)
{
    // Two channel orientations in each of nine neighboring parcels.
    // The offset is tied to the macro sample, never a special world key.
    static const s8 dx[]={0,1,0,-1,0,1,-1,1,-1};
    static const s8 dy[]={0,0,1,0,-1,1,1,-1,-1};
    if(sTrial>=2*sizeof(dx)/sizeof(dx[0])){sPhase=0;return;}
    unsigned parcel=sTrial/2;
    sDirection=sTrial++&1;
    sLX=Wrap(AtlasTerrain_FloorDiv(sCX,ATLAS_BED46_GRID)*ATLAS_BED46_GRID
        +dx[parcel]*ATLAS_BED46_GRID+(sDirection?ATLAS_BED46_GRID/2:0));
    sLY=AtlasTerrain_FloorDiv(sCY+ATLAS_WORLD_HALF_HEIGHT,ATLAS_BED46_GRID)*ATLAS_BED46_GRID
        -ATLAS_WORLD_HALF_HEIGHT+dy[parcel]*ATLAS_BED46_GRID+(sDirection?0:ATLAS_BED46_GRID/2);
    sSceneAt=sSceneWalls=sSceneTarget=0;
    sPhase=2;
}

static u8 TrenchStep(void)
{
    if(!gAtlasPlanReady){gAtlasGeoStatus=2;return 2;}
    if(sPhase==0)
    {
        // Scan at most 24 macro nodes per frame, visiting each node once
        // per request. A subsequent request resumes at the following node.
        for(unsigned i=0;i<24;i++)
        {
            if(sVisited++>=ATLAS_PLAN_COUNT){gAtlasGeoStatus=2;return 2;}
            sNode=sNext[sType]++;if(sNext[sType]>=ATLAS_PLAN_COUNT)sNext[sType]=0;
            const struct AtlasPlanNode *n=&gAtlasPlan[sNode];
            if(n->height>=ATLAS_PLAN_SEA-32 || !(n->continent&ATLAS_OCEAN_COMPONENT))continue;
            sCX=(u32)(sNode%ATLAS_PLAN_WIDTH)*ATLAS_WORLD_WIDTH/ATLAS_PLAN_WIDTH;
            sCY=(sNode/ATLAS_PLAN_WIDTH)*(2*ATLAS_WORLD_HALF_HEIGHT/(ATLAS_PLAN_HEIGHT-1))-ATLAS_WORLD_HALF_HEIGHT;
            sTrial=0;sPhase=1;return 0;
        }
        return 0;
    }
    if(sPhase==1){TrenchNext();return 0;}
    if(sPhase==2)
    {
        /* Camera-sized real bed silhouette first, before warming or reading
         * any distant surface tiles. Four bounded pure probes/call. Both
         * flanks must have substantial physical obstruction; the middle
         * corridor must be three tiles wide and uninterrupted. */
        if(sLY-5< -ATLAS_WORLD_HALF_HEIGHT || sLY+5>=ATLAS_WORLD_HALF_HEIGHT)
        {sPhase=1;return 0;}
        for(unsigned i=0;i<4;i++)
        {
            s32 dx=(s32)(sSceneAt%13)-6,dy=(s32)(sSceneAt/13)-4;
            s32 x=Wrap(sLX+dx),y=sLY+dy;
            struct AtlasPlanSample plan;AtlasPlan_SampleDetail(x,y,&plan);
            if(plan.height>=ATLAS_PLAN_SEA-32){sPhase=1;return 0;}
            bool8 solid=AtlasBed_SolidAt46(gAtlasWorldSeed,x,y,ATLAS_SEA,5,plan.height);
            int along=sDirection?dy:dx;
            if(solid)
            {
                if(along>=-1 && along<=1){sPhase=1;return 0;}
                if(along<0)sSceneWalls++;else sSceneTarget++;
            }
            if(++sSceneAt>=13*9)
            {
                if(sSceneWalls<8 || sSceneTarget<8){sPhase=1;return 0;}
                sSceneAt=0;sPhase=3;return 0;
            }
        }
        return 0;
    }
    /* Inspect all ordinary sea cells in a 13x11 patch, including the
     * entire square ring that supplies the stream's deep-water estimate.
     * No collision override or injected tiles, only one prepared tile per
     * yielding call. This rejects ice, actual shore, and non-marine water. */
    s32 x=Wrap(sLX+(s32)(sSceneAt%13)-6),y=sLY+(s32)(sSceneAt/13)-5;
    if(!ReadyPoint(x,y))return 0;
    struct AtlasPlanSample plan;AtlasPlan_SampleDetail(x,y,&plan);
    if(plan.height>=ATLAS_PLAN_SEA-32){sPhase=1;return 0;}
    u16 floor,semantic=AtlasTiles_Describe(x,y,&floor);
    if((semantic&3)!=ATLAS_SEA || !AtlasHydraulic_Swimmable(floor,semantic)
        || !AtlasHydraulic_Swimmable(AtlasTerrain_Tile(x,y),semantic))
    {sPhase=1;return 0;}
    if(++sSceneAt<13*11)return 0;
    gAtlasGeoResult.x=sLX;gAtlasGeoResult.y=sLY;
    gAtlasGeoResult.landmass=gAtlasPlan[sNode].continent;gAtlasGeoResult.node=sNode;
    gAtlasGeoResult.type=sType;gAtlasGeoResult.distance=0;
    gAtlasGeoStatus=1;return 1;
}

u8 AtlasGeo_Step(void)
{
    s32 x,y;
    u8 i;
    struct AtlasCell c;
    if(gAtlasGeoStatus)return gAtlasGeoStatus;
    if(++sWork>=ATLAS_GEO_SEARCH_STEPS){gAtlasGeoStatus=2;return 2;}
    if(TrenchTarget())return TrenchStep();
    /* Generation42 terrain-first gorge inspection. The descriptor is
     * biome-independent real river geometry; no falling-water role or
     * artificial camera overlay is admitted as landscape evidence. */
    if (sPhase == 67)
    {
        for(i=0;i<4&&sTrial<384;i++)
        {
            unsigned probe=sTrial++;
            if(!AtlasWater_SmallFallSearchProbe(sNode,probe/3,probe%3,&sWX,&sWY))continue;
            sCheck=0;sPhase=68;return 0;
        }
        if(sTrial>=384)sPhase=0;
        return 0;
    }
    if (sPhase == 68)
    {
        if(!Warm(sWX,sWY))return 0;
        unsigned count=AtlasWater_SmallFallCandidates(sWX,sWY);
        struct AtlasGorge g;
        for(i=0;i<4&&sCheck<count;i++)
        {
            if(!AtlasWater_GorgeProbe(sWX,sWY,sCheck++,&g)
                || !g.radius || g.radius>3 || !g.rampSide || g.rampSide>2
                || (g.ax==g.bx&&g.ay==g.by) || Abs(g.y)>=ATLAS_WORLD_HALF_HEIGHT-32)continue;
            sCX=g.x;sCY=g.y;sDX=g.bx-g.ax;sDY=g.by-g.ay;
            sDirection=g.rampSide;sSceneTarget=g.radius;
            sSceneAt=sSceneWalls=sAttempt=0;sPhase=69;return 0;
        }
        if(sCheck>=count)sPhase=67;
        return 0;
    }
    if (sPhase == 69)
    {
        // Two separate transverse cuts away from the access ramp.
        // Each must have a normal swimmable river, open near-water
        // benches, a real blocked cliff and substantially higher flanks.
        s32 along=sAttempt?8:-8;
        if(!sSceneAt)
        {
            GorgePoint(0,along,&x,&y);
            if(!ReadyPoint(x,y))return 0;
            AtlasTerrain_Sample(x,y,&c);
            if(c.waterform!=ATLAS_RIVER || AtlasHydraulic_LandformRole(&c)
                || !AtlasSwim_Water(AtlasTerrain_Tile(x,y)))
                {sPhase=68;return 0;}
            sMouthDX=c.elevation;sSceneAt++;return 0;
        }
        unsigned n=sSceneAt-1,side=n&1,off=n/2+1;
        GorgePoint(side?(s32)off:-(s32)off,along,&x,&y);
        if(!ReadyPoint(x,y))return 0;
        AtlasTerrain_Sample(x,y,&c);
        u16 tile=AtlasTerrain_Tile(x,y);
        if(!c.waterform)
        {
            if(c.landform==ATLAS_GORGE_BENCH && !(tile&0xC00))
                sSceneWalls|=1u<<side;
            if(c.landform==ATLAS_GORGE_WALL && (tile&0xC00) && AtlasTiles_IsCliff(tile&1023))
                sSceneWalls|=4u<<side;
            // High natural flank uses the ordinary terrain role.
            // It must not be inferred merely from the authored wall.
            if(c.landform!=ATLAS_GORGE_WALL && c.landform!=ATLAS_GORGE_BENCH
                && c.landform!=ATLAS_GORGE_RAMP && c.elevation>=sMouthDX+5)
                sSceneWalls|=16u<<side;
        }
        if(++sSceneAt>32)
        {
            if(sSceneWalls!=63){sPhase=68;return 0;}
            sSceneAt=sSceneWalls=0;
            if(++sAttempt==2){sAttempt=0;sPhase=70;}
        }
        return 0;
    }
    if (sPhase == 70)
    {
        // Choose a real clear lower-shelf approach on the same side
        // as the cut's access ramp. Keep all nine native tiles dry and
        // open, not only the center of a proposed template.
        if(sAttempt>=24){sPhase=68;return 0;}
        s32 sign=sDirection==1?-1:1;
        if(!sSceneAt)
        {
            s32 across=sign*(sSceneTarget+1+sAttempt%4);
            GorgePoint(across,sGorgeLandingOffsets[sAttempt/4],&sLX,&sLY);
            if(!ReadyPoint(sLX,sLY))return 0;
            AtlasTerrain_Sample(sLX,sLY,&c);
            if(c.landform!=ATLAS_GORGE_BENCH || c.waterform)
                {sAttempt++;return 0;}
            sMouthDY=c.elevation;
        }
        x=sLX+sSceneAt%3-1;y=sLY+sSceneAt/3-1;
        if(!ReadyPoint(x,y))return 0;
        AtlasTerrain_Sample(x,y,&c);
        if(c.waterform || (AtlasTerrain_Tile(x,y)&0xC00))
            {sSceneAt=0;sAttempt++;return 0;}
        if(++sSceneAt==9)
            {sSceneAt=sSceneWalls=0;sPhase=71;}
        return 0;
    }
    if (sPhase == 71)
    {
        // Walk a real projected path along the lower shelf to the
        // ramp anchor, then ascend out to the independently high flank.
        // Merely finding a ramp somewhere is not an accessible gorge.
        s32 sign=sDirection==1?-1:1;
        s32 across=sign*(sSceneTarget+1+sAttempt%4);
        int along=sGorgeLandingOffsets[sAttempt/4],run=Abs(along);
        s32 aAcross=across,bAcross=across,aAlong=0,bAlong=0;
        if(sSceneAt<run)
        {
            int step=along<0?1:-1;
            aAlong=along+step*sSceneAt;bAlong=aAlong+step;
        }
        else
        {
            aAcross+=sign*(sSceneAt-run);
            bAcross=aAcross+sign;
        }
        s32 ax,ay,bx,by;
        GorgePoint(aAcross,aAlong,&ax,&ay);GorgePoint(bAcross,bAlong,&bx,&by);
        struct GorgeWalkCell end;
        u8 grade=0,status=GorgeWalkStep(ax,ay,bx,by,&end,&grade);
        if(!status)return 0;
        if(status==2){sSceneAt=0;sAttempt++;sPhase=70;return 0;}
        sSceneWalls|=grade;
        if(sSceneAt>=run && sSceneWalls && end.role!=ATLAS_GORGE_BENCH
            && end.role!=ATLAS_GORGE_RAMP && end.height>=sMouthDY+6)
            {sPhase=9;return 0;}
        if(++sSceneAt>=run+20){sSceneAt=0;sAttempt++;sPhase=70;}
        return 0;
    }
    /* Compact waterfall inspection: sTrial is the bounded creek probe
     * ordinal (128 branches, 3 points each), (sWX,sWY) is its prepared bucket, sCheck is the raw
     * piece index. Do not fabricate a narrow fall at the old broad reach.
     * Copy the canonical descriptor before validating a possibly different
     * bucket; these phase-local scratch fields are shared with other scenes. */
    if (sPhase == 62)
    {
        const bool8 elevated=ElevatedFallTarget();
        unsigned total=elevated?256:384;
        for (i=0;i<(elevated?12:4) && sTrial<total;i++)
        {
            unsigned probe=sTrial++;
            if (elevated ? !AtlasWater_OutletSearchProbe(sNode,probe/2,probe%2,&sWX,&sWY)
                         : !AtlasWater_SmallFallSearchProbe(sNode,probe/3,probe%3,&sWX,&sWY)) continue;
            sCheck=0;sPhase=63;return 0;
        }
        if (sTrial>=total) sPhase=0;
        return 0;
    }
    if (sPhase == 63)
    {
        struct AtlasSmallFall fall;
        if (!Warm(sWX,sWY)) return 0;
        unsigned count=AtlasWater_SmallFallCandidates(sWX,sWY);
        for (i=0;i<4 && sCheck<count;i++)
        {
            if (!AtlasWater_SmallFallProbe(sWX,sWY,sCheck++,&fall)) continue;
            if (fall.width<3 || fall.width>4 || fall.rows<3 || fall.rows>4
                || fall.top!=fall.bottom+fall.rows-1
                || Abs(fall.y)>=ATLAS_WORLD_HALF_HEIGHT-20) continue;
            if (ElevatedFallTarget())
            {
                /* The curtain and the downstream walking grade must belong
                 * to the SAME real river piece, not two landmarks which
                 * happen to share a cache bucket. Southward flow maps the
                 * negative cross product to the west bank. */
                struct AtlasGorge g;
                if (!AtlasWater_GorgeProbe(sWX,sWY,sCheck-1,&g)
                    || !g.rampSide || g.rampSide>2 || g.by<=g.ay) continue;
                sDirection=g.rampSide;
            }
            sCX=fall.x;sCY=fall.y;
            sDX=sCX-fall.width/2;sDY=sDX+fall.width-1;
            sMouthDX=fall.top;sMouthDY=fall.bottom;sSceneTarget=fall.rows;
            sSceneAt=0;sPhase=64;return 0;
        }
        if (sCheck>=count) sPhase=62;
        return 0;
    }
    if (sPhase == 64)
    {
        /* Require the complete descending wet curtain and solid adjoining
         * shoulders, not just one column a few tiles from the player.
         * Verify the feeder and the dark receiving water first. Each
         * call does at most one qualified world position. */
        if (!sSceneAt)
        {
            x=sCX;y=sCY+sSceneTarget+1;
            if (!ReadyPoint(x,y)) return 0;
            AtlasTerrain_Sample(x,y,&c);
            u16 tile=AtlasTerrain_Tile(x,y);
            if (c.waterform!=ATLAS_RIVER || !AtlasSwim_Water(tile)
                || AtlasHydraulic_LandformRole(&c)!=ATLAS_HYDRAULIC_NONE
                || c.landform==ATLAS_SMALL_FALL_FOOT || c.elevation>sMouthDY
                || (PolishedFallTarget() && AtlasFord_At(x,y)))
                {sPhase=63;return 0;}
        }
        else
        {
            unsigned span=sDY-sDX+3;
            s32 row=(s32)((sSceneAt-1)/span)-1;
            unsigned col=(sSceneAt-1)%span;
            bool8 flank=!col || col==span-1;
            bool8 pool=row<0 || row==sSceneTarget;
            if (flank && pool) goto nextFallCell;
            x=sDX-1+(s32)col;y=sCY+row;
            if (!ReadyPoint(x,y)) return 0;
            AtlasTerrain_Sample(x,y,&c);
            u16 tile=AtlasTerrain_Tile(x,y);
            if (pool)
            {
                if (c.waterform!=ATLAS_RIVER || !AtlasSwim_Water(tile)
                    || AtlasHydraulic_LandformRole(&c)!=ATLAS_HYDRAULIC_NONE
                    || (PolishedFallTarget() && row>=0 && AtlasFord_At(x,y))
                    || (row<0 ? c.landform==ATLAS_SMALL_FALL_FOOT || c.elevation<sMouthDX
                              : c.landform!=ATLAS_SMALL_FALL_FOOT || c.elevation!=sMouthDY))
                    {sPhase=63;return 0;}
            }
            else if (flank)
            {
                if (c.waterform!=ATLAS_DRY
                    || (c.landform!=ATLAS_HYDRAULIC_WALL && !(ElevatedFallTarget() && c.landform==ATLAS_GORGE_WALL))
                    || !(tile&0xC00) || !AtlasTiles_IsCliff(tile&1023))
                    {sPhase=63;return 0;}
            }
            else if (c.waterform!=ATLAS_RIVER || !(tile&0xC00)
                || c.landform!=(row?ATLAS_SMALL_FALL_FACE:ATLAS_SMALL_FALL_LIP)
                || c.elevation!=sMouthDX-(s32)row)
                {sPhase=63;return 0;}
        }
nextFallCell:
        if (++sSceneAt==1+(sDY-sDX+3)*(sSceneTarget+2))
        {
            sAttempt=0;sPhase=65;
            if(PolishedFallTarget()){sSceneAt=sSceneWalls=0;sPhase=72;}
        }
        return 0;
    }
    if (sPhase == 72)
    {
        /* A wider basin must actually be contiguous swimmable river,
         * not just water art covering dry shore. Inspect the heart of
         * the pool incrementally. Only accept an uninterrupted central
         * span without a ford or encoded falling-water hazard. */
        unsigned needed=(sDY-sDX+1)+3;
        s32 x=sCX+(s32)(sSceneAt%13)-6;
        s32 y=sCY+sSceneTarget+4+sSceneAt/13;
        if (!ReadyPoint(x,y)) return 0;
        AtlasTerrain_Sample(x,y,&c);
        u16 tile=AtlasTerrain_Tile(x,y);
        if (c.waterform==ATLAS_RIVER && AtlasSwim_Water(tile)
            && !AtlasHydraulic_LandformRole(&c) && !AtlasFord_At(x,y))
            sSceneWalls++;
        else
            sSceneWalls=0;
        if(sSceneWalls>=needed)sAttempt|=1u<<(sSceneAt/13);
        if(sSceneAt%13==12)sSceneWalls=0;
        if(++sSceneAt==39)
        {
            if(sAttempt!=7){sPhase=63;return 0;}
            sAttempt=sSceneAt=0;sPhase=65;
        }
        return 0;
    }
    if (sPhase == 65)
    {
        /* Lower shelf, just beyond the falling water. Alternate banks,
         * prefer the nearest safe dry patch, reject view-unfriendly sites
         * whose opposite wall is more than seven tiles from the landing. */
        if (ElevatedFallTarget())
        {
            /* Stay on the ramp bank, within a single GBA viewport of the
             * actual first white-water row. Check three toe rows rather
             * than treating a curved river's bank as a perfect rectangle. */
            static const s8 toeRows[]={0,1,-1};
            if (sAttempt>=12) {sPhase=63;return 0;}
            s32 offset=2+sAttempt%4;
            sLX=sDirection==1?sDX-offset:sDY+offset;
            sLY=sCY+sSceneTarget+toeRows[sAttempt/4];
            if (sLY-sCY>5 || Abs(sLX-sCX)>6
                || (PolishedFallTarget() && (sDX-1<sLX-7 || sDY+1>sLX+7)))
                {sAttempt++;return 0;}
            sSceneAt=0;sPhase=66;return 0;
        }
        bool8 west=sAttempt&1;
        s32 offset=2+(sAttempt/2)%2;
        sLX=west?sDX-offset:sDY+offset;
        sLY=sCY+sSceneTarget+1+sAttempt/4;
        if (sAttempt>=8) {sPhase=63;return 0;}
        if (sLY-sCY>5 || Abs(sLX-(west?sDY+1:sDX-1))>7) {sAttempt++;return 0;}
        sSceneAt=0;sPhase=66;return 0;
    }
    if (sPhase == 66)
    {
        x=sLX+sSceneAt%3-1;y=sLY+sSceneAt/3-1;
        if (!ReadyPoint(x,y)) return 0;
        AtlasTerrain_Sample(x,y,&c);
        if (c.waterform!=ATLAS_DRY || (AtlasTerrain_Tile(x,y)&0xC00))
            {sAttempt++;sPhase=65;return 0;}
        if (++sSceneAt==9) sPhase=9;
        return 0;
    }
    if (sPhase == 60)
    {
        // Near a real creek midpoint, sample the nearest aligned rows first.
        // Offset the longitude to follow the channel if it slopes sideways.
        static const s8 rows[] = {0, -1, 1, -2, 2};
        if (sAttempt == sizeof(rows) / sizeof(rows[0])) { sPhase = 25; return 0; }
        s32 offset = (sSceneAt + 1) / 2;
        x = Wrap(sCornerX + (sSceneAt & 1 ? -offset : offset));
        y = AtlasFord_Row(sCornerY + rows[sAttempt] * 12);
        if (!ReadyPoint(x, y)) return 0;
        if (++sSceneAt == 9) { sSceneAt = 0; sAttempt++; }
        if (!AtlasFord_At(x, y)) return 0;
        // One stone certifies the span. Reuse the bank and clearing checks.
        sCX = x;
        sCY = y;
        sDX = 0;
        sDirection = 0;
        sPhase = 57;
        return 0;
    }
    if (sPhase == 59)
    {
        static const u8 parts[] = {2, 1, 3};
        u16 level;
        if (sTrial == 3) { sPhase = 0; return 0; }
        AtlasWater_Point(sNode, parts[sTrial++], &sCX, &sCY, &level);
        if (Abs(sCY) >= ATLAS_WORLD_HALF_HEIGHT - 12 - (sType == ATLAS_GEO_SWIM_NS ? 96 : 0)) return 0;
        sDirection = 0;
        sDX = 0;
        sPhase = 57;
        return 0;
    }
    // Scan west then east, or north then south. Keep offsets unwrapped
    // for distance comparisons and yield after each final collision check.
    if (sPhase == 57)
    {
        x = Wrap(CrossingX(sDX));
        y = CrossingY(sDX);
        if (!ReadyPoint(x, y)) return 0;
        AtlasTerrain_Sample(x, y, &c);
        if (c.waterform == ATLAS_RIVER && !AtlasHydraulic_LandformRole(&c) && AtlasSwim_Water(AtlasTerrain_Tile(x, y))
            && (sType != ATLAS_GEO_SWIM_NS || !AtlasFord_At(x, y)))
        {
            sDX += sDirection ? 1 : -1;
            if (Abs(sDX) > 96) sPhase = sType == ATLAS_GEO_FORD ? 60 : 59;
        }
        else if (c.waterform != ATLAS_DRY || !sDX)
            sPhase = sType == ATLAS_GEO_FORD ? 60 : 59;
        else if (!sDirection)
        {
            sWX = sDX;
            sDirection = 1;
            sDX = 1;
        }
        // Measure between clearing centers, one step beyond each edge.
        else if (sType != ATLAS_GEO_FORD && sDX - sWX + 2 < 2 * ATLAS_CHUNK_SIZE)
            sPhase = 59;
        else
        {
            sCheck = 0;
            sPhase = 58;
        }
        return 0;
    }
    if (sPhase == 58)
    {
        // Each 3x3 landing includes the dry tile adjoining the channel.
        s32 offset = sCheck < 9 ? sWX - 1 : sDX + 1;
        x = Wrap(CrossingX(offset) + sCheck % 3 - 1);
        y = CrossingY(offset) + sCheck % 9 / 3 - 1;
        if (!ReadyPoint(x, y)) return 0;
        AtlasTerrain_Sample(x, y, &c);
        if (c.waterform || (AtlasTerrain_Tile(x, y) & 0xC00))
            sPhase = sType == ATLAS_GEO_FORD ? 60 : 59;
        else if (++sCheck == 18)
        {
            sLX = CrossingX(sDX + 1);
            sLY = CrossingY(sDX + 1);
            sPhase = 9;
        }
        return 0;
    }
    if (sPhase == 56)
    {
        // Visit only columns where the renderer can place mouths.
        if (sTrial == 512) { sPhase = 0; return 0; }
        x = AtlasCave_Column(Wrap(sCX + ((s32)(sTrial / 64) - 4) * 16), gAtlasWorldSeed);
        y = sCY + (s32)(sTrial % 64) - 32;
        if (y <= -ATLAS_WORLD_HALF_HEIGHT + 12 || y >= ATLAS_WORLD_HALF_HEIGHT - 14)
        { sPhase = 0; return 0; }
        if (x >= ATLAS_WORLD_WIDTH) { sTrial++; return 0; }
        if (!Warm(x,y)) return 0;
        // A center-only check avoids building the full stencil on level
        // ground. Do not sample the neighbors until their buckets are ready.
        u16 floor;
        AtlasTiles_Describe(x,y,&floor);
        if (!(floor & PACK_COLLISION(2))) { sTrial++; return 0; }
        if (!ReadyPoint(x,y)) return 0;
        sTrial++;
        if ((AtlasTerrain_Tile(x,y) & 1023) == ATLAS_CAVE_MOUTH)
        {
            sLX = x;
            sLY = y + 2;
            sCheck = 0;
            sPhase = 4;
        }
        return 0;
    }
    if (sPhase == 53)
    {
        // Inspect four nine-tile spans per axis. Reject level spans cheaply.
        if (sTrial >= 64) { sPhase = 0; return 0; }
        unsigned square = sTrial / 4;
        s32 cx, cy;
        sDX = AtlasMountain_PassAxis(Wrap(sCX + ((s32)(square % 4) - 2) * 64),
                                     sCY + ((s32)(square / 4) - 2) * 64, &cx, &cy);
        if (cy <= -ATLAS_WORLD_HALF_HEIGHT + 32 || cy >= ATLAS_WORLD_HALF_HEIGHT - 32) { sPhase = 0; return 0; }
        sDY = 1 - sDX;
        s32 offset = (s32)(sTrial % 4) * 8 - 12;
        sLX = cx + offset * sDX;
        sLY = cy + offset * sDY;
        sTrial++;
        sCheck = 0;
        sPhase = 54;
        return 0;
    }
    if (sPhase == 54)
    {
        s32 along = sCheck ? 4 : -4;
        x = sLX + along * sDX;
        y = sLY + along * sDY;
        if (!Warm(x,y)) return 0;
        AtlasTerrain_Sample(x,y,&c);
        if (c.landform != ATLAS_MOUNTAIN || c.waterform || c.valley != 255)
        {
            sPhase = 53;
            return 0;
        }
        u8 tier = AtlasMountain_Relief(x,y,&c) & 0x70;
        if (!sCheck) { sSceneTarget = tier; sCheck++; return 0; }
        sPhase = tier == sSceneTarget ? 53 : 55;
        sSceneAt = sSceneWalls = 0;
        return 0;
    }
    if (sPhase == 55)
    {
        // Require an open 3x9 strip and a real cliff on each flank.
        // Probe the two walls first, then validate every walking tile.
        static const s8 lanes[] = {-2, 2, 0, -1, 1};
        s32 along = (s32)(sSceneAt % 9) - 4;
        s32 across = lanes[sSceneAt / 9];
        x = sLX + along * sDX + across * sDY;
        y = sLY + along * sDY + across * sDX;
        if (!ReadyPoint(x,y)) return 0;
        u16 tile = AtlasTerrain_Tile(x,y);
        if (sSceneAt < 18)
        {
            if (AtlasTiles_IsCliff(tile & 1023) && (tile & 0xC00)) sSceneWalls++;
            if (along == 4)
            {
                if (!sSceneWalls) { sPhase = 53; return 0; }
                sSceneWalls = 0;
            }
        }
        else if (tile & 0xC00) { sPhase = 53; return 0; }
        if (++sSceneAt == 45) sPhase = 9;
        return 0;
    }
    if (sPhase == 51)
    {
        // Look across the channel from either bank. Validate real rendered
        // tiles below, since bends and junctions can obscure the drop.
        u16 runoff = gAtlasPlan[sNode].runoff;
        s32 width = runoff < 600 ? 8 + runoff / 32 : 24 + runoff / 128;
        if (width > 400) width = 400;
        // Broad solid waterfall rock walls flank the curtain. Land at
        // the open lower pool, with a real dry 3x3 approach; the rapid
        // has narrower rocky margins. Inspect the original drop below.
        bool8 framed=AtlasWorld_Generation()>=38;
        bool8 escarpment=AtlasWorld_Generation()>=39;
        int margin=framed && !escarpment && sType==ATLAS_GEO_RAPIDS ? 4 : 3;
        sLX = sCX + (sDirection ? -1 : 1) * (width + margin);
        sLY = sCY + (escarpment || (framed && sType==ATLAS_GEO_WATERFALL) ? 3 : 0);
        sCheck = 0;
        sPhase = 4;
        return 0;
    }
    if (sPhase == 52)
    {
        if (AtlasWorld_Generation() >= 37)
        {
            // Inspect the coherent physical drop, including its ordinary
            // upper and lower pools, not a particular bank graphic ID.
            // Each call yields before the next prepared world point.
            int half = sType == ATLAS_GEO_RAPIDS ? 1 : 2;
            int offset = (int)sSceneAt - half - 1;
            int reach=AtlasWorld_Generation()==38 && sType==ATLAS_GEO_RAPIDS ? 7 : 6;
            x = sLX + (sDirection ? reach : -reach);
            y = sCY + offset;
            if (!ReadyPoint(x,y)) return 0;
            u8 expected = ATLAS_HYDRAULIC_NONE;
            if (Abs(offset) <= half)
                expected = half == 1 ? ATLAS_HYDRAULIC_RAPID
                    : offset == -half ? ATLAS_HYDRAULIC_LIP
                    : offset == half ? ATLAS_HYDRAULIC_FOAM : ATLAS_HYDRAULIC_FACE;
            AtlasTerrain_Sample(x,y,&c);
            u16 tile = AtlasTerrain_Tile(x,y);
            if (c.waterform != ATLAS_RIVER || !(tile & 0xC00)
                || AtlasHydraulic_LandformRole(&c) != expected
                || (!expected && !AtlasSwim_Water(tile))
                || (sSceneAt && c.elevation > sSceneTarget)
                || (expected && offset > -half && c.elevation + 1 != sSceneTarget))
            {
                sPhase = ++sDirection < 2 ? 51 : 0;
                return 0;
            }
            sSceneTarget = c.elevation;
            if (++sSceneAt == 2 * half + 3) sPhase = 9;
            return 0;
        }
        s32 offset = sType == ATLAS_GEO_RAPIDS ? 0 : (s32)sSceneAt - 1;
        u16 expected = sType == ATLAS_GEO_RAPIDS ? ATLAS_RAPID_TILE : ATLAS_FALL_FIRST + sSceneAt;
        x = sLX + (sDirection ? 6 : -6);
        y = sLY + offset;
        if (!ReadyPoint(x,y)) return 0;
        if ((AtlasTerrain_Tile(x,y) & 1023) != expected)
            sPhase = ++sDirection < 2 ? 51 : 0;
        else if (sType == ATLAS_GEO_RAPIDS || ++sSceneAt == 3)
            sPhase = 9;
        return 0;
    }
    /* Bisect a dry material/receiving-ground interval, yielding after each prepared point.
     * A water interruption rejects the ray rather than treating an aquatic
     * bank as a ground transition. The final normal 3x3 collision gate still applies. */
    if(sPhase==20)
    {
        if(!Warm(sCX,sCY))return 0;
        AtlasTerrain_Sample(sCX,sCY,&c);
        if(!BoundaryMaterial(sCX,sCY,&c)){sPhase=0;return 0;}
        sDirection=0;SandDirection();return 0;
    }
    if(sPhase==21)
    {
        if(sDY<=-ATLAS_WORLD_HALF_HEIGHT+12 || sDY>=ATLAS_WORLD_HALF_HEIGHT-12)
        {sDirection++;SandDirection();return 0;}
        if(!Warm(sDX,sDY))return 0;
        AtlasTerrain_Sample(sDX,sDY,&c);
        if(!BoundaryGreen(sDX,sDY,&c)){sDirection++;SandDirection();return 0;}
        sPhase=22;return 0;
    }
    if(sPhase==22)
    {
        if(Abs(sDX-sWX)+Abs(sDY-sWY)<=1)
        {sLX=sWX;sLY=sWY;if(CornerTarget() && !sTrial){sCornerX=sLX;sCornerY=sLY;}sCheck=sAttempt=0;sPhase=4;return 0;}
        x=sWX+(sDX-sWX)/2;y=sWY+(sDY-sWY)/2;
        if(!Warm(x,y))return 0;
        AtlasTerrain_Sample(x,y,&c);
        if(BoundaryMaterial(x,y,&c)){sWX=x;sWY=y;}
        else if(BoundaryGreen(x,y,&c)){sDX=x;sDY=y;}
        else{sDirection++;SandDirection();}
        return 0;
    }
    if (sPhase==18)
    {
        x=sLX+(s32)(sSceneAt%13)-6;y=sLY+(s32)(sSceneAt/13)-4;
        if (!ReadyPoint(x,y)) return 0;
        u16 tile = AtlasTerrain_Tile(x,y);
        if (sType == ATLAS_GEO_TAIGA)
        {
            // Final tree centers imply a validated 3x3 crown. Keep all nine
            // parts inside the 13x9 view, even at a biome boundary.
            if (Abs(x-sLX)<6 && Abs(y-sLY)<4 && AtlasVegetation_IsTree(tile)
             && AtlasVegetation_Part(tile)==4)
            {
                AtlasTerrain_Sample(x,y,&c);
                if (c.biome==ATLAS_TAIGA && c.waterform==ATLAS_DRY) {sPhase=9;return 0;}
            }
        }
        else if (AtlasVegetation_IsTree(tile) && ++sSceneTarget>=9) {sPhase=9;return 0;}
        if (++sSceneAt>=117) sPhase=17;
        return 0;
    }
    if(sPhase==42)
    {
        u8 status=AtlasWater_MouthStep(sNode,&sCX,&sCY,&sMouthDX,&sMouthDY);
        if(!status)return 0;
        if(status!=1){sPhase=0;return 0;}
        sCX-=sMouthDX;sCY-=sMouthDY;sPhase=43;return 0;
    }
    if(sPhase==43)
    {
        if(!Warm(sCX,sCY))return 0;
        sPhase=AtlasWater_DistributaryProbe(sCX,sCY,&sCX,&sCY)?44:0;return 0;
    }
    if(sPhase==44)
    {
        if(!Warm(sCX,sCY))return 0;
        AtlasTerrain_Sample(sCX,sCY,&c);
        if(c.waterform!=ATLAS_RIVER || !AtlasWater_DistributaryNear(sCX,sCY,0)){sPhase=0;return 0;}
        sDirection=0;Direction();return 0;
    }
    if(sPhase==40)
    {
        if(sTrial>=1024){sPhase=0;return 0;}
        unsigned distance=4*(1+sTrial/2);s32 offset=(sTrial&1)?-(s32)distance:(s32)distance;
        x=sCX+(sDirection?0:offset);y=sCY+(sDirection?offset:0);
        if(!ReadyPoint(x,y))return 0;
        sTrial++;AtlasTerrain_Sample(x,y,&c);
        unsigned target=sType==ATLAS_GEO_BACKSWAMP?ATLAS_BACKSWAMP:ATLAS_LEVEE;
        if(c.waterform || c.landform!=target || (AtlasTerrain_Tile(x,y)&0xC00))return 0;
        sLX=x;sLY=y;sCheck=sAttempt=0;sPhase=4;return 0;
    }
    if(sPhase==41)
    {
        static const s8 offsets[4][2]={{1,0},{-1,0},{0,1},{0,-1}};
        unsigned direction=sSceneAt%4,distance=1+sSceneAt/4;
        x=sLX+offsets[direction][0]*(s32)distance;y=sLY+offsets[direction][1]*(s32)distance;
        if(!Warm(x,y))return 0;
        AtlasTerrain_Sample(x,y,&c);
        if(c.waterform){sPhase=40;return 0;}
        if(++sSceneAt==12)sPhase=9;
        return 0;
    }
    if(sPhase==39)
    {
        struct AtlasPlanSample plan;unsigned height=AtlasTerrain_GroundHeight(sCX,sCY,&plan);
        sPhase=height>=143 && height>=(unsigned)sMouthDX+14?37:0;return 0;
    }
    if(sPhase==37)
    {
        if(sTrial>=1024){sPhase=0;return 0;}
        unsigned distance=4*(1+sTrial/2);s32 offset=(sTrial&1)?-(s32)distance:(s32)distance;
        x=sCX+(sDirection?0:offset);y=sCY+(sDirection?offset:0);
        if(!ReadyPoint(x,y))return 0;
        sTrial++;AtlasTerrain_Sample(x,y,&c);
        if(c.waterform || c.landform!=ATLAS_CANYON || (AtlasTerrain_Tile(x,y)&0xC00))return 0;
        sLX=x;sLY=y;sSceneAt=0;sPhase=38;return 0;
    }
    if(sPhase==38)
    {
        static const s8 offsets[4][2]={{1,0},{-1,0},{0,1},{0,-1}};
        x=sLX+offsets[sSceneAt][0]*3;y=sLY+offsets[sSceneAt][1]*3;
        if(!ReadyPoint(x,y))return 0;
        if(AtlasTiles_IsCliff(AtlasTerrain_Tile(x,y)&1023))
        {sCheck=sAttempt=0;sPhase=4;return 0;}
        if(++sSceneAt==4)sPhase=37;
        return 0;
    }
    if(sPhase==24)
    {
        x=sLX+(s32)(sSceneAt%13)-6;y=sLY+(s32)(sSceneAt/13)-4;
        if(!ReadyPoint(x,y))return 0;
        u16 id=AtlasTerrain_Tile(x,y)&1023;
        if(AtlasTiles_IsCliff(id))
        {sPhase=9;return 0;}
        if(++sSceneAt>=117)sPhase=sType==ATLAS_GEO_CANYON?37:0;
        return 0;
    }
    if(sPhase==35)
    {
        if(sDX-sWX<=1)
        {sLX=sCX+3;sLY=sCY+sDX;sCheck=sAttempt=0;sPhase=4;return 0;}
        /* Bisect the first rock column outside the walkable axis. Its warped
         * contour may be several tiles away from the centreline contour. */
        s32 distance=sWX+(sDX-sWX)/2;struct AtlasPlanSample plan;
        unsigned height=AtlasTerrain_GroundHeight(sCX+6,sCY+distance,&plan);
        if(height/8<(unsigned)sMouthDX)sWX=distance;else sDX=distance;
        return 0;
    }
    if(sPhase==31)
    {
        if(sDX-sWX<=1)
        {sLX=sCX+3;sLY=sCY+sWX;sCheck=sAttempt=0;sPhase=4;return 0;}
        s32 distance=sWX+(sDX-sWX)/2;struct AtlasMesa mesa;
        if(AtlasMesa_Sample(sCX,sCY+distance,&mesa) && mesa.uplift>=12)sWX=distance;
        else sDX=distance;
        return 0;
    }
    if(sPhase==30)
    {
        static const s8 offsets[4][2]={{1,0},{-1,0},{0,1},{0,-1}};
        unsigned direction=sSceneAt%4,distance=1+sSceneAt/4;
        x=sLX+offsets[direction][0]*(s32)distance;y=sLY+offsets[direction][1]*(s32)distance;
        if(!Warm(x,y))return 0;
        AtlasTerrain_Sample(x,y,&c);
        if(c.waterform)
        {if(++sDirection<4)Direction();else sPhase=0;return 0;}
        if(++sSceneAt==12)sPhase=9;
        return 0;
    }
    if(sPhase==27)
    {
        for(i=0;i<4 && sTrial<4096;i++)
        {
            u16 trial=sTrial++;
            x=sCX+((s32)(trial%64)-32)*16;y=sCY+((s32)(trial/64)-32)*16;
            if(!AtlasDune_Probe(x,y))continue;
            sLX=x;sLY=y;sPhase=28;return 0;
        }
        if(sTrial>=4096)sPhase=0;
        return 0;
    }
    if(sPhase==28)
    {
        if(!Warm(sLX,sLY))return 0;
        AtlasTerrain_Sample(sLX,sLY,&c);
        if(c.waterform || (c.landform!=ATLAS_DUNE && c.landform!=ATLAS_DUNE_CREST)){sPhase=27;return 0;}
        sCheck=sAttempt=0;sPhase=4;return 0;
    }
    if(sPhase==29)
    {
        x=sLX+(s32)(sSceneAt%13)-6;y=sLY+(s32)(sSceneAt/13)-4;
        if(!ReadyPoint(x,y))return 0;
        u16 id=AtlasTerrain_Tile(x,y)&1023;
        if(id>=ATLAS_DUNE_EDGE_FIRST && id<ATLAS_DUNE_EDGE_FIRST+ATLAS_DUNE_EDGE_COUNT){sPhase=9;return 0;}
        if(++sSceneAt>=117)sPhase=27;
        return 0;
    }
    if(sPhase==34)
    {
        if(!Warm(sCX,sCY))return 0;
        AtlasTerrain_Sample(sCX,sCY,&c);
        if(c.waterform){sPhase=0;return 0;}
        sDirection=0;Direction();sPhase=5;return 0;
    }
    if(sPhase==33)
    {
        x=sLX+(s32)(sSceneAt%13)-6;y=sLY+(s32)(sSceneAt/13)-4;
        if(!ReadyPoint(x,y))return 0;
        u16 tile=AtlasTerrain_Tile(x,y);sSceneWalls+=AtlasTiles_IsCliff(tile&1023);
        AtlasTerrain_Sample(x,y,&c);sSceneTarget+=c.waterform==ATLAS_SEA;
        if(++sSceneAt>=117)
        {
            if(sSceneWalls && sSceneTarget)sPhase=9;
            else if(++sDirection<4){Direction();sPhase=5;}else sPhase=0;
        }
        return 0;
    }
    if(sPhase==32)
    {
        if(!Warm(sLX,sLY))return 0;
        AtlasTerrain_Sample(sLX,sLY,&c);
        if(c.waterform || !AtlasWater_HeadwaterNear(sLX,sLY,8)){sPhase=25;return 0;}
        sCheck=sAttempt=0;sPhase=4;return 0;
    }
    if(sPhase==25)
    {
        for(i=0;i<4 && sTrial<128;i++)
        {
            if(!AtlasWater_CreekProbe(sNode,sTrial++,&sCX,&sCY))continue;
            sPhase=26;return 0;
        }
        if(sTrial>=128)sPhase=0;
        return 0;
    }
    if(sPhase==26)
    {
        if(!Warm(sCX,sCY))return 0;
        if(sType==ATLAS_GEO_HEADWATER)
        {
            sPhase=AtlasWater_HeadwaterProbe(sCX,sCY,&sLX,&sLY)?32:25;return 0;
        }
        AtlasTerrain_Sample(sCX,sCY,&c);
        if(c.waterform!=ATLAS_RIVER || !AtlasWater_CreekNear(sCX,sCY,0)){sPhase=25;return 0;}
        if (sType == ATLAS_GEO_FORD)
        {
            if (Abs(sCY) >= ATLAS_WORLD_HALF_HEIGHT - 44) { sPhase = 25; return 0; }
            sCornerX = sCX;
            sCornerY = sCY;
            sAttempt = sSceneAt = 0;
            sPhase = 60;
            return 0;
        }
        sDirection=0;Direction();return 0;
    }
    if(sPhase==0)
    {
        for(i=0;i<24;i++)
        {
            if(sVisited++>=ATLAS_PLAN_COUNT){gAtlasGeoStatus=2;return 2;}
            sNode=sNext[sType]++;if(sNext[sType]>=ATLAS_PLAN_COUNT)sNext[sType]=0;
            if(!Candidate(sNode))continue;
            sCX=(u32)(sNode%ATLAS_PLAN_WIDTH)*ATLAS_WORLD_WIDTH/ATLAS_PLAN_WIDTH;
            sCY=(sNode/ATLAS_PLAN_WIDTH)*(2*ATLAS_WORLD_HALF_HEIGHT/(ATLAS_PLAN_HEIGHT-1))-ATLAS_WORLD_HALF_HEIGHT;
            if (SwimTarget())
            {
                sTrial = 0;
                sPhase = 59;
                return 0;
            }
            if (sType == ATLAS_GEO_CAVE)
            {
                sTrial = 0;
                sPhase = 56;
                return 0;
            }
            if (sType == ATLAS_GEO_PASS)
            {
                sTrial = 0;
                sPhase = 53;
                return 0;
            }
            if (ElevatedFallTarget())
            {
                sTrial=0;sPhase=62;return 0;
            }
            if (GorgeTarget())
            {
                sTrial=0;sPhase=67;return 0;
            }
            if (CascadeTarget())
            {
                if (SmallFallTarget())
                {
                    sTrial=0;sPhase=62;return 0;
                }
                u16 height;
                AtlasWater_Point(sNode,2,&sCX,&sCY,&height);
                sDirection=0;
                sPhase=51;
                return 0;
            }
            if(sType==ATLAS_GEO_VOLCANO)
            {
                struct AtlasVolcano v;
                if(!AtlasVolcano_Site(sNode,&v))continue;
                /* Approach the second cone terrace through its radial gap. */
                sLX=v.x;sLY=v.y+v.radius-32*(v.radius-v.radius/4)/v.uplift;
                sCheck=sAttempt=0;sPhase=4;return 0;
            }
            if(sType==ATLAS_GEO_SINKHOLE)
            {
                struct AtlasKarst karst;struct AtlasPlanSample plan;
                AtlasKarst_Site(sNode,&karst);sCX=karst.x;sCY=karst.y;
                sMouthDX=AtlasTerrain_GroundHeight(sCX+6,sCY,&plan)/8+1;
                sWX=0;sDX=karst.radius+128;sPhase=35;return 0;
            }
            if(sType==ATLAS_GEO_MESA)
            {
                struct AtlasMesa mesa;AtlasMesa_Site(sNode,&mesa);
                sCX=mesa.x;sCY=mesa.y;sWX=0;sDX=mesa.radius+512;sPhase=31;return 0;
            }
            if(HillsTarget()){sTrial=0;sPhase=49;return 0;}
            if(sType==ATLAS_GEO_DISTRIBUTARY){sPhase=42;return 0;}
            if(sType==ATLAS_GEO_SEA_CLIFF)
            {sPhase=34;return 0;}
            if(GroundBoundary())
            {
                if(sType==ATLAS_GEO_ROCK_SAND)
                {
                    struct AtlasVolcano volcano;struct AtlasMesa mesa;
                    if(AtlasVolcano_Site(sNode,&volcano)){sCX=volcano.x;sCY=volcano.y;}
                    else if(AtlasMesa_Site(sNode,&mesa)){sCX=mesa.x;sCY=mesa.y;}
                }
                sPhase=20;return 0;
            }
            if(sType==ATLAS_GEO_RIVER || sType==ATLAS_GEO_VALLEY || sType==ATLAS_GEO_FLOODPLAIN || sType==ATLAS_GEO_CANYON || sType==ATLAS_GEO_CREEK || sType==ATLAS_GEO_DISTRIBUTARY || MouthTarget() || sType==ATLAS_GEO_TRIBUTARY){u16 height;AtlasWater_Point(sNode,sType==ATLAS_GEO_CANYON?1:2,&sCX,&sCY,&height);}
            if(WetPlain())
            {
                u16 level;AtlasWater_Point(sNode,2,&sCX,&sCY,&level);
                sDirection=sNode/ATLAS_PLAN_WIDTH==gAtlasPlan[sNode].parent/ATLAS_PLAN_WIDTH;
                sTrial=0;sPhase=40;return 0;
            }
            if(sType==ATLAS_GEO_CANYON){sDirection=sNode/ATLAS_PLAN_WIDTH==gAtlasPlan[sNode].parent/ATLAS_PLAN_WIDTH;sTrial=0;u16 level;AtlasWater_Point(sNode,1,&sCX,&sCY,&level);sMouthDX=level/256;sPhase=39;return 0;}
            if(MouthTarget()){sTrial=0;sPhase=11;return 0;}
            if(ReliefTarget()){sTrial=0;sPhase=sType==ATLAS_GEO_FOOTHILLS?10:6;return 0;}
            if(sType==ATLAS_GEO_DUNES){sTrial=0;sPhase=27;return 0;}
            if(sType==ATLAS_GEO_CREEK || sType==ATLAS_GEO_HEADWATER || sType==ATLAS_GEO_FORD){sTrial=0;sPhase=25;return 0;}
            if(sType==ATLAS_GEO_FLOODPLAIN){sDirection=0;sPhase=1;return 0;}
            if(sType==ATLAS_GEO_ICE_SHORE){sDirection=0;sPhase=1;return 0;}
            if (sType>=ATLAS_GEO_FOREST) {sTrial=0;sPhase=17;return 0;}
            sDirection=0;sPhase=1;return 0;
        }
        return 0;
    }
    if(sPhase==11)
    {
        u8 status=AtlasWater_MouthStep(sNode,&sCX,&sCY,&sMouthDX,&sMouthDY);
        if(!status)return 0;
        if(status==1 && sType==ATLAS_GEO_ESTUARY)
        {
            /* Inspect the funnel upstream of its sea cut, where a dry bank
             * need not fit inside the rounded mouth's receiving-water cap. */
            sCX-=sMouthDX;sCY-=sMouthDY;
        }
        sPhase=status==1?12:0;return 0;
    }
    if(sPhase==12)
    {
        if(!Warm(sCX,sCY))return 0;
        AtlasTerrain_Sample(sCX,sCY,&c);
        if(c.waterform!=ATLAS_RIVER){sPhase=0;return 0;}
        sDirection=0;Direction();return 0;
    }
    if(sPhase==49)
    {
        if(sTrial>=256){sPhase=0;return 0;}
        x=sCX+(s32)(sTrial%16)*2-16;y=sCY+(s32)(sTrial/16)*2-16;
        if(!ReadyPoint(x,y))return 0;
        sTrial++;AtlasTerrain_Sample(x,y,&c);
        if(sType==ATLAS_GEO_WOODED_HILLS)
        {if(c.waterform || c.valley!=255 || c.elevation>164 || (c.biome!=ATLAS_FOREST && c.biome!=ATLAS_JUNGLE))return 0;}
        else if(c.landform!=ATLAS_KNOLL)return 0;
        if(AtlasTerrain_Tile(x,y)&0xC00)return 0;
        sLX=x;sLY=y;sCheck=sAttempt=0;sPhase=4;return 0;
    }
    if(sPhase==50)
    {
        x=sLX+(s32)(sSceneAt%13)-6;y=sLY+(s32)(sSceneAt/13)-4;
        if(!ReadyPoint(x,y))return 0;
        u16 tile=AtlasTerrain_Tile(x,y);
        if(AtlasTiles_IsCliff(tile&1023))sSceneWalls++;
        if(AtlasVegetation_IsTree(tile))sSceneTarget++;
        if(sSceneWalls>=3 && (sType!=ATLAS_GEO_WOODED_HILLS || sSceneTarget>=9)){sPhase=9;return 0;}
        if(++sSceneAt<117)return 0;
        sPhase=49;return 0;
    }
    if(sPhase==47)
    {
        if(!Warm(sWX,sWY))return 0;
        AtlasTerrain_Sample(sWX,sWY,&c);
        if(!BoundaryMaterial(sWX,sWY,&c))
        {
            if(BoundaryGreen(sWX,sWY,&c))
            {sLX=sWX;sLY=sWY;sTrial=256;sCheck=sAttempt=0;sPhase=4;}
            else CornerNext();
            return 0;
        }
        sPhase=48;return 0;
    }
    if(sPhase==48)
    {
        if(!Warm(sDX,sDY))return 0;
        AtlasTerrain_Sample(sDX,sDY,&c);
        if(BoundaryMaterial(sDX,sDY,&c))
        {sLX=sDX;sLY=sDY;sTrial=256;sCheck=sAttempt=0;sPhase=4;}
        else CornerNext();
        return 0;
    }
    if(sPhase==46)
    {
        x=sLX+(s32)(sSceneAt%11)-5;y=sLY+(s32)(sSceneAt/11)-3;
        if(!ReadyPoint(x,y))return 0;
        u16 id=AtlasTerrain_Tile(x,y)&1023;
        if(id>=CornerFirst() && id<CornerFirst()+ATLAS_GROUND_NOTCH_COUNT)
        {
            /* Keep a lone corner beside the player, not under the sprite. */
            if(Abs(x-sLX)<=1 && Abs(y-sLY)<=1)
            {sLX=x-2;sLY=y;sCheck=sAttempt=0;sPhase=4;return 0;}
            sPhase=9;return 0;
        }
        if(++sSceneAt<77)return 0;
        CornerNext();
        return 0;
    }
    if(sPhase==45)
    {
        /* Require an actual fragment inside the player's camera, not merely
         * a cold macro cell. Inspect one prepared point per update. */
        x=sLX+(s32)(sSceneAt%11)-5;y=sLY+(s32)(sSceneAt/11)-3;
        if(!ReadyPoint(x,y))return 0;
        if((AtlasTerrain_Tile(x,y)&1023)==ATLAS_ICE_SEA){sPhase=9;return 0;}
        if(++sSceneAt<77)return 0;
        if(++sDirection<4){Direction();sPhase=5;}else sPhase=0;
        return 0;
    }
    if(sPhase==14)
    {
        /* Require both receiving sea and upstream freshwater in the actual
         * camera rectangle, one resumable point per inspector update. The
         * estuary inspector may use the flared bank upstream of the sea edge;
         * the narrower river-mouth inspector still requires both waters. */
        x=sLX+(s32)(sSceneAt%13)-6;y=sLY+(s32)(sSceneAt/13)-4;
        if(!Warm(x,y))return 0;
        AtlasTerrain_Sample(x,y,&c);
        if(c.waterform==ATLAS_SEA)sSceneWalls=1;
        if(c.waterform==ATLAS_RIVER)sSceneTarget=1;
        if(sSceneTarget && (sSceneWalls || sType==ATLAS_GEO_ESTUARY)){sPhase=9;return 0;}
        if(++sSceneAt<117)return 0;
        if(!sTrial && sSceneTarget && !sSceneWalls)
        {
            /* The coast may cross an oblique bank away from the centerline
             * cut. Follow this dry bank downstream to its receiving shore. */
            sTrial=1;sWX=sLX;sWY=sLY;
            sDX=sLX+sMouthDX;sDY=sLY+sMouthDY;
            sPhase=15;return 0;
        }
        if(++sDirection<4)Direction();else sPhase=0;
        return 0;
    }
    if(sPhase==15)
    {
        if(!Warm(sDX,sDY))return 0;
        AtlasTerrain_Sample(sDX,sDY,&c);
        if(c.waterform==ATLAS_SEA){sPhase=16;return 0;}
        if(++sDirection<4)Direction();else sPhase=0;
        return 0;
    }
    if(sPhase==16)
    {
        if(Abs(sDX-sWX)<=1 && Abs(sDY-sWY)<=1)
        {
            sLX=sWX+(sWX>sDX?2:sWX<sDX?-2:0);
            sLY=sWY+(sWY>sDY?2:sWY<sDY?-2:0);
            sCheck=0;sAttempt=0;sPhase=4;return 0;
        }
        x=sWX+(sDX-sWX)/2;y=sWY+(sDY-sWY)/2;
        if(!Warm(x,y))return 0;
        AtlasTerrain_Sample(x,y,&c);
        if(c.waterform){sDX=x;sDY=y;}else{sWX=x;sWY=y;}
        return 0;
    }
    if(sPhase==1)
    {
        if(!Warm(sCX,sCY))return 0;
        AtlasTerrain_Sample(sCX,sCY,&c);
        if(sType==ATLAS_GEO_LAND)
        {
            if(c.waterform){sPhase=0;return 0;}
            sLX=sCX;sLY=sCY;sCheck=0;sAttempt=0;sPhase=4;return 0;
        }
        if(sType==ATLAS_GEO_COAST || sType==ATLAS_GEO_ICE_SHORE)
        {
            /* Search for a sea edge around this low coastal candidate. */
            if(c.waterform){sPhase=0;return 0;}
            sWX=sCX;sWY=sCY;sDX=sCX+ATLAS_WORLD_WIDTH/ATLAS_PLAN_WIDTH;sDY=sCY;sPhase=5;return 0;
        }
        if(!Wet(sCX,sCY)){sPhase=0;return 0;}
        Direction();return 0;
    }
    if(sPhase==5)
    {
        if(!Warm(sDX,sDY))return 0;
        if(!Wet(sDX,sDY))
        {
            if(++sDirection>=4){sPhase=0;return 0;}
            Direction();sPhase=5;return 0;
        }
        x=sWX;y=sWY;sWX=sDX;sWY=sDY;sDX=x;sDY=y;sPhase=3;return 0;
    }
    if(sPhase==2)
    {
        if(!Warm(sDX,sDY))return 0;
        AtlasTerrain_Sample(sDX,sDY,&c);
        if(c.waterform)
        {
            if(++sDirection>=4){sPhase=0;return 0;}
            Direction();return 0;
        }
        sPhase=3;return 0;
    }
    if(sPhase==3)
    {
        if(Abs(sDX-sWX)+Abs(sDY-sWY)<=1)
        {
            s32 offset=sType==ATLAS_GEO_ICE_SHORE?1:sType==ATLAS_GEO_FLOODPLAIN?40:(MouthTarget() || sType==ATLAS_GEO_SEA_CLIFF || sType==ATLAS_GEO_DISTRIBUTARY)?2:4;
            sLX=sDX+(sDX>sWX?offset:sDX<sWX?-offset:0);sLY=sDY+(sDY>sWY?offset:sDY<sWY?-offset:0);
            sCheck=0;sAttempt=0;sPhase=4;return 0;
        }
        x=sWX+(sDX-sWX)/2;y=sWY+(sDY-sWY)/2;
        if(!Warm(x,y))return 0;
        if(Wet(x,y)){sWX=x;sWY=y;}else{sDX=x;sDY=y;}
        return 0;
    }
    if (sPhase==17)
    {
        if (sTrial>=256) {sPhase=0;return 0;}
        x=sCX+((s32)(sTrial%16)-8)*8;y=sCY+((s32)(sTrial/16)-8)*8;
        if (!Warm(x,y)) return 0;
        sTrial++;AtlasTerrain_Sample(x,y,&c);
        if(BloomTarget())
        {
            u16 id=AtlasTerrain_Tile(x,y)&1023;
            if(c.waterform || id<ATLAS_WARM_FLOWER_FIRST || id>=ATLAS_WARM_FLOWER_FIRST+ATLAS_WARM_FLOWER_COUNT)return 0;
            if(sType==ATLAS_GEO_PURPLE_BLOOMS && id>=ATLAS_WARM_FLOWER_FIRST+2)return 0;
            if(sType==ATLAS_GEO_GOLD_BLOOMS && id<ATLAS_WARM_FLOWER_FIRST+2)return 0;
            sLX=x-2;sLY=y;sCheck=sAttempt=0;sPhase=4;return 0;
        }
        u8 target=sType==ATLAS_GEO_TAIGA?ATLAS_TAIGA
            :sType==ATLAS_GEO_FOREST || sType==ATLAS_GEO_GROVE?ATLAS_FOREST:sType==ATLAS_GEO_DESERT?ATLAS_DESERT:sType==ATLAS_GEO_TUNDRA?ATLAS_TUNDRA:ATLAS_WETLAND;
        if (c.waterform || (GroveTarget() && (c.landform==ATLAS_COAST || c.elevation>=175 || AtlasMountain_Relief(x,y,&c))) || (sType==ATLAS_GEO_PLATEAU
            ? AtlasRegion_At(x,y)!=ATLAS_REGION_PLATEAU : sType==ATLAS_GEO_ISLAND?FALSE:c.biome!=target))
        {if (sTrial==1) sPhase=0;return 0;}
        sLX=x;sLY=y;sCheck=sAttempt=0;sPhase=4;return 0;
    }
    if(sPhase==10)
    {
        /* Macro notes are interpolated at runtime. Reject weak/steep regions
         * before spending thousands of local probes on a missing low contour. */
        if(!Warm(sCX,sCY))return 0;
        AtlasTerrain_Sample(sCX,sCY,&c);
        sPhase=c.waterform || c.elevation<174 || c.elevation>188?0:6;
        return 0;
    }
    if(sPhase==6)
    {
        bool8 foothill48=sType==ATLAS_GEO_FOOTHILLS && AtlasWorld_Generation()>=48;
        unsigned limit=foothill48?256:4096;
        if(foothill48 && !sTrial)
        {
            // The new mountain foot fades up from the real 179 datum.
            // Don't exhaust a whole search on a macro node whose actual
            // nearby ground cannot contain the first raised contour.
            if(!Warm(sCX,sCY))return 0;
            AtlasTerrain_Sample(sCX,sCY,&c);
            bool8 ordinary;
            AtlasMountain_ProfileArt48(sCX,sCY,&c,NULL,&ordinary);
            if(c.waterform || c.elevation>194 || c.elevation<168
                || (ordinary && c.elevation<183)){sPhase=0;return 0;}
        }
        for(i=0;i<32 && sTrial<limit;i++)
        {
            u16 trial=sTrial++;
            // Inspect a compact camera-scale foothill window per eligible
            // macro node, then yield to another node. Legacy mountains
            // retain the original broad 64x64 probe order exactly.
            unsigned span=foothill48?16:64;
            x=sCX+((s32)(trial%span)-(s32)span/2)*8;y=sCY+((s32)(trial/span)-(s32)span/2)*8;
            u8 probe=sType==ATLAS_GEO_FOOTHILLS?2:sType==ATLAS_GEO_RIDGE?1:
                (sType==ATLAS_GEO_MOUNTAIN && AtlasWorld_Generation()>=35)?3:0;
            if(!AtlasMountain_Probe(x,y,probe))continue;
            sLX=x;sLY=y;sPhase=7;return 0;
        }
        if(sTrial>=limit)sPhase=0;
        return 0;
    }
    if(sPhase==7)
    {
        u8 relief;
        if(!Warm(sLX,sLY))return 0;
        AtlasTerrain_Sample(sLX,sLY,&c);relief=AtlasMountain_Relief(sLX,sLY,&c);
        if(c.waterform || (sType==ATLAS_GEO_FOOTHILLS
            ? ((relief&0x70)!=0x10 || (relief&0x80) || !AtlasMountain_Foothill(sLX,sLY,&c))
            : (c.elevation<=175 || (sType==ATLAS_GEO_RIDGE?(relief&0x70)!=0x30:
                (sType==ATLAS_GEO_MOUNTAIN && AtlasWorld_Generation()>=35)?
                    ((relief&0x70)==0 || (relief&0x70)>0x30):!(relief&0x80)))))
        {sPhase=6;return 0;}
        sCheck=0;sAttempt=0;sPhase=4;return 0;
    }
    if(sPhase==8)
    {
        u16 tile;
        if(sType==ATLAS_GEO_MOUNTAIN && sSceneAt>=22)
        {
            /* After the cheap cliff cross-ray filter, look off-axis for
             * sparse stones, one viewport point per menu update. */
            u8 at=sSceneAt-22;
            x=sLX+(s32)(at%13)-6;y=sLY+(s32)(at/13)-4;
        }
        else
        {
            x=sLX+(sSceneAt<13?(s32)sSceneAt-6:0);
            y=sLY+(sSceneAt<13?0:(s32)sSceneAt-17);
        }
        if(!ReadyPoint(x,y))return 0;
        tile=AtlasTerrain_Tile(x,y);
        if(AtlasTiles_IsCliff(tile&1023))sSceneWalls++;
        if(sType==ATLAS_GEO_MOUNTAIN)
        {
            u16 id=tile&1023;
            if(id>=ATLAS_NATURE_PASS_FIRST && id<ATLAS_NATURE_PASS_FIRST+ATLAS_NATURE_PASS_COUNT)sSceneTarget++;
            else if(AtlasWorld_Generation()>=35 && !(tile&0xC00))
            {
                // The real rocky or grassy terrace is also a valid
                // mountain shoulder: it need not use the legacy pass
                // pebble art. Keep the visible native cliff requirement.
                u16 floor,sem=AtlasTiles_Describe(x,y,&floor);
                if(!(sem&3) && (sem&0x70)>=0x10 && (sem&0x70)<=0x30)sSceneTarget++;
            }
        }
        else if(sType==ATLAS_GEO_VALLEY)
        {AtlasTerrain_Sample(x,y,&c);if(c.waterform==ATLAS_RIVER)sSceneTarget++;}
        if(sType==ATLAS_GEO_MOUNTAIN && sSceneWalls && sSceneTarget)
        {sPhase=9;}
        else
        {
            sSceneAt++;
            if(sSceneAt==22 && !sSceneWalls && !(sType==ATLAS_GEO_VALLEY && AtlasWorld_Generation()>=9)){sPhase=ReliefTarget()?6:0;return 0;}
            if(sSceneAt<(sType==ATLAS_GEO_MOUNTAIN?139:22))return 0;
            if((!sSceneWalls && !(sType==ATLAS_GEO_VALLEY && AtlasWorld_Generation()>=9)) || ((sType==ATLAS_GEO_VALLEY || sType==ATLAS_GEO_MOUNTAIN) && !sSceneTarget))
            {sPhase=ReliefTarget()?6:0;return 0;}
        }
        sPhase=9;
    }
    if(sPhase==61)
    {
        /* A semantic shore/savanna boundary can render as sand on both
         * sides. Require a visible final sand/grass border, yielding after
         * each prepared tile just like the other scene inspections. */
        x=sLX+(s32)(sSceneAt%13)-6;y=sLY+(s32)(sSceneAt/13)-4;
        if(!ReadyPoint(x,y))return 0;
        if(AtlasTiles_IsSandBorder(AtlasTerrain_Tile(x,y)&1023))sPhase=9;
        else if(++sSceneAt>=117)
        {
            if(++sDirection<4)SandDirection();else sPhase=0;
        }
        return 0;
    }
    if(sPhase==9)
    {
        gAtlasGeoResult.distance = (SwimTarget() || sType == ATLAS_GEO_FORD) ? sDX - sWX + 2 : 0;
        gAtlasGeoResult.x=Wrap(sLX);gAtlasGeoResult.y=sLY;
        gAtlasGeoResult.landmass=gAtlasPlan[sNode].continent;gAtlasGeoResult.node=sNode;gAtlasGeoResult.type=sType;
        if(sType==ATLAS_GEO_LAND)sLastLand=gAtlasGeoResult.landmass;
        gAtlasGeoStatus=1;return 1;
    }
    /* Validate the actual 3x3 walking patch using final art/collision, not
     * macro classification. Each call yields after one point query. */
    x=sLX+sCheck%3-1;y=sLY+sCheck/3-1;
    if(!ReadyPoint(x,y))return 0;
    if(y<=-ATLAS_WORLD_HALF_HEIGHT+12 || y>=ATLAS_WORLD_HALF_HEIGHT-12 || (AtlasTerrain_Tile(x,y)&0xC00))
    {
        if(sType==ATLAS_GEO_CAVE){sPhase=56;return 0;}
        if(CascadeTarget()){sPhase=++sDirection<2?51:0;return 0;}
        if(HillsTarget()){sPhase=49;return 0;}
        if(sType==ATLAS_GEO_DISTRIBUTARY){if(++sDirection<4)Direction();else sPhase=0;return 0;}
        if(WetPlain()){sPhase=40;return 0;}
        if(sType==ATLAS_GEO_CANYON){sPhase=37;return 0;}
        if(sType==ATLAS_GEO_SEA_CLIFF)
        {if(++sDirection<4){Direction();sPhase=5;}else sPhase=0;return 0;}
        if(sType==ATLAS_GEO_VOLCANO || sType==ATLAS_GEO_MESA || sType==ATLAS_GEO_SINKHOLE){sPhase=0;return 0;}
        if(GroundBoundary()){sDirection++;SandDirection();return 0;}
        if(sType==ATLAS_GEO_DUNES){sPhase=27;return 0;}
        if(sType==ATLAS_GEO_CREEK || sType==ATLAS_GEO_HEADWATER){sPhase=25;return 0;}
        if(sType==ATLAS_GEO_FLOODPLAIN)
        {if(++sDirection<4)Direction();else sPhase=0;return 0;}
        if(sType==ATLAS_GEO_ICE_SHORE)
        {if(++sDirection<4){Direction();sPhase=5;}else sPhase=0;return 0;}
        if (sType>=ATLAS_GEO_FOREST) {sPhase=17;return 0;}
        if(++sAttempt<4 && sType!=ATLAS_GEO_LAND && !ReliefTarget())
        {sLX+=sDX>sWX?3:sDX<sWX?-3:0;sLY+=sDY>sWY?3:sDY<sWY?-3:0;sCheck=0;return 0;}
        if(MouthTarget() && ++sDirection<4)Direction();
        else sPhase=ReliefTarget()?6:0;
        return 0;
    }
    if(++sCheck==9)
    {
        if(sType==ATLAS_GEO_CAVE){sPhase=9;return 0;}
        if(CascadeTarget()){sSceneAt=0;sPhase=52;return 0;}
        if(HillsTarget()){sSceneAt=sSceneWalls=sSceneTarget=0;sPhase=50;return 0;}
        if(CornerTarget()){sSceneAt=0;sPhase=46;return 0;}
        if(sType==ATLAS_GEO_SAND_EDGE){sSceneAt=0;sPhase=61;return 0;}
        if(sType==ATLAS_GEO_ICE_SHORE){sSceneAt=0;sPhase=45;return 0;}
        if(sType==ATLAS_GEO_SEA_CLIFF)
        {
            AtlasTerrain_Sample(sLX,sLY,&c);
            if(c.waterform || c.landform!=ATLAS_ROCK_COAST)
            {if(++sDirection<4){Direction();sPhase=5;}else sPhase=0;return 0;}
            sSceneAt=sSceneWalls=sSceneTarget=0;sPhase=33;return 0;
        }
        if(WetPlain())
        {
            AtlasTerrain_Sample(sLX,sLY,&c);
            unsigned target=sType==ATLAS_GEO_BACKSWAMP?ATLAS_BACKSWAMP:ATLAS_LEVEE;
            if(c.waterform || c.landform!=target){sPhase=40;return 0;}
            sSceneAt=0;sPhase=41;return 0;
        }
        if(sType==ATLAS_GEO_CANYON)
        {
            AtlasTerrain_Sample(sLX,sLY,&c);
            if(c.waterform || c.landform!=ATLAS_CANYON){sPhase=37;return 0;}
            sSceneAt=0;sPhase=24;return 0;
        }
        if(sType==ATLAS_GEO_SINKHOLE)
        {
            AtlasTerrain_Sample(sLX,sLY,&c);
            if(c.waterform || c.landform!=ATLAS_SINKHOLE){sPhase=0;return 0;}
            sSceneAt=0;sPhase=24;return 0;
        }
        if(sType==ATLAS_GEO_MESA)
        {
            AtlasTerrain_Sample(sLX,sLY,&c);
            if(c.waterform || c.landform!=ATLAS_MESA){sPhase=0;return 0;}
            sSceneAt=0;sPhase=24;return 0;
        }
        if(sType==ATLAS_GEO_ROCK_EDGE || sType==ATLAS_GEO_SNOW_EDGE || sType==ATLAS_GEO_ROCK_SAND || sType==ATLAS_GEO_ROCK_SNOW)
        {
            u16 id=AtlasTerrain_Tile(sLX,sLY)&1023;
            unsigned first=sType==ATLAS_GEO_ROCK_SNOW?ATLAS_ROCK_SNOW_EDGE_FIRST:sType==ATLAS_GEO_ROCK_SAND?ATLAS_ROCK_SAND_EDGE_FIRST:sType==ATLAS_GEO_ROCK_EDGE?ATLAS_ROCK_GROUND_EDGE_FIRST:ATLAS_SNOW_GROUND_EDGE_FIRST;
            if((id>=first && id<first+ATLAS_MATERIAL_GROUND_EDGE_COUNT)
             || (sType==ATLAS_GEO_ROCK_EDGE && AtlasTiles_IsMaterialBorder(id,FALSE))
             || (sType==ATLAS_GEO_SNOW_EDGE && AtlasTiles_IsMaterialBorder(id,TRUE)))sPhase=9;
            else if(++sDirection<4)SandDirection();else sPhase=0;
            return 0;
        }
        if(sType==ATLAS_GEO_DUNES){sSceneAt=0;sPhase=29;return 0;}
        if(sType==ATLAS_GEO_DISTRIBUTARY)
        {if(AtlasWater_DistributaryNear(sLX,sLY,4))sPhase=9;else if(++sDirection<4)Direction();else sPhase=0;return 0;}
        if(sType==ATLAS_GEO_HEADWATER)
        {sPhase=AtlasWater_HeadwaterNear(sLX,sLY,8)?9:25;return 0;}
        if(sType==ATLAS_GEO_CREEK)
        {sPhase=AtlasWater_CreekNear(sLX,sLY,8)?9:25;return 0;}
        if(sType==ATLAS_GEO_FLOODPLAIN)
        {
            AtlasTerrain_Sample(sLX,sLY,&c);
            struct AtlasVolcano volcano;
            if(AtlasPlace_FloodplainGround(&c)
             && !AtlasVolcano_Sample(sLX,sLY,&volcano)){sSceneAt=0;sPhase=30;}
            else if(++sDirection<4)Direction();else sPhase=0;
            return 0;
        }
        if(sType==ATLAS_GEO_VOLCANO){sSceneAt=0;sPhase=24;return 0;}
        if (GroveTarget()) {sSceneAt=sSceneTarget=0;sPhase=18;return 0;}
        if(MouthTarget()){sSceneAt=sSceneWalls=sSceneTarget=0;sPhase=14;return 0;}
        if(ReliefTarget() || sType==ATLAS_GEO_VALLEY || sType==ATLAS_GEO_VOLCANO)
        {
            if(sType==ATLAS_GEO_VALLEY)
            {
                AtlasTerrain_Sample(sLX,sLY,&c);
                if((AtlasWorld_Generation()<9 && c.elevation<=175) || c.valley>1){sPhase=0;return 0;}
            }
            sSceneAt=sSceneWalls=sSceneTarget=0;sPhase=8;
        }
        else sPhase=9;
    }
    return gAtlasGeoStatus;
}
