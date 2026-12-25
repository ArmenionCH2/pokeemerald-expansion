/* Gen48 mountain evidence, including immutable Gen47 receipts executed
 * on c0c84d8ec697c00b8edff7cfb1a008c4b8dfd24e before any edits.
 * Actual native metatile IDs, physical profiles, slope/ground art, and
 * cave/water contact records are hashed separately. Reuse the live source
 * ("../../src/atlas_stream.c") and independent ring helpers, not Gen48 as
 * a reference for its own historical compatibility. */
#define main Historical40Contract
#include "test_underwater40.c"
#undef main
#include "atlas_geo.h"
#include "atlas_cave_art.h"
#include "atlas_cave_facade_art.h"
#include "atlas_climb.h"
#include "atlas_foliage.h"
#include "atlas_tile_rules.h"
#include "atlas_volcano.h"
#include "atlas_mesa.h"
#include "atlas_landscape.h"
#include "atlas_mountain_art48.h"

static const struct
{
    u32 seed;s32 x,y;u32 physical,visual,contacts;
} frozen47[]={
    {0u,32978489,3617412,0xfe6bce82u,0xf4959b16u,0x2786acc5u},
    {0u,32978497,3617308,0x0dd9b045u,0x6589612bu,0x2786acc5u},
    {0u,32978477,3617332,0xca601641u,0xf897ddc2u,0x2786acc5u},
    {0u,25046869,3617438,0x22d0d0a1u,0x0b85bcf9u,0x2786acc5u},
    {2928217779u,16697876,1489429,0xc5143031u,0xd018052cu,0x2786acc5u},
    {1704718496u,23377083,3191957,0x8db12131u,0x226d7e08u,0x2786acc5u},
    {3833228140u,29217219,-4681557,0xb575a4ccu,0x682b57c5u,0xa235c3c5u},
    {3833228140u,6731316,260424,0x14142a2cu,0x682b57c5u,0xa235c3c5u},
    {3833228140u,52143,-9949457,0xa44036c2u,0xed54759du,0x90ad77a5u},
    {3833228140u,12106019,-1915194,0x3d8b15dbu,0xabfaa763u,0x469b819eu},
    {3833228140u,0,212940,0x8d67a3e3u,0xf93a02cdu,0xaf28ef99u},
    {3833228140u,40074999,212940,0x3a196118u,0x44ec5c6du,0x2786acc5u},
    {0u,25046811,3617527,0xfd97fb9fu,0xcb526ebau,0x409ba118u},
    {1571784640u,2922085,3617526,0x08fbc877u,0x3053bc98u,0x2786acc5u},
    {2928217779u,1669737,3191940,0xf16b4948u,0x671e8360u,0x2786acc5u},
    {1704718496u,21289780,3191934,0xfc2eec0du,0x9dee0a42u,0xa69c5b07u},
    {3833228140u,22959595,3191934,0xab02a058u,0x9c0b7652u,0x94854754u},
    {42u,35900490,3617523,0xdaf3dd01u,0x338611f1u,0x48379324u},
    {4220706268u,11271032,3191932,0xca8b094bu,0xc0defd2cu,0x2786acc5u},
    {2928217779u,27546586,-124463,0x23466a3bu,0x61410551u,0xa5609f25u},
    {1571784640u,4183147,1128335,0x087235feu,0x72860edau,0x33aa02b8u},
    {42u,22545739,-468048,0xedceba51u,0x4a99c4a6u,0x97f55085u},
    {4220706268u,27966772,-222576,0xc475a01fu,0xd9a2fee9u,0xca164ea1u},
    {0u,12946039,-115917,0x4f124191u,0xa4a0e4a8u,0x7d06e238u},
    {1704718496u,36734548,23570,0x1472b81bu,0x1582a3b2u,0x4be1cfc5u},
    {0u,3756775,2340499,0x20181af0u,0x9e8b2053u,0x2786acc5u},
    {0u,2504623,1489309,0xf7eaeae2u,0x7b5fcd44u,0x2786acc5u},
    {0u,25046748,3617447,0x1543ed0du,0x218a0379u,0x7aa66025u},
    {42u,20454699,638119,0x6ca00116u,0xa9a89856u,0x2786acc5u},
    {42u,18784980,1063714,0xdea8a260u,0xcfc40d8au,0x2786acc5u},
    {42u,35900382,3617441,0x0d140c2au,0x54e732d6u,0x75f23337u},
    {1571784640u,40074784,638119,0x353f7597u,0x31719f71u,0x2786acc5u},
    {1571784640u,1252591,1063730,0xdcbdce68u,0xb4e1d862u,0x2786acc5u},
    {1571784640u,2922006,3191834,0x9af676e0u,0xe8b2ccf4u,0x2786acc5u},
    {2928217779u,17115172,1063714,0x70d6655cu,0x48e2afd7u,0x2786acc5u},
    {2928217779u,16697732,1063754,0x955d1ea1u,0x37c147fdu,0x2786acc5u},
    {2928217779u,1669659,3191846,0x2fce2994u,0x97da5c2fu,0xbc884dfbu},
    {3833228140u,4591703,638119,0xec68e468u,0xf1319070u,0x8cab4034u},
    {3833228140u,5009487,1063714,0x11ddaf6cu,0x9a5abddeu,0x2786acc5u},
    {3833228140u,22959522,3191828,0xc6489b30u,0x44155148u,0x2786acc5u},
    {1704718496u,35065409,212524,0xd7b917e1u,0xc32bcba8u,0x2786acc5u},
    {1704718496u,23377307,638335,0x2e5186f0u,0xd7dd54d9u,0x2786acc5u},
    {1704718496u,21289677,3191847,0x0397f953u,0x70d51c65u,0x2786acc5u},
    /* Actual native pre-water base178/179 activation cross-sections. */
    {0u,3602210,-8299128,0xa1592e78u,0x966edb97u,0x2786acc5u},
    {0u,3339575,-8028290,0x9d1911cbu,0xfba8b839u,0x2786acc5u},
    {0u,4567773,-8299128,0x943f6d5cu,0x16796018u,0x2786acc5u},
    {1571784640u,26954320,-8299128,0xb6f7eb16u,0xc673b3edu,0x2786acc5u},
    {1571784640u,26716658,-8194649,0x97912afeu,0x8e45ac95u,0x2786acc5u},
    {1571784640u,29638794,-7997555,0xa254109fu,0xccb586cdu,0x2786acc5u},
    {2928217779u,5844262,-8059680,0x0c3a5f67u,0xdb992af9u,0x2786acc5u},
    {2928217779u,6261710,-8250758,0x1f2dedc4u,0x7feffe81u,0x2786acc5u},
    {2928217779u,6893796,-8299128,0x7d3bcbceu,0xd2efbbafu,0x2786acc5u},
};
static const struct {u8 gen;u32 seed;s32 x,y;u32 physical,visual,contacts;} older48[]={
    {35,0u,32978489,3617412,0xfe6bce82u,0xc8512b36u,0x80bb5ac1u},
    {35,2928217779u,16697876,1489429,0xdfae5340u,0x56bd68a4u,0x2786acc5u},
    {35,0u,25046811,3617527,0x70d4eda6u,0x13958685u,0xcb5f646du},
    {35,2928217779u,27546586,-124463,0x9d9bafa7u,0xd81af63du,0x78f27485u},
    {42,0u,32978489,3617412,0xfe6bce82u,0x31287b86u,0x80bb5ac1u},
    {42,2928217779u,16697876,1489429,0xc5143031u,0xd018052cu,0x2786acc5u},
    {42,0u,25046811,3617527,0x9c23fa3cu,0x49a57443u,0xcb5f646du},
    {42,2928217779u,27546586,-124463,0xac4f59acu,0x7254f215u,0x78f27485u},
    {45,0u,32978489,3617412,0xfe6bce82u,0xf4959b16u,0x2786acc5u},
    {45,2928217779u,16697876,1489429,0xc5143031u,0xd018052cu,0x2786acc5u},
    {45,0u,25046811,3617527,0xfd97fb9fu,0xcb526ebau,0x409ba118u},
    {45,2928217779u,27546586,-124463,0x23466a3bu,0x61410551u,0xa5609f25u},
};
enum { M48=20,COUNT48=M48*M48 };
struct Cell48
{
    struct AtlasCell c;
    u16 entry,sem,floor;
    u8 surface,profile,swim,ford;
    u16 depth;
    s8 grade[2];
    u8 waterDraw,caveDraw;
    u16 water[4],caveBase;
};
static struct Cell48 before48[COUNT48],after48[COUNT48];
static struct AtlasPlanNode plan47[ATLAS_PLAN_COUNT];
static unsigned changedProfiles,changedTiles,protectedProfiles,exactUnchangedWater,
    exactHydraulicProfiles,activeCliffs,activeGrades,openPairs,changedSites,connectedSites,realPassPairs,
    gradeProblems,maxOpenDelta;
static unsigned tagChecks48,wallArt48,crownArt48,artRoles48[2][256],tagOwners48;
static unsigned Tier48(u16 sem){return (sem>>4)&7;}

/* Ordinary high mountain excludes sea, carved valleys, rain-fed
 * foothill terraces, volcanic/mesa forms and all dedicated hydrology. */
static bool8 Eligible48(s32 x,s32 y,const struct AtlasCell *c)
{
    if(c->waterform || c->valley!=255 || c->elevation<179
       || (c->landform!=ATLAS_MOUNTAIN && c->landform!=ATLAS_HILL))return FALSE;
    struct AtlasGroundProfile g;
    if(AtlasTerrain_PreWaterProfile(x,y,&g)&&g.localRelief)return FALSE;
    struct AtlasVolcano volcano;struct AtlasMesa mesa;
    return !AtlasVolcano_Sample(x,y,&volcano)&&!AtlasMesa_Sample(x,y,&mesa);
}
static bool8 Walk48(const struct Cell48 *c){return !c->c.waterform&&!(c->entry&0xc00);}
static void CheckArt48(int x,int y,s32 wx,s32 wy,const struct Cell48 *r)
{
    u16 f1,f2;
    u8 accent,biome;
    assert(AtlasTiles_DescribeStream(wx,wy,&f1,&accent)==r->sem&&f1==r->floor);
    assert(AtlasTiles_DescribeBiome(wx,wy,&f2,&biome)==r->sem&&f2==r->floor&&biome==r->c.biome);
    bool8 ordinary=FALSE;u8 surface;
    assert(AtlasMountain_ProfileArt48(wx,wy,&r->c,&surface,&ordinary)==r->profile&&surface==r->surface);
    bool8 context=!(r->sem&3)&&Tier48(r->sem)>=1&&Tier48(r->sem)<=3;
    unsigned expected=biome==ATLAS_JUNGLE?1:biome==ATLAS_SAVANNA?2:biome==ATLAS_WETLAND?3:0;
    if(AtlasWorld_Generation()>=48)
    {
        assert(ordinary==Eligible48(wx,wy,&r->c));
        if(context)expected=ordinary?1:0;
    }
    else assert(!ordinary);
    assert(accent==expected);
    s32 at=Index(sMapX+x,sMapY+y);assert(at>=0);
    assert(accent==((sAccent[at>>2]>>(2*(at&3)))&3));
    tagChecks48++;
    if(context&&ordinary)tagOwners48++;
    struct AtlasMountainArt48 wall,crown;
    bool8 hasWall=AtlasStream_MountainArt48(map,x,y,r->entry&1023,&wall);
    bool8 hasCrown=AtlasStream_MountainCrown48(map,x,y,r->entry&1023,&crown);
    assert(!(hasWall&&hasCrown));
    if(hasWall)
    {
        assert(AtlasWorld_Generation()>=48&&ordinary&&context&&!(r->sem&0x80)&&(r->entry&0xc00)&&AtlasTiles_IsCliff(r->entry&1023));
        assert(wall.faceMaterial==((r->sem>>2)&3));
        assert(wall.floorMaterial<4||wall.floorMaterial==255);
        assert(wall.native==0x68||wall.native==0x69||wall.native==0x6a||wall.native==0x70||wall.native==0x72
               ||wall.native==0x78||wall.native==0x79||wall.native==0x7a||wall.native==0x7c||wall.native==0x91||wall.native==0xa9);
        assert(!AtlasStream_MountainArt48(map+1,x,y,r->entry&1023,&wall));
        wallArt48++;artRoles48[0][wall.native]++;
    }
    if(hasCrown)
    {
        assert(AtlasWorld_Generation()>=48&&ordinary&&context&&Walk48(r)&&Tier48(r->sem)>=2);
        assert(crown.native==0x71&&(crown.faceMaterial==2||crown.faceMaterial==3));
        assert(!AtlasStream_MountainCrown48(map+1,x,y,r->entry&1023,&crown));
        crownArt48++;artRoles48[1][crown.native]++;
    }
    if(AtlasWorld_Generation()<48||!context||!ordinary)assert(!hasWall&&!hasCrown);
}
static void Connect48(const struct Cell48 cells[COUNT48],unsigned *largestCliff,unsigned *walkingRelief)
{
    bool8 seen[COUNT48]={0};u16 queue[COUNT48];
    *largestCliff=*walkingRelief=0;
    for(unsigned mode=0;mode<2;mode++)
    {
        memset(seen,0,sizeof(seen));
        for(unsigned at=0;at<COUNT48;at++)
        {
            bool8 initial=mode?Walk48(&cells[at]):AtlasTiles_IsCliff(cells[at].entry&1023);
            if(seen[at]||!initial)continue;
            unsigned head=0,tail=1,minTier=7,maxTier=0;queue[0]=at;seen[at]=TRUE;
            while(head<tail)
            {
                unsigned p=queue[head++],tier=Tier48(cells[p].sem);
                if(tier<minTier)minTier=tier;
                if(tier>maxTier)maxTier=tier;
                int x=p%M48,y=p/M48;
                const int dx[]={1,-1,0,0},dy[]={0,0,1,-1};
                for(unsigned k=0;k<4;k++)
                {
                    int xx=x+dx[k],yy=y+dy[k];if(xx<0||yy<0||xx>=M48||yy>=M48)continue;
                    unsigned n=yy*M48+xx;
                    bool8 valid=mode?Walk48(&cells[n]):AtlasTiles_IsCliff(cells[n].entry&1023);
                    if(mode && Tier48(cells[n].sem)!=tier)
                    {
                        // A traversable tier change must be represented by
                        // a real signed grade, not an accidental no-grade
                        // opening in a physical cliff.
                        s8 grade=k==0?cells[p].grade[0]:k==1?-cells[n].grade[0]:
                            k==2?cells[p].grade[1]:-cells[n].grade[1];
                        valid &= grade!=0;
                    }
                    if(!seen[n]&&valid){seen[n]=TRUE;queue[tail++]=n;}
                }
            }
            if(!mode&&tail>*largestCliff)*largestCliff=tail;
            if(mode&&maxTier>minTier&&tail>*walkingRelief)*walkingRelief=tail;
        }
    }
}

static void Record48(s32 wx,s32 wy,struct Cell48 dest[COUNT48],u32 *physical,u32 *presentation,u32 *protection)
{
    s32 cx=AtlasTerrain_FloorDiv(wx,20),cy=AtlasTerrain_FloorDiv(wy,20);
    AtlasStream_Reset();assert(AtlasStream_Load(map,cx,cy));memcpy(saved,map,sizeof(map));Capture();
    *physical=*presentation=*protection=2166136261u;
    Feed(physical,gAtlasPlanStats.checksum);Feed(physical,gAtlasPlanStats.habitatChecksum);
    for(int y=7;y<27;y++)
    {
        u16 row[20];AtlasTiles_FillRow(row,cx*20,cy*20+y-7,20);
        for(int x=7;x<27;x++)
        {
            s32 a=cx*20+x-7,b=cy*20+y-7;
            struct Cell48 *r=&dest[(y-7)*M48+x-7];
            memset(r,0,sizeof(*r));
            AtlasTerrain_Sample(a,b,&r->c);
            struct AtlasCell wrapped;AtlasTerrain_Sample(a+ATLAS_WORLD_WIDTH,b,&wrapped);
            assert(!memcmp(&r->c,&wrapped,sizeof(wrapped)));
            const u8 *p=(const u8 *)&r->c;for(unsigned i=0;i<sizeof(r->c);i++)Feed(physical,p[i]);
            u16 words[8];assert(AtlasStream_ReadLocalSemantics(map,x,y,&r->entry,&r->sem));
            assert(r->entry==row[x-7]&&r->entry==AtlasTerrain_Tile(a,b)&&r->entry==AtlasTerrain_Tile(a-ATLAS_WORLD_WIDTH,b));
            assert(r->sem==AtlasTiles_Describe(a,b,&r->floor));
            r->profile=AtlasMountain_Profile(a,b,&r->c,&r->surface);
            assert(r->profile==AtlasMountain_Relief(a,b,&r->c));
            Feed(physical,r->sem);Feed(physical,r->profile);Feed(physical,r->surface);
            Feed(presentation,r->entry);Feed(presentation,r->floor);
            r->swim=AtlasStream_Swimmable(map,x,y);r->depth=AtlasStream_Depth(map,x,y);
            r->ford=AtlasStream_Ford(map,x,y,NULL);Feed(physical,r->swim);Feed(physical,r->depth);Feed(physical,r->ford);
            for(unsigned k=0;k<2;k++)
            {
                r->grade[k]=AtlasStream_Grade(map,x,y,x+(k==0),y+(k==1));Feed(physical,(u8)r->grade[k]);
                assert(r->grade[k]==-AtlasStream_Grade(map,x+(k==0),y+(k==1),x,y));
            }
            bool8 drawn=AtlasStream_Slope(map,x,y,r->entry&1023,words);Feed(presentation,drawn);
            if(drawn){assert(!(r->entry&0xc00)&&!r->c.waterform);for(unsigned q=0;q<4;q++)Feed(presentation,words[q]);}
            drawn=AtlasStream_GroundOverlay(map,x,y,r->entry&1023,words);Feed(presentation,drawn);
            if(drawn)for(unsigned q=0;q<4;q++)Feed(presentation,words[q]);
            drawn=AtlasStream_SurfaceWater(map,x,y,words);Feed(protection,drawn);r->waterDraw=drawn;
            if(drawn)for(unsigned q=0;q<4;q++){r->water[q]=words[q];Feed(protection,words[q]);}
            drawn=AtlasStream_CaveArt(map,x,y,&r->caveBase);Feed(protection,drawn);r->caveDraw=drawn;
            if(drawn)Feed(protection,r->caveBase);
            struct AtlasCaveFacade45 f;
            drawn=AtlasStream_CaveFacade45(map,x,y,&f);Feed(protection,drawn);
            if(drawn){Feed(protection,(u8)f.dx);Feed(protection,(u8)f.dy);Feed(protection,f.material);Feed(protection,f.roof);Feed(protection,f.solid);Feed(protection,f.dry);for(unsigned q=0;q<4;q++)Feed(protection,f.floor[q]);}
            CheckArt48(x,y,a,b,r);
            if(AtlasTiles_IsCliff(r->entry&1023))
            {
                assert(r->entry&0xc00);
                u16 window[25];for(unsigned i=0;i<25;i++)window[i]=map[(y+(s32)(i/5)-2)*35+x+(s32)(i%5)-2];
                assert(AtlasRules_CheckWorld(window,a,b)==ATLAS_TILE_OK);
            }
        }
    }
    Refusal(17,17);assert(!memcmp(saved,map,sizeof(map)));NoMutation();
}
static void Pair48(unsigned site)
{
    const u32 seed=frozen47[site].seed;s32 wx=frozen47[site].x,wy=frozen47[site].y;
    u32 ph,vi,co;
    Begin(seed,47);memcpy(plan47,gAtlasPlan,sizeof(plan47));
    Record48(wx,wy,before48,&ph,&vi,&co);
    if(ph!=frozen47[site].physical||vi!=frozen47[site].visual||co!=frozen47[site].contacts)
        fprintf(stderr,"Historical mismatch site%u seed%u (%d,%d) got %08x/%08x/%08x expected %08x/%08x/%08x\n",site,seed,wx,wy,ph,vi,co,frozen47[site].physical,frozen47[site].visual,frozen47[site].contacts);
    assert(ph==frozen47[site].physical&&vi==frozen47[site].visual&&co==frozen47[site].contacts);
    Begin(seed,48);assert(!memcmp(plan47,gAtlasPlan,sizeof(plan47)));
    Record48(wx,wy,after48,&ph,&vi,&co);
    s32 cx=AtlasTerrain_FloorDiv(wx,20),cy=AtlasTerrain_FloorDiv(wy,20);
    unsigned changed=0,protected=0,localCliff=0,localGrade=0;
    for(unsigned i=0;i<COUNT48;i++)
    {
        s32 x=cx*20+(s32)(i%M48),y=cy*20+(s32)(i/M48);
        const struct Cell48 *a=&before48[i],*b=&after48[i];
        assert(!memcmp(&a->c,&b->c,sizeof(a->c)));
        bool8 eligible=Eligible48(x,y,&b->c);
        assert(a->swim==b->swim&&a->depth==b->depth&&a->ford==b->ford);
        if(!eligible)
        {
            assert(a->profile==b->profile&&a->surface==b->surface&&a->sem==b->sem);
            protected++;protectedProfiles++;
            if(b->c.landform>=ATLAS_FALL_LIP||b->c.waterform)exactHydraulicProfiles++;
        }
        else if(a->profile!=b->profile||a->surface!=b->surface)
        {changed++;changedProfiles++;}
        changedTiles+=a->entry!=b->entry;
        if(b->c.waterform)
        {
            assert(a->entry==b->entry&&a->floor==b->floor);
            assert(a->waterDraw==b->waterDraw&&!memcmp(a->water,b->water,sizeof(a->water)));
            exactUnchangedWater++;
        }
        if(AtlasTiles_IsCliff(b->entry&1023)){activeCliffs++;localCliff++;}
        for(unsigned k=0;k<2;k++)
        {
            if((k==0&&i%M48==M48-1)||(k==1&&i/M48==M48-1))continue;
            unsigned n=i+(k==0?1:M48);
            const struct Cell48 *next=&after48[n];s8 g=b->grade[k];
            if(g){assert(Walk48(b)&&Walk48(next));activeGrades++;localGrade++;}
            if(!eligible||!Eligible48(x+(k==0),y+(k==1),&next->c)||!Walk48(b)||!Walk48(next))continue;
            if(!AtlasClimb_FloorPair(b->entry,next->entry,b->sem,next->sem))continue;
            openPairs++;
            int delta=(int)(next->sem>>8)-(int)(b->sem>>8);
            unsigned absDelta=delta<0?-delta:delta;
            if(absDelta>maxOpenDelta)maxOpenDelta=absDelta;
            if(g&&((g>0)!=(delta>0)||!delta))
            {
                gradeProblems++;
                fprintf(stderr,"Gen48 grade sign inconsistency seed%u (%d,%d) dir%u sem%04x→%04x delta%d grade%d\n",seed,x,y,k,b->sem,next->sem,delta,g);
            }
            if(Tier48(b->sem)!=Tier48(next->sem))
            {
                if(g)realPassPairs++;
                else
                {
                    gradeProblems++;
                    fprintf(stderr,"Gen48 ungraded eligible tier crossing seed%u (%d,%d) dir%u sem%04x→%04x, delta%d tiles %u→%u\n",seed,x,y,k,b->sem,next->sem,delta,b->entry&1023,next->entry&1023);
                }
            }
        }
    }
    unsigned oldCliff,newCliff,oldWalk,newWalk;
    Connect48(before48,&oldCliff,&oldWalk);Connect48(after48,&newCliff,&newWalk);
    if(changed&&newCliff>=12&&newWalk>=20)connectedSites++;
    changedSites+=!!changed;
    printf("PASS immutable gen47 seed%u (%d,%d), gen48 %u changed profiles/%u protected, cliffs%u grade%u; connected wall %u->%u / grade-connected path %u->%u; %08x %08x %08x\n",
           seed,wx,wy,changed,protected,localCliff,localGrade,oldCliff,newCliff,oldWalk,newWalk,ph,vi,co);
}
enum { MAX_L48=160,MAX_LA48=MAX_L48*MAX_L48 };
static unsigned sLargeWidth48=80;
#define L48 sLargeWidth48
#define LA48 (L48*L48)
struct LargeCell48{u16 entry,sem;s8 grade[2];};
static struct LargeCell48 large48[MAX_LA48];
static bool8 largeSeen[MAX_LA48];
static u16 largeQueue[MAX_LA48];
static bool8 Member48(const struct LargeCell48 *c,unsigned mode)
{
    unsigned tier=(c->sem>>4)&7;
    if(mode==0)return !(c->sem&3)&&tier>=2&&tier<=3;
    if(mode==1)return !(c->sem&3)&&tier==3;
    if(mode==2)return AtlasTiles_IsCliff(c->entry&1023);
    return !(c->sem&3)&&!(c->entry&0xc00)&&tier<=3;
}
struct LargeStats48{unsigned count,groups,largest,tiny,largestSpan,gradeSpan,tierSpan,fullRoutes,tierMask,availableSpan;};
static struct LargeStats48 Stats48(unsigned mode)
{
    struct LargeStats48 s={0};
    memset(largeSeen,0,sizeof(largeSeen));
    for(unsigned at=0;at<LA48;at++)
    {
        if(largeSeen[at]||!Member48(&large48[at],mode))continue;
        unsigned head=0,tail=1,minX=at%L48,maxX=minX,minY=at/L48,maxY=minY,minTier=7,maxTier=0;
        largeQueue[0]=at;largeSeen[at]=TRUE;
        while(head<tail)
        {
            unsigned p=largeQueue[head++],x=p%L48,y=p/L48,tier=(large48[p].sem>>4)&7;
            if(x<minX)minX=x;
            if(x>maxX)maxX=x;
            if(y<minY)minY=y;
            if(y>maxY)maxY=y;
            if(tier<minTier)minTier=tier;
            if(tier>maxTier)maxTier=tier;
            s.tierMask|=1u<<tier;
            const int dx[]={1,-1,0,0},dy[]={0,0,1,-1};
            for(unsigned k=0;k<4;k++)
            {
                int xx=(int)x+dx[k],yy=(int)y+dy[k];
                if(xx<0||yy<0||xx>=(int)L48||yy>=(int)L48)continue;
                unsigned n=yy*L48+xx;
                bool8 valid=Member48(&large48[n],mode);
                if(mode==3 && ((large48[p].sem^large48[n].sem)&0x70))
                {
                    s8 g=k==0?large48[p].grade[0]:k==1?-large48[n].grade[0]:
                        k==2?large48[p].grade[1]:-large48[n].grade[1];
                    valid&=g!=0;
                }
                if(!largeSeen[n]&&valid){largeSeen[n]=TRUE;largeQueue[tail++]=n;}
            }
        }
        s.count+=tail;s.groups++;s.tiny+=tail<=3;
        if(tail>s.largest)s.largest=tail;
        unsigned span=maxX-minX+maxY-minY;
        if(span>s.largestSpan)s.largestSpan=span;
        if(maxTier>minTier&&span>s.gradeSpan)s.gradeSpan=span;
        if(maxTier-minTier>s.tierSpan)s.tierSpan=maxTier-minTier;
        if(minTier==0&&maxTier==3)s.fullRoutes++;
    }
    if(s.tierMask)
    {
        unsigned lo=0,hi=7;while(!(s.tierMask&(1u<<lo)))lo++;
        while(!(s.tierMask&(1u<<hi)))hi--;
        s.availableSpan=hi-lo;
    }
    return s;
}
static u32 Large48(s32 x,s32 y)
{
    memset(large48,0,sizeof(large48));
    s32 cx=AtlasTerrain_FloorDiv(x,20)-(s32)(L48/40),cy=AtlasTerrain_FloorDiv(y,20)-(s32)(L48/40);
    u32 h=2166136261u;
    Feed(&h,gAtlasPlanStats.checksum);Feed(&h,gAtlasPlanStats.habitatChecksum);
    for(unsigned chunkY=0;chunkY<L48/20;chunkY++)
    for(unsigned chunkX=0;chunkX<L48/20;chunkX++)
    {
        s32 gx=cx+(s32)chunkX,gy=cy+(s32)chunkY;
        AtlasStream_Reset();assert(AtlasStream_Load(map,gx,gy));
        for(int iy=7;iy<27;iy++)for(int ix=7;ix<27;ix++)
        {
            unsigned at=(chunkY*20+iy-7)*L48+chunkX*20+ix-7;
            struct LargeCell48 *c=&large48[at];
            assert(AtlasStream_ReadLocalSemantics(map,ix,iy,&c->entry,&c->sem));
            assert(c->entry==AtlasTerrain_Tile(gx*20+ix-7,gy*20+iy-7));
            c->grade[0]=AtlasStream_Grade(map,ix,iy,ix+1,iy);
            c->grade[1]=AtlasStream_Grade(map,ix,iy,ix,iy+1);
            assert(c->grade[0]==-AtlasStream_Grade(map,ix+1,iy,ix,iy));
            assert(c->grade[1]==-AtlasStream_Grade(map,ix,iy+1,ix,iy));
        }
    }
    for(unsigned at=0;at<LA48;at++)
    {
        Feed(&h,large48[at].entry);Feed(&h,large48[at].sem);Feed(&h,(u8)large48[at].grade[0]);Feed(&h,(u8)large48[at].grade[1]);
    }
    return h;
}
static void LargeComparisons48(void)
{
    const struct{u32 seed;s32 x,y;u32 hash;unsigned crest,high,cliff,path;} sites[]={
        {0u,32978489,3617412,0x5f541b45u,758,3143,343,4822},
        {42u,20454699,638119,0xc7bb47a6u,525,1947,428,2204},
        {2928217779u,17115172,1063714,0x7ff4869bu,190,1208,370,1966},
        {1704718496u,35065409,212524,0xf7a168cau,1960,4858,406,2181},
        {1571784640u,40074784,638119,0x24b81d45u,332,3227,191,3896},
    };
    unsigned broadOld=0,broadNew=0,crestOld=0,crestNew=0,cliffOld=0,cliffNew=0,walkOld=0,walkNew=0,larger=0,
        tierSpanOld=0,tierSpanNew=0,fullRoutesOld=0,fullRoutesNew=0;
    for(unsigned i=0;i<sizeof(sites)/sizeof(*sites);i++)
    {
        Begin(sites[i].seed,47);u32 h=Large48(sites[i].x,sites[i].y);
        assert(h==sites[i].hash);
        struct LargeStats48 old[4],now[4];
        for(unsigned m=0;m<4;m++)old[m]=Stats48(m);
        assert(old[0].largest==sites[i].high&&old[1].largest==sites[i].crest&&old[2].largest==sites[i].cliff&&old[3].largest==sites[i].path);
        Begin(sites[i].seed,48);h=Large48(sites[i].x,sites[i].y);
        for(unsigned m=0;m<4;m++)now[m]=Stats48(m);
        broadOld+=old[0].largest;broadNew+=now[0].largest;
        crestOld+=old[1].largest;crestNew+=now[1].largest;
        cliffOld+=old[2].largest;cliffNew+=now[2].largest;
        walkOld+=old[3].largest;walkNew+=now[3].largest;
        larger+=now[1].largest>old[1].largest;
        tierSpanOld+=old[3].tierSpan;tierSpanNew+=now[3].tierSpan;
        fullRoutesOld+=old[3].fullRoutes;fullRoutesNew+=now[3].fullRoutes;
        printf("80x80 actual seed%u (%d,%d) 47->48 highland %u->%u crest %u->%u cliff %u->%u grade-connected walks %u->%u isolated <=3 cliff groups %u->%u; crest span %u->%u, route span %u->%u, tier span %u->%u (actual available %u->%u, mask %x->%x), all-tier routes %u->%u hash %08x\n",
            sites[i].seed,sites[i].x,sites[i].y,old[0].largest,now[0].largest,old[1].largest,now[1].largest,old[2].largest,now[2].largest,old[3].largest,now[3].largest,
            old[2].tiny,now[2].tiny,old[1].largestSpan,now[1].largestSpan,old[3].gradeSpan,now[3].gradeSpan,old[3].tierSpan,now[3].tierSpan,old[3].availableSpan,now[3].availableSpan,old[3].tierMask,now[3].tierMask,old[3].fullRoutes,now[3].fullRoutes,h);
    }
    printf("Gen48 32,000 immutable actual world cells replayed; aggregate largest highland %u->%u, crest %u->%u, cliff %u->%u, walking %u->%u; %u improved crest sites\n",
        broadOld,broadNew,crestOld,crestNew,cliffOld,cliffNew,walkOld,walkNew,larger);
    printf("Gen48 cross-tier route coverage across five actual larger sites: total tier span %u→%u, all-four-tier route components %u→%u\n",tierSpanOld,tierSpanNew,fullRoutesOld,fullRoutesNew);
    assert(larger>=3&&crestNew>crestOld&&broadNew>broadOld&&cliffNew&&walkNew>walkOld);
    /* Larger coherent mountain masses need more than an arbitrary 80-cell
     * viewport for complete cross-tier footpaths; checked below at 160. */
}
/* Full 0..3 travel has a meaningful physical scale. Check enlarged
 * actual windows around the three sites where a single 80-tile crop
 * did not contain a complete walking path up the new larger mountains. */
static void ExtendedRoute48(void)
{
    const struct{u32 seed;s32 x,y;u32 hash;unsigned oldWalk;} sites[]={
        {42u,20454699,638119,0x8fbd24aau,12301},
        {2928217779u,17115172,1063714,0x88244027u,3646},
        {1704718496u,35065409,212524,0x95729609u,11025},
    };
    sLargeWidth48=160;unsigned completeSites=0,routeCount=0,oldRouteCount=0,oldWalk=0,newWalk=0;
    for(unsigned i=0;i<sizeof(sites)/sizeof(*sites);i++)
    {
        Begin(sites[i].seed,47);assert(Large48(sites[i].x,sites[i].y)==sites[i].hash);
        struct LargeStats48 old=Stats48(3);assert(old.largest==sites[i].oldWalk);
        Begin(sites[i].seed,48);u32 h=Large48(sites[i].x,sites[i].y);
        struct LargeStats48 now=Stats48(3);
        oldRouteCount+=old.fullRoutes;routeCount+=now.fullRoutes;completeSites+=!!now.fullRoutes;
        oldWalk+=old.largest;newWalk+=now.largest;
        printf("160x160 actual seed%u (%d,%d) walk max %u→%u, available tier span %u→%u, reachable %u→%u, all-tier routes %u→%u; %08x\n",
            sites[i].seed,sites[i].x,sites[i].y,old.largest,now.largest,old.availableSpan,now.availableSpan,old.tierSpan,now.tierSpan,old.fullRoutes,now.fullRoutes,h);
    }
    printf("PASS 76,800 larger historical native cells frozen; actual all-tier route components %u→%u, %u sites fully traversable, largest walk sum %u→%u\n",
        oldRouteCount,routeCount,completeSites,oldWalk,newWalk);
    assert(completeSites>=2&&routeCount>=2&&newWalk>oldWalk);
    sLargeWidth48=80;
}
/* Camera mountain art is a derived read of the same ready ring. These
 * receipts compare actual warmed stream samples against a relocated cold
 * ring (including all tags, actual grades, wall/crown role and material).
 * No renderer may guess neighboring ownership at a stale map aperture. */
struct Stream48
{
    struct AtlasMountainNeighbor48 n;
    struct AtlasMountainArt48 wall,crown;
    s8 grade[2];
    bool8 wallReady,crownReady;
};
static struct Stream48 StreamRead48(int x,int y)
{
    struct Stream48 r={0};
    assert(MountainRead48(map,x,y,&r.n));
    r.grade[0]=AtlasStream_Grade(map,x,y,x+1,y);
    r.grade[1]=AtlasStream_Grade(map,x,y,x,y+1);
    r.wallReady=AtlasStream_MountainArt48(map,x,y,r.n.entry&1023,&r.wall);
    r.crownReady=AtlasStream_MountainCrown48(map,x,y,r.n.entry&1023,&r.crown);
    return r;
}
static void SameStream48(const struct Stream48 *a,const struct Stream48 *b,bool8 grades)
{
    assert(a->n.entry==b->n.entry&&a->n.semantic==b->n.semantic&&a->n.ordinary==b->n.ordinary);
    if(grades)assert(a->grade[0]==b->grade[0]&&a->grade[1]==b->grade[1]);
    assert(a->wallReady==b->wallReady&&a->crownReady==b->crownReady);
    if(a->wallReady)assert(!memcmp(&a->wall,&b->wall,sizeof(a->wall)));
    if(a->crownReady)assert(!memcmp(&a->crown,&b->crown,sizeof(a->crown)));
}
static void WarmMountain48(s32 targetX,s32 y)
{
    struct Read{ s32 x,y; struct Stream48 receipt; } reads[41*25];
    unsigned n=0;const s32 start=targetX-40;
    s32 cx=AtlasTerrain_FloorDiv(start,20),cy=AtlasTerrain_FloorDiv(y,20);
    AtlasWater_Reset();AtlasStream_Reset();assert(AtlasStream_Load(map,cx,cy));
    for(unsigned f=0;f<80;f++)AtlasStream_Tick(cx,cy,start-cx*20,y-cy*20);
    for(s32 wx=start;wx<=targetX;wx++)
    {
        if(wx!=start)
        {
            assert(AtlasStream_CanStep(4));s32 next=AtlasTerrain_FloorDiv(wx,20);
            if(next!=cx){cx=next;assert(AtlasStream_Load(map,cx,cy));}
            for(unsigned f=0;f<8;f++)AtlasStream_Tick(cx,cy,wx-cx*20,y-cy*20);
        }
        for(int dy=-2;dy<=2;dy++)for(int dx=-2;dx<=2;dx++)
        {
            struct Read *r=&reads[n++];r->x=wx+dx;r->y=y+dy;
            r->receipt=StreamRead48(r->x-cx*20+7,r->y-cy*20+7);
        }
    }
    assert(gAtlasCacheMisses==1&&gAtlasCacheHits==2&&!gAtlasStreamWaits);
    cx=AtlasTerrain_FloorDiv(start,20);AtlasStream_Reset();assert(AtlasStream_Load(map,cx,cy));
    for(unsigned i=0;i<n;i++)
    {
        const struct Read *r=&reads[i];s32 lx=r->x-cx*20+7,ly=r->y-cy*20+7;
        if(lx<3||lx>=32){cx=AtlasTerrain_FloorDiv(r->x,20);AtlasStream_Reset();assert(AtlasStream_Load(map,cx,cy));lx=r->x-cx*20+7;}
        struct Stream48 now=StreamRead48(lx,ly);
        SameStream48(&r->receipt,&now,TRUE);
    }
    printf("PASS 40 warm movement samples, two seams, %u exact cold mountain tags/grades/art replay at (%d,%d), no frontier waits\n",n,targetX,y);
}
static void ArtApron48(s32 cx,s32 cy)
{
    struct Stream48 samples[80];unsigned at=0;
    AtlasStream_Reset();assert(AtlasStream_Load(map,cx,cy));
    for(unsigned side=0;side<4;side++)for(int p=7;p<27;p++)
    {
        s32 x=side==0?0:side==1?34:p,y=side==2?0:side==3?33:p;
        samples[at++]=StreamRead48(x,y);
    }
    at=0;
    for(unsigned side=0;side<4;side++)
    {
        s32 nx=cx+(side==0?-1:side==1?1:0),ny=cy+(side==2?-1:side==3?1:0);
        AtlasStream_Reset();assert(AtlasStream_Load(map,nx,ny));
        for(int p=7;p<27;p++)
        {
            s32 x=(side==0?0:side==1?34:p)+(cx-nx)*20,y=(side==2?0:side==3?33:p)+(cy-ny)*20;
            struct Stream48 now=StreamRead48(x,y);
            SameStream48(&samples[at++],&now,FALSE);
        }
    }
    // Poison a current visible entry. Cached ownership must not bypass
    // the native map agreement check; restore without mutating the ring.
    AtlasStream_Reset();assert(AtlasStream_Load(map,cx,cy));Capture();
    struct AtlasMountainNeighbor48 n;
    assert(MountainRead48(map,17,17,&n));
    u16 old=map[17*35+17];map[17*35+17]^=1;
    assert(!MountainRead48(map,17,17,&n));
    map[17*35+17]=old;NoMutation();
    assert(!MountainRead48(map,-200,-200,&n));
    printf("PASS %u exact mountain owner/role comparisons across four ready apron boundaries; stale and unready rejected\n",at);
}

static void Activation48(void)
{
    const struct{u32 seed;s32 x,y;bool8 northSouth,reversed;} witnesses[]={
        {0,3602210,-8299128,FALSE,FALSE},{0,3339575,-8028290,TRUE,FALSE},{0,4567773,-8299128,FALSE,TRUE},
        {1571784640u,26954320,-8299128,FALSE,FALSE},{1571784640u,26716658,-8194649,TRUE,FALSE},{1571784640u,29638794,-7997555,TRUE,TRUE},
        {2928217779u,5844262,-8059680,TRUE,FALSE},{2928217779u,6261710,-8250758,TRUE,FALSE},{2928217779u,6893796,-8299128,FALSE,FALSE},
    };
    unsigned steps=0,maxDelta=0;
    for(unsigned i=0;i<sizeof(witnesses)/sizeof(*witnesses);i++)
    {
        Begin(witnesses[i].seed,48);
        int dx=!witnesses[i].northSouth,dy=witnesses[i].northSouth;
        s32 wx=witnesses[i].x,wy=witnesses[i].y;
        AtlasStream_Reset();assert(AtlasStream_Load(map,AtlasTerrain_FloorDiv(wx,20),AtlasTerrain_FloorDiv(wy,20)));
        unsigned lx=wx-sMapX,ly=wy-sMapY;
        for(unsigned j=0;j<2;j++)
        {
            s32 x=wx+(s32)j*dx,y=wy+(s32)j*dy;
            struct AtlasGroundProfile ground;struct AtlasCell c;bool8 ordinary=FALSE;u8 surface;u16 floor;
            assert(AtlasTerrain_PreWaterProfile(x,y,&ground));AtlasTerrain_Sample(x,y,&c);
            AtlasMountain_ProfileArt48(x,y,&c,&surface,&ordinary);
            bool8 high=!!j!=witnesses[i].reversed;
            assert(!c.waterform&&c.valley==255&&ground.base==(high?179:178));
            assert(ordinary==high&&ground.localRelief==!high);
            u16 sem=AtlasTiles_Describe(x,y,&floor);
            assert((sem>>8)==(high?179:178));
        }
        for(int offset=-4;offset<4;offset++)
        {
            int x=(int)lx+dx*offset,y=(int)ly+dy*offset;u16 e,a,f,b;
            assert(AtlasStream_ReadLocalSemantics(map,x,y,&e,&a));
            assert(AtlasStream_ReadLocalSemantics(map,x+dx,y+dy,&f,&b));
            s8 g=AtlasStream_Grade(map,x,y,x+dx,y+dy);
            assert(g==-AtlasStream_Grade(map,x+dx,y+dy,x,y));
            if(!((a|b)&3)&&!((e|f)&0xc00)&&AtlasClimb_FloorPair(e,f,a,b))
            {
                int delta=(int)(b>>8)-(int)(a>>8);
                unsigned change=delta<0?-delta:delta;
                if(change>maxDelta)maxDelta=change;
                assert(change<=4);
                if(g)assert(delta&&(delta>0)==(g>0));
                steps++;
            }
        }
        printf("PASS actual activation seed%u (%d,%d) axis%s, %s; ground and semantic datum exactly178→179, no step trap\n",witnesses[i].seed,wx,wy,dy?"NS":"EW",witnesses[i].reversed?"reversed":"forward");
    }
    assert(steps>=9);
    printf("PASS %u actual open activation-neighbor grade pairs, max delta%u, nine independent climate/latitude transitions\n",steps,maxDelta);
}
static struct AtlasGeoResult Geo48(unsigned type)
{
    AtlasGeo_Begin(type);unsigned steps=0;
    while(!AtlasGeo_Step())assert(++steps<ATLAS_GEO_SEARCH_STEPS);
    assert(gAtlasGeoStatus==1&&gAtlasGeoResult.type==type);
    printf("PASS Gen%u natural GEO%u seed%u (%d,%d), steps%u\n",AtlasWorld_Generation(),type,gAtlasWorldSeed,gAtlasGeoResult.x,gAtlasGeoResult.y,steps+1);
    return gAtlasGeoResult;
}
static void NativeGeo48(void)
{
    const u32 seeds[]={0u,42u,1571784640u,2928217779u,3833228140u,1704718496u};
    for(unsigned i=0;i<sizeof(seeds)/sizeof(*seeds);i++)
    {
        Begin(seeds[i],48);
        struct AtlasGeoResult mount=Geo48(ATLAS_GEO_MOUNTAIN);
        AtlasStream_Reset();assert(AtlasStream_Load(map,AtlasTerrain_FloorDiv(mount.x,20),AtlasTerrain_FloorDiv(mount.y,20)));
        unsigned visible=0,raised=0;int cx=mount.x-sMapX,cy=mount.y-sMapY;
        for(int dy=-4;dy<=4;dy++)for(int dx=-6;dx<=6;dx++)
        {
            u16 e,s;assert(AtlasStream_ReadLocalSemantics(map,cx+dx,cy+dy,&e,&s));
            if(dx>=-1&&dx<=1&&dy>=-1&&dy<=1)assert(!(e&0xc00)&&!(s&3));
            visible+=AtlasTiles_IsCliff(e&1023);raised+=!(e&0xc00)&&!(s&3)&&Tier48(s)>=1&&Tier48(s)<=3;
        }
        assert(visible&&raised);

        struct AtlasGeoResult pass=Geo48(ATLAS_GEO_PASS);
        AtlasStream_Reset();assert(AtlasStream_Load(map,AtlasTerrain_FloorDiv(pass.x,20),AtlasTerrain_FloorDiv(pass.y,20)));
        s32 ccx,ccy;bool8 horizontal=AtlasMountain_PassAxis(pass.x,pass.y,&ccx,&ccy);
        unsigned gradeCount=0;int lx=pass.x-sMapX,ly=pass.y-sMapY;
        for(int length=-4;length<=4;length++)for(int across=-1;across<=1;across++)
        {
            int dx=length*horizontal+across*!horizontal,dy=length*!horizontal+across*horizontal;
            u16 e,s;assert(AtlasStream_ReadLocalSemantics(map,lx+dx,ly+dy,&e,&s));
            assert(!(e&0xc00)&&!(s&3));
            if(!across&&length<4)
            {
                s8 grade=AtlasStream_Grade(map,lx+dx,ly+dy,lx+dx+horizontal,ly+dy+!horizontal);
                assert(grade==-AtlasStream_Grade(map,lx+dx+horizontal,ly+dy+!horizontal,lx+dx,ly+dy));
                gradeCount+=!!grade;
            }
        }
        assert(gradeCount);
    }

    /* New ordinary mountain contours may move legitimate cave entrances.
     * Their actual mouth, backed cliff and walk-in approach are still
     * native geometry, not arbitrary artwork. */
    const u32 portals[]={0u,2928217779u};
    for(unsigned i=0;i<sizeof(portals)/sizeof(*portals);i++)
    {
        Begin(portals[i],48);struct AtlasGeoResult cave=Geo48(ATLAS_GEO_CAVE);
        AtlasStream_Reset();assert(AtlasStream_Load(map,AtlasTerrain_FloorDiv(cave.x,20),AtlasTerrain_FloorDiv(cave.y,20)));
        int x=cave.x-sMapX,y=cave.y-sMapY-2;
        u16 entry,sem,base,front,frontSem;
        assert(AtlasStream_ReadLocalSemantics(map,x,y,&entry,&sem));
        assert((entry&1023)==ATLAS_CAVE_MOUTH&&(entry&0xc00));
        assert(AtlasStream_CaveArt(map,x,y,&base)&&AtlasTiles_IsCliff(base&1023));
        assert(AtlasStream_ReadLocalSemantics(map,x,y+1,&front,&frontSem));
        assert(!(front&0xc00)&&!(frontSem&3)&&Tier48(sem)>Tier48(frontSem));
    }

    /* Physical waterfalls still use the same independent foothill/
     * hydrological profile. Re-find the exact scene at old and new
     * generation; blocked falling water and a genuine safe pool remain. */
    for(unsigned i=0;i<sizeof(portals)/sizeof(*portals);i++)
    {
        Begin(portals[i],47);struct AtlasGeoResult prior=Geo48(ATLAS_GEO_ELEVATED_WATERFALL);
        Begin(portals[i],48);struct AtlasGeoResult current=Geo48(ATLAS_GEO_ELEVATED_WATERFALL);
        assert(prior.x==current.x&&prior.y==current.y&&prior.node==current.node);
        AtlasStream_Reset();assert(AtlasStream_Load(map,AtlasTerrain_FloorDiv(current.x,20),AtlasTerrain_FloorDiv(current.y,20)));
        unsigned wetFall=0,cliff=0,pool=0,maxDepth=0;
        for(int y=0;y<34;y++)for(int x=0;x<35;x++)
        {
            struct AtlasCell c;AtlasTerrain_Sample(sMapX+x,sMapY+y,&c);
            u16 e,s;assert(AtlasStream_ReadLocalSemantics(map,x,y,&e,&s));
            if(c.landform==ATLAS_SMALL_FALL_LIP||c.landform==ATLAS_SMALL_FALL_FACE)
            {
                assert(c.waterform==ATLAS_RIVER&&(e&0xc00));wetFall++;
            }
            if(c.landform==ATLAS_GORGE_WALL)
            {
                assert(!c.waterform&&(e&0xc00)&&AtlasTiles_IsCliff(e&1023));cliff++;
            }
            if(c.landform==ATLAS_PLUNGE_POOL)
            {
                assert(c.waterform==ATLAS_RIVER&&AtlasStream_Swimmable(map,x,y));pool++;
                unsigned d=AtlasStream_Depth(map,x,y);if(d>maxDepth)maxDepth=d;
            }
        }
        assert(wetFall&&cliff&&pool&&maxDepth>=3);
        printf("PASS unchanged elevated waterfall with %u blocked falls, %u cliff contacts and %u pool cells (depth%u)\n",wetFall,cliff,pool,maxDepth);
    }
}
int main(void)
{
    setbuf(stdout,NULL);
    for(unsigned i=0;i<sizeof(older48)/sizeof(*older48);i++)
    {
        u32 ph,vi,co;Begin(older48[i].seed,older48[i].gen);
        Record48(older48[i].x,older48[i].y,before48,&ph,&vi,&co);
        assert(ph==older48[i].physical&&vi==older48[i].visual&&co==older48[i].contacts);
    }
    printf("PASS 4,800 immutable older Gen35/42/45 terrain, cliff, cave, waterfall and grade cells\n");
    for(unsigned i=0;i<sizeof(frozen47)/sizeof(*frozen47);i++)Pair48(i);
    printf("Gen48 changed %u profiles and %u native tiles at %u sites; protected %u profiles (%u hydraulic), unchanged water %u, cliff %u/grade %u, %u eligible walkable pairs max height delta %u, graded tier passages %u, grade problems %u, %u connected sites\n",
           changedProfiles,changedTiles,changedSites,protectedProfiles,exactHydraulicProfiles,exactUnchangedWater,activeCliffs,activeGrades,openPairs,maxOpenDelta,realPassPairs,gradeProblems,connectedSites);
    printf("PASS %u actual stream ownership/context tag checks; %u ordinary raised highland tags, %u native walls and %u open crowns\n",tagChecks48,tagOwners48,wallArt48,crownArt48);
    assert(tagOwners48&&wallArt48&&crownArt48);
    LargeComparisons48();
    ExtendedRoute48();
    Activation48();
    Begin(0u,48);WarmMountain48(32978489,3617412);ArtApron48(32978489/20,3617412/20);
    Begin(1571784640u,48);WarmMountain48(0,638119);ArtApron48(0,638119/20);
    NativeGeo48();
    assert(changedSites&&changedProfiles&&changedTiles&&protectedProfiles&&exactHydraulicProfiles&&exactUnchangedWater&&activeCliffs&&activeGrades&&openPairs&&realPassPairs&&connectedSites&&maxOpenDelta<=4&&!gradeProblems);
    return 0;
}
