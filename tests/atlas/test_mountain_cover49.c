/* Immutable Gen48 mountain cover and climate receipts from actual host
 * execution of released 196237c984b10463f201d36111dadce2212692f1, before
 * generation49 modifications. Reuse native ring helpers and source
 * ("../../src/atlas_stream.c"), not a changed same-build baseline. */
#define main Historical40Contract
#include "test_underwater40.c"
#undef main
#include "atlas_mountain_art48.h"
#include "atlas_foliage.h"
#include "atlas_vegetation.h"
#include "atlas_cave_art.h"
#include "atlas_cave_facade_art.h"
#include "atlas_tile_rules.h"
#include "atlas_climb.h"
#include "atlas_landscape.h"
#include "atlas_geo.h"
#include "atlas_mountain_cover49.h"
#include "atlas_mountain_art49.h"

static const struct {u32 seed;s32 x,y;u32 physical,visual,contacts;} frozen48[]={
    {0u,13358333,-638410,0x206c3f95u,0xecbf355au,0x2786acc5u},
    {0u,13775781,-638410,0x647c11c1u,0x9aa0a40eu,0x2786acc5u},
    {42u,36735416,-1064005,0xa518cb01u,0x88a38afcu,0x2786acc5u},
    {42u,36735416,-638410,0x1dfa77d1u,0x295da0d8u,0x75f2c039u},
    {1571784640u,0,638375,0x987aa4b6u,0x5467487cu,0x2786acc5u},
    {1571784640u,40074999,638375,0x841f28f6u,0x7ca2db68u,0x2786acc5u},
    {1571784640u,2504687,638375,0x75749947u,0x794cb3e0u,0x2786acc5u},
    {2928217779u,28386458,-1064005,0xb1bb39d1u,0xde9c3a50u,0x2786acc5u},
    {2928217779u,28386458,-1489600,0x22e6238au,0x273ad205u,0x2786acc5u},
    {3833228140u,23794531,-212815,0x3d2af215u,0xda4e3cc2u,0x2786acc5u},
    {1704718496u,18785156,-1915195,0xb5da546au,0x9a49e3d3u,0x2786acc5u},
    {1704718496u,18367708,-1489600,0x6242345eu,0xff678252u,0x2786acc5u},
    {0u,4174479,-8299120,0xe24bfc85u,0xf6e79b0fu,0x774f28abu},
    {0u,3757031,-3617575,0xfa3aea4fu,0x755e2113u,0x2786acc5u},
    {42u,4591927,-4043170,0x903e8503u,0x7db29df2u,0x050070a3u},
    {42u,35483072,-3191980,0x42840e89u,0x92e6ebf2u,0x2786acc5u},
    {1571784640u,15028125,-9575905,0x48ee7b2du,0x5fecdfdbu,0x2786acc5u},
    {1571784640u,27134114,-4894360,0x9425fc90u,0xad4de6dfu,0x2786acc5u},
    {2928217779u,28386458,-1915195,0x986af5a8u,0x0491a879u,0x2786acc5u},
    {2928217779u,28386458,-2766385,0xc2949511u,0x5cf13eedu,0x2786acc5u},
    {3833228140u,32978385,-7447930,0xa52864a1u,0x4419f851u,0x2786acc5u},
    {3833228140u,30056250,-5319955,0x3b51f112u,0x67f3cd09u,0x2786acc5u},
    {1704718496u,30056250,-8299120,0x9e89bee0u,0x6d135ce5u,0x2786acc5u},
    {2928217779u,13775528,2340499,0x053cd0ccu,0xa11008abu,0x2786acc5u},
    {2928217779u,15862900,1489315,0x6ed0f82bu,0xa8cbd142u,0x2786acc5u},
    {2928217779u,16697660,1489302,0x364c8444u,0xe10d07aau,0x2786acc5u},
    {0u,32978489,3617412,0xe508d409u,0x5f813fbdu,0x2786acc5u},
    {0u,25046842,3617512,0x022c92abu,0x267ff316u,0xd199ce73u},
    {2928217779u,2087175,3191960,0x2ca1f990u,0xc3991cb8u,0xf426b03au},
    {0u,12946039,-115917,0x76408eb1u,0x77e090ceu,0x7d06e238u},
    {2928217779u,27546586,-124463,0xf6e44047u,0x0baf5f3cu,0xa5609f25u},
    {1571784640u,4183147,1128335,0x01751e92u,0x9ee19253u,0x33aa02b8u},
    {3833228140u,29217219,-4681557,0x872bc14cu,0x4fd31fc5u,0xa235c3c5u},
    {3833228140u,6731316,260424,0x1ebeb1acu,0x4fd31fc5u,0xa235c3c5u},
    {3833228140u,52143,-9949457,0x839457dau,0x34bceb9du,0x90ad77a5u},
    {3833228140u,12106019,-1915194,0x8b0ff093u,0x35b77cb3u,0x469b819eu},
    {3833228140u,0,212940,0xcb4eeacbu,0x8fea04e5u,0xaf28ef99u},
    {0u,0,4469003,0xdc4ab163u,0x39af3bb7u,0x2786acc5u},
    {2928217779u,38405163,4043116,0xede38931u,0x818c432fu,0x2786acc5u},
    {1704718496u,24510878,1063970,0xca72c3a4u,0xd987a0b2u,0x2786acc5u},
    {0u,1669783,1489501,0xfd31a337u,0xfb08994au,0x2786acc5u},
    {42u,25046811,1489501,0x6218f9a2u,0x08740f35u,0x2786acc5u},
    {1571784640u,5844206,1489501,0x51e6a0b5u,0xbc4be4d2u,0x2786acc5u},
    {2928217779u,22959571,1489501,0x91f9f9ecu,0x4f9cc9b8u,0x2786acc5u},
    {3833228140u,7931454,1489501,0x541b3f76u,0xa5178df6u,0x2786acc5u},
    /* Exact shared native warm-forest and snowline cameras. */
    {1571784640u,40074757,638118,0x6431ebc5u,0x0a7a340du,0xe3a5ecaau},
    {2928217779u,15027891,1914905,0x27da22d1u,0xf2b43b4au,0x2786acc5u},
};
enum{N49=20,AREA49=N49*N49};
struct Cell49
{
    struct AtlasCell c;
    u16 entry,sem,floor,depth;
    u8 surface,profile,ordinary,swim,ford;
    s8 grade[2];
    bool8 waterDraw,caveDraw,optionalCap,mouthBelow;
    u16 water[4],caveBase;
};
static struct Cell49 old49[AREA49],new49[AREA49];
static struct AtlasPlanNode oldPlan49[ATLAS_PLAN_COUNT];
static unsigned changedSites,changedMaterial,changedTile,changedCollision,protectedCells,unchangedWater,unchangedGeometry,
    newCliffArt,newCrowns,newTreeParts,newTreeAnchors,protectedTrees,newBoulders,oldMaterial[4],currentMaterial[4],
    warmMat[4],coldMat[4],wetCoolMat[4],eligibleOpenPairs,newGradePairs,originalGradePairs,
    exactMaterial49,dryCold49,mixedCrowns49,cliffOverCrown49,materialContacts49,gradeLost49,gradeGained49,correctedCliffs49,newFoothillCrowns49,portalAdd49,optionalCapChanges49;

/* Independent material oracle from actual climate and existing ordinal
 * mountain rise. It never consults the new renderer or mutates the biome. */
static unsigned ExpectedMaterial49(const struct Cell49 *r,u8 field)
{
    if(!r->ordinary||!r->surface||r->c.waterform||r->c.valley!=255||r->c.elevation<179
       || (r->profile&0x70)>0x30 || (r->c.landform!=ATLAS_MOUNTAIN&&r->c.landform!=ATLAS_HILL))return 4;
    unsigned datum=179+(r->c.elevation-179)/4;
    int rise=(r->surface>datum)?(int)r->surface-(int)datum:0;
    int localTemp=r->c.temperature-rise/3;if(localTemp<0)localTemp=0;
    int fringe=((int)field-128)/32;
    int moisture=r->c.moisture;
    if(r->c.temperature<=55&&moisture>=78&&localTemp<=32+(moisture-100)/10+fringe
       &&(rise>=10||r->c.temperature<=25))return 3;
    int rock=28+(moisture-120)/7+((int)r->c.temperature-80)/12+fringe;
    if(r->c.elevation>195)rock-=(r->c.elevation-195)/5;
    if(rock<17)rock=17;
    if(rock>42)rock=42;
    if(rise>=rock||localTemp<31||(moisture<65&&r->c.biome!=ATLAS_DESERT))return 2;
    return r->c.biome==ATLAS_DESERT?1:0;
}
static void CheckArt49(int x,int y,const struct Cell49 *r,const struct AtlasMountainArt48 *art,bool8 wall)
{
    assert(r->ordinary);
    unsigned material=(r->sem>>2)&3;
    assert(art->faceMaterial==material);
    if(wall)
    {
        assert(!(r->sem&0x80)&&AtlasTiles_IsCliff(r->entry&1023));
        if(art->floorMaterial==(ATLAS_MOUNTAIN_CROWN_FLOOR49|2)||art->floorMaterial==(ATLAS_MOUNTAIN_CROWN_FLOOR49|3))
        {
            unsigned dir=AtlasMountainArt49_LowerDirection(art->native);
            assert(dir<4);const int dx[]={0,1,0,-1},dy[]={-1,0,1,0};
            int nx=x+dx[dir],ny=y+dy[dir];struct AtlasMountainNeighbor48 n;
            assert(MountainRead48(map,nx,ny,&n));
            assert(n.ordinary&&!(n.entry&0xc00)&&!(n.semantic&3)&&((n.semantic>>2)&3)==(art->floorMaterial&3));
            assert((n.semantic>>8)<(r->sem>>8)&&AtlasMountainArt48_CrownId(n.entry&1023));
            struct AtlasMountainArt48 low;
            assert(AtlasStream_MountainCrown48(map,nx,ny,n.entry&1023,&low));
            cliffOverCrown49++;
        }
    }
    else
    {
        assert(!(r->entry&0xc00)&&material>=2&&art->native==ATLAS_MOUNTAIN_TOP48);
        u16 id=r->entry&1023;
        unsigned interior=AtlasMountainArt49_InteriorMask(id,material,gAtlasPrimaryMetatiles,gAtlasNatureMetatiles);
        assert(interior&&AtlasClimb_OrdinaryCell(r->entry,r->sem));
        if(!AtlasMountainArt48_CrownId(id))
        {
            const u16 *base=id<512?gAtlasPrimaryMetatiles+id*8:gAtlasNatureMetatiles+(id-512)*8;
            const u16 *pure=material==2?gAtlasPrimaryMetatiles+ATLAS_ROCK_FLOOR_FIRST*8:
                gAtlasNatureMetatiles+(ATLAS_NATURE_SNOW_FIRST-512)*8;
            unsigned mask=0;for(unsigned q=0;q<4;q++)if(base[q]==pure[q])mask|=1u<<q;
            assert(mask==interior);
            if(mask!=15)mixedCrowns49++;
        }
    }
}
static void CheckTree49(s32 x,s32 y,u16 entry,bool8 owner)
{
    unsigned first=AtlasVegetation_First(entry),part=AtlasVegetation_Part(entry);
    s32 ax=x-(s32)(part%3),ay=y-(s32)(part/3);
    unsigned min=255,max=0,tier=99;
    for(unsigned i=0;i<9;i++)
    {
        s32 px=ax+(s32)(i%3),py=ay+(s32)(i/3);
        u16 t=AtlasTerrain_Tile(px,py),floor,s=AtlasTiles_Describe(px,py,&floor);
        assert((t&1023)==first+i&&(t&0xFC00)==0x3400);
        assert(!(s&3));
        if(owner || AtlasVegetation_HighlandHaloRequired49(s))
        {
            assert(!(s&0x8F));
            if(tier==99)tier=(s>>4)&7;
            assert(((s>>4)&7)==tier);
        }
        if((s>>8)<min)min=s>>8;
        if((s>>8)>max)max=s>>8;
    }
    assert(max-min<=2); // original complete native crown contract
    u16 centerFloor,centerSem=AtlasTiles_Describe(ax+1,ay+1,&centerFloor);
    bool8 raised=AtlasVegetation_HighlandHaloRequired49(centerSem);
    if(owner||raised)
    {
        if(owner){newTreeParts++;newTreeAnchors+=part==0;}
        else newFoothillCrowns49+=part==0;
        if(part==0)
        {
            u16 floor,center=AtlasTiles_Describe(ax+1,ay+1,&floor);
            assert(((center>>4)&7)>=1&&((center>>4)&7)<=2&&(center>>8)>164);
            bool8 pass[25]={0},reached[25]={0};unsigned queue[25],head=0,tail=0,open=0;
            for(int dy=-1;dy<=3;dy++)for(int dx=-1;dx<=3;dx++)
            {
                u16 sem=AtlasTiles_Describe(ax+dx,ay+dy,&floor);
                assert((sem&255)==(center&255)&&(sem>>10)==(center>>10));
                if(dx>=0&&dx<3&&dy>=0&&dy<3){assert(!(floor&PACK_COLLISION(2)));continue;}
                u16 tile=AtlasTerrain_Tile(ax+dx,ay+dy);
                unsigned at=(dy+1)*5+dx+1;pass[at]=!(tile&0xc00);open+=pass[at];
                if(!pass[at]&&!AtlasVegetation_IsTree(tile)&&!AtlasVegetation_IsBoulder(tile))
                {
                    // A true precipice can approach the grove from outside
                    // the sampling halo. Verify it is the actual underlying
                    // 3x3 cliff stencil, not obstruction from tree ownership.
                    assert(AtlasTiles_IsCliff(tile&1023));
                    u16 nine[9],ignored;
                    for(unsigned i=0;i<9;i++)nine[i]=AtlasTiles_Describe(ax+dx+(s32)(i%3)-1,ay+dy+(s32)(i/3)-1,&ignored);
                    if(AtlasVegetation_IsTree(floor))floor=AtlasVegetation_RejectRaised49(floor);
                    u16 physical=AtlasTiles_Render(floor,nine);
                    assert((physical&0xc00)&&AtlasTiles_IsCliff(physical&1023));
                }
            }
            // Real stencil corners or independently valid neighbor objects may
            // occupy the outside halo; require a connected opposite-side bypass.
            for(unsigned a=0;a<25;a++)if(pass[a]){queue[tail++]=a;reached[a]=TRUE;break;}
            unsigned sides=0;
            while(head<tail)
            {
                unsigned a=queue[head++];int x=a%5,y=a/5;
                sides|=(x==0?1:0)|(x==4?2:0)|(y==0?4:0)|(y==4?8:0);
                const int dx[]={1,-1,0,0},dy[]={0,0,1,-1};
                for(unsigned k=0;k<4;k++)
                {
                    int nx=x+dx[k],ny=y+dy[k];if(nx<0||nx>=5||ny<0||ny>=5)continue;
                    unsigned n=ny*5+nx;if(pass[n]&&!reached[n]){reached[n]=TRUE;queue[tail++]=n;}
                }
            }
            if((sides&3)!=3&&(sides&12)!=12)
                fprintf(stderr,"raised tree %d,%d bypass sides%u connected%u open%u owner%u\n",ax,ay,sides,tail,open,owner);
            assert(((sides&3)==3||(sides&12)==12)&&tail==open&&open>=8);
        }
    }
    else protectedTrees++;
}
static void Record49(s32 wx,s32 wy,struct Cell49 dest[AREA49],u32 *physical,u32 *visual,u32 *protected,bool8 current)
{
    s32 cx=AtlasTerrain_FloorDiv(wx,20),cy=AtlasTerrain_FloorDiv(wy,20);
    AtlasStream_Reset();assert(AtlasStream_Load(map,cx,cy));memcpy(saved,map,sizeof(map));Capture();
    *physical=*visual=*protected=2166136261u;
    Feed(physical,gAtlasPlanStats.checksum);Feed(physical,gAtlasPlanStats.habitatChecksum);
    for(int y=7;y<27;y++)
    {
        u16 row[20];AtlasTiles_FillRow(row,cx*20,cy*20+y-7,20);
        for(int x=7;x<27;x++)
        {
            s32 a=cx*20+x-7,b=cy*20+y-7;
            struct Cell49 *r=&dest[(y-7)*N49+x-7];
            memset(r,0,sizeof(*r));
            AtlasTerrain_Sample(a,b,&r->c);struct AtlasCell wrap;AtlasTerrain_Sample(a+ATLAS_WORLD_WIDTH,b,&wrap);
            assert(!memcmp(&r->c,&wrap,sizeof(wrap)));
            const u8 *p=(const u8 *)&r->c;for(unsigned i=0;i<sizeof(r->c);i++)Feed(physical,p[i]);
            u16 words[8];assert(AtlasStream_ReadLocalSemantics(map,x,y,&r->entry,&r->sem));
            u16 point=AtlasTerrain_Tile(a,b),wrapped=AtlasTerrain_Tile(a-ATLAS_WORLD_WIDTH,b);
            if(r->entry!=row[x-7]||r->entry!=point||r->entry!=wrapped)
                fprintf(stderr,"Gen%u seed%u (%d,%d) stream%04x row%04x point%04x wrap%04x semantic%04x\n",AtlasWorld_Generation(),gAtlasWorldSeed,a,b,r->entry,row[x-7],point,wrapped,r->sem);
            assert(r->entry==row[x-7]&&r->entry==point&&r->entry==wrapped);
            assert(r->sem==AtlasTiles_Describe(a,b,&r->floor));
            r->profile=AtlasMountain_ProfileArt48(a,b,&r->c,&r->surface,&r->ordinary);
            Feed(physical,r->sem);Feed(physical,r->profile);Feed(physical,r->surface);Feed(physical,r->ordinary);
            r->swim=AtlasStream_Swimmable(map,x,y);r->depth=AtlasStream_Depth(map,x,y);
            r->ford=AtlasStream_Ford(map,x,y,NULL);
            Feed(physical,r->swim);Feed(physical,r->depth);Feed(physical,r->ford);Feed(physical,r->entry&0xFC00);
            for(unsigned k=0;k<2;k++)
            {
                r->grade[k]=AtlasStream_Grade(map,x,y,x+(k==0),y+(k==1));Feed(physical,(u8)r->grade[k]);
                assert(r->grade[k]==-AtlasStream_Grade(map,x+(k==0),y+(k==1),x,y));
            }
            Feed(visual,r->entry);Feed(visual,r->floor);
            Feed(visual,AtlasRules_Attributes(r->entry));Feed(visual,AtlasRules_Placement(r->entry));
            u16 id=r->entry&1023;
            bool8 drawn=AtlasStream_Slope(map,x,y,id,words);Feed(visual,drawn);
            if(drawn){assert(!(r->entry&0xc00));for(unsigned q=0;q<4;q++)Feed(visual,words[q]);}
            drawn=AtlasStream_GroundOverlay(map,x,y,id,words);Feed(visual,drawn);
            if(drawn)for(unsigned q=0;q<4;q++)Feed(visual,words[q]);
            drawn=AtlasStream_Pine(map,x,y,id,words);Feed(visual,drawn);
            if(drawn)for(unsigned q=0;q<4;q++)Feed(visual,words[q]);
            Feed(visual,AtlasStream_WarmFoliage(map,x,y,id));
            struct AtlasMountainArt48 art;
            drawn=AtlasStream_MountainArt48(map,x,y,id,&art);Feed(visual,drawn);
            if(drawn)
            {
                assert((r->entry&0xc00)&&AtlasTiles_IsCliff(id)&&!(r->sem&0x83));
                Feed(visual,art.native);Feed(visual,art.faceMaterial);Feed(visual,art.floorMaterial);
                if(current){CheckArt49(x,y,r,&art,TRUE);newCliffArt++;}
            }
            drawn=AtlasStream_MountainCrown48(map,x,y,id,&art);Feed(visual,drawn);
            if(drawn)
            {
                assert(!(r->entry&0xc00)&&!(r->sem&3)&&((r->sem>>4)&7)>=2);
                Feed(visual,art.native);Feed(visual,art.faceMaterial);Feed(visual,art.floorMaterial);
                if(current){CheckArt49(x,y,r,&art,FALSE);newCrowns++;}
            }
            r->waterDraw=AtlasStream_SurfaceWater(map,x,y,words);Feed(protected,r->waterDraw);
            if(r->waterDraw)for(unsigned q=0;q<4;q++){r->water[q]=words[q];Feed(protected,words[q]);}
            r->caveDraw=AtlasStream_CaveArt(map,x,y,&r->caveBase);Feed(protected,r->caveDraw);if(r->caveDraw)Feed(protected,r->caveBase);
            struct AtlasCaveFacade45 f;drawn=AtlasStream_CaveFacade45(map,x,y,&f);Feed(protected,drawn);
            if(drawn){Feed(protected,(u8)f.dx);Feed(protected,(u8)f.dy);Feed(protected,f.material);Feed(protected,f.roof);Feed(protected,f.solid);Feed(protected,f.dry);for(unsigned q=0;q<4;q++)Feed(protected,f.floor[q]);}
            u16 southEntry,southSem;
            assert(AtlasStream_ReadLocalSemantics(map,x,y+1,&southEntry,&southSem));
            r->mouthBelow=(southEntry&1023)==ATLAS_CAVE_MOUTH;
            if(r->mouthBelow&&r->entry==AtlasCaveArt_CrownEntry45()
               &&AtlasStream_CaveRoof45(map,x,y+1))
            {
                u16 halo[25],ignored;
                for(unsigned h=0;h<25;h++)
                    halo[h]=AtlasTiles_Describe(a+(s32)(h%5)-2,b+(s32)(h/5)-2,&ignored);
                r->optionalCap=AtlasCaveArt_Crown45(a,b,halo,r->entry,TRUE);
            }
            if(current)
            {
                unsigned expected=ExpectedMaterial49(r,AtlasTerrain_ScreeNoise(a,b));
                unsigned actual=(r->sem>>2)&3;
                assert(expected==AtlasMountainCover49_Select(&r->c,r->surface,r->profile,r->ordinary,AtlasTerrain_ScreeNoise(a,b)));
                if(expected!=4)
                {
                    assert(expected==actual);exactMaterial49++;
                    if(r->c.temperature<=30&&r->c.moisture<78){assert(actual==2);dryCold49++;}
                }
                if(AtlasVegetation_IsTree(r->entry))CheckTree49(a,b,r->entry,r->ordinary);
                if(AtlasVegetation_IsBoulder(r->entry)&&r->ordinary)
                {
                    assert((r->entry&0xFC00)==0x3400&&!(r->sem&0x83));
                    newBoulders++;
                }
            }
        }
    }
    Refusal(17,17);assert(!memcmp(saved,map,sizeof(map)));NoMutation();
}
static bool8 Object49(u16 e){return AtlasVegetation_IsTree(e)||AtlasVegetation_IsBoulder(e);}
static bool8 CorrectedFace49(s32 x,s32 y,const struct Cell49 *old,const struct Cell49 *now)
{
    if((old->entry&0xc00)||!(now->entry&0xc00)
       || !(AtlasTiles_IsCliff(now->entry&1023)||(now->entry&1023)==ATLAS_CAVE_MOUTH)
       || !(AtlasVegetation_IsTree(old->floor)||AtlasVegetation_IsTree(now->floor))
       || !AtlasVegetation_HighlandHaloRequired49(now->sem))return FALSE;
    u16 nine[9],floor;
    for(unsigned i=0;i<9;i++)nine[i]=AtlasTiles_Describe(x+(s32)(i%3)-1,y+(s32)(i/3)-1,&floor);
    floor=now->floor;
    if(AtlasVegetation_IsTree(floor))floor=AtlasVegetation_RejectRaised49(floor);
    u16 physical=AtlasTiles_Render(floor,nine);
    return !!(physical&0xc00)&& (AtlasTiles_IsCliff(physical&1023)||(physical&1023)==ATLAS_CAVE_MOUTH);
}
static void Pair49(unsigned i)
{
    u32 seed=frozen48[i].seed; s32 x=frozen48[i].x,y=frozen48[i].y;
    u32 ph,vi,co;
    Begin(seed,48);memcpy(oldPlan49,gAtlasPlan,sizeof(oldPlan49));
    Record49(x,y,old49,&ph,&vi,&co,FALSE);
    if(ph!=frozen48[i].physical||vi!=frozen48[i].visual||co!=frozen48[i].contacts)
        fprintf(stderr,"Gen48 frozen mismatch site%u (%d,%d) got %08x/%08x/%08x expected %08x/%08x/%08x\n",i,x,y,ph,vi,co,frozen48[i].physical,frozen48[i].visual,frozen48[i].contacts);
    assert(ph==frozen48[i].physical&&vi==frozen48[i].visual&&co==frozen48[i].contacts);
    Begin(seed,49);assert(!memcmp(oldPlan49,gAtlasPlan,sizeof(oldPlan49)));
    Record49(x,y,new49,&ph,&vi,&co,TRUE);
    unsigned local=0,localProtected=0,localTrees=0,localMat[4]={0};
    s32 cx=AtlasTerrain_FloorDiv(x,20),cy=AtlasTerrain_FloorDiv(y,20);
    for(unsigned j=0;j<AREA49;j++)
    {
        const struct Cell49 *a=&old49[j],*b=&new49[j];
        assert(!memcmp(&a->c,&b->c,sizeof(a->c)));
        assert(a->profile==b->profile&&a->surface==b->surface&&a->ordinary==b->ordinary);
        assert((a->sem&~12u)==(b->sem&~12u)); // material only
        assert(a->swim==b->swim&&a->depth==b->depth&&a->ford==b->ford);
        unchangedGeometry++;
        unsigned oldMat=(a->sem>>2)&3,mat=(b->sem>>2)&3;
        localMat[mat]++;
        if(b->ordinary)
        {
            oldMaterial[oldMat]++;currentMaterial[mat]++;
            if(b->c.temperature>=100)warmMat[mat]++;
            if(b->c.temperature<=55)coldMat[mat]++;
            if(b->c.temperature>55&&b->c.temperature<100&&b->c.moisture>=100)wetCoolMat[mat]++;
            if(oldMat!=mat){local++;changedMaterial++;}
            localTrees+=AtlasVegetation_IsTree(b->entry);
        }
        else
        {
            assert(oldMat==mat&&a->floor==b->floor);
            localProtected++;protectedCells++;
        }
        if(a->entry!=b->entry)changedTile++;
        s32 px=cx*20+(s32)(j%N49),py=cy*20+(s32)(j/N49);
        bool8 corrected=CorrectedFace49(px,py,a,b);
        if(corrected)correctedCliffs49++;
        bool8 capChange=(a->optionalCap||b->optionalCap)&&a->mouthBelow&&b->mouthBelow;
        if(capChange&&((a->entry^b->entry)&0xc00))optionalCapChanges49++;
        if((a->entry^b->entry)&0xC00)
        {
            if(!(Object49(a->entry)||Object49(b->entry)||corrected||capChange))
                fprintf(stderr,"unexpected collision delta seed%u (%d,%d): %04x/%04x raw%04x/%04x sem%04x/%04x\n",seed,px,py,a->entry,b->entry,a->floor,b->floor,a->sem,b->sem);
            assert(Object49(a->entry)||Object49(b->entry)||corrected||capChange);
            changedCollision++;
        }
        if(AtlasTiles_IsCliff(a->entry&1023)!=AtlasTiles_IsCliff(b->entry&1023))
        {
            bool8 portal=(a->entry&1023)==ATLAS_CAVE_MOUTH||(b->entry&1023)==ATLAS_CAVE_MOUTH;
            assert(corrected||portal||capChange);
        }
        if((a->entry&1023)==ATLAS_CAVE_MOUTH)
            assert((b->entry&1023)==ATLAS_CAVE_MOUTH);
        else if((b->entry&1023)==ATLAS_CAVE_MOUTH)
        {
            assert(b->caveDraw&&AtlasTiles_IsCliff(b->caveBase&1023)&&(b->entry&0xc00));
            portalAdd49++;
        }
        if(b->c.waterform)
        {
            assert(a->entry==b->entry&&a->waterDraw==b->waterDraw&&!memcmp(a->water,b->water,sizeof(a->water)));
            unchangedWater++;
        }
        for(unsigned k=0;k<2;k++)
        {
            if((k==0&&j%N49==N49-1)||(k==1&&j/N49==N49-1))continue;
            unsigned ni=j+(k==0?1:N49);
            const struct Cell49 *na=&old49[ni],*nb=&new49[ni];
            if(!b->ordinary||!nb->ordinary)continue;
            if(((a->entry|na->entry|b->entry|nb->entry)&0xc00)||((a->sem|na->sem|b->sem|nb->sem)&3))continue;
            eligibleOpenPairs++;
            originalGradePairs+=!!a->grade[k];newGradePairs+=!!b->grade[k];
            if(a->grade[k]&&b->grade[k])assert(a->grade[k]==b->grade[k]);
            int delta=(int)(nb->sem>>8)-(int)(b->sem>>8);
            if(b->grade[k])assert(delta&&(delta>0)==(b->grade[k]>0));
            materialContacts49+=((b->sem^nb->sem)&12)!=0;
            gradeLost49+=a->grade[k]&&!b->grade[k];gradeGained49+=!a->grade[k]&&b->grade[k];
            if(a->grade[k]!=b->grade[k]&&AtlasClimb_FloorPair(a->entry,na->entry,a->sem,na->sem)&&AtlasClimb_FloorPair(b->entry,nb->entry,b->sem,nb->sem))
                assert(!"ordinary terrain material erased a valid signed grade");
        }

    }
    changedSites+=!!local;
    printf("PASS Gen48 immutable seed%u (%d,%d), Gen49 %u changed materials, %u protected; green/sand/rock/snow %u/%u/%u/%u; %u native ordinary crown parts; %08x/%08x/%08x\n",
        seed,x,y,local,localProtected,localMat[0],localMat[1],localMat[2],localMat[3],localTrees,ph,vi,co);
}
enum{L=80,A=L*L};
static u16 entry[A],sem[A];
static u16 q[A];static bool8 seen[A];
static u32 Grid(s32 wx,s32 wy)
{
    s32 cx=AtlasTerrain_FloorDiv(wx,20)-2,cy=AtlasTerrain_FloorDiv(wy,20)-2;
    u32 h=2166136261u;
    Feed(&h,gAtlasPlanStats.checksum);Feed(&h,gAtlasPlanStats.habitatChecksum);
    for(int j=0;j<4;j++)for(int i=0;i<4;i++)
    {
        AtlasStream_Reset();assert(AtlasStream_Load(map,cx+i,cy+j));
        for(int y=7;y<27;y++)for(int x=7;x<27;x++)
        {
            unsigned at=(j*20+y-7)*L+i*20+x-7;
            assert(AtlasStream_ReadLocalSemantics(map,x,y,&entry[at],&sem[at]));
        }
    }
    for(unsigned i=0;i<A;i++){Feed(&h,entry[i]);Feed(&h,sem[i]);}
    return h;
}
struct Stats49{unsigned count[4],largest[4],tiny[4],contacts,trees,cliff;};
static struct Stats49 Stats(void)
{
    unsigned n[4]={0},largest[4]={0},tiny[4]={0},contacts=0,trees=0,cliff=0;
    memset(seen,0,sizeof(seen));
    for(unsigned a=0;a<A;a++)
    {
        if(sem[a]&3)continue;
        unsigned mat=(sem[a]>>2)&3;
        n[mat]++;trees+=AtlasVegetation_IsTree(entry[a]);cliff+=AtlasTiles_IsCliff(entry[a]&1023);
        if(a%L<L-1&&!(sem[a+1]&3))contacts+=((sem[a]^sem[a+1])&12)!=0;
        if(a/L<L-1&&!(sem[a+L]&3))contacts+=((sem[a]^sem[a+L])&12)!=0;
        if(seen[a])continue;
        unsigned head=0,tail=1;q[0]=a;seen[a]=TRUE;
        while(head<tail)
        {
            unsigned at=q[head++];int x=at%L,y=at/L;
            const int dx[]={1,-1,0,0},dy[]={0,0,1,-1};
            for(unsigned k=0;k<4;k++)
            {int nx=x+dx[k],ny=y+dy[k];if(nx<0||ny<0||nx>=L||ny>=L)continue;unsigned p=ny*L+nx;
             if(!seen[p]&&!(sem[p]&3)&&((sem[p]>>2)&3)==mat){seen[p]=TRUE;q[tail++]=p;}}
        }
        if(tail>largest[mat])largest[mat]=tail;
        tiny[mat]+=tail<=3;
    }
    struct Stats49 out={.contacts=contacts,.trees=trees,.cliff=cliff};
    memcpy(out.count,n,sizeof(n));memcpy(out.largest,largest,sizeof(largest));memcpy(out.tiny,tiny,sizeof(tiny));
    return out;
}
static void Broad49(void)
{
    const struct{u32 seed;s32 x,y;u32 hash;} sites[]={
        {0u,13358333,-638410,0x3b98b818u},
        {42u,36735416,-638410,0xd99a8d24u},
        {1571784640u,0,638375,0xaa69e50eu},
        {2928217779u,28386458,-1064005,0x914b51a1u},
        {2928217779u,28386458,-1915195,0x72366ba2u},
        {0u,4174479,-8299120,0x3de7ecedu},
        {42u,4591927,-4043170,0xf22ff002u},
        {2928217779u,15027891,1914905,0x54cb1143u},
    };
    unsigned warmMixed=0,snowMixed=0,green=0,rock=0,snow=0;
    for(unsigned i=0;i<sizeof(sites)/sizeof(*sites);i++)
    {
        Begin(sites[i].seed,48);assert(Grid(sites[i].x,sites[i].y)==sites[i].hash);
        struct Stats49 old=Stats();
        Begin(sites[i].seed,49);u32 h=Grid(sites[i].x,sites[i].y);struct Stats49 now=Stats();
        s32 x0=(AtlasTerrain_FloorDiv(sites[i].x,20)-2)*20,y0=(AtlasTerrain_FloorDiv(sites[i].y,20)-2)*20;
        for(unsigned j=0;j<A;j++)if(AtlasVegetation_IsTree(entry[j]))
        {
            s32 x=x0+(s32)(j%L),y=y0+(s32)(j/L);struct AtlasCell c;bool8 owner;
            AtlasTerrain_Sample(x,y,&c);AtlasMountain_ProfileArt48(x,y,&c,NULL,&owner);
            CheckTree49(x,y,entry[j],owner);
        }
        printf("80x80 actual seed%u (%d,%d), Gen48 green/rock/snow %u/%u/%u (largest%u/%u/%u) -> Gen49 %u/%u/%u (largest%u/%u/%u), material contacts%u→%u tiny components%u/%u/%u, tree parts%u→%u native cliff%u→%u hash%08x\n",
            sites[i].seed,sites[i].x,sites[i].y,old.count[0],old.count[2],old.count[3],old.largest[0],old.largest[2],old.largest[3],
            now.count[0],now.count[2],now.count[3],now.largest[0],now.largest[2],now.largest[3],old.contacts,now.contacts,now.tiny[0],now.tiny[2],now.tiny[3],old.trees,now.trees,old.cliff,now.cliff,h);
        if(i<4)
        {
            assert(!now.count[3]);green+=now.count[0];rock+=now.count[2];
            warmMixed+=now.largest[0]>=100&&now.largest[2]>=100&&now.contacts>=10;
        }
        else
        {
            snow+=now.count[3];snowMixed+=now.largest[2]>=100&&now.largest[3]>=100&&now.contacts>=10;
        }
    }
    printf("PASS 51,200 large actual Gen48 cover cells independently frozen; %u warm and %u snowy coherent mixed mountain windows, warm green%u/rock%u and actual snowy%u\n",warmMixed,snowMixed,green,rock,snow);
    assert(warmMixed&&snowMixed&&green&&rock&&snow);
}
struct Replay49
{
    struct AtlasMountainNeighbor48 neighbor;
    struct AtlasMountainArt48 wall,crown;
    u16 slope[4],overlay[4],pine[4];
    u8 hasWall,hasCrown,hasSlope,hasOverlay,hasPine,warm;
    s8 east,south;
};
static struct Replay49 Read49(int x,int y)
{
    struct Replay49 r={0};assert(MountainRead48(map,x,y,&r.neighbor));
    unsigned id=r.neighbor.entry&1023;
    r.hasWall=AtlasStream_MountainArt48(map,x,y,id,&r.wall);
    r.hasCrown=AtlasStream_MountainCrown48(map,x,y,id,&r.crown);
    r.hasSlope=AtlasStream_Slope(map,x,y,id,r.slope);
    r.hasOverlay=AtlasStream_GroundOverlay(map,x,y,id,r.overlay);
    r.hasPine=AtlasStream_Pine(map,x,y,id,r.pine);
    r.warm=AtlasStream_WarmFoliage(map,x,y,id);
    r.east=AtlasStream_Grade(map,x,y,x+1,y);
    r.south=AtlasStream_Grade(map,x,y,x,y+1);
    return r;
}
static void Same49(const struct Replay49 *a,const struct Replay49 *b,bool8 all)
{
    assert(a->neighbor.entry==b->neighbor.entry&&a->neighbor.semantic==b->neighbor.semantic&&a->neighbor.ordinary==b->neighbor.ordinary);
    assert(a->hasWall==b->hasWall&&a->hasCrown==b->hasCrown);
    if(a->hasWall)assert(!memcmp(&a->wall,&b->wall,sizeof(a->wall)));
    if(a->hasCrown)assert(!memcmp(&a->crown,&b->crown,sizeof(a->crown)));
    if(all)
    {
        assert(a->hasSlope==b->hasSlope&&a->hasOverlay==b->hasOverlay&&a->hasPine==b->hasPine&&a->warm==b->warm&&a->east==b->east&&a->south==b->south);
        if(a->hasSlope)assert(!memcmp(a->slope,b->slope,sizeof(a->slope)));
        if(a->hasOverlay)assert(!memcmp(a->overlay,b->overlay,sizeof(a->overlay)));
        if(a->hasPine)assert(!memcmp(a->pine,b->pine,sizeof(a->pine)));
    }
}
static void Warm49(s32 endX,s32 y)
{
    struct Sample{s32 x,y;struct Replay49 r;} samples[41*25];
    unsigned n=0;s32 start=endX-40,cx=AtlasTerrain_FloorDiv(start,20),cy=AtlasTerrain_FloorDiv(y,20);
    AtlasWater_Reset();AtlasStream_Reset();assert(AtlasStream_Load(map,cx,cy));
    for(unsigned f=0;f<80;f++)AtlasStream_Tick(cx,cy,start-cx*20,y-cy*20);
    for(s32 x=start;x<=endX;x++)
    {
        if(x!=start)
        {
            assert(AtlasStream_CanStep(4));s32 nx=AtlasTerrain_FloorDiv(x,20);
            if(nx!=cx){cx=nx;assert(AtlasStream_Load(map,cx,cy));}
            for(unsigned f=0;f<8;f++)AtlasStream_Tick(cx,cy,x-cx*20,y-cy*20);
        }
        for(int dy=-2;dy<=2;dy++)for(int dx=-2;dx<=2;dx++)
        {
            struct Sample *s=&samples[n++];s->x=x+dx;s->y=y+dy;
            s->r=Read49(s->x-cx*20+7,s->y-cy*20+7);
        }
    }
    unsigned hits=gAtlasCacheHits;
    assert(gAtlasCacheMisses==1&&hits==2&&!gAtlasStreamWaits);
    cx=AtlasTerrain_FloorDiv(start,20);AtlasStream_Reset();assert(AtlasStream_Load(map,cx,cy));
    for(unsigned i=0;i<n;i++)
    {
        struct Sample *s=&samples[i];int x=s->x-cx*20+7,y=s->y-cy*20+7;
        if(x<3||x>=32){cx=AtlasTerrain_FloorDiv(s->x,20);AtlasStream_Reset();assert(AtlasStream_Load(map,cx,cy));x=s->x-cx*20+7;}
        struct Replay49 replay=Read49(x,y);Same49(&s->r,&replay,TRUE);
    }
    printf("PASS 40 warmed ready-ring terrain steps, %u exact cold cover/foliage/grade/role comparisons at (%d,%d), two seams, no frontier waits\n",n,endX,y);
}
static void Apron49(s32 cx,s32 cy)
{
    struct Replay49 samples[80];unsigned n=0;
    AtlasStream_Reset();assert(AtlasStream_Load(map,cx,cy));
    for(unsigned side=0;side<4;side++)for(int p=7;p<27;p++)
    {
        int x=side==0?0:side==1?34:p,y=side==2?0:side==3?33:p;
        samples[n++]=Read49(x,y);
    }
    n=0;
    for(unsigned side=0;side<4;side++)
    {
        s32 nx=cx+(side==0?-1:side==1?1:0),ny=cy+(side==2?-1:side==3?1:0);
        AtlasStream_Reset();assert(AtlasStream_Load(map,nx,ny));
        for(int p=7;p<27;p++)
        {
            int x=(side==0?0:side==1?34:p)+(cx-nx)*20,y=(side==2?0:side==3?33:p)+(cy-ny)*20;
            struct Replay49 now=Read49(x,y);Same49(&samples[n++],&now,FALSE);
        }
    }
    printf("PASS %u exact cover owner/cliff/crown roles across four ready apron boundaries\n",n);
}
static void NaturalCameras49(void)
{
    const struct{u32 seed;u8 type,visit;s32 sx,sy,tx,ty;const char *path;} routes[]={
        {1571784640u,ATLAS_GEO_MOUNTAIN,1,40074752,638119,40074757,638118,"EEEENE"},
        {2928217779u,ATLAS_GEO_RIDGE,2,15027893,1914904,15027891,1914905,"WWS"}
    };
    for(unsigned i=0;i<2;i++)for(unsigned g=48;g<=49;g++)
    {
        Begin(routes[i].seed,g);
        for(unsigned j=0;j<routes[i].visit;j++)
        {
            AtlasGeo_Begin(routes[i].type);unsigned steps=0;while(!AtlasGeo_Step())assert(++steps<ATLAS_GEO_SEARCH_STEPS);
            assert(gAtlasGeoStatus==1);
        }
        s32 x=gAtlasGeoResult.x,y=gAtlasGeoResult.y,cx=-999999,cy=-999999;
        assert(x==routes[i].sx&&y==routes[i].sy);
        const char *path=routes[i].path;
        for(unsigned p=0;;p++)
        {
            s32 nx=AtlasTerrain_FloorDiv(x,20),ny=AtlasTerrain_FloorDiv(y,20);
            if(nx!=cx||ny!=cy){cx=nx;cy=ny;assert(AtlasStream_Load(map,cx,cy));}
            u16 e,s;assert(AtlasStream_ReadLocalSemantics(map,x-sMapX,y-sMapY,&e,&s));assert(!(e&0xc00)&&!(s&3));
            if(!path[p])break;
            x+=(path[p]=='E')-(path[p]=='W');y+=(path[p]=='S')-(path[p]=='N');
        }
        assert(x==routes[i].tx&&y==routes[i].ty);
        unsigned mat[4]={0},trees=0,cliffs=0;
        for(int dy=-4;dy<=4;dy++)for(int dx=-6;dx<=6;dx++)
        {
            u16 e,s;assert(AtlasStream_ReadLocalSemantics(map,x-sMapX+dx,y-sMapY+dy,&e,&s));
            mat[(s>>2)&3]++;trees+=AtlasVegetation_IsTree(e);cliffs+=AtlasTiles_IsCliff(e&1023);
            if(g==49&&AtlasVegetation_IsTree(e))
            {
                struct AtlasCell c;bool8 owner;
                AtlasTerrain_Sample(x+dx,y+dy,&c);AtlasMountain_ProfileArt48(x+dx,y+dy,&c,NULL,&owner);
                CheckTree49(x+dx,y+dy,e,owner);
            }
        }
        if(g==48)assert(mat[2]==117&&!trees);
        else if(i==0)assert(mat[0]>=100&&trees>=9&&cliffs);
        else assert(mat[2]>=25&&mat[3]>=25&&cliffs);
        printf("PASS genuine Gen%u shared GEO%u visit%u, path %s to (%d,%d), green/sand/rock/snow%u/%u/%u/%u tree parts%u cliffs%u\n",
            g,routes[i].type,routes[i].visit,path,x,y,mat[0],mat[1],mat[2],mat[3],trees,cliffs);
    }
}
int main(void)
{
    setbuf(stdout,NULL);
    for(unsigned i=0;i<sizeof(frozen48)/sizeof(*frozen48);i++)Pair49(i);
    printf("Gen49 %u immutable physical terrain cells; %u sites and %u materials changed, %u tiles, %u collision changes owned by complete cover; %u protected, %u water unchanged\n",
        unchangedGeometry,changedSites,changedMaterial,changedTile,changedCollision,protectedCells,unchangedWater);
    printf("Gen49 ordinary material counts old green/sand/rock/snow=%u/%u/%u/%u -> %u/%u/%u/%u; warm=%u/%u/%u/%u cold=%u/%u/%u/%u cool wet=%u/%u/%u/%u\n",
        oldMaterial[0],oldMaterial[1],oldMaterial[2],oldMaterial[3],currentMaterial[0],currentMaterial[1],currentMaterial[2],currentMaterial[3],
        warmMat[0],warmMat[1],warmMat[2],warmMat[3],coldMat[0],coldMat[1],coldMat[2],coldMat[3],wetCoolMat[0],wetCoolMat[1],wetCoolMat[2],wetCoolMat[3]);
    printf("Gen49 %u ordinary tree parts/%u anchors, %u protected tree parts, %u highland boulders; %u native cliff art, %u actual open crowns, %u eligible open pairs signed grade %u→%u\n",
        newTreeParts,newTreeAnchors,protectedTrees,newBoulders,newCliffArt,newCrowns,eligibleOpenPairs,originalGradePairs,newGradePairs);
    printf("Gen49 %u genuine corrected raised-cliff cells from raw tree rejection, %u lower foothill crown anchors, %u newly valid cave mouths, %u optional actual crown changes above same retained cave mouth\n",correctedCliffs49,newFoothillCrowns49,portalAdd49,optionalCapChanges49);
    printf("Gen49 %u exact eligible climate policy matches, %u dry-cold rock, %u mixed material contacts, %u mixed crown interiors, %u cliff lower crown roles, grades lost %u gained %u\n",exactMaterial49,dryCold49,materialContacts49,mixedCrowns49,cliffOverCrown49,gradeLost49,gradeGained49);
    Broad49();
    NaturalCameras49();
    Begin(1571784640u,49);Warm49(40074757,638118);Apron49(40074757/20,638118/20);
    Begin(1571784640u,49);Warm49(0,638375);Apron49(0,638375/20);
    Begin(2928217779u,49);Warm49(15027891,1914905);Apron49(15027891/20,1914905/20);
    printf("PASS actual connected raised crown receipts: %u ordinary components/%u anchors, %u lower foothill anchors, %u older protected lowland tree parts\n",newTreeParts,newTreeAnchors,newFoothillCrowns49,protectedTrees);
    assert(newTreeAnchors&&mixedCrowns49&&cliffOverCrown49);
    assert(exactMaterial49&&dryCold49&&materialContacts49&&changedSites&&changedMaterial&&changedTile&&protectedCells&&unchangedWater&&warmMat[0]&&warmMat[2]&&!warmMat[3]&&coldMat[2]&&coldMat[3]&&newCliffArt&&newCrowns&&eligibleOpenPairs&&newGradePairs&&protectedTrees);
    return 0;
}
