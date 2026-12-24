#include "../../src/atlas_stream.c"
#include "atlas_geo.h"
#include "atlas_hydraulic.h"
#include "atlas_cascade_art.h"
#include "atlas_native_fall_art.h"
#include "atlas_water.h"
#include "atlas_gorge_profile.h"
#include "atlas_landscape.h"
#include "atlas_landscape_cliff_art.h"
#include "atlas_climb.h"
#include <stdio.h>
#include <assert.h>
static u16 map[35*34];
/* Gen41 released source (37c631e2), frozen before prototype edits. */
static const struct {u32 seed;s32 x,y;u32 hash;} sites[]={
    {2928217779u,27554403,-165318,0xf582fc24u}, // source-documented elevated candidate
    {2928217779u,25467960,-190067,0x4990f8d1u}, // natural gen41 lowland fall
    {1571784640u,7102619,-1302211,0x64fe49bau}, // second natural lowland fall
    {42,5843148,-2514360,0xa1189fe6u},
    {4220706268u,18785060,1512788,0x7f7313b4u},
    {3833228140u,10857188,1095064,0x8d2a474bu},
};
static void Feed(u32 *h,u32 v){for(unsigned n=0;n<4;n++){*h^=v&255;*h*=16777619u;v>>=8;}}
static void Begin(u32 seed,unsigned gen){assert(AtlasWorld_SetGeneration(gen)&&AtlasPlan_Begin(seed));while(!AtlasPlan_Step(256)){}AtlasStream_Reset();}
static u32 Snapshot(s32 wx,s32 wy){
    u32 h=2166136261u;
    Feed(&h,gAtlasPlanStats.checksum);Feed(&h,gAtlasPlanStats.habitatChecksum);
    s32 cx=AtlasTerrain_FloorDiv(wx,20),cy=AtlasTerrain_FloorDiv(wy,20);
    for(int dy=-1;dy<=1;dy++)for(int dx=-1;dx<=1;dx++){
        s32 ax=cx+dx,ay=cy+dy;AtlasStream_Reset();assert(AtlasStream_Load(map,ax,ay));
        for(int y=7;y<27;y++){
            u16 row[20];AtlasTiles_FillRow(row,ax*20,ay*20+y-7,20);
            for(int x=7;x<27;x++){
                s32 px=ax*20+x-7,py=ay*20+y-7;u16 t,s,f,words[8];
                struct AtlasCell c;AtlasTerrain_Sample(px,py,&c);
                assert(AtlasStream_ReadLocalSemantics(map,x,y,&t,&s));
                assert(t==row[x-7]&&t==AtlasTerrain_Tile(px,py));
                assert(s==AtlasTiles_Describe(px,py,&f));
                Feed(&h,t);Feed(&h,s);Feed(&h,f);
                Feed(&h,c.elevation);Feed(&h,c.temperature);Feed(&h,c.moisture);Feed(&h,c.biome);Feed(&h,c.landform);Feed(&h,c.waterform);Feed(&h,c.valley);
                Feed(&h,AtlasStream_Swimmable(map,x,y));Feed(&h,AtlasStream_Depth(map,x,y));Feed(&h,AtlasStream_Diveable(map,x,y));Feed(&h,AtlasStream_Ford(map,x,y,NULL));
                Feed(&h,AtlasStream_Grade(map,x,y,x+1,y));Feed(&h,AtlasStream_Grade(map,x,y,x,y+1));
                Feed(&h,AtlasRouteFall_Art(map,x,y,t&1023));
                bool8 a=AtlasCascade_Read(map,x,y,t&1023,words);Feed(&h,a);
                if(a)for(unsigned i=0;i<8;i++)Feed(&h,words[i]);
            }
        }
    }
    return h;
}

enum { N=49, MID=24, AREA=N*N };
struct Receipt {u16 tile,sem;u8 elevation,raw,base,form,landform;};
static struct Receipt cells[AREA],original[AREA];
static u16 parent[2*AREA],queue[2*AREA];
static u32 changed,unchangedWet,wetFormChanges,wetBedChanges,preWaterChanges,blocked,benches,ramps,nativeFaces,orientedFaces,gradeRoutes,gorgeFords;
static s32 Abs32(s32 n){return n<0?-n:n;}
static unsigned rampEdges,gradedRampEdges,maxRampRise;

/* Check every actual passable cardinal edge touching the gorge ramp,
 * not only the particular successful BFS route. A four-unit edge must
 * use a genuine reciprocal native grade; greater hidden jumps are
 * forbidden even when another, valid route could go around them. */
static void VerifyRampEdges(s32 wx,s32 wy)
{
    unsigned tested=0,steep=0,maxRise=0;
    static const s8 d[2][2]={{1,0},{0,1}};
    for(unsigned y=0;y<N;y++)for(unsigned x=0;x<N;x++){
        const struct Receipt *a=&cells[y*N+x];
        if(a->form||(a->tile&0xc00))continue;
        for(unsigned i=0;i<2;i++){
            unsigned nx=x+d[i][0],ny=y+d[i][1];
            if(nx>=N||ny>=N)continue;
            const struct Receipt *b=&cells[ny*N+nx];
            if(b->form||(b->tile&0xc00)
                || (a->landform!=ATLAS_GORGE_RAMP&&b->landform!=ATLAS_GORGE_RAMP))
                continue;
            tested++;
            s32 delta=(s32)b->elevation-a->elevation;
            unsigned rise=Abs32(delta);
            if(rise>maxRise)maxRise=rise;
            if(rise<=3)continue;
            s8 forward=AtlasClimb_Grade(a->tile,b->tile,a->sem,b->sem,d[i][1]);
            s8 reverse=AtlasClimb_Grade(b->tile,a->tile,b->sem,a->sem,-d[i][1]);
            if(rise>4||forward!=(delta>0?1:-1)||reverse!=-forward)
                printf("INVALID RAMP EDGE seed=%u (%d,%d)->(%d,%d), ordinal %u->%u, tile %04x/%04x, sem %04x/%04x, grades %d/%d\n",
                    gAtlasWorldSeed,wx+(s32)x-MID,wy+(s32)y-MID,
                    wx+(s32)nx-MID,wy+(s32)ny-MID,a->elevation,b->elevation,
                    a->tile,b->tile,a->sem,b->sem,forward,reverse);
            assert(rise<=4&&forward==(delta>0?1:-1)&&reverse==-forward);
            steep++;
        }
    }
    assert(tested);
    rampEdges+=tested;gradedRampEdges+=steep;
    if(maxRise>maxRampRise)maxRampRise=maxRise;
    printf("PASS actual ramp adjacency: %u passable edges, max ordinal delta %u, %u reciprocal higher-grade edges\n",tested,maxRise,steep);
}
static void Point(const struct AtlasGorge *g,int across,int along,s32 *x,s32 *y)
{
    s32 dx=g->bx-g->ax,dy=g->by-g->ay;
    s32 span=Abs32(dx)>Abs32(dy)?Abs32(dx):Abs32(dy);
    assert(span);
    s32 nx=dy*across+dx*along,ny=-dx*across+dy*along;
    *x=g->x+(nx+(nx<0?-span/2:span/2))/span;
    *y=g->y+(ny+(ny<0?-span/2:span/2))/span;
}
static void ReadArea(s32 x,s32 y,struct Receipt *out)
{
    for(int yy=-MID;yy<=MID;yy++){
        u16 row[N];
        AtlasTiles_FillRow(row,x-MID,y+yy,25);
        AtlasTiles_FillRow(row+25,x-MID+25,y+yy,N-25);
        for(int xx=-MID;xx<=MID;xx++){
            s32 px=x+xx,py=y+yy;
            struct AtlasCell c;struct AtlasGroundProfile ground;u16 floor;
            AtlasTerrain_Sample(px,py,&c);
            struct Receipt *r=&out[(yy+MID)*N+xx+MID];
            r->tile=AtlasTerrain_Tile(px,py);r->sem=AtlasTiles_Describe(px,py,&floor);
            r->elevation=c.elevation;r->form=c.waterform;r->landform=c.landform;
            assert(AtlasTerrain_PreWaterProfile(px,py,&ground));r->raw=ground.height;r->base=ground.base;
            assert(r->tile==row[xx+MID]&&r->tile==AtlasTerrain_Tile(px+ATLAS_WORLD_WIDTH,py));
        }
    }
}
static bool8 CarrierWet(const struct AtlasGorge *g,s32 x,s32 y)
{
    s32 dx=g->bx-g->ax,dy=g->by-g->ay;
    s64 px=x-g->ax,py=y-g->ay,len=(s64)dx*dx+(s64)dy*dy;
    s64 dot=px*dx+py*dy,radius=g->radius;
    if(dot<=0)return px*px+py*py<=radius*radius;
    if(dot>=len){px=x-g->bx;py=y-g->by;return px*px+py*py<=radius*radius;}
    s64 cross=px*dy-py*dx;
    return cross*cross<=radius*radius*len;
}
static void CheckWallConnectivity(const struct AtlasGorge *g)
{
    u8 seen[AREA]={0};unsigned largest[2]={0,0};
    s32 dx=g->bx-g->ax,dy=g->by-g->ay;
    for(unsigned i=0;i<AREA;i++){
        if(seen[i]||cells[i].landform!=ATLAS_GORGE_WALL)continue;
        unsigned tail=0,head=0;queue[tail++]=i;seen[i]=1;
        s32 ix=(s32)(i%N)-MID,iy=(s32)(i/N)-MID;
        bool8 side=(s64)ix*dy-(s64)iy*dx>0;
        while(head<tail){
            unsigned p=queue[head++];int x=p%N,y=p/N;
            static const s8 delta[4][2]={{1,0},{-1,0},{0,1},{0,-1}};
            for(unsigned j=0;j<4;j++){
                int nx=x+delta[j][0],ny=y+delta[j][1];
                if(nx<0||nx>=N||ny<0||ny>=N)continue;
                unsigned q=ny*N+nx;
                if(seen[q]||cells[q].landform!=ATLAS_GORGE_WALL)continue;
                // Every uninterrupted cliff component must remain on its
                // actual flank, not connect through a fake middle wall.
                assert(((s64)(nx-MID)*dy-(s64)(ny-MID)*dx>0)==side);
                seen[q]=1;queue[tail++]=q;
            }
        }
        if(tail>largest[side])largest[side]=tail;
    }
    printf("  continuous dry cliff components by bank: %u/%u cells\n",largest[0],largest[1]);
    assert(largest[g->rampSide==1?0:1]>=20);
    assert(largest[g->rampSide==1?1:0]>=40);
}
static unsigned Walk(const struct AtlasGorge *g,s32 originX,s32 originY,s32 lowerX,s32 lowerY)
{
    /* Independent whole-scene BFS on actual tiles and semantic grade.
     * A second state bit is earned only by a genuine uphill ramp step,
     * not just a high final coordinate or a decorative cliff. */
    unsigned sx=lowerX-originX+MID,sy=lowerY-originY+MID,start=sy*N+sx;
    assert(sx<N&&sy<N&&!(cells[start].tile&0xc00)&&!cells[start].form);
    for(unsigned i=0;i<2*AREA;i++)parent[i]=0xffff;
    unsigned head=0,tail=0,goal=0xffff;queue[tail++]=start;parent[start]=start;
    while(head<tail)
    {
        unsigned cur=queue[head++],p=cur%AREA,used=cur/AREA,col=p%N,row=p/N;
        struct Receipt *a=&cells[p];
        if(used && a->elevation>=cells[start].elevation+6
            && a->landform!=ATLAS_GORGE_WALL&&a->landform!=ATLAS_GORGE_BENCH&&a->landform!=ATLAS_GORGE_RAMP)
        {goal=cur;break;}
        static const s8 d[4][2]={{1,0},{0,1},{-1,0},{0,-1}};
        for(unsigned i=0;i<4;i++)
        {
            int x=(int)col+d[i][0],y=(int)row+d[i][1];
            if(x<0||x>=N||y<0||y>=N)continue;
            unsigned q=y*N+x;struct Receipt *b=&cells[q];
            if(b->form||(b->tile&0xc00))continue;
            // A steep hidden height discontinuity is not a valid walk;
            // genuine access must use the designed gradual native ramp.
            if(Abs32((s32)b->elevation-a->elevation)>3)continue;
            s8 grade=AtlasClimb_Grade(a->tile,b->tile,a->sem,b->sem,d[i][1]);
            unsigned climbed=used || (grade>0 && b->elevation>a->elevation
                && (a->landform==ATLAS_GORGE_RAMP || b->landform==ATLAS_GORGE_RAMP));
            unsigned next=q+climbed*AREA;
            if(parent[next]!=0xffff)continue;
            parent[next]=cur;assert(tail<2*AREA);queue[tail++]=next;
        }
    }
    assert(goal!=0xffff);
    unsigned p=goal%AREA;
    printf("LOWER %d,%d -> UPPER %d,%d elevation %u -> %u, actual uphill ramp: ",
        lowerX,lowerY,originX+(s32)(p%N)-MID,originY+(s32)(p/N)-MID,
        cells[start].elevation,cells[p].elevation);
    unsigned steps=0;char path[2*AREA];
    for(unsigned cur=goal;cur!=start;cur=parent[cur])
    {
        assert(++steps<2*AREA);
        unsigned a=parent[cur]%AREA,b=cur%AREA;
        path[steps-1]=b/N<a/N?'N':b/N>a/N?'S':b%N>a%N?'E':'W';
    }
    for(unsigned i=steps;i;i--)putchar(path[i-1]);
    printf(" (%u steps; ramp anchor %d,%d)\n",steps,g->x,g->y);
    gradeRoutes++;return steps;
}
static void VerifyNatural(const struct AtlasGorge *g,s32 playerX,s32 playerY)
{
    u32 seed=gAtlasWorldSeed;
    const s32 wx=g->x,wy=g->y;
    u32 planHash=gAtlasPlanStats.checksum,habitatHash=gAtlasPlanStats.habitatChecksum;
    // Compare to the ordinary pre-compact water network. Generation41's
    // frozen artificial-drop evidence is tested separately above.
    Begin(seed,40);ReadArea(wx,wy,original);
    assert(gAtlasPlanStats.checksum==planHash&&gAtlasPlanStats.habitatChecksum==habitatHash);
    Begin(seed,42);ReadArea(wx,wy,cells);
    VerifyRampEdges(wx,wy);
    assert(gAtlasPlanStats.checksum==planHash&&gAtlasPlanStats.habitatChecksum==habitatHash);
    unsigned walls=0,shelf=0,ramp=0,high=0,rawWet=0;
    for(unsigned i=0;i<AREA;i++){
        const struct Receipt *a=&original[i],*b=&cells[i];
        assert(a->base==b->base);
        preWaterChanges+=a->raw!=b->raw;
        wetFormChanges+=a->form!=b->form;
        wetBedChanges+=a->form&&b->form&&a->elevation!=b->elevation;
        if(b->form){
            assert(!AtlasHydraulic_Code(b->sem));
            rawWet++;
            unchangedWet+=a->form==b->form&&a->elevation==b->elevation;
        }else if(b->landform==ATLAS_GORGE_WALL){
            assert((b->tile&0xc00)&&AtlasTiles_IsCliff(b->tile&1023));
            s32 px=(s32)(i%N)-MID,py=(s32)(i/N)-MID;
            s32 dx=g->bx-g->ax,dy=g->by-g->ay;
            s32 span=Abs32(dx)>Abs32(dy)?Abs32(dx):Abs32(dy);
            s32 along=(s64)((s64)px*dx+(s64)py*dy)*span/((s64)dx*dx+(s64)dy*dy);
            if(!AtlasHydraulicBank_IsGorgeWall(b->sem) || b->elevation>b->raw
                || (Abs32(along)<=22 && b->elevation!=b->raw))
                printf("WALL MISMATCH %d,%d offsets %d,%d along %d elevation=%u raw=%u sem=%04x tile=%04x\n",
                    wx+px,wy+py,px,py,along,b->elevation,b->raw,b->sem,b->tile);
            assert(AtlasHydraulicBank_IsGorgeWall(b->sem)&&b->elevation<=b->raw);
            // Core of qualified ±24-cell channel uses full exact raw
            // height. Use a 2-cell conservative bound because the
            // retained fixed-point anchor is integer-rounded.
            if(Abs32(along)<=22)assert(b->elevation==b->raw);
            walls++;blocked++;
        }else if(b->landform==ATLAS_GORGE_BENCH){
            assert(!(b->tile&0xc00));shelf++;benches++;
        }else if(b->landform==ATLAS_GORGE_RAMP){
            assert(!(b->tile&0xc00));ramp++;ramps++;
        }else if(b->elevation==b->raw&&b->elevation>=g->lower+5)high++;
        changed+=a->tile!=b->tile||a->sem!=b->sem;
    }
    assert(walls>=40&&shelf&&ramp&&high&&rawWet);
    // Actual terrain from multiple longitudinal transects, including
    // one on either side of the access ramp: no compact cliff stamp.
    unsigned returnRows[2]={0},previous=255;
    for(int along=-20;along<=20;along++){
        bool8 sideWall[2]={FALSE,FALSE};
        for(int across=-12;across<=12;across++){
            s32 x,y;Point(g,across,along,&x,&y);
            int xx=x-wx+MID,yy=y-wy+MID;
            if(xx<0||xx>=N||yy<0||yy>=N)continue;
            const struct Receipt *r=&cells[yy*N+xx];
            assert((r->form==ATLAS_RIVER)==CarrierWet(g,x,y));
            if(across==0){assert(r->form==ATLAS_RIVER&&r->elevation<=previous
                && r->elevation>=g->lower&&r->elevation<=g->upper);previous=r->elevation;}
            if(r->landform==ATLAS_GORGE_WALL)sideWall[across>0]=TRUE;
        }
        returnRows[0]+=sideWall[0];returnRows[1]+=sideWall[1];
    }
    assert(returnRows[0]>=18&&returnRows[1]>=18);
    CheckWallConnectivity(g);
    printf("Natural gorge seed=%u anchor %d,%d radius=%u: walls=%u bench=%u ramp=%u preserved raw high ground=%u unchanged wet=%u; longitudinal wall rows=%u/%u\n",
        seed,wx,wy,g->radius,walls,shelf,ramp,high,rawWet,returnRows[0],returnRows[1]);
    // Independent final ready-ring receipts and actual selected native art.
    s32 x0=AtlasTerrain_FloorDiv(wx-MID,20),x1=AtlasTerrain_FloorDiv(wx+MID,20);
    s32 y0=AtlasTerrain_FloorDiv(wy-MID,20),y1=AtlasTerrain_FloorDiv(wy+MID,20);
    unsigned views=0,localArt=0;
    for(s32 j=y0;j<=y1;j++)for(s32 i=x0;i<=x1;i++){
        AtlasStream_Reset();assert(AtlasStream_Load(map,i,j));
        for(int y=7;y<27;y++)for(int x=7;x<27;x++){
            s32 px=i*20+x-7,py=j*20+y-7;
            int xx=px-wx+MID,yy=py-wy+MID;
            if(xx<0||xx>=N||yy<0||yy>=N)continue;
            u16 t,s;struct Receipt *r=&cells[yy*N+xx];
            assert(AtlasStream_ReadLocalSemantics(map,x,y,&t,&s));
            assert(t==r->tile&&s==r->sem);views++;
            if(r->form){
                assert(AtlasStream_Swimmable(map,x,y));
                bool8 ford=AtlasStream_Ford(map,x,y,NULL);
                assert(ford==AtlasFord_At(px,py));
                // Existing deterministic <=7-wide actual water crossings
                // have zero depth by design. Verify their full span with
                // both direct and ready policies rather than mislabeling
                // a genuine shallow ford as a gorge failure.
                assert((AtlasStream_Depth(map,x,y)==0)==ford);
                gorgeFords+=ford;
            }else if(r->landform==ATLAS_GORGE_WALL){
                assert(!AtlasStream_Swimmable(map,x,y)&&!AtlasStream_Depth(map,x,y));
                u16 art=0;u8 material=0;
                if(AtlasLandscapeCliff_Art(map,x,y,t&1023,&art,&material))
                    {
                    assert(art);localArt++;nativeFaces++;
                    if(art==ATLAS_GORGE_WEST_EDGE||art==ATLAS_GORGE_EAST_EDGE
                        ||art==ATLAS_GORGE_WEST_FACE||art==ATLAS_GORGE_EAST_FACE
                        ||art==ATLAS_GORGE_SAND_WEST_EDGE||art==ATLAS_GORGE_SAND_EAST_EDGE)
                        orientedFaces++;
                    }
            }
        }
    }
    assert(localArt&&views==AREA);
    for(int dy=-1;dy<=1;dy++)for(int dx=-1;dx<=1;dx++){
        struct AtlasCell c;AtlasTerrain_Sample(playerX+dx,playerY+dy,&c);
        assert(!c.waterform&&!(AtlasTerrain_Tile(playerX+dx,playerY+dy)&0xc00));
    }
    Walk(g,wx,wy,playerX,playerY);
}
static bool8 DescriptorAt(s32 x,s32 y,struct AtlasGorge *out)
{
    unsigned steps=0;while(!AtlasWater_Prewarm(x,y))assert(++steps<30000);
    unsigned count=AtlasWater_SmallFallCandidates(x,y);
    for(unsigned i=0;i<count;i++)
    {
        struct AtlasGorge g;
        if(AtlasWater_GorgeProbe(x,y,i,&g)
           && Abs32(g.x-x)<=20&&Abs32(g.y-y)<=20){*out=g;return TRUE;}
    }
    return FALSE;
}
int main(void)
{
    setbuf(stdout,NULL);
    for(unsigned i=0;i<sizeof(sites)/sizeof(*sites);i++){
        Begin(sites[i].seed,41);
        assert(Snapshot(sites[i].x,sites[i].y)==sites[i].hash);
        AtlasGeo_Begin(ATLAS_GEO_GORGE);assert(gAtlasGeoStatus==3);
        printf("PASS exact gen41 seed %u (%d,%d) frozen %08x\n",sites[i].seed,sites[i].x,sites[i].y,sites[i].hash);
    }
    // The five original flat gen41 examples must not be relabeled as
    // terrain-first mountain gorges in gen42.
    for(unsigned i=1;i<sizeof(sites)/sizeof(*sites);i++){
        struct AtlasGorge g;
        Begin(sites[i].seed,42);
        assert(!DescriptorAt(sites[i].x,sites[i].y,&g));
    }
    static const u32 seeds[]={2928217779u,42,1571784640u,4220706268u,3833228140u};
    unsigned found=0;
    for(unsigned i=0;i<sizeof(seeds)/sizeof(*seeds);i++){
        Begin(seeds[i],42);
        for(unsigned attempt=0;attempt<3;attempt++){
            AtlasGeo_Begin(ATLAS_GEO_GORGE);
            unsigned steps=0;while(!AtlasGeo_Step())assert(++steps<ATLAS_GEO_SEARCH_STEPS);
            printf("GEO gorge seed=%u attempt=%u status=%u steps=%u\n",seeds[i],attempt+1,gAtlasGeoStatus,steps);
            if(gAtlasGeoStatus==1)break;
        }
        if(gAtlasGeoStatus!=1)continue;
        s32 x=gAtlasGeoResult.x,y=gAtlasGeoResult.y;
        struct AtlasGorge g;assert(DescriptorAt(x,y,&g));VerifyNatural(&g,x,y);found++;
    }
    assert(found==sizeof(seeds)/sizeof(*seeds)&&gradeRoutes==found
        && changed&&preWaterChanges&&blocked&&benches&&ramps&&nativeFaces&&orientedFaces);
    printf("PASS %u natural gorges, %u changed terrain, %u unchanged wet cells, %u solid walls, %u open benches, %u open ramps, %u native cliff renders, %u actual grade routes; 21600 frozen gen41 samples\n",
           found,changed,unchangedWet,blocked,benches,ramps,nativeFaces,gradeRoutes);
    printf("Gen40 -> 42 audited landscape differences: %u pre-water heights, %u water memberships, %u historical wet elevations; current retained carriers match their exact capsule and descending endpoints\n",
           preWaterChanges,wetFormChanges,wetBedChanges);
    printf("PASS %u actual ford cells retained (ready and direct policies equal, zero depth iff ford); %u original oriented side-face renders\n",gorgeFords,orientedFaces);
    printf("PASS %u real passable ramp-adjacent edges; %u steeper edges reciprocal and signed; maximum ordinal delta %u\n",
           rampEdges,gradedRampEdges,maxRampRise);
}
