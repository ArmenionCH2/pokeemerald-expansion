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
    assert((count==5 || count==6) && width==10 && x+width==29 && height==count*2+2);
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
}

static void studyClose(unsigned button)
{
    press(button);
    assert(!core->busRead8(core,symbol("sLockFieldControls")));
}

static void studyTour(void)
{
    struct StudyDex before,first,repeat,restore;
    const unsigned firstText=0xbb+'F'-'A', repeatText=0xbb+'Y'-'A', countText=0xbb+'S'-'A';
    studyReadDex(&before);
    studyOpen();
    assert(studyShownText()==countText);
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
    featureColdContinue(0);
    studyReadDex(&restore);
    assert(!memcmp(&first,&restore,sizeof first));
    printf("PASS native Save, cold Continue and seed/position/terrain restore including unchanged seen and caught bitmaps\n");
}
