/* Exact released Gen46 terrain, underwater visual words and physical
 * descriptors captured by independent host execution of immutable
 * 0edb1f6e22270fd73c450836cc20cc2230c3363e.
 * Reuse the original live ring/window helpers ("../../src/atlas_stream.c"),
 * but do not use Gen47 as its own historical reference. */
#define main Historical40Contract
#include "test_underwater40.c"
#undef main
#include "atlas_geo.h"

static const struct
{
    u32 seed;s32 x,y;u32 surface,bed,physical;
} frozen46[]={
    {3833228140u,29217219,-4681557,0x45da44ecu,0x21d63ac8u,0x01dc6ae4u},
    {3833228140u,6731316,260424,0x0eb2d4acu,0xb994c89du,0x8adb8575u},
    {3833228140u,52143,-9949457,0xdff53a6au,0x9e55576au,0xf3b39440u},
    {3833228140u,2850000,0,0xc7424aacu,0x66b10318u,0x17cb81f1u},
    {3833228140u,3650000,0,0x81b60aacu,0x1be73bc5u,0xe5be0980u},
    {3833228140u,3250000,0,0xdc5115ccu,0x6af0d52eu,0x21f0e236u},
    {3833228140u,15650000,0,0x8511aa2cu,0x06d8e4fcu,0x12cbe800u},
    {3833228140u,16050000,0,0xbf7e552cu,0x2472c105u,0xfdbeca05u},
    {3833228140u,33650000,-8300000,0xf9544eacu,0xfaf478edu,0xff305e45u},
    {3833228140u,33650000,-8400000,0x56025b8cu,0xd52d21d7u,0x34253ac7u},
    {3833228140u,32850000,-8700000,0x8251522cu,0xa10085d6u,0x68f48422u},
    {3833228140u,32850000,-9000000,0xc9a243c1u,0xf4fa4764u,0xdd6b8a80u},
    {3833228140u,50000,-9000000,0x366ae1c7u,0x9ed00806u,0x976e6131u},
    {3833228140u,12850000,-3500000,0xa2a2042cu,0xb87ab539u,0x10a26ed5u},
    {0u,2500279,3404745,0x1dee1585u,0xe66623d9u,0x8a0fbbd5u},
    {0u,37553153,5532720,0x50aef53cu,0x7427ec1bu,0x008d10a7u},
    {3833228140u,0,212940,0xab032db4u,0x21f809f0u,0x48b62d04u},
    {3833228140u,2849980,0,0xc7424aacu,0x0d2903abu,0x0b104377u},
    {1571784640u,22114231,-5532747,0x3654922fu,0xfc3272adu,0x5680c335u},
    {1571784640u,31899716,1915169,0xb3ba9c5cu,0x12bb7ddcu,0xe64fa422u},
    {1571784640u,32714670,1915157,0x42f87a8au,0x113d451fu,0x39c50eb0u},
    {1571784640u,24908273,-6171138,0xc6337cefu,0xf3f10b4fu,0xb970c495u},
    {1571784640u,3339597,9065772,0x8ca97810u,0x86ee5beau,0xcd0c4c04u},
    {3833228140u,0,-5000000,0x5029b6acu,0x53e6f556u,0xf8d75996u},
    {3833228140u,0,-3000000,0x2f220bacu,0xf915e3efu,0x4e6fe917u},
    {3833228140u,0,-1000000,0x410f562cu,0x44a259b1u,0x544e8550u},
    {3833228140u,0,1000000,0x8c81c5d4u,0x56713885u,0x2786acc5u},
    {3833228140u,0,3000000,0x8b8297dbu,0x56713885u,0x2786acc5u},
    {3833228140u,0,5000000,0xb3415559u,0x56713885u,0x2786acc5u},
    /* Exact natural GEO55 destinations independently found by the new
     * search and then replayed using immutable Gen46 source. */
    {1571784640u,26716660,212790,0x2294069fu,0x99772dc4u,0x63671ed0u},
    {3833228140u,33813280,212790,0x2ca9f04cu,0xeb3f55f4u,0x651395a0u},
    {42u,29638800,212790,0x5bcb8afcu,0x39903a74u,0x56800f34u},
    {0u,30,212780,0x75430c2du,0x60072bf6u,0x290d8de2u},
    {2928217779u,29638800,212810,0x13ea7907u,0xad73fe36u,0xafb88b76u},
    {4220706268u,32978380,212770,0xcbf6f9fcu,0x4d796094u,0xb7f11f84u},
};
enum { N47=20,AREA47=N47*N47 };
static u16 previousWords[AREA47][8];
static bool8 previousOpen[AREA47];
static unsigned deepOpen,deepSolid,deepSites,deepChangedSites,otherCells,deepChangedCells;
static unsigned geometryGroups,deepRims,deepOpenBase[36],deepSolidBase[36];
static unsigned shelfQuadrants,outwardQuadrants,farSedimentQuadrants,flatAbyssQuadrants,fastWallEquivalences;
static bool8 ActualWall47(int x,int y)
{
    /* The independent runtime collision oracle operates inside the native
     * map. At its outer aperture use the real ready physical apron. */
    if(x>=0&&x<35&&y>=0&&y<34)
        return !AtlasStream_Swimmable(map,x,y)||AtlasStream_BedSolid(map,x,y);
    return BedWall40(x,y);
}

static void AssertConnected(const bool8 traversable[AREA47],unsigned total)
{
    bool8 seen[AREA47]={0};u16 q[AREA47];
    int start=0;while(start<AREA47&&!traversable[start])start++;
    assert(start<AREA47);
    unsigned head=0,tail=1;q[0]=start;seen[start]=TRUE;
    while(head<tail)
    {
        unsigned at=q[head++],x=at%N47,y=at/N47;
        const s8 dx[]={-1,1,0,0},dy[]={0,0,-1,1};
        for(unsigned k=0;k<4;k++)
        {
            int nx=(int)x+dx[k],ny=(int)y+dy[k];
            if(nx<0||ny<0||nx>=N47||ny>=N47)continue;
            unsigned p=ny*N47+nx;
            if(traversable[p]&&!seen[p]){seen[p]=TRUE;q[tail++]=p;}
        }
    }
    assert(tail==total);
}

static void CheckDeep47(int x,int y,const u16 words[8],bool8 solid,struct AtlasBedCell bed)
{
    assert(bed.feature==ATLAS_BED_BARE||bed.feature==ATLAS_BED_ROCK);
    if(solid)assert(bed.feature==ATLAS_BED_ROCK&&bed.relief>=2);
    else assert(bed.relief<=1);
    const s8 dx[]={0,1,0,-1},dy[]={-1,0,1,0};
    unsigned near=0,far=0;
    if(bed.tone==1)
        for(unsigned k=0;k<4;k++)for(unsigned distance=1;distance<=2;distance++)
        {
            int tx=x+(int)distance*dx[k],ty=y+(int)distance*dy[k];
            assert(ReadyWet(tx,ty));
            assert(BedDeepWall47(tx,ty)==BedWall40(tx,ty));
            assert(BedDeepWall47(tx,ty)==ActualWall47(tx,ty));
            fastWallEquivalences++;
        }
    if(solid||bed.relief==1)
        for(unsigned k=0;k<4;k++)if(ActualWall47(x+dx[k],y+dy[k]))near|=1u<<k;
    if(!solid&&bed.tone==1&&!near)
        for(unsigned k=0;k<4;k++)
        {
            int mx=x+dx[k],my=y+dy[k],tx=x+2*dx[k],ty=y+2*dy[k];
            if(ReadyWet(mx,my)&&ReadyWet(tx,ty)&&!ActualWall47(mx,my)&&ActualWall47(tx,ty))
                far|=1u<<k;
        }
    for(unsigned q=0;q<4;q++)
    {
        unsigned id=words[q]&1023,palette=words[q]>>12;
        assert(id>=ATLAS_BED40_FIRST_TILE&&id<ATLAS_BED40_FIRST_TILE+ATLAS_BED40_TILE_COUNT);
        unsigned role=id-ATLAS_BED40_FIRST_TILE;
        unsigned v=(q&2)?2:0,h=(q&1)?1:3;
        unsigned overlay=words[q+4];
        if(solid)
        {
            bool8 a=!(near&(1u<<v)),b=!(near&(1u<<h));
            unsigned expected=(a?(b?16:8):(b?12:32))+q;
            assert(role==expected&&palette==11&&words[q]==gAtlasBedWords46[expected]);
            assert(!overlay||(!near&&overlay==gAtlasBedWords46[20+q]));
            deepSolidBase[role]++;
        }
        else
        {
            deepOpenBase[role]++;
            assert(!overlay);
            if(bed.tone!=1)
            {
                // Coastal/shallow exceptions must remain Gen46 in art.
                assert(role<8&&palette==11);
                continue;
            }
            bool8 vContact=!!(near&(1u<<v)),hContact=!!(near&(1u<<h));
            if(vContact||hContact)
            {
                unsigned facing=q^(vContact?2:0)^(hContact?1:0);
                unsigned roleExpected=(vContact?(hContact?16:8):12)+facing;
                assert(bed.relief==1&&role==roleExpected&&palette==10);
                shelfQuadrants++;
            }
            else if(near)
            {
                bool8 backV=!!(near&(1u<<(v^2))),backH=!!(near&(1u<<(h^2)));
                assert(backV||backH);
                unsigned roleExpected=(backV?(backH?16:8):12)+q;
                assert(role==roleExpected&&palette==9&&bed.relief==1);
                outwardQuadrants++;
            }
            else if(far&((1u<<v)|(1u<<h)))
            {
                assert(role==2+(q==1||q==2)&&palette==9);
                farSedimentQuadrants++;
            }
            else
            {
                assert(role==4&&palette==9);
                flatAbyssQuadrants++;
            }
            assert((words[q]&0x0C00)==0);
        }
    }
    if(bed.relief==1)deepRims++;
}

static unsigned Measure47(s32 cx,s32 cy,u32 *sh,u32 *bh,u32 *physical,bool8 current)
{
    AtlasStream_Reset();assert(AtlasStream_Load(map,cx,cy));memcpy(saved,map,sizeof(map));Capture();
    bool8 fullDiving=TRUE,fullDeep=TRUE,traversable[AREA47];
    unsigned numDeep=0,openCount=0,localSolid=0;
    for(int y=7;y<27;y++)
    {
        u16 row[20];AtlasTiles_FillRow(row,cx*20,cy*20+y-7,20);
        for(int x=7;x<27;x++)
        {
            unsigned lx=x-7,ly=y-7,at=ly*N47+lx;
            s32 wx=cx*20+x-7,wy=cy*20+y-7;
            u16 tile,sem,floor,words[8];struct AtlasCell cell,wrap;
            AtlasTerrain_Sample(wx,wy,&cell);AtlasTerrain_Sample(wx+ATLAS_WORLD_WIDTH,wy,&wrap);
            assert(!memcmp(&cell,&wrap,sizeof(cell)));
            assert(AtlasStream_ReadLocalSemantics(map,x,y,&tile,&sem));
            assert(tile==row[x-7]&&tile==AtlasTerrain_Tile(wx,wy)&&tile==AtlasTerrain_Tile(wx-ATLAS_WORLD_WIDTH,wy));
            assert(sem==AtlasTiles_Describe(wx,wy,&floor));
            Feed(sh,tile);Feed(sh,sem);Feed(sh,floor);
            Feed(sh,cell.temperature);Feed(sh,cell.moisture);Feed(sh,cell.biome);
            Feed(sh,cell.elevation);Feed(sh,cell.waterform);Feed(sh,cell.landform);
            bool8 wet=AtlasStream_Swimmable(map,x,y),ford=AtlasStream_Ford(map,x,y,NULL);
            unsigned depth=AtlasStream_Depth(map,x,y);bool8 dive=AtlasStream_Diveable(map,x,y);
            assert(dive==(depth>=3));
            struct AtlasBedCell bed={0};
            bool8 described=AtlasStream_BedGeometry(map,x,y,&bed);
            bool8 solid=AtlasStream_BedSolid(map,x,y),passable=AtlasStream_SubmergedPassable(map,x,y);
            assert(described==!!depth);
            unsigned form=sem&3,height=ATLAS_PLAN_SEA;
            if(form==ATLAS_SEA){struct AtlasPlanSample p;AtlasPlan_SampleDetail(wx,wy,&p);height=p.height;}
            bool8 deep=described&&form==ATLAS_SEA&&height<ATLAS_PLAN_SEA-32;
            if(described)
            {
                struct AtlasBedCell expected=AtlasBed_Classify46(gAtlasWorldSeed,wx,wy,form,depth<5?depth:5,height);
                Equal(bed,expected);
                assert(solid==AtlasBed_Solid(bed)&&passable==(dive&&!solid));
            }
            else assert(!solid&&!passable);
            fullDiving &= dive;fullDeep &= deep;traversable[at]=passable;openCount+=passable;localSolid+=solid;
            if(current)assert(previousOpen[at]==passable);else previousOpen[at]=passable;
            if(dive&&(lx<2||ly<2||lx>=N47-2||ly>=N47-2))assert(passable);
            Feed(bh,described);Feed(bh,solid);Feed(bh,passable);
            Feed(physical,described);Feed(physical,solid);Feed(physical,passable);
            if(described){Feed(bh,bed.substrate);Feed(bh,bed.feature);Feed(bh,bed.tone);Feed(bh,bed.relief);Feed(physical,bed.substrate);Feed(physical,bed.feature);Feed(physical,bed.tone);Feed(physical,bed.relief);}
            Feed(sh,wet);Feed(sh,ford);Feed(sh,depth);Feed(sh,dive);
            bool8 drawn=AtlasStream_SurfaceWater(map,x,y,words);Feed(sh,drawn);
            if(drawn)for(unsigned q=0;q<4;q++)Feed(sh,words[q]);
            assert(AtlasStream_Bed(map,x,y,words));
            if(current)
            {
                if(deep)
                {
                    assert(wet);numDeep++;deepSolid+=solid;deepOpen+=!solid&&dive;
                    CheckDeep47(x,y,words,solid,bed);
                    bool8 changed=memcmp(words,previousWords[at],sizeof(words))!=0;
                    if(solid||bed.tone!=1)assert(!changed);
                    deepChangedCells+=changed;
                }
                else
                {
                    assert(!memcmp(words,previousWords[at],sizeof(words)));otherCells++;
                }
            }
            else memcpy(previousWords[at],words,sizeof(words));
            for(unsigned q=0;q<8;q++)Feed(bh,words[q]);
        }
    }
    if(fullDiving&&fullDeep&&current)
    {
        AssertConnected(traversable,openCount);
        assert(openCount+localSolid==AREA47);
        if(localSolid)geometryGroups++;
    }
    Refusal(17,17);
    assert(!memcmp(saved,map,sizeof(map)));NoMutation();
    return numDeep;
}

/* GEO's new inspection destination must find genuine navigable open
 * ocean with an actual underwater channel between obstruction flanks,
 * never fabricate its depth, tile collision or rendered rock walls. */
static void VerifyGeo47(void)
{
    _Static_assert(ATLAS_GEO_DEEP_TRENCH==55,"Keep all original GEO IDs unchanged");
    Begin(3833228140u,46);AtlasGeo_Begin(ATLAS_GEO_DEEP_TRENCH);
    assert(AtlasGeo_Step()==3);
    const u32 seeds[]={0u,42u,1571784640u,3833228140u,2928217779u,4220706268u};
    for(unsigned i=0;i<sizeof(seeds)/sizeof(*seeds);i++)
    {
        Begin(seeds[i],47);
        s32 lastX=-1,lastY=0;
        for(unsigned visit=0;visit<2;visit++)
        {
            AtlasGeo_Begin(ATLAS_GEO_DEEP_TRENCH);
            unsigned steps=0;
            while(steps++<=ATLAS_GEO_SEARCH_STEPS&&!AtlasGeo_Step()){}
            assert(steps<=ATLAS_GEO_SEARCH_STEPS&&gAtlasGeoStatus==1);
            assert(gAtlasGeoResult.type==ATLAS_GEO_DEEP_TRENCH&&gAtlasGeoResult.node<ATLAS_PLAN_COUNT);
            assert(gAtlasGeoResult.landmass&ATLAS_OCEAN_COMPONENT);
            s32 wx=gAtlasGeoResult.x,wy=gAtlasGeoResult.y;
            assert(wx!=lastX||wy!=lastY);lastX=wx;lastY=wy;
            AtlasStream_Reset();
            assert(AtlasStream_Load(map,AtlasTerrain_FloorDiv(wx,20),AtlasTerrain_FloorDiv(wy,20)));
            unsigned left=0,right=0,above=0,below=0,solidCount=0,openCount=0;
            bool8 horizontal=TRUE,vertical=TRUE;
            for(int dy=-4;dy<=4;dy++)for(int dx=-6;dx<=6;dx++)
            {
                s32 x=wx-sMapX+dx,y=wy-sMapY+dy;
                struct AtlasPlanSample plan;AtlasPlan_SampleDetail(wx+dx,wy+dy,&plan);
                assert(plan.height<ATLAS_PLAN_SEA-32);
                struct AtlasCell cell;AtlasTerrain_Sample(wx+dx,wy+dy,&cell);
                assert(cell.waterform==ATLAS_SEA);
                assert(AtlasStream_Swimmable(map,x,y)&&AtlasStream_Diveable(map,x,y));
                struct AtlasBedCell b;u16 words[8];
                assert(AtlasStream_BedGeometry(map,x,y,&b));
                bool8 solid=AtlasStream_BedSolid(map,x,y),passable=AtlasStream_SubmergedPassable(map,x,y);
                assert(solid==AtlasBed_Solid(b)&&passable==!solid);
                assert(AtlasStream_Bed(map,x,y,words));
                CheckDeep47(x,y,words,solid,b);
                if(solid)
                {
                    solidCount++;left+=dx<-1;right+=dx>1;above+=dy<-1;below+=dy>1;
                    if(dx>=-1&&dx<=1)vertical=FALSE;
                    if(dy>=-1&&dy<=1)horizontal=FALSE;
                }
                else openCount++;
            }
            assert(solidCount>=16&&openCount>=27);
            assert((vertical&&left>=8&&right>=8)||(horizontal&&above>=8&&below>=8));
            struct AtlasPlanSample p;AtlasPlan_SampleDetail(wx,wy,&p);
            printf("PASS GEO deep trench seed%u visit%u (%d,%d) height%u steps%u, %u actual solid/%u open, %s three-wide corridor\n",
                seeds[i],visit+1,wx,wy,p.height,steps,solidCount,openCount,vertical?"north/south":"east/west");
        }
    }
}

int main(void)
{
    setbuf(stdout,NULL);
    for(unsigned i=0;i<sizeof(frozen46)/sizeof(*frozen46);i++)
    {
        u32 sh=2166136261u,bh=2166136261u,ph=2166136261u;
        s32 cx=AtlasTerrain_FloorDiv(frozen46[i].x,20),cy=AtlasTerrain_FloorDiv(frozen46[i].y,20);
        Begin(frozen46[i].seed,46);Feed(&sh,gAtlasPlanStats.checksum);Feed(&sh,gAtlasPlanStats.habitatChecksum);
        Measure47(cx,cy,&sh,&bh,&ph,FALSE);
        assert(sh==frozen46[i].surface&&bh==frozen46[i].bed&&ph==frozen46[i].physical);
        Begin(frozen46[i].seed,47);sh=bh=ph=2166136261u;
        Feed(&sh,gAtlasPlanStats.checksum);Feed(&sh,gAtlasPlanStats.habitatChecksum);
        unsigned n=Measure47(cx,cy,&sh,&bh,&ph,TRUE);
        assert(sh==frozen46[i].surface&&ph==frozen46[i].physical);
        if(n){deepSites++;deepChangedSites+=bh!=frozen46[i].bed;}
        else assert(bh==frozen46[i].bed);
        printf("PASS gen46 immutable and gen47 same surface/physical seed %u (%d,%d): %08x/%08x; gen46 beds %08x -> %08x; %u actual abyss cells\n",frozen46[i].seed,frozen46[i].x,frozen46[i].y,sh,ph,frozen46[i].bed,bh,n);
    }
    assert(deepSites>=6&&deepOpen&&deepSolid&&otherCells&&deepRims&&geometryGroups>=3);
    printf("Gen47 %u true physical mid-dark shelf quadrants, %u outward dark directional shoulders, %u supported dark sediment quadrants, %u untouched flat abyss quadrants, %u deep cells changed in %u sites\n",shelfQuadrants,outwardQuadrants,farSedimentQuadrants,flatAbyssQuadrants,deepChangedCells,deepChangedSites);
    assert(deepChangedSites>=3&&deepChangedCells>500&&shelfQuadrants&&outwardQuadrants&&farSedimentQuadrants&&flatAbyssQuadrants);
    printf("PASS %u historical cells and equal physical/surface Gen47; %u unchanged non-abyss cells; %u actual open abyss and %u solid, %u passable rims, %u connected abyss ridge parcels\n",
        (unsigned)(sizeof(frozen46)/sizeof(*frozen46))*AREA47,otherCells,deepOpen,deepSolid,deepRims,geometryGroups);
    Begin(3833228140u,47);Warm(16050000,0);Warm(0,-5000000);
    Apron(16050000/20,0);Apron(0,-5000000/20);
    assert(warmSteps==80&&warmSamples==2050);
    printf("PASS true deep-ocean streaming %u native warm steps / four seams, %u cold exact point replays, including longitude wrap, zero frontier waits\n",warmSteps,warmSamples);
    VerifyGeo47();
    assert(fastWallEquivalences>20000);
    printf("PASS %u optimized deep wall probes exactly equal original ready/depth checked predicate and live collision\n",fastWallEquivalences);
    return 0;
}
