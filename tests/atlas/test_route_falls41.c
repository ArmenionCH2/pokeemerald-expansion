#include "../../src/atlas_stream.c"
#include "atlas_cascade_art.h"
#include "atlas_hydraulic_banks.h"
#include "atlas_native_fall_art.h"
#include "atlas_water.h"
#include "atlas_geo.h"
#include <stdio.h>
#include <assert.h>
/* Frozen from de1bdfee before generation 41: 9,600 actual terrain/ready-art
 * samples spanning direct rows, natural falls and rapids for gen37–40. */
static const struct {u32 seed;s32 sites[2][2];u32 hash[4];} snapshots[]={
    {0,{{2500279,3404742},{37553153,5532717}},{0xe6f58154u,0xd164d8fcu,0xa32ea2e5u,0xa32ea2e5u}},
    {1571784640u,{{25052298,-2127993},{39655636,4255932}},{0xc0eb8e66u,0x8116f0c0u,0x34dfdac6u,0x34dfdac6u}},
    {2928217779u,{{33412339,-4255968},{15042141,3404742}},{0xc3b928d0u,0xd06478acu,0x14cc6867u,0x14cc6867u}},
};
static u16 map[1190];
static void Feed(u32 *hash,u32 v)
{
    for(unsigned i=0;i<4;i++){*hash^=v&255;*hash*=16777619u;v>>=8;}
}
static u32 Measure(u32 seed,unsigned generation)
{
    assert(AtlasWorld_SetGeneration(generation));assert(AtlasPlan_Begin(seed));
    while(!AtlasPlan_Step(256)){}
    u32 hash=2166136261u;
    Feed(&hash,gAtlasPlanStats.checksum);Feed(&hash,gAtlasPlanStats.habitatChecksum);
    for(unsigned s=0;s<sizeof(snapshots)/sizeof(*snapshots);s++)if(snapshots[s].seed==seed)
    for(unsigned v=0;v<2;v++){
        s32 cx=AtlasTerrain_FloorDiv(snapshots[s].sites[v][0],20), cy=AtlasTerrain_FloorDiv(snapshots[s].sites[v][1],20);
        AtlasStream_Reset();assert(AtlasStream_Load(map,cx,cy));
        for(int y=7;y<27;y++){
            u16 row[20];AtlasTiles_FillRow(row,cx*20,cy*20+y-7,20);
            for(int x=7;x<27;x++){
                s32 wx=cx*20+x-7,wy=cy*20+y-7;
                u16 t,sem,floor,words[8];
                struct AtlasCell c;
                AtlasTerrain_Sample(wx,wy,&c);
                assert(AtlasStream_ReadLocalSemantics(map,x,y,&t,&sem));
                assert(t==row[x-7]&&t==AtlasTerrain_Tile(wx,wy));
                assert(sem==AtlasTiles_Describe(wx,wy,&floor));
                Feed(&hash,t);Feed(&hash,sem);Feed(&hash,floor);Feed(&hash,c.elevation);
                Feed(&hash,c.waterform);Feed(&hash,c.landform);
                Feed(&hash,AtlasStream_Swimmable(map,x,y));Feed(&hash,AtlasStream_Ford(map,x,y,NULL));
                Feed(&hash,AtlasStream_Depth(map,x,y));Feed(&hash,AtlasStream_Diveable(map,x,y));
                assert(AtlasRouteFall_Art(map,x,y,t&1023)==ATLAS_ROUTE_FALL_ART_NONE);
                bool8 art=AtlasCascade_Read(map,x,y,t&1023,words);Feed(&hash,art);
                if(art)for(unsigned n=0;n<8;n++)Feed(&hash,words[n]);
                art=AtlasStream_SurfaceWater(map,x,y,words);Feed(&hash,art);
                if(art)for(unsigned n=0;n<4;n++)Feed(&hash,words[n]);
            }
        }
    }
    return hash;
}

static unsigned dryWalls,wetHazards,wetFeet,joins,warmReads,visibleScenes;
static u16 saved[1190],savedEntries[SIDE*SIDE],savedSemantics[SIDE*SIDE];
static unsigned CodeAt(s32 wx,s32 wy)
{
    u16 floor; return AtlasHydraulic_Code(AtlasTiles_Describe(wx,wy,&floor));
}

static void ReadAt(s32 wx,s32 wy,s32 *lx,s32 *ly,u16 *entry,u16 *sem)
{
    *lx=wx-sMapX;*ly=wy-sMapY;
    assert(AtlasStream_ReadLocalSemantics(map,*lx,*ly,entry,sem));
    u16 raw,row;
    assert(*sem==AtlasTiles_Describe(wx,wy,&raw));
    AtlasTiles_FillRow(&row,wx,wy,1);
    assert(row==*entry && row==AtlasTerrain_Tile(wx,wy));
    assert(row==AtlasTerrain_Tile(wx+ATLAS_WORLD_WIDTH,wy));
}

/* A naturally surveyed waterfall must have a complete chute, not only a
 * column of animated tiles or a camera-only foreground over empty grass.
 * Infer it from physical descriptions; do not trust a proposal descriptor. */
static void VerifyScene(s32 playerX,s32 playerY,bool8 warm)
{
    s32 left=0,right=0,lip=0,rows=0;
    bool8 found=FALSE;
    for(int dy=-10;dy<=3&&!found;dy++)for(int dx=-8;dx<=8&&!found;dx++){
        s32 x=playerX+dx,y=playerY+dy;
        if(CodeAt(x,y)!=ATLAS_HYDRAULIC_SMALL_LIP)continue;
        left=right=x;lip=y;found=TRUE;
        while(CodeAt(left-1,y)==ATLAS_HYDRAULIC_SMALL_LIP){assert(x-left<5);left--;}
        while(CodeAt(right+1,y)==ATLAS_HYDRAULIC_SMALL_LIP){assert(right-x<5);right++;}
        rows=1;
        while(CodeAt(x,y+rows)==ATLAS_HYDRAULIC_SMALL_FACE){assert(rows<4);rows++;}
    }
    assert(found);
    s32 width=right-left+1,middle=left+width/2;
    assert(width>=3&&width<=4&&rows>=3&&rows<=4);
    assert(CodeAt(middle,lip+rows)==ATLAS_HYDRAULIC_SMALL_FOOT);
    /* Test actual stock-size screen framing at the GEO landing. At least
     * one real wall on each side and one wet feeder/receiver are visible
     * in the normal 15x10 metatile framebuffer without changing zoom. */
    assert(left-1>=playerX-7&&right+1<=playerX+7);
    assert(lip>=playerY-5&&lip+rows+1<=playerY+4);
    // A four-row fall may need one northward step inside the verified
    // dry 3x3 landing to expose an entire upstream join tile as well.
    s32 viewY=lip-1<playerY-5?playerY-1:playerY;
    assert(lip-1>=viewY-5&&lip+rows+1<=viewY+4);
    visibleScenes++;
    for(int dy=-1;dy<=1;dy++)for(int dx=-1;dx<=1;dx++){
        struct AtlasCell c;AtlasTerrain_Sample(playerX+dx,playerY+dy,&c);
        assert(!c.waterform&&!(AtlasTerrain_Tile(playerX+dx,playerY+dy)&0xc00));
    }

    /* Compare natural witness against the read-only prepared descriptor. */
    unsigned n=AtlasWater_SmallFallCandidates(middle,lip);
    bool8 identified=FALSE;
    struct AtlasSmallFall f;
    for(unsigned i=0;i<n;i++)if(AtlasWater_SmallFallProbe(middle,lip,i,&f)
        && f.x==middle&&f.y==lip){
        assert(f.width==width&&f.rows==rows&&f.top-f.bottom==rows-1);
        identified=TRUE;
    }
    assert(identified);

    printf("GEO compact fall seed=%u player=(%d,%d) lip=(%d..%d,%d), %d by %d\n",
           gAtlasWorldSeed,playerX,playerY,left,right,lip,width,rows);
    s32 cx=AtlasTerrain_FloorDiv(middle,20),cy=AtlasTerrain_FloorDiv(lip,20);
    /* Reload neighboring chunk on a second pass to verify camera binding
     * from either side of a seam. Its seven-tile apron fits the compact
     * chute; avoid deliberately requesting beyond the visible apron. */
    if(warm){
        s32 lc=middle-cx*20,ly=lip-cy*20;
        if(lc<=2)cx--;else if(lc>=17)cx++;
        else if(ly==0)cy--;else if(ly>=17)cy++;
    }
    AtlasStream_Reset();assert(AtlasStream_Load(map,cx,cy));
    memcpy(saved,map,sizeof(saved));
    memcpy(savedEntries,sEntries,sizeof(savedEntries));
    memcpy(savedSemantics,sSemantics,sizeof(savedSemantics));
    u8 top=0,bottom=0;
    for(int dy=-1;dy<=rows+1;dy++){
        unsigned role=dy==0?ATLAS_HYDRAULIC_SMALL_LIP
            : dy>0&&dy<rows?ATLAS_HYDRAULIC_SMALL_FACE
            : dy==rows?ATLAS_HYDRAULIC_SMALL_FOOT:ATLAS_HYDRAULIC_NONE;
        for(s32 wx=left;wx<=right;wx++){
            s32 lx,ly;u16 entry,sem;
            ReadAt(wx,lip+dy,&lx,&ly,&entry,&sem);
            struct AtlasCell c;AtlasTerrain_Sample(wx,lip+dy,&c);
            assert(c.waterform==ATLAS_RIVER&&AtlasHydraulic_Code(sem)==role);
            assert(AtlasHydraulic_LandformCode(&c)==role);
            assert((entry&0x3c00)==0x3400);
            unsigned art=AtlasRouteFall_Art(map,lx,ly,entry&1023);
            if(dy>=0&&dy<rows){
                assert(!AtlasStream_Swimmable(map,lx,ly)&&!AtlasStream_Diveable(map,lx,ly));
                assert(!AtlasStream_Depth(map,lx,ly)&&!AtlasStream_Ford(map,lx,ly,NULL));
                assert(AtlasStream_HydraulicRole(map,lx,ly)==role);
                assert(art==(dy?0xb9:wx==left?0xbb:wx==right?0xbc:0xb3));
                if(dy==0&&wx==middle)top=c.elevation;
                if(dy==rows-1&&wx==middle)bottom=c.elevation;
                wetHazards++;
            } else {
                assert(AtlasStream_Swimmable(map,lx,ly)&&AtlasStream_Depth(map,lx,ly));
                assert(!AtlasStream_HydraulicRole(map,lx,ly));
                if(dy==rows){
                    assert(art==(wx==left?0x02c:wx==right?0x03c:0x034));
                    wetFeet++;
                }else if(dy==-1||dy==rows+1){
                    assert(art==0x190||art==0x170||art==0x192);
                    joins++;
                }
            }
            if(warm)warmReads++;
        }
        if(dy>=0&&dy<rows)for(int dir=-1;dir<=1;dir+=2){
            s32 wx=dir<0?left-1:right+1,lx,ly;u16 entry,sem;
            ReadAt(wx,lip+dy,&lx,&ly,&entry,&sem);
            struct AtlasCell c;AtlasTerrain_Sample(wx,lip+dy,&c);
            assert(!c.waterform&&c.landform==ATLAS_HYDRAULIC_WALL);
            assert((entry&0x3c00)==0x3400&&AtlasHydraulicBank_IsEscarpment(sem));
            assert(!AtlasStream_Swimmable(map,lx,ly)&&!AtlasStream_Depth(map,lx,ly));
            dryWalls++;
        }
    }
    assert(top>bottom&&top-bottom==rows-1);
    for(unsigned side=0;side<2;side++){
        s32 lx,ly;u16 entry,sem;
        ReadAt(middle,lip+(side?rows+2:-2),&lx,&ly,&entry,&sem);
        assert(AtlasHydraulic_Code(sem)==ATLAS_HYDRAULIC_NONE);
        assert(AtlasRouteFall_Art(map,lx,ly,entry&1023)==ATLAS_ROUTE_FALL_ART_NONE);
    }
    assert(!memcmp(saved,map,sizeof(saved)));
    assert(!memcmp(savedEntries,sEntries,sizeof(savedEntries)));
    assert(!memcmp(savedSemantics,sSemantics,sizeof(savedSemantics)));
    /* Compose itself is a read-only consumer: it must not accidentally
     * render a stale map or expose a hazard as swimmable during readiness
     * gaps. Mutate only this disposable host ring, then restore it. */
    s32 lx=middle-sMapX,ly=lip-sMapY;
    u16 tile=map[ly*35+lx],id=tile&1023;
    assert(AtlasRouteFall_Art(saved,lx,ly,id)==ATLAS_ROUTE_FALL_ART_NONE);
    assert(AtlasRouteFall_Art(map,lx,ly,id^1)==ATLAS_ROUTE_FALL_ART_NONE);
    assert(AtlasRouteFall_Art(map,-1,ly,id)==ATLAS_ROUTE_FALL_ART_NONE);
    assert(AtlasRouteFall_Art(map,lx,34,id)==ATLAS_ROUTE_FALL_ART_NONE);
    s32 i=Index(middle,lip);assert(i>=0);
    u16 entry=sEntries[i];sEntries[i]&=~READY;
    assert(AtlasRouteFall_Art(map,lx,ly,id)==ATLAS_ROUTE_FALL_ART_NONE);
    assert(!AtlasStream_Swimmable(map,lx,ly));sEntries[i]=entry;
    i=Index(middle,lip-1);assert(i>=0);
    entry=sEntries[i];sEntries[i]&=~READY;
    assert(AtlasRouteFall_Art(map,lx,ly,id)==ATLAS_ROUTE_FALL_ART_NONE);
    sEntries[i]=entry;
    // A fake wall where a real blocked escarpment is required must not
    // produce the original rock corner. Likewise a wrong vertical phase
    // cannot switch another water-looking tile into a curtain.
    lx=left-sMapX;id=map[ly*35+lx]&1023;
    i=Index(left-1,lip);assert(i>=0);
    u16 oldSem=sSemantics[i];sSemantics[i]&=~0x80;
    assert(AtlasRouteFall_Art(map,lx,ly,id)==ATLAS_ROUTE_FALL_ART_NONE);
    sSemantics[i]=oldSem;
    i=Index(left,lip+1);assert(i>=0);
    oldSem=sSemantics[i];sSemantics[i]&=~0xf0;
    assert(AtlasRouteFall_Art(map,lx,ly,id)==ATLAS_ROUTE_FALL_ART_NONE);
    sSemantics[i]=oldSem;
    assert(!memcmp(saved,map,sizeof(saved)));
    assert(!memcmp(savedEntries,sEntries,sizeof(savedEntries)));
    assert(!memcmp(savedSemantics,sSemantics,sizeof(savedSemantics)));
}


static void CheckSemanticEpochs(void)
{
    for(unsigned gen=40;gen<=41;gen++){
        assert(AtlasWorld_SetGeneration(gen));
        for(unsigned code=0;code<16;code++){
            u16 sem=(180u<<8)|ATLAS_RIVER|(code<<4);
            u16 wet=PACK_ELEVATION(3)|PACK_COLLISION(1)|ATLAS_NATURE_WATER_FIRST;
            bool8 expected=code==0||(gen==41&&code==ATLAS_HYDRAULIC_SMALL_FOOT);
            assert(AtlasHydraulic_Swimmable(wet,sem)==expected);
            assert(AtlasHydraulic_Hazard(sem)==!expected);
            if(code>ATLAS_HYDRAULIC_RAPID&&gen==40)
                assert(!AtlasHydraulic_Code(sem));
            if(gen==41&&code==ATLAS_HYDRAULIC_SMALL_FOOT)
                assert(AtlasHydraulic_Code(sem)==code&&!AtlasHydraulic_Role(sem));
        }
    }
}

int main(void)
{
    setbuf(stdout,NULL);
    CheckSemanticEpochs();
    for(unsigned i=0;i<sizeof(snapshots)/sizeof(*snapshots);i++)
        for(unsigned gen=37;gen<=40;gen++){
            u32 h=Measure(snapshots[i].seed,gen);
            printf("Historical seed=%u generation=%u checksum=%08x\n",snapshots[i].seed,gen,h);
            assert(h==snapshots[i].hash[gen-37]);
        }
    unsigned found=0;
    /* Re-use fixed historically exercised seeds rather than manufacturing
     * a compact waterfall fixture. Absence is reported, not fabricated. */
    static const u32 naturalSeeds[]={1571784640u,2928217779u,42,4220706268u,3833228140u};
    for(unsigned i=0;i<sizeof(naturalSeeds)/sizeof(*naturalSeeds);i++){
        assert(AtlasWorld_SetGeneration(41));assert(AtlasPlan_Begin(naturalSeeds[i]));
        while(!AtlasPlan_Step(256)){}
        AtlasStream_Reset();
        for(unsigned attempt=0;attempt<3;attempt++){
            AtlasGeo_Begin(ATLAS_GEO_WATERFALL);
            unsigned steps=0;while(!AtlasGeo_Step())assert(++steps<ATLAS_GEO_SEARCH_STEPS);
            printf("Compact search seed=%u status=%u steps=%u attempt=%u\n",naturalSeeds[i],gAtlasGeoStatus,steps,attempt+1);
            if(gAtlasGeoStatus==1)break;
        }
        assert(gAtlasGeoStatus==1);
        VerifyScene(gAtlasGeoResult.x,gAtlasGeoResult.y,FALSE);
        VerifyScene(gAtlasGeoResult.x,gAtlasGeoResult.y,TRUE);
        found++;
    }
    assert(found==sizeof(naturalSeeds)/sizeof(*naturalSeeds)&&dryWalls&&wetHazards&&wetFeet&&joins);
    printf("PASS 9600 frozen historical samples, %u natural compact falls, %u framed checks, %u solid cliff contacts, %u hazardous tiles, %u swimmable shadow-foot tiles, %u native water joins, %u reloaded ready reads\n",found,visibleScenes,dryWalls,wetHazards,wetFeet,joins,warmReads);
}
