/* Historical Gen51 receipts are frozen from exact master 164f1994.
 * Actual natural coasts, rock headlands and freshwater witnesses, not a
 * synthetic terrain patch. The included historical harness owns "../../src/atlas_stream.c". */
#define main Historical40Contract
#include "test_underwater40.c"
#undef main
#include "atlas_cascade_art.h"
#include "atlas_shore_art50.h"
#include "atlas_tile_rules.h"
#include "atlas_geo.h"
#include "atlas_beach_cover51.h"
#include "atlas_vegetation.h"
#include <time.h>

enum { N52=81, AREA52=N52*N52, DETAIL52=400 };
struct Site52 {u32 seed;s32 x,y;u8 coast;u32 broad,detail;};
static const struct Site52 sites52[]={
    {2928217779u,21524786,1915160,1,0xf197d131u,0x99a5f2f8u},
    {2928217779u,11408747,2340755,1,0xfa821e68u,0xc181d86bu},
    {2928217779u,12105989,2145778,1,0xb9b26a80u,0x909fc895u},
    {2928217779u,25763878,1063970,1,0x749d22e9u,0xccddc89bu},
    {1571784640u,31184339,1915160,1,0xccb62e8au,0xb7704de3u},
    {1571784640u,32714660,1915160,1,0x9bd4bedeu,0x9abbfac0u},
    {3833228140u,18330544,638375,1,0x1bcb3c3bu,0x9d64f223u},
    {42u,17999028,638375,1,0xd08ca71eu,0x4abca65fu},
    {0u,30056250,-8310,1,0xd4389c8cu,0x7a8a472fu},
    {42u,522318,2340755,0,0x5063537cu,0xf94d7e28u},
    {1571784640u,10436197,3041826,0,0x374b7cc5u,0xebf4e060u},
    {3833228140u,36317968,1548370,0,0xd37eb461u,0x607fbeafu},
    {2928217779u,973,4686903,0,0x73ce7d4du,0xb30864b9u},
    {1571784640u,36001512,4452004,0,0x4835a0d2u,0x82d18fe9u},
    {3833228140u,19990721,2334636,0,0x62a17fbdu,0x338d2bedu},
    {3833228140u,6147566,2766350,0,0xd362a7d8u,0xd4c32361u},
    {1571784640u,39655636,4255932,0,0x5b9b8a0au,0x32b30812u},
    {2928217779u,27546586,-124463,0,0xe45e9166u,0x3bd00f2cu},
    {3833228140u,0,212940,0,0x3fd2a594u,0x08cb836cu},
    {3833228140u,52143,-9949457,0,0x079fddd0u,0xe931c79fu},
    {2928217779u,0,104782,1,0x81ed0527u,0xf04478a9u},
    {2928217779u,21707291,1295947,1,0x2d46640fu,0xedf7c201u},
    {1571784640u,11107468,2340757,1,0x3228e487u,0xdd9132eeu},
    {1704718496u,35482832,212524,0,0xb0f2d9e8u,0xadce7649u},
    {2928217779u,6432566,-4483206,0,0xd2de125eu,0x5e7d0d3eu},
    {2928217779u,21540590,1489565,0,0x80724e1fu,0xf70de01du},
};
struct Broad52 {struct AtlasCell c;u8 ground;};
static struct Broad52 before52[AREA52];
static u16 stock52[4096];
static void LoadStock52(void)
{
    FILE *f=fopen("data/tilesets/primary/general/metatiles.bin","rb");assert(f);
    for(unsigned i=0;i<4096;i++) {int lo=fgetc(f),hi=fgetc(f);assert(lo!=EOF&&hi!=EOF);stock52[i]=(u16)(lo|(hi<<8));}
    assert(fgetc(f)==EOF);fclose(f);
}
static u32 BroadRead52(const struct Site52 *site,struct Broad52 cells[AREA52])
{
    u32 hash=2166136261u;
    Feed(&hash,gAtlasPlanStats.checksum);Feed(&hash,gAtlasPlanStats.habitatChecksum);
    for(int y=0;y<N52;y++)for(int x=0;x<N52;x++)
    {
        s32 wx=site->x+x-N52/2,wy=site->y+y-N52/2;
        struct Broad52 *r=&cells[y*N52+x];struct AtlasPlanSample p;
        AtlasTerrain_Sample(wx,wy,&r->c);
        r->ground=AtlasTerrain_GroundHeight(wx,wy,&p);
        const u8 *bytes=(const u8 *)&r->c;
        for(unsigned i=0;i<sizeof(r->c);i++)Feed(&hash,bytes[i]);
        Feed(&hash,r->ground);
    }
    return hash;
}
struct Detail52 {
    u16 entry,semantic,depth;
    u8 swim,ford,dive,role,solid,submerged;
    s8 grade[2];
};
static struct Detail52 physical52[2][DETAIL52];
static u32 DetailRead52(const struct Site52 *site,unsigned pair)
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
            struct Detail52 *receipt=&physical52[pair][(y-7)*20+x-7];
            *receipt=(struct Detail52){entry,sem,depth,wet,ford,dive,role,
                AtlasStream_BedSolid(map,x,y),AtlasStream_SubmergedPassable(map,x,y),{gx,gy}};
            u16 base[8],words[8];
            memcpy(base,(entry&512?gAtlasNatureMetatiles:gAtlasPrimaryMetatiles)+(entry&511)*8,sizeof(base));
            bool8 art=AtlasStream_SurfaceWater(map,x,y,words);Feed(&hash,art);
            if(art){for(unsigned i=0;i<4;i++)Feed(&hash,words[i]);memcpy(base,words,8);}
            art=AtlasCascade_Read(map,x,y,entry&1023,words);Feed(&hash,art);if(art)for(unsigned i=0;i<8;i++)Feed(&hash,words[i]);
            art=AtlasShoreArt50_Read(map,x,y,entry&1023,base,stock52,words);Feed(&hash,art);if(art)for(unsigned i=0;i<8;i++)Feed(&hash,words[i]);
            art=AtlasStream_Reef(map,x,y,words);Feed(&hash,art);if(art)for(unsigned i=0;i<4;i++)Feed(&hash,words[i]);
            art=AtlasStream_Lily(map,x,y,words);Feed(&hash,art);if(art)for(unsigned i=0;i<4;i++)Feed(&hash,words[i]);
            assert(AtlasStream_Bed(map,x,y,words));for(unsigned i=0;i<8;i++)Feed(&hash,words[i]);
        }
    }
    assert(!memcmp(map,saved,sizeof(map)));NoMutation();
    return hash;
}


static u8 materials52[2][AREA52];
static u16 entries52[2][AREA52];
static u32 MaterialRead52(const struct Site52 *site,unsigned pair)
{
    u32 hash=2166136261u;
    for(unsigned i=0;i<AREA52;i++){
        s32 x=site->x+i%N52-N52/2,y=site->y+i/N52-N52/2;
        u16 floor,sem=AtlasTiles_Describe(x,y,&floor);
        materials52[pair][i]=sem&3?4:(sem>>2)&3;
        entries52[pair][i]=AtlasTerrain_Tile(x,y);
        Feed(&hash,sem);Feed(&hash,floor);Feed(&hash,entries52[pair][i]);
    }
    return hash;
}
static void CheckCompleteTree52(const struct Site52 *site,unsigned n,u16 entry)
{
    unsigned first=AtlasVegetation_First(entry),part=AtlasVegetation_Part(entry);
    s32 x=site->x+n%N52-N52/2-part%3,y=site->y+n/N52-N52/2-part/3;
    for(unsigned j=0;j<9;j++){
        u16 tile=AtlasTerrain_Tile(x+j%3,y+j/3);
        assert((tile&1023)==first+j);
        assert(tile&0xc00);
    }
}
static unsigned InspectMaterials52(const struct Site52 *site)
{
    unsigned grass=0,sand=0,oldGrass=0,oldSand=0,newGrass=0,coastalSand=0,edge=0,isolated=0,trees=0,wet=0,meadow=0;
    for(unsigned i=0;i<AREA52;i++){
        u8 old=materials52[0][i],now=materials52[1][i];
        oldGrass+=old==0;oldSand+=old==1;grass+=now==0;sand+=now==1;
        wet+=before52[i].c.waterform==ATLAS_SEA;
        if(old==1&&now==0){
            const struct AtlasCell *c=&before52[i].c;
            assert(AtlasBeachCover51_Eligible(c)&&c->moisture>=105&&c->elevation<=122);newGrass++;
            int px=i%N52,py=i/N52;
            bool8 nearWet=FALSE,connected=FALSE;
            for(int dy=-1;dy<=1;dy++)for(int dx=-1;dx<=1;dx++){
                if(!dx&&!dy)continue;
                int nx=px+dx,ny=py+dy;
                if(nx<0||nx>=N52||ny<0||ny>=N52){
                    struct AtlasCell q;
                    AtlasTerrain_Sample(site->x+nx-N52/2,site->y+ny-N52/2,&q);
                    nearWet|=q.waterform!=ATLAS_DRY;continue;
                }
                unsigned n=ny*N52+nx;
                nearWet|=before52[n].c.waterform!=ATLAS_DRY;
                if(!dx||!dy)connected|=materials52[1][n]==0;
            }
            if(nearWet)fprintf(stderr,"new green adjacent to wet at %d,%d seed%u\n",
                site->x+px-N52/2,site->y+py-N52/2,site->seed);
            assert(!nearWet);
            isolated+=!connected;
            meadow+=((entries52[1][i]&1023)==METATILE_General_TallGrass);
        }
        if(now==1){
            unsigned px=i%N52,py=i/N52;
            if((px&&before52[i-1].c.waterform==ATLAS_SEA)
             ||(px+1<N52&&before52[i+1].c.waterform==ATLAS_SEA)
             ||(py&&before52[i-N52].c.waterform==ATLAS_SEA)
             ||(py+1<N52&&before52[i+N52].c.waterform==ATLAS_SEA)) coastalSand++;
        }
        edge+=AtlasTiles_IsSandBorder(entries52[1][i]&1023);
        if(entries52[0][i]!=entries52[1][i] && AtlasVegetation_IsTree(entries52[1][i])){
            CheckCompleteTree52(site,i,entries52[1][i]);trees++;
        }
    }
    unsigned widths[33]={0};
    // Measure actual contiguous sand from genuine sea/dry contact in
    // all four cardinal directions, stopping only at inland grass.
    // No claim is made for directions crossing an inland water pocket,
    // another biome, or the boundary of the sampled natural window.
    if(newGrass)for(unsigned i=0;i<AREA52;i++){
        if(before52[i].c.waterform!=ATLAS_SEA)continue;
        static const int dx[]={-1,1,0,0},dy[]={0,0,-1,1};
        for(unsigned dir=0;dir<4;dir++)for(unsigned d=1;d<=32;d++){
            int x=i%N52+dx[dir]*(int)d,y=i/N52+dy[dir]*(int)d;
            if(x<0||x>=N52||y<0||y>=N52)break;
            unsigned n=y*N52+x;
            if(materials52[1][n]==0){if(materials52[0][n]==1)widths[d-1]++;break;}
            if(materials52[1][n]!=1)break;
        }
    }
    if(newGrass){
        assert(grass>oldGrass&&sand<oldSand);
        if(wet&&coastalSand)assert(edge);
        assert(isolated*20<newGrass+20);
        unsigned count=0,near=0,first=33,last=0;
        for(unsigned i=0;i<33;i++)if(widths[i]){
            count+=widths[i];if(i<=12)near+=widths[i];
            if(i<first)first=i;
            last=i;
        }
        assert(count&&first>=1&&near);
        printf("  actual wet-to-meadow sand transects %u, width %u..%u, %u within 12 tiles\n",count,first,last,near);
    }
    printf("seed%u (%d,%d) sand%u->%u green%u->%u (%u new, isolated%u meadow%u), coastal sand%u rounded borders%u tree parts%u\n",
        site->seed,site->x,site->y,oldSand,sand,oldGrass,grass,newGrass,isolated,meadow,coastalSand,edge,trees);
    return newGrass;
}
static void ComparePhysics52(void)
{
    for(unsigned i=0;i<DETAIL52;i++){
        const struct Detail52 *a=&physical52[0][i],*b=&physical52[1][i];
        // Material and native tile ID can change; water, height, relief,
        // native traversal and actual depth/bed remain the same.
        assert((a->semantic&0xfff3)==(b->semantic&0xfff3));
        assert((a->entry&0xfc00)==(b->entry&0xfc00)
            || (!(a->semantic&3)&&AtlasVegetation_IsTree(b->entry)));
        assert(a->depth==b->depth&&a->swim==b->swim&&a->ford==b->ford
            &&a->dive==b->dive&&a->role==b->role&&a->solid==b->solid
            &&a->submerged==b->submerged);
        assert(!memcmp(a->grade,b->grade,sizeof(a->grade)));
    }
}
struct Replay52 {
    u16 entry,sem,depth;
    u16 surfaceWords[4],shoreWords[8],bedWords[8];
    u8 swim,dive,solid,submerged,surface,shore;
    s8 grade[2];
};
static struct Replay52 Ready52(int x,int y)
{
    struct Replay52 r={0};assert(AtlasStream_ReadLocalSemantics(map,x,y,&r.entry,&r.sem));
    r.depth=AtlasStream_Depth(map,x,y);r.swim=AtlasStream_Swimmable(map,x,y);
    r.dive=AtlasStream_Diveable(map,x,y);r.solid=AtlasStream_BedSolid(map,x,y);
    r.submerged=AtlasStream_SubmergedPassable(map,x,y);
    r.grade[0]=AtlasStream_Grade(map,x,y,x+1,y);r.grade[1]=AtlasStream_Grade(map,x,y,x,y+1);
    r.surface=AtlasStream_SurfaceWater(map,x,y,r.surfaceWords);
    u16 base[8];memcpy(base,(r.entry&512?gAtlasNatureMetatiles:gAtlasPrimaryMetatiles)+(r.entry&511)*8,sizeof(base));
    if(r.surface)memcpy(base,r.surfaceWords,8);
    r.shore=AtlasShoreArt50_Read(map,x,y,r.entry&1023,base,stock52,r.shoreWords);
    assert(AtlasStream_Bed(map,x,y,r.bedWords));
    return r;
}
static void CompareReady52(const struct Replay52 *a,const struct Replay52 *b)
{
    assert(a->entry==b->entry&&a->sem==b->sem&&a->depth==b->depth
        &&a->swim==b->swim&&a->dive==b->dive&&a->solid==b->solid
        &&a->submerged==b->submerged&&a->surface==b->surface&&a->shore==b->shore);
    assert(!memcmp(a->grade,b->grade,sizeof(a->grade)));
    assert(!memcmp(a->bedWords,b->bedWords,sizeof(a->bedWords)));
    if(a->surface)assert(!memcmp(a->surfaceWords,b->surfaceWords,sizeof(a->surfaceWords)));
    if(a->shore)assert(!memcmp(a->shoreWords,b->shoreWords,sizeof(a->shoreWords)));
}
static void Warm52(s32 endX,s32 endY,bool8 vertical)
{
    // Read live ready-ring state before direct/cold reference queries.
    struct Sample {s32 x,y;struct Replay52 r;} samples[41*9];
    unsigned n=0;s32 x=endX-(vertical?0:40),y=endY-(vertical?40:0);
    s32 cx=AtlasTerrain_FloorDiv(x,20),cy=AtlasTerrain_FloorDiv(y,20);
    clock_t t=clock();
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
            struct Sample *s=&samples[n++];s->x=x+dx;s->y=y+dy;s->r=Ready52(s->x-cx*20+7,s->y-cy*20+7);
        }
    }
    assert(gAtlasCacheMisses==1&&gAtlasCacheHits==2&&!gAtlasStreamWaits);
    double elapsed=(double)(clock()-t)/CLOCKS_PER_SEC;
    cx=9999999;cy=9999999;
    for(unsigned i=0;i<n;i++)
    {
        struct Sample *s=&samples[i];int ix=s->x-cx*20+7,iy=s->y-cy*20+7;
        if(ix<7||ix>=27||iy<7||iy>=27)
        {
            cx=AtlasTerrain_FloorDiv(s->x,20);cy=AtlasTerrain_FloorDiv(s->y,20);
            AtlasStream_Reset();assert(AtlasStream_Load(map,cx,cy));ix=s->x-cx*20+7;iy=s->y-cy*20+7;
        }
        struct Replay52 r=Ready52(ix,iy);CompareReady52(&s->r,&r);
    }
    printf("PASS %u cold exact coast-ready entry/depth/grade/art replays, 40 warm steps/two seams, %s axis; no frontier waits, host CPU %.3fs\n",n,vertical?"vertical":"horizontal",elapsed);
}
static void ColdTiming52(unsigned gen,s32 x,s32 y)
{
    Begin(2928217779u,gen);
    // Warm the same canonical water bucket once, then measure complete
    // new terrain/semantic ring loads. Clock time is host diagnostic,
    // not a native map-load timing guarantee.
    s32 cx=AtlasTerrain_FloorDiv(x,20),cy=AtlasTerrain_FloorDiv(y,20);
    AtlasStream_Reset();assert(AtlasStream_Load(map,cx,cy));
    clock_t start=clock();
    for(unsigned i=0;i<8;i++){
        AtlasStream_Reset();assert(AtlasStream_Load(map,cx,cy));
    }
    printf("Gen%u actual cold ring load host CPU mean %.3f ms (%d,%d)\n",gen,
        1000.0*(clock()-start)/(8*CLOCKS_PER_SEC),x,y);
}
int main(void)
{
    setbuf(stdout,NULL);LoadStock52();unsigned improved=0,gained=0;
    static struct Broad52 current[AREA52];
    for(unsigned i=0;i<sizeof(sites52)/sizeof(*sites52);i++){
        const struct Site52 *s=&sites52[i];Begin(s->seed,51);
        u32 broad=BroadRead52(s,before52),detail=DetailRead52(s,0);
        assert(broad==s->broad&&detail==s->detail);
        u32 m0=MaterialRead52(s,0);
        Begin(s->seed,52);
        assert(BroadRead52(s,current)==broad);
        assert(!memcmp(before52,current,sizeof(before52)));
        u32 d1=DetailRead52(s,1),m1=MaterialRead52(s,1);
        ComparePhysics52();
        if(!s->coast) assert(d1==detail&&m0==m1);
        unsigned n=InspectMaterials52(s);gained+=n;improved+=n!=0;
    }
    assert(improved>=2&&gained>100);
    printf("PASS Gen52 %zu frozen natural geography/art windows, %zu detailed paired physical receipts, %u new green cells in %u sites\n",
        sizeof(sites52)/sizeof(*sites52),DETAIL52*sizeof(sites52)/sizeof(*sites52),gained,improved);
    ColdTiming52(51,11408747,2340755);ColdTiming52(52,11408747,2340755);
    Begin(2928217779u,52);Warm52(11408747,2340755,FALSE);Warm52(11408747,2340755,TRUE);
    Begin(2928217779u,52);Warm52(0,104782,FALSE);
    Begin(1571784640u,52);Warm52(11107468,2340757,TRUE);
}
