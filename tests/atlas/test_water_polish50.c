/* Native water transition contract. Frozen historical Gen49 receipts are
 * captured from master 85862073e before the Gen50 changes. Exercise the actual
 * ready ring and point/row selectors, not a synthetic map. The included
 * test_underwater40.c owns "../../src/atlas_stream.c". */
#define main Historical40Contract
#include "test_underwater40.c"
#undef main
#include "atlas_cascade_art.h"
#include "atlas_geo.h"
#include "atlas_tile_rules.h"
#include "atlas_hydraulic.h"
#include "atlas_shore_art50.h"
#include "atlas_surface_depth.h"

enum { AREA50=400 };
struct WaterSite50 {u32 seed; s32 x,y; u32 physical,visual,bed;};
static const struct WaterSite50 ready49[]={
    {0u,2500279,3404745,0x005e94c8u,0x265df191u,0x3c9dd0b9u}, // wet264 sea0 land52 rapid0 fall84 shallow62 open78 broad124 depth edges52 coast0
    {0u,37553153,5532720,0xc9b0d151u,0x671e33c5u,0x4dd3d699u}, // wet224 sea0 land176 rapid0 fall0 shallow51 open77 broad96 depth edges51 coast0
    {1571784640u,25052298,-2127993,0x75ecb31eu,0x0fd690e8u,0x799f1b91u}, // wet235 sea0 land87 rapid0 fall78 shallow84 open96 broad55 depth edges54 coast0
    {1571784640u,39655636,4255932,0xcd05eb0cu,0xa1ce7b77u,0xf0b67c21u}, // wet240 sea0 land118 rapid42 fall0 shallow84 open93 broad63 depth edges62 coast0
    {2928217779u,33412339,-4255968,0x640be005u,0xdb2ab747u,0xf403fb0du}, // wet234 sea0 land85 rapid0 fall81 shallow89 open96 broad49 depth edges55 coast0
    {2928217779u,15042093,3404742,0x14c5a289u,0xca2e24d9u,0x12303035u}, // wet104 sea0 land284 rapid12 fall0 shallow49 open47 broad8 depth edges27 coast0
    {1704718496u,28399088,-1702398,0x1a0069f0u,0x83c46d98u,0x11e82235u}, // wet64 sea0 land310 rapid0 fall26 shallow40 open24 broad0 depth edges18 coast0
    {1704718496u,28379694,-5107158,0xfcd2d838u,0xb3a7fd3du,0x35ccca05u}, // wet188 sea0 land176 rapid36 fall0 shallow63 open63 broad62 depth edges42 coast0
    {3833228140u,30072900,-851208,0x5c922b94u,0xec58109cu,0xce6b9285u}, // wet0 sea0 land400 rapid0 fall0 shallow0 open0 broad0 depth edges0 coast0
    {3833228140u,8767830,3404742,0x5da93b62u,0x74d44ad9u,0x8ffc73f9u}, // wet113 sea0 land265 rapid22 fall0 shallow51 open52 broad10 depth edges32 coast0
    {3833228140u,29217219,-4681557,0x4d70408cu,0x53a626c5u,0x937788d9u}, // wet400 sea0 land0 rapid0 fall0 shallow0 open0 broad400 depth edges0 coast0
    {3833228140u,6731316,260424,0x8f72c6acu,0x53a626c5u,0x44c690b5u}, // wet400 sea0 land0 rapid0 fall0 shallow0 open0 broad400 depth edges0 coast0
    {3833228140u,52143,-9949457,0x615e919au,0x3be48e01u,0xa1a49f2fu}, // wet389 sea389 land0 rapid0 fall0 shallow193 open190 broad6 depth edges115 coast0
    {3833228140u,0,212940,0xec3841d3u,0xdf2174beu,0x5f7de9c1u}, // wet200 sea0 land200 rapid0 fall0 shallow46 open69 broad85 depth edges46 coast0
    {0u,12946039,-115917,0x2ee519a1u,0x2fbdd333u,0xcdfddd0du}, // wet49 sea0 land343 rapid0 fall8 shallow45 open4 broad0 depth edges8 coast0
    {2928217779u,27546586,-124463,0x12207ad9u,0xa54fedf0u,0x4c0f2c1du}, // wet41 sea0 land350 rapid0 fall9 shallow41 open0 broad0 depth edges0 coast0
    {0u,29368117,212780,0x7b91fffdu,0x5f153b63u,0x5a0b17e9u}, // wet260 sea260 land140 rapid0 fall0 shallow40 open60 broad160 depth edges40 coast20
    {0u,2021817,3613640,0x81596c2du,0xb8c05a7du,0xce6b9285u}, // wet0 sea0 land400 rapid0 fall0 shallow0 open0 broad0 depth edges0 coast0
    {0u,20176349,1915160,0x3a88d74du,0xaf27b408u,0x9fbe596du}, // wet160 sea160 land240 rapid0 fall0 shallow40 open60 broad60 depth edges40 coast20
    {42u,17999028,638375,0x739bd25cu,0x1fe5a1bcu,0xeda4a615u}, // wet80 sea80 land320 rapid0 fall0 shallow40 open40 broad0 depth edges20 coast20
    {42u,16713728,3404745,0xc4d4c44au,0x18c84b0fu,0x0c0b6a91u}, // wet85 sea0 land299 rapid16 fall0 shallow45 open40 broad0 depth edges18 coast0
    {42u,26842300,1928928,0x1185ca6du,0xa98c6332u,0x2cdb56a1u}, // wet104 sea0 land296 rapid0 fall0 shallow43 open61 broad0 depth edges21 coast0
    {42u,522318,2340755,0x7913857cu,0xc6267bd1u,0xce6b9285u}, // wet0 sea0 land400 rapid0 fall0 shallow0 open0 broad0 depth edges0 coast0
    {1571784640u,10580550,638375,0x8a7d7dbfu,0x6922f22eu,0x5209adb9u}, // wet220 sea220 land180 rapid0 fall0 shallow58 open102 broad60 depth edges51 coast27
    {1571784640u,36001512,4452004,0xebad4c9au,0x28c3a6d2u,0xbe0ad211u}, // wet40 sea0 land360 rapid0 fall0 shallow35 open5 broad0 depth edges6 coast0
    {1571784640u,10436197,3041826,0x280fc52fu,0x1b2d8647u,0xeb565648u}, // wet220 sea220 land180 rapid0 fall0 shallow40 open60 broad120 depth edges40 coast20
    {2928217779u,25763878,1063970,0x325eb467u,0x8c2d0b3cu,0xce6b9285u}, // wet0 sea0 land400 rapid0 fall0 shallow0 open0 broad0 depth edges0 coast0
    {2928217779u,15042141,3404745,0x4b6804acu,0x1bd7f579u,0xce6b9285u}, // wet0 sea0 land400 rapid0 fall0 shallow0 open0 broad0 depth edges0 coast0
    {2928217779u,973,4686903,0x0f669013u,0xe95a1ea3u,0xbb117a49u}, // wet195 sea0 land205 rapid0 fall0 shallow48 open69 broad78 depth edges46 coast0
    {3833228140u,14074316,638375,0x6b45afccu,0x3c43417au,0xce6b9285u}, // wet0 sea0 land400 rapid0 fall0 shallow0 open0 broad0 depth edges0 coast0
    {3833228140u,19990721,2334636,0xa6d12b43u,0x55e4e2b3u,0x08592f65u}, // wet279 sea0 land121 rapid0 fall0 shallow47 open65 broad167 depth edges43 coast0
    {3833228140u,36317968,1548370,0x3b11ea34u,0xa60a6a6au,0xa2463f2du}, // wet160 sea160 land240 rapid0 fall0 shallow40 open60 broad60 depth edges40 coast20
    {1704718496u,24510878,1063970,0xaf9f5424u,0x1f6d016du,0xce6b9285u}, // wet0 sea0 land400 rapid0 fall0 shallow0 open0 broad0 depth edges0 coast0
    {1704718496u,19195569,5189317,0x6d2b299du,0xaa005a66u,0xe7e117b5u}, // wet184 sea0 land216 rapid0 fall0 shallow44 open68 broad72 depth edges45 coast0
    {1704718496u,11127651,2340755,0xaeabd204u,0x6b634b6du,0x67e431b2u}, // wet180 sea180 land220 rapid0 fall0 shallow40 open60 broad80 depth edges40 coast20
    // Additional positive beach cameras re-frozen by a separate immutable
    // 85862073e source archive after the native sand renderer was authored.
    {2928217779u,21524786,1915160,0x6fb4cc67u,0x90d9db1cu,0xf57a9905u},
    {2928217779u,11408747,2340755,0xe53ac927u,0x8a4f5324u,0xb699a63du},
    {1571784640u,32714660,1915160,0xfcd5a0bfu,0xa821f9b9u,0x06ab6f69u},
};
struct Water50 {
    struct AtlasCell c;
    u16 entry,sem,floor,depth;
    u8 swim,ford,dive,submerged,solid,role;
    s8 grade[2];
    bool8 surface,cascade,reef,lily,shore;
    u16 shoreWords[8];
    u16 surfaceWords[4],cascadeWords[8],reefWords[4],lilyWords[4],bedWords[8];
};
static struct Water50 previous50[AREA50],current50[AREA50];
static unsigned wet50,hazard50,land50,sea50,depthEdges50,coastalEdges50,changedSurface50,changedCascade50;
static unsigned sitesRapid50,sitesCoast50,sitesDepth50,changedShore50,rapidInlet50,rapidOutlet50,nativeSand50,mixedBank50;
static u16 stockGeneral50[4096];
static void LoadOriginal50(void)
{
    FILE *f=fopen("data/tilesets/primary/general/metatiles.bin","rb");assert(f);
    for(unsigned i=0;i<4096;i++)
    {
        int lo=fgetc(f),hi=fgetc(f);assert(lo!=EOF&&hi!=EOF);
        stockGeneral50[i]=(u16)(lo|(hi<<8));
    }
    assert(fgetc(f)==EOF);fclose(f);
}
static void Measure50(s32 wx,s32 wy,struct Water50 cells[AREA50],u32 *physical,u32 *visual,u32 *bed)
{
    const s32 cx=AtlasTerrain_FloorDiv(wx,20),cy=AtlasTerrain_FloorDiv(wy,20);
    AtlasStream_Reset();assert(AtlasStream_Load(map,cx,cy));
    memcpy(saved,map,sizeof(map));Capture();
    *physical=*visual=*bed=2166136261u;
    Feed(physical,gAtlasPlanStats.checksum);Feed(physical,gAtlasPlanStats.habitatChecksum);
    unsigned sea=0,wet=0,land=0,rapid=0,fall=0,shallow=0,open=0,broad=0;
    unsigned depthEdges=0,coastEdges=0;
    for(int y=7;y<27;y++)
    {
        u16 row[20];AtlasTiles_FillRow(row,cx*20,cy*20+y-7,20);
        for(int x=7;x<27;x++)
        {
            struct Water50 *r=&cells[(y-7)*20+x-7];
            s32 a=cx*20+x-7,b=cy*20+y-7;
            memset(r,0,sizeof(*r));
            AtlasTerrain_Sample(a,b,&r->c);struct AtlasCell wrap;
            AtlasTerrain_Sample(a+ATLAS_WORLD_WIDTH,b,&wrap);assert(!memcmp(&r->c,&wrap,sizeof(wrap)));
            const u8 *p=(const u8 *)&r->c;for(unsigned i=0;i<sizeof(r->c);i++)Feed(physical,p[i]);
            assert(AtlasStream_ReadLocalSemantics(map,x,y,&r->entry,&r->sem));
            assert(r->entry==row[x-7]&&r->entry==AtlasTerrain_Tile(a,b)&&r->entry==AtlasTerrain_Tile(a-ATLAS_WORLD_WIDTH,b));
            assert(r->sem==AtlasTiles_Describe(a,b,&r->floor));
            assert((r->sem&3)==r->c.waterform);
            r->role=AtlasStream_HydraulicRole(map,x,y);
            r->swim=AtlasStream_Swimmable(map,x,y);r->ford=AtlasStream_Ford(map,x,y,NULL);
            r->depth=AtlasStream_Depth(map,x,y);r->dive=AtlasStream_Diveable(map,x,y);
            r->solid=AtlasStream_BedSolid(map,x,y);r->submerged=AtlasStream_SubmergedPassable(map,x,y);
            assert(r->dive==(r->depth>=ATLAS_DIVE_MIN_METERS));
            Feed(physical,r->sem);Feed(physical,r->entry&0xfc00);
            Feed(physical,r->role);Feed(physical,r->swim);Feed(physical,r->ford);
            Feed(physical,r->depth);Feed(physical,r->dive);Feed(physical,r->solid);Feed(physical,r->submerged);
            for(unsigned i=0;i<2;i++){r->grade[i]=AtlasStream_Grade(map,x,y,x+(i==0),y+(i==1));Feed(physical,(u8)r->grade[i]);}
            r->surface=AtlasStream_SurfaceWater(map,x,y,r->surfaceWords);
            r->cascade=AtlasCascade_Read(map,x,y,r->entry&1023,r->cascadeWords);
            const u16 *nativeWords=(r->entry&512?gAtlasNatureMetatiles:gAtlasPrimaryMetatiles)+(r->entry&511)*8;
            u16 raw[8];memcpy(raw,nativeWords,sizeof(raw));if(r->surface)memcpy(raw,r->surfaceWords,sizeof(r->surfaceWords));
            r->shore=AtlasShoreArt50_Read(map,x,y,r->entry&1023,raw,stockGeneral50,r->shoreWords);
            r->reef=AtlasStream_Reef(map,x,y,r->reefWords);r->lily=AtlasStream_Lily(map,x,y,r->lilyWords);
            assert(AtlasStream_Bed(map,x,y,r->bedWords));
            Feed(visual,r->entry);Feed(visual,r->floor);Feed(visual,AtlasRules_Attributes(r->entry));Feed(visual,AtlasRules_Placement(r->entry));
            Feed(visual,r->surface);if(r->surface)for(unsigned i=0;i<4;i++)Feed(visual,r->surfaceWords[i]);
            Feed(visual,r->cascade);if(r->cascade)for(unsigned i=0;i<8;i++)Feed(visual,r->cascadeWords[i]);
            Feed(visual,r->reef);if(r->reef)for(unsigned i=0;i<4;i++)Feed(visual,r->reefWords[i]);
            Feed(visual,r->lily);if(r->lily)for(unsigned i=0;i<4;i++)Feed(visual,r->lilyWords[i]);
            for(unsigned i=0;i<8;i++)Feed(bed,r->bedWords[i]);
            if(r->shore)
            {
                assert(r->swim&&!r->role&&(r->sem&0xf0)==0);
                assert(!memcmp(r->shoreWords,raw,8)); // no mutation of animated water plane
                unsigned changed=0;
                for(unsigned q=0;q<4;q++)
                {
                    assert(!!r->shoreWords[q+4]==!!raw[q+4]); // preserve occupied silhouette
                    changed+=r->shoreWords[q+4]!=raw[q+4];
                }
                assert(changed);changedShore50++;
                bool8 stock=FALSE;
                for(unsigned q=4;q<8;q++)stock|=r->shoreWords[q]&&(r->shoreWords[q]>>12)==5
                    &&(r->shoreWords[q]&1023)>=464&&(r->shoreWords[q]&1023)<474;
                if(stock)
                {
                    assert(r->c.waterform==ATLAS_SEA);
                    bool8 match=FALSE;
                    const u16 authored[]={0x12c,0x123,0x196,0x125,0x12b,0x12d,0x195,0x197};
                    for(unsigned i=0;i<8;i++)
                        if(!memcmp(r->shoreWords+4,stockGeneral50+authored[i]*8+4,8))match=TRUE;
                    assert(match);nativeSand50++;
                }
                else mixedBank50++;
                // Refusal on wrong map, mismatched center and pending neighbors.
                u16 rejected[8]={0};
                assert(!AtlasShoreArt50_Read(map+1,x,y,r->entry&1023,raw,stockGeneral50,rejected));
                assert(!AtlasShoreArt50_Read(map,x,y,(r->entry&1023)^1,raw,stockGeneral50,rejected));
                s32 at=Index(sMapX+x+1,sMapY+y);assert(at>=0);
                u16 ready=sEntries[at];sEntries[at]&=~READY;
                assert(!AtlasShoreArt50_Read(map,x,y,r->entry&1023,raw,stockGeneral50,rejected));
                sEntries[at]=ready;
                for(unsigned i=0;i<8;i++)assert(!rejected[i]);
                #ifdef REPORT_SHORE50
                printf("actual shore change seed%u at (%d,%d) id%u: %04x/%04x/%04x/%04x -> %04x/%04x/%04x/%04x\n",
                    gAtlasWorldSeed,a,b,r->entry&1023,raw[4],raw[5],raw[6],raw[7],
                    r->shoreWords[4],r->shoreWords[5],r->shoreWords[6],r->shoreWords[7]);
                #endif
            }
            if(r->role)
            {
                assert(!r->swim&&!r->ford&&!r->depth&&!r->dive);
                rapid+=r->role==ATLAS_HYDRAULIC_RAPID;
                fall+=r->role!=ATLAS_HYDRAULIC_RAPID;
                assert(r->cascade);
                if(AtlasWorld_Generation()==50 && r->role==ATLAS_HYDRAULIC_RAPID)
                {
                    u16 aEntry,aSem,bEntry,bSem;
                    assert(AtlasStream_ReadLocalSemantics(map,x,y-1,&aEntry,&aSem));
                    assert(AtlasStream_ReadLocalSemantics(map,x,y+1,&bEntry,&bSem));
                    unsigned hc=r->sem>>8,ha=aSem>>8,hb=bSem>>8;
                    bool8 inlet=(aSem&0xf3)==ATLAS_RIVER&&AtlasStream_Swimmable(map,x,y-1)
                        &&(aEntry&0xfc00)==0x3400&&ha>=hc&&ha-hc<=1
                        &&AtlasStream_HydraulicRole(map,x,y+1)==ATLAS_HYDRAULIC_RAPID
                        &&(bEntry&0xfc00)==0x3400&&AtlasCascade_Candidate(bEntry&1023)&&hb+1==hc;
                    bool8 outlet=(bSem&0xf3)==ATLAS_RIVER&&AtlasStream_Swimmable(map,x,y+1)
                        &&(bEntry&0xfc00)==0x3400&&hb<=hc&&hc-hb<=1
                        &&AtlasStream_HydraulicRole(map,x,y-1)==ATLAS_HYDRAULIC_RAPID
                        &&(aEntry&0xfc00)==0x3400&&AtlasCascade_Candidate(aEntry&1023)&&hc+1==ha;
                    if(inlet)rapidInlet50++;
                    if(outlet)rapidOutlet50++;
                    for(unsigned q=0;q<4;q++)
                    {
                        u16 expected=0x4000|(gAtlasFlowFirst+12+((q^(q>>1))&1));
                        if(inlet&&q<2)expected=0x4000|((q&1)?0x400:0)|(gAtlasFlowFirst+14);
                        if(outlet&&q>=2)expected=0x4000|((q&1)?0x400:0)|(gAtlasFlowFirst+15);
                        assert(r->cascadeWords[q]==expected);
                    }
                }
            }
            if(r->swim){wet++;sea+=r->c.waterform==ATLAS_SEA;shallow+=r->depth<3;open+=r->depth>=3&&r->depth<6;broad+=r->depth>=6;}
            land+=r->c.waterform==ATLAS_DRY;
        }
    }
    for(unsigned y=0;y<20;y++)for(unsigned x=0;x<20;x++)
    {
        const struct Water50 *a=&cells[y*20+x];
        for(unsigned k=0;k<2;k++)
        {
            if((!k&&x==19)||(k&&y==19))continue;
            const struct Water50 *b=a+(k?20:1);
            if(a->swim&&b->swim)
                depthEdges+=(a->depth<3)!=(b->depth<3)|| (a->depth<6)!=(b->depth<6);
            coastEdges+=(a->c.waterform==ATLAS_DRY&&b->c.waterform==ATLAS_SEA)
                ||(b->c.waterform==ATLAS_DRY&&a->c.waterform==ATLAS_SEA);
        }
    }
    printf("{%uu,%d,%d,0x%08xu,0x%08xu,0x%08xu}, // wet%u sea%u land%u rapid%u fall%u shallow%u open%u broad%u depth edges%u coast%u\n",
           gAtlasWorldSeed,wx,wy,*physical,*visual,*bed,wet,sea,land,rapid,fall,shallow,open,broad,depthEdges,coastEdges);
    if(AtlasWorld_Generation()==50)
    {wet50+=wet;sea50+=sea;land50+=land;hazard50+=rapid+fall;depthEdges50+=depthEdges;coastalEdges50+=coastEdges;
     sitesRapid50+=rapid!=0;sitesCoast50+=coastEdges!=0;sitesDepth50+=depthEdges!=0;}
    Refusal(17,17);assert(!memcmp(saved,map,sizeof(map)));NoMutation();
}
static void Pair50(const struct WaterSite50 *s)
{
    u32 p,v,b;
    Begin(s->seed,49);Measure50(s->x,s->y,previous50,&p,&v,&b);
    assert(p==s->physical&&v==s->visual&&b==s->bed); // independent immutable baseline
    unsigned changes=0;
    Begin(s->seed,50);Measure50(s->x,s->y,current50,&p,&v,&b);
    assert(p==s->physical&&b==s->bed); // unchanged physical, ecology, bed geometry
    for(unsigned i=0;i<AREA50;i++)
    {
        const struct Water50 *o=&previous50[i],*n=&current50[i];
        // No Gen50 change is allowed to modify source terrain, native tile
        // identity/behavior, actual solid collision, diving, or climbing.
        assert(!memcmp(&o->c,&n->c,sizeof(o->c)));
        assert(o->entry==n->entry&&o->sem==n->sem&&o->floor==n->floor);
        assert(o->swim==n->swim&&o->depth==n->depth&&o->ford==n->ford&&o->dive==n->dive
            &&o->role==n->role&&o->solid==n->solid&&o->submerged==n->submerged);
        assert(!memcmp(o->grade,n->grade,sizeof(o->grade)));
        assert(o->reef==n->reef&&o->lily==n->lily&&o->cascade==n->cascade&&o->surface==n->surface);
        assert(!memcmp(o->bedWords,n->bedWords,sizeof(o->bedWords)));
        if(o->reef)assert(!memcmp(o->reefWords,n->reefWords,sizeof(o->reefWords)));
        if(o->lily)assert(!memcmp(o->lilyWords,n->lilyWords,sizeof(o->lilyWords)));
        if(memcmp(o->surfaceWords,n->surfaceWords,sizeof(o->surfaceWords)))
        {
            assert(n->swim&&n->surface&&!n->role);
            assert(n->c.waterform==ATLAS_SEA||n->c.waterform==ATLAS_LAKE);
            assert(n->depth>=3);
            for(unsigned q=0;q<4;q++)
            {
                assert((n->surfaceWords[q]>>12)==4);
                unsigned id=n->surfaceWords[q]&1023;
                assert(id>=432&&id<462);
            }
            changedSurface50++;changes++;
        }
        if(memcmp(o->cascadeWords,n->cascadeWords,sizeof(o->cascadeWords)))
        {
            assert(n->cascade&&n->role==ATLAS_HYDRAULIC_RAPID&&!n->swim);
            // Only the water body can change; preserve exact native bank mask.
            assert(!memcmp(o->cascadeWords+4,n->cascadeWords+4,8));
            changedCascade50++;changes++;
        }
        if(n->shore){assert(!o->shore&&n->swim);changes++;}
    }
    if(changes)printf("PASS Gen50 only-water visual improvements in %u cells at seed%u (%d,%d)\n",changes,s->seed,s->x,s->y);
}
struct Replay50 {
    u16 entry,sem,depth,words[4],cascadeWords[8],shoreWords[8],bedWords[8];
    u8 swim,ford,dive,role,surface,cascade,shore,solid,submerged;
};
static struct Replay50 Read50(int x,int y)
{
    struct Replay50 r={0};
    assert(AtlasStream_ReadLocalSemantics(map,x,y,&r.entry,&r.sem));
    r.swim=AtlasStream_Swimmable(map,x,y);r.ford=AtlasStream_Ford(map,x,y,NULL);
    r.depth=AtlasStream_Depth(map,x,y);r.dive=AtlasStream_Diveable(map,x,y);
    r.role=AtlasStream_HydraulicRole(map,x,y);r.solid=AtlasStream_BedSolid(map,x,y);r.submerged=AtlasStream_SubmergedPassable(map,x,y);
    r.surface=AtlasStream_SurfaceWater(map,x,y,r.words);
    r.cascade=AtlasCascade_Read(map,x,y,r.entry&1023,r.cascadeWords);
    u16 raw[8];memcpy(raw,(r.entry&512?gAtlasNatureMetatiles:gAtlasPrimaryMetatiles)+(r.entry&511)*8,sizeof(raw));
    if(r.surface)memcpy(raw,r.words,sizeof(r.words));
    r.shore=AtlasShoreArt50_Read(map,x,y,r.entry&1023,raw,stockGeneral50,r.shoreWords);
    assert(AtlasStream_Bed(map,x,y,r.bedWords));
    return r;
}
static void Same50(const struct Replay50 *a,const struct Replay50 *b)
{
    assert(a->entry==b->entry&&a->sem==b->sem&&a->depth==b->depth&&a->swim==b->swim&&a->ford==b->ford
        &&a->dive==b->dive&&a->role==b->role&&a->solid==b->solid&&a->submerged==b->submerged);
    assert(a->surface==b->surface&&a->cascade==b->cascade&&a->shore==b->shore);
    if(a->surface)assert(!memcmp(a->words,b->words,sizeof(a->words)));
    if(a->cascade)assert(!memcmp(a->cascadeWords,b->cascadeWords,sizeof(a->cascadeWords)));
    if(a->shore)assert(!memcmp(a->shoreWords,b->shoreWords,sizeof(a->shoreWords)));
    assert(!memcmp(a->bedWords,b->bedWords,sizeof(a->bedWords)));
}
static void Warm50(s32 endX,s32 endY,bool8 vertical)
{
    // Live ring presentation is sampled before direct/cold oracles can warm
    // terrain lookup caches. Exercise both axes and world longitude wrap.
    struct Sample {s32 x,y;struct Replay50 r;} samples[41*9];
    unsigned n=0;
    s32 x=endX-(vertical?0:40),y=endY-(vertical?40:0);
    s32 cx=AtlasTerrain_FloorDiv(x,20),cy=AtlasTerrain_FloorDiv(y,20);
    AtlasWater_Reset();AtlasStream_Reset();assert(AtlasStream_Load(map,cx,cy));
    for(unsigned f=0;f<80;f++)AtlasStream_Tick(cx,cy,x-cx*20,y-cy*20);
    for(unsigned step=0;step<=40;step++)
    {
        if(step)
        {
            assert(AtlasStream_CanStep(vertical?1:4));
            x+=!vertical;y+=vertical;
            s32 nx=AtlasTerrain_FloorDiv(x,20),ny=AtlasTerrain_FloorDiv(y,20);
            if(nx!=cx||ny!=cy){cx=nx;cy=ny;assert(AtlasStream_Load(map,cx,cy));}
            for(unsigned f=0;f<8;f++)AtlasStream_Tick(cx,cy,x-cx*20,y-cy*20);
        }
        for(int dy=-1;dy<=1;dy++)for(int dx=-1;dx<=1;dx++)
        {
            struct Sample *s=&samples[n++];s->x=x+dx;s->y=y+dy;s->r=Read50(s->x-cx*20+7,s->y-cy*20+7);
        }
    }
    assert(gAtlasCacheMisses==1&&gAtlasCacheHits==2&&!gAtlasStreamWaits);
    cx=9999999;cy=9999999;
    for(unsigned i=0;i<n;i++)
    {
        struct Sample *s=&samples[i];int ix=s->x-cx*20+7,iy=s->y-cy*20+7;
        // Compare from a centered cold map with full ready-neighbor margins.
        if(ix<7||ix>=27||iy<7||iy>=27)
        {
            cx=AtlasTerrain_FloorDiv(s->x,20);cy=AtlasTerrain_FloorDiv(s->y,20);
            AtlasStream_Reset();assert(AtlasStream_Load(map,cx,cy));ix=s->x-cx*20+7;iy=s->y-cy*20+7;
        }
        struct Replay50 r=Read50(ix,iy);Same50(&s->r,&r);
    }
    printf("PASS Gen50 %u ready-art cold replays, 40 warm steps, two chunk seams, %s axis, no frontier waits\n",n,vertical?"vertical":"horizontal");
}
int main(void)
{
    setbuf(stdout,NULL);LoadOriginal50();
    for(unsigned i=0;i<sizeof(ready49)/sizeof(*ready49);i++)Pair50(&ready49[i]);
    assert(sitesRapid50>=4&&sitesCoast50>=5&&sitesDepth50>=12);
    printf("PASS %zu independent historical 20x20 windows (%zu cells), %u actual wet (%u marine), %u dry, %u hazard, %u depth contacts, %u marine land contacts; physics, native entries and bed geometry unchanged\n",
        sizeof(ready49)/sizeof(*ready49),AREA50*sizeof(ready49)/sizeof(*ready49),wet50,sea50,land50,hazard50,depthEdges50,coastalEdges50);
    printf("PASS Gen50 current visual replacements: depth%u rapid%u (inlets%u outlets%u) local-bank%u (native sand%u mixed%u)\n",changedSurface50,changedCascade50,rapidInlet50,rapidOutlet50,changedShore50,nativeSand50,mixedBank50);
    assert(changedSurface50>0&&changedCascade50>0&&nativeSand50>0&&mixedBank50>0);
    Begin(1571784640u,50);Warm50(39655636,4255932,FALSE);
    Begin(42u,50);Warm50(17999028,638375,TRUE);
    Begin(3833228140u,50);Warm50(0,212940,FALSE);
    return 0;
}
