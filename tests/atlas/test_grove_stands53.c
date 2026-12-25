#include "global.h"
#include "atlas_world.h"
#include "atlas_grove53.h"
#include "atlas_vegetation.h"
#include "atlas_plan.h"
#include "atlas_geo.h"
#include <assert.h>
#include <stdio.h>
#include <stdlib.h>

enum { SIDE=80, LANES=16 };
static u16 map[1190];
static u8 occupied[SIDE*SIDE];

/* Verify source floor proposals, not an assumed rendered tree. Uniform fake
 * cells isolate placement policy from the geographic footprint validators. */
static unsigned CheckField(u32 seed, u8 biome)
{
    const struct AtlasCell cell={
        .elevation=140,.temperature=150,.moisture=180,.biome=biome,
        .waterform=ATLAS_DRY,.landform=ATLAS_PLAIN,.valley=255,
    };
    AtlasTerrain_SetSeed(seed);
    unsigned total=0, dense=0, clear=0;
    for (s32 by=-2;by<2;by++) for(s32 bx=-2;bx<2;bx++)
    {
        s32 sx=bx*SIDE,sy=by*SIDE;
        unsigned counts[LANES]={0};
        for(s32 y=0;y<SIDE;y++) for(s32 x=0;x<SIDE;x++)
        {
            s32 wx=sx+x,wy=sy+y;
            u16 tile=AtlasTerrain_BaseTile(wx,wy,&cell,FALSE);
            assert(tile==AtlasTerrain_BaseTile(wx+ATLAS_WORLD_WIDTH,wy,&cell,FALSE));
            bool8 tree=AtlasVegetation_IsTree(tile);
            occupied[y*SIDE+x]=tree;
            if(!tree) continue;
            assert((wy%5+5)%5!=4);
            assert(!AtlasVegetation_IsTree(AtlasTerrain_BaseTile(wx,wy,&cell,TRUE)));
            unsigned part=AtlasVegetation_Part(tile),first=AtlasVegetation_First(tile);
            s32 ax=wx-(s32)(part%3),ay=wy-(s32)(part/3);
            if(part==0)
            {
                for(s32 dy=-1;dy<4;dy++) for(s32 dx=-1;dx<4;dx++)
                {
                    u16 next=AtlasTerrain_BaseTile(ax+dx,ay+dy,&cell,FALSE);
                    if(dx>=0 && dx<3 && dy>=0 && dy<3)
                        assert((next&1023)==first+dy*3+dx);
                    else assert(!AtlasVegetation_IsTree(next));
                    assert(!AtlasTerrain_GroveClearance(ax+dx,ay+dy));
                }
                total++;
                counts[(y/20)*4+x/20]++;
            }
        }
        for (unsigned i=0;i<LANES;i++)
        {
            clear += counts[i]<=2;
            dense += counts[i]>=12;
        }
        // The full one-cell horizontal road through every row of the
        // historical owner lattice remains open even at 75% density.
        for(s32 y=0;y<SIDE;y++)if((sy+y)%5==4 || (sy+y)%5==-1)
            for(s32 x=0;x<SIDE;x++)assert(!occupied[y*SIDE+x]);
    }
    printf("seed=%u biome=%u crowns=%u clear=%u dense=%u of 256 windows\n",
           seed,biome,total,clear,dense);
    assert(total && clear && dense);
    return total;
}

/* Find an ordinary walking route from the actual GEO landing into an
 * adjacent clearing. No fabricated dry tiles or height edits: require real
 * flat, same-height traversable cells, and leave the camera within the loaded
 * ring. This is host terrain proof, not emulator input evidence. */
static unsigned FindGlade(u32 seed,s32 cx,s32 cy,s32 sx,s32 sy)
{
    u16 queue[1190],parent[1190],semantics[1190];
    u8 move[1190];
    const s8 dx[]={1,-1,0,0},dy[]={0,0,1,-1};
    const char dirs[]="EWSN";
    unsigned origin=(sy-cy*20+7)*35+sx-cx*20+7,head=0,tail=0;
    for(unsigned i=0;i<1190;i++)
    {
        parent[i]=0xffff;
        u16 floor;
        semantics[i]=AtlasTiles_Describe(cx*20-7+(s32)(i%35),cy*20-7+(s32)(i/35),&floor);
    }
    queue[tail++]=origin;parent[origin]=origin;
    while(head<tail)
    {
        unsigned p=queue[head++],x=p%35,y=p/35;
        if(x>=7 && x<28 && y>=5 && y<29)
        {
            unsigned treeTiles=0;
            bool8 clear=TRUE;
            for(s32 j=-5;j<=5;j++)for(s32 i=-7;i<=7;i++)
                treeTiles+=AtlasVegetation_IsTree(map[(y+j)*35+x+i]);
            for(s32 j=-1;j<=1;j++)for(s32 i=-1;i<=1;i++)
                if(map[(y+j)*35+x+i]&0xc00) clear=FALSE;
            s32 wx=cx*20-7+(s32)x,wy=cy*20-7+(s32)y;
            if(abs(wx-sx)+abs(wy-sy)>=5 && clear && treeTiles<=9)
            {
                struct AtlasCell c;
                AtlasTerrain_Sample(wx,wy,&c);
                if(c.biome==ATLAS_FOREST || c.biome==ATLAS_JUNGLE || c.biome==ATLAS_TAIGA)
                {
                    char path[1191];unsigned n=0,q=p;
                    while(q!=origin){path[n++]=dirs[move[q]];q=parent[q];}
                    printf("  reachable glade seed=%u x=%d y=%d camera tree tiles=%u path=",seed,wx,wy,treeTiles);
                    while(n)putchar(path[--n]);
                    putchar('\n');
                    return 1;
                }
            }
        }
        for(unsigned d=0;d<4;d++)
        {
            s32 nx=(s32)x+dx[d],ny=(s32)y+dy[d];
            if(nx<0||nx>=35||ny<0||ny>=34)continue;
            unsigned q=ny*35+nx;
            if(parent[q]!=0xffff || (map[q]&0xc00) || (semantics[q]&0xf3)
                || (semantics[q]>>8)!=(semantics[p]>>8))continue;
            parent[q]=p;move[q]=d;queue[tail++]=q;
        }
    }
    printf("  no walkable glade in this ring seed=%u\n",seed);
    return 0;
}

static unsigned CheckNatural(u32 seed)
{
    AtlasTerrain_SetSeed(seed);
    assert(AtlasPlan_Begin(seed));while(!AtlasPlan_Step(256));
    AtlasGeo_Begin(ATLAS_GEO_GROVE);
    unsigned steps=0;
    while(!AtlasGeo_Step())assert(++steps<1000000);
    assert(gAtlasGeoStatus==1);
    s32 x=gAtlasGeoResult.x,y=gAtlasGeoResult.y;
    s32 cx=AtlasTerrain_FloorDiv(x,20),cy=AtlasTerrain_FloorDiv(y,20);
    assert(AtlasStream_Load(map,cx,cy));
    unsigned crowns=0;
    for(s32 wy=cy*20-7;wy<cy*20+27;wy++)for(s32 wx=cx*20-7;wx<cx*20+28;wx++)
    {
        u16 tile=AtlasTerrain_Tile(wx,wy);
        assert(tile==map[(wy-cy*20+7)*35+wx-cx*20+7]);
        if(AtlasVegetation_IsTree(tile) && !AtlasVegetation_Part(tile))
        {
            for(unsigned p=0;p<9;p++)
            {
                u16 t=AtlasTerrain_Tile(wx+p%3,wy+p/3);
                assert((t&1023)==AtlasVegetation_First(tile)+p && (t&0x400));
            }
            if(wx>=x-7 && wx<x+7 && wy>=y-5 && wy<y+5)
            {
                crowns++;
                printf("  camera crown seed=%u x=%d y=%d role=%u\n",seed,wx,wy,AtlasVegetation_First(tile));
            }
        }
    }
    assert(crowns);
    for(s32 dy=-1;dy<=1;dy++)for(s32 dx=-1;dx<=1;dx++)
        assert(!(AtlasTerrain_Tile(x+dx,y+dy)&0xc00));
    printf("GEO natural seed=%u x=%d y=%d camera complete crowns=%u steps=%u\n",
           seed,x,y,crowns,steps);
    unsigned glade=FindGlade(seed,cx,cy,x,y);
    AtlasStream_Reset();
    return glade;
}
/* A newly denser proposal on this real low knoll previously concealed
 * a native wall after the legacy rejection path. Keep all raised density
 * decisions unchanged: this specific physical wall must remain solid. */
static void CheckRaisedRegression(void)
{
    for(u16 g=52;g<=53;g++)
    {
        assert(AtlasWorld_SetGeneration(g));
        AtlasTerrain_SetSeed(2928217779u);
        assert(AtlasPlan_Begin(2928217779u));while(!AtlasPlan_Step(256));
        u16 floor,sem=AtlasTiles_Describe(22959602,1489462,&floor);
        assert(sem==0x9610 && !AtlasVegetation_IsTree(floor));
        assert(AtlasTerrain_Tile(22959602,1489462)==0x37c5);
        // Preserve the exact meadow boulder once erroneously suppressed by
        // widening the theoretical clearance density for new crowns.
        assert(AtlasTerrain_Tile(2209552,5319895)==0x351f);
    }
}
int main(void)
{
    assert(AtlasWorld_SetGeneration(53));
    const u32 seeds[]={42,3833228140u,1704718496u};
    for(unsigned i=0;i<3;i++)
    {
        unsigned f=CheckField(seeds[i],ATLAS_FOREST);
        unsigned j=CheckField(seeds[i],ATLAS_JUNGLE);
        unsigned t=CheckField(seeds[i],ATLAS_TAIGA);
        assert(j>=f && f>=t);
    }
    // Continuous knot coordinates at the exact longitudinal wrap.
    for (s32 y=-80;y<80;y++)
    {
        int a=AtlasGrove53_Field(42,ATLAS_WORLD_WIDTH/5-1,y);
        int b=AtlasGrove53_Field(42,0,y);
        assert(a-b<=32 && b-a<=32);
    }
    unsigned glades=CheckNatural(42);
    glades+=CheckNatural(2928217779u);
    glades+=CheckNatural(1571784640u);
    assert(glades);
    CheckRaisedRegression();
    puts("PASS generation53 coherent stands, glades, protected whole crowns, clearance, seam, lanes and real streamed GEO");
}
