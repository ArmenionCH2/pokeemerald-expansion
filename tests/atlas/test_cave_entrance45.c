/* Gen45 portal framing requires real terrain support, not a floating image.
 * Frozen Gen44 receipts from a clean 2395d46e source build. */
#include "../../src/atlas_stream.c"
#include "atlas_cave.h"
#include "atlas_cave_art.h"
#include "atlas_cave_facade_art.h"
#include "atlas_geo.h"
#include "atlas_tile_rules.h"
#include "atlas_climb.h"
#include <assert.h>
#include <stdio.h>

static const struct {u32 seed;s32 x,y;u32 terrain,interior;} old44[]={
    {0u,25046811,3617527,0x3c0b1c1bu,0x92a3c808u},
    {1571784640u,2922085,3617526,0x4da7eac2u,0x908539d9u},
    {2928217779u,1669737,3191940,0x26b80b5bu,0x472c0672u},
    {1704718496u,21289780,3191934,0x227ef457u,0x0e9e55cfu},
    {3833228140u,22959595,3191934,0x823228fcu,0xc6057381u},
    {42u,35900490,3617523,0xafcd5bf9u,0x3cea482cu},
    {4220706268u,11271032,3191932,0x550dd243u,0x0512e414u},
};
enum {N=19,MID=N/2,AREA=N*N};
struct Receipt {u16 tile,sem,floor;u8 e,land,water;};
static struct Receipt current[AREA],previous[AREA];
static u16 map[1190],interior[1190],oldInterior[1190],queue[AREA];
static u32 Mix(u32 h,u32 v){return (h^v)*16777619u;}
static void Begin(u32 seed,u16 gen)
{
    assert(AtlasWorld_SetGeneration(gen)&&AtlasPlan_Begin(seed));
    while(!AtlasPlan_Step(256)){}
    AtlasStream_Reset();
}
static bool8 Search(void)
{
    AtlasGeo_Begin(ATLAS_GEO_CAVE);
    unsigned steps=0;while(!AtlasGeo_Step())assert(++steps<ATLAS_GEO_SEARCH_STEPS);
    printf("GEO cave seed=%u gen=%u status=%u steps=%u\n",gAtlasWorldSeed,AtlasWorld_Generation(),gAtlasGeoStatus,steps+1);
    return gAtlasGeoStatus==1;
}
static u32 Record(s32 x,s32 y,struct Receipt *dest)
{
    u32 h=2166136261u;
    for(int dy=-MID;dy<=MID;dy++)for(int dx=-MID;dx<=MID;dx++){
        unsigned k=(dy+MID)*N+dx+MID;
        s32 wx=x+dx,wy=y+dy;struct AtlasCell c;u16 f;
        AtlasTerrain_Sample(wx,wy,&c);
        u16 t=AtlasTerrain_Tile(wx,wy),s=AtlasTiles_Describe(wx,wy,&f);
        if(dest)dest[k]=(struct Receipt){t,s,f,c.elevation,c.landform,c.waterform};
        h=Mix(h,c.elevation|((u32)c.landform<<8)|((u32)c.waterform<<16));
        h=Mix(h,t);h=Mix(h,s);h=Mix(h,f);h=Mix(h,AtlasFord_At(wx,wy));
    }
    return h;
}
static void Freeze44(void)
{
    for(unsigned i=0;i<sizeof(old44)/sizeof(*old44);i++){
        Begin(old44[i].seed,44);assert(Search());
        assert(gAtlasGeoResult.x==old44[i].x && gAtlasGeoResult.y==old44[i].y+2);
        assert(Record(old44[i].x,old44[i].y,NULL)==old44[i].terrain);
        AtlasCave_Fill(map,old44[i].seed,old44[i].x,old44[i].y+1);
        u32 h=2166136261u;for(unsigned k=0;k<1190;k++)h=Mix(h,map[k]);
        assert(h==old44[i].interior);
    }
}
static const struct Receipt *At(int dx,int dy)
{
    assert(dx>=-MID&&dx<=MID&&dy>=-MID&&dy<=MID);
    return &current[(dy+MID)*N+dx+MID];
}
static bool8 Walkable(const struct Receipt *t){return !t->water&&!(t->tile&0xc00);}
static bool8 RockWall(const struct Receipt *t)
{
    u16 id=t->tile&1023;
    return !t->water&&(t->tile&0x3c00)==0x3400
        && (id==ATLAS_CAVE_MOUTH || AtlasTiles_IsCliff(id));
}
static unsigned Tier(const struct Receipt *t){return(t->sem>>4)&7;}
static void VerifyMass(void)
{
    const struct Receipt *mouth=At(0,0),*approach=At(0,1);
    assert((mouth->tile&1023)==ATLAS_CAVE_MOUTH && RockWall(mouth));
    assert(Tier(mouth)>Tier(approach));
    for(int x=-1;x<=1;x++){
        if(x) {
            const struct Receipt *jamb=At(x,0);
            assert(RockWall(jamb) && Tier(jamb)>=Tier(mouth));
            unsigned id=jamb->tile&1023;
            assert(id>=ATLAS_ROCK_CLIFF_FIRST && id<ATLAS_ROCK_CLIFF_FIRST+47);
        }
        const struct Receipt *back=At(x,-1);
        assert(!back->water && Tier(back)>=Tier(mouth));
        assert(!((back->sem)&0x80));
    }
    // Count genuine solid faces connected by cardinal adjacency to the mouth.
    u8 seen[AREA]={0};unsigned head=0,tail=0;
    queue[tail++]=MID*N+MID;seen[MID*N+MID]=TRUE;
    static const s8 dirs[][2]={{-1,0},{1,0},{0,-1},{0,1}};
    while(head<tail){
        unsigned p=queue[head++];
        for(unsigned i=0;i<4;i++){
            int x=(int)(p%N)+dirs[i][0],y=(int)(p/N)+dirs[i][1];
            if(x<0||x>=N||y<0||y>=N)continue;
            unsigned k=y*N+x;
            if(!seen[k]&&RockWall(&current[k])){seen[k]=TRUE;queue[tail++]=k;}
        }
    }
    assert(tail>=3);
    printf("  %u connected real cliff cells, backing tier=%u, approach tier=%u\n",tail,Tier(mouth),Tier(approach));
}
static void VerifyApproach(void)
{
    for(int dy=1;dy<=3;dy++)for(int dx=-1;dx<=1;dx++)
        assert(Walkable(At(dx,dy)));
    // Every cell in the landing connects to the surface portal's actual
    // south neighbor without water/flight/rocks. A boxed-in 3x3 patch is
    // not a practical cave entrance: require a walking route out of it.
    u8 seen[AREA]={0};unsigned head=0,tail=0;
    unsigned start=(MID+2)*N+MID;
    queue[tail++]=start;seen[start]=TRUE;
    static const s8 dirs[][2]={{-1,0},{1,0},{0,-1},{0,1}};
    bool8 exit=FALSE;
    while(head<tail){
        unsigned p=queue[head++];const struct Receipt *a=&current[p];
        if(p/N>=MID+5 || (int)(p%N)<=MID-5 || p%N>=MID+5)exit=TRUE;
        for(unsigned i=0;i<4;i++){
            int x=(int)(p%N)+dirs[i][0],y=(int)(p/N)+dirs[i][1];
            if(x<0||x>=N||y<0||y>=N)continue;
            unsigned k=y*N+x;const struct Receipt *b=&current[k];
            if(seen[k]||!Walkable(b))continue;
            if(Tier(a)!=Tier(b) && !AtlasClimb_Grade(a->tile,b->tile,a->sem,b->sem,dirs[i][1]))continue;
            seen[k]=TRUE;queue[tail++]=k;
        }
    }
    assert(seen[(MID+1)*N+MID]&&exit);
    bool8 latch=FALSE;
    assert(!AtlasCave_StepIntent(&latch,FALSE,TRUE));
    assert(!AtlasCave_StepIntent(&latch,TRUE,FALSE));
    assert(AtlasCave_StepIntent(&latch,TRUE,TRUE));
    latch=TRUE;
    assert(!AtlasCave_StepIntent(&latch,TRUE,TRUE)); // Held north through transition.
    assert(!AtlasCave_StepIntent(&latch,FALSE,TRUE));
    assert(AtlasCave_StepIntent(&latch,TRUE,TRUE)); // New north step exits.
    printf("  %u reachable dry cells, south entrance and exterior route\n",tail);
}
static void VerifyReady(s32 x,s32 y)
{
    s32 cx=AtlasTerrain_FloorDiv(x,20),cy=AtlasTerrain_FloorDiv(y,20);
    assert(AtlasStream_Load(map,cx,cy));
    for(int dy=-4;dy<=4;dy++)for(int dx=-4;dx<=4;dx++){
        s32 wx=x+dx,wy=y+dy;
        s32 lx=wx-sMapX,ly=wy-sMapY;
        if((u32)lx>=35||(u32)ly>=34)continue;
        u16 entry,sem,floor;
        assert(AtlasStream_ReadLocalSemantics(map,lx,ly,&entry,&sem));
        assert(entry==At(dx,dy)->tile && sem==At(dx,dy)->sem);
        assert(entry==AtlasTerrain_Tile(wx+ATLAS_WORLD_WIDTH,wy));
        assert(sem==AtlasTiles_Describe(wx-ATLAS_WORLD_WIDTH,wy,&floor));
    }
    // Same ready physical pair native AtlasWorld_TryCaveStep demands.
    u16 entry,sem,base;
    assert(AtlasStream_ReadLocalSemantics(map,x-sMapX,y-sMapY,&entry,&sem));
    assert((entry&1023)==ATLAS_CAVE_MOUTH&&(entry&0xc00)&&!(sem&3));
    assert(AtlasStream_ReadLocalSemantics(map,x-sMapX,y+1-sMapY,&entry,&sem));
    assert(!(entry&0xc00)&&!(sem&3));
    assert(AtlasStream_CaveArt(map,x-sMapX,y-sMapY,&base));
    assert(base>=ATLAS_ROCK_CLIFF_FIRST && base<ATLAS_ROCK_CLIFF_FIRST+47);
    struct AtlasCaveFacade45 f;struct AtlasCaveFacadeArt45 a;
    // Render eligibility cannot claim an open floor, a neighboring
    // unsupported rock nor unrelated door. Every mandatory aperture/side
    // has a real solid ready owner, so its native family is defined.
    for(int dx=-1;dx<=1;dx++){
        assert(AtlasStream_CaveFacade45(map,x-sMapX+dx,y-sMapY,&f));
        assert(f.dx==dx && !f.dy && AtlasCaveFacade45_Select(&f,&a));
        assert(a.palette==AtlasCaveFacade45_Palette(f.material));
        if(dx==0)assert(a.native==ATLAS_CAVE45_THRESHOLD);
    }
    assert(!AtlasStream_CaveFacade45(map,x-sMapX,y+1-sMapY,&f));
    // A nominated but not-ready jamb may not draw on a pending tile;
    // if the sibling has no sample at all the center frame must defer.
    s32 sideIndex=Index(x-1,y);assert(sideIndex>=0);
    u16 held=sEntries[sideIndex];assert(held&READY);
    struct AtlasCaveFacade45 before;
    assert(AtlasStream_CaveFacade45(map,x-sMapX,y-sMapY,&before));
    sEntries[sideIndex]=At(-1,0)->floor|SAMPLED;
    assert(!AtlasStream_CaveFacade45(map,x-1-sMapX,y-sMapY,&f));
    assert(AtlasStream_CaveFacade45(map,x-sMapX,y-sMapY,&f));
    assert(f.dx==before.dx && f.dy==before.dy && f.material==before.material
        && f.roof==before.roof && f.solid==before.solid && f.dry==before.dry
        && !memcmp(f.floor,before.floor,sizeof(f.floor)));
    sEntries[sideIndex]=0;
    assert(!AtlasStream_CaveFacade45(map,x-sMapX,y-sMapY,&f));
    sEntries[sideIndex]=held;
    assert(AtlasStream_CaveFacade45(map,x-sMapX,y-sMapY,&f));
    bool8 roof=AtlasStream_CaveRoof45(map,x-sMapX,y-sMapY);
    assert(AtlasStream_CaveFacade45(map,x-sMapX,y-sMapY,&f));
    assert(f.roof==roof&&AtlasCaveFacade45_Select(&f,&a)&&a.compact==!roof);
    if(roof){
        assert(RockWall(At(0,-1)));
        assert(AtlasStream_CaveFacade45(map,x-sMapX,y-1-sMapY,&f));
        assert(f.roof&&f.dx==0&&f.dy==-1&&AtlasCaveFacade45_Select(&f,&a));
        assert(a.native==ATLAS_CAVE45_BROW || a.native==ATLAS_CAVE45_BROW_CREST);
    }
    else assert(!AtlasStream_CaveFacade45(map,x-sMapX,y-1-sMapY,&f) || !f.roof);
    for(int dy=-1;dy<=0;dy++)for(int dx=-2;dx<=2;dx++){
        if(!AtlasStream_CaveFacade45(map,x+dx-sMapX,y+dy-sMapY,&f))continue;
        assert(RockWall(At(dx,dy))&&AtlasCaveFacade45_Select(&f,&a));
    }
}
static unsigned admittedCrowns,oldRoofSites,newRoofSites;
static bool8 WalkStep45(const struct Receipt *a,const struct Receipt *b,int dy)
{
    if(!Walkable(a)||!Walkable(b))return FALSE;
    int rise=(b->sem>>8)-(a->sem>>8);
    if(rise>4||rise< -4)return FALSE;
    s8 grade=AtlasClimb_Grade(a->tile,b->tile,a->sem,b->sem,dy);
    if(Tier(a)!=Tier(b) && !grade)return FALSE;
    if(rise==4 || rise== -4)
        return grade==(rise>0?1:-1)
            && AtlasClimb_Grade(b->tile,a->tile,b->sem,a->sem,-dy)==-grade;
    return TRUE;
}
static void ReadCrownStencil(s32 x,s32 y,struct Receipt out[9])
{
    for(unsigned i=0;i<9;i++){
        s32 wx=x+(s32)(i%3)-1,wy=y+(s32)(i/3)-1;
        struct AtlasCell c;u16 floor;
        AtlasTerrain_Sample(wx,wy,&c);
        u16 t=AtlasTerrain_Tile(wx,wy),s=AtlasTiles_Describe(wx,wy,&floor);
        out[i]=(struct Receipt){t,s,floor,c.elevation,c.landform,c.waterform};
    }
}
static void CheckCrownTransition(u32 seed,s32 x,s32 y)
{
    // Independent physical proof, rather than trusting the cap-admission
    // function we are testing. Compare the actual released map and new
    // map where native step collision now differs.
    struct Receipt a[9],b[9];
    Begin(seed,44);ReadCrownStencil(x,y,a);
    Begin(seed,45);ReadCrownStencil(x,y,b);
    assert(Walkable(&a[4]) && RockWall(&b[4]));
    assert((b[7].tile&1023)==ATLAS_CAVE_MOUTH && RockWall(&b[7]));
    assert(Tier(&a[4])>0 && Tier(&a[4])<=3 && (a[4].sem>>8)>164
        && !(a[4].sem&0x83) && (a[4].sem&12)==8);
    assert(Tier(&b[4])>=Tier(&b[7]));
    assert((b[4].tile&1023)>=ATLAS_ROCK_CLIFF_FIRST
        && (b[4].tile&1023)<ATLAS_ROCK_CLIFF_FIRST+47);
    assert(b[4].sem==a[4].sem && b[4].floor==a[4].floor);
    // Connected full native arch: the crown physically touches the
    // existing solid mouth, behind it the original raised terrain.
    // Every old cardinal walking edge incident to the replaced cell
    // must have an alternate route around the now-solid center.
    unsigned routes=0;
    static const int card[]={1,3,5,7};
    for(unsigned n=0;n<4;n++){
        unsigned v=card[n];
        if(WalkStep45(&a[4],&a[v],(int)(v/3)-1)){
            assert(Walkable(&b[v]));
            routes|=1u<<v;
        }
    }
    assert((routes&(1u<<1)) && (routes&(routes-1)));
    unsigned head=0,tail=0,pending[9];
    bool8 seen[9]={0};
    pending[tail++]=1;seen[1]=TRUE;
    static const s8 d[][2]={{-1,0},{1,0},{0,-1},{0,1}};
    while(head<tail){
        unsigned p=pending[head++];
        for(unsigned i=0;i<4;i++){
            int vx=(int)(p%3)+d[i][0],vy=(int)(p/3)+d[i][1];
            if(vx<0||vx>=3||vy<0||vy>=3)continue;
            unsigned n=vy*3+vx;
            if(seen[n]||!WalkStep45(&b[p],&b[n],d[i][1]))continue;
            seen[n]=TRUE;pending[tail++]=n;
        }
    }
    for(unsigned i=0;i<9;i++)if(routes&(1u<<i))assert(seen[i]);
    admittedCrowns++;
    printf("  real connected north crown (%d,%d), detour %u original routes through %u existing dry ring cells\n",
        x,y,(routes&(1<<1)?1:0)+(routes&(1<<3)?1:0)+(routes&(1<<5)?1:0),tail);
}

static void ComparePhysical(u32 seed,s32 x,s32 y)
{
    // Strengthened portal framing must still be an original solid mouth
    // on the same land; no ghost blocker, filled walk path or new portal.
    Begin(seed,44);Record(x,y,previous);AtlasCave_Fill(oldInterior,seed,x,y+1);
    assert((previous[MID*N+MID].tile&1023)==ATLAS_CAVE_MOUTH);
    Begin(seed,45);Record(x,y,current);AtlasCave_Fill(interior,seed,x,y+1);
    assert(!memcmp(interior,oldInterior,sizeof(interior)));
    /* World saves the dry arrival cell SOUTH of the mouth, not the
     * blocked mouth coordinate. Verify the actual generated ladder and
     * walk-in cell for that same native anchor. */
    unsigned arrival=(ATLAS_CAVE_ENTRY_Y+7)*35+ATLAS_CAVE_ENTRY_X+7;
    assert(!(interior[arrival]&0xc00));
    assert((interior[arrival-35]&1023)==ATLAS_CAVE_LADDER
        && (interior[arrival-35]&0xc00));
    for(unsigned i=0;i<AREA;i++){
        assert(current[i].water==previous[i].water
            && current[i].e==previous[i].e && current[i].land==previous[i].land);
        if((current[i].tile&0xfc00)!=(previous[i].tile&0xfc00)){
            assert(Walkable(&previous[i]) && RockWall(&current[i])
                && current[i].sem==previous[i].sem && current[i].floor==previous[i].floor);
            CheckCrownTransition(seed,x+(s32)(i%N)-MID,y+(s32)(i/N)-MID);
        }
    }
}
int main(void)
{
    setbuf(stdout,NULL);Freeze44();
    unsigned found=0;
    for(unsigned i=0;i<sizeof(old44)/sizeof(*old44);i++){
        u32 seed=old44[i].seed;Begin(seed,45);
        assert(Search());
        s32 x=gAtlasGeoResult.x,y=gAtlasGeoResult.y-2;
        printf("  selected (%d,%d) old first site (%d,%d)\n",x,y,old44[i].x,old44[i].y);
        ComparePhysical(seed,x,y);VerifyMass();VerifyApproach();VerifyReady(x,y);
        if(AtlasStream_CaveRoof45(map,x-sMapX,y-sMapY)){
            if(Walkable(&previous[(MID-1)*N+MID]))newRoofSites++;
            else oldRoofSites++;
        }
        found++;
    }
    // The optional full-height doorway needs an actual taller cliff, not
    // only a synthetic native-art recipe. Ordinary second GEO search on
    // the unchanged seed0 locates a separate genuinely solid crown.
    Begin(0,45);assert(Search());assert(Search());
    s32 x=gAtlasGeoResult.x,y=gAtlasGeoResult.y-2;
    assert(x==32978393 && y==3617521);
    ComparePhysical(0,x,y);VerifyMass();VerifyApproach();VerifyReady(x,y);
    assert(AtlasStream_CaveRoof45(map,x-sMapX,y-sMapY));
    puts("PASS natural full-height two-row entrance (seed0, second menu search)");
    assert(found==sizeof(old44)/sizeof(*old44));
    assert(admittedCrowns>=found && newRoofSites==found);
    printf("PASS %u natural supported cave entrances; 2527 historical Gen44 terrain cells, only %u proven connected crown blockers, original interiors and north-step gates; %u new crowns and %u naturally solid roofs on first menu sites\n",found,admittedCrowns,newRoofSites,oldRoofSites);
    return 0;
}
