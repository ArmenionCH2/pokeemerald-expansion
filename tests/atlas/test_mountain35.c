#include "global.h"
#include "atlas_world.h"
#include "atlas_plan.h"
#include "atlas_tiles.h"
#include "atlas_geo.h"
#include "atlas_tile_rules.h"
#include "atlas_climb.h"
#include "atlas_swim.h"
#include "atlas_volcano.h"
#include "atlas_mesa.h"
#include "atlas_karst.h"
#include <assert.h>
#include <stdio.h>
#include <stdlib.h>

#define SIDE 256
#define COUNT (SIDE*SIDE)
static u16 legacy[COUNT],modern[COUNT],rendered[COUNT];
static u8 seen[COUNT];
static u32 queue[COUNT];
static u16 map[35*34],baselineMap[35*34];
static struct AtlasPlanNode oldPlan[ATLAS_PLAN_COUNT];
static struct AtlasCell oldCells[20*20];
static u16 oldSem[20*20],oldDepth[20*20];
static u8 oldSwim[20*20];
static unsigned habitatCount[4],protectedCount,changedCells,cliffs,grades,drySteps,passSteps,protectedFeatures;

static void Begin(u32 seed,unsigned gen)
{
    assert(AtlasWorld_SetGeneration(gen));
    assert(AtlasPlan_Begin(seed));
    while(!AtlasPlan_Step(256)){}
    AtlasStream_Reset();
}

static unsigned Tier(u16 sem){return (sem>>4)&7;}
static u16 Profile(s32 x,s32 y,const struct AtlasCell *c)
{
    u8 surface=0xff,relief=AtlasMountain_Profile(x,y,c,&surface);
    assert(AtlasMountain_Relief(x,y,c)==relief);
    return (surface<<8)|relief;
}
static bool8 Eligible(s32 x,s32 y,const struct AtlasCell *c)
{
    struct AtlasVolcano volcano;
    struct AtlasMesa mesa;
    return !c->waterform && c->valley==255 && c->elevation>165
        && (c->landform==ATLAS_MOUNTAIN || c->landform==ATLAS_HILL)
        && !AtlasVolcano_Sample(x,y,&volcano) && !AtlasMesa_Sample(x,y,&mesa);
}

struct ShapeStats
{
    unsigned tier[4],changedEdges,turns,passes,blocked,largestTopSpan,walkGraph;
};

static struct ShapeStats ScanShape(const u16 cells[COUNT])
{
    struct ShapeStats stats={0};
    memset(rendered,0,sizeof(rendered));
    for(unsigned y=1;y<SIDE-1;y++)for(unsigned x=1;x<SIDE-1;x++)
    {
        unsigned id=y*SIDE+x,tier=Tier(cells[id]);
        assert(tier<=3);stats.tier[tier]++;
        stats.passes+=!!(cells[id]&128);
        bool8 horizontal=tier!=Tier(cells[id-1]) || tier!=Tier(cells[id+1]);
        bool8 vertical=tier!=Tier(cells[id-SIDE]) || tier!=Tier(cells[id+SIDE]);
        stats.changedEdges+=horizontal+vertical;
        stats.turns+=horizontal&&vertical;
        u16 nine[9];
        for(unsigned i=0;i<9;i++)
            nine[i]=cells[((s32)y+(s32)(i/3)-1)*SIDE+(s32)x+(s32)(i%3)-1]|8;
        u16 tile=AtlasTiles_Render(0x3000|ATLAS_ROCK_FLOOR_FIRST,nine);
        rendered[id]=tile;
        if(tile&0xC00)stats.blocked++;
        if(AtlasTiles_IsCliff(tile&1023))
        {
            assert(tile&0xC00);
            assert(tier && !(cells[id]&128));
        }
        if(cells[id]&128)assert(!(tile&0xC00));
    }
    // A long crest can span many different tiles. No isolated owner-cell
    // mounds: find actual connected ridge components and safe walking
    // components in the rendered cardinal graph.
    memset(seen,0,sizeof(seen));
    for(unsigned id=SIDE+1;id<COUNT-SIDE;id++)
    {
        if(!rendered[id] || seen[id] || Tier(cells[id])!=3)continue;
        unsigned head=0,tail=1,minX=id%SIDE,maxX=minX,minY=id/SIDE,maxY=minY;
        seen[id]=1;queue[0]=id;
        while(head<tail)
        {
            unsigned at=queue[head++],x=at%SIDE,y=at/SIDE;
            if(x<minX)minX=x;
            if(x>maxX)maxX=x;
            if(y<minY)minY=y;
            if(y>maxY)maxY=y;
            unsigned next[]={at-1,at+1,at-SIDE,at+SIDE};
            for(unsigned j=0;j<4;j++)
                if(rendered[next[j]] && !seen[next[j]] && Tier(cells[next[j]])==3)
                {seen[next[j]]=1;queue[tail++]=next[j];}
        }
        unsigned span=maxX-minX+maxY-minY;
        if(span>stats.largestTopSpan)stats.largestTopSpan=span;
    }
    memset(seen,0,sizeof(seen));
    for(unsigned id=SIDE+1;id<COUNT-SIDE;id++)
    {
        if(!rendered[id] || (rendered[id]&0xC00) || seen[id])continue;
        unsigned head=0,tail=1,minTier=3,maxTier=0;
        queue[0]=id;seen[id]=1;
        while(head<tail)
        {
            unsigned at=queue[head++],tier=Tier(cells[at]);
            if(tier<minTier)minTier=tier;
            if(tier>maxTier)maxTier=tier;
            unsigned next[]={at-1,at+1,at-SIDE,at+SIDE};
            for(unsigned j=0;j<4;j++)
                if(rendered[next[j]] && !(rendered[next[j]]&0xC00) && !seen[next[j]])
                {seen[next[j]]=1;queue[tail++]=next[j];}
        }
        if(minTier==0 && maxTier==3)stats.walkGraph++;
    }
    return stats;
}

static void SyntheticShape(void)
{
    static const struct {u32 seed;s32 x,y;} sites[]={
        {0,32978489,3617412},{2928217779u,16697876,1489429},{1704718496u,23377083,3191957}
    };
    unsigned totalOldTurns=0,totalNewTurns=0,totalChanged=0,connected=0;
    for(unsigned site=0;site<sizeof(sites)/sizeof(*sites);site++)
    {
        struct AtlasCell c={.elevation=220,.valley=255,.landform=ATLAS_MOUNTAIN,.biome=ATLAS_GRASSLAND};
        Begin(sites[site].seed,34);
        for(unsigned y=0;y<SIDE;y++)for(unsigned x=0;x<SIDE;x++)
            legacy[y*SIDE+x]=Profile(sites[site].x+(s32)x-SIDE/2,sites[site].y+(s32)y-SIDE/2,&c);
        struct ShapeStats old=ScanShape(legacy);
        Begin(sites[site].seed,35);
        unsigned changed=0,maxSurfaceStep=0,eligible=0;
        for(unsigned y=0;y<SIDE;y++)for(unsigned x=0;x<SIDE;x++)
        {
            unsigned id=y*SIDE+x;
            s32 wx=sites[site].x+(s32)x-SIDE/2,wy=sites[site].y+(s32)y-SIDE/2;
            u16 current=Profile(wx,wy,&c);
            modern[id]=current;
            if(Eligible(wx,wy,&c))
            {
                unsigned base=165+(c.elevation-165)/4,rise=(current>>8)-base;
                assert((current>>8)>=base && rise<=63);
                unsigned tier=rise>=33?3:rise>=22?2:rise>=12?1:0;
                assert(Tier(current)==tier);
                eligible++;
            }
            assert(Tier(current)<=3);
            changed+=Tier(current)!=Tier(legacy[id]);
            unsigned neighbors[2]={id?id-1:0,id>=SIDE?id-SIDE:0};
            for(unsigned d=0;d<2;d++)
            {
                if((d==0&&!x)||(d==1&&!y))continue;
                u16 previous=modern[neighbors[d]];
                if(abs((int)Tier(current)-(int)Tier(previous))>1)
                    fprintf(stderr,"tier discontinuity seed=%u x=%d y=%d previous-dir=%u profile=%04x prior=%04x\n",sites[site].seed,wx,wy,d,current,previous);
                assert(abs((int)Tier(current)-(int)Tier(previous))<=1);
                if(current>>8 && previous>>8)
                {
                    unsigned delta=abs((current>>8)-(previous>>8));
                    if(delta>maxSurfaceStep)maxSurfaceStep=delta;
                }
            }
        }
        struct ShapeStats now=ScanShape(modern);
        assert(eligible && changed>COUNT/100);
        assert(now.tier[0]&&now.tier[1]&&now.tier[2]&&now.tier[3]);
        assert(now.largestTopSpan>=32 && maxSurfaceStep<=12);
        totalOldTurns+=old.turns;totalNewTurns+=now.turns;totalChanged+=changed;connected+=!!now.walkGraph;
        printf("gen35 seed=%u synthetic profile changed=%u eligible=%u tiers=%u/%u/%u/%u turns=%u->%u blocked=%u->%u ridgeSpan=%u graph=%u maxRiseStep=%u\n",
            sites[site].seed,changed,eligible,now.tier[0],now.tier[1],now.tier[2],now.tier[3],old.turns,now.turns,old.blocked,now.blocked,now.largestTopSpan,now.walkGraph,maxSurfaceStep);
    }
    assert(totalChanged>COUNT/10 && totalNewTurns>totalOldTurns && connected);
    printf("PASS genuinely different winding mountain geometry: %u changed tier samples, %u->%u turn cells, %u connected 0..3 walking graphs\n",
        totalChanged,totalOldTurns,totalNewTurns,connected);
}

static void SeamAndEnvelope(void)
{
    Begin(0,35);
    unsigned tested=0;
    for(unsigned i=0;i<2048;i++)
    {
        s32 x=(i&1)?(s32)i-1024:ATLAS_WORLD_WIDTH-1024+(s32)i,y=(s32)i*71-70000;
        for(unsigned material=0;material<2;material++)
        {
            struct AtlasCell c={.valley=255,.landform=material?ATLAS_HILL:ATLAS_MOUNTAIN,
                                .biome=ATLAS_GRASSLAND};
            unsigned previous=0,previousSurface=0;
            for(unsigned e=156;e<=255;e++)
            {
                c.elevation=e;
                if(!Eligible(x,y,&c))continue;
                u16 a=Profile(x,y,&c),b=Profile(x+ATLAS_WORLD_WIDTH,y,&c);
                assert(a==b && a==Profile(x-ATLAS_WORLD_WIDTH,y,&c));
                unsigned tier=Tier(a),surface=a>>8;
                assert(tier>=previous && tier<=previous+1);
                if(previousSurface)assert(surface>=previousSurface);
                previous=tier;previousSurface=surface;tested++;
            }
        }
    }
    assert(tested);
    printf("PASS %u periodic mountain/foothill amplitude-envelope samples\n",tested);
}

static void GlobalContinuity(void)
{
    u32 random=0x41544c35u;
    unsigned count=0,maxChange=0;
    for(unsigned seed=0;seed<3;seed++)
    {
        Begin(seed*2654435761u,35);
        for(unsigned i=0;i<20000;i++)
        {
            random^=random<<13;random^=random>>17;random^=random<<5;
            s32 x=(s32)(random%ATLAS_WORLD_WIDTH);
            random^=random<<13;random^=random>>17;random^=random<<5;
            s32 y=(s32)(random%(2*ATLAS_WORLD_HALF_HEIGHT-2))-ATLAS_WORLD_HALF_HEIGHT+1;
            struct AtlasCell c={.elevation=(i%3==0)?220:(i%3==1)?190:255,
                .valley=255,.landform=i&1?ATLAS_HILL:ATLAS_MOUNTAIN,.biome=ATLAS_GRASSLAND};
            if(!Eligible(x,y,&c))continue;
            u16 a=Profile(x,y,&c);
            for(unsigned d=0;d<2;d++)
            {
                s32 nx=x+(d==0),ny=y+(d==1);
                if(!Eligible(nx,ny,&c))continue;
                u16 b=Profile(nx,ny,&c);
                unsigned change=abs((a>>8)-(b>>8));
                if(change>maxChange)maxChange=change;
                if(abs((int)Tier(a)-(int)Tier(b))>1)
                    fprintf(stderr,"global tier discontinuity seed=%u position=(%d,%d) dir=%u e=%u profile=%04x,%04x\n",
                        seed*2654435761u,x,y,d,c.elevation,a,b);
                assert(abs((int)Tier(a)-(int)Tier(b))<=1 && change<=12);
                count++;
            }
        }
    }
    assert(count>100000);
    printf("PASS %u distributed adjacent ordinary mountain profile pairs, max local height delta=%u\n",count,maxChange);
}

static void ProtectedProfiles(void)
{
    static const u8 valley[]={0,1,2,3,255};
    unsigned count=0;
    Begin(3833228140u,34);
    // Every nonordinary landform, carved valley level and wet medium. The
    // same physical representative coordinates include an actual volcano
    // and periodic seam, but synthetic cells exercise all explicit gates.
    for(unsigned i=0;i<64;i++)
    for(unsigned lf=ATLAS_PLAIN;lf<=ATLAS_RAPID;lf++)
    for(unsigned v=0;v<sizeof(valley);v++)
    for(unsigned w=ATLAS_DRY;w<=ATLAS_LAKE;w++)
    for(unsigned e=0;e<2;e++)
    {
        s32 x=i==0?12106019:(s32)i*10731-1000;
        s32 y=i==0?-1915194:(s32)i*1379-30000;
        struct AtlasCell c={.elevation=e?220:164,.valley=valley[v],.waterform=w,.landform=lf,.biome=ATLAS_GRASSLAND};
        if(Eligible(x,y,&c))continue;
        assert(AtlasWorld_SetGeneration(34));
        u16 before=Profile(x,y,&c);
        assert(AtlasWorld_SetGeneration(35));
        assert(Profile(x,y,&c)==before);
        count++;
        assert(AtlasWorld_SetGeneration(34));
    }
    printf("PASS %u exact protected nonordinary/valley/wet/lowland profile comparisons to generation34\n",count);
}

static void Snapshot(s32 cx,s32 cy)
{
    AtlasStream_Reset();assert(AtlasStream_Load(baselineMap,cx,cy));
    for(int y=7;y<27;y++)for(int x=7;x<27;x++)
    {
        unsigned id=(y-7)*20+x-7;
        AtlasTerrain_Sample(cx*20+x-7,cy*20+y-7,&oldCells[id]);
        u16 tile;
        assert(AtlasStream_ReadLocalSemantics(baselineMap,x,y,&tile,&oldSem[id]));
        oldDepth[id]=AtlasStream_Depth(baselineMap,x,y);
        oldSwim[id]=AtlasStream_Swimmable(baselineMap,x,y);
    }
}

static void ActualWorld(void)
{
    static const struct {u32 seed;s32 x,y;} sites[]={
        {0,32978489,3617412},{0,32978477,3617332},
        {2928217779u,16697876,1489429},{1704718496u,23377083,3191957},
        {3833228140u,29217219,-4681557},{3833228140u,6731316,260424},
        {3833228140u,52143,-9949457},{3833228140u,12106019,-1915194},
        {3833228140u,0,212940},{3833228140u,ATLAS_WORLD_WIDTH-1,212940}
    };
    for(unsigned k=0;k<sizeof(sites)/sizeof(*sites);k++)
    {
        s32 cx=AtlasTerrain_FloorDiv(sites[k].x,20),cy=AtlasTerrain_FloorDiv(sites[k].y,20);
        Begin(sites[k].seed,34);memcpy(oldPlan,gAtlasPlan,sizeof(oldPlan));
        u32 checksum=gAtlasPlanStats.checksum,habitat=gAtlasPlanStats.habitatChecksum;
        Snapshot(cx,cy);
        Begin(sites[k].seed,35);
        assert(!memcmp(gAtlasPlan,oldPlan,sizeof(oldPlan)) && gAtlasPlanStats.checksum==checksum && gAtlasPlanStats.habitatChecksum==habitat);
        assert(AtlasStream_Load(map,cx,cy));
        for(int y=2;y<32;y++)for(int x=2;x<33;x++)
        {
            s32 wx=cx*20+x-7,wy=cy*20+y-7;
            u16 tile=map[y*35+x],sem,entry;
            assert(AtlasStream_ReadLocalSemantics(map,x,y,&entry,&sem) && entry==tile);
            assert(tile==AtlasTerrain_Tile(wx,wy) && tile==AtlasTerrain_Tile(wx-ATLAS_WORLD_WIDTH,wy));
            if(x<7||x>=27||y<7||y>=27)continue;
            unsigned id=(y-7)*20+x-7;
            struct AtlasCell c;
            AtlasTerrain_Sample(wx,wy,&c);
            assert(!memcmp(&c,&oldCells[id],sizeof(c)));
            habitatCount[c.waterform]++;
            if(!Eligible(wx,wy,&c))
            {
                assert(sem==oldSem[id]);
                protectedCount++;
                protectedFeatures+=c.waterform || c.landform>ATLAS_COAST || c.valley!=255;
            }
            else changedCells+=sem!=oldSem[id];
            assert(oldDepth[id]==AtlasStream_Depth(map,x,y));
            assert(oldSwim[id]==AtlasStream_Swimmable(map,x,y));
            if(AtlasTiles_IsCliff(tile&1023))
            {
                cliffs++;assert(tile&0xC00);
                u16 window[25];for(unsigned i=0;i<25;i++)window[i]=map[(y+(s32)(i/5)-2)*35+x+(s32)(i%5)-2];
                assert(AtlasRules_CheckWorld(window,wx,wy)==ATLAS_TILE_OK);
            }
            for(unsigned d=0;d<2;d++)
            {
                int dx=d==0,dy=d==1;
                s8 grade=AtlasStream_Grade(map,x,y,x+dx,y+dy);
                assert(grade==-AtlasStream_Grade(map,x+dx,y+dy,x,y));
                u16 next=map[(y+dy)*35+x+dx],nextSem;
                assert(AtlasStream_ReadLocalSemantics(map,x+dx,y+dy,&entry,&nextSem));
                if(!((tile|next)&0xC00))drySteps++;
                if(grade)
                {
                    assert(!((tile|next)&0xC00));grades++;
                    if(Tier(sem)!=Tier(nextSem))passSteps++;
                }
            }
        }
    }
    assert(changedCells && protectedCount && protectedFeatures && cliffs && drySteps && grades);
    assert(habitatCount[0]&&habitatCount[1]&&habitatCount[2]&&habitatCount[3]);
    printf("PASS 10 real windows macro plan/climate/hydrology invariant, ready-ring/collision/grades: changed=%u protected=%u special=%u cliffs=%u grades=%u passGrades=%u drySteps=%u\n",
           changedCells,protectedCount,protectedFeatures,cliffs,grades,passSteps,drySteps);
}

static void ActualPasses(void)
{
    unsigned passed=0;
    for(u32 seed=0;seed<8;seed++)
    {
        Begin(seed,35);
        AtlasGeo_Begin(ATLAS_GEO_PASS);
        unsigned n=0;while(!AtlasGeo_Step()){assert(++n<ATLAS_GEO_SEARCH_STEPS);}
        assert(gAtlasGeoStatus==1);
        s32 x=gAtlasGeoResult.x,y=gAtlasGeoResult.y,cx,cy;
        int horizontal=AtlasMountain_PassAxis(x,y,&cx,&cy);
        for(int length=-4;length<=4;length++)
        for(int across=-1;across<=1;across++)
            assert(!(AtlasTerrain_Tile(x+length*horizontal+across*(1-horizontal),
                                       y+length*(1-horizontal)+across*horizontal)&0xC00));
        passed++;
    }
    printf("PASS %u gen35 real mountain crossings, 3-wide dry approaches\n",passed);
}

static void ActualMountainInspections(void)
{
    Begin(2928217779u,35);
    for(unsigned visit=1;visit<=4;visit++)
    {
        AtlasGeo_Begin(ATLAS_GEO_MOUNTAIN);
        unsigned n=0;while(!AtlasGeo_Step()){assert(++n<ATLAS_GEO_SEARCH_STEPS);}
        assert(gAtlasGeoStatus==1);
        s32 x=gAtlasGeoResult.x,y=gAtlasGeoResult.y;
        unsigned visibleCliffs=0,raisedOpen=0,highland=0;
        for(int dy=-5;dy<=6;dy++)for(int dx=-7;dx<=8;dx++)
        {
            u16 tile=AtlasTerrain_Tile(x+dx,y+dy),cells[9],floor,words[4];
            if(abs(dx)<=1 && abs(dy)<=1)assert(!(tile&0xC00));
            visibleCliffs+=AtlasTiles_IsCliff(tile&1023);
            for(unsigned i=0;i<9;i++)
                cells[i]=AtlasTiles_Describe(x+dx+(s32)(i%3)-1,y+dy+(s32)(i/3)-1,&floor);
            raisedOpen+=(!(tile&0xC00) && !(cells[4]&3) && Tier(cells[4])>=1 && Tier(cells[4])<=3);
            if(AtlasSlope_Select(AtlasSlope_Material(tile&1023),cells,words))
                for(unsigned q=0;q<4;q++)if(words[q])
                    for(unsigned j=0;j<128;j++)
                        if(gAtlasHighlandSlopeWords[j] && (words[q]&1023)==(gAtlasHighlandSlopeWords[j]&1023))
                        {highland++;break;}
        }
        assert(visibleCliffs && raisedOpen && highland);
        printf("PASS gen35 mountain menu visit%u safe landing=(%d,%d) cliffs=%u raisedOpen=%u highlandQuarters=%u steps=%u\n",
               visit,x,y,visibleCliffs,raisedOpen,highland,n);
    }
}

int main(void)
{
    setbuf(stdout,NULL);
    SyntheticShape();SeamAndEnvelope();GlobalContinuity();ProtectedProfiles();ActualWorld();ActualPasses();ActualMountainInspections();
}
