/* Worldwide visual/physical integration audit. Immutable Gen53 source
 * d8f7d679, not a same-build baseline. Native field-camera input APIs,
 * ready stream, direct tile and row render are exercised; actual mGBA
 * framebuffer and save/load evidence are intentionally separate.
 * Inherited harness includes "../../src/atlas_stream.c". */
#define main Historical40Contract
#include "test_underwater40.c"
#undef main
#include "atlas_cascade_art.h"
#include "atlas_shore_art50.h"
#include "atlas_tile_rules.h"
#include "atlas_landscape_cliff_art.h"
#include "atlas_cave_facade_art.h"
#include "atlas_mountain_art48.h"
#include "atlas_landform_polish54.h"
#include "atlas_foliage.h"
#include "atlas_cave.h"
#include "atlas_vegetation.h"
#include "atlas_climb.h"
#include <time.h>

enum { SIDE54=41, CELLS54=SIDE54*SIDE54, READY54=400 };
struct Site54 { const char *label; u32 seed; s32 x,y; u32 broad,physics,art,cave; };
static const struct Site54 sites54[]={
    {"forest dense",2928217779u,22959571,1489501,0x1d9af337u,0x18a8d402u,0x567f31d8u,0x811c9dc5u},
    {"forest clearing",3833228140u,7931454,1489501,0xed837386u,0x9e61bb8cu,0x030a010bu,0x811c9dc5u},
    {"jungle",2928217779u,15654296,-1875282,0x8d08c28fu,0x95399892u,0x354f28b6u,0x811c9dc5u},
    {"taiga",2928217779u,3339543,6596641,0xa3119b3au,0x4a5bbdbeu,0x60b001b0u,0x811c9dc5u},
    {"taiga cold",1571784640u,1669727,7022236,0x03fcafebu,0x289a8680u,0xce245839u,0x811c9dc5u},
    {"coastal meadow",2928217779u,11408750,2340755,0xadde2fecu,0x159e0c0au,0xb65748eau,0x811c9dc5u},
    {"coastal grove",2928217779u,11408753,2340721,0x5f68e9b3u,0x82a83f5eu,0xf3403dcfu,0x811c9dc5u},
    {"coastal forest",1571784640u,11107443,2340730,0xe3a09f84u,0x43ff7e7eu,0x04e7cea7u,0x811c9dc5u},
    {"shore/headland",2928217779u,21524786,1915160,0x3d26f7c4u,0x5d394a9du,0xec68996au,0x811c9dc5u},
    {"warm shore",1571784640u,10580550,638375,0xb9b89e49u,0x0ff58195u,0x31914355u,0x811c9dc5u},
    {"dry sand grass",2928217779u,21707291,1295947,0x75442fd0u,0xb4613477u,0x068a7844u,0x811c9dc5u},
    {"rock sand highland",2928217779u,16697852,1489405,0x96f06b0au,0x633afd8au,0x0b6aa367u,0x811c9dc5u},
    {"snowline",2928217779u,38405163,4043116,0xa2f8f77du,0xb3d92394u,0x1829c07au,0x811c9dc5u},
    {"highland slopes",0u,32978489,3617412,0xf94f9427u,0xf36af41au,0xd322fa4eu,0x811c9dc5u},
    {"grassland boulder",2928217779u,2209552,5319895,0x91bd478du,0x2631c3bdu,0xcdcd994fu,0x811c9dc5u},
    {"knoll cliff",2928217779u,22959602,1489462,0x4b0056b4u,0x3f6d7a94u,0xe686c53au,0x811c9dc5u},
    {"cave facade",2928217779u,2087191,3191946,0xe6a701cfu,0x7efbced9u,0x741f2f1du,0xcf0bd9c2u},
    {"cave facade second seed",1571784640u,2922085,3617562,0x2dae0533u,0x53d83c2cu,0xb4d4c0d3u,0x811c9dc5u},
    {"cave rock",1704718496u,21289780,3191934,0x1ad596e9u,0xc080729eu,0x8ca80135u,0x811c9dc5u},
    {"elevated fall",2928217779u,27546586,-124463,0xa81ff731u,0x454058eau,0x90e830a5u,0x811c9dc5u},
    {"elevated fall second seed",1571784640u,4183147,1128335,0xcada8dbbu,0x27e723bbu,0xa8530774u,0x811c9dc5u},
    {"waterfall stream",0u,2500279,3404745,0xa0ecd731u,0x055d614eu,0xb6bad4bau,0x811c9dc5u},
    {"rapids",1571784640u,39655636,4255932,0x81125193u,0xbfa9b809u,0x767d197eu,0x811c9dc5u},
    {"riparian transition",3833228140u,8767830,3404742,0x5ecce8adu,0x152cedbau,0x7aef5f7du,0x811c9dc5u},
    {"river",2928217779u,21498220,647071,0xebc3806bu,0xb7f25cafu,0xaf2c7b12u,0x811c9dc5u},
    {"lake shore",1571784640u,7931510,1607631,0x00a1208cu,0xb59ca19du,0x2a891dccu,0x811c9dc5u},
    {"wetland",2928217779u,973,4686903,0x452288cau,0xa4f274f5u,0x6d4c2d0cu,0x811c9dc5u},
    {"fresh underwater lake",3833228140u,6731316,260424,0x96d9d526u,0x099bb805u,0x1275ef61u,0x811c9dc5u},
    {"fresh underwater river",3833228140u,29217219,-4681557,0x650a7b27u,0xb941e2c5u,0x1c7d7cd7u,0x811c9dc5u},
    {"warm shelf",3833228140u,2850000,0,0x07f33455u,0x41809ab5u,0x179ceab9u,0x811c9dc5u},
    {"warm abyss",3833228140u,16050000,0,0x1874f200u,0x5e8f1b05u,0x6dab1771u,0x811c9dc5u},
    {"polar shelf",3833228140u,33650000,-8400000,0x7fb821eau,0x1eca66c5u,0xd5e5d141u,0x811c9dc5u},
    {"polar shoreline",3833228140u,52143,-9949457,0x4e78babeu,0x50f13cd2u,0x9a9c42f2u,0x811c9dc5u},
    {"wrap wet",3833228140u,0,212940,0x714f10b0u,0x279e949cu,0xc418ab2du,0x811c9dc5u},
    {"wrap land",0u,0,4469003,0x9cb05409u,0x7106a535u,0x50ab0bb7u,0x811c9dc5u},
    {"cave seed42",42u,35900490,3617523,0x00f0f0f1u,0x39f25739u,0x083f219fu,0x811c9dc5u},
    {"cave seed4220706268",4220706268u,11271046,3191976,0x64f4af00u,0xa75f8160u,0x21792b72u,0xca05b71du},
    {"cave seed3833228140",3833228140u,22959595,3191934,0x104eaf9du,0xa2cf1ae6u,0xbda573d5u,0xbcb581d0u},
    {"cave seed0",0u,25046842,3617516,0xbd0c04c1u,0x13071329u,0x75f6740fu,0xd0dd9e25u},
    {"historical cave-face regression",42u,36735418,-638414,0xaf6aa26cu,0xf2a7b1dbu,0x54c1c1e3u,0xa641842bu},
    {"mixed floor cliff exact",2928217779u,38405159,4043089,0x678e2c34u,0xf9bc21a4u,0x3a9cd89eu,0x811c9dc5u},
    {"native ridge mixed floor cliff",2928217779u,15027891,1914899,0x872bc6b0u,0x0bda8dfcu,0x2abb5fcau,0x811c9dc5u},
};
struct Geo54 {
    struct AtlasCell terrain;
    u16 sem,floor,entry;
    u8 ground;
};
static struct Geo54 geom54[2][CELLS54];
static u16 stock54[4096];
static unsigned changedTrees54, changedFloor54, changedShore54, changedCliff54, canopies54, sharedCrownEdges54;
static unsigned treeTotal54, wetTotal54, caveTotal54, grades54, repairedGrades54, rampRepairs54, routeChecks54;
static void HashWords54(u32 *hash,const u16 *words,unsigned n)
{
    for(unsigned i=0;i<n;i++)Feed(hash,words[i]);
}
static void LoadStock54(void)
{
    FILE *f=fopen("data/tilesets/primary/general/metatiles.bin","rb");
    assert(f);
    for(unsigned i=0;i<4096;i++){
        int lo=fgetc(f),hi=fgetc(f);assert(lo!=EOF&&hi!=EOF);
        stock54[i]=(u16)(lo|(hi<<8));
    }
    assert(fgetc(f)==EOF);fclose(f);
}
static u32 ReadBroad54(const struct Site54 *s,unsigned pair)
{
    u32 hash=2166136261u;
    Feed(&hash,gAtlasPlanStats.checksum);Feed(&hash,gAtlasPlanStats.habitatChecksum);
    for(unsigned i=0;i<CELLS54;i++){
        s32 x=s->x+(int)(i%SIDE54)-SIDE54/2,y=s->y+(int)(i/SIDE54)-SIDE54/2;
        struct Geo54 *a=&geom54[pair][i];
        struct AtlasPlanSample p;AtlasTerrain_Sample(x,y,&a->terrain);
        a->ground=AtlasTerrain_GroundHeight(x,y,&p);
        a->sem=AtlasTiles_Describe(x,y,&a->floor);
        a->entry=AtlasTerrain_Tile(x,y);
        for(unsigned j=0;j<sizeof(a->terrain);j++)Feed(&hash,((const u8*)&a->terrain)[j]);
        Feed(&hash,a->ground);Feed(&hash,a->sem);Feed(&hash,a->floor);Feed(&hash,a->entry);
        assert((a->sem&3)==a->terrain.waterform);
    }
    return hash;
}
struct Ready54 {
    u16 entry,sem,depth,neighbor[2],neighborSem[2];
    u8 swim,ford,dive,role,solid,submerged,geom;
    s8 grade[2];
    u32 bed,flow,shore,cave,cliff,ground,pine,warm,mountain,base,composedCliff;
};
static struct Ready54 detailed54[2][READY54];
static u32 WordsReceipt54(bool8 present,const u16 *words,unsigned n)
{
    u32 h=2166136261u;Feed(&h,present);if(present)HashWords54(&h,words,n);return h;
}
static struct Ready54 ReadReady54(int x,int y)
{
    struct Ready54 a={0};u16 out[8],base[8],dummy;
    assert(AtlasStream_ReadLocalSemantics(map,x,y,&a.entry,&a.sem));
    assert(AtlasStream_ReadLocalSemantics(map,x+1,y,&a.neighbor[0],&a.neighborSem[0]));
    assert(AtlasStream_ReadLocalSemantics(map,x,y+1,&a.neighbor[1],&a.neighborSem[1]));
    a.depth=AtlasStream_Depth(map,x,y);a.swim=AtlasStream_Swimmable(map,x,y);
    a.ford=AtlasStream_Ford(map,x,y,NULL);a.dive=AtlasStream_Diveable(map,x,y);
    a.role=AtlasStream_HydraulicRole(map,x,y);a.solid=AtlasStream_BedSolid(map,x,y);
    a.submerged=AtlasStream_SubmergedPassable(map,x,y);
    struct AtlasBedCell bed={0};a.geom=AtlasStream_BedGeometry(map,x,y,&bed);
    a.grade[0]=AtlasStream_Grade(map,x,y,x+1,y);a.grade[1]=AtlasStream_Grade(map,x,y,x,y+1);
    assert(a.grade[0]==-AtlasStream_Grade(map,x+1,y,x,y));
    assert(a.grade[1]==-AtlasStream_Grade(map,x,y+1,x,y));
    assert(a.dive==(a.depth>=ATLAS_DIVE_MIN_METERS));assert(!a.depth||a.swim);
    assert(!a.role||(!a.swim&&!a.ford&&!a.depth&&!a.dive));
    assert(AtlasStream_Bed(map,x,y,out));a.bed=WordsReceipt54(TRUE,out,8);
    Feed(&a.bed,a.geom);if(a.geom){Feed(&a.bed,bed.substrate);Feed(&a.bed,bed.feature);Feed(&a.bed,bed.tone);Feed(&a.bed,bed.relief);}
    memcpy(base,(a.entry&512?gAtlasNatureMetatiles:gAtlasPrimaryMetatiles)+(a.entry&511)*8,sizeof(base));
    a.base=WordsReceipt54(TRUE,base,8);
    bool8 present=AtlasStream_SurfaceWater(map,x,y,out);a.flow=WordsReceipt54(present,out,4);
    if(present)memcpy(base,out,8);
    present=AtlasCascade_Read(map,x,y,a.entry&1023,out);Feed(&a.flow,present);
    if(present)HashWords54(&a.flow,out,8);
    present=AtlasStream_Reef(map,x,y,out);Feed(&a.flow,present);if(present)HashWords54(&a.flow,out,4);
    present=AtlasStream_Lily(map,x,y,out);Feed(&a.flow,present);if(present)HashWords54(&a.flow,out,4);
    present=AtlasShoreArt50_Read(map,x,y,a.entry&1023,base,stock54,out);a.shore=WordsReceipt54(present,out,8);
    present=AtlasStream_GroundOverlay(map,x,y,a.entry&1023,out);a.ground=WordsReceipt54(present,out,4);
    present=AtlasStream_Slope(map,x,y,a.entry&1023,out);Feed(&a.ground,present);if(present)HashWords54(&a.ground,out,4);
    present=AtlasStream_Pine(map,x,y,a.entry&1023,out);a.pine=WordsReceipt54(present,out,4);
    a.warm=AtlasStream_WarmFoliage(map,x,y,a.entry&1023);
    struct AtlasMountainArt48 mountain={0};
    present=AtlasStream_MountainArt48(map,x,y,a.entry&1023,&mountain);a.mountain=2166136261u;Feed(&a.mountain,present);
    if(present){
        Feed(&a.mountain,mountain.native);Feed(&a.mountain,mountain.faceMaterial);Feed(&a.mountain,mountain.floorMaterial);
        AtlasMountainArt49_CliffWords(&mountain,stock54,gAtlasPrimaryMetatiles,gAtlasNatureMetatiles,out);
        AtlasLandformPolish54_Apply(map,x,y,&mountain,stock54,gAtlasPrimaryMetatiles,gAtlasNatureMetatiles,out);
        a.composedCliff=WordsReceipt54(TRUE,out,8);
    }
    present=AtlasStream_MountainCrown48(map,x,y,a.entry&1023,&mountain);Feed(&a.mountain,present);
    if(present){Feed(&a.mountain,mountain.native);Feed(&a.mountain,mountain.faceMaterial);Feed(&a.mountain,mountain.floorMaterial);}
    struct AtlasCaveFacade45 f={0};struct AtlasCaveFacadeArt45 fa={0};
    present=AtlasStream_CaveFacade45(map,x,y,&f)&&AtlasCaveFacade45_Select(&f,&fa);
    if(present)AtlasCaveFacade45_Words(&fa,stock54,gAtlasPrimaryMetatiles,gAtlasNatureMetatiles,out);
    a.cave=WordsReceipt54(present,out,8);
    present=AtlasStream_CaveArt(map,x,y,&dummy);Feed(&a.cave,present);if(present)Feed(&a.cave,dummy);
    Feed(&a.cave,AtlasStream_CaveRoof45(map,x,y));
    u8 floorMaterial=0;present=AtlasLandscapeCliff_Art(map,x,y,a.entry&1023,&dummy,&floorMaterial);
    a.cliff=2166136261u;Feed(&a.cliff,present);if(present){Feed(&a.cliff,dummy);Feed(&a.cliff,floorMaterial);}
    return a;
}
static void FeedPhysics54(u32 *h,const struct Ready54 *a)
{
    Feed(h,a->entry);Feed(h,a->sem);Feed(h,a->depth);Feed(h,a->swim);Feed(h,a->ford);
    Feed(h,a->dive);Feed(h,a->role);Feed(h,a->solid);Feed(h,a->submerged);Feed(h,a->geom);
    Feed(h,(u8)a->grade[0]);Feed(h,(u8)a->grade[1]);Feed(h,a->neighbor[0]);Feed(h,a->neighbor[1]);
}
static void FeedArt54(u32 *h,const struct Ready54 *a)
{
    Feed(h,a->base);Feed(h,a->bed);Feed(h,a->flow);Feed(h,a->shore);Feed(h,a->cave);
    Feed(h,a->cliff);Feed(h,a->ground);Feed(h,a->pine);Feed(h,a->warm);Feed(h,a->mountain);
}
static void ReadDetail54(const struct Site54 *s,unsigned pair,u32 *physical,u32 *art)
{
    s32 cx=AtlasTerrain_FloorDiv(s->x,20),cy=AtlasTerrain_FloorDiv(s->y,20);
    AtlasStream_Reset();assert(AtlasStream_Load(map,cx,cy));memcpy(saved,map,sizeof(map));Capture();
    *physical=*art=2166136261u;
    for(int y=7;y<27;y++){
        u16 row[20];AtlasTiles_FillRow(row,cx*20,cy*20+y-7,20);
        for(int x=7;x<27;x++){
            s32 wx=cx*20+x-7,wy=cy*20+y-7;u16 floor;
            struct Ready54 *a=&detailed54[pair][(y-7)*20+x-7];*a=ReadReady54(x,y);
            assert(a->entry==row[x-7]&&a->entry==AtlasTerrain_Tile(wx,wy)&&a->entry==AtlasTerrain_Tile(wx-ATLAS_WORLD_WIDTH,wy));
            assert(a->sem==AtlasTiles_Describe(wx,wy,&floor));
            FeedPhysics54(physical,a);FeedArt54(art,a);
        }
    }
    assert(!memcmp(saved,map,sizeof(map)));NoMutation();
}
static u32 CaveReceipt54(const struct Site54 *s,unsigned pair)
{
    u32 h=2166136261u;
    for(unsigned i=0;i<CELLS54;i++){
        const struct Geo54 *a=&geom54[pair][i];
        if((a->entry&1023)!=ATLAS_CAVE_MOUTH)continue;
        s32 x=s->x+(int)(i%SIDE54)-SIDE54/2,y=s->y+(int)(i/SIDE54)-SIDE54/2;
        u16 v[35*34];AtlasCave_Fill(v,s->seed,x,y);
        assert(!(v[(ATLAS_CAVE_ENTRY_Y+7)*35+ATLAS_CAVE_ENTRY_X+7]&0xc00));
        assert((v[(ATLAS_CAVE_ENTRY_Y+6)*35+ATLAS_CAVE_ENTRY_X+7]&1023)==ATLAS_CAVE_LADDER);
        HashWords54(&h,v,35*34);caveTotal54++;
    }
    return h;
}
static bool8 SameOrdinary54(const struct Geo54 *a)
{
    return a->terrain.landform==ATLAS_PLAIN && a->terrain.waterform==ATLAS_DRY
        && a->terrain.valley==255 && (a->sem&255)==0;
}
static void CompleteCrown54(s32 x,s32 y,u16 entry)
{
    unsigned first=AtlasVegetation_First(entry),part=AtlasVegetation_Part(entry);
    s32 ax=x-(int)(part%3),ay=y-(int)(part/3);
    for(int py=0;py<3;py++)for(int px=0;px<3;px++){
        u16 tile=AtlasTerrain_Tile(ax+px,ay+py);struct AtlasCell c;
        AtlasTerrain_Sample(ax+px,ay+py,&c);
        assert((tile&1023)==first+py*3+px);
        assert((tile&0xc00)==PACK_COLLISION(1)&&!c.waterform);
    }
}
/* For actual full 8x8 ordinary wooded blocks, a fully connected common
 * perimeter is the authored Gen54 canopy passage contract. A neighboring
 * complete tree may touch a crown; no new tree may touch that passage. */
static void CheckBlock54(const struct Site54 *s,unsigned n)
{
    s32 x=s->x+(int)(n%SIDE54)-SIDE54/2,y=s->y+(int)(n/SIDE54)-SIDE54/2;
    s32 wx=x%ATLAS_WORLD_WIDTH;if(wx<0)wx+=ATLAS_WORLD_WIDTH;
    unsigned px=(unsigned)wx&7,py=(unsigned)y&7;
    if(px||py || n%SIDE54+7>=SIDE54 || n/SIDE54+7>=SIDE54)return;
    bool8 woods=TRUE;unsigned tree=0;
    for(unsigned dy=0;dy<8;dy++)for(unsigned dx=0;dx<8;dx++){
        unsigned k=n+dy*SIDE54+dx;const struct Geo54 *a=&geom54[1][k];
        u8 biome=a->terrain.biome;
        woods&=SameOrdinary54(a)&&a->terrain.elevation>=123&&a->terrain.elevation<186&&(biome==ATLAS_FOREST||biome==ATLAS_JUNGLE||biome==ATLAS_TAIGA);
        tree+=AtlasVegetation_IsTree(a->entry);
    }
    if(!woods||tree==0)return;
    for(unsigned dy=0;dy<8;dy++)for(unsigned dx=0;dx<8;dx++){
        unsigned k=n+dy*SIDE54+dx;const struct Geo54 *a=&geom54[1][k];
        if(dx==0||dx==7||dy==0||dy==7){
            if(a->entry&0xc00)fprintf(stderr,"blocked canopy perimeter %s seed%u block%d,%d cell%d,%d entry%04x raw%04x sem%04x elevation%u biome%u\n",
                s->label,s->seed,x,y,x+(int)dx,y+(int)dy,a->entry,a->floor,a->sem,a->terrain.elevation,a->terrain.biome);
            assert(!(a->entry&0xc00));
        }
    }
    routeChecks54++;
    if(tree>=18){canopies54++;}
}
static bool8 GradeCover54(u16 entry,u16 sem)
{
    unsigned id=entry&1023;
    if((sem&255)||(sem>>8)<121||(sem>>8)>=156)return FALSE;
    return id==METATILE_General_TallGrass
        || (id>=ATLAS_UNDERGROWTH_FIRST&&id<ATLAS_UNDERGROWTH_FIRST+ATLAS_UNDERGROWTH_COUNT)
        || (id>=ATLAS_WARM_FLOWER_FIRST&&id<ATLAS_WARM_FLOWER_FIRST+ATLAS_WARM_FLOWER_COUNT)
        || (id>=ATLAS_NATURE_FLOWER_FIRST&&id<ATLAS_NATURE_FLOWER_FIRST+ATLAS_NATURE_FLOWER_COUNT);
}
static bool8 GradeChangeAllowed54(const struct Ready54 *a,const struct Ready54 *b,unsigned axis)
{
    if(AtlasVegetation_IsTree(a->entry)!=AtlasVegetation_IsTree(b->entry)
        || AtlasVegetation_IsTree(a->neighbor[axis])!=AtlasVegetation_IsTree(b->neighbor[axis])){
        grades54++;return TRUE;
    }
    // Gen54 fixes an existing cover-dependent lowland grade discontinuity.
    // Prove exact historical ordinary decorative floor is the reason,
    // and the newly admitted signed grade equals the true height bands.
    // No changed semantics, blocked/wet endpoints, arbitrary climb
    // or losing a previously valid grade qualifies.
    if(a->grade[axis]!=0||!b->grade[axis]||a->sem!=b->sem
        ||a->neighborSem[axis]!=b->neighborSem[axis]
        ||((a->sem|a->neighborSem[axis])&0x8f)
        ||((a->entry|a->neighbor[axis]|b->entry|b->neighbor[axis])&0xc00)
        ||(!GradeCover54(a->entry,a->sem)&&!GradeCover54(a->neighbor[axis],a->neighborSem[axis])))return FALSE;
    int here=a->sem>>10,there=a->neighborSem[axis]>>10;
    unsigned hereTier=(a->sem>>4)&7,thereTier=(a->neighborSem[axis]>>4)&7;
    // Same-tier exact signed grade, or the established south-facing
    // tier1->0 ordinary ramp (reverse reciprocity checked by ReadReady54).
    if(hereTier!=thereTier){
        if(axis!=1||hereTier!=1||thereTier!=0||(a->sem>>8)>164||b->grade[axis]!=-1)return FALSE;
        rampRepairs54++;return TRUE;
    }
    int expected=here==there?0:there>here?1:-1;
    if(b->grade[axis]!=expected)return FALSE;
    repairedGrades54++;return TRUE;
}
static void Compare54(const struct Site54 *s)
{
    unsigned trees=0,floor=0,shore=0,cliff=0,water=0,joined=0,blocksBefore=canopies54;
    for(unsigned i=0;i<CELLS54;i++){
        const struct Geo54 *a=&geom54[0][i],*b=&geom54[1][i];
        s32 x=s->x+(int)(i%SIDE54)-SIDE54/2,y=s->y+(int)(i/SIDE54)-SIDE54/2;
        assert(!memcmp(&a->terrain,&b->terrain,sizeof(a->terrain))&&a->ground==b->ground&&a->sem==b->sem);
        bool8 at=AtlasVegetation_IsTree(a->entry),bt=AtlasVegetation_IsTree(b->entry);
        treeTotal54+=bt;
        if(a->entry!=b->entry){
            if(at||bt){
                if(!SameOrdinary54(a))fprintf(stderr,"unexpected nonplain tree change %s seed%u %d,%d form%u %04x->%04x sem%04x\n",
                    s->label,s->seed,x,y,a->terrain.landform,a->entry,b->entry,a->sem);
                assert(SameOrdinary54(a));trees++;
            } else {
                if((a->entry&0xfc00)!=(b->entry&0xfc00) || !SameOrdinary54(a))
                    fprintf(stderr,"unapproved floor/physical change %s seed%u %d,%d form%u %04x->%04x raw %04x/%04x sem%04x\n",
                        s->label,s->seed,x,y,a->terrain.landform,a->entry,b->entry,a->floor,b->floor,a->sem);
                assert((a->entry&0xfc00)==(b->entry&0xfc00)&&SameOrdinary54(a));
                floor++;
            }
        }
        if(bt&&(!AtlasVegetation_Part(b->entry)||i%SIDE54<2||i/SIDE54<2)){
            CompleteCrown54(x,y,b->entry);
            if(!AtlasVegetation_Part(b->entry)&&SameOrdinary54(b)){
                u16 next=AtlasTerrain_Tile(x+3,y);
                if(AtlasVegetation_IsTree(next)&&!AtlasVegetation_Part(next))joined++;
            }
        }
        if(a->terrain.waterform){assert(a->entry==b->entry);water++;}
        if((a->entry&1023)==ATLAS_CAVE_MOUTH){
            assert(a->entry==b->entry&&(b->entry&0xc00));
            assert(!(AtlasTerrain_Tile(x,y+1)&0xc00));
        }
        CheckBlock54(s,i);
    }
    for(unsigned n=0;n<READY54;n++){
        const struct Ready54 *a=&detailed54[0][n],*b=&detailed54[1][n];
        if(a->sem!=b->sem || a->depth!=b->depth || a->swim!=b->swim || a->ford!=b->ford
            || a->dive!=b->dive || a->solid!=b->solid || a->submerged!=b->submerged || a->role!=b->role || a->geom!=b->geom)
            fprintf(stderr,"ready physical mismatch %s seed%u index%u\n",s->label,s->seed,n);
        assert(a->sem==b->sem&&a->depth==b->depth&&a->swim==b->swim&&a->ford==b->ford
            &&a->dive==b->dive&&a->solid==b->solid&&a->submerged==b->submerged&&a->role==b->role&&a->geom==b->geom);
        assert(a->bed==b->bed&&a->flow==b->flow&&a->cave==b->cave);
        assert(a->mountain==b->mountain&&a->cliff==b->cliff);
        if(a->shore!=b->shore){assert((a->sem&3)&&a->entry==b->entry);shore++;}
        if(a->composedCliff!=b->composedCliff){
            assert(AtlasTiles_IsCliff(a->entry&1023)&&a->entry==b->entry&&(a->entry&0xc00));cliff++;
        }
        for(unsigned k=0;k<2;k++)if(a->grade[k]!=b->grade[k]){
            bool8 allowed=GradeChangeAllowed54(a,b,k);if(!allowed)fprintf(stderr,"non-tree grade mismatch %s seed%u %d,%d axis%u old/new %d/%d entries %04x/%04x neighbor %04x/%04x sem%04x/%04x\n",
                s->label,s->seed,AtlasTerrain_FloorDiv(s->x,20)*20+(int)(n%20),AtlasTerrain_FloorDiv(s->y,20)*20+(int)(n/20),k,a->grade[k],b->grade[k],
                a->entry,b->entry,a->neighbor[k],b->neighbor[k],a->sem,a->neighborSem[k]);
            assert(allowed);
        }
        if(a->sem&3){assert(a->entry==b->entry&&a->base==b->base);}
        // New planted art cannot cause physical movement changes; any
        // altered passability must be an actual complete tree on one side.
        if((a->entry&0xfc00)!=(b->entry&0xfc00))
            assert(AtlasVegetation_IsTree(a->entry)||AtlasVegetation_IsTree(b->entry));
    }
    changedTrees54+=trees;changedFloor54+=floor;changedShore54+=shore;changedCliff54+=cliff;
    wetTotal54+=water;sharedCrownEdges54+=joined;
    printf("%s seed%u (%d,%d): tree delta tiles%u, passable floor delta tiles%u, water cells%u, rounded shoreline art%u, side cliff words%u, shared complete crown edges%u, dense 8x8 blocks%u\n",
        s->label,s->seed,s->x,s->y,trees,floor,water,shore,cliff,joined,canopies54-blocksBefore);
}
static void CompareReady54(const struct Ready54 *a,const struct Ready54 *b)
{
    u32 pa=2166136261u,pb=pa,aa=pa,ab=pa;
    FeedPhysics54(&pa,a);FeedPhysics54(&pb,b);
    FeedArt54(&aa,a);FeedArt54(&ab,b);
    assert(pa==pb&&aa==ab&&a->composedCliff==b->composedCliff&&!memcmp(a->neighborSem,b->neighborSem,sizeof(a->neighborSem)));
}
static void Warm54(u32 seed,s32 endX,s32 endY,bool8 vertical)
{
    // Real stream frontier progression; observe ready-only art first,
    // before any direct/cold query could warm ownership/cache.
    struct Sample{ s32 x,y; struct Ready54 r; } sample[41*9];
    unsigned n=0;s32 x=endX-(vertical?0:40),y=endY-(vertical?40:0);
    s32 cx=AtlasTerrain_FloorDiv(x,20),cy=AtlasTerrain_FloorDiv(y,20);
    Begin(seed,54);AtlasWater_Reset();AtlasStream_Reset();assert(AtlasStream_Load(map,cx,cy));
    for(unsigned f=0;f<80;f++)AtlasStream_Tick(cx,cy,x-cx*20,y-cy*20);
    for(unsigned i=0;i<=40;i++){
        if(i){
            assert(AtlasStream_CanStep(vertical?1:4));x+=!vertical;y+=vertical;
            s32 nx=AtlasTerrain_FloorDiv(x,20),ny=AtlasTerrain_FloorDiv(y,20);
            if(nx!=cx||ny!=cy){cx=nx;cy=ny;assert(AtlasStream_Load(map,cx,cy));}
            for(unsigned f=0;f<8;f++)AtlasStream_Tick(cx,cy,x-cx*20,y-cy*20);
        }
        for(int dy=-1;dy<=1;dy++)for(int dx=-1;dx<=1;dx++){
            struct Sample *a=&sample[n++];a->x=x+dx;a->y=y+dy;
            a->r=ReadReady54(a->x-cx*20+7,a->y-cy*20+7);
        }
    }
    assert(gAtlasCacheMisses==1&&gAtlasCacheHits==2&&!gAtlasStreamWaits);
    cx=9999999;cy=9999999;
    for(unsigned i=0;i<n;i++){
        struct Sample *a=&sample[i];int ix=a->x-cx*20+7,iy=a->y-cy*20+7;
        if(ix<7||ix>=27||iy<7||iy>=27){
            cx=AtlasTerrain_FloorDiv(a->x,20);cy=AtlasTerrain_FloorDiv(a->y,20);
            AtlasStream_Reset();assert(AtlasStream_Load(map,cx,cy));
            ix=a->x-cx*20+7;iy=a->y-cy*20+7;
        }
        struct Ready54 b=ReadReady54(ix,iy);CompareReady54(&a->r,&b);
    }
    printf("PASS warm/cold %u exact ready receipts seed%u (%d,%d) %s, 40 steps/two seams/no waits\n",
        n,seed,endX,endY,vertical?"vertical":"horizontal");
}
int main(void)
{
    setbuf(stdout,NULL);LoadStock54();
    for(unsigned i=0;i<sizeof(sites54)/sizeof(*sites54);i++){
        const struct Site54 *s=&sites54[i];Begin(s->seed,53);
        u32 p,a,b=ReadBroad54(s,0);ReadDetail54(s,0,&p,&a);
        assert(b==s->broad&&p==s->physics&&a==s->art&&CaveReceipt54(s,0)==s->cave);
        Begin(s->seed,54);ReadBroad54(s,1);ReadDetail54(s,1,&p,&a);
        assert(CaveReceipt54(s,1)==s->cave);Compare54(s);
    }
    assert(changedTrees54&&changedFloor54&&sharedCrownEdges54&&canopies54&&routeChecks54);
    assert(wetTotal54>1000&&caveTotal54>=4&&changedShore54&&changedCliff54);
    printf("PASS %zu frozen Gen53 natural windows; %zu broad world cells and %zu paired ready physical/art receipts; %u crown parts, %u changed tree tiles, %u passable floor changes, %u water cells, %u cave receipts, %u shared crown edges, %u dense 8x8 canopy blocks, %u actual block perimeters, %u tree endpoint grade exceptions, %u decor-dependent grade repairs, %u native south-ramp grade repairs, %u shoreline changes, %u side cliff changes\n",
        sizeof(sites54)/sizeof(*sites54),CELLS54*sizeof(sites54)/sizeof(*sites54),READY54*sizeof(sites54)/sizeof(*sites54),
        treeTotal54,changedTrees54,changedFloor54,wetTotal54,caveTotal54,sharedCrownEdges54,canopies54,routeChecks54,grades54,repairedGrades54,rampRepairs54,changedShore54,changedCliff54);
    Warm54(2928217779u,22959571,1489501,FALSE);Warm54(2928217779u,15654296,-1875282,TRUE);
    Warm54(2928217779u,11408753,2340721,TRUE);Warm54(1571784640u,11107443,2340730,FALSE);
    Warm54(2928217779u,27546586,-124463,FALSE);Warm54(2928217779u,2087191,3191946,TRUE);
    Warm54(3833228140u,0,212940,FALSE);Warm54(3833228140u,2850000,0,TRUE);
    Warm54(2928217779u,15027891,1914899,FALSE);
}
