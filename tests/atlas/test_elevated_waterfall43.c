/* Real prepared terrain, never a fixture or a preselected coordinate.
 * GEO's menu and stream's ready-data contract are verified independently. */
#include "../../src/atlas_stream.c"
#include "atlas_geo.h"
#include "atlas_water.h"
#include "atlas_hydraulic.h"
#include "atlas_native_fall_art.h"
#include "atlas_landscape.h"
#include "atlas_climb.h"
#include <assert.h>
#include <stdio.h>
#include <stdlib.h>

enum { SIDE43=55, AREA43=SIDE43*SIDE43, MID43=SIDE43/2 };
struct WalkTile {u16 entry,sem;u8 level,kind,water;};
static struct WalkTile ground[AREA43];
static u16 queue[2*AREA43],distance43[2*AREA43];
static u16 sceneMap[35*34];
static void Start(u32 seed,u16 generation)
{
    assert(AtlasWorld_SetGeneration(generation) && AtlasPlan_Begin(seed));
    while(!AtlasPlan_Step(256)){}
    AtlasStream_Reset();
}
static void WarmAt(s32 x,s32 y)
{
    unsigned steps=0;
    while(!AtlasWater_Prewarm(x,y))assert(++steps<30000);
}
static void ReadPhysicalSquare(s32 x,s32 y)
{
    for(int j=0;j<SIDE43;j++){
        s32 wy=y+j-MID43;
        for(int i=0;i<SIDE43;i++){
            s32 wx=x+i-MID43;
            struct AtlasCell c; u16 floor;
            AtlasTerrain_Sample(wx,wy,&c);
            struct WalkTile *t=&ground[j*SIDE43+i];
            t->entry=AtlasTerrain_Tile(wx,wy);
            t->sem=AtlasTiles_Describe(wx,wy,&floor);
            t->level=c.elevation;t->kind=c.landform;t->water=c.waterform;
        }
    }
}
static unsigned WalkOut(void)
{
    /* Real cardinal route, disallow teleports, cliff jumps and cosmetic
     * slopes: a second state is earned only by a measured reciprocal
     * positive grade on an actual traversable ramp. */
    unsigned first=MID43*SIDE43+MID43,head=0,tail=0;
    for(unsigned i=0;i<2*AREA43;i++)distance43[i]=0xffff;
    for(int y=-1;y<=1;y++)for(int x=-1;x<=1;x++){
        const struct WalkTile *t=&ground[(int)first+y*SIDE43+x];
        assert(!t->water&&!(t->entry&0xc00));
    }
    distance43[first]=0;queue[tail++]=first;
    while(head<tail){
        unsigned state=queue[head++],pos=state%AREA43,used=state/AREA43;
        const struct WalkTile *a=&ground[pos];
        if(used && a->level>=ground[first].level+6 && a->kind!=ATLAS_GORGE_BENCH
            && a->kind!=ATLAS_GORGE_RAMP && a->kind!=ATLAS_GORGE_WALL)
            return distance43[state];
        static const s8 delta[][2]={{1,0},{-1,0},{0,-1},{0,1}};
        for(unsigned i=0;i<4;i++){
            int x=(int)(pos%SIDE43)+delta[i][0],y=(int)(pos/SIDE43)+delta[i][1];
            if((unsigned)x>=SIDE43||(unsigned)y>=SIDE43)continue;
            unsigned next=(unsigned)y*SIDE43+x;
            const struct WalkTile *b=&ground[next];
            if(b->water || (b->entry&0xc00))continue;
            int rise=(int)b->level-a->level,dy=delta[i][1];
            int up=AtlasClimb_Grade(a->entry,b->entry,a->sem,b->sem,dy);
            int back=AtlasClimb_Grade(b->entry,a->entry,b->sem,a->sem,-dy);
            if(abs(rise)>4 || (abs(rise)==4 && (up!=(rise>0?1:-1)||back!=-up)))continue;
            bool8 climbed=used || (rise>0 && up>0 && back==-up
                && (a->kind==ATLAS_GORGE_RAMP||b->kind==ATLAS_GORGE_RAMP));
            next+=climbed*AREA43;
            if(distance43[next]!=0xffff)continue;
            distance43[next]=distance43[state]+1;queue[tail++]=next;
        }
    }
    return 0;
}
static bool8 InSourceRiver(const struct AtlasGorge *g,s32 wx,s32 wy)
{
    /* Original uncut narrow headwater geometry, reconstructed independently
     * from its real endpoints. These rows are safely away from the caps. */
    s64 dx=g->bx-g->ax,dy=g->by-g->ay;
    s64 cross=(wx-g->ax)*dy-(wy-g->ay)*dx;
    return cross*cross<=(s64)g->radius*g->radius*(dx*dx+dy*dy);
}
static void VerifyJoins(const struct AtlasSmallFall *f,const struct AtlasGorge *g)
{
    s32 priorLeft=0,priorRight=0;
    for(int row=-25;row<=f->rows+25;row++){
        s32 wy=f->y+row;
        s32 axis=g->ax+(s64)(g->bx-g->ax)*(wy-g->ay)/(g->by-g->ay);
        s32 left=axis+20,right=axis-20;
        for(s32 wx=axis-16;wx<=axis+16;wx++){
            struct AtlasCell c;AtlasTerrain_Sample(wx,wy,&c);bool8 wet=c.waterform==ATLAS_RIVER;
            /* Routing may realign the confined throat. Outside BOTH joins,
             * require precisely the inherited river raster, neither a dam
             * nor a wider straight trench leading away from the falls. */
            if(row<=-12 || row>=f->rows+11)assert(wet==InSourceRiver(g,wx,wy));
            if(!wet)continue;
            if(wx<left)left=wx;
            if(wx>right)right=wx;
        }
        assert(left<=right && right-left<7);
        for(s32 wx=left;wx<=right;wx++){
            struct AtlasCell c;AtlasTerrain_Sample(wx,wy,&c);assert(c.waterform==ATLAS_RIVER);
        }
        if(row> -25)assert(priorRight>=left && priorLeft<=right);
        priorLeft=left;priorRight=right;
    }
    for(int side=0;side<2;side++){
        s32 outer=f->x-f->width/2+(side?f->width:-1);
        struct AtlasGroundProfile top,bottom;
        assert(AtlasTerrain_PreWaterProfile(outer,f->y-1,&top)
            && AtlasTerrain_PreWaterProfile(outer,f->y+f->rows+1,&bottom));
        assert(top.bedrockDrop && top.lipY==f->y && bottom.lipY==f->y
            && top.height>=bottom.height+f->rows-1);
    }
}
static void Inspect(s32 x,s32 y)
{
    /* Find the lip by physical ready terrain in the actual viewport, not
     * from GEO's work variables or the candidate descriptor. */
    struct AtlasSmallFall f={0};struct AtlasGorge g={0};bool8 found=FALSE;
    for(int dy=-5;dy<=4&&!found;dy++)for(int dx=-7;dx<=7&&!found;dx++){
        s32 wx=x+dx,wy=y+dy;struct AtlasCell c;
        AtlasTerrain_Sample(wx,wy,&c);if(c.landform!=ATLAS_SMALL_FALL_LIP)continue;
        WarmAt(wx,wy);
        for(unsigned i=0;i<AtlasWater_SmallFallCandidates(wx,wy);i++){
            if(!AtlasWater_SmallFallProbe(wx,wy,i,&f)||f.x!=wx||f.y!=wy)continue;
            assert(AtlasWater_GorgeProbe(wx,wy,i,&g));
            found=TRUE;break;
        }
    }
    assert(found && f.width>=3 && f.width<=4 && f.rows>=3 && f.rows<=4);
    s32 left=f.x-f.width/2,right=left+f.width-1;
    assert(left-1>=x-7 && right+1<=x+7 && f.y>=y-5 && f.y+f.rows+1<=y+4);
    s32 cx=AtlasTerrain_FloorDiv(f.x,20),cy=AtlasTerrain_FloorDiv(f.y,20);
    assert(AtlasStream_Load(sceneMap,cx,cy));
    for(int row=-1;row<=f.rows;row++)for(s32 wx=left;wx<=right;wx++){
        s32 wy=f.y+row,lx=wx-sMapX,ly=wy-sMapY;
        struct AtlasCell c;u16 tile,sem,floor;
        AtlasTerrain_Sample(wx,wy,&c);assert(c.waterform==ATLAS_RIVER);
        assert(AtlasStream_ReadLocalSemantics(sceneMap,lx,ly,&tile,&sem));
        assert(tile==AtlasTerrain_Tile(wx,wy)&&sem==AtlasTiles_Describe(wx,wy,&floor));
        assert(tile==AtlasTerrain_Tile(wx+ATLAS_WORLD_WIDTH,wy)
            && sem==AtlasTiles_Describe(wx-ATLAS_WORLD_WIDTH,wy,&floor));
        if(row>=0 && row<f.rows){
            assert(c.elevation==f.top-row);
            assert(AtlasHydraulic_Code(sem)==(row?ATLAS_HYDRAULIC_SMALL_FACE:ATLAS_HYDRAULIC_SMALL_LIP));
            assert(!AtlasStream_Swimmable(sceneMap,lx,ly)&&!AtlasStream_Diveable(sceneMap,lx,ly));
            u16 art=AtlasRouteFall_Art(sceneMap,lx,ly,tile&1023);
            assert(art==(row?ATLAS_ROUTE_FALL_FACE:wx==left?ATLAS_ROUTE_FALL_LIP_LEFT:
                wx==right?ATLAS_ROUTE_FALL_LIP_RIGHT:ATLAS_ROUTE_FALL_LIP));
        }else{
            assert(AtlasStream_Swimmable(sceneMap,lx,ly)&&AtlasStream_Depth(sceneMap,lx,ly));
            assert(row<0?c.elevation>=f.top:c.elevation==f.bottom);
        }
    }
    for(int row=0;row<f.rows;row++)for(unsigned side=0;side<2;side++){
        s32 wx=side?right+1:left-1,wy=f.y+row;struct AtlasCell c;
        AtlasTerrain_Sample(wx,wy,&c);u16 t=AtlasTerrain_Tile(wx,wy);
        assert(!c.waterform && (t&0xc00) && AtlasTiles_IsCliff(t&1023));
    }
    VerifyJoins(&f,&g);
    ReadPhysicalSquare(x,y);
    unsigned walked=WalkOut();
    printf("GEO54 seed=%u landing=(%d,%d) lip=(%d,%d) %ux%u height=%u..%u; ramp=(%d,%d), dry cardinal climb=%u steps\n",
        gAtlasWorldSeed,x,y,f.x,f.y,f.width,f.rows,f.top,f.bottom,g.x,g.y,walked);
    assert(walked);
}
/* Frozen independently from a clean 5404447d checkout, not from the
 * gen43 branch. The 2,500 real gen42 cells include the former gorge's
 * walls, river, benches and ramps. */
static u32 MixReceipt(u32 h,u32 v){return (h^v)*16777619u;}
static void Historical(void)
{
    static const struct {u32 seed;s32 x,y;u32 hash;} original[]={
        {2928217779u,27976751,-641289,0x498226afu},
        {1571784640u,5850417,-702783,0xddb600abu},
        {42,24205522,-1939272,0x5abcb412u},
        {4220706268u,29631810,-228821,0xbb62fb90u},
    };
    for(unsigned n=0;n<sizeof(original)/sizeof(*original);n++){
        Start(original[n].seed,42);
        u32 hash=2166136261u;
        for(int j=-12;j<=12;j++)for(int i=-12;i<=12;i++){
            s32 x=original[n].x+i,y=original[n].y+j;u16 floor;
            struct AtlasCell c;AtlasTerrain_Sample(x,y,&c);
            hash=MixReceipt(hash,(u32)c.elevation|((u32)c.landform<<8)|((u32)c.waterform<<16));
            hash=MixReceipt(hash,AtlasTerrain_Tile(x,y));
            hash=MixReceipt(hash,AtlasTiles_Describe(x,y,&floor));hash=MixReceipt(hash,floor);
        }
        assert(hash==original[n].hash);
    }
}
int main(void)
{
    setbuf(stdout,NULL);
    Historical();
    assert(ATLAS_GEO_GORGE==53 && ATLAS_GEO_ELEVATED_WATERFALL==54);
    Start(42,42);AtlasGeo_Begin(ATLAS_GEO_ELEVATED_WATERFALL);assert(gAtlasGeoStatus==3);
    AtlasGeo_Begin(ATLAS_GEO_GORGE);assert(gAtlasGeoStatus==0);
    const u32 seeds[]={2928217779u,1571784640u,42,4220706268u,0,1704718496u,3833228140u};
    unsigned found=0;
    for(unsigned i=0;i<sizeof(seeds)/sizeof(*seeds);i++){
        Start(seeds[i],43);
        AtlasGeo_Begin(ATLAS_GEO_ELEVATED_WATERFALL);
        unsigned steps=0;while(!AtlasGeo_Step())assert(++steps<ATLAS_GEO_SEARCH_STEPS);
        printf("Elevated waterfall search seed=%u status=%u steps=%u\n",
            seeds[i],gAtlasGeoStatus,steps+1);
        if(gAtlasGeoStatus==2){
            /* An independently surveyed seed had no supported outlet.
             * Do not fabricate a waterfall if a bounded search fails. */
            assert(seeds[i]==3833228140u);continue;
        }
        assert(gAtlasGeoStatus==1 && gAtlasGeoResult.type==54);
        Inspect(gAtlasGeoResult.x,gAtlasGeoResult.y);found++;
    }
    assert(found>=6);
    printf("PASS %u natural elevated waterfalls, original native curtain, swimmable joins and walkable higher flanks\n",found);
    return 0;
}
