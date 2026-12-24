/* Local terrain receipts frozen from immutable master a518e210. */
#include "../../src/atlas_stream.c"
#include "atlas_cascade_art.h"
#include "atlas_cave_art.h"
#include "atlas_hydraulic_banks.h"
#include "atlas_cave.h"
#include "atlas_geo.h"
#include "atlas_tile_rules.h"
#include <assert.h>
#include <stdio.h>

static const struct {u32 seed, hash;s32 site[3][2];} sites[]={
    {0,0x0d2b8e4eu,{{2500279,3404742},{37553153,5532717},{25046811,3617529}}},
    {1571784640u,0x23abb36au,{{25052298,-2127993},{39655636,4255932},{2922085,3617528}}},
    {2928217779u,0xbdb2a14bu,{{33412339,-4255968},{15042141,3404742},{1669737,3191942}}},
    {1704718496u,0x2d8328ebu,{{28399088,-1702398},{28379694,-5107158},{21289780,3191936}}},
    {3833228140u,0x12ce3975u,{{30072900,-851208},{8767830,3404742},{22959595,3191936}}},
};
enum { CHUNKS=27, TILES=400 };
struct Observation {struct AtlasCell c;u16 tile,sem,depth;bool8 wet,ford;u8 routes;};
static struct Observation previous[CHUNKS][TILES];
static u16 map[1190],backup[1190],interior[1190];
static u32 hash;
static unsigned walls, shoulders, caveShoulders, caveCaps, oldWater, warmSteps, warmFrames;
static void Feed(u32 value)
{
    for(unsigned i=0;i<4;i++){hash^=value&255;hash*=16777619u;value>>=8;}
}
static void Begin(u32 seed,unsigned gen)
{
    assert(AtlasWorld_SetGeneration(gen));assert(AtlasPlan_Begin(seed));while(!AtlasPlan_Step(256)){}
    AtlasStream_Reset();
}
static void CheckCap(s32 x,s32 y,u16 oldEntry,u16 oldSemantic,unsigned oldRoutes)
{
    const u8 around[]={7,8,13,18,17,16,11,6};
    u16 halo[25],floor;
    assert(AtlasCaveArt_CapCandidate(oldEntry,oldSemantic));
    for(unsigned i=0;i<25;i++)halo[i]=AtlasTiles_Describe(x+(s32)(i%5)-2,y+(s32)(i/5)-2,&floor);
    assert(halo[12]==oldSemantic&&AtlasCaveArt_Cap(x,y,halo));
    assert(AtlasTerrain_Tile(x,y)==(0x3400|ATLAS_SOLID_ROCK_BOULDER));
    assert(AtlasTerrain_Tile(x,y+1)==(0x3400|ATLAS_CAVE_MOUTH));
    /* Independent check of the rendered, dry, same-tier walking ring,
     * not simply another call to the cap eligibility predicate. */
    unsigned open=0,tier=(halo[12]>>4)&7;
    for(unsigned i=0;i<8;i++)
    {
        unsigned p=around[i];
        if(!(AtlasTerrain_Tile(x+(s32)(p%5)-2,y+(s32)(p/5)-2)&0xc00))
        {
            assert(!(halo[p]&3)&&((halo[p]>>4)&7)==tier);
            open|=1u<<i;
        }
    }
    unsigned routes=oldRoutes;
    assert((routes&1)&&(routes&(routes-1))&&((open&routes)==routes));
    unsigned reached=1;
    for(unsigned i=0;i<8;i++)reached|=((reached<<1)|(reached>>1)|(reached>>7)|(reached<<7))&open;
    assert((reached&routes)==routes);
}
static void SampleChunk(unsigned gen,unsigned chunk,s32 wx,s32 wy)
{
    s32 cx=AtlasTerrain_FloorDiv(wx,20),cy=AtlasTerrain_FloorDiv(wy,20);
    AtlasStream_Reset();assert(AtlasStream_Load(map,cx,cy));memcpy(backup,map,sizeof(map));
    for(int y=7;y<27;y++){
        u16 row[20];AtlasTiles_FillRow(row,cx*20,cy*20+y-7,20);
        for(int x=7;x<27;x++){
            s32 px=cx*20+x-7,py=cy*20+y-7;
            struct AtlasCell c,alt;AtlasTerrain_Sample(px,py,&c);
            AtlasTerrain_Sample(px+ATLAS_WORLD_WIDTH,py,&alt);assert(!memcmp(&c,&alt,sizeof(c)));
            Feed(c.elevation);Feed(c.temperature);Feed(c.moisture);Feed(c.biome);Feed(c.landform);
            Feed(c.humidity);Feed(c.seasonalRange);Feed(c.waterform);Feed(c.valley);
            u16 tile,sem,floor;
            assert(AtlasStream_ReadLocalSemantics(map,x,y,&tile,&sem));
            assert(tile==row[x-7]&&tile==AtlasTerrain_Tile(px,py)&&tile==AtlasTerrain_Tile(px-ATLAS_WORLD_WIDTH,py));
            assert(sem==AtlasTiles_Describe(px,py,&floor)&&((sem&3)==c.waterform));
            Feed(tile);Feed(sem);Feed(floor);Feed(AtlasRules_Attributes(tile));Feed(AtlasRules_Placement(tile));
            bool8 wet=AtlasStream_Swimmable(map,x,y),ford=AtlasStream_Ford(map,x,y,NULL);
            u16 depth=AtlasStream_Depth(map,x,y);bool8 dive=AtlasStream_Diveable(map,x,y);
            assert(dive==(depth>=ATLAS_DIVE_MIN_METERS));
            Feed(wet);Feed(ford);Feed(depth);Feed(dive);
            Feed((u8)AtlasStream_Grade(map,x,y,x+1,y));Feed((u8)AtlasStream_Grade(map,x,y,x,y+1));
            struct Observation *o=&previous[chunk][(y-7)*20+x-7];
            if(gen==37)
            {
                unsigned routes=(map[(y-1)*35+x]&0xc00?0:1)
                    |(map[y*35+x+1]&0xc00?0:4)
                    |(map[y*35+x-1]&0xc00?0:64);
                *o=(struct Observation){c,tile,sem,depth,wet,ford,routes};
            }
            else {
                assert(c.waterform==o->c.waterform);
                assert(wet==o->wet);
                if(c.waterform)
                {
                    assert(c.elevation==o->c.elevation && c.landform==o->c.landform);
                    assert(depth==o->depth&&ford==o->ford);
                    assert(AtlasHydraulic_LandformRole(&c)==AtlasHydraulic_LandformRole(&o->c));
                    oldWater++;
                }
                else if(c.landform==ATLAS_HYDRAULIC_WALL || c.landform==ATLAS_HYDRAULIC_SHOULDER)
                {
                    assert(!wet&&!ford&&!depth&&!dive&&((sem&12)==8));
                    if(c.landform==ATLAS_HYDRAULIC_WALL)
                    {
                        assert((tile&0x3c00)==0x3400);
                        assert(AtlasTiles_IsCliff(tile&1023)||(tile&1023)==ATLAS_SOLID_ROCK_BOULDER);
                        assert(AtlasHydraulicBank_IsWall(floor,sem));
                        walls++;
                    }
                    else {
                        assert(!(tile&0xc00));
                        shoulders++;
                    }
                }
                bool8 newCap=!c.waterform && c.landform!=ATLAS_HYDRAULIC_WALL
                    && !(o->tile&0xc00) && tile==(0x3400|ATLAS_SOLID_ROCK_BOULDER);
                if(newCap)
                {
                    CheckCap(px,py,o->tile,o->sem,o->routes);
                    caveCaps++;
                }
                if(!c.waterform && c.landform!=ATLAS_HYDRAULIC_WALL && c.landform!=ATLAS_HYDRAULIC_SHOULDER
                    && !newCap)
                    assert(!((o->tile^tile)&0xc00));
                if((o->tile&1023)==ATLAS_CAVE_MOUTH || (tile&1023)==ATLAS_CAVE_MOUTH)
                    assert(tile==o->tile);
                if(!c.waterform && AtlasCaveArt_Shoulder(o->tile,o->sem)
                    && tile==AtlasCaveArt_RockShoulder(o->tile)) caveShoulders++;
            }
        }
    }
    assert(!memcmp(backup,map,sizeof(map)));
}
static void Warm(s32 x,s32 y)
{
    /* Warm, real stream movement without forcing the player's collision state. */
    enum { STEPS=40 };
    struct {s32 x,y;u16 tile,sem;} reads[(STEPS+1)*25];
    unsigned n=0;
    s32 start=x-STEPS,cx=AtlasTerrain_FloorDiv(start,20),cy=AtlasTerrain_FloorDiv(y,20);
    AtlasWater_Reset();AtlasStream_Reset();
    assert(AtlasStream_Load(map,cx,cy));
    for(unsigned f=0;f<80;f++)AtlasStream_Tick(cx,cy,start-cx*20,y-cy*20);
    for(s32 wx=start;wx<=x;wx++)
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
            s32 lx=wx+dx-cx*20+7,ly=y+dy-cy*20+7;
            assert(AtlasStream_ReadLocalSemantics(map,lx,ly,&reads[n].tile,&reads[n].sem));
            reads[n].x=wx+dx;reads[n].y=y+dy;
            if((reads[n].sem&0xff)==0x68 && (reads[n].tile&0x3c00)==0x3400)warmFrames++;
            n++;
        }
    }
    assert(gAtlasCacheMisses==1&&gAtlasCacheHits==2&&!gAtlasStreamWaits);
    for(unsigned i=0;i<n;i++)
    {
        u16 floor;
        assert(reads[i].tile==AtlasTerrain_Tile(reads[i].x,reads[i].y));
        assert(reads[i].sem==AtlasTiles_Describe(reads[i].x,reads[i].y,&floor));
    }
}
static void Geographic(unsigned type)
{
    AtlasGeo_Begin(type);
    unsigned steps=0;
    while(!AtlasGeo_Step())assert(++steps<10000000);
    assert(gAtlasGeoStatus==1);
    s32 x=gAtlasGeoResult.x,y=gAtlasGeoResult.y;
    for(int dy=-1;dy<=1;dy++)for(int dx=-1;dx<=1;dx++)
        assert(!(AtlasTerrain_Tile(x+dx,y+dy)&0xc00));
    unsigned solid=0,walk=0,water=0;
    /* Prove the survey landing is not boxed in by the newly-solid frame.
     * At least one neighboring generated shoulder is reachable without
     * entering water or walking through a blocked rock. */
    enum { N=21, MID=10 };
    u8 dry[N*N]={0},shoulder[N*N]={0},seen[N*N]={0};
    u16 queue[N*N];
    for(int dy=-10;dy<=10;dy++)for(int dx=-10;dx<=10;dx++)
    {
        struct AtlasCell c;AtlasTerrain_Sample(x+dx,y+dy,&c);
        solid+=c.landform==ATLAS_HYDRAULIC_WALL;
        walk+=c.landform==ATLAS_HYDRAULIC_SHOULDER;
        water+=AtlasHydraulic_LandformRole(&c)!=0;
        unsigned index=(dy+MID)*N+dx+MID;
        dry[index]=!c.waterform&&!(AtlasTerrain_Tile(x+dx,y+dy)&0xc00);
        shoulder[index]=c.landform==ATLAS_HYDRAULIC_SHOULDER;
    }
    printf("GEO type%u (%d,%d) %u steps, %u walls %u shoulders %u hydraulic water cells\n",type,x,y,steps,solid,walk,water);
    assert(solid&&walk&&water);
    unsigned head=0,tail=0,reached=0;
    queue[tail++]=MID*N+MID;seen[MID*N+MID]=1;
    assert(dry[MID*N+MID]);
    while(head<tail)
    {
        unsigned cur=queue[head++];int row=cur/N,col=cur%N;
        reached+=shoulder[cur];
        static const s8 delta[4][2]={{1,0},{-1,0},{0,1},{0,-1}};
        for(unsigned j=0;j<4;j++)
        {
            int yy=row+delta[j][0],xx=col+delta[j][1];
            if(yy<0||yy>=N||xx<0||xx>=N)continue;
            unsigned next=yy*N+xx;
            if(dry[next]&&!seen[next]){seen[next]=1;queue[tail++]=next;}
        }
    }
    printf("  dry path reaches %u frame shoulders in %u reachable local dry cells\n",reached,tail);
    assert(reached);
    Warm(x,y);
}
int main(void)
{
    setbuf(stdout,NULL);
    for(unsigned i=0;i<sizeof(sites)/sizeof(*sites);i++){
        Begin(sites[i].seed,37);
        hash=2166136261u;Feed(gAtlasPlanStats.checksum);Feed(gAtlasPlanStats.habitatChecksum);
        unsigned chunk=0;
        for(int k=0;k<3;k++)for(int dy=-1;dy<=1;dy++)for(int dx=-1;dx<=1;dx++)
            SampleChunk(37,chunk++,sites[i].site[k][0]+dx*20,sites[i].site[k][1]+dy*20);
        s32 ax=sites[i].site[2][0],ay=sites[i].site[2][1]-2;
        assert((AtlasTerrain_Tile(ax,ay)&1023)==ATLAS_CAVE_MOUTH);
        AtlasCave_Fill(interior,sites[i].seed,ax,ay);
        for(unsigned j=0;j<1190;j++)Feed(interior[j]);
        assert(hash==sites[i].hash);
        u32 checksum=gAtlasPlanStats.checksum,habitat=gAtlasPlanStats.habitatChecksum;
        static const s8 offsets[5][2]={{-1,0},{1,0},{-1,-1},{0,-1},{1,-1}};
        u16 oldFrame[5],oldSem[5];
        unsigned oldCapRoutes=(AtlasTerrain_Tile(ax,ay-2)&0xc00?0:1)
            |(AtlasTerrain_Tile(ax+1,ay-1)&0xc00?0:4)|(AtlasTerrain_Tile(ax-1,ay-1)&0xc00?0:64);
        for(unsigned j=0;j<5;j++)
        {
            s32 x=ax+offsets[j][0],y=ay+offsets[j][1];u16 floor;
            oldFrame[j]=AtlasTerrain_Tile(x,y);
            oldSem[j]=AtlasTiles_Describe(x,y,&floor);
        }
        Begin(sites[i].seed,38);
        assert(gAtlasPlanStats.checksum==checksum&&gAtlasPlanStats.habitatChecksum==habitat);
        chunk=0;
        for(int k=0;k<3;k++)for(int dy=-1;dy<=1;dy++)for(int dx=-1;dx<=1;dx++)
            SampleChunk(38,chunk++,sites[i].site[k][0]+dx*20,sites[i].site[k][1]+dy*20);
        assert((AtlasTerrain_Tile(ax,ay)&1023)==ATLAS_CAVE_MOUTH);
        for(unsigned j=0;j<5;j++)
        {
            u16 current=AtlasTerrain_Tile(ax+offsets[j][0],ay+offsets[j][1]);
            if(AtlasCaveArt_Shoulder(oldFrame[j],oldSem[j]))
                assert(current==AtlasCaveArt_RockShoulder(oldFrame[j]));
            else if(j==3 && current==(0x3400|ATLAS_SOLID_ROCK_BOULDER))
                CheckCap(ax,ay-1,oldFrame[j],oldSem[j],oldCapRoutes);
            else assert(current==oldFrame[j]);
        }
        AtlasCave_Fill(backup,sites[i].seed,ax,ay);
        assert(!memcmp(backup,interior,sizeof(interior)));
        s32 cx=AtlasTerrain_FloorDiv(ax,20),cy=AtlasTerrain_FloorDiv(ay,20);
        AtlasStream_Reset();assert(AtlasStream_Load(map,cx,cy));
        u16 base;
        assert(AtlasStream_CaveArt(map,ax-cx*20+7,ay-cy*20+7,&base));
        assert(base>=ATLAS_ROCK_CLIFF_FIRST&&base<ATLAS_ROCK_CLIFF_FIRST+47);
        bool8 cap=AtlasTerrain_Tile(ax,ay-1)==(0x3400|ATLAS_SOLID_ROCK_BOULDER);
        assert(AtlasStream_CaveCapArt(map,ax-cx*20+7,ay-cy*20+6)==cap);
        for(int dy=1;dy<=3;dy++)for(int dx=-1;dx<=1;dx++)
            assert(!(AtlasTerrain_Tile(ax+dx,ay+dy)&0xc00));
        printf("PASS seed %u frozen gen37 %08x and gen38 physical comparison, exact cave anchor/interior, rock base %u\n",sites[i].seed,sites[i].hash,base);
        Geographic(ATLAS_GEO_WATERFALL);Geographic(ATLAS_GEO_RAPIDS);
        AtlasGeo_Begin(ATLAS_GEO_CAVE);
        unsigned steps=0;while(!AtlasGeo_Step())assert(++steps<10000000);
        assert(gAtlasGeoStatus==1);
        assert(gAtlasGeoResult.x==ax && gAtlasGeoResult.y==ay+2);
    }
    assert(walls&&shoulders&&caveShoulders&&caveCaps&&oldWater);
    assert(warmSteps==400&&warmFrames);
    printf("PASS %u warm stream steps over 20 chunk seams, %u live solid rock semantic observations, zero frontier waits\n",warmSteps,warmFrames);
    printf("PASS %u dry solid rock walls, %u traversable rock shoulders, %u converted blocked cave shoulders, %u safe rock caps, %u unchanged water cells, across 54000 exact streamed/direct/row/wrapped observations\n",walls,shoulders,caveShoulders,caveCaps,oldWater);
}
