/* Local terrain receipts frozen from immutable master 5f37bb8e (generation 38). */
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
    {0,0x33c844feu,{{2500279,3404742},{37553153,5532717},{25046811,3617529}}},
    {1571784640u,0x46dad93fu,{{25052298,-2127993},{39655636,4255932},{2922085,3617528}}},
    {2928217779u,0x293901a6u,{{33412339,-4255968},{15042141,3404742},{1669737,3191942}}},
    {1704718496u,0x6fc4e87au,{{28399088,-1702398},{28379694,-5107158},{21289780,3191936}}},
    {3833228140u,0x030eff2bu,{{30072900,-851208},{8767830,3404742},{22959595,3191936}}},
};
enum { CHUNKS=27, TILES=400 };
struct Observation {struct AtlasCell c;u16 tile,sem,depth;bool8 wet,ford;u8 routes;};
static struct Observation previous[CHUNKS][TILES];
static u16 beforeCaps[CHUNKS][TILES];
static u16 map[1190],backup[1190],interior[1190];
static u32 hash;
static unsigned walls, shoulders, caveShoulders, restoredCaps, connectedSides, coverDeltas, flowReads[5], oldWater, warmSteps, warmFrames;
static void Feed(u32 value)
{
    for(unsigned i=0;i<4;i++){hash^=value&255;hash*=16777619u;value>>=8;}
}
static void Begin(u32 seed,unsigned gen)
{
    assert(AtlasWorld_SetGeneration(gen));assert(AtlasPlan_Begin(seed));while(!AtlasPlan_Step(256)){}
    AtlasStream_Reset();
}
static bool8 IsRockFace(u16 tile)
{
    unsigned id=tile&1023;
    return (tile&0x3c00)==0x3400
        && id>=ATLAS_ROCK_CLIFF_FIRST&&id<ATLAS_ROCK_CLIFF_FIRST+47;
}
static void CheckCaveRim(s32 x,s32 y)
{
    /* Independent native cardinal traversal across a 5x2 rim. A genuine
     * converted cliff must reach a mouth without passing an open cell,
     * a decorative boulder, or another material. */
    bool8 seen[10]={0};unsigned queue[10],head=0,tail=0;
    queue[tail++]=2;seen[2]=TRUE;
    while(head<tail)
    {
        unsigned p=queue[head++];int xx=p%5,yy=p/5;
        u16 t=AtlasTerrain_Tile(x+xx-2,y+yy);
        if((t&1023)==ATLAS_CAVE_MOUTH)return;
        static const s8 d[4][2]={{1,0},{-1,0},{0,1},{0,-1}};
        for(unsigned i=0;i<4;i++)
        {
            int nx=xx+d[i][0],ny=yy+d[i][1];
            if(nx<0||nx>=5||ny<0||ny>=2)continue;
            unsigned n=ny*5+nx;
            if(seen[n])continue;
            t=AtlasTerrain_Tile(x+nx-2,y+ny);
            if(!IsRockFace(t)&&(t&1023)!=ATLAS_CAVE_MOUTH)continue;
            seen[n]=TRUE;queue[tail++]=n;
        }
    }
    assert(!"new cave rim occupies a disconnected native cliff");
}
static bool8 Cover(u16 tile)
{
    return AtlasVegetation_IsTree(tile)||AtlasVegetation_IsBoulder(tile)||AtlasVegetation_IsMarsh(tile);
}
static void CheckCoverChange(s32 x,s32 y,u16 old,u16 current)
{
    assert(Cover(old)||Cover(current));
    bool8 nearby=FALSE;
    for(int dy=-4;dy<=4&&!nearby;dy++)for(int dx=-4;dx<=4&&!nearby;dx++)
    {
        struct AtlasCell c;AtlasTerrain_Sample(x+dx,y+dy,&c);
        nearby=c.landform==ATLAS_HYDRAULIC_WALL||c.landform==ATLAS_HYDRAULIC_SHOULDER;
    }
    assert(nearby);
    /* A widened escarpment may legitimately invalidate an entire original
     * tree footprint. Never allow partial native crowns or random blockers. */
    if(AtlasVegetation_IsTree(old)||AtlasVegetation_IsTree(current))
    {
        u16 t=AtlasVegetation_IsTree(current)?current:old;
        unsigned part=AtlasVegetation_Part(t);
        x-=part%3;y-=part/3;
        unsigned count=0;
        for(unsigned i=0;i<9;i++)
        {
            u16 now=AtlasTerrain_Tile(x+(s32)(i%3),y+(s32)(i/3));
            if(AtlasVegetation_IsTree(now))
            {
                assert((now&1023)==AtlasVegetation_First(t)+i);
                count++;
            }
        }
        assert(!count||count==9);
    }
    coverDeltas++;
}
static void CheckFlow(unsigned gen,u16 tile,u16 sem,int x,int y)
{
    unsigned role=AtlasHydraulic_Role(sem);
    if(!role)return;
    u16 words[8];
    assert(AtlasCascade_Read(map,x,y,tile&1023,words));
    const u16 *base=(tile&1023)<512?gAtlasPrimaryMetatiles+(tile&1023)*8:gAtlasNatureMetatiles+((tile&1023)-512)*8;
    for(unsigned q=0;q<4;q++)
    {
        unsigned expected=gen>=39&&role!=ATLAS_HYDRAULIC_RAPID
            ? 0x4000u|((q&1)?0x400:0)|(496+(role-1)*2+q/2)
            : 0x1000u|(gAtlasFlowFirst+(role-1)*4+q);
        assert(words[q]==expected&&words[q+4]==base[q+4]);
    }
    if(gen>=39)flowReads[role]++;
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
            CheckFlow(gen,tile,sem,x,y);
            Feed(tile);Feed(sem);Feed(floor);Feed(AtlasRules_Attributes(tile));Feed(AtlasRules_Placement(tile));
            bool8 wet=AtlasStream_Swimmable(map,x,y),ford=AtlasStream_Ford(map,x,y,NULL);
            u16 depth=AtlasStream_Depth(map,x,y);bool8 dive=AtlasStream_Diveable(map,x,y);
            assert(dive==(depth>=ATLAS_DIVE_MIN_METERS));
            Feed(wet);Feed(ford);Feed(depth);Feed(dive);
            Feed((u8)AtlasStream_Grade(map,x,y,x+1,y));Feed((u8)AtlasStream_Grade(map,x,y,x,y+1));
            struct Observation *o=&previous[chunk][(y-7)*20+x-7];
            if(gen==37)beforeCaps[chunk][(y-7)*20+x-7]=tile;
            else if(gen==38)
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
                    assert(!wet&&!ford&&!depth&&!dive);
                    if(c.landform==ATLAS_HYDRAULIC_WALL)
                    {
                        assert((tile&0x3c00)==0x3400 && (sem&12)==8);
                        assert((tile&1023)>=ATLAS_ROCK_CLIFF_FIRST && (tile&1023)<ATLAS_ROCK_CLIFF_FIRST+47);
                        assert(AtlasHydraulicBank_IsWall(floor,sem));
                        walls++;
                    }
                    else {
                        assert(!(tile&0xc00));
                        shoulders++;
                    }
                }
                bool8 oldCap=!c.waterform && o->c.landform!=ATLAS_HYDRAULIC_WALL
                    && o->tile==(0x3400|ATLAS_SOLID_ROCK_BOULDER)
                    && AtlasTerrain_Tile(px,py+1)==(0x3400|ATLAS_CAVE_MOUTH);
                if(oldCap)
                {
                    assert(tile==beforeCaps[chunk][(y-7)*20+x-7]);
                    assert(!(tile&0xc00));
                    restoredCaps++;
                }
                if(!c.waterform && c.landform!=ATLAS_HYDRAULIC_WALL && c.landform!=ATLAS_HYDRAULIC_SHOULDER
                    && o->c.landform!=ATLAS_HYDRAULIC_WALL && o->c.landform!=ATLAS_HYDRAULIC_SHOULDER
                    && !oldCap)
                    {
                        if((o->tile^tile)&0xc00)CheckCoverChange(px,py,o->tile,tile);
                    }
                if((o->tile&1023)==ATLAS_CAVE_MOUTH || (tile&1023)==ATLAS_CAVE_MOUTH)
                    assert(tile==o->tile);
                u16 old37=beforeCaps[chunk][(y-7)*20+x-7];
                if(!c.waterform && c.landform!=ATLAS_HYDRAULIC_WALL && IsRockFace(tile)
                    && AtlasCaveArt_Shoulder(old37,o->sem) && tile==AtlasCaveArt_RockShoulder(old37))
                {
                    CheckCaveRim(px,py);
                    if(tile!=o->tile)caveShoulders++;
                }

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
            if((reads[n].sem&0xff)==0xe8 && (reads[n].tile&0x3c00)==0x3400)warmFrames++;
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
static void CheckConnectedBanks(s32 x,s32 y,unsigned type)
{
    /* Discover an actual complete face row, then measure from water's edge
     * independently on both banks. No nominal width or owner internals. */
    unsigned target=type==ATLAS_GEO_WATERFALL?ATLAS_HYDRAULIC_FACE:ATLAS_HYDRAULIC_RAPID;
    s32 wetX=0,wetY=0;
    bool8 found=FALSE;
    for(int dy=-8;dy<=8&&!found;dy++)for(int dx=-15;dx<=15&&!found;dx++)
    {
        struct AtlasCell c;AtlasTerrain_Sample(x+dx,y+dy,&c);
        if(AtlasHydraulic_LandformRole(&c)!=target)continue;
        struct AtlasCell a,b;AtlasTerrain_Sample(x+dx,y+dy-1,&a);AtlasTerrain_Sample(x+dx,y+dy+1,&b);
        if(AtlasHydraulic_LandformRole(&a)==target&&AtlasHydraulic_LandformRole(&b)==target)
        {wetX=x+dx;wetY=y+dy;found=TRUE;}
    }
    assert(found);
    unsigned minimum=type==ATLAS_GEO_WATERFALL?8:2;
    for(int row=type==ATLAS_GEO_WATERFALL?-2:-1;row<=1;row++)
    for(int dir=-1;dir<=1;dir+=2)
    {
        s32 edge=wetX;
        s32 rowY=wetY+row;
        assert(rowY>=wetY-2);
        struct AtlasCell c;
        for(unsigned n=0;n<=800;n++)
        {
            AtlasTerrain_Sample(edge,rowY,&c);
            if(!c.waterform)break;
            assert(n<800);edge+=dir;
        }
        unsigned walls=0;
        for(unsigned n=0;n<80;n++)
        {
            s32 wx=edge+(s32)n*dir;
            AtlasTerrain_Sample(wx,rowY,&c);
            if(c.waterform||c.landform!=ATLAS_HYDRAULIC_WALL)break;
            u16 tile=AtlasTerrain_Tile(wx,rowY);
            assert((tile&0x3c00)==0x3400);
            assert((tile&1023)>=ATLAS_ROCK_CLIFF_FIRST&&(tile&1023)<ATLAS_ROCK_CLIFF_FIRST+47);
            walls++;
        }
        printf("  %s side %d at (%d,%d): %u directly adjacent solid cliff cells\n",type==ATLAS_GEO_WATERFALL?"fall":"rapid",dir,edge,rowY,walls);
        assert(walls>=minimum);
        connectedSides++;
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
    CheckConnectedBanks(x,y,type);
    Warm(x,y);
}
static void CaveWitness(u32 seed,s32 x,s32 y)
{
    enum { W=9,H=7 };
    u16 old[W*H],prior[W*H],oldCave[1190];
    Begin(seed,37);
    assert((AtlasTerrain_Tile(x,y)&1023)==ATLAS_CAVE_MOUTH);
    for(int j=0;j<H;j++)AtlasTiles_FillRow(old+j*W,x-4,y+j-3,W);
    AtlasCave_Fill(oldCave,seed,x,y);
    Begin(seed,38);
    for(int j=0;j<H;j++)AtlasTiles_FillRow(prior+j*W,x-4,y+j-3,W);
    Begin(seed,39);
    s32 cx=AtlasTerrain_FloorDiv(x,20),cy=AtlasTerrain_FloorDiv(y,20);
    AtlasStream_Reset();assert(AtlasStream_Load(map,cx,cy));
    unsigned changed=0,expanded=0;
    for(int j=0;j<H;j++)
    {
        u16 row[W];AtlasTiles_FillRow(row,x-4,y+j-3,W);
        for(int i=0;i<W;i++)
        {
            s32 wx=x+i-4,wy=y+j-3;
            u16 sem,tile;
            unsigned k=j*W+i;
            assert(AtlasStream_ReadLocalSemantics(map,wx-cx*20+7,wy-cy*20+7,&tile,&sem));
            assert(tile==row[i]&&tile==AtlasTerrain_Tile(wx,wy)
                &&tile==AtlasTerrain_Tile(wx+ATLAS_WORLD_WIDTH,wy));
            assert((tile&~1023)==(old[k]&~1023));
            if(tile!=old[k])
            {
                assert(IsRockFace(tile)&&tile==AtlasCaveArt_RockShoulder(old[k]));
                CheckCaveRim(wx,wy);changed++;
                if(tile!=prior[k])expanded++;
            }
        }
    }
    assert(changed>=4&&expanded);
    caveShoulders+=expanded;
    AtlasCave_Fill(backup,seed,x,y);
    assert(!memcmp(backup,oldCave,sizeof(backup)));
    printf("PASS cave rim seed=%u at (%d,%d): %u connected rock faces, %u new over gen38\n",seed,x,y,changed,expanded);
}
int main(void)
{
    setbuf(stdout,NULL);
    for(unsigned i=0;i<sizeof(sites)/sizeof(*sites);i++){
        Begin(sites[i].seed,37);
        hash=2166136261u;
        unsigned chunk=0;
        for(int k=0;k<3;k++)for(int dy=-1;dy<=1;dy++)for(int dx=-1;dx<=1;dx++)
            SampleChunk(37,chunk++,sites[i].site[k][0]+dx*20,sites[i].site[k][1]+dy*20);
        Begin(sites[i].seed,38);
        hash=2166136261u;Feed(gAtlasPlanStats.checksum);Feed(gAtlasPlanStats.habitatChecksum);
        chunk=0;
        for(int k=0;k<3;k++)for(int dy=-1;dy<=1;dy++)for(int dx=-1;dx<=1;dx++)
            SampleChunk(38,chunk++,sites[i].site[k][0]+dx*20,sites[i].site[k][1]+dy*20);
        s32 ax=sites[i].site[2][0],ay=sites[i].site[2][1]-2;
        assert((AtlasTerrain_Tile(ax,ay)&1023)==ATLAS_CAVE_MOUTH);
        AtlasCave_Fill(interior,sites[i].seed,ax,ay);
        for(unsigned j=0;j<1190;j++)Feed(interior[j]);
        assert(hash==sites[i].hash);
        u32 checksum=gAtlasPlanStats.checksum,habitat=gAtlasPlanStats.habitatChecksum;
        Begin(sites[i].seed,39);
        assert(gAtlasPlanStats.checksum==checksum&&gAtlasPlanStats.habitatChecksum==habitat);
        chunk=0;
        for(int k=0;k<3;k++)for(int dy=-1;dy<=1;dy++)for(int dx=-1;dx<=1;dx++)
            SampleChunk(39,chunk++,sites[i].site[k][0]+dx*20,sites[i].site[k][1]+dy*20);
        assert((AtlasTerrain_Tile(ax,ay)&1023)==ATLAS_CAVE_MOUTH);
        AtlasCave_Fill(backup,sites[i].seed,ax,ay);
        assert(!memcmp(backup,interior,sizeof(interior)));
        s32 cx=AtlasTerrain_FloorDiv(ax,20),cy=AtlasTerrain_FloorDiv(ay,20);
        AtlasStream_Reset();assert(AtlasStream_Load(map,cx,cy));
        u16 base;
        assert(AtlasStream_CaveArt(map,ax-cx*20+7,ay-cy*20+7,&base));
        assert(base>=ATLAS_ROCK_CLIFF_FIRST&&base<ATLAS_ROCK_CLIFF_FIRST+47);
        assert(!AtlasStream_CaveCapArt(map,ax-cx*20+7,ay-cy*20+6));
        for(int dy=1;dy<=3;dy++)for(int dx=-1;dx<=1;dx++)
            assert(!(AtlasTerrain_Tile(ax+dx,ay+dy)&0xc00));
        printf("PASS seed %u frozen gen38 %08x and gen39 physical comparison, exact cave anchor/interior, rock base %u\n",sites[i].seed,sites[i].hash,base);
        Geographic(ATLAS_GEO_WATERFALL);Geographic(ATLAS_GEO_RAPIDS);
        AtlasGeo_Begin(ATLAS_GEO_CAVE);
        unsigned steps=0;while(!AtlasGeo_Step())assert(++steps<10000000);
        assert(gAtlasGeoStatus==1);
        assert(gAtlasGeoResult.x==ax && gAtlasGeoResult.y==ay+2);
    }
    CaveWitness(2928217779u,38405163,4043116);
    CaveWitness(1704718496u,4591880,4468747);
    CaveWitness(1704718496u,21289813,4894333);
    assert(walls&&shoulders&&restoredCaps&&oldWater&&caveShoulders);
    assert(warmSteps==400&&warmFrames&&connectedSides==70);
    assert(flowReads[1]&&flowReads[2]&&flowReads[3]&&flowReads[4]);
    printf("PASS exact native ready hydraulic plane reads lip=%u face=%u foam=%u rapid=%u; historical gen37/38 bank masks unchanged; cover collision changes=%u\n",flowReads[1],flowReads[2],flowReads[3],flowReads[4],coverDeltas);
    printf("PASS %u warm stream steps over 20 chunk seams, %u live solid rock semantic observations, zero frontier waits\n",warmSteps,warmFrames);
    printf("PASS %u dry solid rock cliffs, %u traversable shoulders, %u newly connected cave shoulders, %u restored historical cap floors, %u unchanged water cells across 54000 exact streamed/direct/row/wrapped observations\n",walls,shoulders,caveShoulders,restoredCaps,oldWater);
}
