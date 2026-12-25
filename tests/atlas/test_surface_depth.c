/* Independent geometric assertions for the camera-only surface depth renderer.
 * Include stream internals only to synthesize ready/stale/frontier states;
 * the real terrain cases below use the ordinary planner and stream API. */
#include "../../src/atlas_stream.c"
#include "atlas_surface_depth.h"
#include "atlas_surface_depth50.h"
#include "atlas_geo.h"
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

/* Exact stock source words extracted from General metatiles.bin.
 * Cardinal, convex and diagonal entries are independent constants rather
 * than rebuilding the new formula. Atlas's own primary catalogue has
 * repurposed these IDs, so asserting against it would test the wrong art. */
static const struct { unsigned card,allowDiag; u16 open[4],broad[4]; } NativeDepthEdges50[]={
    {1,144,{0x41c0,0x41c1,0x41c7,0x41c6},{0x41c6,0x41c7,0x41c9,0x41c8}}, // 1BE / 199
    {2,48, {0x41c6,0x41c1,0x41c7,0x41c0},{0x41c8,0x41c7,0x41c9,0x41c6}}, // 1B5 / 179
    {4,96, {0x41c6,0x41c7,0x41c1,0x41c0},{0x41c8,0x41c9,0x41c7,0x41c6}}, // 1AE / 034
    {8,192,{0x41c0,0x41c7,0x41c1,0x41c6},{0x41c6,0x41c9,0x41c7,0x41c8}}, // 1B7 / 178
    {3,176,{0x41c0,0x41c1,0x41c7,0x41c0},{0}}, // 1A3
    {6,112,{0x41c6,0x41c1,0x41c1,0x41c0},{0}}, // 19B
    {12,224,{0x41c0,0x41c7,0x41c1,0x41c0},{0}}, // 19C
    {9,208,{0x41c0,0x41c1,0x41c1,0x41c6},{0}}, // 1A4
};
static const struct { unsigned mask; u16 words[4]; } NativeDepthNotches50[]={
    {128,{0x41c5,0x41c7,0x41c7,0x41c6}}, // 1BF
    {16,{0x41c6,0x41c4,0x41c7,0x41c6}}, // 1BD
    {64,{0x41c6,0x41c7,0x41c3,0x41c6}}, // 1AF
    {32,{0x41c6,0x41c7,0x41c7,0x41c2}}, // 1AD
};
static bool8 RefWords50(unsigned tier,unsigned mask,u16 out[4])
{
    if(tier>=2)for(unsigned i=0;i<sizeof(NativeDepthEdges50)/sizeof(NativeDepthEdges50[0]);i++)
    {
        const unsigned card=NativeDepthEdges50[i].card;
        const u16 *words=tier==2?NativeDepthEdges50[i].open:NativeDepthEdges50[i].broad;
        if((mask&15)==card && !(mask&240&~NativeDepthEdges50[i].allowDiag) && words[0])
        {
            memcpy(out,words,8);return TRUE;
        }
    }
    if(tier==2)for(unsigned i=0;i<sizeof(NativeDepthNotches50)/sizeof(NativeDepthNotches50[0]);i++)
    {
        if(mask==NativeDepthNotches50[i].mask)
        {
            memcpy(out,NativeDepthNotches50[i].words,8);return TRUE;
        }
    }
    RefWords(tier,mask,out);return FALSE;
}
static unsigned native50,legacy50;
static void CheckPure50(void)
{
    unsigned native=0,legacy=0;
    for(unsigned tier=1;tier<=3;tier++)for(unsigned mask=0;mask<256;mask++)
    {
        u16 expected[4],actual[4];
        bool8 stock=RefWords50(tier,mask,expected);
        assert(AtlasSurfaceDepth50_Words(tier,mask,gAtlasSurfaceDepthFirst,actual));
        assert(!memcmp(expected,actual,sizeof(actual)));
        if(stock)native++;else legacy++;
        for(unsigned q=0;q<4;q++)
        {
            assert((actual[q]>>12)==4);
            if(stock)assert((actual[q]&0xfff)>=448 && (actual[q]&0xfff)<=457);
        }
    }
    // 16 cardinal +32 convex +4 notch open masks and 16 broad edges.
    assert(native==68 && legacy==700);
    puts("PASS Gen50 768 depth masks: 68 exact native wordsets, 700 unsupported/legacy feather roles");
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
    if(AtlasWorld_Generation()>=50 && (sSemantics[Index(sMapX+x,sMapY+y)]&3)!=ATLAS_RIVER)
    {
        if(RefWords50(tier,lower,expected))native50++;
        else legacy50++;
    }
    else RefWords(tier,lower,expected);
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

static void SyntheticMasks(unsigned generation)
{
    assert(AtlasWorld_SetGeneration(generation));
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

// Same geography and physical depths from generation49, independently
// reproduced as gen50. These are actual first/second/fourth/fifth Coast
// and first Lake inspector landings in fixed native RTC seed 2928217779.
static void ActualSites50(void)
{
    const s32 coords[][2]={{25763878,1063970},{21540590,1489565},{2209543,5319920},{11408747,2340755},{12105989,2145778}};
    u16 priorDepth[400],priorEntries[400],priorSemantics[400],priorWords[400][4];
    bool8 priorSwim[400],priorDive[400],priorShown[400];
    unsigned changes=0,stockCases=0,complexCases=0;
    for(unsigned k=0;k<sizeof(coords)/sizeof(*coords);k++)
    {
        unsigned siteChanges=0,siteStock=0;
        for(unsigned gen=49;gen<=50;gen++)
        {
            assert(AtlasWorld_SetGeneration(gen) && AtlasPlan_Begin(2928217779u));
            while(!AtlasPlan_Step(256)){}
            AtlasStream_Reset();
            assert(AtlasStream_Load(map,AtlasTerrain_FloorDiv(coords[k][0],20),AtlasTerrain_FloorDiv(coords[k][1],20)));
            for(unsigned y=7;y<27;y++)for(unsigned x=7;x<27;x++)
            {
                unsigned i=(y-7)*20+x-7;
                s32 at=Index(sMapX+x,sMapY+y);assert(at>=0);
                u16 depth=AtlasStream_Depth(map,x,y),actual[4],expected[4];
                bool8 swim=AtlasStream_Swimmable(map,x,y),dive=AtlasStream_Diveable(map,x,y);
                bool8 shown=AtlasStream_SurfaceWater(map,x,y,actual);
                unsigned tier=RefClass(depth),mask=0;
                // The actual physical layer must be identical in both worlds.
                assert(shown==!!tier);
                if(gen==49)
                {
                    priorDepth[i]=depth;priorEntries[i]=map[y*35+x];priorSemantics[i]=sSemantics[at];
                    priorSwim[i]=swim;priorDive[i]=dive;priorShown[i]=shown;
                    if(shown)memcpy(priorWords[i],actual,8);
                }
                else
                {
                    assert(priorDepth[i]==depth && priorEntries[i]==map[y*35+x] && priorSemantics[i]==sSemantics[at]);
                    assert(priorSwim[i]==swim && priorDive[i]==dive && priorShown[i]==shown);
                }
                if(!shown)continue;
                for(unsigned n=0;n<8;n++)
                    if(RefClass(AtlasStream_Depth(map,(int)x+dx[n],(int)y+dy[n]))<tier)
                        mask|=1u<<n;
                bool8 stock=FALSE;
                if(gen>=50 && (sSemantics[at]&3)!=ATLAS_RIVER)
                    stock=RefWords50(tier,mask,expected);
                else RefWords(tier,mask,expected);
                assert(!memcmp(actual,expected,8));
                if(gen==50)
                {
                    if(stock)siteStock++,stockCases++;
                    else complexCases++;
                    bool8 changed=memcmp(actual,priorWords[i],8)!=0;
                    assert(changed==stock);
                    if(changed)siteChanges++,changes++;
                }
            }
        }
        printf("PASS paired native depth site (%d,%d): %u exact stock transitions, %u changed wordsets, 400 identical physical tile/depth/collision receipts\n",coords[k][0],coords[k][1],siteStock,siteChanges);
    }
    assert(changes && stockCases && complexCases);
    printf("PASS physical depth50 parity: %u changed native wordsets, %u legacy/unsupported wordsets, 2,000 identical physical receipts\n",changes,complexCases);
}

static void Traversal50(void)
{
    for(unsigned gen=49;gen<=50;gen++)
    {
        assert(AtlasWorld_SetGeneration(gen) && AtlasPlan_Begin(2928217779u));
        while(!AtlasPlan_Step(256)){}
        for(unsigned visit=1;visit<=5;visit++)
        {
            AtlasGeo_Begin(ATLAS_GEO_COAST);
            unsigned steps=0;while(!AtlasGeo_Step() && steps++<10000){}
            assert(gAtlasGeoStatus==1);
            if(visit<4)continue;
            const s32 wx=gAtlasGeoResult.x,wy=gAtlasGeoResult.y;
            assert(wx==(visit==4?11408747:12105989) && wy==(visit==4?2340755:2145778));
            AtlasStream_Reset();
            assert(AtlasStream_Load(map,AtlasTerrain_FloorDiv(wx,20),AtlasTerrain_FloorDiv(wy,20)));
            const s32 ox=visit==4?-1:0,oy=visit==5?-1:0;
            for(int step=0;step<=7;step++)
            {
                s32 x=wx-sMapX+step*ox,y=wy-sMapY+step*oy;
                assert(x>=7 && x<27 && y>=7 && y<27);
                unsigned depth=AtlasStream_Depth(map,x,y);
                assert(depth==(unsigned)(step<=4?0:step-4));
                assert(AtlasStream_Diveable(map,x,y)==(step==7));
                if(depth)assert(AtlasStream_Swimmable(map,x,y));
                else assert(!(map[y*35+x]&0xc00));
                if(step==7)
                {
                    u16 actual[4],expected[4];unsigned mask=0;
                    assert(AtlasStream_SurfaceWater(map,x,y,actual));
                    for(unsigned n=0;n<8;n++)
                        if(RefClass(AtlasStream_Depth(map,x+dx[n],y+dy[n]))<2)mask|=1u<<n;
                    if(gen==50) assert(RefWords50(2,mask,expected));
                    else RefWords(2,mask,expected);
                    assert(!memcmp(actual,expected,8));
                    printf("PASS Gen%u Coast visit%u actual seven %s steps 0,0,0,0,1,2,3, diveable and exact depth3 edge at (%d,%d)\n",gen,visit,visit==4?"west":"north",wx+7*ox,wy+7*oy);
                }
            }
        }
    }
}

int main(void)
{
    CheckPure();CheckPure50();SyntheticMasks(34);SyntheticMasks(50);SyntheticFords();CheckRotatedRings();ActualSites();ActualSites50();Traversal50();
    assert(native50 && legacy50);
    printf("PASS Gen50 ready-ring synthetic native %u and feather %u wordsets, stale/ice/rapid/dry unchanged\n",native50,legacy50);
    assert(counts[0]&&counts[1]&&counts[2]&&counts[3]&&transitionCases);
    printf("PASS actual/synthetic depth overlay words, ready-ring seam/edge, dry/ice/fall/stale/refusal and zero cache/map writes: none=%u shallow=%u open=%u broad=%u transition=%u\n",
           counts[0],counts[1],counts[2],counts[3],transitionCases);
}
