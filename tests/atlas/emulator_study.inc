// Read-only mGBA bus observations. All changes, including saving, happen
// through normal GBA input on a private test save. No roster or stat writes.
enum { STUDY_DEX_BYTES = 129, STUDY_SEEN = 13720, STUDY_CAUGHT = 13849 };

struct StudyDex {
    unsigned char seen[STUDY_DEX_BYTES], caught[STUDY_DEX_BYTES];
};

static void studyReadDex(struct StudyDex *dst)
{
    uint32_t block = core->busRead32(core,symbol("gSaveBlock1Ptr"));
    for(unsigned i=0;i<STUDY_DEX_BYTES;i++) {
        dst->seen[i] = core->busRead8(core,block+STUDY_SEEN+i);
        dst->caught[i] = core->busRead8(core,block+STUDY_CAUGHT+i);
    }
}

static unsigned studyShownText(void)
{
    uint32_t text = symbol("gStringVar4");
    return core->busRead8(core,text);
}

// Decode only the Latin characters used by these actual rendered cues.
// A missing/control glyph fails the literal comparison instead of silently
// treating it as whitespace.
static void studyDecode(uint32_t addr,char *out,unsigned capacity)
{
    for(unsigned i=0;i<capacity-1;i++) {
        unsigned c=core->busRead8(core,addr+i);
        if(c==0xff){out[i]=0;return;}
        out[i]=c>=0xbb&&c<=0xd4?'A'+c-0xbb:
               c>=0xd5&&c<=0xee?'a'+c-0xd5:
               c>=0xa1&&c<=0xaa?'0'+c-0xa1:
               c==0?' ':c==0xad?'.':c==0xae?'-':c==0xb4?39:
               c==0xb8?',':c==0xab?'!':c==0xfe?10:'?';
    }
    out[capacity-1]=0;
}

static void studyCheckEmptyHint(void)
{
    char actual[112];studyDecode(symbol("gStringVar4"),actual,sizeof actual);
    assert(strstr(actual,"\nFace it head-on, 1-3 tiles away.")!=NULL);
}
// Validate allocated tile storage and painted label extents, not just
// Win geometry. A full-width window with clipped glyphs still fails.
static unsigned studyRightmostInk(uint32_t tiles,unsigned width,unsigned row)
{
    unsigned right=0;
    for(unsigned y=9+row*16;y<9+row*16+16;y++)
    for(unsigned x=8;x<width*8;x++)
    {
        uint32_t addr=tiles+32*((y/8)*width+x/8)+(y%8)*4+(x%8)/2;
        unsigned pix=(core->busRead8(core,addr)>>((x&1)*4))&15;
        if(pix!=1 && pix!=0 && x>right) right=x;
    }
    return right;
}

static void studyCheckMenu(unsigned studyRow,unsigned count)
{
    uint32_t windows=symbol("gWindows");
    unsigned id=core->busRead8(core,symbol("sStartMenuWindowId"));
    assert(id<32);
    uint32_t w=windows+id*12;
    unsigned x=core->busRead8(core,w+1),width=core->busRead8(core,w+3);
    unsigned height=core->busRead8(core,w+4),base=core->busRead16(core,w+6);
    assert((count==6 || count==7) && width==10 && x+width==29 && height==count*2+2);
    assert(base>=8 && base+width*height<=0x107);
    for(unsigned j=0;j<32;j++) if(j!=id) {
        uint32_t other=windows+12*j;
        if(core->busRead8(core,other)!=0)continue;
        unsigned begin=core->busRead16(core,other+6);
        unsigned end=begin+core->busRead8(core,other+3)*core->busRead8(core,other+4);
        assert(base+width*height<=begin || end<=base);
    }
    uint32_t tiles=core->busRead32(core,w+8);
    unsigned mapInk=studyRightmostInk(tiles,width,0);
    unsigned studyInk=studyRightmostInk(tiles,width,studyRow);
    assert(core->busRead8(core,symbol("sCurrentStartMenuActions")+count-2)==18);
    unsigned sightingsInk=studyRightmostInk(tiles,width,count-2);
    assert(sightingsInk>=45 && sightingsInk+4<width*8);
    assert(mapInk>=56 && studyInk>=67 && studyInk+4<width*8);
    static unsigned verified=0;
    if(!verified++) {
        frames(0,32);
        printf("PASS full native labels: %u actions, %u px, tiles %u..%u; rightmost map ink %u, study ink %u\n",
               count,width*8,base,base+width*height-1,mapInk,studyInk);
        shot("build/atlas-emulator/study-menu.ppm");
    }
}

static void studyOpen(void)
{
    openStartMenu();
    uint32_t n=symbol("sNumStartMenuActions"),list=symbol("sCurrentStartMenuActions");
    uint32_t cursor=symbol("sStartMenuCursorPos"),cb=symbol("gMenuCallback");
    unsigned i, count=core->busRead8(core,n);
    for(i=0;i<count && core->busRead8(core,list+i)!=17;i++);
    assert(i<count);
    studyCheckMenu(i,count);
    for(unsigned k=0;k<count+1 && core->busRead8(core,cursor)!=i;k++) press(128);
    assert(core->busRead8(core,cursor)==i);
    press(1);
    for(unsigned k=0;k<450 && (core->busRead32(core,cb)!=(symbol("CloseFieldStudy")|1)
        || core->busRead8(core,symbol("sFieldMessageBoxMode")));k++) frames(0,1);
    assert(core->busRead32(core,cb)==(symbol("CloseFieldStudy")|1));
    assert(core->busRead8(core,symbol("sLockFieldControls")));
    if(core->busRead16(core,symbol("sBreath")) || core->busRead8(core,symbol("sSwimming"))){
        unsigned lead=studyShownText();
        if(lead==0xbb+'F'-'A'||lead==0xbb+'Y'-'A'){
            char cue[80];studyDecode(symbol("gStringVar3"),cue,sizeof cue);
            assert(strcmp(cue,"If it stays, press A to greet."));
            assert(strcmp(cue,"Wait. Up close, try A to greet."));
        }
    }
}

static void studyClose(unsigned button)
{
    press(button);
    assert(!core->busRead8(core,symbol("sLockFieldControls")));
}

// Native receipt for the exact immutable birth key, not a slot or species
// shortcut. Test observers use read-only bus access; no points are granted
// except through actual ordinary field input.
struct StudyTrustReceipt { unsigned points, cooldown, found; };
static struct StudyTrustReceipt studyTrust(const uint32_t key[4])
{
    uint32_t base=symbol("sRideTrust");
    struct StudyTrustReceipt result={0};
    for(unsigned n=0;n<4;n++){
        uint32_t entry=base+20*n;
        if(!core->busRead16(core,entry+12))continue;
        unsigned same=1;
        for(unsigned k=0;k<4;k++)same&=core->busRead32(core,entry+4*k)==key[k];
        if(same){
            result.found=1;result.points=core->busRead8(core,entry+16);
            result.cooldown=core->busRead8(core,entry+17);break;
        }
    }
    return result;
}

static int studyAdjacentFacing(uint32_t player,struct ActorView view)
{
    int x=core->busRead16(core,player+16),y=core->busRead16(core,player+18);
    int face=core->busRead8(core,player+0x18)&15;
    int dx=face==4?1:face==3?-1:0,dy=face==1?1:face==2?-1:0;
    for(unsigned i=0;i<3;i++)if(view.mask&(1u<<i))
        if(view.x[i]==x+dx&&view.y[i]==y+dy)return (int)i;
    return -1;
}

static void studyReadBirth(unsigned slot,uint32_t key[4])
{
    for(unsigned k=0;k<4;k++)key[k]=core->busRead32(core,rosterAddr+28*slot+4*k);
}

static void studyAssertOfferView(unsigned slot,uint32_t player)
{
    uint32_t actor=objectsAddr+36*core->busRead8(core,rosterAddr+28*slot+20);
    int face=core->busRead8(core,player+0x18)&15;
    static const int opposite[]={0,2,1,4,3};
    assert(face>=1&&face<=4);
    assert((core->busRead8(core,actor+0x18)&15)==opposite[face]);
    assert(!(core->busRead8(core,actor)&0x42));
    assert(core->busRead32(core,actor+16)==core->busRead32(core,actor+20));
    assert(!core->busRead8(core,symbol("sSwimming"))&&!core->busRead16(core,symbol("sBreath")));
    uint32_t brain=symbol("sWild")+28*slot;
    assert(core->busRead32(core,brain)==core->busRead32(core,rosterAddr+28*slot+16));
    assert(!core->busRead8(core,brain+20)&&!core->busRead8(core,brain+22));
    assert(((core->busRead8(core,brain+27)>>1)&15)<=4);
}

static unsigned oamMatch(unsigned a0,unsigned a1,unsigned a2);

static bool8 studyPopupBusy(void)
{
    uint32_t tasks=symbol("gTasks"),callback=symbol("Task_MapNamePopUpWindow")|1;
    for(unsigned t=0;t<16;t++)
        if(core->busRead8(core,tasks+40*t+4)&&core->busRead32(core,tasks+40*t)==callback)return 1;
    return 0;
}

static uint32_t studyPopupTask(void)
{
    uint32_t tasks=symbol("gTasks"),callback=symbol("Task_MapNamePopUpWindow")|1;
    for(unsigned t=0;t<16;t++)
        if(core->busRead8(core,tasks+40*t+4)&&core->busRead32(core,tasks+40*t)==callback)return tasks+40*t;
    return 0;
}

static bool8 studyFieldCaptionShown(const char *expected)
{
    if(!studyPopupTask())return FALSE;
    char actual[40];studyDecode(symbol("sAtlasLocationPopup"),actual,sizeof actual);
    return !strcmp(actual,expected);
}

static bool8 cropAnyCaptionShown(void)
{
    return studyFieldCaptionShown("Tended wild plant!")||studyFieldCaptionShown("Already tended")
        ||studyFieldCaptionShown("Let it take root")||studyFieldCaptionShown("Leave it to ripen");
}

static void studyCheckResponseBanner(const char *expected,const char *path)
{
    uint32_t task=studyPopupTask();
    char actual[40];
    assert(task);
    studyDecode(symbol("sAtlasLocationPopup"),actual,sizeof actual);
    assert(!strcmp(actual,expected));
    for(unsigned f=0;f<60 && (core->busRead16(core,task+8)!=1 ||
        core->busRead16(core,task+12));f++) {
        assert(studyPopupTask()==task);
        assert(!core->busRead8(core,symbol("sLockFieldControls")));
        frames(0,1);
    }
    unsigned id=core->busRead8(core,symbol("sMapNamePopupWindowId"));
    assert(studyPopupTask()==task && core->busRead16(core,task+8)==1 &&
        !core->busRead16(core,task+12) && id<32);
    assert(core->busRead32(core,symbol("gWindows")+12*id+8));
    studyDecode(symbol("sAtlasLocationPopup"),actual,sizeof actual);
    assert(!strcmp(actual,expected));
    printf("PASS actual visible, nonblocking field caption: %s\n",actual);
    shot(path);
}

static void studyFollowResponse(void)
{
    uint32_t avatar=symbol("gPlayerAvatar");
    uint32_t p=objectsAddr+36*core->busRead8(core,avatar+5);
    int x=core->busRead16(core,p+16),y=core->busRead16(core,p+18);
    unsigned dir=core->busRead8(core,p+0x18)&15;
    const unsigned reverse[]={0,64,128,16,32};
    unsigned keys[3]={reverse[dir],dir<=2?16:128,dir<=2?32:64};
    for(unsigned i=0;i<3;i++){
        assert(!core->busRead8(core,symbol("sLockFieldControls")));
        frames(keys[i],16);frames(0,12);
        p=objectsAddr+36*core->busRead8(core,avatar+5);
        if(x!=core->busRead16(core,p+16)||y!=core->busRead16(core,p+18)){
            printf("PASS ordinary movement following field feedback, no input lock\n");
            return;
        }
    }
    assert(!"No ordinary give-room or detour step after feedback");
}

static void studyObserveResponse(unsigned slot,uint32_t generation,unsigned mood,const char *path)
{
    unsigned visible=0;
    for(unsigned f=0;f<15&&!visible;f++){
        for(unsigned i=0;i<64;i++){
            uint32_t sp=spritesAddr+0x44*i;
            if((core->busRead8(core,sp+0x3e)&5)!=1 ||
               (core->busRead32(core,sp+0x1c)&~1u)!=symbol("SpriteCB_AtlasEmote") ||
               core->busRead16(core,sp+0x2e)!=slot ||
               core->busRead32(core,sp+0x30)!=generation ||
               core->busRead8(core,sp+0x2a)!=mood)continue;
            visible=oamMatch(core->busRead16(core,sp),core->busRead16(core,sp+2),core->busRead16(core,sp+4));
        }
        if(!visible)frames(0,1);
    }
    assert(visible);
    char banner[40]={0};if(studyPopupBusy())studyDecode(symbol("sAtlasLocationPopup"),banner,sizeof banner);
    printf("PASS ordinary visible native emote %u exact slot %u generation %u; field banner=%s\n",mood,slot,generation,banner[0]?banner:"(none)");
    shot(path);
}

/* Record ordinary inputs only, not memory mutations, around the baseline
 * refusal. Replay the same input trace against the presentation change
 * to distinguish a real logical discrepancy from the observer choosing
 * a different time to approach after a visible caption. */
static FILE *studyResponseTrace;
static void studyResponseFrames(unsigned key,unsigned ticks)
{
    if(studyResponseTrace)fprintf(studyResponseTrace,"K %u %u\n",key,ticks);
    frames(key,ticks);
}

static void studyReplayResponse(void)
{
    const char *path=getenv("ATLAS_STUDY_RESPONSE_REPLAY");
    FILE *file=fopen(path,"r");assert(file);
    unsigned kind,events=0;
    bool8 controlPrefix=getenv("ATLAS_STUDY_RESPONSE_PREFIX_CONTROL")!=NULL;
    uint32_t popupFlag=0;unsigned savedBit=0;bool8 hiding=FALSE;
    if(controlPrefix){
        popupFlag=symbol("sSpecialFlags"); // FLAG_HIDE_MAP_NAME_POPUP, 0x4000 bit0; not save storage
        assert(!(core->busRead8(core,popupFlag)&1));
        printf("CONTROLLED presentation prefix only: suppress banners during the first three recorded A offers, restore immediately; no actor/trust/map/save writes. Fourth A is normal with visible feedback.\n");
    }
    struct StudyDex before,after;studyReadDex(&before);
    while((kind=fgetc(file))!=EOF){
        if(kind=='\n')continue;
        if(kind=='K'){
            unsigned key,ticks;assert(fscanf(file,"%u %u",&key,&ticks)==2 && key<=1023 && ticks<=1200);
            if(controlPrefix && key==1 && events<3 && !hiding){
                savedBit=core->busRead8(core,popupFlag)&1;
                core->busWrite8(core,popupFlag,core->busRead8(core,popupFlag)|1);
                hiding=TRUE;
            }
            frames(key,ticks);continue;
        }
        assert(kind=='R');
        unsigned words[4],expected;
        assert(fscanf(file,"%x %x %x %x %u",&words[0],&words[1],&words[2],&words[3],&expected)==5);
        struct StudyTrustReceipt actual=studyTrust(words);
        if(hiding){
            core->busWrite8(core,popupFlag,(core->busRead8(core,popupFlag)&~1)|savedBit);
            hiding=FALSE;
            assert(!studyPopupBusy()); // no response banner on controlled prefix
        }
        printf("Matched replay receipt %u species=%u expected=%u observed=%u cooldown=%u found=%u\n",++events,words[3]&65535,expected,actual.points,actual.cooldown,actual.found);
        assert(actual.found && actual.cooldown && actual.points==expected);
        if(expected==0){
            assert(!hiding && (!controlPrefix || !(core->busRead8(core,popupFlag)&1)));
            struct ActorView v=actors();int slot=-1;
            for(unsigned i=0;i<3;i++)if(v.mask&(1u<<i)){
                uint32_t key[4];studyReadBirth(i,key);
                if(!memcmp(key,words,sizeof key))slot=i;
            }
            assert(slot>=0);
            studyObserveResponse(slot,v.generation[slot],5,"build/atlas-emulator/greeting-refusal-after.ppm");
            studyCheckResponseBanner("Give it some room","build/atlas-emulator/greeting-refusal-caption.ppm");
            studyFollowResponse();
            studyReadDex(&after);assert(!memcmp(&before,&after,sizeof before));
            fclose(file);
            printf("PASS matched refusal replay (%s): exact recorded birth receipt, pensive response, visible caption, independent give-room movement and unchanged Dex\n",
                   controlPrefix?"controlled presentation prefix; actual final A ordinary":"ordinary inputs");
            return;
        }
    }
    fclose(file);assert(!"Recorded refusal was not exercised");
}

#include "emulator_trust_cache.inc"

static void studyRefusalTour(void)
{
    const char *record=getenv("ATLAS_STUDY_RESPONSE_RECORD");
    if(record){studyResponseTrace=fopen(record,"w");assert(studyResponseTrace);}
    uint32_t avatar=symbol("gPlayerAvatar");
    uint32_t attempted[24][4]={{0}};unsigned count=0,missed=0,accepted=0;
    struct StudyDex before,after;studyReadDex(&before);
    for(unsigned t=0;t<22000&&count<24;t++){
        struct ActorView v=actors();
        uint32_t player=objectsAddr+36*core->busRead8(core,avatar+5);
        int x=core->busRead16(core,player+16),y=core->busRead16(core,player+18);
        int face=core->busRead8(core,player+0x18)&15;
        int nearest=-1,best=999,dx=0,dy=0,dir=0;
        for(unsigned i=0;i<3;i++)if(v.mask&(1u<<i)){
            uint32_t birth[4];studyReadBirth(i,birth);unsigned repeated=0;
            for(unsigned j=0;j<count;j++)repeated|=!memcmp(birth,attempted[j],sizeof birth);
            if(repeated)continue;
            int a=(int)v.x[i]-x,b=(int)v.y[i]-y,d=abs(a)+abs(b);
            if(d&&d<best){best=d;nearest=i;dx=a;dy=b;}
        }
        static const unsigned roam[]={128,16,64,32,128,16,16,128,64,32};
        unsigned key=roam[(t/75)%10];
        if(nearest>=0&&best<=15){
            dir=dx&&(!dy||((t/48)&1))?(dx>0?4:3):(dy>0?1:2);
            const unsigned keys[]={0,128,64,32,16};key=keys[dir];
            if(best==1&&face==dir&&!(core->busRead8(core,player)&2)
             &&core->busRead32(core,player+16)==core->busRead32(core,player+20)
             &&!core->busRead8(core,avatar+3)
             &&!core->busRead8(core,symbol("sSwimming"))&&!core->busRead16(core,symbol("sBreath"))
             &&!studyPopupBusy()){
                uint32_t actor=objectsAddr+36*core->busRead8(core,rosterAddr+28*nearest+20);
                // A genuine nearby wild resident can accept or decline.
                // One ordinary attempt only per immutable birth identity;
                // do not induce a retreat, injury, or forced animation.
                if(t%5==0){
                    uint32_t birth[4];studyReadBirth(nearest,birth);
                    struct StudyTrustReceipt prior=studyTrust(birth);
                    if(!prior.found){
                        uint32_t generation=v.generation[nearest];
                        uint32_t brain=symbol("sWild")+28*nearest;
                        if(core->busRead32(core,brain)!=generation){studyResponseFrames(0,1);continue;}
                        printf("OBS ordinary adjacent target species=%u motion=%u intent=%u t=%u\n",birth[3]&0xffff,!!(core->busRead8(core,actor)&0x42),(core->busRead8(core,brain+27)>>1)&15,t);
                        memcpy(attempted[count++],birth,sizeof birth);
                        shot("build/atlas-emulator/greeting-refusal-before.ppm");
                        studyResponseFrames(1,2);studyResponseFrames(0,4);
                        struct StudyTrustReceipt actual=studyTrust(birth);
                        if(actual.found&&actual.cooldown){
                            if(studyResponseTrace)
                                fprintf(studyResponseTrace,"R %08x %08x %08x %08x %u\n",
                                        birth[0],birth[1],birth[2],birth[3],actual.points);
                            unsigned species=birth[3]&0xffff;
                            printf("NATIVE ordinary offered A to species %u, new exact receipt points %u cooldown %u\n",species,actual.points,actual.cooldown);
                            if(!actual.points){
                                studyObserveResponse(nearest,generation,5,"build/atlas-emulator/greeting-refusal-after.ppm");
                                if(getenv("ATLAS_STUDY_RESPONSE_FEEDBACK")){
                                    studyCheckResponseBanner("Give it some room","build/atlas-emulator/greeting-refusal-caption.ppm");
                                    studyFollowResponse();
                                }
                                studyReadDex(&after);assert(!memcmp(&before,&after,sizeof before));
                                printf("PASS genuine ordinary greeting declined (fresh birth key points 0, new cooldown) and pensive OAM visible; attempts=%u accepted=%u missed=%u\n",count,accepted,missed);
                                if(studyResponseTrace){fclose(studyResponseTrace);studyResponseTrace=NULL;}
                                return;
                            }
                            accepted++;
                        }else missed++;
                        studyResponseFrames(0,100);continue;
                    }
                }
                if(t%120<76)key=0;
            }
        }
        studyResponseFrames(key,1);
    }
    fprintf(stderr,"INCONCLUSIVE ordinary refusal: attempted %u distinct birth keys, accepted %u, missed %u\n",count,accepted,missed);
    assert(!"No natural refusal witness");
}

static void studyGreetingTour(void)
{
    struct StudyDex before,after,restore;
    uint32_t avatar=symbol("gPlayerAvatar");
    unsigned attempts=0,routed=0,refused=0,negative=0;
    studyReadDex(&before);
    studyOpen();assert(studyShownText()==0xbb+'S'-'A');studyCheckEmptyHint();studyClose(2);
    for(unsigned t=0;t<22000&&attempts<150;t++){
        struct ActorView view=actors();
        uint32_t player=objectsAddr+36*core->busRead8(core,avatar+5);
        int x=core->busRead16(core,player+16),y=core->busRead16(core,player+18);
        int face=core->busRead8(core,player+0x18)&15;
        int nearest=-1,best=999,dx=0,dy=0,dir=0;
        for(unsigned i=0;i<3;i++)if(view.mask&(1u<<i)){
            int a=(int)view.x[i]-x,b=(int)view.y[i]-y,d=abs(a)+abs(b);
            if(d&&d<best){best=d;nearest=i;dx=a;dy=b;}
        }
        static const unsigned roam[]={128,16,64,32,128,16,16,128,64,32};
        unsigned key=roam[(t/75)%10];
        if(nearest>=0&&best<=15){
            dir=dx&&(!dy||((t/48)&1))?(dx>0?4:3):(dy>0?1:2);
            const unsigned keys[]={0,128,64,32,16};key=keys[dir];
            if(best==1&&face==dir&&!(core->busRead8(core,player)&2)){
                uint32_t actor=objectsAddr+36*core->busRead8(core,rosterAddr+28*nearest+20);
                static const int opposite[]={0,2,1,4,3};
                uint32_t birth[4];studyReadBirth(nearest,birth);
                struct StudyTrustReceipt prior=studyTrust(birth);
                bool8 facing=(core->busRead8(core,actor+0x18)&15)==opposite[face];
                bool8 quiet=!(core->busRead8(core,actor)&0x42);
                if(!prior.cooldown&&quiet&&facing&&!(t%7)){
                    studyOpen();attempts++;
                    char cue[80];studyDecode(symbol("gStringVar3"),cue,sizeof cue);
                    unsigned lead=studyShownText();
                    if(lead==0xbb+'S'-'A'){
                        studyCheckEmptyHint();negative++;studyClose(2);continue;
                    }
                    assert(lead==0xbb+'F'-'A'||lead==0xbb+'Y'-'A');
                    uint32_t actualBirth[4];
                    struct ActorView locked=actors();
                    player=objectsAddr+36*core->busRead8(core,avatar+5);
                    int selected=studyAdjacentFacing(player,locked);
                    if(strcmp(cue,"If it stays, press A to greet.")){
                        negative++;studyClose(2);frames(0,24);continue;
                    }
                    assert(selected>=0);studyAssertOfferView(selected,player);
                    studyReadBirth(selected,actualBirth);
                    struct StudyTrustReceipt check=studyTrust(actualBirth);
                    if(!memcmp(birth,actualBirth,sizeof birth))assert(check.points==prior.points);
                    if((check.found&&check.points)||check.cooldown){studyClose(2);continue;}
                    shot("build/atlas-emulator/study-greeting-offer.ppm");
                    // Ordinary B release followed by ordinary A. No held R,
                    // native calls, ownership writes, injected points or gifts.
                    frames(2,1);frames(0,1);
                    assert(!core->busRead8(core,symbol("sLockFieldControls")));
                    locked=actors();player=objectsAddr+36*core->busRead8(core,avatar+5);
                    int afterClose=studyAdjacentFacing(player,locked);
                    uint32_t closeBirth[4]={0};
                    if(afterClose>=0)studyReadBirth(afterClose,closeBirth);
                    if(memcmp(closeBirth,actualBirth,sizeof closeBirth))continue;
                    if(trustCacheMode())
                    {
                        trustCacheAction(afterClose,actualBirth,trustModeHas("request"));
                        return;
                    }
                    frames(1,2);frames(0,4);
                    struct StudyTrustReceipt earned=studyTrust(actualBirth);
                    if(!earned.found||!earned.cooldown)continue;
                    routed++;
                    uint16_t species=actualBirth[3]&0xffff;
                    printf("NATIVE greeting offer: species %u, points %u -> %u, cooldown %u\n",species,check.points,earned.points,earned.cooldown);
                    assert(earned.points<=check.points+1);
                    if(earned.points==check.points){refused++;frames(0,120);continue;}
                    assert(earned.points==1);
                    if(getenv("ATLAS_STUDY_RESPONSE_BASELINE")||getenv("ATLAS_STUDY_RESPONSE_FEEDBACK"))
                        studyObserveResponse(selected,locked.generation[selected],8,"build/atlas-emulator/greeting-accepted-emote.ppm");
                    uint32_t acceptedPopup=0;
                    if(getenv("ATLAS_STUDY_RESPONSE_FEEDBACK")){
                        acceptedPopup=studyPopupTask();assert(acceptedPopup);
                        char actual[40];studyDecode(symbol("sAtlasLocationPopup"),actual,sizeof actual);
                        assert(!strcmp(actual,"Greeted! Visit later"));
                    }
                    shot("build/atlas-emulator/study-greeting-accepted.ppm");
                    // The same close visit is not a free source of trust.
                    locked=actors();player=objectsAddr+36*core->busRead8(core,avatar+5);
                    afterClose=studyAdjacentFacing(player,locked);
                    if(afterClose>=0){
                        studyReadBirth(afterClose,closeBirth);
                        if(!memcmp(closeBirth,actualBirth,sizeof closeBirth)){
                            frames(1,2);frames(0,4);
                            assert(studyTrust(actualBirth).points==earned.points);
                            printf("PASS ordinary A repeat in the same visit did not grant another trust point\n");
                            if(getenv("ATLAS_STUDY_RESPONSE_FEEDBACK")){
                                // The genuine cooldown wait must not restart
                                // or replace the accepted caption.
                                assert(studyPopupTask()==acceptedPopup);
                                assert(!core->busRead16(core,acceptedPopup+14)); // no incoming popup
                                studyCheckResponseBanner("Greeted! Visit later","build/atlas-emulator/greeting-accepted-caption.ppm");
                                studyFollowResponse();
                            }
                        }else continue;
                    }else continue;
                    studyReadDex(&after);
                    assert(!memcmp(before.caught,after.caught,sizeof before.caught));
                    featureColdContinue(0);studyReadDex(&restore);
                    assert(!memcmp(&after,&restore,sizeof after));
                    assert(!studyTrust(actualBirth).found); // existing session-only consent
                    printf("PASS native Study -> dry ordinary A offer -> earned trust -> no repeat reward -> normal save, seen-only persistence; %u routed, %u refused, %u non-offer observations\n",routed,refused,negative);
                    return;
                }
                if(t%120<90)key=0;
            }
        }
        frames(key,1);
    }
    printf("INCONCLUSIVE natural greeting: attempts=%u routed=%u refused=%u non-offer=%u\n",attempts,routed,refused,negative);
    assert(!"No complete natural greeting witness in bounded ordinary route");
}

// Read the actual published Gen54 ring and verify its corresponding native
// map entry: a water resident or stale/unready tile is not a dry witness.
static bool8 studyDryTile(int x,int y)
{
    if(x<0||x>=35||y<0||y>=34)return FALSE;
    int dx=(int32_t)core->busRead32(core,symbol("sMapX"))+x
           -(int32_t)core->busRead32(core,symbol("sCenterX"))+24;
    int dy=(int32_t)core->busRead32(core,symbol("sMapY"))+y
           -(int32_t)core->busRead32(core,symbol("sCenterY"))+24;
    if(dx<0||dx>=49||dy<0||dy>=49)return FALSE;
    unsigned idx=((dy+core->busRead8(core,symbol("sPY")))%49)*49+
        (dx+core->busRead8(core,symbol("sPX")))%49;
    unsigned entry=core->busRead16(core,symbol("sEntries")+idx*2);
    uint32_t map=core->busRead32(core,symbol("gBackupMapLayout")+8);
    return (entry&0x8000) && (entry&0x3fff)==core->busRead16(core,map+2*(y*35+x))
        && !(core->busRead16(core,symbol("sSemantics")+idx*2)&3);
}

// Independent read-only witness for the broader stationary cue. We select
// a genuinely nonadjacent encounter, never move or set the resident's state.
static bool8 studyQuietDryView(unsigned slot,uint32_t player,uint32_t actor)
{
    uint32_t brain=symbol("sWild")+28*slot;
    return !(core->busRead8(core,player)&2)
        && core->busRead32(core,player+16)==core->busRead32(core,player+20)
        && core->busRead8(core,symbol("gPlayerAvatar")+3)!=1
        && !(core->busRead8(core,actor)&0x42)
        && core->busRead32(core,actor+16)==core->busRead32(core,actor+20)
        && !core->busRead8(core,symbol("sSwimming")) && !core->busRead16(core,symbol("sBreath"))
        && !core->busRead8(core,symbol("sMount")+17)
        && core->busRead32(core,brain)==core->busRead32(core,rosterAddr+28*slot+16)
        && !core->busRead8(core,brain+20) && !core->busRead8(core,brain+22)
        && ((core->busRead8(core,brain+27)>>1)&15)<=4
        && studyDryTile(core->busRead16(core,player+16),core->busRead16(core,player+18))
        && studyDryTile(core->busRead16(core,actor+16),core->busRead16(core,actor+18));
}

// Scripted ordinary input to find visible examples of two different
// movements in a natural population. Read native object coordinates and
// printed strings; never seed, modify stats or arrange actor positions.
static void studyContextTour(void)
{
    unsigned witnessed=0,attempts=0,empty=0;
    bool8 baseline=getenv("ATLAS_STUDY_EDUCATION_BASELINE")!=NULL;
    bool8 education=baseline || getenv("ATLAS_STUDY_EDUCATION")!=NULL;
    unsigned target=education?7:3; // away, ordinary still, nonadjacent tutorial
    uint32_t avatar=symbol("gPlayerAvatar");
    struct StudyDex initial,after;
    studyReadDex(&initial);
    studyOpen();assert(studyShownText()==0xBB+'S'-'A');studyCheckEmptyHint();
    shot("build/atlas-emulator/study-head-on.ppm");
    studyClose(2);
    for(unsigned t=0;t<24000 && witnessed!=target && attempts<180;t++)
    {
        struct ActorView view=actors();
        uint32_t player=objectsAddr+36*core->busRead8(core,avatar+5);
        int x=core->busRead16(core,player+16),y=core->busRead16(core,player+18);
        int face=core->busRead8(core,player+0x18)&15;
        int nearest=-1,best=999,dx=0,dy=0,dir=0;
        for(unsigned i=0;i<3;i++)if(view.mask&(1u<<i)){
            int a=(int)view.x[i]-x,b=(int)view.y[i]-y,d=abs(a)+abs(b);
            if(d && d<best){best=d;nearest=i;dx=a;dy=b;}
        }
        static const unsigned roam[]={128,16,64,32,128,16,16,128,64,32};
        unsigned key=roam[(t/75)%10];
        if(nearest>=0 && best<=15){
            dir=dx&&(!dy||((t/48)&1))?(dx>0?4:3):(dy>0?1:2);
            const unsigned keys[]={0,128,64,32,16};key=keys[dir];
            if(best<=3&&(!dx||!dy)&&face==dir && !(core->busRead8(core,player)&2)){
                // Sample the resident actually selected *after* the menu
                // takes control and freezes the native field objects.
                uint32_t actor=objectsAddr+36*core->busRead8(core,rosterAddr+28*nearest+20);
                int oldX=core->busRead16(core,actor+20),oldY=core->busRead16(core,actor+22);
                bool8 step=!!(core->busRead8(core,actor)&2);
                unsigned wanted=(step&&(abs(dx)+abs(dy)>abs(oldX-x)+abs(oldY-y)))?1:step?0:(education?6:2);
                // Don't repeat an already obtained kind every frame.
                if((wanted&~witnessed) && t%5==0){
                    studyOpen();attempts++;
                    unsigned lead=studyShownText();
                    if(lead==0xBB+'S'-'A'){studyCheckEmptyHint();empty++;studyClose(2);continue;}
                    assert(lead==0xBB+'F'-'A'||lead==0xBB+'Y'-'A');
                    // Compare nearest *currently bound* subject in the
                    // locked scene. A step between approach and START
                    // is allowed, and must not fabricate an old cue.
                    struct ActorView locked=actors();
                    player=objectsAddr+36*core->busRead8(core,avatar+5);
                    x=core->busRead16(core,player+16);y=core->busRead16(core,player+18);
                    face=core->busRead8(core,player+0x18)&15;
                    int chosen=-1,dist=4;
                    for(unsigned i=0;i<3;i++)if(locked.mask&(1u<<i)){
                        uint32_t a=objectsAddr+36*core->busRead8(core,rosterAddr+28*i+20);
                        if(core->busRead8(core,a+1)&0x60)continue;
                        int adx=(int)locked.x[i]-x,ady=(int)locked.y[i]-y;
                        int along=face==1?ady:face==2?-ady:face==3?-adx:adx;
                        if(along>0&&along<dist&&(!adx||!ady)){chosen=i;dist=along;}
                    }
                    assert(chosen>=0);
                    actor=objectsAddr+36*core->busRead8(core,rosterAddr+28*chosen+20);
                    unsigned species=core->busRead16(core,rosterAddr+28*chosen+12);
                    dx=(int)locked.x[chosen]-x;dy=(int)locked.y[chosen]-y;
                    oldX=(int)core->busRead16(core,actor+20)-x;
                    oldY=(int)core->busRead16(core,actor+22)-y;
                    step=!!(core->busRead8(core,actor)&2);
                    char cue[80],shown[112];
                    studyDecode(symbol("gStringVar3"),cue,sizeof cue);
                    studyDecode(symbol("gStringVar4"),shown,sizeof shown);
                    assert(strstr(shown,cue)!=NULL);
                    // Higher priority injury/encounter prompts are not
                    // targets of this motion-only ordinary observation.
                    if(!strcmp(cue,"Give the encounter some space.")||
                       !strcmp(cue,"If it stays, try A up close.")||
                       !strcmp(cue,"It looks hurt. Give it room.")){
                        studyClose(2);continue;
                    }
                    bool8 active=step&&(dx!=oldX||dy!=oldY);
                    bool8 outward=active&&abs(dx-oldX)+abs(dy-oldY)==1&&abs(dx)+abs(dy)>abs(oldX)+abs(oldY);
                    const char *expected=outward?"Moving away. Give it room.":
                                         active?"Let it finish moving.":"It's still. Wait quietly.";
                    printf("NATIVE Study motion: species %u step=%u relative (%d,%d)->(%d,%d) says %s\n",species,step,oldX,oldY,dx,dy,cue);
                    unsigned kind=outward?1:active?0:2;
                    bool8 broad=!active && dist>1 && dist<=3 && studyQuietDryView(chosen,player,actor);
                    if(!strcmp(cue,"If it stays, press A to greet.")){
                        assert(!active && dist==1);
                        studyAssertOfferView(chosen,player);
                        kind=0;
                    }else if(!strcmp(cue,"Wait. Up close, try A to greet.")){
                        assert(!baseline && !active && studyQuietDryView(chosen,player,actor));
                        static const int opposite[]={0,2,1,4,3};
                        assert(dist>1 || (core->busRead8(core,actor+0x18)&15)!=opposite[face]);
                        kind=education?(broad?4:0):2;
                    }else{
                        assert(!strcmp(cue,expected));
                        if(education && broad){assert(baseline);kind=4;}
                    }
                    if(kind&&!(witnessed&kind)){
                        witnessed|=kind;
                        if(kind==4){
                            uint32_t birth[4];studyReadBirth(chosen,birth);
                            struct StudyTrustReceipt receipt=studyTrust(birth);
                            assert(!receipt.found);
                            printf("PASS %s ordinary nonadjacent dry Study (distance %d, species %u, birth %08x %08x %08x %08x), no greeting or trust granted: %s\n",
                                baseline?"baseline":"candidate",dist,species,birth[0],birth[1],birth[2],birth[3],cue);
                        }
                        shot(kind==4?"build/atlas-emulator/study-education.ppm":
                            outward?"build/atlas-emulator/study-away.ppm":"build/atlas-emulator/study-still.ppm");
                    }
                    studyReadDex(&after);
                    assert(!memcmp(initial.caught,after.caught,sizeof initial.caught));
                    studyClose(2);
                    if(witnessed!=target)frames(0,18);
                    continue;
                }
                // Remain quiet briefly to observe new movement before
                // resuming the ordinary exploration route.
                if(t%120<72)key=0;
            }
        }
        frames(key,1);
    }
    printf("Native study context: witnessed=%u (away=1, still=2, nonadjacent tutorial=4), attempts=%u, empty=%u\n",witnessed,attempts,empty);
    // The full proof requires both visible examples. Inconclusive natural
    // seeds cannot be promoted to passing context coverage.
    assert(witnessed==target);
    printf("PASS motion cues from real ordinary residents and complete head-on hint; no caught flags changed\n");
}


// Normal game input only. No seen flag or creature state injection. The
// modal view must not mutate either Dex bitmap, player position, world
// identity or the complete Atlas save journal.
static unsigned sightingsBodyInk(unsigned x,unsigned y)
{
    uint32_t data=core->busRead32(core,symbol("gWindows")+8);
    unsigned ink=0;
    for(unsigned yy=y;yy<y+16;yy++)for(unsigned xx=x;xx<x+104;xx++)
    {
        uint32_t addr=data+32*((yy/8)*28+xx/8)+(yy%8)*4+(xx%8)/2;
        ink+=((core->busRead8(core,addr)>>((xx&1)*4))&15)==2;
    }
    return ink;
}
static void sightingsNativeProbe(const struct StudyDex *expected,const char *image)
{
    struct StudyDex before,after;
    struct AtlasSaveState worldBefore,worldDuring,worldAfter;
    studyReadDex(&before);assert(!memcmp(&before,expected,sizeof before));
    unsigned observed=0;
    for(unsigned i=0;i<STUDY_DEX_BYTES;i++)for(unsigned b=0;b<8;b++)
        observed+=(before.seen[i]>>b)&1;
    bool8 multiple=getenv("ATLAS_SIGHTINGS_CONTROLLED")!=NULL;
    assert(multiple?observed==12:observed<=1); // separate controlled fixture
    openStartMenu();
    uint32_t actions=symbol("sCurrentStartMenuActions");
    uint32_t cursor=symbol("sStartMenuCursorPos");
    unsigned count=core->busRead8(core,symbol("sNumStartMenuActions")),i;
    for(i=0;i<count && core->busRead8(core,actions+i)!=18;i++);
    assert(i==count-2);
    for(unsigned k=0;k<count+1&&core->busRead8(core,cursor)!=i;k++)press(128);
    assert(core->busRead8(core,cursor)==i);
    mapSnapshot(&worldBefore);
    unsigned breath=core->busRead16(core,symbol("sBreath"));
    uint32_t save=core->busRead32(core,symbol("gSaveBlock1Ptr"));
    unsigned x=core->busRead16(core,save),y=core->busRead16(core,save+2);
    uint32_t seed=core->busRead32(core,symbol("gAtlasWorldSeed"));
    press(1);
    uint32_t cb2=symbol("gMain")+4,run=symbol("SightingsRun")|1;
    for(unsigned t=0;t<600&&core->busRead32(core,cb2)!=run;t++)frames(0,1);
    assert(core->busRead32(core,cb2)==run);
    frames(0,16);
    assert(core->busRead16(core,symbol("sSightingsCount"))==observed);
    assert(!core->busRead16(core,symbol("sSightingsPage")));
    uint32_t w=symbol("gWindows");
    assert(core->busRead8(core,w)==0 && core->busRead8(core,w+3)==28
        &&core->busRead8(core,w+4)==20 && core->busRead16(core,w+6)==1);
    if(observed)
    {
        unsigned n=observed<10?observed:10;
        for(unsigned j=0;j<10;j++)
        {
            unsigned ink=sightingsBodyInk(8+108*(j%2),35+18*(j/2));
            assert(j<n?ink>8:!ink);
        }
    }
    shot(image);
    uint32_t selection=symbol("sSightingsSelection"),note=symbol("sSightingsNote");
    assert(!core->busRead8(core,selection)&&!core->busRead8(core,note));
    if(multiple)
    {
        unsigned char firstPage[28*20*32],lastPage[28*20*32],again[28*20*32];
        uint32_t pixels=core->busRead32(core,symbol("gWindows")+8);
        bytes(pixels,firstPage,sizeof firstPage);
        press(512);assert(!core->busRead16(core,symbol("sSightingsPage")));
        struct { unsigned cell; const char *file; } views[]={
            {2,"notes-slowpoke.ppm"}, {3,"notes-goldeen.ppm"},
            {4,"notes-deep.ppm"}, {6,"notes-cold.ppm"},
            {7,"notes-pachirisu.ppm"}, {8,"notes-passimian.ppm"}
        };
        for(unsigned j=0;j<sizeof views/sizeof views[0];j++)
        {
            unsigned target=views[j].cell;
            for(unsigned k=0;k<5&&core->busRead8(core,selection)/2<target/2;k++)press(128);
            for(unsigned k=0;k<5&&core->busRead8(core,selection)/2>target/2;k++)press(64);
            if((core->busRead8(core,selection)&1)!=(target&1))press(target&1?16:32);
            assert(core->busRead8(core,selection)==target);
            press(1);assert(core->busRead8(core,note)==1);
            assert(sightingsBodyInk(8,32)>8);
            char path[128];snprintf(path,sizeof path,"build/atlas-emulator/%s",views[j].file);
            shot(path);
            press(128);press(256);press(1);assert(core->busRead8(core,note)==1);
            assert(!core->busRead16(core,symbol("sSightingsPage"))&&core->busRead8(core,selection)==target);
            press(2);assert(!core->busRead8(core,note)&&core->busRead8(core,selection)==target);
        }
        press(256);assert(core->busRead16(core,symbol("sSightingsPage"))==1);
        assert(!core->busRead8(core,selection));
        for(unsigned j=0;j<10;j++)
        {
            unsigned ink=sightingsBodyInk(8+108*(j%2),35+18*(j/2));
            assert(j<2?ink>8:!ink);
        }
        bytes(pixels,lastPage,sizeof lastPage);assert(memcmp(firstPage,lastPage,sizeof firstPage));
        shot("build/atlas-emulator/sightings-controlled-page2.ppm");
        press(128);press(64);press(32);press(256);
        assert(!core->busRead8(core,selection)&&core->busRead16(core,symbol("sSightingsPage"))==1);
        bytes(pixels,again,sizeof again);assert(!memcmp(lastPage,again,sizeof again));
        press(16);assert(core->busRead8(core,selection)==1);
        press(16);press(128);assert(core->busRead8(core,selection)==1);
        press(1);assert(core->busRead8(core,note)==1);
        shot("build/atlas-emulator/notes-unreviewed.ppm");
        press(2);assert(!core->busRead8(core,note)&&core->busRead8(core,selection)==1);
        press(512);assert(!core->busRead16(core,symbol("sSightingsPage"))&&!core->busRead8(core,selection));
        bytes(pixels,again,sizeof again);assert(!memcmp(firstPage,again,sizeof again));
        press(32);assert(!core->busRead16(core,symbol("sSightingsPage")));
        puts("PASS controlled 12 recorded species: exact selectable 10 then 2 rows, 7 field-note views, edge/missing-cell rejection, B/list cursor retention, exact page roundtrip");
    }
    else if(observed)
    {
        press(1);assert(core->busRead8(core,note)==1);
        char path[128];assert(strlen(image)>4);
        snprintf(path,sizeof path,"%.*s-notes.ppm",(int)strlen(image)-4,image);
        shot(path);
        press(128);press(16);press(256);press(1);
        assert(core->busRead8(core,note)==1&&!core->busRead8(core,selection));
        press(2);assert(!core->busRead8(core,note)&&!core->busRead8(core,selection));
    }
    else
    {
        unsigned char empty[28*20*32],again[28*20*32];
        uint32_t pixels=core->busRead32(core,symbol("gWindows")+8);
        bytes(pixels,empty,sizeof empty);
        press(1);press(32);press(16);press(512);press(256);press(128);press(64);
        assert(!core->busRead8(core,note)&&!core->busRead8(core,selection));
        bytes(pixels,again,sizeof again);assert(!memcmp(empty,again,sizeof empty));
    }
    assert(core->busRead32(core,cb2)==run&&!core->busRead16(core,symbol("sSightingsPage")));
    assert(core->busRead16(core,symbol("sBreath"))==breath);
    mapSnapshot(&worldDuring);assert(!memcmp(&worldBefore,&worldDuring,sizeof worldBefore));
    studyReadDex(&after);assert(!memcmp(&before,&after,sizeof before));
    press(2);
    for(unsigned t=0;t<600&&!startMenuReady();t++)frames(0,1);
    assert(startMenuReady());
    assert(core->busRead16(core,symbol("sBreath"))==breath);
    studyReadDex(&after);assert(!memcmp(&before,&after,sizeof before));
    save=core->busRead32(core,symbol("gSaveBlock1Ptr"));
    assert(core->busRead16(core,save)==x && core->busRead16(core,save+2)==y);
    assert(core->busRead32(core,symbol("gAtlasWorldSeed"))==seed);
    mapSnapshot(&worldAfter);
    assert(!memcmp(&worldDuring,&worldAfter,sizeof worldDuring));
    press(2);assert(!core->busRead8(core,symbol("sLockFieldControls")));
    printf("PASS ordinary Sightings: %u observed, real rendered list, selected notes or empty A no-op, B returns, Dex/world/journal unchanged\n",observed);
}

static void sightingsControlledPageTour(void)
{
    // Explicit disposable UI fixture: set only twelve National seen bits.
    // No species/actor/terrain/trust/location/caught writes, no save action.
    struct StudyDex original,fixture,restored;
    studyReadDex(&original);
    fixture=original;
    for(unsigned i=0;i<STUDY_DEX_BYTES;i++) assert(!original.seen[i]&&!original.caught[i]);
    const unsigned ids[]={1,7,79,118,170,193,363,417,766,816,1000,1025};
    for(unsigned j=0;j<sizeof ids/sizeof ids[0];j++)
        fixture.seen[(ids[j]-1)/8]|=1u<<((ids[j]-1)%8);
    uint32_t save=core->busRead32(core,symbol("gSaveBlock1Ptr"));
    for(unsigned i=0;i<STUDY_DEX_BYTES;i++)if(original.seen[i]!=fixture.seen[i])
        core->busWrite8(core,save+STUDY_SEEN+i,fixture.seen[i]);
    sightingsNativeProbe(&fixture,"build/atlas-emulator/sightings-controlled-page1.ppm");
    save=core->busRead32(core,symbol("gSaveBlock1Ptr"));
    for(unsigned i=0;i<STUDY_DEX_BYTES;i++)if(original.seen[i]!=fixture.seen[i])
        core->busWrite8(core,save+STUDY_SEEN+i,original.seen[i]);
    studyReadDex(&restored);assert(!memcmp(&restored,&original,sizeof restored));
    puts("PASS controlled UI fixture restored every original seen and caught byte, never saved");
}
static void studyTour(void)
{
    if(trustModeHas("refuse")){trustReplayRefusal();return;}
    if(getenv("ATLAS_SIGHTINGS_CONTROLLED")){sightingsControlledPageTour();return;}
    if (getenv("ATLAS_STUDY_RESPONSE_REPLAY")) { studyReplayResponse(); return; }
    if (getenv("ATLAS_STUDY_REFUSAL")) { studyRefusalTour(); return; }
    if (getenv("ATLAS_STUDY_GREETING")) { studyGreetingTour(); return; }
    if (getenv("ATLAS_STUDY_CONTEXT") || getenv("ATLAS_STUDY_EDUCATION_BASELINE") || getenv("ATLAS_STUDY_EDUCATION")) { studyContextTour(); return; }
    struct StudyDex before,first,repeat,restore;
    const unsigned firstText=0xbb+'F'-'A', repeatText=0xbb+'Y'-'A', countText=0xbb+'S'-'A';
    studyReadDex(&before);
    if(getenv("ATLAS_SIGHTINGS_PROOF"))sightingsNativeProbe(&before,"build/atlas-emulator/sightings-empty.ppm");
    studyOpen();
    assert(studyShownText()==countText);
    studyCheckEmptyHint();
    shot("build/atlas-emulator/study-empty.ppm");
    studyReadDex(&repeat);
    assert(memcmp(&before,&repeat,sizeof before)==0);
    studyClose(2);
    printf("PASS empty starting view and B dismissal, no sightings or catches added\n");
    unsigned found=0,seenSpecies=0,attempts=0;
    uint32_t avatar=symbol("gPlayerAvatar");
    for(unsigned t=0;t<9000 && !found;t++) {
        struct ActorView v=actors();
        uint32_t player=objectsAddr+0x24*core->busRead8(core,avatar+5);
        int x=core->busRead16(core,player+16),y=core->busRead16(core,player+18);
        int face=core->busRead8(core,player+0x18)&15;
        int nearest=-1,best=999,dir=0,dx=0,dy=0;
        for(unsigned i=0;i<3;i++) if(v.mask & (1u<<i)) {
            int a=(int)v.x[i]-x,b=(int)v.y[i]-y,d=abs(a)+abs(b);
            if(d && d<best){best=d;nearest=i;dx=a;dy=b;}
        }
        static const unsigned roam[]={128,16,64,32,128,16,16,128,64,32};
        unsigned key=roam[(t/75)%10];
        if(nearest>=0 && best<=14) {
            if(dx && (!dy || ((t/48)&1))) dir=dx>0?4:3;
            else dir=dy>0?1:2;
            unsigned keys[]={0,128,64,32,16};
            key=keys[dir];
            if(best<=3 && (!dx || !dy) && face==dir && (t%9)==0) {
                seenSpecies=core->busRead16(core,rosterAddr+28*nearest+12);
                studyOpen();attempts++;
                if(studyShownText()==firstText){found=1;break;}
                assert(studyShownText()==countText);
                studyClose(2);
            }
        }
        frames(key,1);
    }
    if(!found)fprintf(stderr,"No ordinary sighting in allotted travel; %u attempts\n",attempts);
    assert(found);
    studyReadDex(&first);
    unsigned added=0,id=0;
    for(unsigned i=0;i<STUDY_DEX_BYTES;i++) {
        assert(!(before.seen[i]&~first.seen[i]));
        for(unsigned j=0;j<8;j++)if((first.seen[i]^before.seen[i]) & (1u<<j))
            {added++;id=i*8+j+1;}
    }
    assert(added==1 && !memcmp(before.caught,first.caught,STUDY_DEX_BYTES));
    // Cross-check the recorded National Dex identity and the actual display
    // name against the observed resident's native species info, not the
    // numeric species ID (forms need not have distinct National Dex entries).
    uint32_t info=symbol("gSpeciesInfo")+264*seenSpecies, name=symbol("gStringVar1");
    assert(id==core->busRead16(core,info+60));
    unsigned length=0;
    while(length<13 && core->busRead8(core,info+44+length)!=0xff) {
        assert(core->busRead8(core,name+length)==core->busRead8(core,info+44+length));
        length++;
    }
    assert(length>0 && length<13 && core->busRead8(core,name+length)==0xff);
    printf("PASS first sighting: native candidate species=%u; exactly one new National Dex seen bit (%u); caught bitmap identical\n",seenSpecies,id);
    shot("build/atlas-emulator/study-first.ppm");
    // A one-frame ordinary close followed immediately by Start prevents
    // the nearby resident walking away before the repeat observation.
    frames(2,1);frames(0,1);
    assert(!core->busRead8(core,symbol("sLockFieldControls")));
    studyOpen();
    assert(studyShownText()==repeatText);
    studyReadDex(&repeat);
    assert(!memcmp(&first,&repeat,sizeof first));
    shot("build/atlas-emulator/study-known.ppm");
    studyClose(1);
    printf("PASS repeat recognition and A dismissal, no duplicate or ownership changes\n");
    if(getenv("ATLAS_SIGHTINGS_PROOF"))sightingsNativeProbe(&first,"build/atlas-emulator/sightings-observed.ppm");
    featureColdContinue(0);
    studyReadDex(&restore);
    assert(!memcmp(&first,&restore,sizeof first));
    if(getenv("ATLAS_SIGHTINGS_PROOF"))sightingsNativeProbe(&restore,"build/atlas-emulator/sightings-continued.ppm");
    printf("PASS native Save, cold Continue and seed/position/terrain restore including unchanged seen and caught bitmaps\n");
}
