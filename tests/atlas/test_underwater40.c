/* Natural underwater presentation and unchanged surface witnesses frozen at e260c572. */
#include "../../src/atlas_stream.c"
#include "atlas_swim.h"
#include "atlas_bed_geometry.h"
#include <limits.h>
#include <assert.h>
#include <stdio.h>

static const struct {u32 seed; s32 x,y; u32 surfaceHash,bedHash;} sites[]={
 {3833228140u,29217219,-4681557,0x45da44ecu,0xadacaf66u}, // fresh river
 {3833228140u,6731316,260424,0x0eb2d4acu,0x8710bd70u}, // fresh lake
 {3833228140u,52143,-9949457,0xdff53a6au,0xe83145afu}, // polar sea
 {3833228140u,2850000,0,0xc7424aacu,0xc56d89c9u}, // warm shelf 14m
 {3833228140u,3650000,0,0x81b60aacu,0x2ea78d3eu}, // warm shelf 46m
 {3833228140u,3250000,0,0xdc5115ccu,0xa1ec5c2bu}, // warm slope 168m
 {3833228140u,15650000,0,0x8511aa2cu,0x5dda7370u}, // warm basin 1358m
 {3833228140u,16050000,0,0xbf7e552cu,0x35c792cfu}, // warm abyss 2526m
 {3833228140u,33650000,-8300000,0xf9544eacu,0x38a008c5u}, // cold shelf 30m
 {3833228140u,33650000,-8400000,0x56025b8cu,0x05b1c84cu}, // cold shelf 78m
 {3833228140u,32850000,-8700000,0x8251522cu,0x952bf1e6u}, // cold slope 426m
 {3833228140u,32850000,-9000000,0xc9a243c1u,0x19b3e4b2u}, // cold basin 1358m
 {3833228140u,50000,-9000000,0x366ae1c7u,0xc10e4508u}, // cold abyss 4710m
 {3833228140u,12850000,-3500000,0xa2a2042cu,0x154f7401u}, // temperate shelf 10m
 {0,2500279,3404745,0x1dee1585u,0x30560888u}, // natural waterfall/hazard
 {0,37553153,5532720,0x50aef53cu,0x2056522du}, // natural rapids/hazard
 {3833228140u,0,212940,0xab032db4u,0x93a64e3cu}, // longitude seam
};
static u16 map[35*34],saved[35*34],entrySnapshot[SIDE*SIDE],semSnapshot[SIDE*SIDE];
static u8 accentSnapshot[sizeof(sAccent)];
static unsigned actualFeatures[6],actualSolids,actualOpen,actualShallow,actualRejected;
static void Equal(struct AtlasBedCell a,struct AtlasBedCell b);
static void Eligible(struct AtlasBedCell b,unsigned form,unsigned distance,unsigned height,s32 y);
static void Capture(void)
{
    memcpy(entrySnapshot,sEntries,sizeof(sEntries));memcpy(semSnapshot,sSemantics,sizeof(sSemantics));
    memcpy(accentSnapshot,sAccent,sizeof(sAccent));
}
static void NoMutation(void)
{
    assert(!memcmp(entrySnapshot,sEntries,sizeof(sEntries))&&!memcmp(semSnapshot,sSemantics,sizeof(sSemantics))
        &&!memcmp(accentSnapshot,sAccent,sizeof(sAccent)));
}
static void CheckArt(int x,int y,const u16 words[8],unsigned depth,bool8 wet)
{
    if(AtlasWorld_Generation()<40)return;
    struct AtlasBedCell b={ATLAS_BED_SAND,ATLAS_BED_BARE,3,0};
    bool8 described=AtlasStream_BedGeometry(map,x,y,&b),solid=!wet||AtlasStream_BedSolid(map,x,y);
    assert(described==!!depth);
    for(unsigned q=0;q<4;q++)
    {
        unsigned id=words[q]&1023;
        unsigned base=gAtlasBedWords40[0]&1023;
        assert(id>=base&&id<base+36);
        unsigned role=id-base;
        if(solid)
        {
            assert((role>=16&&role<20)||(role>=32&&role<36));
            assert((words[q]>>12)==11);
        }
        else
        {
            assert(role<16);
            static const unsigned expected[4]={10,9,10,11};
            unsigned expectedPalette=expected[b.tone];
            assert((words[q]>>12)==expectedPalette);
        }
        unsigned ov=words[q+4];
        if(!solid&&(b.feature==ATLAS_BED_EELGRASS||b.feature==ATLAS_BED_KELP))
            assert(ov==gAtlasBedWords40[24+q]&&(ov>>12)==6);
        else if(!solid&&b.feature==ATLAS_BED_CORAL)
            assert(ov==gAtlasBedWords40[28+q]&&(ov>>12)==11);
        else if(ov)
            assert(solid&&described&&b.feature==ATLAS_BED_ROCK&&ov==gAtlasBedWords40[20+q]&&(ov>>12)==7);
    }
}
static void CheckShared(s32 wx,s32 wy,int x,int y,u16 sem,unsigned depth)
{
    struct AtlasBedCell b={0x11,0x22,0x33,0x44},before=b;
    unsigned gen=AtlasWorld_Generation();
    bool8 ready=AtlasStream_BedGeometry(map,x,y,&b);
    if(gen<40||!depth)
    {
        assert(!ready);Equal(b,before);
        assert(!AtlasStream_BedSolid(map,x,y));
        assert(AtlasStream_SubmergedPassable(map,x,y)==(depth>=3));
        if(gen>=40)actualRejected++;
        return;
    }
    unsigned distance=depth<5?depth:5,form=sem&3,height=ATLAS_PLAN_SEA;
    if(form==ATLAS_SEA)
    {
        struct AtlasPlanSample plan;AtlasPlan_SampleDetail(wx,wy,&plan);height=plan.height;
    }
    struct AtlasBedCell expected=AtlasBed_Classify(gAtlasWorldSeed,wx,wy,form,distance,height);
    assert(ready);Equal(b,expected);Eligible(b,form,distance,height,wy);
    bool8 solid=AtlasBed_Solid(b);
    assert(AtlasStream_BedSolid(map,x,y)==solid);
    assert(AtlasStream_SubmergedPassable(map,x,y)==(depth>=3&&!solid));
    assert(AtlasStream_Swimmable(map,x,y));
    assert(AtlasStream_Diveable(map,x,y)==(depth>=3));
    actualFeatures[b.feature]++;
    if(solid)actualSolids++;
    else if(depth>=3)actualOpen++;
    else actualShallow++;
}
static void Refusal(int x,int y)
{
    struct AtlasBedCell b={1,2,3,4},old=b;
    assert(!AtlasStream_BedGeometry(NULL,x,y,&b));
    assert(!AtlasStream_BedGeometry(map+1,x,y,&b));
    assert(!AtlasStream_BedGeometry(map,INT_MIN,INT_MAX,&b));
    assert(!AtlasStream_BedGeometry(map,x,y,NULL));
    assert(!AtlasStream_BedSolid(map+1,x,y));
    assert(!AtlasStream_SubmergedPassable(map+1,x,y));
    Equal(b,old);
    u16 original=map[y*35+x];map[y*35+x]^=0x400;
    assert(!AtlasStream_BedGeometry(map,x,y,&b));
    assert(!AtlasStream_BedSolid(map,x,y)&&!AtlasStream_SubmergedPassable(map,x,y));
    map[y*35+x]=original;
    s32 i=Index(sMapX+x,sMapY+y);
    u16 entry=sEntries[i];sEntries[i]&=~READY;
    assert(!AtlasStream_BedGeometry(map,x,y,&b));
    assert(!AtlasStream_BedSolid(map,x,y)&&!AtlasStream_SubmergedPassable(map,x,y));
    sEntries[i]=entry;Equal(b,old);
}
static void Feed(u32 *hash,u32 v)
{
    for(unsigned i=0;i<4;i++){*hash^=v&255;*hash*=16777619u;v>>=8;}
}
static void Begin(u32 seed,unsigned generation)
{
    assert(AtlasWorld_SetGeneration(generation));assert(AtlasPlan_Begin(seed));
    while(!AtlasPlan_Step(256)){}
    AtlasStream_Reset();
}
static void Measure(s32 cx,s32 cy,u32 *surfaceHash,u32 *bedHash)
{
    AtlasStream_Reset();assert(AtlasStream_Load(map,cx,cy));memcpy(saved,map,sizeof(map));Capture();
    for(int y=7;y<27;y++)
    {
        u16 row[20];AtlasTiles_FillRow(row,cx*20,cy*20+y-7,20);
        for(int x=7;x<27;x++)
        {
            s32 wx=cx*20+x-7,wy=cy*20+y-7;
            u16 tile,sem,floor,words[8];
            struct AtlasCell cell,wrap;
            AtlasTerrain_Sample(wx,wy,&cell);AtlasTerrain_Sample(wx+ATLAS_WORLD_WIDTH,wy,&wrap);
            assert(!memcmp(&cell,&wrap,sizeof(cell)));
            assert(AtlasStream_ReadLocalSemantics(map,x,y,&tile,&sem));
            assert(tile==row[x-7]&&tile==AtlasTerrain_Tile(wx,wy)&&tile==AtlasTerrain_Tile(wx-ATLAS_WORLD_WIDTH,wy));
            assert(sem==AtlasTiles_Describe(wx,wy,&floor));
            Feed(surfaceHash,tile);Feed(surfaceHash,sem);Feed(surfaceHash,floor);
            Feed(surfaceHash,cell.temperature);Feed(surfaceHash,cell.moisture);Feed(surfaceHash,cell.biome);
            Feed(surfaceHash,cell.elevation);Feed(surfaceHash,cell.waterform);Feed(surfaceHash,cell.landform);
            bool8 wet=AtlasStream_Swimmable(map,x,y),ford=AtlasStream_Ford(map,x,y,NULL);
            unsigned depth=AtlasStream_Depth(map,x,y);
            bool8 dive=AtlasStream_Diveable(map,x,y);
            assert(dive==(depth>=3));
            CheckShared(wx,wy,x,y,sem,depth);
            Feed(surfaceHash,wet);Feed(surfaceHash,ford);Feed(surfaceHash,depth);Feed(surfaceHash,dive);
            bool8 drawn=AtlasStream_SurfaceWater(map,x,y,words);
            Feed(surfaceHash,drawn);
            if(drawn)for(unsigned q=0;q<4;q++)Feed(surfaceHash,words[q]);
            assert(AtlasStream_Bed(map,x,y,words));
            CheckArt(x,y,words,depth,wet);
            for(unsigned q=0;q<8;q++)Feed(bedHash,words[q]);
        }
    }
    if(AtlasWorld_Generation()>=40)Refusal(17,17);
    assert(!memcmp(saved,map,sizeof(map)));NoMutation();
}
static unsigned Features[6],Substrates[3],pureCells,pureSolids,purePatches,solidEquivalences;
static void Equal(struct AtlasBedCell a,struct AtlasBedCell b)
{
    assert(a.substrate==b.substrate&&a.feature==b.feature&&a.tone==b.tone&&a.relief==b.relief);
}
static void Eligible(struct AtlasBedCell b,unsigned form,unsigned distance,unsigned height,s32 y)
{
    assert(b.substrate<=ATLAS_BED_STONE&&b.feature<=ATLAS_BED_ROCK&&b.tone<=3&&b.relief<=2);
    if(!distance||form==ATLAS_DRY){assert(!b.tone&&!b.feature&&!b.relief);return;}
    assert(b.tone>=1);
    if(distance<3)assert(!b.feature&&!b.relief&&!AtlasBed_Solid(b));
    if(b.feature==ATLAS_BED_REEF||b.feature==ATLAS_BED_CORAL)
    {
        assert(form==ATLAS_SEA);
        assert(y>-(ATLAS_WORLD_HALF_HEIGHT*11/20)&&y<ATLAS_WORLD_HALF_HEIGHT*11/20);
        assert(height+10>=ATLAS_PLAN_SEA);
    }
    if(b.feature==ATLAS_BED_KELP)
    {
        assert(form==ATLAS_SEA&&height+10>=ATLAS_PLAN_SEA);
    }
    if(b.feature==ATLAS_BED_EELGRASS&&form==ATLAS_SEA)assert(height+10>=ATLAS_PLAN_SEA);
    if(b.relief){assert(b.substrate==ATLAS_BED_STONE);assert(b.feature==ATLAS_BED_ROCK||b.feature==ATLAS_BED_REEF);}
    assert(!!AtlasBed_Solid(b)==(b.relief==2));
}
static unsigned CountConnected(const bool8 cells[100])
{
    bool8 seen[100]={0};
    unsigned queue[100],head=0,tail=0,num=0;
    for(unsigned i=0;i<100;i++)if(cells[i])
    {
        if(!tail){queue[tail++]=i;seen[i]=TRUE;}
        num++;
    }
    while(head<tail)
    {
        unsigned p=queue[head++];int x=p%10,y=p/10;
        static const s8 delta[4][2]={{1,0},{-1,0},{0,1},{0,-1}};
        for(unsigned d=0;d<4;d++)
        {
            int nx=x+delta[d][0],ny=y+delta[d][1];
            if(nx<0||nx>=10||ny<0||ny>=10)continue;
            unsigned n=ny*10+nx;
            if(cells[n]&&!seen[n]){queue[tail++]=n;seen[n]=TRUE;}
        }
    }
    assert(num==tail);
    return num;
}
static void Pure(void)
{
    static const u32 seeds[]={0,1571784640u,2928217779u,3833228140u};
    static const s32 lats[]={-9000000,-3500000,0,3500000,9000000};
    static const unsigned heights[]={10,70,89,99,111,120,121,160};
    for(unsigned si=0;si<sizeof(seeds)/sizeof(*seeds);si++)
    for(unsigned li=0;li<sizeof(lats)/sizeof(*lats);li++)
    for(unsigned h=0;h<sizeof(heights)/sizeof(*heights);h++)
    for(unsigned form=ATLAS_SEA;form<=ATLAS_LAKE;form++)
    for(unsigned parcel=0;parcel<12;parcel++)
    {
        s32 x0=parcel?((s32)parcel*3871270)%ATLAS_WORLD_WIDTH:ATLAS_WORLD_WIDTH-10;
        s32 y0=lats[li];
        bool8 core[100]={0},feature[100]={0};
        unsigned type=ATLAS_BED_BARE;
        for(unsigned i=0;i<100;i++)
        {
            s32 x=x0+i%10,y=y0+i/10;
            struct AtlasBedCell b=AtlasBed_Classify(seeds[si],x,y,form,5,heights[h]);
            Equal(b,AtlasBed_Classify(seeds[si],x,y,form,5,heights[h]));
            Equal(b,AtlasBed_Classify(seeds[si],x-ATLAS_WORLD_WIDTH,y,form,5,heights[h]));
            Equal(b,AtlasBed_Classify(seeds[si],x+ATLAS_WORLD_WIDTH,y,form,5,heights[h]));
            Eligible(b,form,5,heights[h],y);
            core[i]=AtlasBed_Solid(b);
            feature[i]=b.feature==ATLAS_BED_ROCK||b.feature==ATLAS_BED_REEF||b.feature==ATLAS_BED_CORAL;
            if(feature[i]){if(type!=ATLAS_BED_BARE)assert(type==b.feature);type=b.feature;}
            unsigned lx=i%10,ly=i/10;
            if(lx<2||lx>=8||ly<2||ly>=8)assert(!core[i]);
            for(unsigned d=0;d<=6;d++)
            {
                struct AtlasBedCell depth=AtlasBed_Classify(seeds[si],x,y,form,d,heights[h]);
                Eligible(depth,form,d,heights[h],y);
                bool8 solid=AtlasBed_Solid(depth);
                assert(AtlasBed_SolidAt(seeds[si],x,y,form,d,heights[h])==solid);
                assert(AtlasBed_SolidAt(seeds[si],x-ATLAS_WORLD_WIDTH,y,form,d,heights[h])==solid);
                assert(AtlasBed_SolidAt(seeds[si],x+ATLAS_WORLD_WIDTH,y,form,d,heights[h])==solid);
                solidEquivalences+=3;
            }
            Features[b.feature]++;Substrates[b.substrate]++;pureCells++;
        }
        unsigned nc=CountConnected(core),nf=CountConnected(feature);
        if(nc){assert(nc>=3&&nf>=nc);pureSolids+=nc;}
        if(nf){assert(nf>=3);purePatches++;}
        /* Entire two-tile perimeter provides an unblocked native-sized
         * route around every contiguous solid core, and between parcels. */
        bool8 free[100];for(unsigned i=0;i<100;i++)free[i]=!core[i];
        assert(CountConnected(free)==100-nc);
    }
    for(unsigned f=0;f<6;f++)assert(Features[f]);
    for(unsigned s=0;s<3;s++)assert(Substrates[s]);
    assert(pureSolids&&purePatches);
    struct AtlasBedCell zero={0};
    Equal(zero,AtlasBed_Classify(0,0,0,ATLAS_DRY,5,100));
    Equal(zero,AtlasBed_Classify(0,0,0,ATLAS_SEA,0,100));
    Equal(zero,AtlasBed_Classify(0,0,INT_MAX,ATLAS_SEA,5,100));
    Equal(zero,AtlasBed_Classify(0,0,INT_MIN,ATLAS_SEA,5,100));
    // Explicit crossing values at the reef shelf cutoff, polar edge and
    // latitude threshold, including invalid forms and large clamped depths.
    const s32 ys[]={-ATLAS_WORLD_HALF_HEIGHT-1,-ATLAS_WORLD_HALF_HEIGHT,-ATLAS_WORLD_HALF_HEIGHT+1,
        -ATLAS_WORLD_HALF_HEIGHT*11/20-1,-ATLAS_WORLD_HALF_HEIGHT*11/20,-ATLAS_WORLD_HALF_HEIGHT*11/20+1,
        ATLAS_WORLD_HALF_HEIGHT*11/20-1,ATLAS_WORLD_HALF_HEIGHT*11/20,ATLAS_WORLD_HALF_HEIGHT*11/20+1,
        ATLAS_WORLD_HALF_HEIGHT-1,ATLAS_WORLD_HALF_HEIGHT};
    const s32 xs[]={-1,0,1,ATLAS_WORLD_WIDTH-1,ATLAS_WORLD_WIDTH,ATLAS_WORLD_WIDTH+1,10,11,12,14,15,16,17,18,19};
    const unsigned boundaryHeights[]={ATLAS_PLAN_SEA-11,ATLAS_PLAN_SEA-10,ATLAS_PLAN_SEA-9,ATLAS_PLAN_SEA-33,ATLAS_PLAN_SEA-32,ATLAS_PLAN_SEA-31};
    const unsigned distances[]={0,1,2,3,4,5,6,UINT_MAX};
    for(unsigned si=0;si<sizeof(seeds)/sizeof(*seeds);si++)for(unsigned iy=0;iy<sizeof(ys)/sizeof(*ys);iy++)
    for(unsigned ix=0;ix<sizeof(xs)/sizeof(*xs);ix++)for(unsigned f=0;f<=ATLAS_LAKE+1;f++)
    for(unsigned h=0;h<sizeof(boundaryHeights)/sizeof(*boundaryHeights);h++)for(unsigned d=0;d<sizeof(distances)/sizeof(*distances);d++)
    {
        bool8 solid=AtlasBed_Solid(AtlasBed_Classify(seeds[si],xs[ix],ys[iy],f,distances[d],boundaryHeights[h]));
        assert(AtlasBed_SolidAt(seeds[si],xs[ix],ys[iy],f,distances[d],boundaryHeights[h])==solid);
        solidEquivalences++;
    }
    printf("PASS %u optimized exact solid predicate equivalences including depth edges, invalid forms, climate cutoffs and longitude wrap\n",solidEquivalences);
    printf("PASS %u physical geometry samples, %u connected rock/coral patches, %u solid core cells; all 6 features and 3 substrates, guaranteed connected perimeter routes, canonical longitude\n",pureCells,purePatches,pureSolids);
}
static void BroadPlants(void)
{
    unsigned largest[2]={0,0};
    for(unsigned climate=0;climate<2;climate++)for(unsigned parcel=0;parcel<64;parcel++)
    {
        enum { N=20 };
        u32 seed=3833228140u;
        s32 x0=parcel*20,y0=climate?-8500000:0;
        unsigned form=climate?ATLAS_SEA:ATLAS_LAKE;
        bool8 plant[N*N]={0},seen[N*N]={0};
        unsigned target=climate?ATLAS_BED_KELP:ATLAS_BED_EELGRASS;
        for(unsigned i=0;i<N*N;i++)
        {
            struct AtlasBedCell b=AtlasBed_Classify(seed,x0+i%N,y0+i/N,form,5,ATLAS_PLAN_SEA-8);
            plant[i]=b.feature==target;
            if(plant[i])assert(!AtlasBed_Solid(b));
        }
        for(unsigned i=0;i<N*N;i++)if(plant[i]&&!seen[i])
        {
            u16 queue[N*N];unsigned head=0,tail=0;queue[tail++]=i;seen[i]=TRUE;
            while(head<tail)
            {
                unsigned p=queue[head++];int x=p%N,y=p/N;
                static const s8 delta[4][2]={{1,0},{-1,0},{0,1},{0,-1}};
                for(unsigned d=0;d<4;d++)
                {
                    int nx=x+delta[d][0],ny=y+delta[d][1];
                    if(nx<0||nx>=N||ny<0||ny>=N)continue;
                    unsigned n=ny*N+nx;
                    if(plant[n]&&!seen[n]){queue[tail++]=n;seen[n]=TRUE;}
                }
            }
            if(tail>largest[climate])largest[climate]=tail;
        }
    }
    assert(largest[0]>=64&&largest[1]>=64);
    printf("PASS connected broad traversable vegetation patches: freshwater eelgrass %u tiles, cold kelp %u tiles\n",largest[0],largest[1]);
}
static unsigned warmSteps,warmSamples;
static void Warm(s32 targetX,s32 y)
{
    struct Read {s32 x,y;struct AtlasBedCell bed;u16 words[8];bool8 described,solid,passable;};
    struct Read reads[41*25];unsigned n=0;
    s32 start=targetX-40,cx=AtlasTerrain_FloorDiv(start,20),cy=AtlasTerrain_FloorDiv(y,20);
    AtlasWater_Reset();AtlasStream_Reset();assert(AtlasStream_Load(map,cx,cy));
    for(unsigned f=0;f<80;f++)AtlasStream_Tick(cx,cy,start-cx*20,y-cy*20);
    for(s32 wx=start;wx<=targetX;wx++)
    {
        if(wx!=start)
        {
            assert(AtlasStream_CanStep(4));s32 next=AtlasTerrain_FloorDiv(wx,20);
            if(next!=cx){cx=next;assert(AtlasStream_Load(map,cx,cy));}
            for(unsigned f=0;f<8;f++)AtlasStream_Tick(cx,cy,wx-cx*20,y-cy*20);
            warmSteps++;
        }
        for(int dy=-2;dy<=2;dy++)for(int dx=-2;dx<=2;dx++)
        {
            struct Read *r=&reads[n++];r->x=wx+dx;r->y=y+dy;
            s32 lx=r->x-cx*20+7,ly=r->y-cy*20+7;
            r->described=AtlasStream_BedGeometry(map,lx,ly,&r->bed);
            r->solid=AtlasStream_BedSolid(map,lx,ly);
            r->passable=AtlasStream_SubmergedPassable(map,lx,ly);
            assert(AtlasStream_Bed(map,lx,ly,r->words));
        }
    }
    assert(gAtlasCacheMisses==1&&gAtlasCacheHits==2&&!gAtlasStreamWaits);
    // Replay identical world cells under cold bindings (including wrap),
    // comparing exact art and shared physical descriptors, not screen IDs.
    cx=AtlasTerrain_FloorDiv(start,20);AtlasStream_Reset();assert(AtlasStream_Load(map,cx,cy));
    for(unsigned i=0;i<n;i++)
    {
        const struct Read *r=&reads[i];
        s32 lx=r->x-cx*20+7,ly=r->y-cy*20+7;
        if(lx<3||lx>=32){cx=AtlasTerrain_FloorDiv(r->x,20);AtlasStream_Reset();assert(AtlasStream_Load(map,cx,cy));lx=r->x-cx*20+7;}
        struct AtlasBedCell b;u16 words[8];
        assert(AtlasStream_BedGeometry(map,lx,ly,&b)==r->described);
        if(r->described)Equal(b,r->bed);
        assert(AtlasStream_BedSolid(map,lx,ly)==r->solid);
        assert(AtlasStream_SubmergedPassable(map,lx,ly)==r->passable);
        assert(AtlasStream_Bed(map,lx,ly,words)&&!memcmp(words,r->words,sizeof(words)));
        warmSamples++;
    }
}
static void Apron(s32 cx,s32 cy)
{
    struct Border {s32 x,y;u16 words[8];struct AtlasBedCell b;bool8 geom,solid,passable;} samples[4*20];
    unsigned n=0;
    AtlasStream_Reset();assert(AtlasStream_Load(map,cx,cy));
    for(unsigned side=0;side<4;side++)for(int p=7;p<27;p++)
    {
        s32 x=side==0?0:side==1?34:p,y=side==2?0:side==3?33:p;
        struct Border *r=&samples[n++];
        r->x=x;r->y=y;r->geom=AtlasStream_BedGeometry(map,x,y,&r->b);
        r->solid=AtlasStream_BedSolid(map,x,y);r->passable=AtlasStream_SubmergedPassable(map,x,y);
        assert(AtlasStream_Bed(map,x,y,r->words));
    }
    n=0;
    for(unsigned side=0;side<4;side++)
    {
        s32 nx=cx+(side==0?-1:side==1?1:0),ny=cy+(side==2?-1:side==3?1:0);
        AtlasStream_Reset();assert(AtlasStream_Load(map,nx,ny));
        for(int p=7;p<27;p++)
        {
            struct Border *r=&samples[n++];
            s32 x=r->x+(cx-nx)*20,y=r->y+(cy-ny)*20;
            struct AtlasBedCell b;u16 words[8];
            assert(AtlasStream_BedGeometry(map,x,y,&b)==r->geom);
            if(r->geom)Equal(r->b,b);
            assert(AtlasStream_BedSolid(map,x,y)==r->solid);
            assert(AtlasStream_SubmergedPassable(map,x,y)==r->passable);
            assert(AtlasStream_Bed(map,x,y,words)&&!memcmp(words,r->words,sizeof(words)));
        }
    }
    printf("PASS %u exact bed words and physical roles across four ready apron boundaries\n",n);
}
static void Legacy(void)
{
    static const struct {unsigned generation;u32 surface,bed;} legacy[]={
        {3,0x70f37977u,0xee866391u},
        {28,0xb52ae931u,0x073b3f99u},
        {30,0xb52ae931u,0x073b3f99u},
        {34,0xbe274f43u,0x0ed19b61u},
        {37,0xbe274f43u,0x0ed19b61u},
        {38,0xbe274f43u,0x0ed19b61u},
    };
    for(unsigned j=0;j<sizeof(legacy)/sizeof(*legacy);j++)
    {
        Begin(3833228140u,legacy[j].generation);
        u32 sh=2166136261u,bh=2166136261u;
        for(unsigned i=0;i<3;i++)Measure(AtlasTerrain_FloorDiv(sites[i].x,20),AtlasTerrain_FloorDiv(sites[i].y,20),&sh,&bh);
        assert(sh==legacy[j].surface&&bh==legacy[j].bed);
        printf("PASS historical gen %u exact surface/dive visuals %08x/%08x\n",legacy[j].generation,sh,bh);
    }
}
int main(void)
{
    setbuf(stdout,NULL);
    Pure();
    BroadPlants();
    Legacy();
    unsigned changed=0;
    for(unsigned i=0;i<sizeof(sites)/sizeof(*sites);i++)
    {
        Begin(sites[i].seed,39);
        u32 sh=2166136261u,bh=2166136261u;
        Feed(&sh,gAtlasPlanStats.checksum);Feed(&sh,gAtlasPlanStats.habitatChecksum);
        Measure(AtlasTerrain_FloorDiv(sites[i].x,20),AtlasTerrain_FloorDiv(sites[i].y,20),&sh,&bh);
        assert(sh==sites[i].surfaceHash&&bh==sites[i].bedHash);
        Begin(sites[i].seed,40);
        sh=bh=2166136261u;
        Feed(&sh,gAtlasPlanStats.checksum);Feed(&sh,gAtlasPlanStats.habitatChecksum);
        Measure(AtlasTerrain_FloorDiv(sites[i].x,20),AtlasTerrain_FloorDiv(sites[i].y,20),&sh,&bh);
        assert(sh==sites[i].surfaceHash);
        changed+=bh!=sites[i].bedHash;
        printf("PASS seed %u (%d,%d): unchanged surface %08x; bed %08x -> %08x\n",sites[i].seed,sites[i].x,sites[i].y,sh,sites[i].bedHash,bh);
    }
    Begin(3833228140u,40);
    Warm(2850000,0);Warm(32850000,-9000000);Warm(0,212940);
    Apron(2850000/20,0);Apron(0,212940/20);
    assert(warmSteps==120&&warmSamples==3075);
    printf("PASS %u warmed steps across six chunk seams and %u cold replay art/collision comparisons, no frontier waits\n",warmSteps,warmSamples);
    printf("PASS actual ready native descriptors: bare=%u eelgrass=%u kelp=%u coral=%u reef=%u rock=%u; solid=%u submerged-open=%u shallow=%u dry/hazard=%u\n",
        actualFeatures[0],actualFeatures[1],actualFeatures[2],actualFeatures[3],actualFeatures[4],actualFeatures[5],actualSolids,actualOpen,actualShallow,actualRejected);
    assert(changed&&actualSolids&&actualOpen&&actualShallow&&actualRejected);
    for(unsigned i=0;i<6;i++)assert(actualFeatures[i]);
    return 0;
}
