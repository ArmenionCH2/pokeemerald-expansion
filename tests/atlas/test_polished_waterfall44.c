/* Generation 44 needs physical evidence: art alone cannot establish a pool,
 * a natural connected low shelf or a usable walking route. Reuse the
 * independently implemented generation43 physical-scene and route helpers;
 * the historical contract's own main remains separately run. It includes
 * "../../src/atlas_stream.c" for direct ready-ring inspection. */
#define main HistoricalWaterfall43Contract
#include "test_elevated_waterfall43.c"
#undef main

static const struct {u32 seed;s32 x,y;u32 hash;} frozen43[]={
    {2928217779u,27546586,-124463,0x01d178f2u},
    {1571784640u,4183147,1128335,0xbd21f67bu},
    {42,22545739,-468048,0x0b825570u},
    {4220706268u,27966772,-222576,0x0b949217u},
    {0,12946039,-115917,0xb9ebaf74u},
    {1704718496u,36734548,23570,0xf9bc6fd5u},
};
static void Freeze43(void)
{
    /* Independently captured from the clean released 85acc984, including
     * a larger witness than the screen: original walls, pool, ford, ramp,
     * adjacent ground and both unchanged ends (10,086 physical tiles). */
    for(unsigned i=0;i<sizeof(frozen43)/sizeof(*frozen43);i++){
        Start(frozen43[i].seed,43);
        u32 h=2166136261u;
        for(int dy=-20;dy<=20;dy++)for(int dx=-20;dx<=20;dx++){
            s32 x=frozen43[i].x+dx,y=frozen43[i].y+dy;
            struct AtlasCell c;u16 floor=0;
            AtlasTerrain_Sample(x,y,&c);u16 t=AtlasTerrain_Tile(x,y),s=AtlasTiles_Describe(x,y,&floor);
            h=MixReceipt(h,c.elevation|((u32)c.landform<<8)|((u32)c.waterform<<16));
            h=MixReceipt(h,t);h=MixReceipt(h,s);h=MixReceipt(h,floor);
            h=MixReceipt(h,AtlasFord_At(x,y));
        }
        assert(h==frozen43[i].hash);
    }
}
static bool8 IsLowerPoolSwim(s32 x,s32 y,unsigned *depth)
{
    s32 lx=x-sMapX,ly=y-sMapY;
    u16 entry,semantic,floor;struct AtlasCell c;
    AtlasTerrain_Sample(x,y,&c);
    if(c.waterform!=ATLAS_RIVER)return FALSE;
    assert(AtlasStream_ReadLocalSemantics(sceneMap,lx,ly,&entry,&semantic));
    assert(entry==AtlasTerrain_Tile(x,y) && semantic==AtlasTiles_Describe(x,y,&floor));
    assert(AtlasStream_Swimmable(sceneMap,lx,ly));
    assert(!AtlasStream_HydraulicRole(sceneMap,lx,ly));
    assert(AtlasHydraulic_Code(semantic)==ATLAS_HYDRAULIC_PLUNGE_POOL || AtlasHydraulic_Code(semantic)==ATLAS_HYDRAULIC_SMALL_FOOT);
    assert(!AtlasStream_Ford(sceneMap,lx,ly,NULL) && !AtlasFord_At(x,y));
    unsigned d=AtlasStream_Depth(sceneMap,lx,ly);assert(d);
    if(d>*depth)*depth=d;
    return TRUE;
}
static unsigned WidthAtRow(const struct AtlasSmallFall *f,const struct AtlasGorge *g,int row,s32 *left,s32 *right)
{
    s32 y=f->y+row;
    s32 axis=g->ax+(s64)(g->bx-g->ax)*(y-g->ay)/(g->by-g->ay);
    unsigned wet=0;*left=axis+20;*right=axis-20;
    for(s32 x=axis-16;x<=axis+16;x++){
        struct AtlasCell c;AtlasTerrain_Sample(x,y,&c);
        if(c.waterform==ATLAS_RIVER){wet++;if(x<*left)*left=x;if(x>*right)*right=x;}
    }
    // No holes, independently of the declared pool or art dimensions.
    assert(wet && (s32)wet==*right-*left+1);
    return wet;
}
static void Verify44Geometry(const struct AtlasSmallFall *f,const struct AtlasGorge *g)
{
    s32 previousLeft=0,previousRight=0;
    unsigned width=0,changes=0,extraWet=0;
    for(int row=-24;row<=f->rows+24;row++){
        s32 left,right;
        unsigned wet=WidthAtRow(f,g,row,&left,&right);
        if(row> -24){
            assert(previousRight>=left && previousLeft<=right);
            if(row>=f->rows && row<=f->rows+11){
                // Each boundary follows adjacent raster cells, not a
                // one-row square widening or isolated basin.
                assert(abs(left-previousLeft)<=2 && abs(right-previousRight)<=2);
                changes+=(left!=previousLeft || right!=previousRight);
            }
        }
        previousLeft=left;previousRight=right;
        if(row>f->rows && row<=f->rows+10){
            if(wet>width)width=wet;
            if(wet>f->width)extraWet+=wet-f->width;
        }
        if(row<=-12 || row>=f->rows+11){
            for(s32 x=left;x<=right;x++)assert(InSourceRiver(g,x,f->y+row));
            assert(!InSourceRiver(g,left-1,f->y+row));
            assert(!InSourceRiver(g,right+1,f->y+row));
        }
    }
    assert(width>=f->width+3u && extraWet>=12 && changes>=4);
    // Recenter the ready ring on the pool to support native depth and
    // collision checks across the complete broadened footprint.
    s32 cx=AtlasTerrain_FloorDiv(f->x,20),cy=AtlasTerrain_FloorDiv(f->y+f->rows+5,20);
    AtlasStream_Reset();assert(AtlasStream_Load(sceneMap,cx,cy));
    unsigned deepest=0,pool=0;
    for(int row=f->rows;row<=f->rows+10;row++){
        s32 lo,hi;WidthAtRow(f,g,row,&lo,&hi);
        for(s32 x=lo;x<=hi;x++){assert(IsLowerPoolSwim(x,f->y+row,&deepest));pool++;}
    }
    assert(deepest>=3);
    // Quantify how irregular the actual dry bench widths are downstream,
    // not variation in the cliff sprite itself.
    unsigned benchMin=255,benchMax=0,benchChanges=0,benchSamples=0;
    for(int side=0;side<2;side++){
        unsigned prior=0;
        s32 priorLo=0,priorHi=0;
        for(int row=f->rows;row<=f->rows+10;row++){
            s32 lo,hi;WidthAtRow(f,g,row,&lo,&hi);
            unsigned bench=0;int dir=side?1:-1;
            for(int k=1;k<=12;k++){
                struct AtlasCell c;AtlasTerrain_Sample((side?hi:lo)+dir*k,f->y+row,&c);
                if(c.waterform || (AtlasTerrain_Tile((side?hi:lo)+dir*k,f->y+row)&0xc00))break;
                bench++;
            }
            if(side+1==g->rampSide){
                /* The lower shelf actually connects to the ramp bank.
                 * At pool margins the wet outline may shift sideways,
                 * but adjacent walking intervals must still overlap;
                 * a painted straight or abrupt shelf endpoint cannot
                 * satisfy this local passage proof. */
                s32 begin=side?hi+1:lo-(s32)bench;
                s32 end=side?hi+(s32)bench:lo-1;
                assert(bench>=2);
                if(row>f->rows)assert(priorHi>=begin && priorLo<=end);
                priorLo=begin;priorHi=end;
            }
            if(bench<benchMin)benchMin=bench;
            if(bench>benchMax)benchMax=bench;
            if(prior!=bench)benchChanges++;
            prior=bench;benchSamples++;
        }
    }
    assert(benchMax>benchMin && benchChanges>2);
    printf("  pool %u tiles; width=%u (curtain=%u); depth=%u; variable dry flanks %u..%u tiles across %u rows; %u width changes\n",pool,width,f->width,deepest,benchMin,benchMax,benchSamples,benchChanges);
}
static void Inspect44(s32 x,s32 y)
{
    struct AtlasSmallFall f={0};struct AtlasGorge g={0};bool8 found=FALSE;
    for(int dy=-5;dy<=4&&!found;dy++)for(int dx=-7;dx<=7&&!found;dx++){
        s32 wx=x+dx,wy=y+dy;struct AtlasCell c;AtlasTerrain_Sample(wx,wy,&c);
        if(c.landform!=ATLAS_SMALL_FALL_LIP)continue;
        WarmAt(wx,wy);
        for(unsigned i=0;i<AtlasWater_SmallFallCandidates(wx,wy);i++){
            if(!AtlasWater_SmallFallProbe(wx,wy,i,&f)||f.x!=wx||f.y!=wy)continue;
            assert(AtlasWater_GorgeProbe(wx,wy,i,&g));found=TRUE;break;
        }
    }
    assert(found && f.width>=3 && f.width<=4 && f.rows>=3 && f.rows<=4);
    /* Identical naturally selected lip across both released visual epochs,
     * not a prettier but unrelated replacement site. */
    for(unsigned i=0;i<sizeof(frozen43)/sizeof(*frozen43);i++)
        if(frozen43[i].seed==gAtlasWorldSeed)
            assert(f.x==frozen43[i].x && f.y==frozen43[i].y);
    s32 left=f.x-f.width/2,right=left+f.width-1;
    // Actual camera frame (no falsely peaceful collision-free landing).
    assert(left-1>=x-7 && right+1<=x+7 && f.y>=y-5 && f.y+f.rows+1<=y+4);
    for(int row=0;row<f.rows;row++)for(s32 wx=left-1;wx<=right+1;wx++){
        struct AtlasCell c;AtlasTerrain_Sample(wx,f.y+row,&c);
        u16 t=AtlasTerrain_Tile(wx,f.y+row);
        if(wx==left-1 || wx==right+1){
            assert(!c.waterform && (t&0xc00) && AtlasTiles_IsCliff(t&1023));
        }else assert(c.waterform==ATLAS_RIVER && (t&0xc00)
            && c.elevation==f.top-row && c.landform==(row?ATLAS_SMALL_FALL_FACE:ATLAS_SMALL_FALL_LIP));
    }
    printf("GEO44 seed=%u landing=(%d,%d) lip=(%d,%d)\n",gAtlasWorldSeed,x,y,f.x,f.y);
    Verify44Geometry(&f,&g);
    ReadPhysicalSquare(x,y);unsigned climb=WalkOut();
    assert(climb && climb<=35);
    printf("  real uphill route %u cardinal steps\n",climb);
}
int main(void)
{
    setbuf(stdout,NULL);Freeze43();
    unsigned found=0;
    for(unsigned i=0;i<sizeof(frozen43)/sizeof(*frozen43);i++){
        Start(frozen43[i].seed,44);
        AtlasGeo_Begin(ATLAS_GEO_ELEVATED_WATERFALL);
        unsigned steps=0;while(!AtlasGeo_Step())assert(++steps<ATLAS_GEO_SEARCH_STEPS);
        printf("Gen44 search seed=%u status=%u steps=%u\n",frozen43[i].seed,gAtlasGeoStatus,steps+1);
        assert(gAtlasGeoStatus==1 && gAtlasGeoResult.type==ATLAS_GEO_ELEVATED_WATERFALL);
        Inspect44(gAtlasGeoResult.x,gAtlasGeoResult.y);found++;
    }
    assert(found==sizeof(frozen43)/sizeof(*frozen43));
    printf("PASS %u polished waterfalls with real ponds, variable physical flanks, old endpoints, walk-out route and frozen Gen43 history\n",found);
}
