/* Gen46 seabed contract. Reuse the live-source ring and witness helpers
 * from the original test_underwater40.c (includes "../../src/atlas_stream.c").
 * Historical hashes below were captured from the immutable 181654ba
 * production tree, before the generation-46 implementation. They include
 * actual bed words, geometry descriptors, collision and passability,
 * rather than a same-build reference that could silently change. */
#define main Historical40Contract
#include "test_underwater40.c"
#undef main

static const u32 frozen45Beds[]={
    0x9a1a040du,0x54bf8ad1u,0x14b2ca45u,0xac2be851u,0x0a8d6b22u,
    0xcfcd0efdu,0x344721f6u,0xff338496u,0x94039d20u,0x7250a31cu,
    0xcfc2cf09u,0xc08abf01u,0x71d70060u,0xf7c01776u,0x20033f60u,
    0x7b161b1eu,0xedad4809u
};
_Static_assert(sizeof(frozen45Beds)/sizeof(*frozen45Beds)==sizeof(sites)/sizeof(*sites),
               "Gen45 fingerprints must cover all 17 actual sites");
/* Gen40–44 each had this same four-site aggregate in immutable 181654ba
 * (fresh river, warm shelf, deep basin and longitude seam). */
static const u32 frozenLegacySurface=0x8073773du,frozenLegacyBeds=0x27b30976u;
static unsigned actual46Features[6],actual46Solids,actual46Open,actual46Shallows,actual46Rejected,actual46ConnectedParcels;
static unsigned pure46Features[6],oldLargest[6],newLargest[6],oldSolidLargest,newSolidLargest;
static unsigned pure46Cells,solid46Cells,solid46Groups,solid46Equiv;

static void Eligible46(struct AtlasBedCell b,unsigned form,unsigned distance,unsigned height,s32 y)
{
    /* Same eligibility and collision invariants as the released model,
     * no fairy terrain (surface flora at depth) or obstruction in shallows. */
    Eligible(b,form,distance,height,y);
    if(form!=ATLAS_SEA)
        assert(b.feature!=ATLAS_BED_KELP && b.feature!=ATLAS_BED_CORAL && b.feature!=ATLAS_BED_REEF);
    if(form==ATLAS_SEA && height+10<ATLAS_PLAN_SEA)
        assert(b.feature==ATLAS_BED_BARE || b.feature==ATLAS_BED_ROCK);
    if(b.feature==ATLAS_BED_EELGRASS && form==ATLAS_SEA)
        assert(y>-(ATLAS_WORLD_HALF_HEIGHT*11/20)&&y<ATLAS_WORLD_HALF_HEIGHT*11/20);
    if(b.feature==ATLAS_BED_KELP)
        assert(y<=-(ATLAS_WORLD_HALF_HEIGHT*11/20)||y>=ATLAS_WORLD_HALF_HEIGHT*11/20);
}

enum { N46=20, AREA46=N46*N46 };
_Static_assert(sizeof(struct AtlasBedCell)==4,"Seabed descriptors remain compact");
static unsigned Largest46(const bool8 cells[AREA46],unsigned *components)
{
    bool8 seen[AREA46]={0};u16 queue[AREA46];
    unsigned largest=0;
    *components=0;
    for(unsigned origin=0;origin<AREA46;origin++)
    {
        if(!cells[origin]||seen[origin])continue;
        (*components)++;
        unsigned head=0,tail=0;queue[tail++]=origin;seen[origin]=TRUE;
        while(head<tail)
        {
            unsigned p=queue[head++];int x=p%N46,y=p/N46;
            static const s8 dx[]={1,-1,0,0},dy[]={0,0,1,-1};
            for(unsigned k=0;k<4;k++)
            {
                int nx=x+dx[k],ny=y+dy[k];
                if(nx<0||nx>=N46||ny<0||ny>=N46)continue;
                unsigned q=ny*N46+nx;
                if(cells[q]&&!seen[q]){seen[q]=TRUE;queue[tail++]=q;}
            }
        }
        if(tail>largest)largest=tail;
    }
    return largest;
}
static void Pure46(void)
{
    static const u32 seeds[]={0,1571784640u,2928217779u,3833228140u};
    static const s32 rows[]={-9000000,-3500000,0,3500000,9000000};
    static const unsigned heights[]={10,70,ATLAS_PLAN_SEA-33,ATLAS_PLAN_SEA-11,ATLAS_PLAN_SEA-10,ATLAS_PLAN_SEA-6,ATLAS_PLAN_SEA,160};
    for(unsigned si=0;si<sizeof(seeds)/sizeof(*seeds);si++)
    for(unsigned li=0;li<sizeof(rows)/sizeof(*rows);li++)
    for(unsigned h=0;h<sizeof(heights)/sizeof(*heights);h++)
    for(unsigned form=ATLAS_SEA;form<=ATLAS_LAKE;form++)
    for(unsigned parcel=0;parcel<12;parcel++)
    {
        // Independently sampled full canonical parcels, including the world
        // seam. Uniform depth/form isolates physical geometry from real shore.
        s32 x0=parcel?((s32)parcel*3871260)%ATLAS_WORLD_WIDTH:ATLAS_WORLD_WIDTH-N46;
        s32 y0=rows[li];
        struct AtlasBedCell b[AREA46],old[AREA46];
        bool8 core[AREA46],oldCore[AREA46],open[AREA46];
        unsigned solid=0,components;
        for(unsigned i=0;i<AREA46;i++)
        {
            s32 x=x0+i%N46,y=y0+i/N46;
            b[i]=AtlasBed_Classify46(seeds[si],x,y,form,5,heights[h]);
            old[i]=AtlasBed_Classify(seeds[si],x,y,form,5,heights[h]);
            Equal(b[i],AtlasBed_Classify46(seeds[si],x-ATLAS_WORLD_WIDTH,y,form,5,heights[h]));
            Equal(b[i],AtlasBed_Classify46(seeds[si],x+ATLAS_WORLD_WIDTH,y,form,5,heights[h]));
            Eligible46(b[i],form,5,heights[h],y);
            core[i]=AtlasBed_Solid(b[i]);oldCore[i]=AtlasBed_Solid(old[i]);open[i]=!core[i];
            solid+=core[i];pure46Features[b[i].feature]++;pure46Cells++;
            unsigned lx=i%N46,ly=i/N46;
            if(lx<2||lx>=N46-2||ly<2||ly>=N46-2)assert(!core[i]);
            // Check depth gate, pure/optimized equivalence and canonical
            // wrapping without reading or repairing any actual stream.
            for(unsigned d=0;d<=6;d++)
            {
                struct AtlasBedCell bd=AtlasBed_Classify46(seeds[si],x,y,form,d,heights[h]);
                Eligible46(bd,form,d,heights[h],y);
                bool8 blocked=AtlasBed_Solid(bd);
                assert(AtlasBed_SolidAt46(seeds[si],x,y,form,d,heights[h])==blocked);
                assert(AtlasBed_SolidAt46(seeds[si],x-ATLAS_WORLD_WIDTH,y,form,d,heights[h])==blocked);
                assert(AtlasBed_SolidAt46(seeds[si],x+ATLAS_WORLD_WIDTH,y,form,d,heights[h])==blocked);
                solid46Equiv+=3;
            }
        }
        unsigned largest=Largest46(core,&components);
        assert(components<=1 && largest==solid);
        if(solid){solid46Groups++;solid46Cells+=solid;}
        assert(Largest46(open,&components)==AREA46-solid && components==1);
        if(largest>newSolidLargest)newSolidLargest=largest;
        largest=Largest46(oldCore,&components);
        if(largest>oldSolidLargest)oldSolidLargest=largest;
        for(unsigned i=0;i<AREA46;i++)if(b[i].relief==1)
        {
            // Low rocky shoulders are passable and physically supported
            // by a cardinally adjacent core, not isolated decorative wall.
            bool8 adjacent=FALSE;unsigned x=i%N46,y=i/N46;
            if(x)adjacent|=core[i-1];
            if(x<N46-1)adjacent|=core[i+1];
            if(y)adjacent|=core[i-N46];
            if(y<N46-1)adjacent|=core[i+N46];
            assert(adjacent && open[i]);
        }
        for(unsigned f=1;f<6;f++)
        {
            bool8 mask[AREA46],oldMask[AREA46];
            for(unsigned i=0;i<AREA46;i++)
            { mask[i]=b[i].feature==f;oldMask[i]=old[i].feature==f; }
            largest=Largest46(mask,&components);
            if(largest>newLargest[f])newLargest[f]=largest;
            largest=Largest46(oldMask,&components);
            if(largest>oldLargest[f])oldLargest[f]=largest;
        }
    }
    for(unsigned f=0;f<6;f++)assert(pure46Features[f]);
    assert(solid46Groups && newSolidLargest>=2*oldSolidLargest);
    assert(newLargest[ATLAS_BED_EELGRASS]>=64&&newLargest[ATLAS_BED_KELP]>=64);
    assert(newLargest[ATLAS_BED_ROCK]>oldLargest[ATLAS_BED_ROCK]);
    assert(newLargest[ATLAS_BED_REEF]>oldLargest[ATLAS_BED_REEF]);
    assert(newLargest[ATLAS_BED_CORAL]>oldLargest[ATLAS_BED_CORAL]);
    // Boundary checks include invalid form, latitude, arbitrary depth
    // clamps and the warm/sunlit limits, not just uniform parcel centers.
    const s32 ys[]={-ATLAS_WORLD_HALF_HEIGHT-1,-ATLAS_WORLD_HALF_HEIGHT,-ATLAS_WORLD_HALF_HEIGHT+1,
                    -ATLAS_WORLD_HALF_HEIGHT*11/20-1,-ATLAS_WORLD_HALF_HEIGHT*11/20,-ATLAS_WORLD_HALF_HEIGHT*11/20+1,
                    ATLAS_WORLD_HALF_HEIGHT*11/20-1,ATLAS_WORLD_HALF_HEIGHT*11/20,ATLAS_WORLD_HALF_HEIGHT*11/20+1,
                    ATLAS_WORLD_HALF_HEIGHT-1,ATLAS_WORLD_HALF_HEIGHT,INT_MIN,INT_MAX};
    const s32 xs[]={-1,0,1,ATLAS_WORLD_WIDTH-1,ATLAS_WORLD_WIDTH,ATLAS_WORLD_WIDTH+1,2,17,18,19,20};
    const unsigned boundaryHeights[]={ATLAS_PLAN_SEA-11,ATLAS_PLAN_SEA-10,ATLAS_PLAN_SEA-9,ATLAS_PLAN_SEA-33,ATLAS_PLAN_SEA-32,ATLAS_PLAN_SEA-31};
    const unsigned distances[]={0,1,2,3,4,5,6,UINT_MAX};
    const struct AtlasBedCell zero={0};
    for(unsigned si=0;si<sizeof(seeds)/sizeof(*seeds);si++)
    for(unsigned iy=0;iy<sizeof(ys)/sizeof(*ys);iy++)
    for(unsigned ix=0;ix<sizeof(xs)/sizeof(*xs);ix++)
    for(unsigned f=0;f<=ATLAS_LAKE+1;f++)
    for(unsigned h=0;h<sizeof(boundaryHeights)/sizeof(*boundaryHeights);h++)
    for(unsigned d=0;d<sizeof(distances)/sizeof(*distances);d++)
    {
        struct AtlasBedCell b=AtlasBed_Classify46(seeds[si],xs[ix],ys[iy],f,distances[d],boundaryHeights[h]);
        assert(AtlasBed_SolidAt46(seeds[si],xs[ix],ys[iy],f,distances[d],boundaryHeights[h])==AtlasBed_Solid(b));
        if(!f||f>ATLAS_LAKE||!distances[d]||ys[iy]<-ATLAS_WORLD_HALF_HEIGHT||ys[iy]>=ATLAS_WORLD_HALF_HEIGHT)Equal(b,zero);
        else Eligible46(b,f,distances[d],boundaryHeights[h],ys[iy]);
        solid46Equiv++;
    }
    printf("PASS %u Gen46 classified parcel cells, %u optimized solid/geometry equivalences, %u solid groups/%u cells and wholly connected open water\n",pure46Cells,solid46Equiv,solid46Groups,solid46Cells);
    printf("PASS largest connected formations: solid core %u->%u, rock %u->%u, reef %u->%u, coral %u->%u, eelgrass %u->%u, kelp %u->%u\n",
        oldSolidLargest,newSolidLargest,oldLargest[ATLAS_BED_ROCK],newLargest[ATLAS_BED_ROCK],
        oldLargest[ATLAS_BED_REEF],newLargest[ATLAS_BED_REEF],oldLargest[ATLAS_BED_CORAL],newLargest[ATLAS_BED_CORAL],
        oldLargest[ATLAS_BED_EELGRASS],newLargest[ATLAS_BED_EELGRASS],oldLargest[ATLAS_BED_KELP],newLargest[ATLAS_BED_KELP]);
}

/* Distinguish visual walls and physically blocking cells in the actual
 * word path, not just the art compiler output or pure geometry. */
static unsigned actual46VisualRoles[36],actual46FloorBanks[16];
static void CheckArt46(int x,int y,const u16 words[8],unsigned depth,bool8 wet,
                       bool8 described,bool8 physicallySolid,struct AtlasBedCell b,
                       unsigned form,unsigned floorHeight)
{
    bool8 solid=!wet||physicallySolid;
    unsigned walls=0;
    static const s8 dx[]={0,1,0,-1},dy[]={-1,0,1,0};
    if(solid)
        for(unsigned k=0;k<4;k++)
            if(BedWall40(x+dx[k],y+dy[k]))walls|=1u<<k;
    unsigned drop=floorHeight<ATLAS_PLAN_SEA?ATLAS_PLAN_SEA-floorHeight:0;
    unsigned palette=11;
    if(!solid && described && form==ATLAS_SEA && b.tone==1)
        palette=drop>32?9:10;
    for(unsigned q=0;q<4;q++)
    {
        unsigned id=words[q]&1023,bank=words[q]>>12;
        assert(id>=ATLAS_BED40_FIRST_TILE&&id<ATLAS_BED40_FIRST_TILE+36);
        unsigned role=id-ATLAS_BED40_FIRST_TILE;
        actual46VisualRoles[role]++;
        assert(bank==palette);
        if(solid)
        {
            // Independent formula for N/E/S/W side selection; catches
            // diagonal contact or vertically mirrored north-face errors.
            unsigned vertical=(q&2)?2:0,horizontal=(q&1)?1:3;
            bool8 openV=!(walls&(1u<<vertical)),openH=!(walls&(1u<<horizontal));
            unsigned expected=(openV?(openH?16:8):(openH?12:32))+q;
            assert(role==expected);
            assert((words[q]&0x0fff)==(gAtlasBedWords46[expected]&0x0fff));
        }
        else
        {
            assert(role<8);actual46FloorBanks[bank]++;
            assert((role==4)==(palette==9));
            if(role>=5)
                assert(b.relief==1||depth<3);
        }
        unsigned overlay=words[q+4],expected=0;
        if(!solid&&described&&(b.feature==ATLAS_BED_EELGRASS||b.feature==ATLAS_BED_KELP))
            expected=(gAtlasBedWords46[24+q]&0x0fff)|((b.feature==ATLAS_BED_EELGRASS?8:6)<<12);
        else if(!solid&&described&&b.feature==ATLAS_BED_CORAL)
            expected=gAtlasBedWords46[28+q];
        else if(overlay)
        {
            assert(solid&&described&&b.feature==ATLAS_BED_ROCK&&!(walls&15));
            expected=gAtlasBedWords46[20+q];
        }
        assert(overlay==expected);
    }
}

static void Measure46(s32 cx,s32 cy,u32 *surfaceHash,u32 *bedHash)
{
    AtlasStream_Reset();assert(AtlasStream_Load(map,cx,cy));memcpy(saved,map,sizeof(map));Capture();
    unsigned generation=AtlasWorld_Generation();
    bool8 fullDiveable=TRUE,open[AREA46]={0};unsigned openCount=0;
    for(int y=7;y<27;y++)
    {
        u16 row[20];AtlasTiles_FillRow(row,cx*20,cy*20+y-7,20);
        for(int x=7;x<27;x++)
        {
            s32 wx=cx*20+x-7,wy=cy*20+y-7;
            u16 tile,sem,floor,words[8];struct AtlasCell cell,wrap;
            AtlasTerrain_Sample(wx,wy,&cell);AtlasTerrain_Sample(wx+ATLAS_WORLD_WIDTH,wy,&wrap);
            assert(!memcmp(&cell,&wrap,sizeof(cell)));
            assert(AtlasStream_ReadLocalSemantics(map,x,y,&tile,&sem));
            assert(tile==row[x-7]&&tile==AtlasTerrain_Tile(wx,wy)&&tile==AtlasTerrain_Tile(wx-ATLAS_WORLD_WIDTH,wy));
            assert(sem==AtlasTiles_Describe(wx,wy,&floor));
            Feed(surfaceHash,tile);Feed(surfaceHash,sem);Feed(surfaceHash,floor);
            Feed(surfaceHash,cell.temperature);Feed(surfaceHash,cell.moisture);Feed(surfaceHash,cell.biome);
            Feed(surfaceHash,cell.elevation);Feed(surfaceHash,cell.waterform);Feed(surfaceHash,cell.landform);
            bool8 wet=AtlasStream_Swimmable(map,x,y),ford=AtlasStream_Ford(map,x,y,NULL);
            unsigned depth=AtlasStream_Depth(map,x,y);
            bool8 dive=AtlasStream_Diveable(map,x,y);assert(dive==(depth>=3));
            struct AtlasBedCell bed={0};
            bool8 described=AtlasStream_BedGeometry(map,x,y,&bed);
            bool8 solid=AtlasStream_BedSolid(map,x,y),passable=AtlasStream_SubmergedPassable(map,x,y);
            fullDiveable &= dive;
            unsigned lx=x-7,ly=y-7;
            open[ly*N46+lx]=passable;
            openCount+=passable;
            if(generation>=46 && dive && (lx<2||lx>=N46-2||ly<2||ly>=N46-2))
                assert(passable);
            if(generation<=45)CheckShared(wx,wy,x,y,sem,depth);
            else
            {
                assert(described==!!depth);
                if(depth)
                {
                    unsigned form=sem&3,height=ATLAS_PLAN_SEA,distance=depth<5?depth:5;
                    if(form==ATLAS_SEA){struct AtlasPlanSample p;AtlasPlan_SampleDetail(wx,wy,&p);height=p.height;}
                    struct AtlasBedCell expected=AtlasBed_Classify46(gAtlasWorldSeed,wx,wy,form,distance,height);
                    Equal(bed,expected);Eligible46(bed,form,distance,height,wy);
                    assert(wet&&solid==AtlasBed_Solid(bed));
                    assert(passable==(dive&&!solid));
                    actual46Features[bed.feature]++;
                    if(solid)actual46Solids++;else if(dive)actual46Open++;else actual46Shallows++;
                }
                else{assert(!solid&&!passable);actual46Rejected++;}
            }
            Feed(bedHash,described);Feed(bedHash,solid);Feed(bedHash,passable);
            if(described){Feed(bedHash,bed.substrate);Feed(bedHash,bed.feature);Feed(bedHash,bed.tone);Feed(bedHash,bed.relief);}
            Feed(surfaceHash,wet);Feed(surfaceHash,ford);Feed(surfaceHash,depth);Feed(surfaceHash,dive);
            bool8 drawn=AtlasStream_SurfaceWater(map,x,y,words);Feed(surfaceHash,drawn);
            if(drawn)for(unsigned q=0;q<4;q++)Feed(surfaceHash,words[q]);
            assert(AtlasStream_Bed(map,x,y,words));
            if(generation<=45)CheckArt(x,y,words,depth,wet);
            else
            {
                unsigned form=sem&3,height=ATLAS_PLAN_SEA;
                if(form==ATLAS_SEA&&described){struct AtlasPlanSample p;AtlasPlan_SampleDetail(wx,wy,&p);height=p.height;}
                CheckArt46(x,y,words,depth,wet,described,solid,bed,form,height);
            }
            for(unsigned q=0;q<8;q++)Feed(bedHash,words[q]);
        }
    }
    if(generation>=46 && fullDiveable)
    {
        unsigned components;
        assert(openCount && Largest46(open,&components)==openCount && components==1);
        actual46ConnectedParcels++;
    }
    Refusal(17,17);
    assert(!memcmp(saved,map,sizeof(map)));NoMutation();
}

/* The genuine river screenshot originally had a completely carpeted
 * 13x9 viewport (117 eelgrass, zero bare). Preserve substantial, contiguous
 * open clearings as well as living plant patches in this exact natural
 * location from the production terrain. */
static void NaturalRiverClearing46(void)
{
    const s32 wx=22114231,wy=-5532747;
    Begin(1571784640u,46);AtlasStream_Reset();
    assert(AtlasStream_Load(map,AtlasTerrain_FloorDiv(wx,20),AtlasTerrain_FloorDiv(wy,20)));
    unsigned bare=0,eelgrass=0;int priorLeft=-6,priorRight=6;
    for(int dy=-4;dy<=4;dy++)
    {
        int longest=0,bestLeft=0,bestRight=0,run=0;
        for(int dx=-6;dx<=6;dx++)
        {
            s32 x=wx-sMapX+dx,y=wy-sMapY+dy;
            struct AtlasBedCell b;u16 entry,semantic,words[8];
            assert(AtlasStream_ReadLocalSemantics(map,x,y,&entry,&semantic));
            assert((semantic&3)==ATLAS_RIVER&&AtlasStream_BedGeometry(map,x,y,&b));
            assert(AtlasStream_SubmergedPassable(map,x,y)&&!AtlasStream_BedSolid(map,x,y));
            assert(AtlasStream_Bed(map,x,y,words));
            if(b.feature==ATLAS_BED_BARE)
            {
                bare++;run++;
                if(run>longest){longest=run;bestLeft=dx-run+1;bestRight=dx;}
                for(unsigned q=4;q<8;q++)assert(!words[q]);
            }
            else
            {
                assert(b.feature==ATLAS_BED_EELGRASS);
                eelgrass++;run=0;
                for(unsigned q=4;q<8;q++)assert((words[q]>>12)==8);
            }
        }
        assert(longest>=5&&bestLeft<=priorRight&&bestRight>=priorLeft);
        priorLeft=bestLeft;priorRight=bestRight;
    }
    assert(bare>=50&&eelgrass>=35&&bare+eelgrass==117);
    printf("PASS native river screenshot clearing: %u bare and %u eelgrass in 117 unobstructed actual cells; every row has a >=5-wide connected bare corridor\n",bare,eelgrass);
}

int main(void)
{
    setbuf(stdout,NULL);Pure46();
    const unsigned subset[]={0,3,7,16};
    for(unsigned g=40;g<45;g++)
    {
        u32 sh=2166136261u,bh=2166136261u;
        for(unsigned i=0;i<4;i++)
        {
            unsigned j=subset[i];Begin(sites[j].seed,g);
            Feed(&sh,gAtlasPlanStats.checksum);Feed(&sh,gAtlasPlanStats.habitatChecksum);
            Measure46(AtlasTerrain_FloorDiv(sites[j].x,20),AtlasTerrain_FloorDiv(sites[j].y,20),&sh,&bh);
        }
        assert(sh==frozenLegacySurface&&bh==frozenLegacyBeds);
        printf("PASS Gen%u immutable aggregate (1,600 cells) %08x/%08x\n",g,sh,bh);
    }
    unsigned changed=0;
    for(unsigned i=0;i<sizeof(sites)/sizeof(*sites);i++)
    {
        Begin(sites[i].seed,45);u32 sh=2166136261u,bh=2166136261u;
        Feed(&sh,gAtlasPlanStats.checksum);Feed(&sh,gAtlasPlanStats.habitatChecksum);
        Measure46(AtlasTerrain_FloorDiv(sites[i].x,20),AtlasTerrain_FloorDiv(sites[i].y,20),&sh,&bh);
        assert(sh==sites[i].surfaceHash&&bh==frozen45Beds[i]);
        Begin(sites[i].seed,46);sh=bh=2166136261u;
        Feed(&sh,gAtlasPlanStats.checksum);Feed(&sh,gAtlasPlanStats.habitatChecksum);
        Measure46(AtlasTerrain_FloorDiv(sites[i].x,20),AtlasTerrain_FloorDiv(sites[i].y,20),&sh,&bh);
        assert(sh==sites[i].surfaceHash);changed+=bh!=frozen45Beds[i];
        printf("PASS seed %u (%d,%d) unchanged surface %08x; beds %08x -> %08x\n",sites[i].seed,sites[i].x,sites[i].y,sh,frozen45Beds[i],bh);
    }
    /* Real warm-shelf coral is rare under the new larger geometry. This
     * additional parcel was discovered by actual terrain/depth sampling;
     * its Gen45 exact source receipt was frozen from immutable 181654ba. */
    Begin(3833228140u,45);u32 sh=2166136261u,bh=2166136261u;
    Feed(&sh,gAtlasPlanStats.checksum);Feed(&sh,gAtlasPlanStats.habitatChecksum);
    Measure46(142499,0,&sh,&bh);
    assert(sh==0xc7424aacu&&bh==0x25b2bb07u);
    Begin(3833228140u,46);sh=bh=2166136261u;
    Feed(&sh,gAtlasPlanStats.checksum);Feed(&sh,gAtlasPlanStats.habitatChecksum);
    unsigned oldCoral=actual46Features[ATLAS_BED_CORAL];
    Measure46(142499,0,&sh,&bh);
    assert(sh==0xc7424aacu&&actual46Features[ATLAS_BED_CORAL]>oldCoral);
    changed+=bh!=0x25b2bb07u;
    printf("PASS natural coral parcel (2849980,0) unchanged surface %08x; beds 25b2bb07 -> %08x\n",sh,bh);
    Begin(3833228140u,46);Warm(2850000,0);Warm(32850000,-9000000);Warm(0,212940);
    Apron(2850000/20,0);Apron(0,212940/20);assert(warmSteps==120&&warmSamples==3075);
    assert(changed>=8 && actual46Solids==825&&actual46Open==5025&&actual46Shallows==801&&actual46Rejected==549);
    NaturalRiverClearing46();
    printf("Gen46 actual counts: bare=%u eelgrass=%u kelp=%u coral=%u reef=%u rock=%u\n", actual46Features[0],actual46Features[1],actual46Features[2],actual46Features[3],actual46Features[4],actual46Features[5]);
    for(unsigned i=0;i<6;i++)assert(actual46Features[i]);
    printf("PASS 7,200 Gen45 frozen surface/bed cells + 7,200 current, %u sites changed; %u warm steps/six seams, %u cold replay comparisons, no frontier waits\n",changed,warmSteps,warmSamples);
    assert(actual46ConnectedParcels>=8);
    for(unsigned role=8;role<20;role++)assert(actual46VisualRoles[role]);
    for(unsigned role=32;role<36;role++)assert(actual46VisualRoles[role]);
    assert(actual46FloorBanks[9]&&actual46FloorBanks[10]&&actual46FloorBanks[11]);
    printf("PASS native underwater words: %u abyss, %u deep and %u bright-open quadrants, all 16 oriented physical wall roles, native overlays\n",
           actual46FloorBanks[9],actual46FloorBanks[10],actual46FloorBanks[11]);
    printf("PASS %u wholly diveable actual runtime parcels have one connected open swim region and passable perimeter\n",actual46ConnectedParcels);
    printf("PASS Gen46 actual classifications: %u solids, %u open/diveable, %u shallows, %u dry/hazard; all 6 features\n",actual46Solids,actual46Open,actual46Shallows,actual46Rejected);
}
