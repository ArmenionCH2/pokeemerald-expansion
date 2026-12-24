/* Generation 37 hydraulic contract. Frozen gen36 references come from
 * immutable master 4dacddbb before changes. The synthetic ring only exercises
 * stale/ready guards; the natural windows below use actual planner, terrain,
 * tile rendering, stream load and geographic search through normal APIs. */
#include "../../src/atlas_stream.c"
#include "atlas_hydraulic.h"
#include "atlas_cascade_art.h"
#include "atlas_geo.h"
#include "atlas_climb.h"
#include "atlas_tile_rules.h"
#include <assert.h>
#include <stdio.h>

static const struct {u32 seed,hash;s32 places[2][2];} sites[]={
    {0,0x99d9dc92u,{{2500279,3404742},{37553153,5532717}}},
    {1571784640u,0x34606030u,{{25052298,-2127993},{39655636,4255932}}},
    {2928217779u,0xd3ff59bbu,{{33412339,-4255968},{15042093,3404742}}},
    {1704718496u,0x8515a759u,{{28399088,-1702398},{28379694,-5107158}}},
    {3833228140u,0x797ef817u,{{30072900,-851208},{8767830,3404742}}},
};
enum { CHUNKS=18, TILES=400 };
static struct AtlasCell historical[CHUNKS][TILES];
static u16 map[1190],backup[1190],stale[1190];
static u32 hash;
static unsigned phases[5], historicalFallback, fixedFallback, oldWetChanged, oldLandHeightChanged, currentWet;
static unsigned checked, wraps, staleRefusals, connectedFall, connectedRapid;
static const u8 neighbors[8]={1,5,7,3,2,8,6,0};

static void Feed(u32 value)
{
    for(unsigned i=0;i<4;i++){hash^=value&255;hash*=16777619u;value>>=8;}
}
static void Begin(u32 seed,unsigned gen)
{
    assert(AtlasWorld_SetGeneration(gen));assert(AtlasPlan_Begin(seed));
    while(!AtlasPlan_Step(256)){}
    AtlasStream_Reset();
}
static u16 Entry(u16 id){return PACK_ELEVATION(3)|PACK_COLLISION(1)|id;}
static u16 Semantic(unsigned role){return (180<<8)|ATLAS_RIVER|(role<<4);}

static void BindSynthetic(s32 centerX)
{
    assert(AtlasWorld_SetGeneration(37));
    AtlasStream_Reset();gAtlasPlanReady=FALSE;
    sActive=TRUE;sMap=map;sMapX=centerX-17;sMapY=-17;
    sCenterX=centerX;sCenterY=0;sX=centerX-HALF;sY=-HALF;sPX=0;sPY=0;
    sLeft=sX;sRight=sX+SIDE;sTop=sY;sBottom=sY+SIDE;sEdge=4;sAt=0;
    for(unsigned i=0;i<SIDE*SIDE;i++)
    {
        sEntries[i]=READY|SAMPLED|Entry(558);
        sSemantics[i]=Semantic(0);
    }
    for(unsigned i=0;i<1190;i++)map[i]=Entry(558);
    memcpy(stale,map,sizeof(map));
}
static void CheckHydraulicCount(void)
{
    unsigned expected=0;
    for(unsigned i=0;i<SIDE*SIDE;i++)
        expected+=(sEntries[i]&SAMPLED) && (sSemantics[i]&3)==ATLAS_RIVER
            && (sSemantics[i]&0xF0)!=0;
    assert(expected==sHydraulicCount);
    assert(AtlasStream_HasHydraulics()==(sActive && expected!=0));
}

static void Change(unsigned x,unsigned y,u16 entry,u16 sem,bool8 ready)
{
    s32 at=Index(sMapX+x,sMapY+y);assert(at>=0);
    InvalidateSlot(at);
    PublishSemantic(at,sem);
    sEntries[at]=(ready?READY|SAMPLED:SAMPLED)|entry;
    map[y*35+x]=ready?entry:0x3401;
    CheckHydraulicCount();
}

static void CheckWords(u16 entry,u16 semantic,const u16 words[8])
{
    unsigned id=entry&1023,role=AtlasHydraulic_Role(semantic);
    const u16 *native=id<512?gAtlasPrimaryMetatiles+8*id:gAtlasNatureMetatiles+8*(id-512);
    assert(role>=1&&role<=4);
    for(unsigned q=0;q<4;q++)
    {
        assert(words[q]==(0x1000u|((unsigned)gAtlasFlowFirst+4*(role-1)+q)));
        assert(words[q+4]==native[q+4]); // all material/mask-specific bank graphics retained
    }
}

static void SyntheticMasks(void)
{
    unsigned n=0,fallback=0;
    for(unsigned material=0;material<4;material++)
    for(unsigned mask=0;mask<256;mask++)
    for(unsigned role=1;role<=4;role++)
    {
        u16 cells[9]={0},words[8]={0};
        // Every present neighboring water cell is ordinary water. The
        // center alone owns the phase; it cannot lose it when bank art
        // falls back to the native ordinary freshwater metatile.
        for(unsigned i=0;i<8;i++)
            cells[neighbors[i]]=(mask&(1u<<i))?Semantic(0):((180<<8)|(material<<2));
        cells[4]=Semantic(role);
        u16 floor=Entry(ATLAS_FALL_FIRST+role-1);
        u16 entry=AtlasTiles_Render(floor,cells);
        assert((entry&0xFC00)==(PACK_ELEVATION(3)|PACK_COLLISION(1)));
        assert(AtlasHydraulic_Role(cells[4])==role);
        assert(!AtlasHydraulic_Swimmable(entry,cells[4]));
        assert(AtlasCascade_Compose(entry,cells[4],gAtlasFlowFirst,words));
        CheckWords(entry,cells[4],words);
        if(AtlasSwim_Water(entry))fallback++;
        // Compatibility: ordinary water does not acquire a blocked
        // hydraulic state merely from the bank's material or a dry height.
        assert(!AtlasHydraulic_Role((180<<8)|(material<<2)|ATLAS_RIVER));
        n++;
    }
    assert(fallback>0);
    printf("PASS %u synthetic mask/material/phase combinations (%u ordinary-water-ID fallback hazards)\n",n,fallback);
}

static void SyntheticReady(void)
{
    for(unsigned seam=0;seam<2;seam++)
    {
        BindSynthetic(seam?ATLAS_WORLD_WIDTH-1:0);
        assert(AtlasStream_Swimmable(map,17,17));
        assert(AtlasStream_Depth(map,17,17)==6);
        unsigned center=17*35+17;
        for(unsigned role=1;role<=4;role++)
        {
            u16 words[8],depthWords[4];
            // Identical native ordinary water ID with a new semantic
            // hydraulic phase proves movement is not tied to artwork.
            Change(17,17,Entry(558),Semantic(role),TRUE);
            assert(AtlasHydraulic_Role(Semantic(role))==role);
            assert(AtlasStream_HydraulicRole(map,17,17)==role);
            assert(!AtlasStream_Swimmable(map,17,17));
            assert(!AtlasStream_Ford(map,17,17,NULL));
            assert(!AtlasStream_Depth(map,17,17));
            assert(!AtlasStream_Diveable(map,17,17));
            assert(!AtlasStream_SurfaceWater(map,17,17,depthWords));
            assert(AtlasStream_Depth(map,18,17)==1);
            assert(AtlasStream_Depth(map,19,17)==2);
            assert(AtlasStream_Depth(map,20,17)==3);
            assert(AtlasCascade_Read(map,17,17,558,words));
            CheckWords(Entry(558),Semantic(role),words);
            assert(AtlasStream_Bed(map,17,17,words));
            for(unsigned q=0;q<4;q++)assert(!words[q+4]); // no wet life/food overlay
            assert(!AtlasStream_HydraulicRole(stale,17,17));
            assert(!AtlasStream_Swimmable(stale,17,17));
            assert(!AtlasCascade_Read(stale,17,17,558,words));
            assert(!AtlasCascade_Read(map,17,17,557,words));
            map[center]=Entry(557); // same map pointer, stale/forged metatile
            assert(!AtlasStream_HydraulicRole(map,17,17));
            assert(!AtlasStream_Swimmable(map,17,17));
            assert(!AtlasCascade_Read(map,17,17,557,words));
            Change(17,17,Entry(558),Semantic(role),FALSE);
            assert(!AtlasStream_HydraulicRole(map,17,17));
            assert(!AtlasStream_Swimmable(map,17,17));
            assert(!AtlasCascade_Read(map,17,17,558,words));
            assert(!AtlasStream_Depth(map,17,17));
            Change(17,17,Entry(558),Semantic(0),TRUE);
            assert(AtlasStream_Swimmable(map,17,17));
            assert(!AtlasCascade_Read(map,17,17,558,words));
            staleRefusals+=3;
        }
        // Reserved river role bits outside the supported phases fail
        // closed, do not silently become ordinary swimmable water.
        for(unsigned role=5;role<=15;role++)
        {
            u16 words[8];
            Change(17,17,Entry(558),Semantic(role),TRUE);
            assert(!AtlasStream_Swimmable(map,17,17));
            assert(!AtlasCascade_Read(map,17,17,558,words));
        }
    }
    // A usable-looking polar apron is not part of the physical world.
    // The first legal river row is shallow when the exterior is invalid.
    BindSynthetic(0);
    sMapY-=ATLAS_WORLD_HALF_HEIGHT;sY-=ATLAS_WORLD_HALF_HEIGHT;sCenterY-=ATLAS_WORLD_HALF_HEIGHT;
    sTop-=ATLAS_WORLD_HALF_HEIGHT;sBottom-=ATLAS_WORLD_HALF_HEIGHT;
    assert(!AtlasStream_Swimmable(map,17,16));
    assert(AtlasStream_Swimmable(map,17,17));
    assert(AtlasStream_Depth(map,17,17)==1);
    Change(17,16,Entry(558),Semantic(ATLAS_HYDRAULIC_FACE),TRUE);
    assert(!AtlasStream_HydraulicRole(map,17,16));
    assert(!AtlasCascade_Read(map,17,16,558,(u16[8]){0}));
    assert(!AtlasStream_Diveable(map,17,16));
    // Invalid role, terrain type, packed flags and graphic range never
    // write output or claim that a dry tile is a hydraulic feature.
    u16 words[8]={1,2,3,4,5,6,7,8},sentinel[8]={1,2,3,4,5,6,7,8};
    assert(!AtlasCascade_Compose(Entry(558),Semantic(0),gAtlasFlowFirst,words));
    assert(!AtlasCascade_Compose(Entry(558),Semantic(5),gAtlasFlowFirst,words));
    assert(!AtlasCascade_Compose(Entry(558),(180<<8)|(2<<4)|ATLAS_DRY,gAtlasFlowFirst,words));
    assert(!AtlasCascade_Compose(558,Semantic(2),gAtlasFlowFirst,words));
    assert(!AtlasCascade_Compose(Entry(ATLAS_ICE_SEA),Semantic(2),gAtlasFlowFirst,words));
    assert(!AtlasCascade_Compose(Entry(558),Semantic(2),511,words));
    assert(!AtlasCascade_Compose(Entry(558),Semantic(2),1009,words));
    assert(!AtlasCascade_Compose(Entry(558),Semantic(2),gAtlasFlowFirst,NULL));
    assert(!memcmp(words,sentinel,sizeof(words)));
    printf("PASS %u stale/pending/grafted tile refusals; synthetic hydraulic depth ring distances 0/1/2/3 at wrap seams; polar apron and malformed overlays rejected\n",staleRefusals);
}

static void SampleChunk(unsigned generation,unsigned index,s32 wx,s32 wy)
{
    s32 cx=AtlasTerrain_FloorDiv(wx,20),cy=AtlasTerrain_FloorDiv(wy,20);
    AtlasStream_Reset();assert(AtlasStream_Load(map,cx,cy));CheckHydraulicCount();memcpy(backup,map,sizeof(map));
    for(int y=7;y<27;y++)
    {
        u16 row[20];AtlasTiles_FillRow(row,cx*20,cy*20+y-7,20);
        for(int x=7;x<27;x++)
        {
            s32 px=cx*20+x-7,py=cy*20+y-7;
            struct AtlasCell c,alternate;AtlasTerrain_Sample(px,py,&c);
            AtlasTerrain_Sample(px+ATLAS_WORLD_WIDTH,py,&alternate);assert(!memcmp(&c,&alternate,sizeof(c)));wraps++;
            Feed(c.elevation);Feed(c.temperature);Feed(c.moisture);Feed(c.biome);Feed(c.landform);
            Feed(c.humidity);Feed(c.seasonalRange);Feed(c.waterform);Feed(c.valley);
            u16 tile,sem,floor;
            assert(AtlasStream_ReadLocalSemantics(map,x,y,&tile,&sem));
            assert(tile==row[x-7]&&tile==AtlasTerrain_Tile(px,py)&&tile==AtlasTerrain_Tile(px-ATLAS_WORLD_WIDTH,py));
            assert(sem==AtlasTiles_Describe(px,py,&floor));
            assert((sem&3)==c.waterform);
            Feed(tile);Feed(sem);Feed(floor);Feed(AtlasRules_Attributes(tile));Feed(AtlasRules_Placement(tile));
            bool8 wet=AtlasStream_Swimmable(map,x,y),ford=AtlasStream_Ford(map,x,y,NULL);
            u16 depth=AtlasStream_Depth(map,x,y);
            bool8 dive=AtlasStream_Diveable(map,x,y);
            assert(dive==(depth>=ATLAS_DIVE_MIN_METERS));
            Feed(wet);Feed(ford);Feed(depth);Feed(dive);
            Feed((u8)AtlasStream_Grade(map,x,y,x+1,y));Feed((u8)AtlasStream_Grade(map,x,y,x,y+1));
            struct AtlasCell *old=&historical[index][(y-7)*20+x-7];
            unsigned proposed=c.waterform==ATLAS_RIVER&&c.landform>=ATLAS_FALL_LIP&&c.landform<=ATLAS_RAPID
                ? c.landform-ATLAS_FALL_LIP+1:0;
            if(generation==36)
            {
                *old=c;
                assert(wet==AtlasSwim_Water(tile));
                assert(!AtlasStream_HydraulicRole(map,x,y));
                historicalFallback+=proposed&&wet;
                continue;
            }
            checked++;
            // Only bed geometry and immediate bank fit may change. Macro
            // water footprint, valley ownership and soil plan remain fixed.
            assert(c.waterform==old->waterform);
            assert(c.valley==old->valley);
            oldLandHeightChanged+=(old->waterform==ATLAS_DRY&&old->elevation!=c.elevation);
            oldWetChanged+=(old->waterform==ATLAS_RIVER&&old->elevation!=c.elevation);
            unsigned role=AtlasHydraulic_Role(sem);
            assert(role==proposed && role==AtlasStream_HydraulicRole(map,x,y));
            assert(wet==AtlasHydraulic_Swimmable(tile,sem));
            if(role)
            {
                u16 words[8],depthWords[4];
                phases[role]++;
                assert((tile&0xFC00)==(PACK_ELEVATION(3)|PACK_COLLISION(1)));
                assert(!wet&&!ford&&!depth&&!dive);
                assert(!AtlasFord_At(px,py));
                assert(!AtlasStream_SurfaceWater(map,x,y,depthWords));
                assert(AtlasCascade_Read(map,x,y,tile&1023,words));
                CheckWords(tile,sem,words);
                fixedFallback+=AtlasSwim_Water(tile);
            }
            else if(wet)
            {
                currentWet++;
                assert(!AtlasCascade_Read(map,x,y,tile&1023,(u16[8]){0}));
            }
        }
    }
    assert(!memcmp(backup,map,sizeof(map)));
}
/* Ordinary stream scheduling, not player traversal permission: the cursor
 * advances at running cadence across two chunk seams toward a real site.
 * No cold terrain query may prepare the ring during this receipt. */
static unsigned warmSteps,warmRoles;
static void CheckWarm(s32 x,s32 y)
{
    enum { STEPS=40, SIDE_LENGTH=5 };
    struct { s32 x,y; u16 entry,semantic; bool8 wet; } observations[(STEPS+1)*SIDE_LENGTH*SIDE_LENGTH];
    unsigned count=0, before=warmRoles;
    s32 start=x-STEPS,cx=AtlasTerrain_FloorDiv(start,20),cy=AtlasTerrain_FloorDiv(y,20);
    AtlasWater_Reset();AtlasStream_Reset();assert(AtlasStream_Load(map,cx,cy));CheckHydraulicCount();
    for(unsigned f=0;f<80;f++) {AtlasStream_Tick(cx,cy,start-cx*20,y-cy*20);CheckHydraulicCount();}
    for(s32 wx=start;wx<=x;wx++)
    {
        if(wx!=start)
        {
            assert(AtlasStream_CanStep(4));
            s32 next=AtlasTerrain_FloorDiv(wx,20);
            if(next!=cx){cx=next;assert(AtlasStream_Load(map,cx,cy));CheckHydraulicCount();}
            for(unsigned f=0;f<8;f++){AtlasStream_Tick(cx,cy,wx-cx*20,y-cy*20);CheckHydraulicCount();}
            warmSteps++;
        }
        for(int dy=-2;dy<=2;dy++)for(int dx=-2;dx<=2;dx++)
        {
            s32 lx=wx+dx-cx*20+7,ly=y+dy-cy*20+7;
            u16 entry,semantic;assert(AtlasStream_ReadLocalSemantics(map,lx,ly,&entry,&semantic));
            observations[count].x=wx+dx;
            observations[count].y=y+dy;
            observations[count].entry=entry;
            observations[count].semantic=semantic;
            observations[count].wet=AtlasStream_Swimmable(map,lx,ly);
            if(AtlasHydraulic_Role(semantic))
            {
                u16 words[8];
                assert(!observations[count].wet);
                assert(AtlasCascade_Read(map,lx,ly,entry&1023,words));
                CheckWords(entry,semantic,words);
                warmRoles++;
            }
            count++;
        }
    }
    assert(gAtlasCacheMisses==1&&gAtlasCacheHits==2&&!gAtlasStreamWaits);
    for(unsigned i=0;i<count;i++)
    {
        u16 floor;
        assert(observations[i].entry==AtlasTerrain_Tile(observations[i].x,observations[i].y));
        assert(observations[i].semantic==AtlasTiles_Describe(observations[i].x,observations[i].y,&floor));
        assert(observations[i].wet==AtlasHydraulic_Swimmable(observations[i].entry,observations[i].semantic));
    }
    printf("Warm two-chunk approach to (%d,%d): 40 steps, %u exact visible observations, %u live hydraulic role reads\n",x,y,count,warmRoles-before);
}
static void CheckGeographic(bool8 fall)
{
    AtlasGeo_Begin(fall?ATLAS_GEO_WATERFALL:ATLAS_GEO_RAPIDS);
    unsigned steps=0;
    while(!AtlasGeo_Step())assert(++steps<10000000);
    assert(gAtlasGeoStatus==1);
    s32 x=gAtlasGeoResult.x,y=gAtlasGeoResult.y;
    for(int dy=-1;dy<=1;dy++)for(int dx=-1;dx<=1;dx++)
        assert(!(AtlasTerrain_Tile(x+dx,y+dy)&0xC00));
    // A complete natural sequence, not a synthetic role sequence or a
    // single scenery tile. Check both banks and direction of actual bed.
    unsigned length=fall?5:3;
    bool8 found=FALSE;
    for(int dx=-10;dx<=10&&!found;dx++)for(int dy=-8;dy<=8&&!found;dy++)
    {
        struct AtlasCell cells[7];
        for(unsigned n=0;n<length+2;n++)AtlasTerrain_Sample(x+dx,y+dy+(s32)n-1,&cells[n]);
        bool8 good=cells[0].waterform==ATLAS_RIVER&&cells[length+1].waterform==ATLAS_RIVER
            && !AtlasHydraulic_LandformRole(&cells[0])&&!AtlasHydraulic_LandformRole(&cells[length+1]);
        for(unsigned n=1;n<=length&&good;n++)
        {
            unsigned role=fall?(n==1?ATLAS_HYDRAULIC_LIP:n==length?ATLAS_HYDRAULIC_FOAM:ATLAS_HYDRAULIC_FACE):ATLAS_HYDRAULIC_RAPID;
            if(AtlasHydraulic_LandformRole(&cells[n])!=role)good=FALSE;
            if(n>1 && cells[n-1].elevation!=cells[n].elevation+1)good=FALSE;
        }
        if(good && (cells[0].elevation<cells[1].elevation || cells[length+1].elevation>cells[length].elevation))good=FALSE;
        if(good)found=TRUE;
    }
    printf("GEO %s at (%d,%d), bounded steps%u, connected %u-row descent=%u\n",fall?"fall":"rapid",x,y,steps,length,found);
    assert(found);
    if(fall)connectedFall++;else connectedRapid++;
    CheckWarm(x,y);
}
int main(void)
{
    setbuf(stdout,NULL);
    assert(AtlasWorld_SetGeneration(37));
    SyntheticMasks();SyntheticReady();
    for(unsigned i=0;i<sizeof(sites)/sizeof(*sites);i++)
    {
        Begin(sites[i].seed,36);
        u32 checksum=gAtlasPlanStats.checksum,habitat=gAtlasPlanStats.habitatChecksum;
        hash=2166136261u;Feed(checksum);Feed(habitat);
        unsigned index=0;
        for(int j=0;j<2;j++)for(int dy=-1;dy<=1;dy++)for(int dx=-1;dx<=1;dx++)
            SampleChunk(36,index++,sites[i].places[j][0]+dx*20,sites[i].places[j][1]+dy*20);
        if(hash!=sites[i].hash)fprintf(stderr,"Historical36 seed %u: expected %08x, got %08x\n",sites[i].seed,sites[i].hash,hash);
        assert(hash==sites[i].hash);
        Begin(sites[i].seed,37);
        assert(gAtlasPlanStats.checksum==checksum&&gAtlasPlanStats.habitatChecksum==habitat);
        index=0;
        for(int j=0;j<2;j++)for(int dy=-1;dy<=1;dy++)for(int dx=-1;dx<=1;dx++)
            SampleChunk(37,index++,sites[i].places[j][0]+dx*20,sites[i].places[j][1]+dy*20);
        printf("Frozen generation36 hydraulic windows seed=%u %08x; gen37 water footprint/checksums intact\n",sites[i].seed,sites[i].hash);
        CheckGeographic(TRUE);CheckGeographic(FALSE);
    }
    assert(phases[1]&&phases[2]&&phases[3]&&phases[4]&&currentWet&&fixedFallback);
    assert(warmSteps==400 && warmRoles);
    printf("PASS %u warm stream steps across 20 chunk seams, no frontier waits and %u live hydraulic observations\n",warmSteps,warmRoles);
    printf("PASS %u current actual tiles, %u longitude wrap equivalences, %u old fallback hazards (now %u role-protected rendered fallbacks), phase counts %u/%u/%u/%u, %u ordinary wet, %u/%u connected GEO sequences; local changed bed=%u bank=%u\n",
       checked,wraps,historicalFallback,fixedFallback,phases[1],phases[2],phases[3],phases[4],currentWet,connectedFall,connectedRapid,oldWetChanged,oldLandHeightChanged);
}
