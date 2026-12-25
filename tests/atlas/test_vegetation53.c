/* Historical Gen52 receipts are frozen from immutable master 94dc46c6.
 * Actual forest/jungle/taiga, three exact beach views, waterfall, cave, mountain, rivers and lakes; not a
 * synthetic terrain patch. The included historical harness owns "../../src/atlas_stream.c". */
#define main Historical40Contract
#include "test_underwater40.c"
#undef main
#include "atlas_cascade_art.h"
#include "atlas_shore_art50.h"
#include "atlas_tile_rules.h"
#include "atlas_geo.h"
#include "atlas_beach_cover51.h"
#include "atlas_vegetation.h"
#include <time.h>

enum { N53=81, AREA53=N53*N53, DETAIL53=400 };
struct Site53 {u32 seed;s32 x,y;u8 coast;u32 broad,detail,material;};
static const struct Site53 sites53[]={
    {2928217779u,11408750,2340755,1,0x108f7e22u,0x60f907aeu,0x3d0d6c4fu},
    {2928217779u,11408753,2340755,1,0x99e9dea8u,0x60f907aeu,0xfd225b43u},
    {1571784640u,11107467,2340755,1,0x22317d36u,0xc5d85651u,0xf4236bcdu},
    {2928217779u,15654296,-1875282,0,0x66a382ddu,0x7f18dd24u,0xbb0a5e17u}, /* actual inland jungle */
    {2928217779u,27546586,-124463,0,0xe45e9166u,0x3bd00f2cu,0x2346ef24u},
    {2928217779u,2087191,3191946,0,0x15541275u,0x1acc7642u,0x9b710e50u},
    {2928217779u,17115124,1063714,0,0x12932accu,0xdf3cf9ceu,0x7c3b0ba0u},
    {3833228140u,0,212940,0,0x3fd2a594u,0x08cb836cu,0xb90230c7u},
    {1571784640u,36001512,4452004,0,0x4835a0d2u,0x82d18fe9u,0x6ccda1aau},
    {2928217779u,0,104782,0,0x81ed0527u,0xf04478a9u,0xd20a5efdu},
    {2928217779u,18785100,1063906,0,0xa88dbf90u,0xbbacc5a6u,0x7873728au},
    {2928217779u,22959571,1489501,0,0xe8fb21bau,0x0a0b3f1au,0x8020cc24u},
    {2928217779u,3339543,6596641,0,0x094a4d9eu,0xd839e3d8u,0x98831591u},
    {2928217779u,21498220,647071,0,0x5a9b7ad6u,0xc0563110u,0xcc8c150au},
    {2928217779u,2209543,5319920,0,0xc07b1ec3u,0xd099d2bfu,0x5d07ad1bu},
    {1571784640u,5844206,1489501,0,0xc2f37858u,0xbadadf0cu,0x1ee6e2d7u},
    {1571784640u,1669727,7022236,0,0x8707aa8eu,0x8bbfa95au,0x4747c929u},
    {1571784640u,4181720,425578,0,0x3adefa4bu,0x330866acu,0x06406fffu},
    {1571784640u,7931510,1607631,0,0x785807b3u,0x6af1d1a3u,0x940b433eu},
    {3833228140u,38822624,1063906,0,0x2c8ca953u,0xc8e7a549u,0xeddb8034u},
    {3833228140u,7931454,1489501,0,0x8761bbcfu,0xb0a088f1u,0xd88fd1a6u},
    {3833228140u,20872451,6596649,0,0xa88d7221u,0x4354619cu,0xe7e37367u},
    {3833228140u,7723031,640005,0,0x77fd594au,0x4b972848u,0x67323890u},
    {3833228140u,6147566,2766350,0,0xd362a7d8u,0xd4c32361u,0xaec7f755u},
};
struct Broad53 {struct AtlasCell c;u8 ground;};
static struct Broad53 before53[AREA53];
static u16 stock53[4096];
static void LoadStock53(void)
{
    FILE *f=fopen("data/tilesets/primary/general/metatiles.bin","rb");assert(f);
    for(unsigned i=0;i<4096;i++) {int lo=fgetc(f),hi=fgetc(f);assert(lo!=EOF&&hi!=EOF);stock53[i]=(u16)(lo|(hi<<8));}
    assert(fgetc(f)==EOF);fclose(f);
}
static u32 BroadRead53(const struct Site53 *site,struct Broad53 cells[AREA53])
{
    u32 hash=2166136261u;
    Feed(&hash,gAtlasPlanStats.checksum);Feed(&hash,gAtlasPlanStats.habitatChecksum);
    for(int y=0;y<N53;y++)for(int x=0;x<N53;x++)
    {
        s32 wx=site->x+x-N53/2,wy=site->y+y-N53/2;
        struct Broad53 *r=&cells[y*N53+x];struct AtlasPlanSample p;
        AtlasTerrain_Sample(wx,wy,&r->c);
        r->ground=AtlasTerrain_GroundHeight(wx,wy,&p);
        const u8 *bytes=(const u8 *)&r->c;
        for(unsigned i=0;i<sizeof(r->c);i++)Feed(&hash,bytes[i]);
        Feed(&hash,r->ground);
    }
    return hash;
}
struct Detail53 {
    u16 entry,semantic,depth;
    u8 swim,ford,dive,role,solid,submerged;
    s8 grade[2];
    u32 art;
    u16 neighbor[2];
};
static struct Detail53 physical53[2][DETAIL53];
static u32 DetailRead53(const struct Site53 *site,unsigned pair)
{
    s32 cx=AtlasTerrain_FloorDiv(site->x,20),cy=AtlasTerrain_FloorDiv(site->y,20);
    AtlasStream_Reset();assert(AtlasStream_Load(map,cx,cy));memcpy(saved,map,sizeof(map));Capture();
    u32 hash=2166136261u;Feed(&hash,gAtlasPlanStats.checksum);Feed(&hash,gAtlasPlanStats.habitatChecksum);
    for(int y=7;y<27;y++)
    {
        u16 row[20];AtlasTiles_FillRow(row,cx*20,cy*20+y-7,20);
        for(int x=7;x<27;x++)
        {
            s32 wx=cx*20+x-7,wy=cy*20+y-7;
            struct AtlasCell c,w;AtlasTerrain_Sample(wx,wy,&c);AtlasTerrain_Sample(wx+ATLAS_WORLD_WIDTH,wy,&w);
            assert(!memcmp(&c,&w,sizeof(c)));
            const u8 *bytes=(const u8 *)&c;for(unsigned i=0;i<sizeof(c);i++)Feed(&hash,bytes[i]);
            u16 entry,sem,floor;assert(AtlasStream_ReadLocalSemantics(map,x,y,&entry,&sem));
            assert(entry==row[x-7]&&entry==AtlasTerrain_Tile(wx,wy)&&entry==AtlasTerrain_Tile(wx-ATLAS_WORLD_WIDTH,wy));
            assert(sem==AtlasTiles_Describe(wx,wy,&floor)&&(sem&3)==c.waterform);
            Feed(&hash,entry);Feed(&hash,sem);Feed(&hash,floor);Feed(&hash,AtlasRules_Attributes(entry));Feed(&hash,AtlasRules_Placement(entry));
            bool8 wet=AtlasStream_Swimmable(map,x,y),ford=AtlasStream_Ford(map,x,y,NULL),dive=AtlasStream_Diveable(map,x,y);
            unsigned depth=AtlasStream_Depth(map,x,y),role=AtlasStream_HydraulicRole(map,x,y);
            assert(dive==(depth>=ATLAS_DIVE_MIN_METERS));assert(!depth||wet);
            assert(!role||(!wet&&!ford&&!depth&&!dive));
            Feed(&hash,wet);Feed(&hash,ford);Feed(&hash,depth);Feed(&hash,dive);Feed(&hash,role);
            Feed(&hash,AtlasStream_BedSolid(map,x,y));Feed(&hash,AtlasStream_SubmergedPassable(map,x,y));
            s8 gx=AtlasStream_Grade(map,x,y,x+1,y),gy=AtlasStream_Grade(map,x,y,x,y+1);
            assert(gx==-AtlasStream_Grade(map,x+1,y,x,y)&&gy==-AtlasStream_Grade(map,x,y+1,x,y));
            Feed(&hash,(u8)gx);Feed(&hash,(u8)gy);
            struct Detail53 *receipt=&physical53[pair][(y-7)*20+x-7];
            *receipt=(struct Detail53){entry,sem,depth,wet,ford,dive,role,
                AtlasStream_BedSolid(map,x,y),AtlasStream_SubmergedPassable(map,x,y),{gx,gy},0,{0,0}};
#define FEED_ART(v) do { Feed(&hash,(v)); Feed(&artwork,(v)); } while(0)
            u16 nextSem;
            assert(AtlasStream_ReadLocalSemantics(map,x+1,y,&receipt->neighbor[0],&nextSem));
            assert(AtlasStream_ReadLocalSemantics(map,x,y+1,&receipt->neighbor[1],&nextSem));
            u16 base[8],words[8];u32 artwork=2166136261u;
            memcpy(base,(entry&512?gAtlasNatureMetatiles:gAtlasPrimaryMetatiles)+(entry&511)*8,sizeof(base));
            bool8 art=AtlasStream_SurfaceWater(map,x,y,words);FEED_ART(art);
            if(art){for(unsigned i=0;i<4;i++)FEED_ART(words[i]);memcpy(base,words,8);}
            art=AtlasCascade_Read(map,x,y,entry&1023,words);FEED_ART(art);if(art)for(unsigned i=0;i<8;i++)FEED_ART(words[i]);
            art=AtlasShoreArt50_Read(map,x,y,entry&1023,base,stock53,words);FEED_ART(art);if(art)for(unsigned i=0;i<8;i++)FEED_ART(words[i]);
            art=AtlasStream_Reef(map,x,y,words);FEED_ART(art);if(art)for(unsigned i=0;i<4;i++)FEED_ART(words[i]);
            art=AtlasStream_Lily(map,x,y,words);FEED_ART(art);if(art)for(unsigned i=0;i<4;i++)FEED_ART(words[i]);
            assert(AtlasStream_Bed(map,x,y,words));for(unsigned i=0;i<8;i++)FEED_ART(words[i]);
            receipt->art=artwork;
#undef FEED_ART
        }
    }
    assert(!memcmp(map,saved,sizeof(map)));NoMutation();
    return hash;
}


static u8 materials53[2][AREA53];
static u16 entries53[2][AREA53], semantics53[2][AREA53],proposals53[2][AREA53];
static u32 MaterialRead53(const struct Site53 *site,unsigned pair)
{
    u32 hash=2166136261u;
    for(unsigned i=0;i<AREA53;i++){
        s32 x=site->x+i%N53-N53/2,y=site->y+i/N53-N53/2;
        u16 floor,sem=AtlasTiles_Describe(x,y,&floor);
        materials53[pair][i]=sem&3?4:(sem>>2)&3;semantics53[pair][i]=sem;proposals53[pair][i]=floor;
        entries53[pair][i]=AtlasTerrain_Tile(x,y);
        Feed(&hash,sem);Feed(&hash,floor);Feed(&hash,entries53[pair][i]);
    }
    return hash;
}
static void CheckCompleteTree53(const struct Site53 *site,unsigned n,u16 entry)
{
    unsigned first=AtlasVegetation_First(entry),part=AtlasVegetation_Part(entry);
    s32 x=site->x+n%N53-N53/2-part%3,y=site->y+n/N53-N53/2-part/3;
    for(unsigned j=0;j<9;j++){
        u16 tile=AtlasTerrain_Tile(x+j%3,y+j/3);
        assert((tile&1023)==first+j);
        assert(tile&0xc00);
    }
}
struct Replay53 {
    u16 entry,sem,depth;
    u16 surfaceWords[4],shoreWords[8],bedWords[8];
    u8 swim,dive,solid,submerged,surface,shore;
    s8 grade[2];
};
static struct Replay53 Ready53(int x,int y)
{
    struct Replay53 r={0};assert(AtlasStream_ReadLocalSemantics(map,x,y,&r.entry,&r.sem));
    r.depth=AtlasStream_Depth(map,x,y);r.swim=AtlasStream_Swimmable(map,x,y);
    r.dive=AtlasStream_Diveable(map,x,y);r.solid=AtlasStream_BedSolid(map,x,y);
    r.submerged=AtlasStream_SubmergedPassable(map,x,y);
    r.grade[0]=AtlasStream_Grade(map,x,y,x+1,y);r.grade[1]=AtlasStream_Grade(map,x,y,x,y+1);
    r.surface=AtlasStream_SurfaceWater(map,x,y,r.surfaceWords);
    u16 base[8];memcpy(base,(r.entry&512?gAtlasNatureMetatiles:gAtlasPrimaryMetatiles)+(r.entry&511)*8,sizeof(base));
    if(r.surface)memcpy(base,r.surfaceWords,8);
    r.shore=AtlasShoreArt50_Read(map,x,y,r.entry&1023,base,stock53,r.shoreWords);
    assert(AtlasStream_Bed(map,x,y,r.bedWords));
    return r;
}
static void CompareReady53(const struct Replay53 *a,const struct Replay53 *b)
{
    assert(a->entry==b->entry&&a->sem==b->sem&&a->depth==b->depth
        &&a->swim==b->swim&&a->dive==b->dive&&a->solid==b->solid
        &&a->submerged==b->submerged&&a->surface==b->surface&&a->shore==b->shore);
    assert(!memcmp(a->grade,b->grade,sizeof(a->grade)));
    assert(!memcmp(a->bedWords,b->bedWords,sizeof(a->bedWords)));
    if(a->surface)assert(!memcmp(a->surfaceWords,b->surfaceWords,sizeof(a->surfaceWords)));
    if(a->shore)assert(!memcmp(a->shoreWords,b->shoreWords,sizeof(a->shoreWords)));
}
static void Warm53(s32 endX,s32 endY,bool8 vertical)
{
    // Read live ready-ring state before direct/cold reference queries.
    struct Sample {s32 x,y;struct Replay53 r;} samples[41*9];
    unsigned n=0;s32 x=endX-(vertical?0:40),y=endY-(vertical?40:0);
    s32 cx=AtlasTerrain_FloorDiv(x,20),cy=AtlasTerrain_FloorDiv(y,20);
    clock_t t=clock();
    AtlasWater_Reset();AtlasStream_Reset();assert(AtlasStream_Load(map,cx,cy));
    for(unsigned f=0;f<80;f++)AtlasStream_Tick(cx,cy,x-cx*20,y-cy*20);
    for(unsigned step=0;step<=40;step++)
    {
        if(step)
        {
            assert(AtlasStream_CanStep(vertical?1:4));x+=!vertical;y+=vertical;
            s32 nx=AtlasTerrain_FloorDiv(x,20),ny=AtlasTerrain_FloorDiv(y,20);
            if(nx!=cx||ny!=cy){cx=nx;cy=ny;assert(AtlasStream_Load(map,cx,cy));}
            for(unsigned f=0;f<8;f++)AtlasStream_Tick(cx,cy,x-cx*20,y-cy*20);
        }
        for(int dy=-1;dy<=1;dy++)for(int dx=-1;dx<=1;dx++)
        {
            struct Sample *s=&samples[n++];s->x=x+dx;s->y=y+dy;s->r=Ready53(s->x-cx*20+7,s->y-cy*20+7);
        }
    }
    assert(gAtlasCacheMisses==1&&gAtlasCacheHits==2&&!gAtlasStreamWaits);
    double elapsed=(double)(clock()-t)/CLOCKS_PER_SEC;
    cx=9999999;cy=9999999;
    for(unsigned i=0;i<n;i++)
    {
        struct Sample *s=&samples[i];int ix=s->x-cx*20+7,iy=s->y-cy*20+7;
        if(ix<7||ix>=27||iy<7||iy>=27)
        {
            cx=AtlasTerrain_FloorDiv(s->x,20);cy=AtlasTerrain_FloorDiv(s->y,20);
            AtlasStream_Reset();assert(AtlasStream_Load(map,cx,cy));ix=s->x-cx*20+7;iy=s->y-cy*20+7;
        }
        struct Replay53 r=Ready53(ix,iy);CompareReady53(&s->r,&r);
    }
    printf("PASS %u cold exact vegetation-ready entry/depth/grade/art replays, 40 warm steps/two seams, %s axis; no frontier waits, host CPU %.3fs\n",n,vertical?"vertical":"horizontal",elapsed);
}

static unsigned totalTree, changedTree, changedCoast, localBypasses, networkProofs, densityProofs, changedGladeWitnesses;
static bool8 Open53(unsigned n,unsigned pair)
{
    return !(entries53[pair][n]&0xc00) && materials53[pair][n]!=4;
}
static bool8 ConnectedPatch53(unsigned px,unsigned py)
{
    // Actual cardinal traversability within an ordinary flat 20x20 patch:
    // prove the largest open component visits all four sides. Require
    // ≥90% of all open patches to belong to it, not decorative geometry.
    unsigned next[400],largest=0,total=0,edge=0;u8 seen[400]={0};
    for(unsigned n=0;n<400;n++)total+=Open53((py*20+n/20)*N53+px*20+n%20,1);
    for(unsigned start=0;start<400;start++){
        unsigned head=0,tail=0,sides=0;
        if(seen[start]||!Open53((py*20+start/20)*N53+px*20+start%20,1))continue;
        next[tail++]=start;seen[start]=1;
        while(head<tail){
            unsigned n=next[head++],x=n%20,y=n/20;
            if(!x)sides|=1;
            if(x==19)sides|=2;
            if(!y)sides|=4;
            if(y==19)sides|=8;
            const int delta[]={-1,1,-20,20};
            bool8 valid[]={x>0,x<19,y>0,y<19};
            for(unsigned k=0;k<4;k++)if(valid[k]){
                unsigned j=(int)n+delta[k];
                if(!seen[j]&&Open53((py*20+j/20)*N53+px*20+j%20,1)){
                    seen[j]=1;next[tail++]=j;
                }
            }
        }
        if(tail>largest){largest=tail;edge=sides;}
    }
    return total>=240 && largest*10>=total*9 && edge==15;
}
static void Inspect53(const struct Site53 *s)
{
    unsigned trees[2]={0},diff=0,green=0,coast=0,oldOpen=0,local=0,connected=0,flat=0;
    // Independent patch statistic: 16 disjoint 20x20 interior subwindows.
    unsigned minTrees=400,maxTrees=0,eligiblePatches=0,barePatches=0;
    for(unsigned i=0;i<AREA53;i++){
        u16 a=entries53[0][i],b=entries53[1][i],sa=semantics53[0][i],sb=semantics53[1][i];
        const struct AtlasCell *c=&before53[i].c;
        bool8 ta=AtlasVegetation_IsTree(a),tb=AtlasVegetation_IsTree(b);
        if(sa!=sb)fprintf(stderr,"semantic changed seed%u site%d,%d tile%u: %04x->%04x\n",s->seed,s->x,s->y,i,sa,sb);
        assert(sa==sb);
        if(c->waterform)assert(a==b);
        trees[0]+=ta;trees[1]+=tb;oldOpen+=Open53(i,0);
        if(a!=b){
            diff++;
            if(ta||tb)changedTree++;
            else if((a&0xfc00)!=(b&0xfc00))fprintf(stderr,"non-tree physical changed seed%u tile%d,%d %04x->%04x proposals %04x->%04x sem %04x/%04x form %u height %u biome %u\n",s->seed,s->x+(int)(i%N53)-N53/2,s->y+(int)(i/N53)-N53/2,a,b,proposals53[0][i],proposals53[1][i],sa,sb,c->landform,c->elevation,c->biome);
            assert(ta||tb||((a&0xfc00)==(b&0xfc00)));
        }
        if(tb){
            assert(!c->waterform && (b&0xc00)==PACK_COLLISION(1));
            // Check every actual crown including ones crossing window edge.
            if(!AtlasVegetation_Part(b) || i%N53<2 || i/N53<2)CheckCompleteTree53(s,i,b);
            if(c->landform==ATLAS_COAST&&c->elevation<=122) {
                assert(c->elevation>=121);assert(!ta);coast++;
            }
            if(!ta && AtlasVegetation_Part(b)==0 && i%N53>=1 && i/N53>=1 && i%N53+3<N53 && i/N53+3<N53){
                bool8 oldRing=TRUE,newRing=TRUE;unsigned pass=0;
                for(int y=-1;y<=3;y++)for(int x=-1;x<=3;x++)if(x==-1||x==3||y==-1||y==3){
                    unsigned n=(int)i+y*N53+x;oldRing&=Open53(n,0);newRing&=Open53(n,1);pass++;
                }
                assert(pass==16);
                if(oldRing){assert(newRing);local++;}
            }
        }
        green+=(sb&255)==0;
    }
    for(unsigned py=0;py<4;py++)for(unsigned px=0;px<4;px++){
        unsigned woods=0,count=0;
        for(unsigned y=0;y<20;y++)for(unsigned x=0;x<20;x++){
            unsigned i=(py*20+y)*N53+px*20+x;
            const struct AtlasCell *c=&before53[i].c;
            woods+=(semantics53[1][i]&255)==0 && (c->biome==ATLAS_JUNGLE||c->biome==ATLAS_FOREST||c->biome==ATLAS_TAIGA);
            count+=AtlasVegetation_IsTree(entries53[1][i]);
        }
        if(woods==400){flat++;assert(ConnectedPatch53(px,py));networkProofs++;connected++;}
        if(woods>=360){ eligiblePatches++;barePatches+=count==0; if(count<minTrees)minTrees=count;if(count>maxTrees)maxTrees=count; }
    }
    if(eligiblePatches>=4&&maxTrees-minTrees>=36)densityProofs++;
    if(diff&&eligiblePatches>=4&&barePatches&&maxTrees>=90)changedGladeWitnesses++;
    for(unsigned i=0;i<DETAIL53;i++){
        const struct Detail53 *a=&physical53[0][i],*b=&physical53[1][i];
        assert(a->semantic==b->semantic&&a->depth==b->depth&&a->swim==b->swim&&a->ford==b->ford
            &&a->dive==b->dive&&a->role==b->role&&a->solid==b->solid&&a->submerged==b->submerged);
        for(unsigned k=0;k<2;k++)if(a->grade[k]!=b->grade[k]){
            // The grade interface intentionally returns zero for blocked
            // tree endpoints; removing/adding a real crown can expose or
            // conceal an unchanged underlying grade. Never allow unrelated
            // visual fallback, terrain or geometry to change the grade.
            bool8 treeChange=AtlasVegetation_IsTree(a->entry)!=AtlasVegetation_IsTree(b->entry)
                || AtlasVegetation_IsTree(a->neighbor[k])!=AtlasVegetation_IsTree(b->neighbor[k]);
            if(!treeChange)fprintf(stderr,"Unexpected grade seed%u tile%d,%d axis%u %d->%d entries %04x/%04x neighbor %04x/%04x\n",
                s->seed,AtlasTerrain_FloorDiv(s->x,20)*20+(int)(i%20),AtlasTerrain_FloorDiv(s->y,20)*20+(int)(i/20),k,
                a->grade[k],b->grade[k],a->entry,b->entry,a->neighbor[k],b->neighbor[k]);
            assert(treeChange);
        }

        // Protected water and hydraulics keep exact art, not just depth.
        if((a->semantic&3)||a->role){assert(a->entry==b->entry&&a->art==b->art);}
    }
    totalTree+=trees[1];changedCoast+=coast;localBypasses+=local;
    printf("seed%u (%d,%d) old/new crown parts %u/%u, %u tile changes, new coastal parts %u, local bypasses %u, %u eligible 20x20 woods windows [%u..%u crown parts, %u empty]",
        s->seed,s->x,s->y,trees[0],trees[1],diff,coast,local,eligiblePatches,eligiblePatches?minTrees:0,maxTrees,barePatches);
    printf(" flat patches %u/%u have four-side cardinal network",connected,flat);
    (void)oldOpen;(void)green;
    puts("");
}
int main(void)
{
    setbuf(stdout,NULL);LoadStock53();static struct Broad53 current[AREA53];
    for(unsigned i=0;i<sizeof(sites53)/sizeof(*sites53);i++){
        const struct Site53 *s=&sites53[i];Begin(s->seed,52);
        assert(BroadRead53(s,before53)==s->broad);
        assert(DetailRead53(s,0)==s->detail);
        assert(MaterialRead53(s,0)==s->material);
        Begin(s->seed,53);
        assert(BroadRead53(s,current)==s->broad);
        assert(!memcmp(current,before53,sizeof(current)));
        DetailRead53(s,1);MaterialRead53(s,1);Inspect53(s);
    }
    assert(totalTree>1000&&changedTree>100&&changedCoast>0&&localBypasses>20);
    assert(networkProofs>=2&&densityProofs>=2&&changedGladeWitnesses>=3);
    printf("PASS %zu frozen Gen52 geography/art windows, %zu detailed paired physical receipts, %u current tree parts, %u changed tree tiles, %u coastal tree parts, %u local bypasses, %u network witnesses, %u density witnesses, %u changed stand clearings beside dense patches\n",
        sizeof(sites53)/sizeof(*sites53),DETAIL53*sizeof(sites53)/sizeof(*sites53),totalTree,changedTree,changedCoast,localBypasses,networkProofs,densityProofs,changedGladeWitnesses);
    Begin(2928217779u,53);Warm53(18785100,1063906,FALSE);Warm53(18785100,1063906,TRUE);
    Begin(2928217779u,53);Warm53(11408753,2340721,TRUE);
    Begin(1571784640u,53);Warm53(11107443,2340730,FALSE);
    Begin(2928217779u,53);Warm53(0,104782,FALSE);
    Begin(2928217779u,53);Warm53(15654296,-1875282,FALSE);
}
