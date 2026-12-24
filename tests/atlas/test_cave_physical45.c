/* Native physical cave support: no injected layouts. Observe the same
 * seven real mountain areas in frozen Gen44 and Gen45, including
 * unqualified mouths, raw/READY equivalence, full chunk and warm seams. */
#include "../../src/atlas_stream.c"
#include "atlas_cave_art.h"
#include <assert.h>
#include <stdio.h>

enum { W=35,H=34,COUNT=W*H };
static u16 map[COUNT],old[COUNT],sem44[COUNT];
static unsigned admitted,rejected,backs,roofs,crowns,sampled,steps;
static const struct {u32 seed;s32 x,y;} sites[]={
    {2928217779u,2087191,3191946},
    {1571784640u,2922085,3617562},
    {42u,35900490,3617523},
    {4220706268u,11271046,3191976},
    {3833228140u,22959595,3191934},
    {0u,25046842,3617516},
    {1704718496u,21289780,3191934},
};
static void Start(u32 seed,unsigned gen)
{
    assert(AtlasWorld_SetGeneration(gen) && AtlasPlan_Begin(seed));
    while(!AtlasPlan_Step(256)){}
    AtlasStream_Reset();
}
static void CheckMouth(s32 x,s32 y,u16 tile)
{
    if((tile&1023)!=ATLAS_CAVE_MOUTH)return;
    assert(tile&0xc00);
    for(int side=-1;side<=1;side+=2)
    {
        u16 j=AtlasTerrain_Tile(x+side,y);
        assert((j&0xc00) && AtlasTiles_IsCliff(j&1023));
    }
    u16 halo[25],jambs[2]={0},ready[2],floor;
    for(unsigned i=0;i<25;i++)
    {
        halo[i]=AtlasTiles_Describe(x+(int)(i%5)-2,y+(int)(i/5)-2,&floor);
        if(i==11)jambs[0]=floor;
        if(i==13)jambs[1]=floor;
    }
    ready[0]=AtlasTerrain_Tile(x-1,y);ready[1]=AtlasTerrain_Tile(x+1,y);
    for(unsigned status=0;status<4;status++)
    {
        u16 side[2]={status&1?ready[0]:jambs[0],status&2?ready[1]:jambs[1]};
        assert(AtlasCaveArt_Frame45(x,y,halo,side,status));
    }
    u16 above=halo[7],center=halo[12];
    assert(!(above&3) && ((above>>4)&7)>=((center>>4)&7));
    assert(!(halo[17]&3) && !(AtlasTerrain_Tile(x,y+1)&0xc00));
    backs++;
}
static void CheckPromotedCrown(s32 lx,s32 ly,int i,int j,u16 tile)
{
    unsigned k=j*W+i;
    assert(tile==AtlasCaveArt_CrownEntry45() && !(old[k]&0xc00));
    assert((map[k+W]&1023)==ATLAS_CAVE_MOUTH);
    assert((sem44[k]&0x83)==0 && ((sem44[k]>>4)&7)>0);
    assert(AtlasTerrain_Tile(lx+i,ly+j+1)==map[k+W]);
    // Independent cardinal graph on actual old and new native tiles, not
    // merely a rerun of the semantic admission helper. Retain all original
    // open north/east/west routes as one connected bypass around the crown.
    static const int off[]={-W,-W+1,1,W+1,W,W-1,-1,-W-1};
    unsigned open=0,routes=0,connected=1;
    for(unsigned a=0;a<8;a++){
        unsigned n=(int)k+off[a];
        if(!(old[n]&0xc00) && (a==0 || a==2 || a==6))routes|=1u<<a;
        if(!(map[n]&0xc00) && !(sem44[n]&3))open|=1u<<a;
    }
    assert((routes&1) && (routes&(routes-1)));
    for(unsigned sweep=0;sweep<8;sweep++)
        for(unsigned a=0;a<8;a++){
            unsigned b=(a+1)&7;
            unsigned na=(int)k+off[a],nb=(int)k+off[b];
            unsigned ha=sem44[na]>>8,hb=sem44[nb]>>8;
            if(!(open&(1u<<a)) || !(open&(1u<<b)) || ha>hb+4 || hb>ha+4)continue;
            if(connected&(1u<<a))connected|=1u<<b;
            if(connected&(1u<<b))connected|=1u<<a;
        }
    assert((connected&routes)==routes);
    crowns++;
}
static void Observe(const u16 expected[COUNT],s32 lx,s32 ly,bool8 compare)
{
    for(int j=2;j<H-2;j++)
    {
        u16 direct[W],floor;
        AtlasTiles_FillRow(direct,lx,ly+j,W);
        for(int i=2;i<W-2;i++)
        {
            unsigned k=j*W+i;u16 t,s;
            assert(AtlasStream_ReadLocalSemantics(map,i,j,&t,&s));
            assert(t==direct[i] && t==AtlasTerrain_Tile(lx+i,ly+j));
            assert(s==AtlasTiles_Describe(lx+i,ly+j,&floor));
            assert(t==AtlasTerrain_Tile(lx+i-ATLAS_WORLD_WIDTH,ly+j));
            sampled++;
            if(compare)
            {
                assert(s==sem44[k]);
                /* Only a proven native crown may add one physical solid.
                 * No other new blocked or opened cell is accepted. */
                if((t&0xc00)!=(expected[k]&0xc00))
                    CheckPromotedCrown(lx,ly,i,j,t);
                if((expected[k]&1023)==ATLAS_CAVE_MOUTH && (t&1023)!=ATLAS_CAVE_MOUTH)
                {assert(AtlasTiles_IsCliff(t&1023));rejected++;}
            }
            if((t&1023)==ATLAS_CAVE_MOUTH)
            {
                assert(!compare || (expected[k]&1023)==ATLAS_CAVE_MOUTH);
                CheckMouth(lx+i,ly+j,t);admitted++;
                if(AtlasStream_CaveRoof45(map,i,j))
                {
                    u16 roof;assert(AtlasStream_ReadLocalSemantics(map,i,j-1,&roof,&s));
                    assert((roof&0xc00) && AtlasTiles_IsCliff(roof&1023));roofs++;
                }
            }
        }
    }
}
static void Warm(s32 x,s32 y)
{
    /* Move the streaming camera along a real mountain coordinate strip.
     * This is a frontier scheduling contract, not a claim of traversal
     * through every intermediate solid obstacle. */
    s32 cx=AtlasTerrain_FloorDiv(x-24,20),cy=AtlasTerrain_FloorDiv(y,20);
    AtlasStream_Reset();assert(AtlasStream_Load(map,cx,cy));
    for(s32 wx=x-24;wx<=x+24;wx++)
    {
        s32 next=AtlasTerrain_FloorDiv(wx,20);
        for(unsigned f=0;f<16;f++)AtlasStream_Tick(next,cy,wx-next*20,y-cy*20);
        if(next!=cx){cx=next;assert(AtlasStream_Load(map,cx,cy));}
        for(int dy=-2;dy<=2;dy++)for(int dx=-2;dx<=2;dx++)
        {
            s32 mx=wx-cx*20+7+dx,my=y-cy*20+7+dy;u16 t,s,floor;
            assert(AtlasStream_ReadLocalSemantics(map,mx,my,&t,&s));
            assert(t==AtlasTerrain_Tile(wx+dx,y+dy) && s==AtlasTiles_Describe(wx+dx,y+dy,&floor));
        }
        if(wx!=x-24)steps++;
    }
}
int main(void)
{
    for(unsigned site=0;site<sizeof(sites)/sizeof(*sites);site++)
    {
        s32 x=sites[site].x,y=sites[site].y,cx=AtlasTerrain_FloorDiv(x,20),cy=AtlasTerrain_FloorDiv(y,20);
        s32 lx=cx*20-7,ly=cy*20-7;
        Start(sites[site].seed,44);assert(AtlasStream_Load(map,cx,cy));
        for(int j=0;j<H;j++)for(int i=0;i<W;i++)
        {
            unsigned k=j*W+i;old[k]=AtlasTerrain_Tile(lx+i,ly+j);
            u16 floor;sem44[k]=AtlasTiles_Describe(lx+i,ly+j,&floor);
        }
        Start(sites[site].seed,45);assert(AtlasStream_Load(map,cx,cy));
        assert((AtlasTerrain_Tile(x,y)&1023)==ATLAS_CAVE_MOUTH);
        Observe(old,lx,ly,TRUE);
        Warm(x,y+2);
    }
    assert(admitted && rejected && backs==admitted && roofs && crowns);
    printf("PASS %u native cave mouths, %u rejected isolated old mouths, %u true solid roofs (%u safe new crowns); %u geometry/flags and %u warm steps\n",admitted,rejected,roofs,crowns,sampled,steps);
}
