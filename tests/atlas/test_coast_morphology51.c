/* Historical Gen50 receipts are frozen from exact master 1e42e1c4.
 * Actual natural coasts, rock headlands and freshwater witnesses, not a
 * synthetic terrain patch. The included historical harness owns "../../src/atlas_stream.c". */
#define main Historical40Contract
#include "test_underwater40.c"
#undef main
#include "atlas_cascade_art.h"
#include "atlas_shore_art50.h"
#include "atlas_tile_rules.h"
#include "atlas_geo.h"

enum { N51=81, AREA51=N51*N51, DETAIL51=400 };
struct Site51 {u32 seed;s32 x,y;u8 coast;u32 broad,detail;};
static const struct Site51 sites51[]={
    {2928217779u,21524786,1915160,1,0xcde028f1u,0xcc6cc96eu}, //sea2916 dry3645 fresh0 ew81 ns0 straight81 interior0 single0
    {2928217779u,11408747,2340755,1,0xfd2eb473u,0xcc84e82au}, //sea2466 dry4095 fresh0 ew55 ns81 straight55 interior0 single0
    {2928217779u,12105989,2145778,1,0xb9b26a80u,0x921108d3u}, //sea3906 dry2655 fresh0 ew45 ns59 straight59 interior0 single0
    {2928217779u,25763878,1063970,1,0x06775b6au,0x3b357aaau}, //sea2520 dry4041 fresh0 ew70 ns36 straight70 interior0 single0
    {1571784640u,31184339,1915160,1,0xccb62e8au,0xb7704de3u}, //sea2196 dry4365 fresh0 ew61 ns36 straight61 interior0 single0
    {1571784640u,32714660,1915160,1,0x9388ae9eu,0x256a6e9bu}, //sea4581 dry1980 fresh0 ew44 ns45 straight45 interior0 single0
    {3833228140u,18330544,638375,1,0x66cd27bbu,0x186611f0u}, //sea2916 dry3645 fresh0 ew81 ns0 straight81 interior0 single0
    {42u,17999028,638375,1,0x6123129eu,0xbf26b809u}, //sea2916 dry3645 fresh0 ew81 ns0 straight81 interior0 single0
    {0u,30056250,-8310,1,0x0796988cu,0xfcd51967u}, //sea2916 dry3645 fresh0 ew0 ns81 straight81 interior0 single0
    {42u,522318,2340755,0,0x5063537cu,0xf94d7e28u}, //sea2356 dry4205 fresh0 ew62 ns38 straight62 interior0 single0
    {1571784640u,10436197,3041826,0,0x374b7cc5u,0xebf4e060u}, //sea2964 dry3597 fresh0 ew38 ns78 straight78 interior0 single0
    {3833228140u,36317968,1548370,0,0xd37eb461u,0x607fbeafu}, //sea3078 dry3483 fresh0 ew0 ns81 straight81 interior0 single0
    {2928217779u,973,4686903,0,0x73ce7d4du,0xb30864b9u}, //sea0 dry3493 fresh3068 ew0 ns0 straight0 interior0 single0
    {1571784640u,36001512,4452004,0,0x4835a0d2u,0x82d18fe9u}, //sea0 dry3510 fresh3051 ew0 ns0 straight0 interior0 single0
    {3833228140u,19990721,2334636,0,0x62a17fbdu,0x338d2bedu}, //sea0 dry3550 fresh3011 ew0 ns0 straight0 interior0 single0
    {3833228140u,6147566,2766350,0,0xd362a7d8u,0xd4c32361u}, //sea0 dry3645 fresh2916 ew0 ns0 straight0 interior0 single0
    {1571784640u,39655636,4255932,0,0x5b9b8a0au,0x32b30812u}, //sea0 dry3385 fresh3176 ew0 ns0 straight0 interior0 single0
    {2928217779u,27546586,-124463,0,0xe45e9166u,0x3bd00f2cu}, //sea0 dry6346 fresh215 ew0 ns0 straight0 interior0 single0
    {3833228140u,0,212940,0,0x3fd2a594u,0x08cb836cu}, //sea0 dry4060 fresh2501 ew0 ns0 straight0 interior0 single0
    {3833228140u,52143,-9949457,0,0x079fddd0u,0xe931c79fu}, //sea6561 dry0 fresh0 ew0 ns0 straight0 interior0 single0
    {2928217779u,0,104782,1,0xedc8f377u,0x22338685u}, //sea3240 dry3321 fresh0 ew0 ns81 straight81 interior0 single0
};
struct Broad51 {struct AtlasCell c;u8 ground;};
struct Shape51 {unsigned sea,dry,fresh,ew,ns,straight,interior,single;};
static struct Broad51 before51[AREA51],after51[AREA51];
static u16 stock51[4096];
static void LoadStock51(void)
{
    FILE *f=fopen("data/tilesets/primary/general/metatiles.bin","rb");assert(f);
    for(unsigned i=0;i<4096;i++) {int lo=fgetc(f),hi=fgetc(f);assert(lo!=EOF&&hi!=EOF);stock51[i]=(u16)(lo|(hi<<8));}
    assert(fgetc(f)==EOF);fclose(f);
}
static u32 BroadRead51(const struct Site51 *site,struct Broad51 cells[AREA51])
{
    u32 hash=2166136261u;
    Feed(&hash,gAtlasPlanStats.checksum);Feed(&hash,gAtlasPlanStats.habitatChecksum);
    for(int y=0;y<N51;y++)for(int x=0;x<N51;x++)
    {
        s32 wx=site->x+x-N51/2,wy=site->y+y-N51/2;
        struct Broad51 *r=&cells[y*N51+x];struct AtlasPlanSample p;
        AtlasTerrain_Sample(wx,wy,&r->c);
        r->ground=AtlasTerrain_GroundHeight(wx,wy,&p);
        const u8 *bytes=(const u8 *)&r->c;
        for(unsigned i=0;i<sizeof(r->c);i++)Feed(&hash,bytes[i]);
        Feed(&hash,r->ground);
    }
    return hash;
}
static bool8 IsSea51(const struct Broad51 *a){return a->c.waterform==ATLAS_SEA;}
static struct Shape51 ShapeRead51(const struct Broad51 cells[AREA51])
{
    struct Shape51 v={0};
    for(int y=0;y<N51;y++)for(int x=0;x<N51;x++)
    {
        unsigned at=y*N51+x;bool8 sea=IsSea51(cells+at);
        v.sea+=sea;v.dry+=!cells[at].c.waterform;
        v.fresh+=cells[at].c.waterform==ATLAS_LAKE||cells[at].c.waterform==ATLAS_RIVER;
        if(x<N51-1)v.ew+=sea!=IsSea51(cells+at+1);
        if(y<N51-1)v.ns+=sea!=IsSea51(cells+at+N51);
    }
    // Longest uninterrupted axis-aligned sea/dry contact.
    for(int x=0;x<N51-1;x++){
        unsigned line=0;
        for(int y=0;y<N51;y++){
            line=IsSea51(cells+y*N51+x)!=IsSea51(cells+y*N51+x+1)?line+1:0;
            if(line>v.straight)v.straight=line;
        }
    }
    for(int y=0;y<N51-1;y++){
        unsigned line=0;
        for(int x=0;x<N51;x++){
            line=IsSea51(cells+y*N51+x)!=IsSea51(cells+(y+1)*N51+x)?line+1:0;
            if(line>v.straight)v.straight=line;
        }
    }
    // Whole connected sea and non-sea components, not just diagonal art.
    u8 seen[AREA51]={0};u16 queue[AREA51];
    for(unsigned start=0;start<AREA51;start++){
        if(seen[start])continue;
        bool8 sea=IsSea51(cells+start),outer=FALSE;
        unsigned read=0,n=0;queue[n++]=start;seen[start]=1;
        while(read<n){
            unsigned a=queue[read++],x=a%N51,y=a/N51;
            outer|=x==0||x==N51-1||y==0||y==N51-1;
            s32 alt[4]={(s32)a-1,(s32)a+1,(s32)a-N51,(s32)a+N51};
            for(unsigned q=0;q<4;q++){
                if((q==0&&!x)||(q==1&&x==N51-1)||(q==2&&!y)||(q==3&&y==N51-1))continue;
                unsigned b=alt[q];if(!seen[b]&&IsSea51(cells+b)==sea){seen[b]=1;queue[n++]=b;}
            }
        }
        if(!outer){v.interior++;v.single+=n==1;}
    }
    return v;
}
static u32 DetailRead51(const struct Site51 *site)
{
    s32 cx=AtlasTerrain_FloorDiv(site->x,20),cy=AtlasTerrain_FloorDiv(site->y,20);
    AtlasStream_Reset();assert(AtlasStream_Load(map,cx,cy));memcpy(saved,map,sizeof(map));Capture();
    u32 hash=2166136261u;Feed(&hash,gAtlasPlanStats.checksum);Feed(&hash,gAtlasPlanStats.habitatChecksum);
    for(int y=7;y<27;y++)
    {
        u16 row[20];AtlasTiles_FillRow(row,cx*20,cy*20+y-7,20);
        for(int x=7;x<27;x++)
        {
            s32 wx=cx*20+x-7,wy=cy*20+y-7;
            struct AtlasCell c,w;AtlasTerrain_Sample(wx,wy,&c);AtlasTerrain_Sample(wx+ATLAS_WORLD_WIDTH,wy,&w);
            assert(!memcmp(&c,&w,sizeof(c)));
            const u8 *bytes=(const u8 *)&c;for(unsigned i=0;i<sizeof(c);i++)Feed(&hash,bytes[i]);
            u16 entry,sem,floor;assert(AtlasStream_ReadLocalSemantics(map,x,y,&entry,&sem));
            assert(entry==row[x-7]&&entry==AtlasTerrain_Tile(wx,wy)&&entry==AtlasTerrain_Tile(wx-ATLAS_WORLD_WIDTH,wy));
            assert(sem==AtlasTiles_Describe(wx,wy,&floor)&&(sem&3)==c.waterform);
            Feed(&hash,entry);Feed(&hash,sem);Feed(&hash,floor);Feed(&hash,AtlasRules_Attributes(entry));Feed(&hash,AtlasRules_Placement(entry));
            bool8 wet=AtlasStream_Swimmable(map,x,y),ford=AtlasStream_Ford(map,x,y,NULL),dive=AtlasStream_Diveable(map,x,y);
            unsigned depth=AtlasStream_Depth(map,x,y),role=AtlasStream_HydraulicRole(map,x,y);
            assert(dive==(depth>=ATLAS_DIVE_MIN_METERS));assert(!depth||wet);
            assert(!role||(!wet&&!ford&&!depth&&!dive));
            Feed(&hash,wet);Feed(&hash,ford);Feed(&hash,depth);Feed(&hash,dive);Feed(&hash,role);
            Feed(&hash,AtlasStream_BedSolid(map,x,y));Feed(&hash,AtlasStream_SubmergedPassable(map,x,y));
            s8 gx=AtlasStream_Grade(map,x,y,x+1,y),gy=AtlasStream_Grade(map,x,y,x,y+1);
            assert(gx==-AtlasStream_Grade(map,x+1,y,x,y)&&gy==-AtlasStream_Grade(map,x,y+1,x,y));
            Feed(&hash,(u8)gx);Feed(&hash,(u8)gy);
            u16 base[8],words[8];
            memcpy(base,(entry&512?gAtlasNatureMetatiles:gAtlasPrimaryMetatiles)+(entry&511)*8,sizeof(base));
            bool8 art=AtlasStream_SurfaceWater(map,x,y,words);Feed(&hash,art);
            if(art){for(unsigned i=0;i<4;i++)Feed(&hash,words[i]);memcpy(base,words,8);}
            art=AtlasCascade_Read(map,x,y,entry&1023,words);Feed(&hash,art);if(art)for(unsigned i=0;i<8;i++)Feed(&hash,words[i]);
            art=AtlasShoreArt50_Read(map,x,y,entry&1023,base,stock51,words);Feed(&hash,art);if(art)for(unsigned i=0;i<8;i++)Feed(&hash,words[i]);
            art=AtlasStream_Reef(map,x,y,words);Feed(&hash,art);if(art)for(unsigned i=0;i<4;i++)Feed(&hash,words[i]);
            art=AtlasStream_Lily(map,x,y,words);Feed(&hash,art);if(art)for(unsigned i=0;i<4;i++)Feed(&hash,words[i]);
            assert(AtlasStream_Bed(map,x,y,words));for(unsigned i=0;i<8;i++)Feed(&hash,words[i]);
        }
    }
    assert(!memcmp(map,saved,sizeof(map)));NoMutation();
    return hash;
}
#ifdef FREEZE51
int main(void)
{
    setbuf(stdout,NULL);LoadStock51();(void)after51;
    for(unsigned i=0;i<sizeof(sites51)/sizeof(*sites51);i++){
        const struct Site51 *s=&sites51[i];Begin(s->seed,50);
        u32 broad=BroadRead51(s,before51),detail=DetailRead51(s);struct Shape51 p=ShapeRead51(before51);
        printf("{%uu,%d,%d,%u,0x%08xu,0x%08xu}, //sea%u dry%u fresh%u ew%u ns%u straight%u interior%u single%u\n",
            s->seed,s->x,s->y,s->coast,broad,detail,p.sea,p.dry,p.fresh,p.ew,p.ns,p.straight,p.interior,p.single);
    }
}
#else
struct Replay51 {
    u16 entry,sem,depth;
    u16 surfaceWords[4],shoreWords[8],bedWords[8];
    u8 swim,dive,solid,submerged,surface,shore;
    s8 grade[2];
};
static struct Replay51 Ready51(int x,int y)
{
    struct Replay51 r={0};assert(AtlasStream_ReadLocalSemantics(map,x,y,&r.entry,&r.sem));
    r.depth=AtlasStream_Depth(map,x,y);r.swim=AtlasStream_Swimmable(map,x,y);
    r.dive=AtlasStream_Diveable(map,x,y);r.solid=AtlasStream_BedSolid(map,x,y);
    r.submerged=AtlasStream_SubmergedPassable(map,x,y);
    r.grade[0]=AtlasStream_Grade(map,x,y,x+1,y);r.grade[1]=AtlasStream_Grade(map,x,y,x,y+1);
    r.surface=AtlasStream_SurfaceWater(map,x,y,r.surfaceWords);
    u16 base[8];memcpy(base,(r.entry&512?gAtlasNatureMetatiles:gAtlasPrimaryMetatiles)+(r.entry&511)*8,sizeof(base));
    if(r.surface)memcpy(base,r.surfaceWords,8);
    r.shore=AtlasShoreArt50_Read(map,x,y,r.entry&1023,base,stock51,r.shoreWords);
    assert(AtlasStream_Bed(map,x,y,r.bedWords));
    return r;
}
static void CompareReady51(const struct Replay51 *a,const struct Replay51 *b)
{
    assert(a->entry==b->entry&&a->sem==b->sem&&a->depth==b->depth
        &&a->swim==b->swim&&a->dive==b->dive&&a->solid==b->solid
        &&a->submerged==b->submerged&&a->surface==b->surface&&a->shore==b->shore);
    assert(!memcmp(a->grade,b->grade,sizeof(a->grade)));
    assert(!memcmp(a->bedWords,b->bedWords,sizeof(a->bedWords)));
    if(a->surface)assert(!memcmp(a->surfaceWords,b->surfaceWords,sizeof(a->surfaceWords)));
    if(a->shore)assert(!memcmp(a->shoreWords,b->shoreWords,sizeof(a->shoreWords)));
}
static void Warm51(s32 endX,s32 endY,bool8 vertical)
{
    // Read live ready-ring state before direct/cold reference queries.
    struct Sample {s32 x,y;struct Replay51 r;} samples[41*9];
    unsigned n=0;s32 x=endX-(vertical?0:40),y=endY-(vertical?40:0);
    s32 cx=AtlasTerrain_FloorDiv(x,20),cy=AtlasTerrain_FloorDiv(y,20);
    AtlasWater_Reset();AtlasStream_Reset();assert(AtlasStream_Load(map,cx,cy));
    for(unsigned f=0;f<80;f++)AtlasStream_Tick(cx,cy,x-cx*20,y-cy*20);
    for(unsigned step=0;step<=40;step++)
    {
        if(step)
        {
            assert(AtlasStream_CanStep(vertical?1:4));x+=!vertical;y+=vertical;
            s32 nx=AtlasTerrain_FloorDiv(x,20),ny=AtlasTerrain_FloorDiv(y,20);
            if(nx!=cx||ny!=cy){cx=nx;cy=ny;assert(AtlasStream_Load(map,cx,cy));}
            for(unsigned f=0;f<8;f++)AtlasStream_Tick(cx,cy,x-cx*20,y-cy*20);
        }
        for(int dy=-1;dy<=1;dy++)for(int dx=-1;dx<=1;dx++)
        {
            struct Sample *s=&samples[n++];s->x=x+dx;s->y=y+dy;s->r=Ready51(s->x-cx*20+7,s->y-cy*20+7);
        }
    }
    assert(gAtlasCacheMisses==1&&gAtlasCacheHits==2&&!gAtlasStreamWaits);
    cx=9999999;cy=9999999;
    for(unsigned i=0;i<n;i++)
    {
        struct Sample *s=&samples[i];int ix=s->x-cx*20+7,iy=s->y-cy*20+7;
        if(ix<7||ix>=27||iy<7||iy>=27)
        {
            cx=AtlasTerrain_FloorDiv(s->x,20);cy=AtlasTerrain_FloorDiv(s->y,20);
            AtlasStream_Reset();assert(AtlasStream_Load(map,cx,cy));ix=s->x-cx*20+7;iy=s->y-cy*20+7;
        }
        struct Replay51 r=Ready51(ix,iy);CompareReady51(&s->r,&r);
    }
    printf("PASS %u cold exact coast-ready entry/depth/grade/art replays, 40 warm steps/two seams, %s axis; no frontier waits\n",n,vertical?"vertical":"horizontal");
}
static void GeoRoute51(void)
{
    for(unsigned gen=50;gen<=51;gen++)
    {
        Begin(2928217779u,gen);
        // Same seed, exact fourth ordinary Coast inspection, shared dry view.
        for(unsigned visit=1;visit<=4;visit++){
            AtlasGeo_Begin(ATLAS_GEO_COAST);unsigned n;
            for(n=0;n<ATLAS_GEO_SEARCH_STEPS&&!AtlasGeo_Step();n++){}
            assert(gAtlasGeoStatus==1);
        }
        s32 x=gAtlasGeoResult.x,y=gAtlasGeoResult.y;
        assert(y==2340755&&x==(gen==50?11408747:11408750));
        for(s32 wx=x;wx>=11408747;wx--){
            struct AtlasCell c;AtlasTerrain_Sample(wx,y,&c);
            assert(!c.waterform&&!(AtlasTerrain_Tile(wx,y)&0xc00));
        }
        static const u8 old[]={0,0,0,0,1,2,3},now[]={0,1,2,2,3};
        const u8 *expected=gen==50?old:now;
        unsigned steps=gen==50?sizeof(old):sizeof(now);
        for(unsigned i=0;i<steps;i++){
            s32 wx=11408747-1-i,cx=AtlasTerrain_FloorDiv(wx,20),cy=AtlasTerrain_FloorDiv(y,20);
            AtlasStream_Reset();assert(AtlasStream_Load(map,cx,cy));
            int lx=wx-cx*20+7,ly=y-cy*20+7;unsigned depth=AtlasStream_Depth(map,lx,ly);
            u16 entry=AtlasTerrain_Tile(wx,y);
            assert(depth==expected[i]&&!AtlasStream_HydraulicRole(map,lx,ly));
            assert(depth?AtlasSwim_Water(entry):!(entry&0xc00));
            assert(AtlasStream_Swimmable(map,lx,ly)==!!depth);
            assert(AtlasStream_Diveable(map,lx,ly)==(depth>=3));
        }
        printf("PASS Gen%u fourth true Coast landing (%d,%d), shared dry x11408747, %u W strides host-qualified to depth3; controller proof separate\n",gen,x,y,steps);
    }
}
int main(void)
{
    setbuf(stdout,NULL);LoadStock51();unsigned improved=0,changed=0;
    for(unsigned i=0;i<sizeof(sites51)/sizeof(*sites51);i++){
        const struct Site51 *s=&sites51[i];Begin(s->seed,50);
        u32 broad=BroadRead51(s,before51),detail=DetailRead51(s);
        assert(broad==s->broad&&detail==s->detail);
        u32 macro=gAtlasPlanStats.checksum,habitat=gAtlasPlanStats.habitatChecksum;
        struct Shape51 a=ShapeRead51(before51);
        Begin(s->seed,51);assert(macro==gAtlasPlanStats.checksum&&habitat==gAtlasPlanStats.habitatChecksum);
        u32 newBroad=BroadRead51(s,after51),newDetail=DetailRead51(s);struct Shape51 b=ShapeRead51(after51);
        unsigned flips=0,fromLand=0,fromSea=0;
        for(unsigned n=0;n<AREA51;n++){
            const struct Broad51 *old=before51+n,*now=after51+n;
            assert(old->ground==now->ground); // prewater macro and basin fitting remain immutable
            if(old->c.waterform==ATLAS_RIVER||old->c.waterform==ATLAS_LAKE
                ||now->c.waterform==ATLAS_RIVER||now->c.waterform==ATLAS_LAKE)
                assert(!memcmp(&old->c,&now->c,sizeof(old->c)));
            if(IsSea51(old)!=IsSea51(now)){
                assert(old->ground>=119&&old->ground<=125);
                assert(old->c.valley==255&&now->c.valley==255);
                assert(old->c.landform!=ATLAS_ROCK_COAST&&now->c.landform!=ATLAS_ROCK_COAST);
                flips++;fromSea+=IsSea51(old);fromLand+=IsSea51(now);
            }
        }
        assert(a.fresh==b.fresh);
        if(!s->coast)assert(newBroad==broad&&newDetail==detail);
        if(s->coast&&flips){
            assert(a.sea&&a.dry&&b.sea&&b.dry&&b.single<=a.single&&b.interior<=a.interior);
            if(b.ew&&b.ns&&b.straight<a.straight)improved++;
        }
        changed+=flips;
        printf("seed%u (%d,%d) coast%u sea%u->%u dry%u->%u fresh%u edgesEW/NS%u/%u->%u/%u longest%u->%u interior%u->%u singleton%u->%u flips%u (%u/%u) detail%08x->%08x\n",
            s->seed,s->x,s->y,s->coast,a.sea,b.sea,a.dry,b.dry,a.fresh,a.ew,a.ns,b.ew,b.ns,a.straight,b.straight,a.interior,b.interior,a.single,b.single,flips,fromLand,fromSea,detail,newDetail);
    }
    assert(improved>=3&&changed);
    printf("PASS Gen51 %zu frozen 81x81 natural coast/physical windows, %zu exact ready-art receipts, %u true sea/dry changes and %u improved organic coastline windows\n",
        sizeof(sites51)/sizeof(*sites51),DETAIL51*sizeof(sites51)/sizeof(*sites51),changed,improved);
    Begin(2928217779u,51);Warm51(11408747,2340755,FALSE);Warm51(11408747,2340755,TRUE);
    Begin(2928217779u,51);Warm51(0,104782,FALSE);
    Begin(3833228140u,51);Warm51(0,212940,FALSE);
    GeoRoute51();
}
#endif
