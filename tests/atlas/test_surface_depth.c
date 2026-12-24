/* Independent geometric assertions for the camera-only surface depth renderer.
 * Include stream internals only to synthesize ready/stale/frontier states;
 * the real terrain cases below use the ordinary planner and stream API. */
#include "../../src/atlas_stream.c"
#include "atlas_surface_depth.h"
#include <assert.h>
#include <limits.h>
#include <stdio.h>
#include <stdlib.h>

static const int dx[8]={0,1,0,-1,1,1,-1,-1},dy[8]={-1,0,1,0,-1,1,1,-1};
static const unsigned vbits[4]={1,1,4,4},hbits[4]={8,2,8,2},dbits[4]={128,16,64,32};
static u16 map[35*34],unchanged[35*34],savedEntries[SIDE*SIDE],savedSemantics[SIDE*SIDE];
static u8 savedAccent[sizeof(sAccent)];
static unsigned counts[4],transitionCases;

static unsigned RefClass(unsigned distance)
{
    return !distance?0:distance<=2?1:distance<=5?2:3;
}
static unsigned Cheb(int a,int b)
{
    unsigned x=abs(a),y=abs(b);
    return x>y?x:y;
}
static unsigned RefLower(unsigned radius,int x,int y)
{
    if ((radius!=3 && radius!=6) || Cheb(x,y)!=radius)return 0;
    unsigned result=0;
    for(unsigned i=0;i<8;i++)
        if(Cheb(x-dx[i],y-dy[i])<radius)result|=1u<<i;
    return result;
}
static void RefWords(unsigned tier,unsigned mask,u16 out[4])
{
    static const unsigned base[4][4]={{0,0,0,0},{448,449,449,448},{454,455,455,454},{456,457,457,456}};
    for(unsigned q=0;q<4;q++)
    {
        unsigned digit=base[tier][q];
        unsigned v=(mask&vbits[q])!=0,h=(mask&hbits[q])!=0,d=(mask&dbits[q])!=0;
        if(tier>=2 && (v||h||d))
        {
            // Directional cardinal contacts take precedence over diagonal.
            unsigned shape=v&&h?2:v?0:h?1:3;
            digit=gAtlasSurfaceDepthFirst+4*(tier-2)+shape;
            digit|=1024*(q%2)+2048*(q/2);
        }
        out[q]=16384|digit;
    }
}

static void CheckPure(void)
{
    unsigned maskTests=0;
    assert(gAtlasSurfaceDepthFirst>=950 && gAtlasSurfaceDepthFirst+8<=1024);
    for(unsigned d=0;d<=65535;d++)assert(AtlasSurfaceDepth_Class(d)==RefClass(d));
    assert(AtlasSurfaceDepth_Class(UINT_MAX)==ATLAS_SURFACE_DEPTH_BROAD);
    for(unsigned r=0;r<=9;r++)for(int y=-9;y<=9;y++)for(int x=-9;x<=9;x++)
    {
        assert(AtlasSurfaceDepth_LowerMask(r,x,y)==RefLower(r,x,y));maskTests++;
    }
    assert(!AtlasSurfaceDepth_LowerMask(3,INT_MIN,INT_MAX));
    assert(!AtlasSurfaceDepth_LowerMask(6,INT_MAX,INT_MIN));
    for(unsigned tier=1;tier<=3;tier++)for(unsigned mask=0;mask<256;mask++)
    {
        u16 expected[4],actual[4];
        RefWords(tier,mask,expected);
        assert(AtlasSurfaceDepth_Words(tier,mask,gAtlasSurfaceDepthFirst,actual));
        assert(!memcmp(expected,actual,sizeof(actual)));maskTests++;
    }
    u16 out[4]={1,2,3,4},original[4]={1,2,3,4};
    assert(!AtlasSurfaceDepth_Words(0,255,gAtlasSurfaceDepthFirst,out));
    assert(!AtlasSurfaceDepth_Words(4,255,gAtlasSurfaceDepthFirst,out));
    assert(!AtlasSurfaceDepth_Words(2,255,511,out));
    assert(!AtlasSurfaceDepth_Words(2,255,1017,out));
    assert(!AtlasSurfaceDepth_Words(2,255,gAtlasSurfaceDepthFirst,NULL));
    assert(!memcmp(out,original,sizeof(out)));
    printf("PASS 65537 depth classes and %u independent threshold/motif/mask cases\n",maskTests);
}

static void SyntheticBind(s32 origin)
{
    AtlasStream_Reset();
    gAtlasPlanReady=FALSE;
    sActive=TRUE;sMap=map;sMapX=origin-17;sMapY=-17;sCenterX=origin;sCenterY=0;
    sX=origin-HALF;sY=-HALF;sPX=sPY=0;
    sLeft=sX;sRight=sX+SIDE;sTop=sY;sBottom=sY+SIDE;sEdge=4;sAt=0;
    for(unsigned i=0;i<SIDE*SIDE;i++)
    {
        sEntries[i]=SAMPLED|READY|0x3400|746;
        sSemantics[i]=(121<<8)|ATLAS_SEA;
    }
    for(unsigned i=0;i<35*34;i++)map[i]=0x3400|746;
}
static void SyntheticCell(int x,int y,u16 entry,u16 sem,bool8 ready)
{
    s32 index=Index(sMapX+x,sMapY+y);
    assert(index>=0);
    sEntries[index]=(ready?READY|SAMPLED:SAMPLED)|entry;
    sSemantics[index]=sem;
    if((unsigned)x<35 && (unsigned)y<34)map[y*35+x]=ready?entry:0x3401;
}

static unsigned ClassAt(int x,int y)
{
    if(x<0||x>=35||y<0||y>=34||!AtlasSwim_Water(map[y*35+x])
       || AtlasStream_Ford(map,x,y,NULL))return 0;
    unsigned depth=6;
    for(int j=-5;j<=5;j++)for(int i=-5;i<=5;i++)
    {
        int nx=x+i,ny=y+j;
        unsigned distance=Cheb(i,j);
        if((nx<0||nx>=35||ny<0||ny>=34||!AtlasSwim_Water(map[ny*35+nx]))
           && distance<depth)depth=distance;
    }
    return RefClass(depth);
}

static void CheckPixelWords(unsigned x,unsigned y)
{
    u16 actual[4]={0xffff,0xffff,0xffff,0xffff},expected[4];
    unsigned tier=ClassAt(x,y);
    bool8 shown=AtlasStream_SurfaceWater(map,x,y,actual);
    assert(shown==!!tier);counts[tier]++;
    if(!tier)return;
    unsigned lower=0;
    for(unsigned i=0;i<8;i++)
        if(ClassAt((int)x+dx[i],(int)y+dy[i])<tier) lower|=1u<<i;
    RefWords(tier,lower,expected);
    if(memcmp(actual,expected,sizeof(actual)))
    {
        fprintf(stderr,"surface tier=%u mask=%02x local=(%u,%u) world=(%d,%d) actual=%04x/%04x/%04x/%04x expected=%04x/%04x/%04x/%04x\n",
            tier,lower,x,y,sMapX+x,sMapY+y,actual[0],actual[1],actual[2],actual[3],expected[0],expected[1],expected[2],expected[3]);
    }
    assert(!memcmp(actual,expected,sizeof(actual)));
    transitionCases+=(tier>=2 && lower!=0);
}

static void NegativeBindings(void)
{
    u16 out[4]={1,2,3,4},original[4]={1,2,3,4};
    assert(!AtlasStream_SurfaceWater(NULL,17,17,out));
    assert(!AtlasStream_SurfaceWater(map+1,17,17,out));
    assert(!AtlasStream_SurfaceWater(map,-1,17,out));
    assert(!AtlasStream_SurfaceWater(map,17,34,out));
    assert(!AtlasStream_SurfaceWater(map,INT_MIN,INT_MAX,out));
    assert(!AtlasStream_SurfaceWater(map,17,17,NULL));
    map[17*35+17]^=0x400;
    assert(!AtlasStream_SurfaceWater(map,17,17,out));
    map[17*35+17]^=0x400;
    s32 i=Index(sMapX+17,sMapY+17);
    u16 old=sEntries[i];sEntries[i]&=~READY;
    assert(!AtlasStream_SurfaceWater(map,17,17,out));
    sEntries[i]=old;
    assert(!memcmp(out,original,sizeof(out)));
}

static void SyntheticMasks(void)
{
    assert(AtlasWorld_SetGeneration(34));
    const s32 origins[]={100,0,ATLAS_WORLD_WIDTH,ATLAS_WORLD_WIDTH-1};
    for(unsigned variant=0;variant<sizeof(origins)/sizeof(*origins);variant++)
    {
        SyntheticBind(origins[variant]);
        sPX=(variant*16)%SIDE;sPY=(variant*23)%SIDE;
        NegativeBindings();
        for(int y=-7;y<=7;y++)for(int x=-7;x<=7;x++)
        {
            if(!x&&!y)continue;
            // Treat ready dry bank vs pending sample exactly the same way
            // for painting. No later generated data is invented at the edge.
            for(unsigned pending=0;pending<2;pending++)
            {
                int sx=x+17,sy=y+17;
                SyntheticCell(sx,sy,0x3000|888,(150<<8)|ATLAS_DRY,!pending);
                CheckPixelWords(17,17);
                SyntheticCell(sx,sy,0x3400|746,(121<<8)|ATLAS_SEA,TRUE);
            }
        }
        SyntheticCell(17,17,0x3400|ATLAS_ICE_SEA,(121<<8)|ATLAS_SEA,TRUE);
        CheckPixelWords(17,17);
        SyntheticCell(17,17,0x3400|ATLAS_FALL_FIRST,(121<<8)|ATLAS_RIVER,TRUE);
        CheckPixelWords(17,17);
        SyntheticCell(17,17,0x3000|888,(150<<8)|ATLAS_DRY,TRUE);
        CheckPixelWords(17,17);
        SyntheticCell(17,17,0x3400|746,(121<<8)|ATLAS_SEA,TRUE);
        // Fully wet corner of the backup-grid still has a deep ready apron.
        u16 edge[4];assert(AtlasStream_SurfaceWater(map,0,0,edge));
        u16 expected[4];RefWords(3,0,expected);
        assert(!memcmp(edge,expected,sizeof(edge)));
        AtlasStream_Reset();assert(!AtlasStream_SurfaceWater(map,17,17,edge));
    }
}

static void SyntheticFords(void)
{
    assert(AtlasWorld_SetGeneration(34));
    gAtlasWorldSeed=7;
    for(unsigned width=3;width<=7;width+=2)
    {
        SyntheticBind(0);
        unsigned first=17-width/2,last=first+width-1;
        for(int y=-7;y<42;y++)for(int x=-7;x<42;x++)
        {
            bool8 water=x>=(int)first && x<=(int)last;
            SyntheticCell(x,y,water?0x3400|558:0x3000|888,
                          water?(121<<8)|ATLAS_RIVER:(150<<8)|ATLAS_DRY,TRUE);
        }
        int row=17+AtlasFord_Row(0);
        for(unsigned x=first;x<=last;x++)
        {
            assert(AtlasStream_Ford(map,x,row,NULL));
            assert(!AtlasStream_Depth(map,x,row));
            CheckPixelWords(x,row); // physical role wet; the ford overlay owns it
        }
        for(int y=row-1;y<=row+1;y+=2)
        for(unsigned x=first;x<=last;x++) CheckPixelWords(x,y);
    }
    puts("PASS synthetic complete ford spans excluded from depth; adjacent water feathers toward the shallower ford row");
}

// Frozen original ReadyEntry square-perimeter oracle against the new
// preindexed traversal across rotated ring storage. Include apron positions
// and a mix of ready dry, ready wet, and pending wet/dry placeholders.
static bool8 RefRing(int x,int y,unsigned radius)
{
    int r=radius;
    for(int d=-r;d<r;d++)
        if(!AtlasSwim_Water(ReadyEntry(x+d,y-r))
         || !AtlasSwim_Water(ReadyEntry(x+r,y+d))
         || !AtlasSwim_Water(ReadyEntry(x-d,y+r))
         || !AtlasSwim_Water(ReadyEntry(x-r,y-d)))return FALSE;
    return TRUE;
}
static void CheckRotatedRings(void)
{
    unsigned comparisons=0;
    u32 random=0x9af8d46u;
    for(unsigned wrap=0;wrap<7;wrap++)
    for(unsigned density=0;density<4;density++)
    {
        SyntheticBind(wrap%2?0:ATLAS_WORLD_WIDTH);
        sPX=(wrap*8)%SIDE;sPY=(wrap*13)%SIDE;
        for(unsigned i=0;i<SIDE*SIDE;i++)
        {
            random^=random<<13;random^=random>>17;random^=random<<5;
            if(density && (random&127)<(density==1?1:density==2?8:64))
                sEntries[i]=(random&256?SAMPLED|READY|0x3000|888:SAMPLED|0x3400|746);
        }
        for(int y=-3;y<37;y++)for(int x=-3;x<38;x++)for(unsigned r=1;r<=6;r++)
        {
            assert(DepthRingWet(x,y,r)==RefRing(x,y,r));
            comparisons++;
        }
    }
    printf("PASS %u original wet-ring comparisons on wrapped/apron/ready/pending storage\n",comparisons);
}

static void ActualSites(void)
{
    assert(AtlasWorld_SetGeneration(34));
    assert(AtlasPlan_Begin(3833228140u));while(!AtlasPlan_Step(256)){}
    const s32 sites[][2]={{29217219,-4681557},{6731316,260424},{52143,-9949457},{0,212940},{ATLAS_WORLD_WIDTH-1,212940}};
    for(unsigned k=0;k<sizeof(sites)/sizeof(*sites);k++)
    {
        AtlasStream_Reset();
        assert(AtlasStream_Load(map,AtlasTerrain_FloorDiv(sites[k][0],20),AtlasTerrain_FloorDiv(sites[k][1],20)));
        memcpy(unchanged,map,sizeof(map));memcpy(savedEntries,sEntries,sizeof(sEntries));
        memcpy(savedSemantics,sSemantics,sizeof(sSemantics));memcpy(savedAccent,sAccent,sizeof(sAccent));
        u32 hits=gAtlasCacheHits,misses=gAtlasCacheMisses,waits=gAtlasStreamWaits;
        u8 edge=sEdge;u16 at=sAt;
        for(unsigned y=7;y<27;y++)for(unsigned x=7;x<27;x++)CheckPixelWords(x,y);
        assert(!memcmp(unchanged,map,sizeof(map)) && !memcmp(savedEntries,sEntries,sizeof(sEntries))
            && !memcmp(savedSemantics,sSemantics,sizeof(sSemantics)) && !memcmp(savedAccent,sAccent,sizeof(sAccent)));
        assert(hits==gAtlasCacheHits && misses==gAtlasCacheMisses && waits==gAtlasStreamWaits && edge==sEdge && at==sAt);
    }
    // Re-load an equivalent seam coordinate as a canonical cold world and
    // shifted cold world. Overlay identity is stable, no hash from local X.
    u16 before[400][4];bool8 visible[400];
    for(unsigned replay=0;replay<2;replay++)
    {
        AtlasStream_Reset();assert(AtlasStream_Load(map,replay?ATLAS_WORLD_WIDTH/20:0,10647));
        for(unsigned y=7;y<27;y++)for(unsigned x=7;x<27;x++)
        {
            unsigned i=(y-7)*20+x-7;
            u16 out[4];bool8 selected=AtlasStream_SurfaceWater(map,x,y,out);
            if(!replay){visible[i]=selected;if(selected)memcpy(before[i],out,sizeof(out));}
            else {assert(visible[i]==selected);if(selected)assert(!memcmp(before[i],out,sizeof(out)));}
        }
    }
}

int main(void)
{
    CheckPure();SyntheticMasks();SyntheticFords();CheckRotatedRings();ActualSites();
    assert(counts[0]&&counts[1]&&counts[2]&&counts[3]&&transitionCases);
    printf("PASS actual/synthetic depth overlay words, ready-ring seam/edge, dry/ice/fall/stale/refusal and zero cache/map writes: none=%u shallow=%u open=%u broad=%u transition=%u\n",
           counts[0],counts[1],counts[2],counts[3],transitionCases);
}
