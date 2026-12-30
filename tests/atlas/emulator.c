/* Headless interaction test. Symbol addresses are supplied from the built ELF.
 * Ordinary tours use genuine keys and read-only observations. Explicitly
 * named controlled fixtures may arrange test-only inputs, never player saves. */
#include <mgba/flags.h>
#include <mgba/core/core.h>
#include <mgba/core/log.h>
#include <assert.h>
#include <stdint.h>
#include "../../include/constants/species.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
// Use shared game enums; memory offsets below still follow the linked ARM ABI.
#include "mocks/global.h"
#include "../../include/atlas_duel.h"
#include "../../include/atlas_calls.h"
#include "../../include/atlas_intent.h"
#include "../../include/atlas_state.h"
#include "../../include/atlas_discovery.h"
#include "../../include/atlas_world.h"
#include "../../include/atlas_place.h"
#include "../../include/atlas_tiles.h"
static color_t pixels[240*160];
static struct mCore *core;
static const char *symbolFile;
static unsigned elapsedFrames;
static uint32_t tileTags, tileRanges, paletteTags, tileBitmap;
static uint32_t symbol(const char *name);
static uint32_t rosterAddr, objectsAddr, spritesAddr;
static unsigned weatherMask;
static uint32_t creationStateAddr,planStageAddr;
static unsigned generationProfile[14],profilingGeneration;
static void featureColdContinue(unsigned type);
static void caveMapCheck(const char *path);
static void mapCaveArchiveCheck(void);
static void mapSnapshot(struct AtlasSaveState *state);
static void mapSnapshotFlash(struct AtlasSaveState *state);
static void mapCheckRestoreGrowth(const struct AtlasSaveState *before,const struct AtlasSaveState *after);
static unsigned mapExactCount(const struct AtlasSaveState *state,unsigned layer);
static void mapCheckHistoryLayer(const struct AtlasSaveState *a,const struct AtlasSaveState *b,unsigned layer);
static void mapObserveCaveStart(const struct AtlasSaveState *initial);
static void mapObserveCaveFrame(void);
static void mapObserveCaveFinish(void);
static bool8 caveDiscoveryObserved;
static bool8 startMenuReady(void);
static void waitForStartMenu(void);
static void openStartMenu(void);
struct ActorView { uint32_t generation[3]; uint16_t x[3], y[3]; unsigned mask; };

/* Pinned ARM layouts: AtlasActorAdmissionSlot=28, ObjectEvent=0x24,
 * Sprite=0x44. These checks inspect the running ROM, not host mock objects. */
static struct ActorView actors(void)
{
    struct ActorView view = {0};
    unsigned privateStarts[3]={1024,1024,1024};
    for (unsigned i=0;i<3;i++)
    {
        uint32_t slot=rosterAddr+i*28;
        unsigned state=core->busRead8(core,slot+25);
        assert(state<=2);
        if (state!=2) continue;
        unsigned objectId=core->busRead8(core,slot+20),spriteId=core->busRead8(core,slot+21);
        assert(core->busRead8(core,slot+26) && objectId<16 && spriteId<64);
        uint32_t object=objectsAddr+objectId*0x24,sprite=spritesAddr+spriteId*0x44;
        assert(core->busRead8(core,object)&1);
        assert(!(core->busRead8(core,object+2)&1)); // never the player
        assert(core->busRead8(core,object+8)==core->busRead8(core,slot+24));
        assert(core->busRead8(core,object+9)==core->busRead8(core,slot+22));
        assert(core->busRead8(core,object+10)==core->busRead8(core,slot+23));
        assert(core->busRead8(core,object+0x23)==spriteId);
        assert(core->busRead8(core,sprite+0x3e)&1);
        assert(core->busRead16(core,sprite+0x2e)==objectId);
        assert(core->busRead16(core,object+4)==(0x4000|core->busRead16(core,slot+12)));
        // A valid object and sprite can still refer to a failed sheet load.
        unsigned gfx=core->busRead16(core,object+4);
        unsigned start=core->busRead16(core,sprite+0x40);
        unsigned palette=core->busRead16(core,sprite+4)>>12;
        if(core->busRead8(core,sprite+0x3f)&0x40) { // usingSheet
            unsigned tag=(0xce00+gfx)&0xffff, index=0;
            while(index<64 && core->busRead16(core,tileTags+2*index)!=tag) index++;
            assert(index<64 && core->busRead16(core,tileRanges+4*index)==start);
            unsigned count=core->busRead16(core,tileRanges+4*index+2);
            assert(count && start+count<=1024);
        } else { // Private native pose cels: all sixteen tiles must be owned.
            static uint32_t bank=0;
            if(!bank)bank=symbol("sPoseBanks");
            unsigned species=core->busRead16(core,slot+12);
            assert(species==SPECIES_PIKACHU || species==SPECIES_ZIGZAGOON);
            uint32_t images=core->busRead32(core,sprite+12),base=bank+240*(species==SPECIES_ZIGZAGOON);
            assert(images>=base && images<base+240 && (images-base)%48==0);
            unsigned tile=core->busRead16(core,sprite+4)&1023;
            assert(start==0 && tile+16<=1024);
            for(unsigned j=tile;j<tile+16;j++)assert(core->busRead8(core,tileBitmap+j/8)&(1u<<(j&7)));
            for(unsigned j=0;j<i;j++)if(privateStarts[j]!=1024)
                assert(privateStarts[j]+16<=tile || tile+16<=privateStarts[j]);
            for(unsigned j=0;j<64;j++)if(core->busRead16(core,tileTags+2*j)!=0xffff) {
                unsigned st=core->busRead16(core,tileRanges+4*j),n=core->busRead16(core,tileRanges+4*j+2);
                assert(st+n<=tile || tile+16<=st);
            }
            privateStarts[i]=tile;
        }
        assert(core->busRead16(core,paletteTags+2*palette)==gfx);
        view.generation[i]=core->busRead32(core,slot+16);
        view.x[i]=core->busRead16(core,object+0x10);
        view.y[i]=core->busRead16(core,object+0x12);
        view.mask|=1u<<i;
    }
    return view;
}
static void quiet(struct mLogger *l,int cat,enum mLogLevel level,const char *fmt,va_list args) {(void)l;(void)cat;(void)level;(void)fmt;(void)args;}
static struct mLogger logger={quiet,0};
static uint32_t symbol(const char *name)
{
    // The linked symbol list is immutable for one observer process. Cache
    // successful lookups so frame-by-frame checks do not repeatedly scan
    // an eight-megabyte nm listing.
    static struct {uint32_t addr;char name[200];} cache[512];
    static unsigned count;
    for(unsigned i=0;i<count;i++)if(!strcmp(cache[i].name,name))return cache[i].addr;
    FILE *f=fopen(symbolFile,"r");unsigned addr;char type,word[200];assert(f);
    while (fscanf(f,"%x %c %199s",&addr,&type,word)==3)
        if (!strcmp(word,name))
        {
            fclose(f);
            if(count<512){cache[count].addr=addr;strcpy(cache[count++].name,word);}
            return addr;
        }
    fprintf(stderr,"missing symbol %s\n",name);abort();
}
static bool8 spatialObserveFrames;
static void spatialObserveFrame(void);
static void frames(unsigned keys,unsigned count)
{
    core->setKeys(core,keys);
    while(count--)
    {
        core->runFrame(core);elapsedFrames++;
        if(spatialObserveFrames)spatialObserveFrame();
        if(caveDiscoveryObserved)mapObserveCaveFrame();
        if(profilingGeneration)
        {
            unsigned state=core->busRead8(core,creationStateAddr);
            unsigned slot=state==1?core->busRead8(core,planStageAddr):state==2?12:13;
            if(state && slot<14)generationProfile[slot]++;
        }
    }
}
static void printGenerationProfile(const char *label)
{
    printf("GENERATION PROFILE %s macro stages:",label);
    for(unsigned i=0;i<12;i++)printf(" %u",generationProfile[i]);
    printf("; finish=%u field=%u real GBA frames\n",generationProfile[12],generationProfile[13]);
}
static void shot(const char *path);
static unsigned settle(void)
{
    unsigned start=elapsedFrames;
    uint32_t main=symbol("gMain"),cb1=symbol("CB1_Overworld"),cb2=symbol("CB2_Overworld");
    uint32_t fade=symbol("gPaletteFade"),lock=symbol("sLockFieldControls");
    /* Expansion ARM PaletteFadeControl.active is bit 31 at offset 12. */
    while ((core->busRead32(core,main)!=(cb1|1) || core->busRead32(core,main+4)!=(cb2|1)
         || (core->busRead32(core,fade+12)&0x80000000u) || core->busRead8(core,lock))
         && elapsedFrames-start<600) frames(0,1);
    if (elapsedFrames-start>=600)
    {
        printf("SETTLE failure cb1=%08x cb2=%08x lock=%u fade=%08x\n",core->busRead32(core,main),core->busRead32(core,main+4),core->busRead8(core,lock),core->busRead32(core,fade+12));
        shot("build/atlas-emulator/settle-failure.ppm");
    }
    assert(elapsedFrames-start<600);
    return elapsedFrames-start;
}
static void press(unsigned keys) {frames(keys,2);frames(0,30);}
static void saveGame(unsigned slot)
{
    uint32_t callback=symbol("sSaveDialogCallback"),counter=symbol("gSaveCounter");
    uint32_t cursor=symbol("sStartMenuCursorPos"),before=core->busRead32(core,counter);
    unsigned overwrite=0,defaultNo=0,waited;
    // The last uphill movement may have claimed the destination without
    // completing the native transition; wait for the real menu handler.
    openStartMenu();
    for(unsigned i=0;core->busRead8(core,cursor)!=slot && i<8;i++)press(128);
    assert(core->busRead8(core,cursor)==slot);
    // A rendered menu can span native input scheduling frames; retry
    // only while the actual selected Save entry still owns Start input.
    // Once the dialog begins, never send an extra generic confirm.
    uint32_t menu=symbol("gMenuCallback"),input=symbol("HandleStartMenuInput")|1;
    for(unsigned attempts=0;attempts<8 && startMenuReady()
        && core->busRead32(core,menu)==input;attempts++)
    {
        assert(core->busRead8(core,cursor)==slot);
        press(1);
    }
    assert(core->busRead32(core,menu)!=input);
    for(waited=0;waited<1800;waited++)
    {
        uint32_t step=core->busRead32(core,callback);
        if(core->busRead32(core,counter)!=before &&
           (step==(symbol("SaveSuccessCallback")|1) || step==(symbol("SaveReturnSuccessCallback")|1)))break;
        if(step==(symbol("SaveConfirmInputCallback")|1))press(1);
        else if(step==(symbol("SaveOverwriteInputCallback")|1))
        {
            overwrite=1;
            if(core->busRead8(core,symbol("gDifferentSaveFile"))){defaultNo=1;press(64);}
            press(1);
        }
        else frames(0,1);
    }
    assert(waited<1800);frames(0,180);settle();
    printf("PASS native save completion counter %u -> %u, overwrite=%u default_no=%u\n",before,core->busRead32(core,counter),overwrite,defaultNo);
}
static void shot(const char *path)
{
    FILE *f=fopen(path,"wb");assert(f);fprintf(f,"P6\n240 160\n255\n");
    for(unsigned i=0;i<240*160;i++) {unsigned char rgb[3]={pixels[i]&255,(pixels[i]>>8)&255,(pixels[i]>>16)&255};fwrite(rgb,1,3,f);} fclose(f);
}
#include "emulator_hover.inc"
#include "emulator_fins.inc"
static void bytes(uint32_t addr,void *out,unsigned size) {for(unsigned i=0;i<size;i++)((uint8_t*)out)[i]=core->busRead8(core,addr+i);}
static void nativeAnimations(void)
{
    unsigned char water[960],flowers[128],after[960];unsigned wet=0,bloom=0;
    uint32_t definitions=symbol("gAtlasNatureMetatiles");
    for (unsigned q=0;q<4;q++)
    {
        unsigned tile=core->busRead16(core,definitions+(746-512)*16+q*2)&1023;
        assert(tile>=432 && tile<462); // full ocean role references native animated tiles
        assert((core->busRead16(core,definitions+(1022-512)*16+8+q*2)&1023)==508+q);
    }
    bytes(0x06000000+432*32,water,sizeof(water));
    bytes(0x06000000+508*32,flowers,sizeof(flowers));
    for (unsigned i=0;i<4;i++)
    {
        frames(0,17);bytes(0x06000000+432*32,after,sizeof(water));wet|=!!memcmp(water,after,sizeof(water));
        bytes(0x06000000+508*32,after,sizeof(flowers));bloom|=!!memcmp(flowers,after,sizeof(flowers));
    }
    assert(wet && bloom);
    printf("PASS native ocean/flower roles reference animated primary graphics; both VRAM animations advance\n");
}
static unsigned fieldWeather(void)
{
    // ARM Weather: 512-byte sprite union, currWeather at 528; rain and snow
    // counts at 538/548. Validate real effect ownership alongside the actors.
    uint32_t weather=symbol("gWeather");
    unsigned current=core->busRead8(core,weather+528),next=core->busRead8(core,weather+529);
    assert(current==2 || current==3 || current==4 || current==6);
    assert(next==2 || next==3 || next==4 || next==6);
    weatherMask|=1u<<current;
    if (current==3 || current==4 || current==6)
    {
        unsigned count=core->busRead8(core,weather+(current==3?538:current==4?548:571));
        assert(count<=(current==3?24:current==4?16:1));
        if (current==6) count*=20;
        for (unsigned i=0;i<count;i++)
        {
            uint32_t sprite=core->busRead32(core,weather+(current==4?96:0)+i*4);
            assert(sprite>=spritesAddr && sprite<spritesAddr+64*0x44 && !((sprite-spritesAddr)%0x44));
            assert(core->busRead8(core,sprite+0x3e)&1);
            // Weather effects never borrow a live wildlife sprite.
            for (unsigned j=0;j<3;j++)
                if (core->busRead8(core,rosterAddr+j*28+25)==2)
                    assert(sprite!=spritesAddr+core->busRead8(core,rosterAddr+j*28+21)*0x44);
        }
    }
    printf("PASS native regional field weather %u -> %u and particle ownership\n",current,next);
    return current;
}
static void placeNames(void)
{
    uint32_t popup=symbol("sAtlasLocationPopup");
    char previous[21]={0};
    unsigned names=0;
    for (unsigned tick=0;tick<800 && names<3;tick++)
    {
        char name[21];unsigned n;
        frames(0,1);
        for (n=0;n<20;n++)
        {
            unsigned c=core->busRead8(core,popup+n);
            if (c==255) break;
            name[n]=c>=0xbb && c<=0xd4 ? 'A'+c-0xbb : c>=0xd5 && c<=0xee ? 'a'+c-0xd5 : ' ';
        }
        name[n]=0;
        if (!name[0] || !strcmp(name,previous)) continue;
        assert(!strstr(name,"Route"));
        if (names==0) assert(strstr(name,"Continent") || strstr(name,"Island"));
        if (names==1) assert(strstr(name,"Basin"));
        strcpy(previous,name);printf("PLACE %u: %s\n",names,name);
        frames(0,50);
        char path[80];snprintf(path,sizeof(path),"build/atlas-emulator/place-%u.ppm",names++);shot(path);
    }
    assert(names==3);
    printf("PASS native physical location breadcrumbs: landmass, catchment and local terrain\n");
}
static unsigned nextMapKey(uint32_t save,unsigned shore)
{
    uint32_t layout=symbol("gBackupMapLayout"),map=core->busRead32(core,layout+8);
    int width=core->busRead32(core,layout),height=core->busRead32(core,layout+4);
    int queue[1190],parent[1190],head=0,tail=0;
    unsigned keys[1190];
    assert(width==35 && height==34);
    int x=(int16_t)core->busRead16(core,save)+7,y=(int16_t)core->busRead16(core,save+2)+7;
    assert(x>=0 && x<width && y>=0 && y<height);
    int start=y*width+x;
    for (int i=0;i<1190;i++) parent[i]=-1;
    queue[tail++]=start;parent[start]=start;
    static const int dx[]={1,-1,0,0},dy[]={0,0,1,-1};
    static const unsigned direction[]={16,32,128,64};
    while (head<tail)
    {
        int at=queue[head++],cx=at%width,cy=at/width;
        unsigned goal=!shore && at!=start && (cx<7 || cx>=27 || cy<7 || cy>=27);
        if (shore)
            for (unsigned d=0;d<4;d++) for (int distance=1;distance<=3;distance++)
            {
                int nx=cx+dx[d]*distance,ny=cy+dy[d]*distance;
                if (nx<0 || ny<0 || nx>=width || ny>=height) continue;
                unsigned id=core->busRead16(core,map+(ny*width+nx)*2)&1023;
                if (id>=512 && id<888 && ((id-512>=188)==(shore==2))) goal=1;
            }
        if (goal)
        {
            if (at==start) return 1024; // already on a reachable bank
            while (parent[at]!=start) at=parent[at];
            return keys[at];
        }
        for (unsigned d=0;d<4;d++)
        {
            int nx=cx+dx[d],ny=cy+dy[d],next=ny*width+nx;
            if (nx<0 || ny<0 || nx>=width || ny>=height || parent[next]>=0) continue;
            unsigned tile=core->busRead16(core,map+next*2);
            if ((tile>>10)&3) continue;
            unsigned elevation=tile>>12,from=core->busRead16(core,map+at*2)>>12;
            if (elevation && from && elevation!=from) continue;
            parent[next]=at;keys[next]=direction[d];queue[tail++]=next;
        }
    }
    return 0;
}
static void cachedCrossing(uint32_t savePtr)
{
    uint32_t hits=symbol("gAtlasCacheHits"),miss=symbol("gAtlasCacheMisses"),wait=symbol("gAtlasStreamWaits");
    unsigned initial=core->busRead32(core,hits),misses=core->busRead32(core,miss),waits=core->busRead32(core,wait);
    for (unsigned step=0;step<80 && core->busRead32(core,hits)==initial;step++)
    {
        unsigned key=nextMapKey(core->busRead32(core,savePtr),0);
        if (!key) break;
        frames(key,8);frames(0,20);actors();
    }
    // A cache hit can precede the end of a slow uphill step. Let the
    // player finish before the next real Start press.
    frames(0,60);
    settle();
    if (core->busRead32(core,hits)>initial)
    {
        assert(core->busRead32(core,miss)==misses && core->busRead32(core,wait)==waits);
        printf("PASS native chunk crossing after globe inspection uses cached terrain, no new synchronous miss or readiness wait\n");
    }
    else printf("NOTE no reachable chunk exit in this spawn viewport; crossing coverage not exercised\n");
}
static void weatherMapRoundTrip(void)
{
    unsigned char before[1456],after[1456];
    uint32_t cursor=symbol("sStartMenuCursorPos"),save=symbol("gSaveBlock3Ptr");
    struct ActorView previous=actors();
    press(8);
    bytes(core->busRead32(core,save),before,sizeof(before));
    for (unsigned i=0;core->busRead8(core,cursor)!=0 && i<8;i++) press(64);
    assert(core->busRead8(core,cursor)==0);press(1);frames(0,120);
    assert(core->busRead8(core,symbol("gAtlasMapActive")));
    bytes(core->busRead32(core,save),after,sizeof(after));
    assert(!memcmp(before,after,sizeof(before)));
    press(2);frames(0,180);press(2);frames(0,120);
    struct ActorView current=actors();fieldWeather();
    for (unsigned i=0;i<3;i++)
        if (previous.mask&(1u<<i)) assert((current.mask&(1u<<i)) && current.generation[i]==previous.generation[i]);
    shot("build/atlas-emulator/field-weather-after-map.ppm");
    printf("PASS native weather/map round trip preserves journal, effect ownership and wildlife generations\n");
}
static void biomeTour(uint32_t savePointer)
{
    uint32_t main=symbol("gMain"),geo=symbol("GeoMenu_Run"),choice=symbol("sGeoChoice");
    uint32_t cursor=symbol("sStartMenuCursorPos"),status=symbol("gAtlasGeoStatus"),result=symbol("gAtlasGeoResult");
    unsigned mapChecked=0;
    for (unsigned visit=0;visit<12;visit++)
    {
        // Additional genuine destinations exercise weather without patching
        // the clock, save, climate or effect state. Coverage may vary by seed.
        unsigned type=visit<4?12+visit:visit<8?14:12;
        if (visit>=4 && (weatherMask&(1u<<(type==14?4:3)))) continue;
        press(8);
        // A previous native teleport may leave movement/input transition
        // active when a single START pulse arrives. Verify the real menu
        // task and handler instead of treating an old cursor as evidence.
        if(!startMenuReady()||core->busRead32(core,symbol("gMenuCallback"))!=(symbol("HandleStartMenuInput")|1)){
            printf("NOTE biome START pulse not accepted type=%u cb2=%08x lock=%u transition=%u callback=%08x; bounded native readiness retry\n",
                   type,core->busRead32(core,main+4),core->busRead8(core,symbol("sLockFieldControls")),
                   core->busRead8(core,symbol("gPlayerAvatar")+3),core->busRead32(core,symbol("gMenuCallback")));
            openStartMenu();
        }
        for (unsigned i=0;core->busRead8(core,cursor)!=3 && i<8;i++) press(128);
        assert(core->busRead8(core,cursor)==3);press(1);
        unsigned geoWait=0;
        while(geoWait<120&&core->busRead32(core,main+4)!=(geo|1)){frames(0,1);geoWait++;}
        if(geoWait)printf("NOTE biome GEO type=%u callback became ready after %u additional neutral frames\n",type,geoWait);
        assert(core->busRead32(core,main+4)==(geo|1));
        for (unsigned i=0;core->busRead8(core,choice)!=type && i<64;i++)
            press(core->busRead8(core,choice)<type ? 128 : 64);
        assert(core->busRead8(core,choice)==type);
        if (type==12) shot("build/atlas-emulator/geo-biome-menu.ppm");
        press(1);
        unsigned waited=0;
        while (core->busRead32(core,main+4)==(geo|1) && core->busRead8(core,status)<2 && waited++<6000) frames(0,1);
        if(waited>=6000)fprintf(stderr,"GEO timeout type=%u phase=%u visited=%u trial=%u node=%u\n",type,core->busRead8(core,symbol("sPhase")),core->busRead16(core,symbol("sVisited")),core->busRead16(core,symbol("sTrial")),core->busRead16(core,symbol("sNode")));
        assert(waited<6000);
        if (core->busRead8(core,status)==2)
        {
            printf("NOTE biome TP type %u has no safe destination in this seed\n",type);
            frames(0,30); // status is published before the failure pane finishes drawing
            press(2);settle();continue;
        }
        assert(core->busRead8(core,status)==1 && core->busRead8(core,result+12)==type);
        settle();frames(0,120);actors();unsigned weather=fieldWeather();
        if (weather!=2)
        {
            char path[80];snprintf(path,sizeof(path),"build/atlas-emulator/field-weather-%u.ppm",weather);shot(path);
        }
        if (type==13 || type==14)
        {
            char label[21];unsigned n;
            uint32_t text=symbol("sAtlasLocationPopup");
            for (n=0;n<20;n++)
            {
                unsigned c=core->busRead8(core,text+n);if (c==255) break;
                label[n]=c>=0xbb && c<=0xd4?'A'+c-0xbb:c>=0xd5 && c<=0xee?'a'+c-0xd5:' ';
            }
            label[n]=0;
            assert(strcmp(label,"Forest")); // never drain the previous biome's pending label
            if (type==14) assert(strcmp(label,"Desert"));
        }
        uint32_t save=core->busRead32(core,savePointer),layout=symbol("gBackupMapLayout");
        uint32_t map=core->busRead32(core,layout+8);
        int x=(int16_t)core->busRead16(core,save)+7,y=(int16_t)core->busRead16(core,save+2)+7;
        for (int dy=-1;dy<=1;dy++) for (int dx=-1;dx<=1;dx++)
            assert(!(core->busRead16(core,map+((y+dy)*35+x+dx)*2)&0xC00));
        char path[80];snprintf(path,sizeof(path),"build/atlas-emulator/geo-biome-%u.ppm",type);shot(path);
        printf("PASS native biome teleport type %u, third menu page and safe 3x3 landing\n",type);
        if (weather!=2 && !mapChecked) {weatherMapRoundTrip();mapChecked=1;}
    }
    printf("Weather effects observed (native IDs): mask 0x%x; rain=3, snow=4, fog=6\n",weatherMask);
    if (!(weatherMask&(1u<<4))) printf("NOTE no natural snow front encountered during this seed's bounded cold-region tour\n");
}
/* Observe real VBlank transfers. Both reindexed strips must match the live
 * native flower frame (or its half-cycle partner), while water still changes. */
static void bloomAnimation(unsigned type)
{
    static const unsigned char remap[16]={0,0,1,2,3,0,0,0,0,4,0,5,6,7,8,9};
    unsigned seen[2]={0},waterChanged=0;unsigned char native[128],colored[128],expected[128],water[960],firstWater[960];
    unsigned char guards[64],afterGuards[64];
    uint32_t vram=0x06000000,bloom=vram+616*32,data=symbol("gAtlasBloomAnimFrames");
    bytes(bloom-32,guards,32);bytes(bloom+256,guards+32,32);bytes(vram+432*32,firstWater,sizeof(firstWater));
    for(unsigned tick=0;tick<80;tick++)
    {
        bytes(vram+508*32,native,sizeof(native));
        for(unsigned i=0;i<128;i++)expected[i]=remap[native[i]&15]|(remap[native[i]>>4]<<4);
        bytes(bloom,colored,128);assert(!memcmp(colored,expected,128));
        unsigned frame=3;
        for(unsigned i=0;i<3;i++){unsigned char candidate[128];bytes(data+i*128,candidate,128);if(!memcmp(candidate,colored,128))frame=i;}
        assert(frame<3);seen[0]|=1u<<frame;
        unsigned partner=frame==1?2:frame==2?1:0;
        bytes(data+partner*128,expected,128);bytes(bloom+128,colored,128);assert(!memcmp(expected,colored,128));seen[1]|=1u<<partner;
        bytes(vram+432*32,water,sizeof(water));waterChanged|=memcmp(water,firstWater,sizeof(water))!=0;
        bytes(bloom-32,afterGuards,32);bytes(bloom+256,afterGuards+32,32);assert(!memcmp(guards,afterGuards,64));
        if(tick<64 && tick%8==0){char path[96];snprintf(path,sizeof(path),"build/atlas-emulator/blooms-live-%u-%u.ppm",type,tick/8);shot(path);}
        frames(0,1);
    }
    assert(seen[0]==7 && seen[1]==7 && waterChanged);
    printf("PASS native bloom animation: 80 live frames, all three native poses, opposite mirrored phases, continuing water animation and untouched adjacent glyphs\n");
}

static int localPosition(uint32_t savePointer)
{
    uint32_t save=core->busRead32(core,savePointer);
    return core->busRead16(core,save)+20*core->busRead16(core,save+2);
}

static void swimFrame(unsigned keys)
{
    static unsigned serial;
    char path[96];
    frames(keys,1);
    snprintf(path,sizeof(path),"build/atlas-emulator/swim-%04u.ppm",serial++);
    shot(path);
}

static void swimSteps(uint32_t save, unsigned key, int count)
{
    for (int i=0;i<count;i++)
    {
        int pos=localPosition(save);
        for (int f=0;f<480 && localPosition(save)==pos;f++) swimFrame(key);
        if (localPosition(save)==pos) fprintf(stderr,"Blocked at local %d key %u step %d\n",pos,key,i);
        assert(localPosition(save)!=pos);
    }
    // Release all keys as soon as the final destination is claimed.
    // The selected stride must still complete at its original pace.
    unsigned sprite=spritesAddr+0x44*core->busRead8(core,symbol("gPlayerAvatar")+4);
    unsigned peak=0;
    for (int f=0;f<32;f++)
    {
        swimFrame(0);
        unsigned timer=core->busRead16(core,sprite+0x38);
        if(timer>peak)peak=timer;
    }
    if (core->busRead8(core,symbol("sSwimming")))
    {
        printf("Swim stride key %u completed in %u movement updates\n",key,peak);
        assert(peak==((key&2)?12:20));
    }
}

static void swimTour(uint32_t save)
{
    uint32_t swimming=symbol("sSwimming"), art=symbol("sSwimFrame");
    int start=localPosition(save);
    frames(0,200);
    assert(!core->busRead8(core,swimming));
    swimSteps(save,32,9);
    assert(core->busRead8(core,swimming));
    swimSteps(save,128,1);
    assert(core->busRead8(core,swimming));
    shot("build/atlas-emulator/swimming.ppm");
    unsigned char a[256],b[256];
    bytes(art,a,sizeof(a));
    for(int f=0;f<16;f++) swimFrame(0);
    bytes(art,b,sizeof(b));
    assert(memcmp(a,b,sizeof(a)));
    for(int f=0;f<48;f++) swimFrame(0);
    swimSteps(save,64|2,1);
    assert(core->busRead8(core,swimming));
    swimSteps(save,16|2,9);
    assert(!core->busRead8(core,swimming) && localPosition(save)==start);
    shot("build/atlas-emulator/swim-return.ppm");
    frames(0,60);
    swimSteps(save,32|2,9);
    assert(core->busRead8(core,swimming));
    featureColdContinue(50);
    assert(core->busRead8(core,swimming));
    swimSteps(save,16,9);
    assert(!core->busRead8(core,swimming) && localPosition(save)==start);
    printf("PASS native swim entry, four directions, idle animation, wet Continue and dry return\n");
}

static void openingTour(uint32_t savePointer)
{
    uint32_t hits=symbol("gAtlasCacheHits"),miss=symbol("gAtlasCacheMisses"),wait=symbol("gAtlasStreamWaits");
    unsigned initial=core->busRead32(core,hits),misses=core->busRead32(core,miss),waits=core->busRead32(core,wait);
    uint32_t x=symbol("sCenterX"),y=symbol("sCenterY");
    unsigned originX=core->busRead32(core,x),originY=core->busRead32(core,y);
    int start=localPosition(savePointer);
    for(int leg=0;leg<2;leg++)
    {
        int dx=leg ? -1 : 1;
        for(int step=1;step<=40;step++)
        {
            int pos=localPosition(savePointer);
            for(int f=0;f<100 && localPosition(savePointer)==pos;f++)
                frames(leg ? 32 : 16,1);
            int expected=start/20*20+(pos%20+20+dx)%20;
            if(localPosition(savePointer)!=expected)
                fprintf(stderr,"Opening tour blocked heading %s at step %d from local %d,%d\n",
                        leg?"west":"east",step,pos%20,pos/20);
            assert(localPosition(savePointer)==expected);
        }
        frames(0,60);
        assert(localPosition(savePointer)==start);
        assert(core->busRead32(core,x)==(originX+(leg?0:40))%40075000);
        assert(core->busRead32(core,y)==originY);
        assert(core->busRead32(core,hits)==initial+2u*(leg+1));
        assert(core->busRead32(core,miss)==misses && core->busRead32(core,wait)==waits);
        actors();
    }
    printf("PASS native opening walk: 40 east, 40 west, four cached crossings, no new misses or waits, exact return\n");
}

static void caveStep(uint32_t savePointer, int delta)
{
    int start=localPosition(savePointer);
    unsigned key=delta==1 ? 16 : delta==-1 ? 32 : delta==20 ? 128 : 64;
    for (unsigned i=0;i<80 && localPosition(savePointer)==start;i++) frames(key,1);
    frames(0,30);
    assert(localPosition(savePointer)==(start+delta+400)%400);
}

static unsigned caveTile(unsigned position)
{
    uint32_t map=core->busRead32(core,symbol("gBackupMapLayout")+8);
    return core->busRead16(core,map+((position/20+7)*35+position%20+7)*2);
}

static unsigned caveAnchor(uint32_t savePointer)
{
    uint32_t save=core->busRead32(core,savePointer);
    return core->busRead16(core,save+0x139c+2*0xf7);
}

// A new deliberate northward press triggers each warp. A sustained north
// input THROUGH the full fade/load must not trigger the opposite portal.
static void caveNorth(uint32_t savePointer,bool entering)
{
    assert((caveAnchor(savePointer)!=0)!=entering);
    int pos=localPosition(savePointer);
    press(1);frames(0,30); // A is no longer a portal action.
    assert((caveAnchor(savePointer)!=0)!=entering);
    assert(localPosition(savePointer)==pos);
    frames(64,220); // Actual D-pad only, held across transition.
    assert((caveAnchor(savePointer)!=0)==entering);
    int arrived=localPosition(savePointer);
    assert(core->busRead8(core,symbol("sCaveStepNeedsRelease")));
    frames(64,120); // Still held, no arriving/re-entering bounce.
    assert((caveAnchor(savePointer)!=0)==entering && localPosition(savePointer)==arrived);
    assert(core->busRead8(core,symbol("sCaveStepNeedsRelease")));
    if(entering){
        // The first cave tile has a solid west wall. Another direction
        // re-arms the portal but cannot cross that real wall.
        assert(caveTile((unsigned)arrived-1)&0xc00);
        frames(32,8);
        assert(!core->busRead8(core,symbol("sCaveStepNeedsRelease")));
        assert(caveAnchor(savePointer)&&localPosition(savePointer)==arrived);
    }
    frames(0,2);settle();frames(0,60);
    assert(!core->busRead8(core,symbol("sCaveStepNeedsRelease")));
    assert((caveAnchor(savePointer)!=0)==entering);
    printf("PASS cave %s by sustained north input, no A and no held-key bounce\n",entering?"entry":"exit");
}

static void caveLadderTour(uint32_t savePointer);
static void caveTour(uint32_t savePointer)
{
    if (getenv("ATLAS_CAVE_LADDER")) { caveLadderTour(savePointer); return; }
    frames(0,240);
    shot("build/atlas-emulator/mouth.ppm");
    caveStep(savePointer,-20);
    int surface=localPosition(savePointer);
    unsigned terrain[400];
    for (int i=0;i<400;i++) terrain[i]=caveTile(i);
    caveNorth(savePointer,true);
    shot("build/atlas-emulator/entry.ppm");
    assert(localPosition(savePointer)==50 && (caveTile(30)&1023)==176);
    assert(!actors().mask);
    printf("PASS entered through the cliff mouth, ladder in view, no surface actors\n");
    caveMapCheck("build/atlas-emulator/map-cave-entry.ppm");
    struct AtlasSaveState caveEntry,caveFar;mapSnapshot(&caveEntry);
    mapObserveCaveStart(&caveEntry);

    // Discover a path using only the loaded map, independent of the generator.
    int queue[400]={50}, parent[400], path[400], count=1, length=0;
    const int delta[]={-20,20,-1,1};
    for (int i=0;i<400;i++) parent[i]=-1;
    parent[50]=50;
    for (int i=0;i<count;i++)
    {
        int at=queue[i];
        assert(at%20 && at%20<19 && at>=20 && at<380);
        for (int j=0;j<4;j++)
        {
            int to=at+delta[j];
            if (parent[to]==-1 && !(caveTile(to)&0xC00))
            {
                parent[to]=at;
                queue[count++]=to;
            }
        }
    }
    for (int i=0;i<400;i++) assert((parent[i]!=-1)==!(caveTile(i)&0xC00));
    for (int at=queue[count-1];at!=50;at=parent[at]) path[length++]=at-parent[at];
    assert(length>=12);
    for (int i=length-1;i>=0;i--)
    {
        caveStep(savePointer,path[i]);
        if (i==length/2) shot("build/atlas-emulator/chamber.ppm");
    }
    printf("PASS visited farthest cave tile after %d steps, all %d open tiles reachable\n",length,count);
    caveMapCheck("build/atlas-emulator/map-cave-far.ppm");
    mapSnapshot(&caveFar);
    mapObserveCaveFinish();
    // Per-frame observer proves this exact cave grew. An older cave record
    // may also legally compact, so a global cave bit total is not monotonic.
    mapCheckHistoryLayer(&caveFar,&caveEntry,ATLAS_DISCOVERY_SURFACE);
    mapCheckHistoryLayer(&caveFar,&caveEntry,ATLAS_DISCOVERY_UNDERWATER);
    featureColdContinue(48);
    caveMapCheck("build/atlas-emulator/map-cave-continue.ppm");
    for (int i=0;i<length;i++) caveStep(savePointer,-path[i]);
    caveNorth(savePointer,false);
    assert(localPosition(savePointer)==surface);
    for (int i=0;i<400;i++) assert(terrain[i]==caveTile(i));
    shot("build/atlas-emulator/returned.ppm");
    printf("PASS climbed back to original position and matching surface terrain\n");
    mapCaveArchiveCheck();
}

// Predict the signed step independently from the ROM's ready tiles and semantics.
static int climbGrade(unsigned from, unsigned to, unsigned a, unsigned b, int dy)
{
    static const unsigned first[]={888,892,431,896}; // grass, sand, rock, snow
    unsigned floor=first[(a>>2)&3];
    if(((from|to)&0xC00) || ((a|b)&3) || ((a^b)&12)
        || (from&1023)-floor>=4 || (to&1023)-floor>=4)
        return 0;
    unsigned src=(a>>4)&7,dst=(b>>4)&7;
    if(src==dst)
        return ((b>>10)>(a>>10))-((b>>10)<(a>>10));
    if((a|b)&0x80) return dst>src ? 1 : -1;
    // A low hill opens only to the south. Other terrace edges are cliffs.
    if(dy==-1 && src==0 && dst==1 && (b>>8)<=164) return 1;
    if(dy==1 && src==1 && dst==0 && (a>>8)<=164) return -1;
    return 0;
}

// Find a reachable grade in the prepared ring and walk it in both directions.
static void climbTour(uint32_t savePointer)
{
    enum { SIDE=45, COUNT=SIDE*SIDE, CENTER=COUNT/2 };
    static const int delta[]={-1,1,-SIDE,SIDE}, keys[]={32,16,64,128};
    int parent[COUNT], queue[COUNT], path[COUNT], head=0,tail=1,length=0,ascending=0;
    unsigned terrain[COUNT], height[COUNT], start=localPosition(savePointer);
    uint32_t entries=symbol("sEntries");
    uint32_t sem=symbol("sSemantics"), avatar=symbol("gPlayerAvatar");
    unsigned rx=core->busRead8(core,symbol("sPX")), ry=core->busRead8(core,symbol("sPY"));
    for(int i=0;i<COUNT;i++)
    {
        int dx=i%SIDE-SIDE/2,dy=i/SIDE-SIDE/2;
        unsigned at=((ry+24+dy)%49)*49+(rx+24+dx)%49;
        unsigned ready=core->busRead16(core,entries+2*at);
        terrain[i]=(ready&0x8000)?ready:0xC00;
        height[i]=core->busRead16(core,sem+2*at);
        parent[i]=-1;
    }
    queue[0]=CENTER;
    parent[CENTER]=CENTER;
    while(head<tail && !length)
    {
        int at=queue[head++];
        for(int d=0;d<4;d++)
        {
            int next=at+delta[d];
            if(next<0 || next>=COUNT || abs(next%SIDE-at%SIDE)>1 || (terrain[next]&0xC00))continue;
            int grade=climbGrade(terrain[at],terrain[next],height[at],height[next],delta[d]/SIDE);
            if(grade)
            {
                ascending=grade>0;
                path[length++]=d;
                for(int i=at;i!=CENTER;i=parent[i])
                    for(int k=0;k<4;k++)
                        if(i-parent[i]==delta[k])path[length++]=k;
                printf("Climb route: %d steps, tiles %u -> %u, tiers %u -> %u, heights %u -> %u\n",
                       length,terrain[at]&1023,terrain[next]&1023,(height[at]>>4)&7,
                       (height[next]>>4)&7,height[at]>>8,height[next]>>8);
                break;
            }
            if(parent[next]<0){parent[next]=at;queue[tail++]=next;}
        }
    }
    assert(length);
    for(int i=0;i<2*length;i++)
    {
        int d=i<length ? path[length-1-i] : (path[i-length]^1);
        int pos=localPosition(savePointer);
        int x=(pos%20+20+(d==1)-(d==0))%20,y=(pos/20+20+(d==3)-(d==2))%20;
        unsigned sprite=spritesAddr+0x44*core->busRead8(core,avatar+4);
        int min=0,max=0,landed=0;
        for(int f=0;f<90;f++)
        {
            frames(localPosition(savePointer)==pos ? keys[d] : 0,1);
            int offset=(int16_t)core->busRead16(core,sprite+0x26);
            // Sprite data[4] is the ascent timer and data[5] counts pixels.
            if(localPosition(savePointer)!=pos && core->busRead16(core,sprite+0x38)==16
                && core->busRead16(core,sprite+0x36)==27)
                landed=1;
            if(offset<min)min=offset;
            if(offset>max)max=offset;
            if(f>=50 && localPosition(savePointer)!=pos && !offset)break;
        }
        assert(localPosition(savePointer)==20*y+x);
        assert(!core->busRead16(core,sprite+0x26));
        if(i==length-1 || i==length)
        {
            int uphill=(i==length-1)==ascending;
            printf("Native %s displacement: %d..%d pixels\n",uphill?"uphill":"downhill",min,max);
            assert(landed==uphill);
            assert(uphill ? (min==-4 && max==1) : (min==-1 && max==3));
        }
    }
    assert(localPosition(savePointer)==start);
    printf("PASS native uphill lift, downhill landing, neutral sprite and exact return\n");
}

static void mapWait(void);
static void shoreTour(uint32_t savePointer,unsigned focus)
{
    uint32_t main=symbol("gMain"),geo=symbol("GeoMenu_Run"),choice=symbol("sGeoChoice");
    uint32_t cursor=symbol("sStartMenuCursorPos"),status=symbol("gAtlasGeoStatus");
    unsigned completed=0;
    static const unsigned targets[]={2,3,4,16,17,1,7,8,9,18,18,19,5,20,11,21,22,23,24,25,26,27,28,29,30,31,32,33,34,35,36,37,38,39,40,41,42,43,44,45,46,47,48,49,50,51,52};
    for (unsigned visit=0;visit<sizeof(targets)/sizeof(targets[0]);visit++)
    {
        unsigned type=targets[visit];
        if (focus==29 && type!=1 && type!=4 && type!=7 && type!=8 && type!=9
            && type!=16 && type!=5 && type!=20) continue;
        if ((focus==26)!=(type==50) || (focus==27)!=(type==51) || (focus==28)!=(type==52)) continue;
        if (focus==25 && type!=49) continue;
        if (focus==24 && type!=43) continue;
        if (focus==23 && type!=48) continue;
        if (focus==22 && type!=47) continue;
        if (focus==21 && (type<45 || type>46)) continue;
        if (focus==20 && type!=21) continue;
        if((focus==1 && type!=24 && type!=25) || (focus==2 && type!=26) || (focus==3 && type!=27) || (focus==4 && type!=28) || (focus==5 && type!=29) || (focus==6 && type!=30) || (focus==7 && type!=31) || (focus==8 && type!=5 && type!=26 && type!=30) || (focus==9 && type!=32) || (focus==10 && type!=33 && type!=34) || (focus==11 && type!=2) || (focus==12 && type!=35) || (focus==13 && type!=3 && type!=11 && type!=20) || (focus==14 && type!=17) || (focus==15 && (type<36 || type>38)) || (focus==16 && type!=39) || (focus==17 && type!=40) || (focus==18 && (type<41 || type>42)) || (focus==19 && (type<43 || type>44)))continue;
        unsigned isShore=(type>=2 && type<=4) || type==20 || type==11 || type==22 || type==27 || type==35;
        // The real menu task can return to ordinary field or retain the
        // ready menu if a sampled A pulse straddles publication. Retry only
        // those observed states; keep the native GEO callback assertion.
        for(unsigned attempt=0;attempt<3;attempt++)
        {
            openStartMenu();
            assert(core->busRead8(core,symbol("sNumStartMenuActions"))>3);
            assert(core->busRead8(core,symbol("sCurrentStartMenuActions")+3)==15); // MENU_ACTION_GEO
            for (unsigned i=0;core->busRead8(core,cursor)!=3 && i<8;i++)
            {
                unsigned before=core->busRead8(core,cursor);press(128);
                printf("GEO nav type=%u attempt=%u cursor %u -> %u callback=%08x ready=%u\n",
                    type,i,before,core->busRead8(core,cursor),
                    core->busRead32(core,symbol("gMenuCallback")),startMenuReady());
            }
            if(core->busRead8(core,cursor)!=3)
                shot("build/atlas-emulator/geo-cursor-failure.ppm");
            assert(core->busRead8(core,cursor)==3);press(1);
            for(unsigned i=0;i<120 && core->busRead32(core,main+4)!=(geo|1);i++)frames(0,1);
            if(core->busRead32(core,main+4)==(geo|1))break;
            printf("NOTE broad GEO activation retry type=%u attempt=%u callback=%08x ready=%u\n",
                   type,attempt,core->busRead32(core,main+4),startMenuReady());
            assert(startMenuReady() || (core->busRead32(core,main+4)==(symbol("CB2_Overworld")|1)
                && !core->busRead8(core,symbol("sLockFieldControls"))));
        }
        if(core->busRead32(core,main+4)!=(geo|1))shot("build/atlas-emulator/geo-entry-failure.ppm");
        assert(core->busRead32(core,main+4)==(geo|1));
        unsigned lastPage=core->busRead16(core,symbol("sAtlasGenerationVersion"))>=43?54:48;
        if(focus==18)
        {
            assert(!core->busRead8(core,choice));press(512);assert(core->busRead8(core,choice)==lastPage);
            press(256);assert(!core->busRead8(core,choice));
            printf("PASS native inspector wraps its final page\n");
        }
        if(focus==15)
        {
            assert(!core->busRead8(core,choice));press(512);assert(core->busRead8(core,choice)==lastPage);
            press(256);assert(!core->busRead8(core,choice));press(512);assert(core->busRead8(core,choice)==lastPage);
            if(lastPage==54){press(512);assert(core->busRead8(core,choice)==48);}
            press(512);assert(core->busRead8(core,choice)==42);
            press(512);assert(core->busRead8(core,choice)==36);
            printf("PASS native inspector L/R page wrap reaches flowering clearing directly\n");
            shot("build/atlas-emulator/blooms-inspector.ppm");
        }
        if ((type>=48) && !core->busRead8(core,choice)) press(512);
        for (unsigned i=0;core->busRead8(core,choice)!=type && i<64;i++)
            press(core->busRead8(core,choice)<type ? 128 : 64);
        assert(core->busRead8(core,choice)==type);press(1);
        unsigned waited=0;
        for(unsigned retry=0;retry<3;retry++)
        {
            waited=0;
            while (core->busRead32(core,main+4)==(geo|1) && core->busRead8(core,status)<2 && waited++<6000) frames(0,1);
            if(core->busRead8(core,status)!=2 || (type!=27 && type!=28 && type!=29 && type!=30 && type!=31 && type!=32 && type!=33 && type!=34 && type!=35 && type<36) || retry==2)break;
            printf("NOTE inspector %u reached its bounded search limit; retrying the next cursor batch\n",type);
            frames(0,30);press(1);
        }
        if(waited>=6000)fprintf(stderr,"GEO timeout type=%u phase=%u visited=%u trial=%u node=%u\n",type,core->busRead8(core,symbol("sPhase")),core->busRead16(core,symbol("sVisited")),core->busRead16(core,symbol("sTrial")),core->busRead16(core,symbol("sNode")));
        assert(waited<6000);
        if (core->busRead8(core,status)==2) {printf("NOTE inspection type %u found no safe destination within this search\n",type);frames(0,30);press(2);settle();continue;}
        assert(core->busRead8(core,status)==1);settle();frames(0,60);
        if (type==52)
        {
            int distance=core->busRead16(core,symbol("gAtlasGeoResult")+14);
            assert(distance>=4 && distance<=10);
            uint32_t wet=symbol("sSwimming"), words=symbol("gAtlasFordWords");
            unsigned stones=0;
            int start=localPosition(savePointer);
            assert(!core->busRead8(core,wet));
            shot("build/atlas-emulator/ford-east.ppm");
            for(int leg=0;leg<2;leg++)
            {
                for(int step=1;step<=distance;step++)
                {
                    int pos=localPosition(savePointer);
                    for(int f=0;f<360 && localPosition(savePointer)==pos;f++)
                    {
                        frames(leg?16:32,1);
                        assert(!core->busRead8(core,wet));
                    }
                    assert(localPosition(savePointer)==pos/20*20+(pos%20+(leg?1:19))%20);
                    for(int f=0;f<24;f++)
                    {
                        frames(0,1);
                        assert(!core->busRead8(core,wet));
                    }
                    if (!leg && step==distance/2)
                    {
                        shot("build/atlas-emulator/ford-mid.ppm");
                        // Ignore flip bits. Blank quadrants are never evidence of a stone.
                        uint32_t bg=core->busRead32(core,symbol("gOverworldTilemapBuffer_Bg1"));
                        for(unsigned i=0;i<1024;i++)
                        {
                            unsigned word=core->busRead16(core,bg+2*i)&0xf3ff;
                            if (!(word&1023)) continue;
                            for(unsigned q=0;q<8;q++)
                                if (word==(core->busRead16(core,words+2*q)&0xf3ff))
                                {
                                    stones++;
                                    break;
                                }
                        }
                        assert(stones >= 4*(distance-3));
                        // Both sides of a stepping stone must lead to open water.
                        for(int side=0;side<2;side++)
                        {
                            int here=localPosition(savePointer);
                            for(int f=0;f<90 && localPosition(savePointer)==here;f++) frames(side?128:64,1);
                            assert(localPosition(savePointer)!=here);
                            frames(0,32);
                            assert(!!core->busRead8(core,wet)==!side);
                            if (!side) shot("build/atlas-emulator/ford-water.ppm");
                        }

                    }
                }
                shot(leg?"build/atlas-emulator/ford-return.ppm":"build/atlas-emulator/ford-west.ppm");
            }
            assert(localPosition(savePointer)==start);
            printf("PASS native ford: %d steps each way on foot, %u BG1 stone quadrants, exact return\n",distance,stones);
            return;
        }
        if (type==50 || type==51)
        {
            int vertical=type==51;
            // AtlasGeoResult.distance is the center-to-center route, including dry steps.
            int distance=core->busRead16(core,symbol("gAtlasGeoResult")+14);
            assert(distance>=40);
            uint32_t wet=symbol("sSwimming"), hits=symbol("gAtlasCacheHits");
            uint32_t miss=symbol("gAtlasCacheMisses"), waits=symbol("gAtlasStreamWaits");
            unsigned h=core->busRead32(core,hits), m=core->busRead32(core,miss), w=core->busRead32(core,waits);
            int start=localPosition(savePointer);
            assert(!core->busRead8(core,wet));
            for(int leg=0;leg<2;leg++)
            {
                unsigned key=vertical ? (leg?128:64) : (leg?16:32);
                int entered=0, steps=0, pos=localPosition(savePointer);
                for(int f=0;f<4500;f++)
                {
                    frames(key|2,1);
                    int next=localPosition(savePointer);
                    if (next!=pos)
                    {
                        steps++;
                        pos=next;
                        if (!leg && steps==distance/2)
                        {
                            assert(core->busRead8(core,wet));
                            shot(vertical?"build/atlas-emulator/mid-ns.ppm":"build/atlas-emulator/mid-ew.ppm");
                        }
                    }
                    if (core->busRead8(core,wet)) entered=1;
                    else if (entered) break;
                }
                frames(0,32);
                assert(entered && !core->busRead8(core,wet) && steps+1==distance);
                // One final dry step from the water's edge to the clearing.
                int edge=localPosition(savePointer);
                for(int f=0;f<180 && localPosition(savePointer)==edge;f++) frames(key,1);
                assert(localPosition(savePointer)!=edge);
                frames(0,32);
                if (vertical)
                    shot(leg?"build/atlas-emulator/south.ppm":"build/atlas-emulator/north.ppm");
                else
                    shot(leg?"build/atlas-emulator/east.ppm":"build/atlas-emulator/west.ppm");
            }
            assert(localPosition(savePointer)==start && core->busRead32(core,hits)>=h+4);
            assert(core->busRead32(core,miss)==m && core->busRead32(core,waits)==w);
            // Open the player map at the starting bank after the round trip.
            press(8);
            for(int k=0;core->busRead8(core,cursor)!=0 && k<8;k++) press(64);
            assert(!core->busRead8(core,cursor));
            press(1);frames(0,120);
            assert(core->busRead8(core,symbol("gAtlasMapActive")));
            shot(vertical?"build/atlas-emulator/route-ns.ppm":"build/atlas-emulator/route-ew.ppm");
            printf("PASS river crossing %s: %d tiles each way, %u cached crossings, no misses or waits\n",vertical?"NS":"EW",distance,core->busRead32(core,hits)-h);
            return;
        }
        unsigned reached=!isShore;
        for (unsigned step=0;step<40 && isShore;step++)
        {
            unsigned key=nextMapKey(core->busRead32(core,savePointer),(type==4 || type==39)?2:1);
            if (key==1024) {reached=1;break;}
            if (!key) break;
            frames(key,8);frames(0,20);actors();
        }
        frames(0,300);actors();fieldWeather();
        if (reached)
        {
            if (type==45 || type==46)
            {
                uint32_t map=core->busRead32(core,symbol("gBackupMapLayout")+8);
                uint32_t player=core->busRead32(core,savePointer);
                int px=core->busRead16(core,player)+7, py=core->busRead16(core,player+2)+7;
                unsigned roles=0;
                unsigned generation=core->busRead16(core,symbol("sAtlasGenerationVersion"));
                // Generation38 lands below the waterfall to avoid the solid
                // rock banks. Inspect the upstream lip in the same ready
                // native map, not just the cropped visible camera window.
                int upstream=(generation>=38 && type==45)?-8:-4;
                for(int dy=upstream;dy<=4;dy++)for(int dx=-6;dx<=6;dx++)
                {
                    assert(py+dy>=0 && py+dy<34 && px+dx>=0 && px+dx<35);
                    unsigned tile=core->busRead16(core,map+((py+dy)*35+px+dx)*2);
                    unsigned id=tile&1023;
                    if(abs(dx)<=1 && abs(dy)<=1)assert(!(tile&0xc00));
                    if(generation>=37)
                    {
                        // Authoritative ready-ring hydraulic role, including
                        // a river bank that still uses an ordinary water ID.
                        int rx=(int32_t)core->busRead32(core,symbol("sMapX"))+px+dx
                            -(int32_t)core->busRead32(core,symbol("sCenterX"))+24;
                        int ry=(int32_t)core->busRead32(core,symbol("sMapY"))+py+dy
                            -(int32_t)core->busRead32(core,symbol("sCenterY"))+24;
                        assert(rx>=0&&rx<49&&ry>=0&&ry<49);
                        unsigned at=((ry+core->busRead8(core,symbol("sPY")))%49)*49
                            +(rx+core->busRead8(core,symbol("sPX")))%49;
                        unsigned entry=core->busRead16(core,symbol("sEntries")+2*at);
                        unsigned sem=core->busRead16(core,symbol("sSemantics")+2*at);
                        assert(entry&0x8000);assert((entry&0x3fff)==tile);
                        if((sem&3)==2 && ((sem>>4)&7)){
                            unsigned role=(sem>>4)&7;
                            if(generation==41 && role>=5){
                                if(role==7)assert(id>=512&&id<887); // swimmable native toe art retains ordinary water ID
                                else assert(tile&0xc00);
                            }else assert(role<=4&&(tile&0xc00));
                            roles|=1u<<(role-1);
                        }
                    }
                    else if(id>=288 && id<=291){assert(tile&0xc00);roles|=1u<<(id-288);}
                }
                bool compact=generation==41 && type==45 && (roles&0x70);
                assert(type==45 ? (compact?(roles&0x70)==0x70:(roles&7)==7) : (roles&8)==8);
                unsigned char before[128],after[128];
                uint32_t first=core->busRead16(core,symbol("gAtlasFlowFirst"));
                uint32_t flow=0x06000000+(compact?498:first+(type==45?4:12))*32;
                bytes(flow,before,sizeof(before));
                frames(0,17);
                bytes(flow,after,sizeof(after));
                assert(memcmp(before,after,sizeof(before)));
                printf("PASS cascade inspection %u, animated water roles %u and dry landing\n",type,roles);
            }
            else if(type>=36 && type<=38)
            {
                uint32_t map=core->busRead32(core,symbol("gBackupMapLayout")+8),player=core->busRead32(core,savePointer);
                unsigned px=core->busRead16(core,player)+7,py=core->busRead16(core,player+2)+7,blooms=0;
                unsigned target=core->busRead16(core,map+(py*35+px+2)*2)&1023;assert(target>=378 && target<382);if(type==37)assert(target<380);if(type==38)assert(target>=380);
                for(int dy=-4;dy<=4;dy++)for(int dx=-6;dx<=6;dx++)
                {unsigned tile=core->busRead16(core,map+(((int)py+dy)*35+(int)px+dx)*2);if((tile&1023)>=378 && (tile&1023)<382){assert(!(tile&0xC00));blooms++;}}
                bloomAnimation(type);
                assert(blooms);printf("PASS native climate blooms: %u visible, adjacent role %u, safe landing\n",blooms,target);
            }
            else if(type==43 || type==44)
            {
                uint32_t map=core->busRead32(core,symbol("gBackupMapLayout")+8),player=core->busRead32(core,savePointer);
                unsigned px=core->busRead16(core,player)+7,py=core->busRead16(core,player+2)+7,walls=0,raised=0,trees=0,hillTrees=0,low=255,high=0;
                unsigned rx=core->busRead8(core,symbol("sPX")),ry=core->busRead8(core,symbol("sPY"));
                for(int dy=-4;dy<=4;dy++)for(int dx=-6;dx<=6;dx++)
                {
                    unsigned tile=core->busRead16(core,map+(((int)py+dy)*35+(int)px+dx)*2),id=tile&1023;
                    walls+=(id>=924 && id<1018) || (id>=384 && id<431) || (id>=128 && id<175);
                    trees+=(id>=915 && id<924) || (id>=369 && id<378);
                    unsigned at=((24+dy+ry)%49)*49+(24+dx+rx)%49;
                    assert(core->busRead16(core,symbol("sEntries")+at*2)&0x8000);
                    unsigned semantic=core->busRead16(core,symbol("sSemantics")+at*2),height=semantic>>8;
                    if(height<low)low=height;if(height>high)high=height;
                    raised+=((semantic>>4)&7)==1 && height<=164;
                    hillTrees+=(((id>=915 && id<924) || (id>=369 && id<378)) && ((semantic>>4)&7)==1 && height<=164);
                }
                assert(walls>=3 && raised && high>low);
                uint32_t slopeWords=symbol("gAtlasSlopeWords");
                uint32_t mid=core->busRead32(core,symbol("gOverworldTilemapBuffer_Bg2"));
                unsigned slopes=0;
                unsigned char grade[1024]={0};
                for(unsigned i=0;i<256;i++)
                {
                    unsigned w=core->busRead16(core,slopeWords+2*i);
                    if(w)grade[w&1023]=1;
                }
                for(unsigned i=0;i<1024;i++)
                    slopes+=grade[core->busRead16(core,mid+2*i)&1023];
                printf("Walkable slope quadrants on middle layer: %u\n",slopes);
                if(type==43)assert(core->busRead8(core,symbol("sAtlasPlaceTracker")+4)==30);
                else assert(trees>=9);
                printf("PASS native lowland hills: %u visible contour tiles, %u raised cells, geographic height %u..%u, %u tree tiles (%u on raised ground) and safe landing\n",walls,raised,low,high,trees,hillTrees);
            }
            else if(type==41 || type==42)
            {
                uint32_t map=core->busRead32(core,symbol("gBackupMapLayout")+8),player=core->busRead32(core,savePointer);
                unsigned px=core->busRead16(core,player)+7,py=core->busRead16(core,player+2)+7,corners=0,first=type==41?192:224;
                for(int dy=-4;dy<=4;dy++)for(int dx=-6;dx<=6;dx++)
                {
                    unsigned tile=core->busRead16(core,map+(((int)py+dy)*35+(int)px+dx)*2),id=tile&1023;
                    if(id>=first && id<first+31 && (dx<-1 || dx>1 || dy<-1 || dy>1)){assert(!(tile&0xC00));corners++;}
                }
                assert(corners);printf("PASS native %s/grass boundary: %u visible diagonal inner-corner tiles, walkable landing\n",type==41?"rock":"snow",corners);
            }
            else if(type==40)
            {
                uint32_t map=core->busRead32(core,symbol("gBackupMapLayout")+8),player=core->busRead32(core,savePointer);
                unsigned px=core->busRead16(core,player)+7,py=core->busRead16(core,player+2)+7,corners=0;
                for(int dy=-4;dy<=4;dy++)for(int dx=-6;dx<=6;dx++)
                {
                    unsigned tile=core->busRead16(core,map+(((int)py+dy)*35+(int)px+dx)*2),id=tile&1023;
                    if(id>=256 && id<287 && (dx<-1 || dx>1 || dy<-1 || dy>1)){assert(!(tile&0xC00));corners++;}
                }
                assert(corners);printf("PASS native sand/grass boundary: %u visible diagonal inner-corner tiles, walkable landing\n",corners);
            }
            else if(type==39)
            {
                uint32_t map=core->busRead32(core,symbol("gBackupMapLayout")+8),player=core->busRead32(core,savePointer);
                unsigned px=core->busRead16(core,player)+7,py=core->busRead16(core,player+2)+7,ice=0;
                for(int dy=-4;dy<=4;dy++)for(int dx=-6;dx<=6;dx++)
                {
                    unsigned tile=core->busRead16(core,map+(((int)py+dy)*35+(int)px+dx)*2);
                    if((tile&1023)==383){assert((tile&0xFC00)==0x3400);ice++;}
                }
                assert(ice);nativeAnimations();printf("PASS native cold sea: %u visible ice fragments, safe dry landing and animated water\n",ice);
            }
            else if (type==17 || type==49)
            {
                uint32_t map=core->busRead32(core,symbol("gBackupMapLayout")+8);
                unsigned trees=0,alternateTrees=0,understory=0,visibleUnderstory=0;
                for (unsigned at=0;at<1190;at++)
                {
                    unsigned tile=core->busRead16(core,map+at*2),id=tile&1023;
                    if(id>=367 && id<369){assert(!(tile&0xC00));understory++;}
                    unsigned first=id>=369 && id<378?369:id>=915 && id<924?915:0;
                    if(!first)continue;
                    alternateTrees+=first==369;
                    trees++;assert(tile&0x400);
                    int ax=(int)(at%35)-(int)((id-first)%3),ay=(int)(at/35)-(int)((id-first)/3);
                    if (ax<0 || ay<0 || ax+2>=35 || ay+2>=34) continue;
                    for (unsigned part=0;part<9;part++)
                        assert((core->busRead16(core,map+((ay+part/3)*35+ax+part%3)*2)&1023)==first+part);
                }
                uint32_t player=core->busRead32(core,savePointer);
                unsigned px=core->busRead16(core,player)+7,py=core->busRead16(core,player+2)+7;
                for(int dy=-4;dy<=4;dy++)for(int dx=-6;dx<=6;dx++)
                {unsigned id=core->busRead16(core,map+(((int)py+dy)*35+(int)px+dx)*2)&1023;visibleUnderstory+=id>=367 && id<369;}
                uint32_t palette = symbol("gPlttBufferUnfaded"), native = symbol("gAtlasNaturePalettes");
                for (unsigned i = 1; i < 16; i++)
                    assert(core->busRead16(core,palette+i*2)==core->busRead16(core,native+i*2));
                unsigned warm=0, cool=0, needles=0;
                unsigned char pine[1024]={0};
                uint32_t words=symbol("gAtlasPineWords");
                for(unsigned q=0;q<36;q++)
                    pine[core->busRead16(core,words+q*2)&1023]=1;
                for (unsigned bg=1; bg<=3; bg++)
                {
                    uint32_t screen=core->busRead32(core,symbol(bg==1?"gOverworldTilemapBuffer_Bg1":
                        bg==2?"gOverworldTilemapBuffer_Bg2":"gOverworldTilemapBuffer_Bg3"));
                    for (unsigned i=0; i<1024; i++)
                    {
                        unsigned word=core->busRead16(core,screen+i*2);
                        if (!(word&1023)) continue;
                        if(pine[word&1023])
                        {
                            assert(bg==1);
                            needles++;
                        }
                        warm+=(word>>12)==0;
                        cool+=(word>>12)==2;
                    }
                }
                if(type==49)
                {
                    assert(needles>=20);
                    printf("PASS native taiga conifers: %u foreground quadrants\n",needles);
                }
                printf("Foliage quadrants in forest buffers: %u warm, %u original\n",warm,cool);
                if(visibleUnderstory)
                {
                    uint32_t foreground=core->busRead32(core,symbol("gOverworldTilemapBuffer_Bg1"));
                    uint32_t ground=core->busRead32(core,symbol("gOverworldTilemapBuffer_Bg2"));unsigned leaves=0;
                    uint32_t plants=symbol("gAtlasPrimaryMetatiles")+367*16;
                    for(unsigned at=0;at<1024;at++)
                    {
                        unsigned word=core->busRead16(core,foreground+at*2);
                        unsigned match=0;
                        for(unsigned variant=0;variant<2;variant++)
                            for(unsigned q=4;q<8;q++)
                                match |= (word|0x2000)==core->busRead16(core,plants+variant*16+q*2);
                        if(!match)continue;
                        assert((core->busRead16(core,ground+at*2)>>12)==(word>>12));leaves++;
                    }
                    assert(leaves);printf("PASS native land understory: %u foreground leaf quadrants over grass, no ocean background\n",leaves);
                }
                assert(trees>=9);printf("PASS native visible complete forest groves: %u blocked tree tiles, %u walkable undergrowth tiles (%u visible), %u alternate canopy tiles\n",trees,understory,visibleUnderstory,alternateTrees);
            }
            else if (isShore || type==16)
            {
                unsigned expected=type==35?29:type==27?22:type==22?19:type==16?13:type==2?2:(type==3 || type==20 || type==11)?1:3;
                unsigned kind=core->busRead8(core,symbol("sAtlasPlaceTracker")+4);
                if(type==4 && kind==ATLAS_PLACE_SEA_CLIFF)
                {
                    // GEO Coast may legitimately find rocky sea cliffs rather
                    // than a flat beach. The current real location classifier
                    // upgrades Coast only for rocky coastal terrain.
                    assert(core->busRead8(core,symbol("sPlace")+4)==ATLAS_PLACE_SEA_CLIFF);
                    uint32_t map=core->busRead32(core,symbol("gBackupMapLayout")+8);
                    uint32_t save=core->busRead32(core,savePointer);
                    int px=(int16_t)core->busRead16(core,save)+7,py=(int16_t)core->busRead16(core,save+2)+7;
                    unsigned walls=0,sea=0;
                    for(int dy=-4;dy<=4;dy++)for(int dx=-6;dx<=6;dx++)
                    {
                        int nx=px+dx,ny=py+dy;
                        if(nx<0 || nx>=35 || ny<0 || ny>=34)continue;
                        unsigned tile=core->busRead16(core,map+(ny*35+nx)*2),id=tile&1023;
                        walls+=AtlasTiles_IsCliff(id) && (tile&0xc00)==0x400;
                        sea+=(dx==0 || dy==0) && abs(dx)+abs(dy)<=3
                             && id>=700 && id<887;
                    }
                    assert(walls && sea);
                    printf("PASS native coastal label: Sea cliffs (%u blocked cliff tiles, %u nearby sea tiles)\n",walls,sea);
                }
                else assert(kind==expected);
                if(type==11)
                {
                    unsigned node=core->busRead16(core,symbol("gAtlasGeoResult")+10);
                    unsigned runoff=core->busRead16(core,symbol("gHeap")+60672+node*12+2);
                    assert(runoff>=240 && runoff<600);
                    printf("PASS native connected small-river bank: node %u runoff %u and safe landing\n",node,runoff);
                }
                if(type==22 || type==27)
                {
                    uint32_t buckets=symbol("sBuckets"),pieces=symbol("sPieceBank");unsigned creeks=0;
                    for(unsigned b=0;b<4;b++)for(unsigned p=0;p<core->busRead8(core,buckets+b*68+30);p++)
                        creeks+=!!(core->busRead16(core,pieces+(b*224+p)*16+14)&0x8000);
                    if(type==27)
                    {
                        unsigned children=0;
                        for(unsigned b=0;b<4;b++)for(unsigned p=0;p<core->busRead8(core,buckets+b*68+30);p++)
                            children+=(core->busRead16(core,pieces+(b*224+p)*16+14)&0x8080)==0x8080;
                        assert(children);printf("PASS native second-level headwater: %u resident child pieces, named safe bank\n",children);
                    }
                    assert(creeks);printf("PASS native validated local tributary creek: %u resident creek pieces, %s name and safe landing\n",creeks,type==27?"Headwater creek":"Creekbank");
                }
                if(type==20)
                {
                    uint32_t buckets=symbol("sBuckets"),pieces=symbol("sPieceBank");unsigned tapers=0;
                    for(unsigned b=0;b<4;b++)for(unsigned p=0;p<core->busRead8(core,buckets+b*68+30);p++)
                    {
                        unsigned tip=core->busRead16(core,pieces+(b*224+p)*16+14);
                        tapers+=!(tip&0xc000) && tip>core->busRead16(core,pieces+(b*224+p)*16+12);
                    }
                    assert(tapers);printf("PASS native flared river outlet: %u resident taper pieces and safe flared river bank landing\n",tapers);
                }
            }
            else
            {
                uint32_t map=core->busRead32(core,symbol("gBackupMapLayout")+8);
                uint32_t save=core->busRead32(core,savePointer);
                int px=(int16_t)core->busRead16(core,save)+7,py=(int16_t)core->busRead16(core,save+2)+7;
                unsigned walls=0,edges=0,water=0,dunes=0,rockEdges=0,snowEdges=0,rockSand=0,rockSnow=0,marsh=0,seas=0;
                for (int dy=-4;dy<=4;dy++) for (int dx=-6;dx<=6;dx++)
                {
                    unsigned tile=core->busRead16(core,map+((py+dy)*35+px+dx)*2),id=tile&1023;
                    if (!dx && !dy && id==900)
                    {
                        // PlayerAvatar.spriteId and Sprite.subspriteTableNum on ARM.
                        unsigned player=core->busRead8(core,symbol("gPlayerAvatar")+4);
                        assert(player<64);
                        assert((core->busRead8(core,spritesAddr+player*0x44+0x42)&63)==3);
                        printf("PASS native reed cover: player uses the lower-eight-pixel mask\n");
                    }
                    marsh+=id==900;dunes+=id>=435 && id<482;
                    rockSnow+=id>=337 && id<352;rockSand+=id>=352 && id<367;rockEdges+=(id>=482 && id<497) || (id>=192 && id<223);snowEdges+=(id>=497 && id<512) || (id>=224 && id<255);
                    unsigned cliff=(id>=924 && id<1018) || (id>=384 && id<431);
                    walls+=cliff;if(type==28 && cliff)assert((tile&0xC00)==0x400);
                    edges+=id==887 || (id>=901 && id<915) || (id>=256 && id<287);
                    water+=id>=512 && id<887;seas+=id>=700 && id<887;
                    if (dx>=-1 && dx<=1 && dy>=-1 && dy<=1) assert(!(tile&0xC00));
                }
                if(type==48)assert((core->busRead16(core,map+((py-2)*35+px)*2)&1023)==175);
                else if(type==18){assert(edges);printf("PASS native sand/grass boundary: %u visible sand borders and safe 3x3 landing\n",edges);}
                else if(type==5){
                    unsigned ground=core->busRead16(core,map+(py*35+px)*2)&1023;
                    assert((ground>=431 && ground<435) || (ground>=896 && ground<900) || ground==1019 || ground==1021);
                    printf("PASS native volcanic ground material role %u\n",ground);
                    assert(walls);assert(core->busRead8(core,symbol("sAtlasPlaceTracker")+4)==16);printf("PASS native dormant volcanic cone: %u cliff tiles, physical name and safe radial gap landing\n",walls);}
                else if(type==19)
                {
                    unsigned component=core->busRead16(core,symbol("gAtlasGeoResult")+8),cells=0;
                    uint32_t plan=symbol("gHeap")+60672;
                    for(unsigned i=0;i<4608;i++)cells+=core->busRead16(core,plan+i*12+4)==component;
                    assert(cells && cells<32);printf("PASS native island inspection: %u-cell landmass and safe 3x3 landing\n",cells);
                }
                else if(type==33 || type==34){assert(core->busRead8(core,symbol("sAtlasPlaceTracker")+4)==(type==33?27:28));printf("PASS native %s: %u visible marsh tiles, physical label and safe 3x3 landing\n",type==33?"backswamp":"natural levee",marsh);}
                else if(type==32){assert(walls);assert(core->busRead8(core,symbol("sAtlasPlaceTracker")+4)==26);printf("PASS native connected river canyon: %u visible rock walls, Canyon name and safe 3x3 landing\n",walls);}
                else if(type==31){assert(rockSnow);printf("PASS native rock/snow boundary: %u rounded edges and safe 3x3 landing\n",rockSnow);}
                else if(type==30){assert(walls);assert(core->busRead8(core,symbol("sAtlasPlaceTracker")+4)==25);printf("PASS native karst sinkhole: %u rock contour tiles, Sinkhole descriptor and safe walkable approach\n",walls);}
                else if(type==29){assert(rockSand);printf("PASS native rock/sand boundary: %u visible rounded edges, safe 3x3 patch and fifth inspector page\n",rockSand);}
                else if(type==28){assert(walls && seas);assert(core->busRead8(core,symbol("sAtlasPlaceTracker")+4)==24);printf("PASS native sea cliffs: %u wall/%u sea tiles, Sea cliffs name and safe inland approach\n",walls,seas);}
                else if(type==26){assert(walls);assert(core->busRead8(core,symbol("sAtlasPlaceTracker")+4)==21);printf("PASS native flat-capped mesa: %u rock contour tiles, Mesa descriptor and safe approach\n",walls);}
                else if(type==24 || type==25){assert(type==24?rockEdges:snowEdges);printf("PASS native %s/grass boundary: %u visible edges, safe 3x3 patch and fifth inspector page\n",type==24?"rock":"snow",type==24?rockEdges:snowEdges);}
                else if(type==23){assert(dunes);assert(core->busRead8(core,symbol("sAtlasPlaceTracker")+4)==20);printf("PASS native sand dunes: %u walkable ridge faces, Dunes name and safe 3x3 patch\n",dunes);}
                else if(type==21){fprintf(stderr,"Floodplain name=%u at %d,%d seed=%u\n",core->busRead8(core,symbol("sAtlasPlaceTracker")+4),(int32_t)core->busRead32(core,symbol("gAtlasGeoResult")),(int32_t)core->busRead32(core,symbol("gAtlasGeoResult")+4),core->busRead32(core,symbol("gAtlasWorldSeed")));assert(core->busRead8(core,symbol("sAtlasPlaceTracker")+4)==18);printf("PASS native named floodplain and safe dry soil landing\n");}
                else if(type==8){assert(water);printf("PASS native valley inspection: %u visible water tiles and safe carved bank landing\n",water);}
                else{assert(walls);printf("PASS native terrain inspection type %u: %u visible cliff tiles and safe 3x3 landing\n",type,walls);}
            }
            printf("PASS native physical location for inspection type %u at world %d,%d\n",type,(int32_t)core->busRead32(core,symbol("gAtlasGeoResult")),(int32_t)core->busRead32(core,symbol("gAtlasGeoResult")+4));completed++;
        }
        else printf("NOTE shore TP type %u has no reachable bank in the test viewport\n",type);
        if(type==2 || type==3 || type==11 || type==20 || type==5 || type==26 || type==30 || type==33 || type==34 || type==35)
        {
            const char *suffix=(type==3 || type==11 || type==20)?" River":type==2?" Lake":type==5?" Cone":type==26?" Mesa":type==30?" Sinkhole":type==33?"Backswamp":type==34?"Natural levee":"Distributary bank";
            uint16_t owner=core->busRead16(core,symbol("sAtlasPlaceTracker")+6);
            if(type==33 || type==34 || type==35)assert(!owner);
            else {assert(owner && owner<=4608);if(type!=2 && type!=3 && type!=11 && type!=20)assert(owner==core->busRead16(core,symbol("gAtlasGeoResult")+10)+1);}
            uint32_t popup=symbol("sAtlasLocationPopup");unsigned named=0;
            for(unsigned tick=0;tick<1200 && !named;tick++)
            {
                char name[21];unsigned n;
                for(n=0;n<20;n++)
                {
                    unsigned c=core->busRead8(core,popup+n);if(c==255)break;
                    name[n]=c>=0xbb && c<=0xd4?'A'+c-0xbb:c>=0xd5 && c<=0xee?'a'+c-0xd5:' ';
                }
                name[n]=0;unsigned length=strlen(suffix);named=(type==33 || type==34 || type==35)?!strcmp(name,suffix):n>length && !strcmp(name+n-length,suffix);
                if(named)printf("PASS native named landmark %s, stable site %u\n",name,owner);
                if(!named)frames(0,1);
            }
            /* Native popup waits31 frames before printing, then slides in. */
            assert(named);frames(0,64);
        }
        if(type==41 || type==42 || type==43 || type==44 || type==45 || type==46 || type==47)frames(0,720); // Let geographic announcements finish before milestone capture.
        char path[80];snprintf(path,sizeof(path),"build/atlas-emulator/shore-%u.ppm",type);shot(path);
        if (type==48) caveTour(savePointer);
        if (type==47)
        {
            // Walk from the center to one end, through to the other and back.
            unsigned horizontal=core->busRead32(core,symbol("sDX"));
            assert(horizontal<=1);
            unsigned axis=horizontal ? 0 : 2;
            int start=core->busRead16(core,core->busRead32(core,savePointer)+axis);
            int offset=0;
            for (int step=0;step<16;step++)
            {
                int forward=step>=4 && step<12;
                unsigned key=horizontal ? (forward ? 16 : 32) : (forward ? 128 : 64);
                // A turn can consume the first input. Release as soon as
                // movement begins so a long press cannot skip a tile.
                int previous=(start+offset+20)%20;
                for (unsigned frame=0;frame<60;frame++)
                {
                    frames(key,1);
                    if (core->busRead16(core,core->busRead32(core,savePointer)+axis)!=previous) break;
                }
                frames(0,32);
                offset+=forward ? 1 : -1;
                unsigned pos=core->busRead16(core,core->busRead32(core,savePointer)+axis);
                if (pos!=(start+offset+20)%20)
                    fprintf(stderr,"Pass step %d key %u start %d offset %d position %u\n",step,key,start,offset,pos);
                assert(pos==(start+offset+20)%20);
            }
            printf("PASS native mountain crossing walked both ways and returned to center\n");
        }
        if(type==5 || type==20 || type==21 || type==23 || type==26 || type==27 || type==28 || type==30 || type==32 || type==33 || type==34 || type==35)
        {
            unsigned char before[1456],after[1456];
            press(8);
            for(unsigned i=0;core->busRead8(core,cursor)!=0 && i<8;i++)press(128);
            press(1);for(unsigned i=0;!core->busRead8(core,symbol("gAtlasMapActive")) && i<600;i++)frames(0,1);
            assert(core->busRead8(core,symbol("gAtlasMapActive")));
            mapWait(); // Wait for player-map initialization before admin chord.
            uint32_t journal=core->busRead32(core,symbol("gSaveBlock3Ptr"));
            bytes(journal,before,sizeof(before));
            if(!core->busRead8(core,symbol("sAdminView")))press(512|4); // L+SELECT developer map
            assert(core->busRead8(core,symbol("sAdminView")));
            unsigned targetZoom=type==5?4:type==27?2:3,targetLayer=type==5?1:(type==21 || type==33 || type==34)?4:(type==23 || type==26 || type==28 || type==30 || type==32 || type==33 || type==34 || type==35)?8:0;
            for(unsigned i=0;core->busRead8(core,symbol("sAtlasMapZoom"))!=targetZoom && i<8;i++)press(core->busRead8(core,symbol("sAtlasMapZoom"))<targetZoom?256:512);
            for(unsigned i=0;core->busRead8(core,symbol("sAtlasMapLayer"))!=targetLayer && i<9;i++)press(8);
            assert(core->busRead8(core,symbol("sAtlasMapZoom"))==targetZoom);
            assert(core->busRead8(core,symbol("sAtlasMapLayer"))==targetLayer);
            unsigned painted=0;
            while(core->busRead8(core,symbol("sAtlasMapRow"))<25 && painted++<1800)frames(0,1);
            if(core->busRead8(core,symbol("sAtlasMapRow"))!=25)
                fprintf(stderr,"Admin map timeout: type=%u zoom=%u layer=%u row=%u\n",type,targetZoom,targetLayer,core->busRead8(core,symbol("sAtlasMapRow")));
            assert(core->busRead8(core,symbol("sAtlasMapRow"))==25);
            frames(0,2); // Observe completed window copies in the next rendered frame.
            shot(type==35?"build/atlas-emulator/distributary-geography.ppm":type==5?"build/atlas-emulator/volcano-elevation.ppm":type==21?"build/atlas-emulator/floodplain-moisture.ppm":type==23?"build/atlas-emulator/dune-relief.ppm":type==26?"build/atlas-emulator/mesa-relief.ppm":type==27?"build/atlas-emulator/headwater-geography.ppm":type==33?"build/atlas-emulator/backswamp-moisture.ppm":type==34?"build/atlas-emulator/levee-moisture.ppm":type==32?"build/atlas-emulator/canyon-relief.ppm":type==30?"build/atlas-emulator/karst-relief.ppm":type==28?"build/atlas-emulator/coast-relief.ppm":"build/atlas-emulator/estuary-geography.ppm");
            bytes(journal,after,sizeof(after));assert(!memcmp(before,after,sizeof(before)));
            press(2);frames(0,180);press(2);frames(0,60);
            printf("PASS native local feature %u atlas completes in %u frames and leaves journal unchanged\n",type,painted);
            cachedCrossing(savePointer);
        }
        if (focus==24) {climbTour(savePointer);return;}
        if (type==49 || type==17 || type==18 || type==22 || (type>=36 && type<=44)) cachedCrossing(savePointer);
        if(type==24 || type==25 || type==29 || type==31)cachedCrossing(savePointer);
        if(type==2 || type==3 || type==11 || type==17 || type==22 || type==23 || type==25 || type==26 || type==27 || type==28 || type==30 || type==31 || type==32 || type==33 || type==34 || type==35 || type==49 || (type>=36 && type<=47))featureColdContinue(type);
        // The crossing can take us beyond the three-tile bank detection range.
        // Verify the named tributary at its landing before walking away.
        if (type==11) cachedCrossing(savePointer);
    }
    assert(!focus || completed);
}
static void cancelGeoSearch(uint32_t savePointer)
{
    uint32_t main=symbol("gMain"),geo=symbol("GeoMenu_Run"),cursor=symbol("sStartMenuCursorPos");
    uint32_t choice=symbol("sGeoChoice");
    // The preceding biome tour may return to CB2_Overworld before START
    // can be accepted. A stale cursor alone is not an open start menu.
    openStartMenu();
    assert(core->busRead8(core,symbol("sNumStartMenuActions"))>3);
    assert(core->busRead8(core,symbol("sCurrentStartMenuActions")+3)==15);
    uint32_t save=core->busRead32(core,savePointer);
    unsigned x=core->busRead16(core,save),y=core->busRead16(core,save+2);
    for (unsigned i=0;core->busRead8(core,cursor)!=3 && i<8;i++) press(128);
    assert(core->busRead8(core,cursor)==3);press(1);
    for(unsigned i=0;i<120&&core->busRead32(core,main+4)!=(geo|1);i++)frames(0,1);
    assert(core->busRead32(core,main+4)==(geo|1));
    for (unsigned i=0;core->busRead8(core,choice)!=17 && i<64;i++)
        press(core->busRead8(core,choice)<17?128:64);
    if(core->busRead8(core,choice)!=17){
        fprintf(stderr,"Cancel GEO choice=%u callback=%08x expected=%08x\n",
            core->busRead8(core,choice),core->busRead32(core,main+4),geo|1);
        shot("build/atlas-emulator/cancel-geo-choice-failure.ppm");
    }
    assert(core->busRead8(core,choice)==17);press(1);
    if (core->busRead32(core,main+4)!=(geo|1)) {settle();printf("NOTE grove search completed before cancellation\n");return;}
    press(2);frames(0,30);
    if (core->busRead32(core,main+4)==(geo|1)) press(2);
    settle();save=core->busRead32(core,savePointer);
    assert(core->busRead16(core,save)==x && core->busRead16(core,save+2)==y);
    actors();printf("PASS native geographic search cancel returns to unlocked field without teleporting\n");
}
static void featureColdContinue(unsigned type)
{
    const char *feature=type==0?"world-land":type==7?"mountain-ridge":type==55?"deep-ocean":type==54?"elevated-waterfall":type==50?"swim":type==49?"taiga":type==48?"cave":type==47?"mountain-pass":type==46?"rapids":type==45?"waterfall":type==44?"wooded-hills":type==43?"low-hills":type==41?"rock-corners":type==42?"snow-corners":type==40?"sand-corners":type==39?"ice":type==37?"purple-blooms":type==38?"gold-blooms":type==36?"blooms":type==17?"forest":type==3?"river":type==11?"tributary":type==35?"distributary":type==2?"lake":type==22?"creek":type==23?"dune":type==25?"snow":type==27?"headwater":type==28?"coast":type==30?"karst":type==31?"snowline":type==32?"canyon":type==33?"backswamp":type==34?"levee":"mesa";
    char label[80],path[120];
    struct AtlasSaveState persisted,before,after;uint16_t tiles[117];
    uint32_t savePointer=symbol("gSaveBlock1Ptr");
    // The deep witness explicitly saves while submerged, so the native
    // save dialogue must finish without preemptively surfacing the player.
    bool8 diveSave=type==55 && !!core->busRead16(core,symbol("sBreath"));
    unsigned liveBefore=0;
    if(type==55){
        struct ActorView resident=actors();
        liveBefore=!!(resident.mask&1)+!!(resident.mask&2)+!!(resident.mask&4);
        assert(diveSave&&liveBefore);
    }
    saveGame(1); // World Map is now available in caves, too.
    mapSnapshotFlash(&persisted);
    if(type==55){
        assert(diveSave&&core->busRead16(core,symbol("sBreath")));
        uint32_t savedObjects=core->busRead32(core,savePointer)+0xa30;
        unsigned savedWildlife=0,savedPlayer=0;
        for(unsigned i=0;i<16;i++){
            uint32_t o=savedObjects+i*36;
            if(!(core->busRead8(core,o)&1))continue;
            unsigned id=core->busRead8(core,o+8);
            savedWildlife+=id>=100&&id<=102;savedPlayer+=id==255;
        }
        assert(!savedWildlife&&savedPlayer==1);
        printf("PASS native save counter completed submerged: %u real wildlife before Save, no active synthetic wildlife in saved copy, player intact\n",liveBefore);
    }
    unsigned savedGeneration=core->busRead16(core,symbol("sAtlasGenerationVersion"));
    uint16_t featureOwner=(type==2 || type==3 || type==11)?core->busRead16(core,symbol("sAtlasPlaceTracker")+6):0;
    if(type==2 || type==3 || type==11)assert(featureOwner);
    uint32_t save=core->busRead32(core,savePointer);
    uint16_t x=core->busRead16(core,save),y=core->busRead16(core,save+2);
    uint32_t map=core->busRead32(core,symbol("gBackupMapLayout")+8);
    for(int dy=-4;dy<=4;dy++)for(int dx=-6;dx<=6;dx++)
        tiles[(dy+4)*13+dx+6]=core->busRead16(core,map+(((int)y+7+dy)*35+(int)x+7+dx)*2);
    mapSnapshot(&before);
    mapCheckRestoreGrowth(&persisted,&before);
    core->reset(core);unsigned began=0,frame;
    memset(generationProfile,0,sizeof(generationProfile));profilingGeneration=1;
    for(frame=0;frame<18000;frame++)
    {
        unsigned keys=0;if(frame<1200 && frame%60<2)keys=(frame%120<60)?8:1;
        frames(keys,1);
        if(!began && core->busRead8(core,creationStateAddr)==1)began=elapsedFrames;
        if(frame>120 && core->busRead8(core,creationStateAddr)==3)break;
    }
    assert(frame<18000 && began);
    // The loader has restored the entire physical flash journal; field
    // readiness has not yet admitted a new discovery transaction.
    mapSnapshot(&after);
    assert(!memcmp(&persisted,&after,sizeof(persisted)));
    settle();
    assert(core->busRead16(core,symbol("sAtlasGenerationVersion"))==savedGeneration);
    unsigned ready=elapsedFrames-began;profilingGeneration=0;
    if(type==2 || type==3 || type==11){frames(0,300);assert(core->busRead16(core,symbol("sAtlasPlaceTracker")+6)==featureOwner);}
    snprintf(label,sizeof(label),"%s Continue",feature);printGenerationProfile(label);
    if(ready>=1791)fprintf(stderr,"%s Continue exceeded budget: %u frames %.3fs\n",feature,ready,ready/59.72750057);
    assert(ready<1791);
    save=core->busRead32(core,savePointer);
    assert(core->busRead16(core,save)==x && core->busRead16(core,save+2)==y);
    mapSnapshot(&after);
    mapCheckRestoreGrowth(&persisted,&after);
    map=core->busRead32(core,symbol("gBackupMapLayout")+8);
    for(int dy=-4;dy<=4;dy++)for(int dx=-6;dx<=6;dx++)
        assert(tiles[(dy+4)*13+dx+6]==core->busRead16(core,map+(((int)y+7+dy)*35+(int)x+7+dx)*2));
    uint32_t buckets=symbol("sBuckets"),pieces=symbol("sPieceBank");unsigned creeks=0;
    for(unsigned b=0;b<4;b++)for(unsigned p=0;p<core->busRead8(core,buckets+b*68+30);p++)
        creeks+=!!(core->busRead16(core,pieces+(b*224+p)*16+14)&0x8000);
    if(type==22)assert(creeks);
    if(type==27)
    {
        unsigned children=0;
        for(unsigned b=0;b<4;b++)for(unsigned p=0;p<core->busRead8(core,buckets+b*68+30);p++)
            children+=(core->busRead16(core,pieces+(b*224+p)*16+14)&0x8080)==0x8080;
        assert(children);
    }
    actors();snprintf(path,sizeof(path),"build/atlas-emulator/%s-continue.ppm",feature);shot(path);
    snprintf(path,sizeof(path),"build/atlas-emulator/%s-continue-timing.json",feature);
    FILE *file=fopen(path,"w");assert(file);
    fprintf(file,"{\"frames\":%u,\"seconds\":%.4f,\"phone_measured\":false}\n",ready,ready/59.72750057);fclose(file);
    // Give Continue the same post-load field frames as initial entry before
    // accepting the next START input. Keep these outside the readiness timer.
    frames(0,60);
    printf("PASS native cold %s-area Continue: %.3fs, identical visible terrain/position/seed and exact flash restore with valid local discovery\n",feature,ready/59.72750057);
}
// Fixed RTC, ordinary new game and keypad inputs only. Track the ARM Brain
// layout alongside the native roster layout already inspected by actors().
// Traverse real terrain with keypad inputs. Change direction on stalls,
// then return to the preferred heading after passing the obstruction.
static void populationTour(uint32_t savePointer)
{
    uint32_t roam=symbol("sRoam");
    unsigned peak=0, dir=16, ticks=0, samples=0, full=0;
    unsigned phase=core->busRead8(core,roam+1202);
    unsigned moving[5]={0}, observed[5]={0};
    unsigned char boundSpecies[0x4000]={0};
    for (unsigned batch=0;batch<600 && full<360;batch++)
    {
        uint32_t before=core->busRead32(core,core->busRead32(core,savePointer));
        for (unsigned j=0;j<36;j++)
        {
            frames(dir|2,1);
            unsigned count=core->busRead8(core,roam+1201);
            unsigned next=core->busRead8(core,roam+1202);
            assert(count<=50 && next<50);
            if (count>peak)
            {
                peak=count;
                if (peak%5==0) printf("Population %u at frame %u\n",peak,batch*36+j);
            }
            if (count<50)
            {
                observed[count/10]++;
                moving[count/10]+=phase!=next;
            }
            if (count==50)
            {
                full++;
                if (phase!=next) ticks++;
                samples++;
            }
            phase=next;
        }
        struct ActorView view=actors();
        for(unsigned i=0;i<3;i++)if(view.mask&(1u<<i))
        {
            unsigned id=core->busRead16(core,rosterAddr+28*i+12);
            assert(id>0 && id<sizeof(boundSpecies));
            if(!boundSpecies[id])
            {
                boundSpecies[id]=1;
                printf("Production native binding species=%u\n",id);
            }
        }
        uint32_t after=core->busRead32(core,core->busRead32(core,savePointer));
        if (before==after)
        {
            static const unsigned turns[]={64,128,32,64,16,128,128,16};
            dir=turns[batch%8];
        }
        else if (batch%3==0) dir=16;
    }
    printf("Peak population %u, scheduler advances on %u of %u full-pool frames\n",peak,ticks,samples);
    assert(peak==50 && ticks>=180);
    for (unsigned i=0;i<5;i++)
        printf("Travel at %u-%u tracks: %u advances / %u frames\n",i*10,i*10+9,moving[i],observed[i]);
    frames(0,120);
    unsigned stationary=0;
    phase=core->busRead8(core,roam+1202);
    for (unsigned i=0;i<600;i++)
    {
        frames(0,1);
        unsigned next=core->busRead8(core,roam+1202);
        assert(core->busRead8(core,roam+1201)==50);
        stationary+=next!=phase;
        phase=next;
    }
    printf("Stationary at 50 tracks: %u advances / 600 frames\n",stationary);
    assert(stationary>=300);
    for (unsigned i=0;i<50;i++)
    {
        uint32_t base=roam+24*i;
        assert(core->busRead16(core,base+16));
        for (unsigned j=0;j<i;j++)
        {
            unsigned same=core->busRead16(core,base+16)==core->busRead16(core,roam+24*j+16)
                && ((core->busRead8(core,base+19)>>3)&3)==((core->busRead8(core,roam+24*j+19)>>3)&3);
            for (unsigned k=0;k<8;k+=4)
                same &= core->busRead32(core,base+k)==core->busRead32(core,roam+24*j+k);
            assert(!same);
        }
    }
    puts("PASS 50 native position records under travel with up to three sprite bindings");
}

/* Full-layer redraws are synchronous to the game loop, but the emulator
 * samples on VBlank. Wait only for the actual completion marker, then
 * verify every native background entry and corresponding hardware VRAM.
 * Underwater ownership tours use layerFrames to observe every extra frame. */
static void checkBedWithFrames(int submerged,void (*advance)(unsigned,unsigned))
{
    unsigned gen=core->busRead16(core,symbol("sAtlasGenerationVersion"));
    unsigned first=core->busRead16(core,symbol(gen>=40?"gAtlasBedWords40":"gAtlasBedWords"))&1023;
    unsigned marker=symbol("sBedVisible"),wait=0;
    while(core->busRead8(core,marker)!=submerged && wait<4)
    {
        advance(0,1);
        wait++;
    }
    assert(core->busRead8(core,marker)==submerged);
    unsigned dmaWait=0;
    for (;;)
    {
        unsigned bg=core->busRead32(core,symbol("gOverworldTilemapBuffer_Bg3"));
        unsigned fg=core->busRead32(core,symbol("gOverworldTilemapBuffer_Bg2"));
        uint32_t vbg=0x06000000+((core->busRead16(core,0x0400000E)>>8)&31)*0x800;
        uint32_t vfg=0x06000000+((core->busRead16(core,0x0400000C)>>8)&31)*0x800;
        unsigned floor=0,detail=0,hardwareFloor=0,hardwareDetail=0,mismatch=0;
        for(unsigned i=0;i<1024;i++)
        {
            unsigned t=core->busRead16(core,bg+i*2)&1023;
            unsigned o=core->busRead16(core,fg+i*2)&1023;
            unsigned vt=core->busRead16(core,vbg+i*2)&1023;
            unsigned vo=core->busRead16(core,vfg+i*2)&1023;
            bool8 b=(t>=first && t<first+20)||(gen>=40&&t>=first+32&&t<first+36);
            bool8 vb=(vt>=first && vt<first+20)||(gen>=40&&vt>=first+32&&vt<first+36);
            bool8 d=o>=first+20 && o<first+(gen>=40?32:36);
            bool8 vd=vo>=first+20 && vo<first+(gen>=40?32:36);
            floor+=b;detail+=d;hardwareFloor+=vb;hardwareDetail+=vd;
            mismatch+=(b!=vb)||(d!=vd);
        }
        // The completed buffer must be correct immediately; only the
        // following scheduled hardware DMA may still be pending.
        if(submerged)assert(floor>=800 && (gen>=40 || detail));
        else assert(!floor && !detail);
        if(!mismatch)
        {
            printf("Bed floor %u detail %u hardware floor %u detail %u redraw wait %u DMA wait %u\n",
                floor,detail,hardwareFloor,hardwareDetail,wait,dmaWait);
            break;
        }
        assert(dmaWait<2); // bounded VBlank DMA publication, never hide stale art
        dmaWait++;
        advance(0,1);
        assert(core->busRead8(core,marker)==submerged);
    }
}

static void checkBed(int submerged)
{
    checkBedWithFrames(submerged,frames);
}

#include "emulator_dive_pace.inc"

static void diveTour(void)
{
    unsigned breath=symbol("sBreath"), swim=symbol("sSwimming");
    frames(0,240);
    frames(34,100);
    frames(130,140);
    frames(34,130);
    frames(0,60);
    printf("Diving site swimming %u\n",core->busRead8(core,swim));
    shot("build/atlas-emulator/dive-start.ppm");
    checkBed(0);
    frames(1,4);
    frames(0,20);
    printf("Air after entry %u\n",core->busRead16(core,breath));
    assert(core->busRead16(core,breath)>550);
    checkBed(1);
    shot("build/atlas-emulator/dive-under.ppm");
    if (getenv("ATLAS_DIVE_PACE"))
    {
        divePaceTour(getenv("ATLAS_DIVE_PACE"), breath, swim);
        return;
    }

    frames(1,4);
    frames(0,20);
    assert(!core->busRead16(core,breath) && core->busRead8(core,swim));
    checkBed(0);
    frames(1,4);
    frames(0,530);
    checkBed(1);
    unsigned air=core->busRead16(core,breath);
    printf("Remaining air %u\n",air);
    assert(air && air<=100);
    shot("build/atlas-emulator/dive-low.ppm");
    unsigned generation=core->busRead16(core,symbol("sAtlasGenerationVersion"));
    if (generation>=54)
    {
        // Bound the actual transition from its first zero. A fixed hundred-
        // display sleep landed mid-redraw even on the unmodified Gen54 ROM.
        unsigned waited=0;
        while(core->busRead16(core,breath) && waited<180) {frames(0,1);waited++;}
        assert(!core->busRead16(core,breath));
        divePaceSurfacePublication("resting");
    }
    else
    {
        frames(0,100);
        if(generation>=40)
        {
            unsigned wait=0, marker=symbol("sBedVisible");
            while(core->busRead8(core,marker)&&wait<4){frames(0,1);wait++;}
            assert(!core->busRead8(core,marker));
        }
    }
    assert(!core->busRead16(core,breath) && core->busRead8(core,swim));
    shot("build/atlas-emulator/dive-end.ppm");
    checkBed(0);
    frames(1,4);
    frames(0,20);
    assert(core->busRead16(core,breath)>550);
    unsigned steps=0;
    for (;steps<440 && core->busRead16(core,breath);steps++)
    {
        frames(18,1);
        if (steps==90) shot("build/atlas-emulator/dive-bank.ppm");
    }
    frames(0,24);
    printf("Eastward dive returned to shallows after %u frames\n",steps);
    assert(steps<440 && !core->busRead16(core,breath) && core->busRead8(core,swim));
    checkBed(0);
    frames(1,4);
    frames(0,20);
    assert(!core->busRead16(core,breath));
    shot("build/atlas-emulator/dive-shallow.ppm");
    unsigned cursor=symbol("sStartMenuCursorPos");
    press(8);
    for (unsigned i=0;core->busRead8(core,cursor)!=3 && i<8;i++) press(128);
    assert(core->busRead8(core,cursor)==3);
    press(1);
    assert(core->busRead32(core,symbol("gMain")+4)==(symbol("GeoMenu_Run")|1));
    shot("build/atlas-emulator/dive-depth.ppm");
    puts("PASS free dive, manual ascent, low air, automatic ascent, swimming and shallow rejection");
}

/* Layer contract is inspected from the actual ARM ROM. Field route uses only
 * keys and never assigns actor positions, world state or save memory. */
struct LayerKey { uint32_t x,y; unsigned species,layer; };
struct LayerView
{
    struct LayerKey resident[50], native[3];
    uint32_t generation[3];
    unsigned count,mask,layer;
};
static uint32_t layerRoam,layerAttached,layerBreath,layerFault,layerMap,layerUpdating,layerCamera;
static unsigned incompleteSince,incompleteMax,incompleteEvents;
// Underwater travel and meals monitor every frame and can otherwise sample
// successive distinct publications at the same phase of display refresh.
// Observe completed publications only; never change keys or ARM RAM.
static bool8 coherentUnderwaterTour;
static uint32_t layerBedVisibility;
static unsigned layerStepEvents,layerStepDisplayFrames,layerStepMaxFrames;
static unsigned layerTransitionEvents,layerTransitionMaxFrames;
static void settleUnderwaterPublication(void)
{
    if (!core->busRead8(core,layerUpdating) && !core->busRead8(core,layerCamera))return;
    unsigned begin=core->frameCounter(core),advanced=0,steps=0;
    // Gen54 historically performs expensive synchronous full bed redraws
    // during actual layer changes. Only that observed transition receives a
    // separate hard bound (baseline maximum measured 23 display frames).
    bool8 transition=core->busRead8(core,layerBedVisibility)!=!!core->busRead16(core,layerBreath);
    unsigned budget=transition?24:2;
    ++layerStepEvents;
    while ((core->busRead8(core,layerUpdating) || core->busRead8(core,layerCamera))
        && advanced<=budget && steps<(budget+1)*300000)
    {
        core->step(core);
        ++steps;
        advanced=core->frameCounter(core)-begin;
    }
    elapsedFrames+=advanced;
    layerStepDisplayFrames+=advanced;
    if(advanced>layerStepMaxFrames)layerStepMaxFrames=advanced;
    assert(steps<(budget+1)*300000 && advanced<=budget);
    if(transition)
    {
        layerTransitionEvents++;
        if(advanced>layerTransitionMaxFrames)layerTransitionMaxFrames=advanced;
        printf("Underwater layer transition: CPU-stepped %u display frames, %u instructions, frame %u\n",advanced,steps,elapsedFrames);
    }
    if(core->busRead8(core,layerUpdating) || core->busRead8(core,layerCamera))
        fprintf(stderr,"Unresolved underwater publication, transition=%u advanced=%u frame=%u markers=%u/%u\n",transition,advanced,elapsedFrames,core->busRead8(core,layerUpdating),core->busRead8(core,layerCamera));
    assert(!core->busRead8(core,layerUpdating) && !core->busRead8(core,layerCamera));
}
static unsigned layerFish(unsigned species)
{
    switch(species)
    {
#define ATLAS_AQUATIC_SPECIES(name) case SPECIES_##name:
#include "../../include/atlas_water_species_active.def"
#undef ATLAS_AQUATIC_SPECIES
        return 1;
    default:return 0;
    }
}
static unsigned layerEqual(struct LayerKey a,struct LayerKey b)
{return a.x==b.x && a.y==b.y && a.species==b.species && a.layer==b.layer;}
static unsigned layerFind(const struct LayerView *v,struct LayerKey key)
{
    for(unsigned i=0;i<v->count;i++)if(layerEqual(v->resident[i],key))return i+1;
    return 0;
}
static struct LayerView observeLayers(void)
{
    if(coherentUnderwaterTour)settleUnderwaterPublication();
    struct LayerView v={0};
    v.count=core->busRead8(core,layerRoam+1201);
    v.layer=!!core->busRead16(core,layerBreath);
    assert(v.count<=50 && !core->busRead8(core,layerFault));
    if(core->busRead8(core,layerUpdating) || core->busRead8(core,layerCamera))
    {
        if(!incompleteSince){incompleteSince=elapsedFrames;incompleteEvents++;}
        unsigned age=elapsedFrames-incompleteSince;
        if(age>incompleteMax)incompleteMax=age;
        assert(age<=5);
        // The current display frame may cut through a synchronous transaction.
        // No partial logical receipt is counted as evidence.
        return (struct LayerView){.layer=v.layer};
    }
    incompleteSince=0;
    unsigned attached[50]={0};unsigned live=0;
    for(unsigned i=0;i<v.count;i++)
    {
        uint32_t p=layerRoam+24*i;
        unsigned packed=core->busRead8(core,p+19);
        struct LayerKey key={core->busRead32(core,p),core->busRead32(core,p+4),
                             core->busRead16(core,p+16),(packed>>3)&3};
        assert(key.species && key.x<40075000 && key.layer<=1 && (packed&7)<=4);
        if(key.layer)assert(layerFish(key.species));
        for(unsigned j=0;j<i;j++)assert(!layerEqual(v.resident[j],key));
        v.resident[i]=key;
        live+=!!core->busRead8(core,p+22);
    }
    struct ActorView view=actors();
    v.mask=view.mask;
    unsigned matched=0;
    for(unsigned i=0;i<3;i++)
    {
        uint32_t slot=rosterAddr+i*28;
        unsigned state=core->busRead8(core,slot+25),id=core->busRead8(core,layerAttached+i);
        if(!(view.mask&(1u<<i))) {if(state || id)fprintf(stderr,"Unsettled slot %u state %u track %u frame %u\n",i,state,id,elapsedFrames);assert(state==0 && !id);continue;}
        uint32_t packed=core->busRead32(core,slot+4);
        struct LayerKey key={packed&0x07ffffff,core->busRead32(core,slot+8),
                             core->busRead16(core,slot+12),(packed>>27)&3};
        assert(key.layer==v.layer && key.x<40075000);
        assert(id && id<=v.count && !attached[id-1]);
        assert(layerEqual(key,v.resident[id-1]) && core->busRead8(core,layerRoam+24*(id-1)+22));
        attached[id-1]=1;matched++;
        v.native[i]=key;v.generation[i]=view.generation[i];
        if(v.layer)
        {
            assert(layerFish(key.species));
            unsigned x=view.x[i],y=view.y[i],map=core->busRead32(core,layerMap+8);
            if(x>=2 && x<33 && y>=2 && y<32)
                for(int dy=-2;dy<=2;dy++)for(int dx=-2;dx<=2;dx++)
                {
                    unsigned tile=core->busRead16(core,map+2*(35*(y+dy)+x+dx))&1023;
                    assert(tile>=512 && tile<887);
                }
        }
    }
    assert(live==matched);
    for(unsigned i=0;i<16;i++)
    {
        uint32_t obj=objectsAddr+i*36;
        unsigned id=core->busRead8(core,obj+8);
        if((core->busRead8(core,obj)&1) && id>=100 && id<103)
            assert((view.mask&(1u<<(id-100))) && core->busRead8(core,rosterAddr+28*(id-100)+20)==i);
    }
    return v;
}
static void layerFrames(unsigned key,unsigned count)
{
    if(coherentUnderwaterTour)
    {
        unsigned limit=elapsedFrames+count;
        while(elapsedFrames<limit){
            frames(key,1);observeLayers();
            if(getenv("ATLAS_FINS_PROOF") && !incompleteSince && core->busRead16(core,layerBreath))
                finsObserve(elapsedFrames,1,actors());
        }
        return;
    }
    for(unsigned t=0;t<count;t++){frames(key,1);observeLayers();}
}
static unsigned nativeKey(const struct LayerView *v,struct LayerKey key)
{
    for(unsigned i=0;i<3;i++)if(v->mask&(1u<<i) && layerEqual(v->native[i],key))return i+1;
    return 0;
}
#include "emulator_habitat_water.inc"

static int expeditionTour(void);
static int underwaterTour(void)
{
    if(getenv("ATLAS_EXPEDITION"))return expeditionTour();
    coherentUnderwaterTour=TRUE;
    layerBedVisibility=symbol("sBedVisible");
    layerRoam=symbol("sRoam");layerAttached=symbol("sAttached");layerBreath=symbol("sBreath");
    layerFault=symbol("sLayerFault");layerMap=symbol("gBackupMapLayout");layerUpdating=symbol("sWildlifeUpdating");layerCamera=symbol("sAtlasCameraUpdating");
    layerFrames(0,240);layerFrames(34,100);layerFrames(130,140);layerFrames(34,130);layerFrames(0,60);
    assert(core->busRead8(core,symbol("sSwimming")));
    struct LayerView surface=observeLayers();
    for(unsigned i=0;!surface.mask && i<180;i++){layerFrames(0,1);surface=observeLayers();}
    printf("Surface snapshot: residents=%u live=%u\n",surface.count,surface.mask);
    if(!surface.mask)return 3;
    layerFrames(1,4);layerFrames(0,20);
    assert(core->busRead16(core,layerBreath)>550);
    checkBedWithFrames(1,layerFrames);
    // The fixed river route reaches a sparse part of the underwater census.
    // Move west toward nearby naturally generated aquatic residents.
    layerFrames(34,48);layerFrames(0,12);
    assert(core->busRead16(core,layerBreath));
    struct LayerView deep=observeLayers();struct LayerKey under={0};uint32_t underGen=0;
    unsigned moved=0,underSlot=3;
    struct ActorView old=actors();
    for(unsigned t=0;t<400 && !moved;t++)
    {
        layerFrames(0,1);deep=observeLayers();
        if(!deep.mask)continue;
        struct ActorView now=actors();
        for(unsigned i=0;i<3;i++)if((deep.mask&old.mask&now.mask&(1u<<i)) && old.generation[i]==now.generation[i]
          && (old.x[i]!=now.x[i] || old.y[i]!=now.y[i]))
        {
            unsigned sprite=spritesAddr+0x44*core->busRead8(core,rosterAddr+28*i+21);
            if(!(core->busRead8(core,sprite+0x3e)&4))
            {
                under=deep.native[i];underGen=deep.generation[i];underSlot=i;moved=1;
                shot("build/atlas-emulator/underwater-wildlife.ppm");
                break;
            }
        }
        old=now;
    }
    uint32_t save=core->busRead32(core,symbol("gSaveBlock1Ptr"));
    int32_t px=(int32_t)(core->busRead16(core,save+0x139c+2*0xfb) | (uint32_t)core->busRead16(core,save+0x139c+2*0xfc)<<16)*20+core->busRead16(core,save);
    int32_t py=(int32_t)(core->busRead16(core,save+0x139c+2*0xfd) | (uint32_t)core->busRead16(core,save+0x139c+2*0xfe)<<16)*20+core->busRead16(core,save+2);
    px=(px%40075000+40075000)%40075000;
    printf("Underwater snapshot: residents=%u mask=%u moved=%u species=%u player=%d,%d\n",deep.count,deep.mask,moved,under.species,px,py);
    if(!moved)
    {
        for(unsigned i=0;i<deep.count;i++)
        {
            uint32_t p=layerRoam+24*i;
            printf("Track %u layer=%u species=%u current=%u,%d home=%u,%d\n",i,deep.resident[i].layer,deep.resident[i].species,
                   core->busRead32(core,p+8),(int32_t)core->busRead32(core,p+12),deep.resident[i].x,(int32_t)deep.resident[i].y);
        }
        shot("build/atlas-emulator/underwater-empty.ppm");
        return 3;
    }
    for(unsigned i=0;i<3;i++)if(surface.mask&(1u<<i))assert(layerFind(&deep,surface.native[i]));
    layerFrames(1,4);layerFrames(0,20);
    assert(!core->busRead16(core,layerBreath));
    checkBedWithFrames(0,layerFrames);
    struct LayerView after=observeLayers();
    for(unsigned i=0;!after.count && i<6;i++){layerFrames(0,1);after=observeLayers();}
    assert(layerFind(&after,under) && !nativeKey(&after,under));
    unsigned returned=0;
    for(unsigned t=0;t<260 && !returned;t++)
    {
        layerFrames(0,1);after=observeLayers();
        for(unsigned i=0;i<3;i++)if(surface.mask&(1u<<i))returned|=!!nativeKey(&after,surface.native[i]);
    }
    printf("Surface return same resident=%u\n",returned);
    if(!returned)return 3;
    layerFrames(1,4);layerFrames(0,20);
    assert(core->busRead16(core,layerBreath)>550);
    checkBedWithFrames(1,layerFrames);
    unsigned redive=0;
    for(unsigned t=0;t<410 && !redive;t++)
    {
        layerFrames(0,1);deep=observeLayers();
        unsigned found=nativeKey(&deep,under);
        if(found)
        {
            assert(found-1!=underSlot || deep.generation[found-1]!=underGen);
            redive=1;shot("build/atlas-emulator/underwater-return.ppm");
        }
    }
    printf("Redive same resident=%u\n",redive);
    if(!redive)return 3;
    // Exercise low air and automatic return while still monitoring every binding.
    unsigned untilAir=0;
    while(core->busRead16(core,layerBreath) && untilAir++<620)layerFrames(0,1);
    assert(!core->busRead16(core,layerBreath) && untilAir<620);
    // Breath clears before the native map redraw and palette transfer finish.
    layerFrames(0,24);
    checkBedWithFrames(0,layerFrames);
    layerFrames(1,4);layerFrames(0,20);
    assert(core->busRead16(core,layerBreath)>550);
    unsigned travel=0;
    while(core->busRead16(core,layerBreath) && travel++<440)layerFrames(18,1);
    assert(!core->busRead16(core,layerBreath) && travel<440);
    layerFrames(0,24);
    checkBedWithFrames(0,layerFrames);
    layerFrames(1,4);layerFrames(0,20);
    assert(!core->busRead16(core,layerBreath));
    printf("Layer attachment observations: %u transient frame-boundary samples, maximum unresolved %u frames\n",incompleteEvents,incompleteMax);
    for(unsigned t=0;incompleteSince && t<6;t++)layerFrames(0,1);
    assert(!incompleteSince);
    printf("Underwater publication observer: %u CPU-step samples, %u stepped display frames total, maximum %u per receipt; %u actual redraws, maximum %u frames\n",layerStepEvents,layerStepDisplayFrames,layerStepMaxFrames,layerTransitionEvents,layerTransitionMaxFrames);
    if(getenv("ATLAS_FINS_PROOF"))finsFinish(1);
    puts("PASS independent underwater birth, same-life movement, layer retention/redive, capped resident ownership and safe ascent");
    return 0;
}

// Production-ROM feeding evidence. Observe exact resident identity and
// genuine depletion, not a hunger drop on admission/replacement.
struct WaterMealView
{
    struct LayerView layer;
    struct { uint32_t x,y; unsigned remaining,layer; } food[16];
    struct { uint32_t x,y,generation; unsigned hunger,live; } resident[50];
    unsigned valid;
};
static uint32_t mealStock,mealOrchard;
static struct WaterMealView previousMeal;
// Keep previous numerical modes; 3 is the new surface-water witness.
static unsigned visibleMeals,detachedMeals,mealSlot,mealMode,surfaceScreenMeals;
static unsigned surfaceSlot;
static uint32_t surfaceX,surfaceY;
static void trInit(void);
static bool wfRead(int x,int y,unsigned *entry,unsigned *semantic);
static bool wfWater(unsigned entry,unsigned semantic);
static bool trWater(unsigned entry);
static unsigned landDietMask(unsigned species)
{
    switch(species)
    {
#define ATLAS_LAND_DIET(name,mask,favorite) case SPECIES_##name: return mask;
#include "../../include/atlas_land_diet.def"
#undef ATLAS_LAND_DIET
    default:return 0;
    }
}
static uint32_t mealX,mealY;
static unsigned dietMask(unsigned species)
{
    switch(species)
    {
    case SPECIES_FINNEON:case SPECIES_LAPRAS:case SPECIES_MAGIKARP:case SPECIES_POLIWAG:case SPECIES_LOTAD:return 3;
    case SPECIES_BARBOACH:case SPECIES_FEEBAS:case SPECIES_MARILL:return 5;
    case SPECIES_TENTACOOL:case SPECIES_HORSEA:case SPECIES_GOLDEEN:case SPECIES_DRATINI:case SPECIES_REMORAID:case SPECIES_CHINCHOU:return 6;
    case SPECIES_WAILMER:case SPECIES_MANTINE:case SPECIES_CLAMPERL:case SPECIES_CLOYSTER:return 2;
    case SPECIES_SHARPEDO:case SPECIES_LANTURN:case SPECIES_RELICANTH:case SPECIES_SPHEAL:case SPECIES_SEEL:case SPECIES_DEWGONG:return 4;
#define ATLAS_WATER_DIET(species, mask, favorite) case SPECIES_##species: return (mask);
#include "../../include/atlas_water_diet_expansion.def"
#undef ATLAS_WATER_DIET
    default:return 0;
    }
}
static void observeMeal(void)
{
    struct WaterMealView now={0};
    now.layer=observeLayers();
    if(incompleteSince)return;
    now.valid=1;
    bool water=mealMode==0 || mealMode==3;
    unsigned targetLayer=mealMode==0?1:0;
    for(unsigned i=0;i<(mealMode==2?16:mealMode==1?6:8);i++)
    {
        uint32_t p=mealStock+12*i;
        now.food[i].x=core->busRead32(core,p);
        now.food[i].y=core->busRead32(core,p+4);
        now.food[i].remaining=core->busRead16(core,p+8);
        now.food[i].layer=water?core->busRead8(core,p+10):0;
        assert(now.food[i].remaining<=900);
        if(now.food[i].remaining)
        {
            assert(now.food[i].x<40075000);
            assert(now.food[i].layer<=1);
            for(unsigned j=0;j<i;j++)assert(!now.food[j].remaining || now.food[j].x!=now.food[i].x
                || now.food[j].y!=now.food[i].y || now.food[j].layer!=now.food[i].layer);
        }
    }
    for(unsigned i=0;i<now.layer.count;i++)
    {
        uint32_t p=layerRoam+24*i;
        now.resident[i].x=core->busRead32(core,p+8);
        now.resident[i].y=core->busRead32(core,p+12);
        now.resident[i].hunger=core->busRead16(core,mealOrchard+192+2*i);
        now.resident[i].live=core->busRead8(core,p+22);
        assert(now.resident[i].hunger<=1201);
        unsigned n=nativeKey(&now.layer,now.layer.resident[i]);
        if(n)now.resident[i].generation=now.layer.generation[n-1];
    }
    if(previousMeal.valid)
    {
        for(unsigned i=0;i<(mealMode==2?16:mealMode==1?6:8);i++)
        {
            unsigned stock=now.food[i].remaining;
            if(stock<295 || now.food[i].layer!=targetLayer
               || (previousMeal.food[i].remaining>5 && previousMeal.food[i].x==now.food[i].x
                && previousMeal.food[i].y==now.food[i].y && previousMeal.food[i].layer==now.food[i].layer))continue;
            if(now.layer.layer!=targetLayer || previousMeal.layer.layer!=now.layer.layer)continue;
            for(unsigned j=0;j<now.layer.count;j++)
            {
                struct LayerKey key=now.layer.resident[j];
                unsigned prior=layerFind(&previousMeal.layer,key);
                if(!prior || key.layer!=now.layer.layer)continue;
                prior--;
                if(previousMeal.resident[prior].hunger<601 || now.resident[j].hunger>5 || !now.resident[j].hunger)continue;
                int x=(int)now.resident[j].x-(int)now.food[i].x;
                if(x>20037500)x-=40075000;
                if(x<-20037500)x+=40075000;
                int y=(int32_t)now.resident[j].y-(int32_t)now.food[i].y;
                if(abs(x)+abs(y)>1)continue;
                unsigned kind=mealMode==2 ? (stock>550 && stock<=600?1:0) :
                    stock>850?4:stock>550?(water?1:2):stock>250&&stock<=300&&water?2:0;
                assert(kind && ((water?dietMask(key.species):landDietMask(key.species))&kind));
                if(mealMode==3)
                {
                    unsigned entry,semantic;
                    assert(kind<=2 && wfRead(now.food[i].x,now.food[i].y,&entry,&semantic));
                    assert(trWater(entry) && (semantic&3) && ((semantic&3)!=2 || wfWater(entry,semantic)));
                }
                if(!water)
                {
                    int lx=(int32_t)now.food[i].x-(int32_t)core->busRead32(core,symbol("sMapX"));
                    if(lx>20037500)lx-=40075000;if(lx<-20037500)lx+=40075000;
                    int ly=(int32_t)now.food[i].y-(int32_t)core->busRead32(core,symbol("sMapY"));
                    assert(lx>=0 && lx<35 && ly>=0 && ly<34);
                    unsigned tile=core->busRead16(core,core->busRead32(core,layerMap+8)+2*(ly*35+lx));
                    unsigned id=tile&1023;
                    assert(!(tile&0xC00));
                    if(mealMode==1)assert(id==13||id==367||id==368||id==900||id==223);
                    else assert((id>=378&&id<=381)||(id>=1022&&id<=1023));
                }
                if(now.resident[j].live && previousMeal.resident[prior].live &&
                   now.resident[j].generation && now.resident[j].generation==previousMeal.resident[prior].generation)
                {
                    visibleMeals++;
                    printf("NATIVE MEAL species=%u generation=%u birth=%u,%d stock=%u hunger=%u->%u\n",key.species,now.resident[j].generation,key.x,(int32_t)key.y,stock,previousMeal.resident[prior].hunger,now.resident[j].hunger);
                    mealSlot=i;mealX=now.food[i].x;mealY=now.food[i].y;
                    if(getenv("ATLAS_FOOD_RECEIPTS") || mealMode==3)
                    {
                        unsigned matches=0,onScreen=0;
                        for(unsigned j=0;j<64;j++)
                        {
                            uint32_t sprite=spritesAddr+0x44*j;
                            if(!(core->busRead8(core,sprite+0x3e)&1)
                               || core->busRead32(core,sprite+0x1c)!=(symbol("SpriteCB_AtlasFood")|1))continue;
                            unsigned code=core->busRead16(core,sprite+0x2e),slot=code&255,kind=code>>8;
                            uint32_t sourceX=core->busRead16(core,sprite+0x36)|((uint32_t)core->busRead16(core,sprite+0x38)<<16);
                            uint32_t sourceY=core->busRead16(core,sprite+0x3a)|((uint32_t)core->busRead16(core,sprite+0x3c)<<16);
                            if(slot<3 && (now.layer.mask&(1u<<slot)) && layerEqual(now.layer.native[slot],key)
                              && core->busRead32(core,sprite+0x30)==now.layer.generation[slot]
                              && sourceX==mealX && sourceY==mealY
                              && (mealMode==3 ? kind==5 : mealMode==0 ? kind==3 : mealMode==2 ? kind==0 : kind==1||kind==2))
                            {
                                matches++;
                                unsigned obj=objectsAddr+36*core->busRead8(core,rosterAddr+28*slot+20);
                                unsigned player=objectsAddr+36*core->busRead8(core,symbol("gPlayerAvatar")+5);
                                int sx=(int16_t)core->busRead16(core,obj+16)-(int16_t)core->busRead16(core,player+16);
                                int sy=(int16_t)core->busRead16(core,obj+18)-(int16_t)core->busRead16(core,player+18);
                                if(!(core->busRead8(core,sprite+0x3e)&4)&&abs(sx)<=5&&abs(sy)<=3)onScreen++;
                            }
                        }
                        if(mealMode==3)
                        {
                            assert(matches<=1);
                            if(onScreen)
                            {
                                if(!surfaceScreenMeals)
                                {
                                    surfaceSlot=i;surfaceX=mealX;surfaceY=mealY;
                                    shot("build/atlas-emulator/surface-food-visible.ppm");
                                }
                                surfaceScreenMeals++;
                                puts("PASS surface meal: matching on-screen aquatic OBJ cue, exact life/source/layer");
                            }
                        }
                        else
                        {
                            assert(matches==1);
                            printf("PASS ordinary meal and OBJ receipt share exact life, layer, source and resource kind\n");
                        }
                    }
                    if(mealMode!=3)shot(mealMode==1?"build/atlas-emulator/land-food-visible.ppm":mealMode==2?"build/atlas-emulator/berry-visible.ppm":"build/atlas-emulator/water-food-visible.ppm");
                }
                else if(!now.resident[j].live && !previousMeal.resident[prior].live)
                {
                    detachedMeals++;
                    printf("DETACHED MEAL species=%u birth=%u,%d stock=%u hunger=%u->%u\n",key.species,key.x,(int32_t)key.y,stock,previousMeal.resident[prior].hunger,now.resident[j].hunger);
                }
            }
        }
    }
    previousMeal=now;
}
static void mealFrames(unsigned key,unsigned count)
{
    unsigned stop=elapsedFrames+count;
    while(elapsedFrames<stop){frames(key,1);observeMeal();}

}
static int waterFoodTour(void)
{
    // Use the same bounded, read-only publication barrier as the dive
    // tour: a true full-layer redraw is not an ordinary five-frame stall.
    coherentUnderwaterTour=TRUE;layerBedVisibility=symbol("sBedVisible");
    layerRoam=symbol("sRoam");layerAttached=symbol("sAttached");layerBreath=symbol("sBreath");
    layerFault=symbol("sLayerFault");layerMap=symbol("gBackupMapLayout");layerUpdating=symbol("sWildlifeUpdating");layerCamera=symbol("sAtlasCameraUpdating");
    mealStock=symbol("sWaterFood");mealOrchard=symbol("sOrchard");
    if(getenv("ATLAS_SURFACE_FOOD_PROOF")){mealMode=3;trInit();}
    mealFrames(0,240);mealFrames(34,100);mealFrames(130,140);mealFrames(34,130);mealFrames(0,60);
    assert(core->busRead8(core,symbol("sSwimming")));
    if(mealMode==3)
    {
        // Real inputs only; remain at surface, observe actual renewable
        // stock and same-generation residents rather than injecting hunger.
        const unsigned moves[]={16,32,64,128,16,64};
        for(unsigned batch=0;batch<6 && !surfaceScreenMeals;batch++)
        {
            for(unsigned t=0;t<1200 && !surfaceScreenMeals;t++)mealFrames(0,1);
            if(!surfaceScreenMeals)mealFrames(moves[batch],48);
        }
        printf("Surface meals native=%u detached=%u on-screen receipt=%u frame=%u\n",
               visibleMeals,detachedMeals,surfaceScreenMeals,elapsedFrames);
        if(!surfaceScreenMeals)return 3;
        uint32_t site=mealStock+12*surfaceSlot;
        unsigned remaining=core->busRead16(core,site+8);
        // Preserve the first visible meal's actual identity. It is either
        // renewed already during subsequent ordinary input, or can now be
        // watched without moving, diving or accelerating the game clock.
        if(!remaining || core->busRead32(core,site)!=surfaceX
         || core->busRead32(core,site+4)!=surfaceY || core->busRead8(core,site+10)!=0)
        {puts("Surface food witness already renewed during route; no measured remaining interval");return 0;}
        unsigned wait=0;
        while(core->busRead16(core,site+8) && core->busRead32(core,site)==surfaceX
          && core->busRead32(core,site+4)==surfaceY && core->busRead8(core,site+10)==0 && wait<900)
        {mealFrames(0,1);wait++;}
        assert(wait<900);
        printf("PASS surface resource renewed after %u actual field frames (%u remaining at start)\n",wait,remaining);
        return 0;
    }
    mealFrames(1,4);mealFrames(0,20);
    assert(core->busRead16(core,layerBreath)>550);
    mealFrames(34,48);mealFrames(0,12);
    assert(core->busRead16(core,layerBreath));
    for(unsigned dive=0;dive<5 && !visibleMeals;dive++)
    {
        // Permit real decisions for the full safe breath window.
        for(unsigned t=0;t<480 && core->busRead16(core,layerBreath) && !visibleMeals;t++)mealFrames(0,1);
        if(visibleMeals)break;
        if(core->busRead16(core,layerBreath)){mealFrames(1,4);mealFrames(0,24);}
        assert(!core->busRead16(core,layerBreath));
        mealFrames(0,90);
        mealFrames(1,4);mealFrames(0,24);
        assert(core->busRead16(core,layerBreath)>500);
    }
    printf("Water meals visible=%u detached=%u\n",visibleMeals,detachedMeals);
    if(!visibleMeals)return 3;
    if(core->busRead16(core,layerBreath)){mealFrames(1,4);mealFrames(0,24);}
    assert(!core->busRead16(core,layerBreath));
    uint32_t site=mealStock+12*mealSlot;
    unsigned remaining=core->busRead16(core,site+8);
    assert(remaining && core->busRead32(core,site)==mealX && core->busRead32(core,site+4)==mealY
           && core->busRead8(core,site+10)==1);
    unsigned wait=0;
    // A renewed slot can immediately be allocated to a different layer
    // or coordinate; that does not resurrect an old depletion record.
    while(core->busRead16(core,site+8) && core->busRead32(core,site)==mealX
      && core->busRead32(core,site+4)==mealY && core->busRead8(core,site+10)==1 && wait<1000)
    {mealFrames(0,1);wait++;}
    assert(wait<1000);
    printf("Resource retained after rising, then regenerated after %u display frames (remaining=%u)\n",wait,remaining);
    puts("PASS naturally spawned native fish ate a renewable underwater resource, exact birth and binding retained");

    return 0;
}

// Use the existing in-game geographic inspector if the opening region
// does not supply a qualifying natural food event.
static void foodGeo(unsigned type)
{
    uint32_t main=symbol("gMain"),geo=symbol("GeoMenu_Run"),choice=symbol("sGeoChoice");
    uint32_t cursor=symbol("sStartMenuCursorPos"),status=symbol("gAtlasGeoStatus");
    memset(&previousMeal,0,sizeof(previousMeal));
    frames(0,32);settle();press(8);
    for(unsigned i=0;core->busRead8(core,cursor)!=3 && i<8;i++)press(128);
    assert(core->busRead8(core,cursor)==3);press(1);
    for(unsigned i=0;i<120 && core->busRead32(core,main+4)!=(geo|1);i++)frames(0,1);
    assert(core->busRead32(core,main+4)==(geo|1));
    for(unsigned i=0;core->busRead8(core,choice)!=type && i<64;i++)
        press(core->busRead8(core,choice)<type?128:64);
    assert(core->busRead8(core,choice)==type);press(1);
    for(unsigned retry=0;retry<3;retry++)
    {
        unsigned waited=0;
        while(core->busRead32(core,main+4)==(geo|1) && core->busRead8(core,status)<2 && waited++<6000)frames(0,1);
        assert(waited<6000);
        if(core->busRead8(core,status)!=2 || retry==2)break;
        frames(0,30);press(1);
    }
    if(core->busRead8(core,status)==2)
    {
        printf("NOTE no geographic food destination for type=%u\n",type);
        frames(0,30);press(2);settle();
    }
    else
    {
        assert(core->busRead8(core,status)==1);settle();frames(0,60);
        printf("Natural geographic inspection type=%u\n",type);
    }
    memset(&previousMeal,0,sizeof(previousMeal));
}

// Take a bounded natural key-driven walk and pause for real wildlife
// decisions. A missing meal is unobserved, never a passing fixture.
static int landFoodTour(unsigned berry)
{
    mealMode=berry?2:1;
    layerRoam=symbol("sRoam");layerAttached=symbol("sAttached");layerBreath=symbol("sBreath");
    layerFault=symbol("sLayerFault");layerMap=symbol("gBackupMapLayout");
    layerUpdating=symbol("sWildlifeUpdating");layerCamera=symbol("sAtlasCameraUpdating");
    mealOrchard=symbol("sOrchard");mealStock=berry?mealOrchard:symbol("sLandFood");
    unsigned savePointer=symbol("gSaveBlock1Ptr");
    mealFrames(0,180);
    static const unsigned dirs[]={16,128,32,64,16,64,32,128};
    /* The old two-grove circuit can yield only offscreen meals, even on
     * unmodified master. If it does, actually visit further vegetated
     * habitats and wait. Never count detached hunger as a native meal. */
    for(unsigned batch=0;batch<(berry?28u:100u) && !visibleMeals;batch++)
    {
        static const unsigned habitat[]={12,15,44,17,33,12,49,17,34};
        if(!berry && batch>=28 && !((batch-28)%8))foodGeo(habitat[(batch-28)/8]);
        if(batch==8)foodGeo(berry?36:17);
        if(batch==18)foodGeo(berry?37:17);
        uint32_t before=core->busRead32(core,core->busRead32(core,savePointer));
        mealFrames(dirs[batch%8],120);
        mealFrames(0,180);
        uint32_t after=core->busRead32(core,core->busRead32(core,savePointer));
        if(before==after)mealFrames(dirs[(batch+1)%8],65);
        if(batch%4==0)printf("Land search batch=%u residents=%u native=%u visible meals=%u detached=%u\n",batch,previousMeal.layer.count,previousMeal.layer.mask,visibleMeals,detachedMeals);
    }
    printf("Land %s meals visible=%u detached=%u\n",berry?"berry":"alternative",visibleMeals,detachedMeals);
    if(!visibleMeals)return 3;
    shot(berry?"build/atlas-emulator/berry-fed.ppm":"build/atlas-emulator/land-food-fed.ppm");
    puts("PASS naturally spawned native land wildlife consumed a verified food site with unchanged identity and reduced hunger");
    return 0;
}

// Read-only observer of native rivalry decisions and accepted walks.
// Exact actor generation and the actual tile displacement must corroborate
// receipt identity/direction; no actor creation or memory mutation.
static uint32_t rivalryAddr,rivalryMapX,rivalryMapY;
static unsigned seenApproach,seenEscape,observedPending,observedAccepted,detailCount,escapeOnly;
static bool coastRivalry,warningTour,warningFixture,prideFixture,warningResponseFixture;
static uint32_t warningCalls,warningRelations,warningBrains,warningEmote;
static unsigned warningSent,warningAddressed,warningHeard;
static bool rivalryDone(void){return warningTour ? warningHeard!=0 : seenEscape && (escapeOnly || seenApproach);}
struct HuntPrevious
{
    uint32_t owner,target;
    unsigned targetSlot,mode,direction;
    int x,y,peerX,peerY;
    unsigned pending,counted;
};
static struct HuntPrevious huntPrevious[3];
static unsigned rivalryPair(unsigned challenger,unsigned opponent)
{
    if(coastRivalry && challenger!=SPECIES_CRAWDAUNT)return 0;
#define ATLAS_RIVALRY_PAIR(a,b) if(challenger==SPECIES_##a && opponent==SPECIES_##b)return 1;
#include "../../include/atlas_rivalry_pairs.def"
#undef ATLAS_RIVALRY_PAIR
    return 0;
}
static int huntX(int coord)
{
    int x=(int32_t)core->busRead32(core,rivalryMapX)+coord;
    return (x%40075000+40075000)%40075000;
}
static int huntY(int coord){return (int32_t)core->busRead32(core,rivalryMapY)+coord;}
static int huntDelta(int x,int y)
{
    int d=x-y;
    if(d>20037500)d-=40075000;
    if(d<-20037500)d+=40075000;
    return d;
}
static void observeRivalry(void)
{
    struct LayerView layer=observeLayers();
    if(incompleteSince)return;
    struct ActorView v=actors();
    static const int xs[]={0,0,0,-1,1},ys[]={0,1,-1,0,0};
    for(unsigned i=0;i<3;i++)
    {
        uint32_t p=rivalryAddr+12*i;
        unsigned target=core->busRead8(core,p+8),mode=core->busRead8(core,p+9);
        unsigned dir=core->busRead8(core,p+10),accepted=core->busRead8(core,p+11);
        uint32_t ownerGen=core->busRead32(core,p),targetGen=core->busRead32(core,p+4);
        struct HuntPrevious *h=&huntPrevious[i];
        if(!mode){*h=(struct HuntPrevious){0};continue;}
        if(target>=3 || target==i || mode>2 || dir<1 || dir>4 || accepted>3
          || !(v.mask&(1u<<i)) || !(v.mask&(1u<<target)) || v.generation[i]!=ownerGen
          || v.generation[target]!=targetGen)continue;
        if(mode==2?!rivalryPair(layer.native[i].species,layer.native[target].species)
                  :!rivalryPair(layer.native[target].species,layer.native[i].species))continue;
        int x=huntX(v.x[i]),y=huntY(v.y[i]),peerX=huntX(v.x[target]),peerY=huntY(v.y[target]);
        if(accepted==1)
        {
            if(!h->pending || h->owner!=ownerGen || h->target!=targetGen || h->mode!=mode){observedPending++;if(observedPending<12)printf("Rivalry pending mode=%u owner=%u target=%u dir=%u\n",mode,layer.native[i].species,layer.native[target].species,dir);}
            *h=(struct HuntPrevious){ownerGen,targetGen,target,mode,dir,x,y,peerX,peerY,1,0};
            continue;
        }
        if(accepted!=3)continue;
        if(!h->counted && observedAccepted<12){observedAccepted++;printf("Rivalry accepted mode=%u owner=%u target=%u dir=%u\n",mode,layer.native[i].species,layer.native[target].species,dir);}
        if(h->counted && h->owner==ownerGen && h->target==targetGen && h->mode==mode && h->direction==dir)continue;
        unsigned objectId=core->busRead8(core,rosterAddr+28*i+20);
        uint32_t object=objectsAddr+36*objectId;
        int priorX=huntX(core->busRead16(core,object+0x14)),priorY=huntY(core->busRead16(core,object+0x16));
        if(h->pending && h->owner==ownerGen && h->target==targetGen && h->mode==mode && h->direction==dir)
        {priorX=h->x;priorY=h->y;peerX=h->peerX;peerY=h->peerY;}
        if(huntDelta(x,priorX)!=xs[dir] || y-priorY!=ys[dir])continue;
        int before=abs(huntDelta(peerX,priorX))+abs(peerY-priorY);
        int after=abs(huntDelta(peerX,x))+abs(peerY-y);
        if(!(mode==2 ? before>2 && after>=2 && after<before : after>before))continue;
        unsigned sprite=spritesAddr+0x44*core->busRead8(core,rosterAddr+28*i+21);
        unsigned otherSprite=spritesAddr+0x44*core->busRead8(core,rosterAddr+28*target+21);
        if((core->busRead8(core,sprite+0x3e)|core->busRead8(core,otherSprite+0x3e))&4)continue;
        printf("NATIVE %s owner=%u target=%u generations=%u,%u direction=%u distance=%d->%d plan=%u appetite=%u\n",
              mode==2?"APPROACH":"ESCAPE",layer.native[i].species,layer.native[target].species,
              ownerGen,targetGen,dir,before,after,h->pending,core->busRead16(core,symbol("sForage")+8*i));
        if(mode==2){seenApproach++;shot("build/atlas-emulator/rivalry-approach.ppm");}
        else{seenEscape++;shot("build/atlas-emulator/rivalry-escape.ppm");}
        *h=(struct HuntPrevious){.owner=ownerGen,.target=targetGen,.mode=mode,.direction=dir,.counted=1};
    }
}
// Observe a complete voice generation and its pending audience before the
// listener consumes it, followed by a stationary, correctly oriented alert.
struct WarningSeen
{
    uint32_t caller,listener;
    unsigned remaining,face,intentDir,intentBits;
    int x,y;
};
static struct WarningSeen warningPrev[3][3];
static unsigned warningLast[3],warningLastGen[3],warningValidated[3];
static unsigned actorDirection(unsigned i)
{
    uint32_t a=objectsAddr+36*core->busRead8(core,rosterAddr+28*i+20);
    return core->busRead8(core,a+0x18)&15;
}
static unsigned towards(int dx,int dy)
{
    return abs(dx)>abs(dy)?(dx<0?3:4):dy?(dy<0?2:1):dx?(dx<0?3:4):0;
}
static void observeWarning(void)
{
    struct LayerView l=observeLayers();
    if(incompleteSince){memset(warningPrev,0,sizeof warningPrev);memset(warningValidated,0,sizeof warningValidated);return;}
    struct ActorView v=actors();
    for(unsigned i=0;i<3;i++)
    {
        uint32_t p=warningCalls+8*i;
        uint32_t gen=core->busRead32(core,p);
        unsigned kind=core->busRead8(core,p+6),remaining=core->busRead8(core,p+7);
        unsigned audience=core->busRead8(core,p+4);
        if(kind==6 && remaining)
        {
            if(!(v.mask&(1u<<i))||v.generation[i]!=gen){warningValidated[i]=0;continue;}
            assert(remaining<=36 && !(audience&(1u<<i)));
            // Fresh native voice, corroborated by its accepted escape receipt.
            uint32_t r=rivalryAddr+12*i;
            unsigned target=core->busRead8(core,r+8);
            unsigned fresh=gen!=warningLastGen[i]||remaining>warningLast[i];
            if(fresh)warningValidated[i]=0;
            if(fresh && target<3 && target!=i && (v.mask&(1u<<target)) &&
                v.generation[target]==core->busRead32(core,r+4) &&
                rivalryPair(l.native[target].species,l.native[i].species) &&
                l.native[target].layer==l.native[i].layer &&
                core->busRead32(core,r)==gen && core->busRead8(core,r+9)==1 && core->busRead8(core,r+11)>=2 && core->busRead8(core,r+11)<=3)
            {
                warningSent++;warningValidated[i]=1;
                if(audience)warningAddressed++;
                printf("NATIVE rival warning emitted species=%u generation=%u lifetime=%u audience=%u\n",l.native[i].species,gen,remaining,audience);
                if(warningSent==1)shot("build/atlas-emulator/rival-warning-emitted.ppm");
            }
            for(unsigned j=0;j<3;j++)
            {
                struct WarningSeen *h=&warningPrev[i][j];
                unsigned live=(v.mask&(1u<<j))&&core->busRead32(core,warningCalls+8*j)==v.generation[j];
                unsigned calm=core->busRead8(core,warningRelations+4*(3*j+i));
                unsigned reverse=core->busRead8(core,warningRelations+4*(3*i+j));
                unsigned wary=core->busRead8(core,warningRelations+4*(3*j+i)+2)|
                    core->busRead8(core,warningRelations+4*(3*i+j)+2);
                int dx=huntDelta(huntX(v.x[i]),huntX(v.x[j])),dy=huntY(v.y[i])-huntY(v.y[j]);
                unsigned compatible=live && l.native[i].layer==l.native[j].layer &&
                    layerFish(l.native[i].species)==layerFish(l.native[j].species) && calm>=10 && reverse>=10 && !wary;
                uint32_t brain=warningBrains+28*j;
                unsigned intentDir=core->busRead8(core,brain+26),intentBits=core->busRead8(core,brain+27);
                unsigned direction=towards(dx,dy);
                if(warningValidated[i] && fresh && live && (audience&(1u<<j)))
                {
                    printf("NATIVE pending warning caller slot=%u species=%u gen=%u listener slot=%u species=%u gen=%u reciprocal calm=%u,%u wary=%u layer=%u distance=%d\n",
                           i,l.native[i].species,gen,j,l.native[j].species,v.generation[j],calm,reverse,wary,l.native[j].layer,abs(dx)+abs(dy));
                }
                if(warningValidated[i] && live && h->caller==gen && h->listener==v.generation[j] &&
                   !(audience&(1u<<j)) && remaining<=h->remaining)
                {
                    printf("NATIVE audience bit cleared caller=%u listener=%u gen=%u,%u remaining=%u calm=%u,%u wary=%u distance=%d stationary=%u face=%u->%u desired=%u intent=%u/%u->%u/%u fear=%u sight=%u noise=%u\n",
                           l.native[i].species,l.native[j].species,gen,v.generation[j],remaining,calm,reverse,wary,abs(dx)+abs(dy),
                           h->x==huntX(v.x[j]) && h->y==huntY(v.y[j]),h->face,actorDirection(j),direction,h->intentDir,h->intentBits,intentDir,intentBits,
                           core->busRead8(core,brain+22),core->busRead8(core,brain+21),core->busRead8(core,brain+20));
                }
                if(warningValidated[i] && live && h->caller==gen && h->listener==v.generation[j] &&
                    !(audience&(1u<<j)) && remaining<=h->remaining &&
                    compatible && abs(dx)+abs(dy)<=5 && direction &&
                    h->x==huntX(v.x[j]) && h->y==huntY(v.y[j]))
                {
                    unsigned curious=0;
                    for(unsigned n=0;n<64;n++)
                    {
                        uint32_t sprite=spritesAddr+0x44*n;
                        if((core->busRead8(core,sprite+0x3e)&1) &&
                            (core->busRead32(core,sprite+0x1c)&~1u)==warningEmote &&
                            core->busRead16(core,sprite+0x2e)==j &&
                            core->busRead32(core,sprite+0x30)==v.generation[j] &&
                            core->busRead8(core,sprite+0x2a)==8)curious=1;
                    }
                    if(!core->busRead8(core,brain+22) &&
                       ((actorDirection(j)==direction && h->face!=direction) ||
                        (intentDir==direction && (intentBits&31)==8 &&
                         (h->intentDir!=intentDir || h->intentBits!=intentBits))))
                    {
                        warningHeard++;
                        printf("NATIVE rival warning heard speaker=%u listener=%u generations=%u,%u remaining=%u layer=%u distance=%d mutual familiarity=%u,%u curiosity emote=%u\n",
                               l.native[i].species,l.native[j].species,gen,v.generation[j],remaining,l.native[i].layer,abs(dx)+abs(dy),calm,reverse,curious);
                        shot("build/atlas-emulator/rival-warning-heard.ppm");
                    }
                }
                if(warningValidated[i] && compatible && (audience&(1u<<j)) && direction && abs(dx)+abs(dy)<=5)
                    *h=(struct WarningSeen){gen,v.generation[j],remaining,actorDirection(j),intentDir,intentBits,huntX(v.x[j]),huntY(v.y[j])};
                else *h=(struct WarningSeen){0};
            }
        }
        else
        {
            if(warningValidated[i] && warningLast[i])
                printf("NATIVE warning expired/replaced caller=%u generation=%u previous lifetime=%u audience now=%u kind=%u\n",i,warningLastGen[i],warningLast[i],audience,kind);
            memset(warningPrev[i],0,sizeof warningPrev[i]);warningValidated[i]=0;
        }
        warningLast[i]=kind==6?remaining:0;warningLastGen[i]=gen;
    }
}
static void detailPair(void)
{
    if(detailCount>=20 || elapsedFrames%120)return;
    struct LayerView l=observeLayers();
    if(incompleteSince)return;
    struct ActorView v=actors();
    for(unsigned i=0;i<3;i++)for(unsigned j=0;j<3;j++)
    {
        if(i==j || !(l.mask&(1u<<i)) || !(l.mask&(1u<<j)) || !rivalryPair(l.native[i].species,l.native[j].species))continue;
        uint32_t a=objectsAddr+36*core->busRead8(core,rosterAddr+28*i+20);
        uint32_t b=objectsAddr+36*core->busRead8(core,rosterAddr+28*j+20);
        uint32_t brain=symbol("sWild")+28*i,forage=symbol("sForage");
        printf("Pair observation: distance=%u challenger=%u(%u,%u) face=%u hunger=%u rest=%u fear=%u opponent=%u(%u,%u) face=%u\n",
              abs((int)v.x[i]-v.x[j])+abs((int)v.y[i]-v.y[j]),l.native[i].species,v.x[i],v.y[i],
              core->busRead8(core,a+0x18)&15,core->busRead16(core,forage+8*i),
              core->busRead8(core,brain+24),core->busRead8(core,brain+22),l.native[j].species,v.x[j],v.y[j],
              core->busRead8(core,b+0x18)&15);
        detailCount++;
    }
}
#include "emulator_warning.inc"

static void huntFrames(unsigned key,unsigned count)
{
    for(unsigned n=0;n<count && (!warningTour || !rivalryDone());n++){frames(key,1);observeRivalry();if(warningTour)observeWarning();if(warningResponseFixture)warningControlledAttempt();detailPair();}
}
static unsigned localRivalPair(void)
{
    struct LayerView l=observeLayers();
    if(incompleteSince)return 0;
    for(unsigned i=0;i<3;i++)for(unsigned j=0;j<3;j++)
        if(i!=j && (l.mask&(1u<<i)) && (l.mask&(1u<<j)) && rivalryPair(l.native[i].species,l.native[j].species))return 1;
    return 0;
}
// Route to a naturally forecast birth neighborhood with real keys. BFS
// only examines the current map's passable cells; no teleport to arbitrary
// coordinates or memory writes.
static unsigned huntRouteKey(uint32_t save,int targetX,int targetY)
{
    uint32_t map=core->busRead32(core,layerMap+8);
    int x=(int16_t)core->busRead16(core,save)+7,y=(int16_t)core->busRead16(core,save+2)+7;
    if(x<0||x>=35||y<0||y>=34)return 0;
    int start=y*35+x,q[1190],parent[1190],head=0,tail=0,best=start;
    unsigned keys[1190];
    int bestDist=abs(huntDelta(huntX(x),targetX))+abs(huntY(y)-targetY);
    for(unsigned i=0;i<1190;i++)parent[i]=-1;
    q[tail++]=start;parent[start]=start;
    static const int dx[]={1,-1,0,0},dy[]={0,0,1,-1};
    static const unsigned direction[]={16,32,128,64};
    while(head<tail)
    {
        int at=q[head++],cx=at%35,cy=at/35;
        int dist=abs(huntDelta(huntX(cx),targetX))+abs(huntY(cy)-targetY);
        if(dist<bestDist){bestDist=dist;best=at;}
        for(unsigned d=0;d<4;d++)
        {
            int nx=cx+dx[d],ny=cy+dy[d],next=ny*35+nx;
            if(nx<0||nx>=35||ny<0||ny>=34||parent[next]>=0)continue;
            unsigned entry=core->busRead16(core,map+2*next),from=core->busRead16(core,map+2*at);
            if((entry&0xc00) || ((entry>>12)&&(from>>12)&&(entry>>12)!=(from>>12)))continue;
            // The first step must not collide with a native actor.
            if(at==start)
            {
                struct ActorView av=actors();unsigned blocked=0;
                for(unsigned k=0;k<3;k++)if((av.mask&(1u<<k)) && av.x[k]==nx && av.y[k]==ny)blocked=1;
                if(blocked)continue;
            }
            parent[next]=at;keys[next]=direction[d];q[tail++]=next;
        }
    }
    if(best==start)return 0;
    while(parent[best]!=start)best=parent[best];
    return keys[best];
}
static void huntApproach(uint32_t savePointer,int targetX,int targetY)
{
    unsigned stalled=0;
    for(unsigned step=0;step<300 && !rivalryDone();step++)
    {
        uint32_t save=core->busRead32(core,savePointer);
        int x=huntX((int16_t)core->busRead16(core,save)+7),y=huntY((int16_t)core->busRead16(core,save+2)+7);
        int dist=abs(huntDelta(x,targetX))+abs(y-targetY);
        if(step%20==0)printf("Natural route player=%d,%d goal=%d,%d distance=%d\n",x,y,targetX,targetY,dist);
        if(dist<=1){huntFrames(0,1800);break;}
        unsigned key=huntRouteKey(save,targetX,targetY);
        if(!key){printf("Natural route blocked at %d,%d\n",x,y);break;}
        huntFrames((!escapeOnly && (dist<=20 || localRivalPair())) ? key : key|2,8);huntFrames(0,24);
        save=core->busRead32(core,savePointer);
        int nx=huntX((int16_t)core->busRead16(core,save)+7),ny=huntY((int16_t)core->busRead16(core,save+2)+7);
        if(x==nx&&y==ny){if(++stalled>10)break;}else stalled=0;
        if(localRivalPair())huntFrames(0,120);
    }
}

static int rivalryTour(bool escape,bool coast)
{
    escapeOnly=escape;coastRivalry=coast;
    layerRoam=symbol("sRoam");layerAttached=symbol("sAttached");layerBreath=symbol("sBreath");
    layerFault=symbol("sLayerFault");layerMap=symbol("gBackupMapLayout");
    layerUpdating=symbol("sWildlifeUpdating");layerCamera=symbol("sAtlasCameraUpdating");
    rivalryAddr=symbol("sRivalry");rivalryMapX=symbol("sMapX");rivalryMapY=symbol("sMapY");
    if(warningTour)
    {
        warningCalls=symbol("sCalls");warningRelations=symbol("sRelations");
        warningBrains=symbol("sWild");warningEmote=symbol("SpriteCB_AtlasEmote");
    }
    unsigned savePointer=symbol("gSaveBlock1Ptr"),pairs=0,dir=16,challengers=0,opponents=0;
    unsigned char speciesSeen[2048]={0};
    static const unsigned turns[]={64,128,32,64,16,128,128,16};
    huntFrames(0,180);
    if(warningFixture)
    {
        if(core->busRead32(core,symbol("gAtlasWorldSeed"))!=1704718496)return 3;
        // Two source-only dry spawn forecasts. A bird and peaceful Hoppip
        // begin within three tiles, challenger five to eight away. Only
        // actual native events after normal movement are evidence.
        foodGeo(36);memset(huntPrevious,0,sizeof huntPrevious);
        memset(warningPrev,0,sizeof warningPrev);memset(warningValidated,0,sizeof warningValidated);memset(warningLast,0,sizeof warningLast);
        huntApproach(savePointer,11271020,2340891);
        if(!rivalryDone())huntFrames(0,2400);
        if(!rivalryDone())huntApproach(savePointer,11271038,2340834);
        if(!rivalryDone())huntFrames(0,2400);
        printf("Controlled rival warnings emitted=%u addressed=%u received with stationary attention=%u\n",warningSent,warningAddressed,warningHeard);
        if(!warningHeard)return 3;
        puts("PASS controlled habitat-only native familiar recipient consumed an exact-generation rival warning and directed its attention to the caller");return 0;
    }
    if(coastRivalry)
    {
        // Source-derived fixture forecasts; only real GEO inspection and normal
        // movement keys are used. Native admission, sight and actual movement
        // must independently corroborate the forecast.
        if(core->busRead32(core,symbol("gAtlasWorldSeed"))!=1704718496)return 3;
        static const int goals[3][2]={{24510876,1063929},{33678622,1064076},{634085,1489555}};
        for(unsigned visit=0;visit<3 && !rivalryDone();visit++)
        {
            foodGeo(4);memset(huntPrevious,0,sizeof huntPrevious);
            huntApproach(savePointer,goals[visit][0],goals[visit][1]);
            if(!rivalryDone())huntFrames(0,1400);
            struct LayerView scene=observeLayers();
            for(unsigned i=0;i<3;i++)if(scene.mask&(1u<<i))
                printf("Coast visit=%u visible resident species=%u generation=%u\n",visit,scene.native[i].species,scene.generation[i]);
        }
        printf("Coastal rivalry approaches=%u escapes=%u\n",seenApproach,seenEscape);
        if(!rivalryDone())return 3;
        puts("PASS natural Crawdaunt territorial approach and escape, exact live generations");
        return 0;
    }
    if(core->busRead32(core,symbol("gAtlasWorldSeed"))==1704718496)
    {
        // Exact previously verified bloom entry route. A source-only
        // deterministic terrain/candidate survey forecast the nearby native
        // Poochyena/Buneary birth sites at (11271027,2340894)/(11271026,2340896).
        static const unsigned route[]={16,128,32,64,16,64,32,128};
        for(unsigned batch=0;batch<8;batch++)
        {
            uint32_t before=core->busRead32(core,core->busRead32(core,savePointer));
            huntFrames(route[batch],120);huntFrames(0,180);
            uint32_t after=core->busRead32(core,core->busRead32(core,savePointer));
            if(before==after)huntFrames(route[(batch+1)%8],65);
        }
        foodGeo(36);
        memset(huntPrevious,0,sizeof huntPrevious);
        memset(warningPrev,0,sizeof warningPrev);memset(warningValidated,0,sizeof warningValidated);memset(warningLast,0,sizeof warningLast);
        huntApproach(savePointer,11271031,2340893);
        // Observe from the west side, away from the challenger’s forward view.
        if(localRivalPair() && !rivalryDone())huntApproach(savePointer,11271022,2340893);
        if(!escapeOnly && !seenApproach)
        {
            // Same real selector, separate nearby naturally forecast hungry
            // challenger born at (11271045,2340856) ; opponent forecast within four.
            // Approach from the north without artificial actor or hunger changes.
            huntApproach(savePointer,11271050,2340852);
        }
        struct LayerView there=observeLayers();
        for(unsigned i=0;i<there.count;i++)
        {
            uint32_t t=layerRoam+24*i;
            struct LayerKey k=there.resident[i];
            if (k.species==SPECIES_POOCHYENA||k.species==SPECIES_RATTATA||k.species==SPECIES_SENTRET||k.species==SPECIES_BUNEARY)
                printf("Resident species=%u birth=%u,%d current=%u,%d live=%u\n",k.species,k.x,(int32_t)k.y,
                       core->busRead32(core,t+8),(int32_t)core->busRead32(core,t+12),core->busRead8(core,t+22));
        }
        for(unsigned i=0;i<3;i++)if(there.mask&(1u<<i))printf("Current native species=%u generation=%u\n",there.native[i].species,there.generation[i]);
    }
    for(unsigned batch=0;batch<20 && !rivalryDone();batch++)
    {
        if(batch==8 || batch==16)
        {
            foodGeo(batch==8?36:37);
            memset(huntPrevious,0,sizeof huntPrevious);
            memset(warningPrev,0,sizeof warningPrev);memset(warningValidated,0,sizeof warningValidated);memset(warningLast,0,sizeof warningLast);
            dir=16;
        }
        uint32_t before=core->busRead32(core,core->busRead32(core,savePointer));
        huntFrames(dir|2,48);
        huntFrames(0,36);
        uint32_t after=core->busRead32(core,core->busRead32(core,savePointer));
        if(before==after)dir=turns[batch%8];
        else if(batch%3==0)dir=16;
        struct LayerView l=observeLayers();
        if(!incompleteSince)for(unsigned i=0;i<l.count;i++)
        {
            unsigned species=l.resident[i].species;
            if(species>=sizeof speciesSeen || speciesSeen[species])continue;
            speciesSeen[species]=1;
            if(species==SPECIES_POOCHYENA || species==SPECIES_SHARPEDO || species==SPECIES_CRAWDAUNT){challengers++;printf("Natural challenger species=%u, batch=%u\n",species,batch);}
            if(species==SPECIES_BUNEARY || species==SPECIES_SENTRET || species==SPECIES_RATTATA || species==SPECIES_PIDGEY || species==SPECIES_REMORAID || species==SPECIES_KRABBY || species==SPECIES_DWEBBLE)opponents++;
        }
        if(localRivalPair())
        {
            pairs++;
            printf("Natural pair present at batch=%u, approaches=%u escapes=%u\n",batch,seenApproach,seenEscape);
            huntFrames(0,900);
        }
        if(batch%20==0)printf("Rivalry survey batch=%u challengers=%u opponent=%u pairs=%u approaches=%u escapes=%u\n",batch,challengers,opponents,pairs,seenApproach,seenEscape);
    }
    printf("Rivalry natural pairs=%u accepted approach movements=%u escapes=%u observed pending=%u attempted accepted=%u\n",pairs,seenApproach,seenEscape,observedPending,observedAccepted);
    if(warningTour)
    {
        printf("Rival warnings emitted=%u addressed=%u received with stationary attention=%u\n",warningSent,warningAddressed,warningHeard);
        if(warningResponseFixture)printf("Controlled attempts=%u controlled witness=%u\n",warningControlAttempts,warningControlAccepted);
        if(!warningHeard)return 3;
        puts(warningResponseFixture ? "PASS native familiar warning response in controlled qualification route" : "PASS native familiar recipient consumed an exact-generation rival warning and directed its attention to the caller");return 0;
    }
    if(!rivalryDone())return 3;
    puts(escapeOnly ? "PASS natural threat recognition and native escape movement, exact live generations" : "PASS natural rivalry approach and escape movements, exact live target and owner generations");
    return 0;
}

// Same native receipt and actual displacement; no fixture mutations for this tour.
static uint32_t groupAddr,groupRelations;
static unsigned mixedGroup,groupPairsSeen,mixedMaxCalm[2];
static unsigned groupCount[4],groupCandidates,groupPending,groupAccepted;
struct GroupSeen {uint32_t owner,guide;unsigned target,action,dir,pending,counted,heading;int x,y,gx,gy;};
static struct GroupSeen groupPrev[3];
static unsigned groupSpecies(unsigned s)
{
    switch(s)
    {
#define ATLAS_GROUP(name,style) case SPECIES_##name: return 1;
#include "../../include/atlas_group_species.def"
#undef ATLAS_GROUP
    default: return 0;
    }
}
// This observer distinguishes compatible species from an actual guided step.
static unsigned mixedRole(unsigned own,unsigned peer)
{
#define ATLAS_COOPERATION_PAIR(follower,leader,style) \
    if(own==SPECIES_##follower && peer==SPECIES_##leader)return 1; \
    if(own==SPECIES_##leader && peer==SPECIES_##follower)return 2;
#include "../../include/atlas_cooperation_pairs.def"
#undef ATLAS_COOPERATION_PAIR
    return 0;
}
static unsigned mixedPairWanted(unsigned own,unsigned peer)
{
    if((mixedGroup==1 || mixedGroup==4) && own!=SPECIES_LITLEO && own!=SPECIES_PYROAR)return 0;
    if(mixedGroup==3 && own!=SPECIES_REMORAID && own!=SPECIES_MANTINE)return 0;
    if(mixedGroup==5 && own!=SPECIES_POLITOED && own!=SPECIES_POLIWHIRL)return 0;
    return mixedRole(own,peer);
}
static uint32_t protectionDuel,protectionBrains,protectionWounds,protectionEmote;
static unsigned protectionGuards,protectionDuels,protectionSupport;
static unsigned previousGuard;
static unsigned groupDone(void){return mixedGroup==4?protectionGuards!=0:groupCount[2]||groupCount[3];}
// Wound roster is keyed by the complete birth identity, not a transient
// slot. A fully recovered resident has no wound record and has maximum HP.
static unsigned livingHP(unsigned i)
{
    unsigned char a[16],b[16];
    bytes(rosterAddr+28*i,a,sizeof a);
    for(unsigned k=0;k<6;k++)
    {
        uint32_t w=protectionWounds+24*k;
        bytes(w,b,sizeof b);
        if(!memcmp(a,b,sizeof a))return core->busRead8(core,w+16);
    }
    return 12;
}
static void observeProtection(void)
{
    struct LayerView l=observeLayers();if(incompleteSince)return;
    if(!core->busRead8(core,protectionDuel+20)){previousGuard=0;return;}
    struct ActorView v=actors();
    unsigned a=core->busRead16(core,protectionDuel+4),b=core->busRead16(core,protectionDuel+12);
    if(a>=3||b>=3||a==b||!(v.mask&(1u<<a))||!(v.mask&(1u<<b))||
       v.generation[a]!=core->busRead32(core,protectionDuel)||
       v.generation[b]!=core->busRead32(core,protectionDuel+8))return;
    protectionDuels++;
    // Verified -mabi=apcs-gnu ARM AtlasDuel support=60, support action=8.
    uint32_t support=protectionDuel+60;
    unsigned i=core->busRead16(core,support+4),side=core->busRead8(core,support+23);
    unsigned phase=core->busRead8(core,support+8);
    if(!core->busRead8(core,support+22)||i>=3||i==a||i==b||side>1||
       !(v.mask&(1u<<i))||v.generation[i]!=core->busRead32(core,support)){previousGuard=0;return;}
    protectionSupport++;
    unsigned j=side?b:a,e=side?a:b;
    unsigned opposing=protectionDuel+24+12*(side^1);
    if(phase!=DUEL_GUARD){previousGuard=0;return;}
    if(previousGuard || core->busRead8(core,support+9)<58)return;
    unsigned calm=core->busRead8(core,groupRelations+4*(3*i+j)),reverse=core->busRead8(core,groupRelations+4*(3*j+i));
    unsigned hp=livingHP(j),temper=core->busRead8(core,protectionBrains+28*i+23);
    if(l.native[i].species!=SPECIES_PYROAR||l.native[j].species!=SPECIES_LITLEO||
       hp<=9||livingHP(i)<=6||temper!=2||calm<10||reverse<10||l.layer||
       core->busRead8(core,groupRelations+4*(3*i+e))>=10||
       core->busRead8(core,groupRelations+4*(3*i+j)+2)||core->busRead8(core,groupRelations+4*(3*j+i)+2)||
       core->busRead8(core,opposing)!=2||core->busRead8(core,opposing+9)||
       core->busRead8(core,opposing+5)||
       abs((int)v.x[i]-v.x[j])+abs((int)v.y[i]-v.y[j])!=1)return;
    for(unsigned n=0;n<64;n++)
    {
        uint32_t sprite=spritesAddr+0x44*n;
        if(!(core->busRead8(core,sprite+0x3e)&1)||
           (core->busRead32(core,sprite+0x1c)&~1u)!=protectionEmote||
           core->busRead16(core,sprite+0x2e)!=i||
           core->busRead32(core,sprite+0x30)!=v.generation[i]||
           core->busRead8(core,sprite+0x2a)!=6)continue;
        protectionGuards++;previousGuard=1;
        printf("NATIVE pride guard Pyroar=%u Litleo=%u opponent=%u hp=%u familiarity=%u,%u helper temperament=%u live slots=%u,%u,%u\n",
               v.generation[i],v.generation[j],l.native[e].species,hp,calm,reverse,temper,i,j,e);
        shot("build/atlas-emulator/pride-guard.ppm");
        break;
    }
}
static void observeGroup(void)
{
    struct LayerView l=observeLayers();if(incompleteSince)return;struct ActorView v=actors();
    static const int xs[]={0,0,0,-1,1},ys[]={0,1,-1,0,0};
    for(unsigned i=0;i<3;i++)
    {
        uint32_t p=groupAddr+12*i;unsigned j=core->busRead8(core,p+8),act=core->busRead8(core,p+9),dir=core->busRead8(core,p+10),state=core->busRead8(core,p+11);
        uint32_t owner=core->busRead32(core,p),guide=core->busRead32(core,p+4);struct GroupSeen*h=&groupPrev[i];
        if(!act){*h=(struct GroupSeen){0};continue;}
        assert(j<3 && j!=i && act<=3 && dir>=1 && dir<=4 && (state==1||state==3));
        if(!(v.mask&(1u<<i))||!(v.mask&(1u<<j))||v.generation[i]!=owner||v.generation[j]!=guide){*h=(struct GroupSeen){0};continue;}
        unsigned ownSpecies=l.native[i].species,peerSpecies=l.native[j].species;
        unsigned role=mixedRole(ownSpecies,peerSpecies);
        unsigned ordinary=ownSpecies==peerSpecies&&groupSpecies(ownSpecies);
        assert(l.native[i].layer==l.native[j].layer&&(ordinary||role));
        if(role && act!=1)assert(role==1);
        // Count exactly the requested cohort type, not unrelated ordinary groups.
        if(mixedGroup ? !mixedPairWanted(ownSpecies,peerSpecies) : !ordinary){*h=(struct GroupSeen){0};continue;}
        unsigned calm=core->busRead8(core,groupRelations+4*(3*i+j));
        unsigned reverse=core->busRead8(core,groupRelations+4*(3*j+i));
        unsigned wary=core->busRead8(core,groupRelations+4*(3*i+j)+2)|core->busRead8(core,groupRelations+4*(3*j+i)+2);
        if(role && (calm<10 || reverse<10 || wary)){*h=(struct GroupSeen){0};continue;}
        int x=huntX(v.x[i]),y=huntY(v.y[i]),gx=huntX(v.x[j]),gy=huntY(v.y[j]);
        unsigned same=h->owner==owner&&h->guide==guide&&h->target==j&&h->action==act&&h->dir==dir;
        if(state==1)
        {
            if(!same||!h->pending||h->counted)
            {
                unsigned heading=0;uint32_t obj=objectsAddr+36*core->busRead8(core,rosterAddr+28*j+20);
                int px=huntX(core->busRead16(core,obj+0x14)),py=huntY(core->busRead16(core,obj+0x16));
                for(unsigned d=1;d<=4;d++)if(huntDelta(gx,px)==xs[d]&&gy-py==ys[d])heading=d;
                *h=(struct GroupSeen){.owner=owner,.guide=guide,.target=j,.action=act,.dir=dir,.pending=1,.heading=heading,.x=x,.y=y,.gx=gx,.gy=gy};
                groupPending++;
            }
            continue;
        }
        if(same&&h->counted)continue;
        // Native movement may consume the request before the next frame.
        // For cohesion/separation, the native previous tile corroborates it.
        if(!same||!h->pending)
        {
            uint32_t obj=objectsAddr+36*core->busRead8(core,rosterAddr+28*i+20);
            *h=(struct GroupSeen){.owner=owner,.guide=guide,.target=j,.action=act,.dir=dir,
                .x=huntX(core->busRead16(core,obj+0x14)),.y=huntY(core->busRead16(core,obj+0x16)),.gx=gx,.gy=gy};
        }
        groupAccepted++;
        if(huntDelta(x,h->x)!=xs[dir]||y-h->y!=ys[dir])continue;
        int before=abs(huntDelta(h->gx,h->x))+abs(h->gy-h->y),after=abs(huntDelta(h->gx,x))+abs(h->gy-y);
        int current=abs(huntDelta(gx,x))+abs(gy-y);
        if(!(act==1?(before<2&&after>before):act==2?(before>2&&after>=2&&after<before):(h->pending&&h->heading==dir&&after>=2)))continue;
        if(current<2)continue;
        unsigned as=spritesAddr+0x44*core->busRead8(core,rosterAddr+28*i+21),bs=spritesAddr+0x44*core->busRead8(core,rosterAddr+28*j+21);
        if((core->busRead8(core,as+0x3e)|core->busRead8(core,bs+0x3e))&4)continue;
        h->counted=1;groupCount[act]++;
        printf("NATIVE %s species=%u peer=%u action=%u owner=%u guide=%u direction=%u distance=%d->%d current=%d calm=%u,%u layer=%u\n",
               role?"COOPERATION":"GROUP",ownSpecies,peerSpecies,act,owner,guide,dir,before,after,current,calm,reverse,l.native[i].layer);
        shot(role?"build/atlas-emulator/cooperation-movement.ppm":"build/atlas-emulator/group-movement.ppm");
        if(role && groupCount[act]<=3)
        {
            char file[100];
            snprintf(file,sizeof file,"build/atlas-emulator/cooperation-action-%u-%u.ppm",act,groupCount[act]);
            shot(file);
        }
    }
}
static unsigned groupPair(void)
{
    struct LayerView l=observeLayers();if(incompleteSince)return 0;
    for(unsigned i=0;i<3;i++)for(unsigned j=i+1;j<3;j++)
        if((l.mask&(1u<<i))&&(l.mask&(1u<<j))&&l.native[i].layer==l.native[j].layer
           &&(mixedGroup ? mixedPairWanted(l.native[i].species,l.native[j].species)!=0
                          : l.native[i].species==l.native[j].species&&groupSpecies(l.native[i].species))) return 1;
    return 0;
}
static void groupFrames(unsigned key,unsigned count)
{
    for(unsigned t=0;t<count && (mixedGroup!=4 || !groupDone());t++)
    {
        frames(key,1);observeGroup();if(mixedGroup==4)observeProtection();
        if(mixedGroup && t%24==0)
        {
            struct LayerView l=observeLayers();if(incompleteSince)continue;
            for(unsigned i=0;i<3;i++)for(unsigned j=0;j<3;j++)
                if(i!=j && (l.mask&(1u<<i))&&(l.mask&(1u<<j))&&mixedPairWanted(l.native[i].species,l.native[j].species)==1)
                {
                    unsigned a=core->busRead8(core,groupRelations+4*(3*i+j)),b=core->busRead8(core,groupRelations+4*(3*j+i));
                    if(!groupPairsSeen++ || a>mixedMaxCalm[0] || b>mixedMaxCalm[1])
                        printf("Compatible observed species=%u peer=%u generations=%u,%u calm=%u,%u\n",l.native[i].species,l.native[j].species,l.generation[i],l.generation[j],a,b);
                    if(a>mixedMaxCalm[0])mixedMaxCalm[0]=a;
                    if(b>mixedMaxCalm[1])mixedMaxCalm[1]=b;
                }
        }
    }
}
static void groupApproach(uint32_t savePointer,int tx,int ty)
{
    unsigned stalled=0;
    for(unsigned step=0;step<(mixedGroup?300:140)&&!groupDone();step++)
    {
        uint32_t save=core->busRead32(core,savePointer);
        int x=huntX((int16_t)core->busRead16(core,save)+7),y=huntY((int16_t)core->busRead16(core,save+2)+7);
        int d=abs(huntDelta(x,tx))+abs(y-ty);
        if(d<=1)
        {
            groupFrames(0,1600);
            if(groupPair()) {groupCandidates++;groupFrames(0,1400);}
            break;
        }
        unsigned key=huntRouteKey(save,tx,ty);
        if(!key)break;
        groupFrames(d>20?key|2:key,d>20?8:16);groupFrames(0,24);
        save=core->busRead32(core,savePointer);
        int nx=huntX((int16_t)core->busRead16(core,save)+7),ny=huntY((int16_t)core->busRead16(core,save+2)+7);
        if(x==nx&&y==ny){if(++stalled>8)break;}else stalled=0;
        if(groupPair() && (!prideFixture || d<8)){groupCandidates++;groupFrames(0,360);}
    }
}
static int groupTour(unsigned mixed)
{
    mixedGroup=mixed;
    layerRoam=symbol("sRoam");layerAttached=symbol("sAttached");layerBreath=symbol("sBreath");layerFault=symbol("sLayerFault");
    layerMap=symbol("gBackupMapLayout");layerUpdating=symbol("sWildlifeUpdating");layerCamera=symbol("sAtlasCameraUpdating");
    rivalryMapX=symbol("sMapX");rivalryMapY=symbol("sMapY");groupAddr=symbol("sGroup");groupRelations=symbol("sRelations");
    if(mixedGroup==4)
    {
        protectionDuel=symbol("sDuel");protectionBrains=symbol("sWild");
        protectionWounds=symbol("sWounds");protectionEmote=symbol("SpriteCB_AtlasEmote");
    }
    static const unsigned sites[]={14,49,36,37};static const unsigned dirs[]={16,128,32,64,16,64,32,128};
    uint32_t save=symbol("gSaveBlock1Ptr");
    groupFrames(0,180);
    if(mixedGroup==3)
    {
        // Controlled aquatic pool fixture. Use the ordinary river swim route,
        // not direct actor, relationship or coordinate writes.
        groupFrames(0,60);groupFrames(34,100);groupFrames(130,140);groupFrames(34,130);groupFrames(0,100);
        for(unsigned batch=0;batch<16&&!groupDone();batch++)
        {
            struct LayerView current=observeLayers();
            printf("Aquatic fixture batch=%u swim=%u layer=%u actors=%u species=",batch,core->busRead8(core,symbol("sSwimming")),current.layer,current.mask);
            for(unsigned i=0;i<3;i++)if(current.mask&(1u<<i))printf("%u ",current.native[i].species);
            puts("");
            if(groupPair()){groupCandidates++;groupFrames(0,420);if(groupDone())break;}
            // Recharge air on the surface, then observe independent depth
            // identities. The ordinary game resurfaces at low air.
            if(batch%4==0 && core->busRead8(core,symbol("sSwimming")) && !core->busRead16(core,layerBreath))
            {groupFrames(1,4);groupFrames(0,20);groupFrames(34,48);groupFrames(0,120);}
            else
            {groupFrames(batch%2?16:32,32);groupFrames(0,240);}
        }
        printf("Aquatic mixed candidates=%u observed=%u maximum calm=%u,%u separate=%u cohere=%u align=%u\n",groupCandidates,groupPairsSeen,mixedMaxCalm[0],mixedMaxCalm[1],groupCount[1],groupCount[2],groupCount[3]);
        if(!groupDone())return 3;
        puts("PASS native aquatic directed cooperation after mutual familiarity, verified movement");return 0;
    }
    if(prideFixture)
    {
        if(core->busRead32(core,symbol("gAtlasWorldSeed"))!=2928217779)return 3;
        foodGeo(38);memset(groupPrev,0,sizeof groupPrev);groupFrames(0,240);
        // Actual dry birth/flower forecasts from source, not injected actor
        // coordinates. Three native life identities are selected from the
        // disposable habitat-only fixture and must learn normally.
        groupApproach(save,15445483,2766425);
        groupFrames(0,2400);
        if(!groupDone())groupApproach(save,15445494,2766428);
        if(!groupDone())groupFrames(0,2400);
        printf("Controlled pride candidates=%u observed=%u mutual max=%u,%u duel frames=%u support frames=%u guards=%u\n",
               groupCandidates,groupPairsSeen,mixedMaxCalm[0],mixedMaxCalm[1],protectionDuels,protectionSupport,protectionGuards);
        if(!protectionGuards)return 3;
        puts("PASS controlled habitat-only native bold Pyroar guards healthy familiar Litleo under a live enemy windup");return 0;
    }
    if(mixedGroup)
    {
        // Production-roster natural tour: no habitat changes or fabricated
        // actor positions, relationships, or save memory.
        static const unsigned mixedSites[]={38,36,37,49};
        for(unsigned visit=0;visit<(mixedGroup==4?2:4)&&!groupDone();visit++)
        {
            foodGeo(mixedSites[visit]);
            memset(groupPrev,0,sizeof groupPrev);groupFrames(0,300);
            if((mixedGroup==1||mixedGroup==4) && visit==0 && core->busRead32(core,symbol("gAtlasWorldSeed"))==2928217779)
            {
                // Actual terrain/selector forecasts on the first Gold Blooms
                // landing. Native observation and earned familiarity still
                // determine whether the naturally born pair can cooperate.
                groupApproach(save,15445490,2766398);
                if(!groupDone())groupApproach(save,15445478,2766399);
                if(!groupDone())groupApproach(save,15445669,2766438);
            }
            for(unsigned batch=0;batch<16&&!groupDone();batch++)
            {
                if(groupPair()){groupCandidates++;groupFrames(0,900);if(groupDone())break;}
                groupFrames(dirs[batch%8],100);groupFrames(0,180);
            }
        }
        printf("Mixed group candidates=%u observed snapshots=%u maximum calm=%u,%u separate=%u cohere=%u align=%u\n",groupCandidates,groupPairsSeen,mixedMaxCalm[0],mixedMaxCalm[1],groupCount[1],groupCount[2],groupCount[3]);
        if(mixedGroup==4)
        {
            printf("Protection observed duel frames=%u support frames=%u qualifying bold healthy guard starts=%u\n",protectionDuels,protectionSupport,protectionGuards);
            if(!protectionGuards)return 3;
            puts("PASS native bold Pyroar guards healthy familiar Litleo under a live enemy windup");return 0;
        }
        if(!groupDone())return 3;
        puts("PASS native directed cooperation after mutual familiarity, verified movement");return 0;
    }
    for(unsigned visit=0;visit<4&&!groupDone();visit++)
    {
        foodGeo(sites[visit]);memset(groupPrev,0,sizeof groupPrev);groupFrames(0,240);
        uint32_t ptr=core->busRead32(core,save);
        printf("Group site=%u origin=%d,%d\n",sites[visit],huntX((int16_t)core->busRead16(core,ptr)+7),huntY((int16_t)core->busRead16(core,ptr+2)+7));
        if(sites[visit]==49 && core->busRead32(core,symbol("gAtlasWorldSeed"))==2928217779)
        {
            // Real source-only terrain/selector forecasts around this taiga
            // site. Visit by ordinary keys; the actor pool and food priorities
            // remain untouched. Nearby birth coordinates are not evidence.
            groupApproach(save,3339520,6596662);
            groupApproach(save,3339562,6596621);
            groupApproach(save,3339553,6596592);
            groupApproach(save,3339505,6596624);
        }
        if(sites[visit]==14 && core->busRead32(core,symbol("gAtlasWorldSeed"))==1704718496)
        {
            groupApproach(save,2087248,7022171);
            groupApproach(save,2087248,7022303);
        }
        for(unsigned batch=0;batch<8&&!groupDone();batch++)
        {
            if(groupPair()){groupCandidates++;groupFrames(0,900);if(groupDone())break;}
            uint32_t before=core->busRead32(core,core->busRead32(core,save));
            groupFrames(dirs[batch%8],100);groupFrames(0,180);
            if(before==core->busRead32(core,core->busRead32(core,save)))groupFrames(dirs[(batch+1)%8],65);
        }
    }
    printf("Group candidates=%u pending=%u accepted samples=%u separate=%u cohere=%u align=%u\n",groupCandidates,groupPending,groupAccepted,groupCount[1],groupCount[2],groupCount[3]);
    if(!groupDone())return 3;
    puts("PASS native group movement: same-species exact live generations, natural cohesion/alignment, accepted displacement");return 0;
}

static void aquaticTour(void)
{
    unsigned layout=symbol("gBackupMapLayout"), swimming=symbol("sSwimming");
    unsigned best=100, wet=0, moving=0, samples=0;
    for (unsigned t=0;t<2400;t++)
    {
        frames(t<240 ? 0 : t%480<340 ? 34 : 130,1);
        struct ActorView v=actors();
        if(getenv("ATLAS_FINS_PROOF"))finsObserve(t,0,v);
        unsigned map=core->busRead32(core,layout+8);
        unsigned swims=core->busRead8(core,swimming);
        wet+=swims;
        for(unsigned i=0;i<3;i++)
        {
            if (!(v.mask&(1u<<i))) continue;
            unsigned species=core->busRead16(core,rosterAddr+28*i+12);
            unsigned x=v.x[i], y=v.y[i];
            if (x>=35 || y>=34) continue;
            unsigned id=core->busRead16(core,map+2*(35*y+x))&1023;
            int fish=0;
            switch(species)
            {
#define ATLAS_AQUATIC_SPECIES(name) case SPECIES_##name:
#include "../../include/atlas_water_species_active.def"
#undef ATLAS_AQUATIC_SPECIES
                fish=1;
            }
            assert(fish==(id>=512 && id<887));
            if (!fish) continue;
            samples++;
            unsigned obj=objectsAddr+36*core->busRead8(core,rosterAddr+28*i+20);
            moving+=x!=core->busRead16(core,obj+0x14) || y!=core->busRead16(core,obj+0x16);
            unsigned d=abs((int)x-core->busRead16(core,objectsAddr+0x10))
                      +abs((int)y-core->busRead16(core,objectsAddr+0x12));
            if (swims && d<best)
            {
                best=d;
                printf("Swimming beside species %u at frame %u, distance %u\n",species,t,d);
                shot("build/atlas-emulator/aquatic.ppm");
            }
        }
    }
    printf("Swimming frames %u, aquatic observations %u, moving %u\n",wet,samples,moving);
    if(getenv("ATLAS_FINS_PROOF"))finsFinish(0);
    assert(best<=6 && moving);
    puts("PASS native aquatic movement beside swimming player");
}

#include "emulator_perception.inc"
#include "emulator_territory.inc"
static void territoryFixture(void);

/* After the archived patrol route, seek actual opportunities for whichever
 * native slot has not heard/seen/escaped. A more autonomous individual is
 * not required to react on the old route. Keep every original receipt;
 * this supplies only ordinary D-pad/B input, never actor or terrain writes. */
static unsigned wildlifeExposureKeys(unsigned t,struct ActorView v,unsigned missing)
{
    static const unsigned roamKeys[]={16,128,16,64,32,64,16,128,32,128,64,32,32,64,128};
    unsigned cycle=t/240,phase=t%240;
    uint16_t px=core->busRead16(core,objectsAddr+0x10),py=core->busRead16(core,objectsAddr+0x12);
    int choice=-1,best=1000;
    for(unsigned i=0;i<3;i++) if((missing & v.mask & (1u<<i)))
    {
        int d=abs((int)v.x[i]-px)+abs((int)v.y[i]-py);
        if(d<best){best=d;choice=i;}
    }
    if(choice<0 || phase>=190 || best>15) return roamKeys[cycle%15]|2;
    if(phase>=160)return 0; // let the real observer finish a turn
    uint32_t obj=objectsAddr+0x24*core->busRead8(core,rosterAddr+28*choice+20);
    unsigned face=core->busRead8(core,obj+0x18)&15;
    /* Cross its frontal field, rather than relying on radiating sight. */
    int fx=face==4?1:face==3?-1:0,fy=face==1?1:face==2?-1:0;
    int dx=(int)v.x[choice]-px+fx,dy=(int)v.y[choice]-py+fy;
    if(!dx&&!dy)return ((t/12)&1 ? (fx?128:16) : (fx?64:32))|2;
    if(dx && (!dy || ((t/20)&1)))return (dx>0?16:32)|2;
    return (dy>0?128:64)|2;
}

#include "emulator_danger.inc"
#include "emulator_food_story.inc"
#include "emulator_study.inc"
#include "emulator_expedition.inc"
#include "emulator_heavy_stride.inc"
#include "emulator_peer_reunion.inc"
#include "emulator_escape_pace.inc"
#include "emulator_detached_facing.inc"
#include "emulator_meal_rest.inc"
static void activityTour(void);
static void wildlifeTour(int large)
{
    if(!large && getenv("ATLAS_ACTIVITY_WITNESS")) { activityTour(); return; }
    if(!large && getenv("ATLAS_MEAL_REST_PROOF")) { mealRestTour(); return; }
    if(!large && getenv("ATLAS_DETACHED_FACING_PROOF")) { detachedFacingTour(); return; }
    if(!large&&getenv("ATLAS_ESCAPE_PACE")){escapePaceTour();return;}
    if(!large && getenv("ATLAS_PEER_REUNION_PROOF")) { peerReunionTour(); return; }
    if(!large && getenv("ATLAS_HEAVY_STRIDE_PROOF")){heavyStrideTour();return;}
    if(!large && getenv("ATLAS_STUDY_PROOF")) { studyTour(); return; }
    if(!large && getenv("ATLAS_FOOD_STORY")) {foodStoryWatch(!strcmp(getenv("ATLAS_FOOD_STORY"),"wetland"));return;}
    if (!large && getenv("ATLAS_TERRITORY_FIXTURE")) { territoryFixture(); return; }
    if (!large && getenv("ATLAS_TERRITORY_SURVEY")) { territorySurvey(); return; }
    if (!large && getenv("ATLAS_PERCEPTION_TOUR")) { perceptionTour(); return; }
    const bool hoverProof = !large && getenv("ATLAS_HOVER_PROOF") != NULL;
    uint32_t wild=symbol("sWild");
    unsigned heard=0,seen=0,afraid=0,thought=0,expired=0,moved=0;
    unsigned turns[3]={0},sight[3]={0};
    struct ActorView prev={0};
    uint32_t roam=symbol("sRoam"), old[50][6]={{0}};
    uint64_t detached=0;
    unsigned returned=0, retraced=0, wandered=0, peak=0;
    unsigned speciesMask=0, maxSheets=0, maxActors=0, reused=0, bestPair=1000;
    uint32_t avatar=symbol("gPlayerAvatar");
    unsigned generations[3]={0};
    unsigned remaining[50]={0}, bestDistance=1000;
    for(unsigned t=0;t<(large ? 6800 : 18000);t++)
    {
        static const unsigned dirs[]={16,128,32,64};
        unsigned key=t<180 ? 0 : t<220 ? 64 : t<300 ? 0 : t<370 ? 128 :
                     t<450 ? 0 : t<520 ? 16 : t<600 ? 0 : dirs[(t-600)/140%4];
        if (large && t>=3200) key=(t%300<240) ? 16 : 128;
        if (!large && t>=3200)
        {
            unsigned missing=7u&~(heard&seen&afraid&thought);
            if(!missing && expired && moved && returned && retraced && wandered && peak>3)break;
            key=wildlifeExposureKeys(t-3200,prev,missing ? missing : 7);
            if(t%1600==0)printf("Extended ordinary patrol frame=%u heard=%u seen=%u afraid=%u mask=%u\n",
                                 t,heard,seen,afraid,prev.mask);
        }
        frames(key ? key|2 : 0,1);
        // Fifty 24-byte ARM tracks. Compare birthplace and species within this world
        // before counting an offscreen step or a new native binding.
        unsigned count=core->busRead8(core,roam+1201);
        assert(count<=50);
        if(count>peak) peak=count;
        for(unsigned k=0;k<count;k++)
        {
            uint32_t base=roam+24*k, current[6];
            for(unsigned n=0;n<6;n++) current[n]=core->busRead32(core,base+4*n);
            uint64_t bit=UINT64_C(1)<<k;
            if(!memcmp(old[k],current,8) && (uint16_t)old[k][4]==(uint16_t)current[4]
             && ((old[k][4]>>27)&3)==((current[4]>>27)&3) && (detached&bit))
            {
                if(core->busRead8(core,base+22)) returned++;
                else if(memcmp(old[k]+2,current+2,8))
                {
                    int dx=abs((int)old[k][2]-(int)current[2]);
                    int dy=abs((int)old[k][3]-(int)current[3]);
                    if(dx==40075000-1) dx=1;
                    assert(dx+dy==1);
                    if(remaining[k]) retraced++; else wandered++;
                }
            }
            remaining[k]=core->busRead8(core,base+19)&7;
            memcpy(old[k],current,sizeof(current));
            if((uint16_t)current[4] && !core->busRead8(core,base+22)) detached|=bit;
            else detached&=~bit;
        }
        struct ActorView v=actors();
        if(hoverProof)hoverObserve(t,v);
        if (large)
        {
            unsigned sheets=0, live=0, score=0;
            unsigned player=objectsAddr+0x24*core->busRead8(core,avatar+5);
            for (unsigned i=0;i<3;i++)
            {
                if (!(v.mask&(1u<<i))) continue;
                unsigned species=core->busRead16(core,rosterAddr+28*i+12);
                unsigned bit=species==208 ? 1 : species==1375 ? 2 : species==1426 ? 4 : 0;
                assert(bit);
                unsigned sprite=spritesAddr+0x44*core->busRead8(core,rosterAddr+28*i+21);
                assert(core->busRead8(core,sprite+0x28)==224 && core->busRead8(core,sprite+0x29)==224);
                int dx=abs((int)v.x[i]-core->busRead16(core,player+0x10));
                int dy=abs((int)v.y[i]-core->busRead16(core,player+0x12));
                score+=dx+dy+(dx>5 || dy>3 ? 30 : 0);
                sheets|=bit;
                live++;
                if (generations[i] && generations[i]!=v.generation[i]) reused++;
                generations[i]=v.generation[i];
            }
            speciesMask|=sheets;
            unsigned distinct=__builtin_popcount(sheets);
            if (distinct==2 && score<bestPair && t>180)
            {
                bestPair=score;
                shot("build/atlas-emulator/large-pair.ppm");
            }
            if (distinct>maxSheets || live>maxActors)
            {
                printf("Large frame %u: %u actors, %u distinct sheets, species mask %u\n",t,live,distinct,sheets);
                if (distinct>maxSheets) maxSheets=distinct;
                if (live>maxActors) maxActors=live;
            }
        }
        if (v.mask==7 && t>120)
        {
            unsigned distance=0;
            for (unsigned i=0;i<3;i++)
                distance+=abs((int)v.x[i]-core->busRead16(core,objectsAddr+0x10))
                        + abs((int)v.y[i]-core->busRead16(core,objectsAddr+0x12));
            if (distance<bestDistance)
            {
                bestDistance=distance;
                shot(large ? "build/atlas-emulator/large.ppm" : "build/atlas-emulator/regional-wildlife.ppm");
                printf("Wildlife capture at %u, species IDs %u %u %u\n",t,
                       core->busRead16(core,rosterAddr+12),core->busRead16(core,rosterAddr+40),
                       core->busRead16(core,rosterAddr+68));
            }
        }
        for(unsigned i=0;i<3;i++)
        {
            unsigned bit=1u<<i;
            if(!(v.mask&bit)) continue;
            for(unsigned j=0;j<i;j++)
                if(v.mask&(1u<<j)) assert(v.x[i]!=v.x[j] || v.y[i]!=v.y[j]);
            uint32_t brain=wild+28*i;
            if(core->busRead32(core,brain)!=v.generation[i]) continue;
            unsigned noise=core->busRead8(core,brain+20), memory=core->busRead8(core,brain+21);
            unsigned fear=core->busRead8(core,brain+22), turn=core->busRead8(core,brain+25);
            if(t<180) assert(!noise);
            if(noise) heard|=bit;
            if(memory) seen|=bit;
            if(fear) afraid|=bit;
            if((prev.mask&bit) && v.generation[i]==prev.generation[i])
            {
                if(v.mask==7 && prev.mask==7 && turn!=turns[i]) thought|=bit;
                if(!memory && sight[i]==1) expired|=bit;
                if(fear && (prev.x[i]!=v.x[i] || prev.y[i]!=v.y[i])) moved|=bit;
            }
            turns[i]=turn;
            sight[i]=memory;
        }
        prev=v;
    }
    printf("Wildlife masks for hearing, sight, fear, busy roster decisions, expiry and escape: %u %u %u %u %u %u\n",
           heard,seen,afraid,thought,expired,moved);
    printf("Native wildlife returns %u, offscreen steps %u\n",returned,retraced);
    printf("Peak tracks %u, independent steps %u\n",peak,wandered);
    if (large)
    {
        printf("Large species mask %u, slot replacements %u\n",speciesMask,reused);
        assert(speciesMask==7 && maxActors==3 && maxSheets==2 && reused && returned && retraced);
        puts("PASS large sheet pressure, shared sheets, palette ownership and native slot reuse");
        return;
    }
    if(hoverProof)hoverFinish();
    assert(returned && retraced && wandered && peak>3);
    assert(heard==7 && seen==7 && afraid==7 && thought==7 && expired && moved);
    puts("PASS native wildlife perception and movement with three actors");
}

// Inspect native sprite callbacks, including replacement of a feeding
// bubble by a warning without creating a second icon for that actor.
static void forageTour(void)
{
    unsigned bed=symbol("sOrchard");
    unsigned forage=symbol("sForage"), callback=symbol("SpriteCB_AtlasEmote");
    unsigned crop=symbol("SpriteCB_AtlasCrop"), stages=0;
    int warning=-1, meal=-1, pensive=0, cleared=0;
    for(int t=0;t<850;t++)
    {
        frames(t>=46 && t<118 ? 128 : 0,1);
        struct ActorView v=actors();
        int mood[3]={-1,-1,-1};
        for(unsigned j=0;j<64;j++)
        {
            unsigned s=spritesAddr+0x44*j;
            if ((core->busRead8(core,s+0x3e)&1) && (core->busRead32(core,s+0x1c)&~1u)==crop
             && core->busRead16(core,s+0x2e)==0)
            {
                unsigned image=core->busRead16(core,s+0x34);
                if (image>=28 && image<=30) stages|=1u<<(image-28);
            }
            if(!(core->busRead8(core,s+0x3e)&1) || (core->busRead32(core,s+0x1c)&~1u)!=callback)
                continue;
            unsigned i=core->busRead16(core,s+0x2e);
            assert(i<3 && (v.mask&(1u<<i)) && mood[i]==-1);
            assert(core->busRead32(core,s+0x30)==v.generation[i]);
            mood[i]=core->busRead8(core,s+0x2a);
        }
        if(mood[1]==5) pensive=1;
        if(warning<0 && mood[1]==4 && mood[0]==7)
        {
            assert(pensive && core->busRead8(core,forage+39)==60);
            warning=t;
        }
        if(meal<0 && mood[1]==0)
        {
            assert(warning>=0 && t-warning>=60);
            assert(core->busRead16(core,forage+8)==0 && core->busRead16(core,forage)>0);
            assert(core->busRead16(core,bed+8)==600);
            meal=t;
        }
        if(meal>=0 && mood[1]<0) cleared=1;
        if(t==142) shot("build/atlas-emulator/forage-warning.ppm");
        if(t==206) shot("build/atlas-emulator/forage-meal.ppm");
        if(t==350) shot("build/atlas-emulator/berry-bud.ppm");
        if(t==662) shot("build/atlas-emulator/berry-fruit.ppm");
    }
    printf("Crop stage mask %u, tended %u\n",stages,core->busRead8(core,bed+10));
    assert(stages==7 && core->busRead8(core,bed+10));
    assert(cleared && !core->busRead16(core,bed+8));
    printf("PASS native forage, warning at %d, single meal at %d, icon cleanup and site renewal\n",warning,meal);
}

// The third actor recognizes the second in a fresh field without input.
static void socialTour(void)
{
    unsigned callback=symbol("SpriteCB_AtlasEmote"), music=0, ended=0;
    unsigned relation=symbol("sRelations")+4*(2*3+1);
    for(unsigned t=0;t<410;t++)
    {
        frames(0,1);
        struct ActorView v=actors();
        unsigned greeting=0;
        for(unsigned j=0;j<64;j++)
        {
            unsigned s=spritesAddr+0x44*j;
            if(!(core->busRead8(core,s+0x3e)&1) || (core->busRead32(core,s+0x1c)&~1u)!=callback
             || core->busRead16(core,s+0x2e)!=2 || core->busRead8(core,s+0x2a)!=9) continue;
            assert((v.mask&6)==6 && core->busRead32(core,s+0x30)==v.generation[2]);
            assert(core->busRead8(core,relation)==10);
            greeting++;
        }
        assert(greeting<=1);
        if(greeting)
        {
            assert(!ended);
            if(++music==24) shot("build/atlas-emulator/social.ppm");
        }
        else if(music) ended=1;
    }
    assert(ended && music>=24);
    puts("PASS native calm recognition, single music greeting and cleanup");
    // Follow the same directed pair through culling. The 16 archive records
    // contain two one-byte IDs and four bytes of relationship memory.
    unsigned bonds=symbol("sBonds"), bound=bonds+96, table=symbol("sRelations");
    unsigned observer=core->busRead8(core,bound+2), peer=core->busRead8(core,bound+1);
    assert(observer && peer && observer!=peer);
    unsigned archived=0, restored=0;
    for (unsigned t=0;t<900 && !restored;t++)
    {
        static const unsigned route[]={16,32,64,128,32,16};
        frames(route[t/150]|2,1);
        for (unsigned j=0;j<16;j++)
        {
            unsigned entry=bonds+6*j;
            if (core->busRead8(core,entry)==observer && core->busRead8(core,entry+1)==peer
             && core->busRead8(core,entry+2)==10 && !archived)
            {
                archived=t+1;
                printf("Familiar pair detached at %u\n",archived);
            }
        }
        if (!archived) continue;
        for (unsigned i=0;i<3;i++)
            for (unsigned j=0;j<3;j++)
                if (core->busRead8(core,bound+i)==observer && core->busRead8(core,bound+j)==peer)
                {
                    // Check the very first shared binding, before ten new
                    // sightings could hide a missing restoration.
                    assert(core->busRead8(core,table+4*(i*3+j))==10);
                    restored=t+1;
                }
    }
    printf("Reunion after return at %u\n",restored);
    assert(archived && restored>archived);
    puts("PASS native familiarity across culling and rebinding");
}

// ARM layouts from atlas_duel.h and atlas_duel.c. The two 24-byte wound
// records must be allocated in hit order, independently of roster slots.
static void duelTour(void)
{
    unsigned duel=symbol("sDuel"), wounds=symbol("sWounds"), bar=symbol("SpriteCB_AtlasHealth");
    unsigned last=0, both=0, withdrew=0, healed=0, finished=0;
    unsigned overlap=0, dodges=0, interrupted=0, retry=0, dualShots=0, counters=0;
    unsigned projectile=symbol("SpriteCB_AtlasShot"), ring=0, flight=0;
    unsigned x=0, y=0;
    for(unsigned t=0;t<1500;t++)
    {
        frames(t>=158 && t<223 ? 34 : 0,1);
        struct ActorView v=actors();
        // ARM aligns each AtlasAction to four bytes (12-byte stride).
        unsigned active=core->busRead8(core,duel+20);
        unsigned left=duel+24, right=duel+36;
        unsigned phase=active ? 10*core->busRead8(core,left)+core->busRead8(core,right) : 0;
        unsigned hp=core->busRead8(core,wounds+16), counter=core->busRead8(core,wounds+24+16);
        if(phase!=last)
        {
            if(!last)
            {
                printf("Duel species %u %u\n",core->busRead16(core,rosterAddr+40),core->busRead16(core,rosterAddr+68));
                assert(phase==11 && core->busRead8(core,left+1)==60 && core->busRead8(core,right+1)==84);
                assert(core->busRead16(core,duel+4)==2 && core->busRead16(core,duel+12)==1);
            }
            if(phase==22 && core->busRead8(core,left+1)!=core->busRead8(core,right+1)) overlap=1;
            if(phase==34 && last==24 && !hp && core->busRead8(core,left+5)) dodges|=1;
            if(phase==43 && last==42 && !hp && core->busRead8(core,right+5)) dodges|=2;
            // Both fighters should exploit a visible miss before recovery ends.
            if(phase==32 && core->busRead8(core,left+5) && core->busRead8(core,left+1)>=12)
            {
                assert(core->busRead8(core,right+1)==40);
                counters|=1;
            }
            if(phase==23 && core->busRead8(core,right+5) && core->busRead8(core,right+1)>=12
             && core->busRead8(core,left+1)==40) counters|=2;
            if(phase==35)
            {
                assert(last==22 && hp==9 && !counter && core->busRead8(core,right+1)==18);
                interrupted=1;
            }
            if(interrupted && phase==32) retry=1;
            if(!phase)
            {
                assert(retry && hp==6 && !counter);
                x=v.x[1]; y=v.y[1];
                finished=1;
            }
            printf("Duel frame %u, actions %02u, wound HP %u/%u\n",t,phase,hp,counter);
            last=phase;
        }
        unsigned bars=0, shots=0;
        for(unsigned j=0;j<64;j++)
        {
            unsigned s=spritesAddr+0x44*j;
            if(!(core->busRead8(core,s+0x3e)&1)) continue;
            unsigned callback=core->busRead32(core,s+0x1c)&~1u;
            if(callback==projectile)
            {
                unsigned frame=core->busRead16(core,s+0x34);
                unsigned owner=core->busRead16(core,s+0x2e);
                assert((owner==1 || owner==2) && !(shots&(1u<<owner)));
                assert(core->busRead32(core,s+0x30)==v.generation[owner]);
                shots|=1u<<owner;
                ring |= frame==25;
                flight |= frame==26;
            }
            if(callback!=bar)
                continue;
            unsigned i=core->busRead16(core,s+0x2e);
            assert((i==1 || i==2) && (v.mask&(1u<<i)) && !(bars&(1u<<i)));
            assert(core->busRead32(core,s+0x30)==v.generation[i]);
            bars|=1u<<i;
        }
        if(phase && bars==6) both=1;
        if(phase==22 && shots==6) dualShots=1;
        if(finished)
        {
            if(v.x[1]!=x || v.y[1]!=y) withdrew=1;
            if(hp>=7) healed=1;
        }
        if(t==461) shot("build/atlas-emulator/duel-impact.ppm");
        if(t==820) shot("build/atlas-emulator/duel-retreat.ppm");
    }
    assert(finished && overlap && interrupted && dualShots && dodges==3 && counters==3);
    assert(ring && flight && both && withdrew && healed);
    puts("PASS native warning, aim, flight, two dodges, two quick counters, concurrent shots, interrupt and retry, two bound bars, injury, retreat and recovery");
}

/* Candidate presentation: fixture changes only encounter pools in a disposable
 * copy of this ROM. Observe real field movement, hardware OAM and sheet reuse. */
struct PresentationTarget
{
    unsigned species, width, admitted, visible, animated, art, restored, shownAfterRestore;
    uint32_t pictures, animationTable, normalPalette, expected[8];
    unsigned frameCount, requiresArtChange, paletteVerified, identicalWalk;
};
static unsigned qualified(const struct PresentationTarget *a)
{
    return a->admitted && a->visible && a->animated && (a->art || a->identicalWalk || !a->requiresArtChange) && a->restored && a->shownAfterRestore && a->paletteVerified;
}
struct PresentationLast
{
    uint32_t generation, hash;
    unsigned tile, anim;
};
static unsigned presentationIndex(struct PresentationTarget *p,unsigned n,unsigned species)
{
    for(unsigned i=0;i<n;i++)if(p[i].species==species)return i;
    fprintf(stderr,"Unexpected test species %u\n",species);abort();
}
static unsigned presentationSpecies(unsigned slot)
{
    return core->busRead16(core,rosterAddr+28*slot+12);
}
static unsigned oamMatch(unsigned a0,unsigned a1,unsigned a2)
{
    for(unsigned i=0;i<128;i++)
    {
        uint32_t addr=0x07000000+8*i;
        if(core->busRead16(core,addr)==a0 && core->busRead16(core,addr+2)==a1
            && core->busRead16(core,addr+4)==a2)return 1;
    }
    return 0;
}
static unsigned presentationOam(uint32_t sprite,uint32_t expectedTable,unsigned a0,unsigned a1,unsigned a2)
{
    uint32_t table=core->busRead32(core,sprite+0x18);
    unsigned mode=core->busRead8(core,sprite+0x42);
    assert(table==expectedTable && (mode&63)<6 && (mode>>6)<=2);
    if(!(mode>>6))return oamMatch(a0,a1,a2);
    uint32_t entry=table+8*(mode&63),parts=core->busRead32(core,entry+4);
    if(!parts)return oamMatch(a0,a1,a2);
    unsigned n=core->busRead8(core,entry);
    assert(n && n<=3);
    static const unsigned widths[3][4]={{8,16,32,64},{16,32,32,64},{8,8,16,32}};
    static const unsigned heights[3][4]={{8,16,32,64},{8,8,16,32},{16,32,32,64}};
    int bx=(int)(a1&511)-(int8_t)core->busRead8(core,sprite+0x28);
    int by=(int)(a0&255)-(int8_t)core->busRead8(core,sprite+0x29);
    for(unsigned i=0;i<n;i++)
    {
        uint32_t sub=parts+4*i;
        int x=(int8_t)core->busRead8(core,sub),y=(int8_t)core->busRead8(core,sub+1);
        unsigned packed=core->busRead16(core,sub+2),shape=packed&3,size=packed>>2&3;
        assert(shape<3);
        if(a1&0x1000)x=-x-(int)widths[shape][size];
        if(a1&0x2000)y=-y-(int)heights[shape][size];
        unsigned c0=(a0&0x3f00)|(shape<<14)|((by+y)&255);
        unsigned c1=(a1&0x3e00)|(size<<14)|((bx+x)&511);
        unsigned c2=(a2&0xfc00)|((a2+(packed>>4&1023))&1023);
        if((mode>>6)<2)c2=(c2&0xf3ff)|((packed>>14)<<10);
        if(!oamMatch(c0,c1,c2))return 0;
    }
    return 1;
}
static bool8 startMenuReady(void)
{
    uint32_t main=symbol("gMain"),field=symbol("CB2_Overworld");
    uint32_t tasks=symbol("gTasks"),task=symbol("Task_ShowStartMenu");
    uint32_t lock=symbol("sLockFieldControls"),fade=symbol("gPaletteFade");
    if(core->busRead32(core,main+4)==(field|1) &&
       core->busRead8(core,lock) && !(core->busRead32(core,fade+12)&0x80000000u))
        for(unsigned t=0;t<16;t++)
        {
            uint32_t q=tasks+40*t;
            if(core->busRead8(core,q+4) && core->busRead32(core,q)==(task|1)
             && core->busRead16(core,q+8)==1)return TRUE;
        }
    return FALSE;
}
static void waitForStartMenu(void)
{
    for(unsigned i=0;i<600;i++)
    {
        if(startMenuReady())return;
        frames(0,1);
    }
    shot("build/atlas-emulator/start-menu-failure.ppm");
    fprintf(stderr,"Start menu timeout: CB2=%08x lock=%u fade=%08x\n",
        core->busRead32(core,symbol("gMain")+4),core->busRead8(core,symbol("sLockFieldControls")),
        core->busRead32(core,symbol("gPaletteFade")+12));
    assert(FALSE);
}
/* GEO transitions may return the field callback several frames before the
 * player's held movement settles. Pulse START only on an observed stationary
 * field, then wait for the actual input handler, never a stale cursor value.
 * No game state writes: bounded neutral frames and native key presses only. */
static void openStartMenu(void)
{
    uint32_t main=symbol("gMain"),cb1=symbol("CB1_Overworld"),cb2=symbol("CB2_Overworld");
    uint32_t lock=symbol("sLockFieldControls"),fade=symbol("gPaletteFade"),avatar=symbol("gPlayerAvatar");
    uint32_t callback=symbol("gMenuCallback"),handler=symbol("HandleStartMenuInput");
    unsigned begin=elapsedFrames;
    while(elapsedFrames-begin<600)
    {
        if(startMenuReady()&&core->busRead32(core,callback)==(handler|1))return;
        if(core->busRead32(core,main)==(cb1|1) && core->busRead32(core,main+4)==(cb2|1)
            && !core->busRead8(core,lock) && !(core->busRead32(core,fade+12)&0x80000000u)
            && !core->busRead8(core,avatar+3))
        {
            frames(8,2);frames(0,30);
        }
        else frames(0,1);
    }
    shot("build/atlas-emulator/geo-start-menu-failure.ppm");
    fprintf(stderr,"GEO START timeout CB1=%08x CB2=%08x lock=%u transition=%u callback=%08x\n",
        core->busRead32(core,main),core->busRead32(core,main+4),core->busRead8(core,lock),
        core->busRead8(core,avatar+3),core->busRead32(core,callback));
    assert(FALSE);
}
static uint32_t fixtureCall(const char *name,const uint32_t *args,unsigned count);
static int presentationTour(const char *manifest,int waterLayer,unsigned alternate)
{
    struct PresentationTarget p[3]={{0}};
    struct PresentationLast last[3]={{0}};
    uint32_t restoredGeneration[3]={0}, walkGeneration[3]={0};
    unsigned walkArt[3]={0};
    char pic[80],anim[80],pal[80],path[128];unsigned n=0,id,width,frameCount,maxLive=0,maxDistinct=0,nextMap=0;
    FILE *in=fopen(manifest,"r");assert(in);
    while(fscanf(in,"%u %79s %79s %79s %u %u",&id,pic,anim,pal,&width,&frameCount)==6)
    {
        assert(n<3 && id && id<0x4000 && width==32 && (frameCount==6||frameCount==8));
        for(unsigned i=0;i<n;i++)assert(p[i].species!=id);
        p[n].species=id;p[n].width=width;p[n].pictures=symbol(pic);p[n].animationTable=symbol(anim);p[n].normalPalette=symbol(pal);p[n].frameCount=frameCount;
        for(unsigned i=0;i<frameCount;i++)assert(fscanf(in,"%x",&p[n].expected[i])==1);
        for(unsigned i=0;i<frameCount;i+=2)p[n].requiresArtChange|=p[n].expected[i]!=p[n].expected[i+1];
        n++;
    }
    assert(feof(in) && n);fclose(in);
    uint32_t mapActive=symbol("gAtlasMapActive"),cursor=symbol("sStartMenuCursorPos"),oamTable=symbol("sOamTables_32x32");
    uint32_t faded=symbol("gPlttBufferFaded"),unfaded=symbol("gPlttBufferUnfaded"),fade=symbol("gPaletteFade"),bitmap=symbol("sSpriteTileAllocBitmap");
    uint32_t swim=0;
    unsigned waterStarts=0, waterCycles=0;
    // Camera streaming and actor rebind are synchronous native operations.
    // A host display-frame sample can interrupt culling even on dry land.
    // Use the same bounded transaction observer for every presentation.
    layerRoam=symbol("sRoam");layerAttached=symbol("sAttached");layerBreath=symbol("sBreath");
    layerFault=symbol("sLayerFault");layerMap=symbol("gBackupMapLayout");layerUpdating=symbol("sWildlifeUpdating");
    layerCamera=symbol("sAtlasCameraUpdating");
    if(waterLayer>=0)
    {
        swim=symbol("sSwimming");
        // Same key-only river swim used by the existing aquatic/group tours.
        layerFrames(0,240);layerFrames(34,100);layerFrames(130,140);layerFrames(34,130);layerFrames(0,60);
        if(!core->busRead8(core,swim))goto presentationReport;
        if(waterLayer)
        {
            layerFrames(1,4);layerFrames(0,20);
            if(core->busRead16(core,layerBreath)<=550)goto presentationReport;
            checkBed(1);
            layerFrames(34,48);layerFrames(0,12);
        }
        printf("PRESENTATION WATER route=%s native swimming, disposable habitat pools only\n",waterLayer?"underwater":"surface");
    }
    for(unsigned t=0;t<6800;t++)
    {
        static const unsigned dirs[]={16,128,32,64};
        unsigned key=t<180?0:t<220?64:t<300?0:t<370?128:t<450?0:t<520?16:t<600?0:dirs[(t-600)/140%4];
        if(t>=3200)key=t%300<240?16:128;
        if(waterLayer>=0)
        {
            // Keep the ordinary river route. Long, stationary windows give
            // swimmers time to move into the visible screen on their own.
            key=(t%300<260)?0:((t/300)&1?16:32);
            // Bounded alternate route with all four ordinary movement
            // directions; preserves the same native habitat and proof gate.
            if(alternate)key=t%200<64?dirs[(t/200)%4]:0;
            unsigned air=core->busRead16(core,layerBreath);
            if(waterLayer&&air<(alternate?80:100)&&waterCycles<12)
            {
                memset(last,0,sizeof(last));memset(walkGeneration,0,sizeof(walkGeneration));
                memset(walkArt,0,sizeof(walkArt));memset(restoredGeneration,0,sizeof(restoredGeneration));
                if(air){layerFrames(1,4);layerFrames(0,20);}
                if(!core->busRead16(core,layerBreath)&&core->busRead8(core,swim))
                {
                    layerFrames(1,4);layerFrames(0,20);waterCycles++;
                    if(core->busRead16(core,layerBreath)>550){checkBed(1);layerFrames(34,48);layerFrames(0,12);}
                }
            }
        }
        frames(key?key|2:0,1);
        struct LayerView lv=observeLayers();
        if(incompleteSince)
        {
            // A partial frame is not a native presentation receipt. The
            // observer asserts the existing maximum five-frame transaction;
            // all settled ownership, OAM and animation checks still run.
            memset(last,0,sizeof(last));continue;
        }
        if(waterLayer>=0)
        {
            if(lv.layer!=(unsigned)waterLayer||!core->busRead8(core,swim))
            {memset(last,0,sizeof(last));continue;}
            if(!waterStarts++)checkBed(waterLayer);
        }
        else assert(!lv.layer);
        struct ActorView v=actors();unsigned live=0,distinct=0,needMap=0;
        for(unsigned i=0;i<3;i++)
        {
            if(!(v.mask&(1u<<i))) { memset(&last[i],0,sizeof(last[i])); walkGeneration[i]=0;walkArt[i]=0;continue; }
            if(walkGeneration[i]!=v.generation[i]) { walkGeneration[i]=0; walkArt[i]=0; }
            unsigned q=presentationIndex(p,n,presentationSpecies(i));struct PresentationTarget *a=&p[q];
            if(waterLayer>=0)
            {
                assert(layerFish(a->species));
                assert((core->busRead32(core,rosterAddr+28*i+4)>>27&3)==(unsigned)waterLayer);
            }
            a->admitted++;live++;distinct|=1u<<q;
            unsigned sprite=spritesAddr+0x44*core->busRead8(core,rosterAddr+28*i+21);
            assert(core->busRead32(core,sprite+0x0c)==a->pictures);
            assert(core->busRead32(core,sprite+0x08)==a->animationTable);
            assert(core->busRead8(core,sprite+0x3f)&0x40);
            unsigned a0=core->busRead16(core,sprite),a1=core->busRead16(core,sprite+2),a2=core->busRead16(core,sprite+4);
            assert((a0>>14)==0 && (a1>>14)==2);
            if(t%5 || qualified(a))continue;
            if((core->busRead8(core,sprite+0x3e)&4) || (core->busRead8(core,sprite+0x3f)&4) || (core->busRead32(core,fade+12)&0x80000000u))continue;
            int x=a1&511,y=a0&255;
            if(x>=256)x-=512;if(y>=160)y-=256;
            if(x<0 || y<0 || x+32>240 || y+32>160)continue;
            if((a0&0x0300)!=0 || (a0&0x0c00)==0x0800 || (a0&0x2000))continue;
            if(!presentationOam(sprite,oamTable,a0,a1,a2))continue;
            unsigned tile=a2&1023,start=core->busRead16(core,sprite+0x40),tag=(0xce00+0x4000+a->species)&0xffff,range=0;
            while(range<64 && core->busRead16(core,tileTags+2*range)!=tag)range++;
            assert(range<64 && core->busRead16(core,tileRanges+4*range)==start);
            unsigned count=core->busRead16(core,tileRanges+4*range+2);
            assert(count==16*(1+a->frameCount));
            assert(tile>=start+16 && !((tile-start)%16) && tile+16<=start+count && tile+16<=1024);
            for(unsigned k=start;k<start+count;k++)
                assert(core->busRead8(core,bitmap+k/8)&(1u<<(k%8)));
            for(unsigned k=0;k<64;k++)
            {
                if(k==range || core->busRead16(core,tileTags+2*k)==0xffff)continue;
                unsigned other=core->busRead16(core,tileRanges+4*k);
                unsigned length=core->busRead16(core,tileRanges+4*k+2);
                assert(!length || other>=start+count || other+length<=start);
            }
            assert((core->busRead16(core,0x04000000)&0x1040)==0x1040);
            unsigned ink=0,colors=0,match=1;uint32_t hash=2166136261u;
            for(unsigned k=0;k<512;k+=2)
            {
                unsigned w=core->busRead16(core,0x06010000+tile*32+k);
                ink|=w;hash=(hash^w)*16777619u;
            }
            unsigned palette=a2>>12,normalMatch=1;
            for(unsigned k=1;k<16;k++)
            {
                unsigned c=core->busRead16(core,0x05000200+palette*32+k*2);
                colors|=c;
                match&=c==core->busRead16(core,faded+0x200+palette*32+k*2);
                normalMatch&=core->busRead16(core,unfaded+0x200+palette*32+k*2)==core->busRead16(core,a->normalPalette+k*2);
            }
            if(!ink || !colors || !match || (waterLayer>=0&&!normalMatch))continue;
            if(waterLayer>=0&&(!a->visible||restoredGeneration[i]==v.generation[i]))
            {
                unsigned obj=objectsAddr+36*core->busRead8(core,rosterAddr+28*i+20);
                // Read-only native habitat predicate verifies the ready
                // stream and actual loaded map, not merely tile artwork.
                assert(fixtureCall("AtlasField_Habitable",(const uint32_t[]){obj,v.x[i],v.y[i]},3));
            }
            unsigned frameIndex=(tile-start)/16-1;
            assert(frameIndex<a->frameCount && hash==a->expected[frameIndex]);
            if(!a->visible){snprintf(path,sizeof(path),"build/atlas-emulator/presentation-%u.ppm",a->species);shot(path);}
            a->visible++;
            a->paletteVerified|=normalMatch;
            if(restoredGeneration[i]==v.generation[i])
            {
                if(!a->shownAfterRestore)
                {
                    if(waterLayer>=0)checkBed(waterLayer);
                    snprintf(path,sizeof(path),"build/atlas-emulator/restored-%u.ppm",a->species);shot(path);
                }
                a->shownAfterRestore++;
            }
            unsigned animNum=core->busRead8(core,sprite+0x2a);
            if(last[i].generation==v.generation[i] && animNum>=4 && animNum<8 && last[i].anim==animNum)
            {
                if(last[i].tile!=tile-start)
                {
                    a->animated++;walkGeneration[i]=v.generation[i];
                    // Some aquatic direction pairs have truly identical
                    // source art, even when other directions differ. Count
                    // an exact source pair tile transition, not fake pixel
                    // change. Only observed directions are certified.
                    if(waterLayer>=0 && last[i].tile>=16 && !(last[i].tile%16))
                    {
                        unsigned previousFrame=last[i].tile/16-1;
                        if(previousFrame<a->frameCount && (previousFrame^1u)==frameIndex
                           && a->expected[previousFrame]==a->expected[frameIndex] && last[i].hash==hash)
                        {a->identicalWalk++;walkArt[i]=1;}
                    }
                }
                if(last[i].hash!=hash){a->art++;walkArt[i]=1;}
            }
            last[i]=(struct PresentationLast){v.generation[i],hash,tile-start,animNum};
            needMap|=walkGeneration[i]==v.generation[i] && (walkArt[i] || !a->requiresArtChange) && !a->shownAfterRestore;
        }
        if(live>maxLive)maxLive=live;
        unsigned sheets=__builtin_popcount(distinct);if(sheets>maxDistinct)maxDistinct=sheets;
        if(needMap && t>=nextMap && (waterLayer!=1||core->busRead16(core,layerBreath)>(alternate?120:200)))
        {
            frames(0,32);settle();
            if(waterLayer>=0 && (!!core->busRead16(core,layerBreath)!=(unsigned)waterLayer))continue;
            press(8);waitForStartMenu();
            struct ActorView before=actors();
            for(unsigned i=0;core->busRead8(core,cursor)!=0 && i<8;i++)press(64);
            assert(core->busRead8(core,cursor)==0);
            press(1);for(unsigned f=0;!core->busRead8(core,mapActive) && f<600;f++)frames(0,1);
            assert(core->busRead8(core,mapActive));
            // The revised chart renders incrementally after asserting active.
            // Wait for a real usable chart before issuing the ordinary B key.
            mapWait();
            press(2);waitForStartMenu();assert(!core->busRead8(core,mapActive));
            struct ActorView after=actors();
            if(waterLayer>=0)assert(!!core->busRead16(core,layerBreath)==(unsigned)waterLayer);
            for(unsigned i=0;i<3;i++)if(before.mask&(1u<<i))
            {
                assert((after.mask&(1u<<i)) && after.generation[i]==before.generation[i]);
                unsigned q=presentationIndex(p,n,presentationSpecies(i));
                unsigned sprite=spritesAddr+0x44*core->busRead8(core,rosterAddr+28*i+21);
                assert(core->busRead32(core,sprite+0x0c)==p[q].pictures);
                if(walkGeneration[i]==before.generation[i] && (walkArt[i] || !p[q].requiresArtChange))
                {p[q].restored++;restoredGeneration[i]=after.generation[i];}
            }
            press(2);settle();
            nextMap=t+120;memset(last,0,sizeof(last));
        }
        unsigned complete=1;
        for(unsigned i=0;i<n;i++)complete&=qualified(&p[i]);
        if(complete && t>=1200)break;
    }
presentationReport:;
    // Do not let the last partial frame escape the bounded check when the
    // tour stops at its iteration limit.
    for(unsigned t=0;incompleteSince && t<6;t++){frames(0,1);observeLayers();}
    assert(!incompleteSince);
    printf("PRESENTATION transaction_frames=%u maximum_unresolved_frames=%u\n",incompleteEvents,incompleteMax);
    unsigned passed=1;
    for(unsigned i=0;i<n;i++)
    {
        unsigned ok=qualified(&p[i]);
        printf("PRESENTATION species=%u admitted=%u oam_ink=%u anim_change=%u art_change=%u restored=%u post_restore=%u normal_palette=%u",p[i].species,p[i].admitted,p[i].visible,p[i].animated,p[i].art,p[i].restored,p[i].shownAfterRestore,p[i].paletteVerified);
        if(waterLayer>=0)printf(" medium=water layer=%s identical_art_walk=%u",waterLayer?"underwater":"surface",p[i].identicalWalk);
        printf(" %s\n",ok?"PASS":"UNOBSERVED");
        passed&=ok;
    }
    printf("PRESENTATION PRESSURE peak_live=%u peak_distinct_sheets=%u\n",maxLive,maxDistinct);
    return passed?0:3;
}

#include "emulator_native_call.inc"
#include "emulator_protection.inc"
#include "emulator_duel.inc"
#include "emulator_territory_fixture.inc"
#include "emulator_rally.inc"
#include "emulator_map.inc"
#include "emulator_habitat.inc"
#include "emulator_roster500_water.inc"
#include "emulator_volcano_habitat.inc"
#include "emulator_transport.inc"
#include "emulator_transport_water.inc"
#include "emulator_transport_dive.inc"
#include "emulator_transport_sky.inc"
#include "emulator_transport_spatial.inc"
#include "emulator_terrain_richness.inc"
#include "emulator_activity.inc"
#include "emulator_mountain_caves.inc"
#include "emulator_transitions.inc"
#include "emulator_hydraulic.inc"
#include "emulator_rock_frames.inc"
#include "emulator_linked_terrain.inc"
#include "emulator_seabed.inc"
#include "emulator_underwater_polish.inc"
#include "emulator_deep_ocean.inc"
#include "emulator_mountain_landform.inc"
#include "emulator_mountain_biome.inc"
#include "emulator_water_polish.inc"
#include "emulator_coast_morphology.inc"
#include "emulator_grove53.inc"
#include "emulator_terrain54.inc"
#include "emulator_waterfall.inc"
#include "emulator_gorge.inc"
#include "emulator_elevated_waterfall.inc"
#include "emulator_cave_landform.inc"
#include "emulator_crop_denial.inc"
#include "emulator_first_aid.inc"

#include "emulator_cave_ladder.inc"
int main(int argc,char **argv)
{
    unsigned frame;
    uint32_t stage,sav1,sav3,statePtr,savePtr,mapActive;
    unsigned char before[1456],after[1456];
    assert(argc==3 || argc==4);setbuf(stdout,NULL);mLogSetDefaultLogger(&logger);symbolFile=argv[2];
    stage=symbol("gAtlasCreationState");sav1=symbol("gSaveBlock1Ptr");sav3=symbol("gSaveBlock3Ptr");mapActive=symbol("gAtlasMapActive");
    creationStateAddr=stage;planStageAddr=symbol("sStage");profilingGeneration=1;
    rosterAddr=symbol("sAtlasActorRoster");objectsAddr=symbol("gObjectEvents");spritesAddr=symbol("gSprites");
    tileBitmap=symbol("sSpriteTileAllocBitmap");tileTags=symbol("sSpriteTileRangeTags");tileRanges=symbol("sSpriteTileRanges");paletteTags=symbol("sSpritePaletteTags");
    core=mCoreFind(argv[1]);assert(core&&core->init(core));mCoreInitConfig(core,NULL);
    core->setVideoBuffer(core,pixels,240);assert(mCoreLoadFile(core,argv[1]));assert(mCoreAutoloadSave(core));
    int waterAlt=argc==4 && !strncmp(argv[3],"--water-presentation-alt=",25);
    int deepAlt=argc==4 && !strncmp(argv[3],"--deep-presentation-alt=",24);
    int waterPresentation=argc==4 && (!strncmp(argv[3],"--water-presentation=",21)||waterAlt);
    int deepPresentation=argc==4 && (!strncmp(argv[3],"--deep-presentation=",20)||deepAlt);
    int presentation=argc==4 && (!strncmp(argv[3],"--presentation=",15)||waterPresentation||deepPresentation);
    int population=argc==4 && !strcmp(argv[3],"--population");
    int smokeRtc=argc==4 && !strncmp(argv[3],"--smoke-rtc=",12);
    int mapRevamp=argc==4 && !strcmp(argv[3],"--map-revamp");
    int habitatSand=argc==4 && !strcmp(argv[3],"--habitat-sand");
    int habitatPenguin=argc==4 && !strcmp(argv[3],"--habitat-penguin");
    int habitatWoodland=argc==4 && !strcmp(argv[3],"--habitat-woodland");
    int riverMarill=argc==4 && !strcmp(argv[3],"--river-marill");
    int roster500Water=argc==4 && !strcmp(argv[3],"--roster500-water");
    int mountainCaveVisual=argc==4 && !strcmp(argv[3],"--mountain-cave-visual");
    int terrainTransitions=argc==4 && !strcmp(argv[3],"--terrain-transitions");
    int hydraulicVisual=argc==4 && !strcmp(argv[3],"--hydraulic-visual");
    int rockFramesVisual=argc==4 && !strcmp(argv[3],"--rock-frames-visual");
    int linkedTerrainVisual=argc==4 && !strcmp(argv[3],"--linked-terrain-visual");
    int elevatedVisual=argc==4 && !strcmp(argv[3],"--elevated-waterfall-visual");
    int caveLandformVisual=argc==4&&!strcmp(argv[3],"--cave-landform-visual");
    int gorgeVisual=argc==4 && !strcmp(argv[3],"--gorge-visual");
    int waterfallVisual=argc==4 && !strcmp(argv[3],"--waterfall-visual");
    int seabedVisual=argc==4 && !strcmp(argv[3],"--seabed-visual");
    int underwaterPolish=argc==4 && !strcmp(argv[3],"--underwater-polish-visual");
    int deepOcean=argc==4 && !strcmp(argv[3],"--deep-ocean-visual");
    int deepOceanRestore=argc==4 && !strcmp(argv[3],"--deep-ocean-restore");
    int terrain54Visual=argc==4 && !strcmp(argv[3],"--terrain54-visual");
    int groveVisual=argc==4 && !strcmp(argv[3],"--grove-visual");
    int beachVisual=argc==4 && !strcmp(argv[3],"--beach-vegetation-visual");
    int coastMorph=beachVisual || (argc==4 && !strcmp(argv[3],"--coast-morphology-visual"));
    int waterPolish=argc==4 && !strcmp(argv[3],"--water-polish-visual");
    int mountainBiome=argc==4 && !strcmp(argv[3],"--mountain-biome-visual");
    int mountainPair=argc==4 && !strcmp(argv[3],"--mountain-landform-pair");
    int mountainLandform=mountainPair||(argc==4 && !strcmp(argv[3],"--mountain-landform-visual"));
    int caveTourMode=argc==4 && !strcmp(argv[3],"--caves");
    int terrainLandVisual=argc==4 && !strcmp(argv[3],"--terrain-land-visual");
    int terrainWaterVisual=argc==4 && !strcmp(argv[3],"--terrain-water-visual");
    int transportSpatial=argc==4 && !strcmp(argv[3],"--transport-spatial");
    int transportSkyWater=argc==4 && !strcmp(argv[3],"--transport-sky-water");
    int transportSky=transportSkyWater||(argc==4 && !strcmp(argv[3],"--transport-sky"));
    int transportDive=argc==4 && !strcmp(argv[3],"--transport-dive");
    int transportWater=argc==4 && !strcmp(argv[3],"--transport-water");
    int transportRamp=argc==4 && !strcmp(argv[3],"--transport-ramp");
    int transportGround=argc==4 && (!strcmp(argv[3],"--transport-ground")||transportRamp);
    int habitatVolcano=argc==4 && !strcmp(argv[3],"--habitat-volcano");
    int mapV2Fixture=argc==4 && !strcmp(argv[3],"--map-v2-continue-fixture");
    int waterFood=argc==4 && !strcmp(argv[3],"--water-food");
    int landFood=argc==4 && (!strcmp(argv[3],"--land-food") || !strncmp(argv[3],"--land-food-rtc=",16));
    int cooperation=argc==4 && !strcmp(argv[3],"--cooperation");
    int cooperationWaterFixture=argc==4 && !strcmp(argv[3],"--cooperation-water-fixture");
    int rallyFixture=argc==4 && !strcmp(argv[3],"--rally-fixture");
    int rally=argc==4 && (rallyFixture || !strcmp(argv[3],"--rally"));
    int prideControlled=argc==4 && !strcmp(argv[3],"--pride-controlled");
    int duelControlled=argc==4 && !strcmp(argv[3],"--duel-controlled");
    prideFixture=argc==4 && !strcmp(argv[3],"--pride-guard-fixture");
    int prideGuard=argc==4 && (prideFixture || !strcmp(argv[3],"--pride-guard"));
    int group=argc==4 && (prideGuard || cooperation || cooperationWaterFixture || !strcmp(argv[3],"--group") || !strncmp(argv[3],"--group-rtc=",12));
    warningFixture=argc==4 && !strcmp(argv[3],"--rival-warning-fixture");
    warningResponseFixture=argc==4 && !strcmp(argv[3],"--rival-warning-response");
    warningTour=argc==4 && (warningResponseFixture || warningFixture || !strcmp(argv[3],"--rival-warning"));
    int predationEscape=argc==4 && !strcmp(argv[3],"--predation-escape");
    int rivalryCoast=argc==4 && !strcmp(argv[3],"--rivalry-coast");
    int predation=argc==4 && (warningTour || rivalryCoast || predationEscape || !strcmp(argv[3],"--predation") || !strncmp(argv[3],"--predation-rtc=",16));
    int berryFood=argc==4 && !strcmp(argv[3],"--berry-food");
    int dive=argc==4 && !strcmp(argv[3],"--dive");
    int surfaceSwim=argc==4 && !strcmp(argv[3],"--swim");
    int underwater=argc==4 && (!strcmp(argv[3],"--underwater") || !strncmp(argv[3],"--underwater-rtc=",17));
    int aquatic=argc==4 && !strcmp(argv[3],"--aquatic");
    int large=argc==4 && !strcmp(argv[3],"--large");
    int wildlife=argc==4 && (!strcmp(argv[3],"--wildlife") || !strncmp(argv[3],"--wildlife-rtc=",15));
    int forage=argc==4 && !strcmp(argv[3],"--forage");
    int duel=argc==4 && !strcmp(argv[3],"--duel");
    int social=argc==4 && !strcmp(argv[3],"--social");
    if(smokeRtc || presentation || rally || prideControlled || duelControlled || group || predation || landFood || berryFood || waterFood || underwater || dive || surfaceSwim || aquatic || large || population || wildlife || forage || social || duel || mapRevamp || mapV2Fixture || habitatSand || habitatPenguin || habitatWoodland || riverMarill || roster500Water || habitatVolcano || transportGround || transportWater || transportDive || transportSky || transportSpatial || terrainLandVisual || terrainWaterVisual || mountainCaveVisual || caveTourMode || terrainTransitions || hydraulicVisual || rockFramesVisual || linkedTerrainVisual || seabedVisual || underwaterPolish || deepOcean || deepOceanRestore || mountainLandform || mountainBiome || waterPolish || coastMorph || groveVisual || terrain54Visual || waterfallVisual || gorgeVisual || elevatedVisual || caveLandformVisual)
    {
        core->rtc.override=RTC_FIXED;
        core->rtc.value=transportSkyWater ? 1744718405000LL : (transportSky || transportSpatial) ? 1744718479000LL : (transportGround || transportWater || transportDive || terrainLandVisual || mountainCaveVisual || mountainLandform || mountainBiome || waterPolish || coastMorph || groveVisual || terrain54Visual || caveTourMode || terrainTransitions || hydraulicVisual || rockFramesVisual || linkedTerrainVisual || waterfallVisual || gorgeVisual || elevatedVisual || caveLandformVisual) ? 1744718405000LL : (rally && !rallyFixture) ? 1744718479000LL : cooperationWaterFixture ? 1744718435000LL : duel ? 1744718465000LL : (social || wildlife || landFood || group || prideControlled || duelControlled || rally || habitatPenguin || roster500Water) ? 1744718405000LL : (forage || berryFood || predation || habitatSand || habitatWoodland) ? 1744718479000LL : 1744718435000LL;
        if(waterfallVisual||gorgeVisual||elevatedVisual||caveLandformVisual||mountainBiome||waterPolish||coastMorph||groveVisual||terrain54Visual)
        {
            const char *rtc=getenv(terrain54Visual?"ATLAS_TERRAIN54_RTC":groveVisual?"ATLAS_GROVE_RTC":beachVisual?"ATLAS_BEACH_RTC":coastMorph?"ATLAS_COAST_MORPH_RTC":waterPolish?"ATLAS_WATER_POLISH_RTC":mountainBiome?"ATLAS_MOUNTAIN_BIOME_RTC":caveLandformVisual?"ATLAS_CAVE_LANDFORM_RTC":elevatedVisual?"ATLAS_ELEVATED_WATERFALL_RTC":gorgeVisual?"ATLAS_GORGE_RTC":"ATLAS_WATERFALL_RTC");
            if(waterPolish&&!rtc){
                const char *part=getenv("ATLAS_WATER_POLISH_PART");
                if(part&&!strcmp(part,"rapid"))core->rtc.value=1744718435000LL;
            }
            if(rtc){
                char *end;long long value=strtoll(rtc,&end,10);
                assert(end!=rtc&&!*end&&value>0);core->rtc.value=value;
            }
        }
        if(mapRevamp && getenv("ATLAS_PIN_CUE"))
            core->rtc.value = !strcmp(getenv("ATLAS_PIN_CUE"),"layers") ? 1744718435000LL : 1798905600000LL;
        if(smokeRtc)
        {
            char *end;long long value=strtoll(argv[3]+12,&end,10);
            assert(end!=argv[3]+12 && !*end && value>0);core->rtc.value=value;
        }
        if(landFood && !strncmp(argv[3],"--land-food-rtc=",16))
        {
            char *end;long long value=strtoll(argv[3]+16,&end,10);
            assert(end!=argv[3]+16 && !*end && value>0);core->rtc.value=value;
        }
        if(group && !strncmp(argv[3],"--group-rtc=",12))
        {
            char *end;long long value=strtoll(argv[3]+12,&end,10);
            assert(end!=argv[3]+12 && !*end && value>0);core->rtc.value=value;
        }
        if(predation && !strncmp(argv[3],"--predation-rtc=",16))
        {
            char *end;long long value=strtoll(argv[3]+16,&end,10);
            assert(end!=argv[3]+16 && !*end && value>0);core->rtc.value=value;
        }
        if(underwater && !strncmp(argv[3],"--underwater-rtc=",17))
        {
            char *end;long long value=strtoll(argv[3]+17,&end,10);
            assert(end!=argv[3]+17 && !*end && value>0);core->rtc.value=value;
        }
        if(wildlife && !strncmp(argv[3],"--wildlife-rtc=",15))
        {
            char *end;
            long long value=strtoll(argv[3]+15,&end,10);
            assert(end!=argv[3]+15 && !*end && value>0);
            core->rtc.value=value;
        }
        printf("Fixed test RTC %lld\n",(long long)core->rtc.value);
    }
    core->reset(core);
    unsigned generating=0;
    for(frame=0;frame<18000;frame++)
    {
        unsigned keys=0;
        if(frame<1200 && frame%60<2)keys=(frame%120<60)?8:1;
        frames(keys,1);
        if (!generating && core->busRead8(core,stage)==1) generating=elapsedFrames;
        if(core->busRead8(core,stage)==3)break;
        if(frame%1200==0)printf("frame %u creation stage %u\n",frame,core->busRead8(core,stage));
    }
    shot("build/atlas-emulator/startup.ppm");
    assert(frame<18000 && generating);settle();
    unsigned newGameFrames=elapsedFrames-generating;
    profilingGeneration=0;printGenerationProfile("New Game");
    assert(newGameFrames<7167); // two minutes at GBA speed, including field readiness
    frames(0,60);
    savePtr=core->busRead32(core,sav1);statePtr=core->busRead32(core,sav3);
    assert(savePtr>=0x02000000&&savePtr<0x02040000);
    assert(core->busRead32(core,statePtr)==0x41544C53);
    assert(core->busRead8(core,statePtr+15)>0);
    shot("build/atlas-emulator/world.ppm");
    printf("WORLD SEED %u\n",core->busRead32(core,symbol("gAtlasWorldSeed")));
    unsigned worldGeneration=core->busRead16(core,symbol("sAtlasGenerationVersion"));
    printf("WORLD GENERATION %u\n",worldGeneration);
    const char *expectedGeneration=getenv("ATLAS_EXPECT_GENERATION");
    if(expectedGeneration){
        char *end;long expected=strtol(expectedGeneration,&end,10);
        assert(end!=expectedGeneration&&!*end&&(expected>=34&&expected<=ATLAS_GENERATION_VERSION));
        assert(worldGeneration==(unsigned)expected);
        printf("PASS selected New Game generation %u\n",worldGeneration);
    }
    printf("PASS native world entry at frame %u, position %d,%d, visited chunks %u\n",frame,(int16_t)core->busRead16(core,savePtr),(int16_t)core->busRead16(core,savePtr+2),core->busRead8(core,statePtr+15));
    printf("PASS native world readiness: %.3f emulated GBA seconds\n",newGameFrames/59.72750057);
    if(wildlife && getenv("ATLAS_FIRST_AID")){int result=firstAidNaturalTour();core->deinit(core);return result;}
    if(wildlife && getenv("ATLAS_CROP_DENIAL")){cropDenialTour();core->deinit(core);return 0;}
    if(mapRevamp){mapRevampTour(sav1);core->deinit(core);return 0;}
    if(habitatSand || habitatPenguin || habitatWoodland){int result=habitatObservation(habitatWoodland?2:habitatPenguin?1:0);core->deinit(core);return result;}
    if(riverMarill){int result=riverMarillTour();core->deinit(core);return result;}
    if(roster500Water){int result=roster500WaterTour();core->deinit(core);return result;}
    if(caveLandformVisual){int result=caveLandformVisualTour();core->deinit(core);return result;}
    if(elevatedVisual){int result=elevatedWaterfallTour();core->deinit(core);return result;}
    if(gorgeVisual){int result=gorgeVisualTour();core->deinit(core);return result;}
    if(waterfallVisual){int result=waterfallVisualTour();core->deinit(core);return result;}
    if(seabedVisual){int result=seabedVisualTour();core->deinit(core);return result;}
    if(underwaterPolish){int result=underwaterPolishVisualTour();core->deinit(core);return result;}
    if(deepOcean){int result=deepOceanVisualTour();core->deinit(core);return result;}
    if(deepOceanRestore){int result=deepOceanRestoreTour();core->deinit(core);return result;}
    if(terrain54Visual){int result=terrain54VisualTour();core->deinit(core);return result;}
    if(groveVisual){int result=groveVisualTour();core->deinit(core);return result;}
    if(coastMorph){int result=coastMorphologyTour(beachVisual);core->deinit(core);return result;}
    if(waterPolish){int result=waterPolishVisualTour();core->deinit(core);return result;}
    if(mountainBiome){int result=mountainBiomeVisualTour();core->deinit(core);return result;}
    if(mountainLandform){int result=mountainPair?mountainLandformPairTour():mountainLandformVisualTour();core->deinit(core);return result;}
    if(linkedTerrainVisual){int result=linkedTerrainVisualTour();core->deinit(core);return result;}
    if(rockFramesVisual){int result=rockFramesVisualTour();core->deinit(core);return result;}
    if(hydraulicVisual){int result=hydraulicVisualTour();core->deinit(core);return result;}
    if(terrainTransitions){int result=terrainTransitionsTour();core->deinit(core);return result;}
    if(mountainCaveVisual){int result=mountainCaveVisualTour();core->deinit(core);return result;}
    if(terrainLandVisual||terrainWaterVisual){int result=terrainLandVisual?terrainLandVisualTour():terrainWaterVisualTour();core->deinit(core);return result;}
    if(transportSpatial){int result=transportSpatialTour();core->deinit(core);return result;}
    if(transportSky){int result=transportSkyTour(transportSkyWater);core->deinit(core);return result;}
    if(transportDive){int result=transportDiveTour();core->deinit(core);return result;}
    if(transportWater){int result=transportWaterTour();core->deinit(core);return result;}
    if(transportGround){int result=transportGroundTour(transportRamp);core->deinit(core);return result;}
    if(habitatVolcano){int result=volcanoHabitatTour();core->deinit(core);return result;}
    if(mapV2Fixture){mapV2ContinueFixture(sav1);core->deinit(core);return 0;}
    if(rally){int result=rallyTour(rallyFixture);core->deinit(core);return result;}
    if(prideControlled){int result=prideControlledTour();core->deinit(core);return result;}
    if(duelControlled){int result=duelControlledTour();core->deinit(core);return result;}
    if(presentation){int result=presentationTour(argv[3]+(waterAlt?25:deepAlt?24:waterPresentation?21:deepPresentation?20:15),waterPresentation?0:deepPresentation?1:-1,waterAlt||deepAlt);core->deinit(core);return result;}
    if(group){int result=groupTour(prideGuard?4:cooperation?1:cooperationWaterFixture?3:0);core->deinit(core);return result;}
    if(predation){int result=rivalryTour(predationEscape,rivalryCoast);core->deinit(core);return result;}
    if(landFood || berryFood){int result=landFoodTour(berryFood);core->deinit(core);return result;}
    if(waterFood){int result=waterFoodTour();core->deinit(core);return result;}
    if(underwater){int result=underwaterTour();core->deinit(core);return result;}
    if(dive || aquatic || large || population || wildlife || forage || social || duel)
    {
        if(dive) diveTour();
        else if(aquatic) aquaticTour();
        else if(duel) duelTour();
        else if(social) socialTour();
        else if(forage) forageTour();
        else if(population) populationTour(sav1);
        else wildlifeTour(large);
        core->deinit(core);
        return 0;
    }
    if (surfaceSwim)
    {
        swimTour(sav1);
        core->deinit(core);
        return 0;
    }
    if (argc==4 && !strcmp(argv[3],"--opening"))
    {
        openingTour(sav1);
        core->deinit(core);
        return 0;
    }
    if (argc==4 && !strcmp(argv[3],"--caves"))
    {
        assert(core->busRead16(core,symbol("sAtlasGenerationVersion"))>=30);
        shoreTour(sav1,23);
        core->deinit(core);
        return 0;
    }
    if (argc==4 && !strcmp(argv[3],"--planet"))
    {
        assert(core->busRead16(core,symbol("sAtlasGenerationVersion"))==worldGeneration && worldGeneration>=34 && worldGeneration<=ATLAS_GENERATION_VERSION);
        assert(core->busRead16(core,symbol("gAtlasPlanStats")+8)==1345);
        shoreTour(sav1,29);
        core->deinit(core);
        return 0;
    }
    if (argc==4 && !strcmp(argv[3],"--passes"))
    {
        assert(core->busRead16(core,symbol("sAtlasGenerationVersion"))>=29);
        shoreTour(sav1,22);
        core->deinit(core);
        return 0;
    }
    if (argc==4 && !strcmp(argv[3],"--cascades"))
    {
        assert(core->busRead16(core,symbol("sAtlasGenerationVersion"))>=28);
        shoreTour(sav1,21);
        core->deinit(core);
        return 0;
    }
    if (argc==4 && !strcmp(argv[3],"--ford"))
    {
        shoreTour(sav1,28);
        core->deinit(core);
        return 0;
    }
    if (argc==4 && (!strcmp(argv[3],"--crossing") || !strcmp(argv[3],"--crossing-ns")))
    {
        shoreTour(sav1,!strcmp(argv[3],"--crossing-ns")?27:26);
        core->deinit(core);
        return 0;
    }
    if (argc==4 && !strcmp(argv[3],"--taiga"))
    {
        shoreTour(sav1,25);
        core->deinit(core);
        return 0;
    }
    if (argc==4 && !strcmp(argv[3],"--climb"))
    {
        shoreTour(sav1,24);
        core->deinit(core);
        return 0;
    }
    if (argc==4 && !strcmp(argv[3],"--floodplains"))
    {
        assert(core->busRead16(core,symbol("sAtlasGenerationVersion"))>=17);
        shoreTour(sav1,20);
        core->deinit(core);
        return 0;
    }
    if(argc==4 && (!strcmp(argv[3],"--materials") || !strcmp(argv[3],"--mesa") || !strcmp(argv[3],"--headwaters") || !strcmp(argv[3],"--coasts") || !strcmp(argv[3],"--rock-sand") || !strcmp(argv[3],"--karst") || !strcmp(argv[3],"--snowline") || !strcmp(argv[3],"--landmarks") || !strcmp(argv[3],"--canyons") || !strcmp(argv[3],"--wetlands") || !strcmp(argv[3],"--lakes") || !strcmp(argv[3],"--distributaries") || !strcmp(argv[3],"--rivers") || !strcmp(argv[3],"--forests") || !strcmp(argv[3],"--blooms") || !strcmp(argv[3],"--ice") || !strcmp(argv[3],"--corners") || !strcmp(argv[3],"--material-corners") || !strcmp(argv[3],"--hills")))
    {
        unsigned focus=!strcmp(argv[3],"--materials")?1:!strcmp(argv[3],"--mesa")?2:!strcmp(argv[3],"--headwaters")?3:!strcmp(argv[3],"--coasts")?4:!strcmp(argv[3],"--rock-sand")?5:!strcmp(argv[3],"--karst")?6:!strcmp(argv[3],"--snowline")?7:!strcmp(argv[3],"--landmarks")?8:!strcmp(argv[3],"--canyons")?9:!strcmp(argv[3],"--wetlands")?10:!strcmp(argv[3],"--lakes")?11:!strcmp(argv[3],"--distributaries")?12:!strcmp(argv[3],"--rivers")?13:!strcmp(argv[3],"--forests")?14:!strcmp(argv[3],"--blooms")?15:!strcmp(argv[3],"--ice")?16:!strcmp(argv[3],"--corners")?17:!strcmp(argv[3],"--material-corners")?18:19;
        assert(core->busRead16(core,symbol("sAtlasGenerationVersion"))>=(focus==1 || focus==5 || focus==7?14:focus==2?20:focus==3?21:focus==4?22:focus==9?24:focus==10?25:focus==11?3:focus==12?26:focus==13?3:focus==14?7:focus==18?14:focus==19?27:(focus==15 || focus==16 || focus==17)?3:23));
        shoreTour(sav1,focus);
        core->deinit(core);return 0;
    }
    if (argc==4 && !smokeRtc)
    {
        FILE *f=fopen(argv[3],"wb");assert(f);
        bytes(statePtr,before,sizeof(before));assert(fwrite(before,1,sizeof(before),f)==sizeof(before));fclose(f);
        printf("SNAPSHOT schema=%u seed=%08x position=%u,%u\n",core->busRead16(core,statePtr+12),core->busRead32(core,statePtr+4),core->busRead16(core,savePtr),core->busRead16(core,savePtr+2));
        printf("SNAPSHOT generation=%u ready_seconds=%.4f\n",core->busRead16(core,symbol("sAtlasGenerationVersion")),newGameFrames/59.72750057);
        uint32_t stats=symbol("gAtlasPlanStats");
        printf("CHECKSUM %08x HABITAT %08x\n",core->busRead32(core,stats+4),core->busRead32(core,stats+24));
        uint32_t layout=core->busRead32(core,symbol("gBackupMapLayout")+8),terrainHash=2166136261u;
        unsigned blades=0, roots=0;
        int px=(int16_t)core->busRead16(core,savePtr)+7,py=(int16_t)core->busRead16(core,savePtr+2)+7;
        for(int dy=-4;dy<=4;dy++)for(int dx=-6;dx<=6;dx++)
        {
            uint32_t address=layout+((py+dy)*35+px+dx)*2;
            unsigned tile=core->busRead16(core,address);
            // The extra row on either side of this view is in the loaded map.
            // Include it when a grass column crosses the screenshot boundary.
            if ((tile&1023)==900 || (tile&1023)==223)
            {
                unsigned below=core->busRead16(core,address+35*2)&1023;
                assert(!(tile&0xC00));
                if ((tile&1023)==900)
                {
                    assert(below==900 || below==223);
                    blades++;
                }
                else
                {
                    assert((core->busRead16(core,address-35*2)&1023)==900);
                    assert(below!=900 && below!=223);
                    roots++;
                }
            }
            terrainHash=(terrainHash^(tile&255))*16777619u;
            terrainHash=(terrainHash^(tile>>8))*16777619u;
        }
        if (blades || roots)
            printf("PASS visible wetland groups: %u blades and %u roots with valid neighbors\n",blades,roots);
        printf("TERRAIN %08x\n",terrainHash);
        core->deinit(core);return 0;
    }
    assert(core->busRead16(core,symbol("sAtlasGenerationVersion"))==worldGeneration && worldGeneration>=34 && worldGeneration<=ATLAS_GENERATION_VERSION);
    assert(core->busRead16(core,symbol("gAtlasPlanStats")+8)==1345);
    printf("PASS native generation %u macro atlas: 1345/4608 land cells (29.19 percent)\n",core->busRead16(core,symbol("sAtlasGenerationVersion")));
    fieldWeather();
    placeNames();
    nativeAnimations();
    struct ActorView initial=actors();
    for (unsigned i=0;i<600&&!initial.mask;i++) {frames(0,1);initial=actors();}
    // Geography, local obstacles and creature decisions can legitimately
    // leave the initial viewport empty or its original actors stationary.
    // This loop still validates native ownership on every sample; the
    // focused habitat-penguin and aquatic tours assert actual movement.
    unsigned moved=0;
    for (unsigned tick=0;tick<1800;tick++)
    {
        frames(0,1);
        struct ActorView current=actors();
        for (unsigned i=0;i<3;i++)
            if ((initial.mask&current.mask&(1u<<i)) && initial.generation[i]==current.generation[i]
             && (initial.x[i]!=current.x[i] || initial.y[i]!=current.y[i])) moved=1;
    }
    if (!moved)
        printf("NOTE initial wildlife movement unobserved (mask %u); dedicated natural motion tests required\n",initial.mask);
    shot("build/atlas-emulator/wildlife.ppm");
    struct ActorView beforeMap=actors();
    if (moved) printf("PASS native species sprites wander with valid actor/object/sprite bindings (mask %u)\n",beforeMap.mask);
    press(8); // START
    bytes(statePtr,before,sizeof(before));frames(0,120);
    bytes(statePtr,after,sizeof(after));assert(!memcmp(before,after,sizeof(before)));
    printf("PASS start menu pauses the Atlas clock and journal\n");
    press(1);frames(0,90); // WORLD MAP
    assert(core->busRead8(core,mapActive));
    bytes(statePtr,before,sizeof(before));shot("build/atlas-emulator/player-map.ppm");
    press(512|4);frames(0,180);shot("build/atlas-emulator/admin-map.ppm"); // L+SELECT admin
    for (unsigned zoom=0;zoom<7;zoom++) {press(256);assert(core->busRead8(core,symbol("sAtlasMapZoom"))==zoom+1);} // whole longitude span
    frames(0,420); // finish coarse raster and resumable macro-river overlay
    assert(core->busRead16(core,symbol("sAtlasMapRiver"))==4608);
    shot("build/atlas-emulator/atlas-world-rivers.ppm");
    for (unsigned layer=1;layer<9;layer++)
    {
        press(8);frames(0,240);
        if (layer==7)
        {
            unsigned row=core->busRead8(core,symbol("sAtlasMapRow"));
            press(16); // short pan must be accepted while regional rendering runs
            assert(core->busRead8(core,symbol("sAtlasMapRow"))<row);
            unsigned waited=0;
            while (core->busRead8(core,symbol("sAtlasMapRow"))<25 && waited++<1200) frames(0,1);
            printf("Regional relief raster completed after %u additional frames; short pan accepted\n",waited);
        }
        assert(core->busRead8(core,symbol("sAtlasMapLayer"))==layer);
        assert(core->busRead8(core,symbol("sAtlasMapRow"))==25);
        char path[80];snprintf(path,sizeof(path),"build/atlas-emulator/admin-layer-%u.ppm",layer);shot(path);
    }
    bytes(statePtr,after,sizeof(after));assert(!memcmp(before,after,sizeof(before)));
    printf("PASS map/admin/zoom reads leave full journal and clock unchanged\n");
    press(2);assert(!core->busRead8(core,mapActive));frames(0,180);press(2);frames(0,60);
    struct ActorView afterMap=actors();
    for (unsigned i=0;i<3;i++)
        if (beforeMap.mask&(1u<<i)) assert((afterMap.mask&(1u<<i)) && afterMap.generation[i]==beforeMap.generation[i]);
    printf("PASS map return, with wildlife generation checks for mask %u\n",beforeMap.mask);
    frames(16,40);frames(0,30);actors();shot("build/atlas-emulator/movement.ppm");
    cachedCrossing(sav1);
    // Follow the real confirmation states, including an existing-file prompt.
    saveGame(1);
    shot("build/atlas-emulator/save.ppm");
    savePtr=core->busRead32(core,sav1);statePtr=core->busRead32(core,sav3);
    uint16_t x=core->busRead16(core,savePtr),y=core->busRead16(core,savePtr+2);
    bytes(statePtr,before,sizeof(before));
    core->reset(core);generating=0;memset(generationProfile,0,sizeof(generationProfile));profilingGeneration=1;
    for(frame=0;frame<18000;frame++)
    {
        unsigned keys=0;
        if(frame<1200&&frame%60<2)keys=(frame%120<60)?8:1;
        frames(keys,1);
        if (!generating && core->busRead8(core,stage)==1) generating=elapsedFrames;
        if(frame>120&&core->busRead8(core,stage)==3)break;
    }
    assert(frame<18000 && generating);settle();
    assert(core->busRead16(core,symbol("sAtlasGenerationVersion"))==worldGeneration);
    unsigned continueFrames=elapsedFrames-generating;
    profilingGeneration=0;printGenerationProfile("Continue");
    if(continueFrames>=1791)fprintf(stderr,"Continue exceeded budget: %u frames (%.3fs)\n",continueFrames,continueFrames/59.72750057);
    assert(continueFrames<1791); // thirty seconds from entering Atlas restoration
    frames(0,60);actors();shot("build/atlas-emulator/continue.ppm");
    fieldWeather();
    savePtr=core->busRead32(core,sav1);statePtr=core->busRead32(core,sav3);
    bytes(statePtr,after,sizeof(after));
    printf("restored position %d,%d; saved %d,%d; seeds %08x/%08x\n",core->busRead16(core,savePtr),core->busRead16(core,savePtr+2),x,y,*(uint32_t*)(before+4),*(uint32_t*)(after+4));
    assert(core->busRead16(core,savePtr)==x && core->busRead16(core,savePtr+2)==y);
    assert(!memcmp(before+12,after+12,2)); // schema
    assert(!memcmp(before+15,after+15,sizeof(before)-15)); // discovery, not running clock
    assert(!memcmp(before,after,8)); // seed identity
    printf("PASS native save/reset/Continue preserves seed, position and discovery\n");
    FILE *timing=fopen("build/atlas-emulator/timing.json","w");assert(timing);
    fprintf(timing,"{\"new_game_frames\":%u,\"new_game_seconds\":%.4f,\"continue_frames\":%u,\"continue_seconds\":%.4f,\"phone_measured\":false,\"timing_origin\":\"Atlas generation screen entry\"}\n",newGameFrames,newGameFrames/59.72750057,continueFrames,continueFrames/59.72750057);fclose(timing);
    printf("PASS ready-to-walk timing: New Game %.3f s; Continue %.3f s at full GBA speed (phones unmeasured)\n",newGameFrames/59.72750057,continueFrames/59.72750057);
    biomeTour(sav1);
    cancelGeoSearch(sav1);
    shoreTour(sav1,0);
    core->deinit(core);return 0;
}
