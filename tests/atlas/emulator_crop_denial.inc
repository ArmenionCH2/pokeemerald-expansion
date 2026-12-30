// Independent ordinary QA route: fixed RTC, no GEO jump and no writes to
// actor, crop, world or save state. Separate display-only test prefixes
// are explicitly named and do not establish natural hidden-sprite frequency.
static void naturalCropContactRoute(unsigned wait)
{
    assert(core->busRead32(core,symbol("gAtlasWorldSeed"))==3090268664u);
    static const unsigned route[][2]={{16,180},{0,90},{16,100},{0,120},{0,120},{0,150},
        {0,180},{0,120},{0,120},{64,44},{0,26},{32,44}};
    printf("CROP normal start frame=%u\n",elapsedFrames);
    for(unsigned i=0;i<sizeof(route)/sizeof(route[0]);i++)frames(route[i][0],route[i][1]);
    frames(0,wait);
}

// Same fresh natural route, slightly earlier contact than the already-tended
// denial. The matched no-A control distinguishes a real player transaction
// from the neighboring autonomous resident tending later on its own.
static void naturalCropEarlierTour(bool quiet)
{
    trInit();naturalCropContactRoute(12);
    const int x=19606799,y=-5958349;uint32_t stock=symbol("sOrchard"),bed=stock+12*3;
    int px,py,lx,ly;trPosition(&px,&py,&lx,&ly);
    unsigned before=core->busRead16(core,bed+8);
    assert(px==x+1&&py==y&&(core->busRead8(core,trPlayer()+0x18)&15)==3
        &&cropSame(bed,x,y)&&cropImage(3)==28&&!core->busRead8(core,bed+10)
        &&before>150&&before<=480&&!studyPopupBusy());
    struct AtlasSaveState saved,current;mapSnapshot(&saved);
    struct MapGuideReceipt tracker;mapReadGuide(&tracker);
    unsigned began=elapsedFrames;frames(quiet?0:1,2);
    unsigned after=core->busRead16(core,bed+8);
    assert(cropSame(bed,x,y)&&after<=before&&!core->busRead8(core,symbol("sLockFieldControls")));
    printf("CROP natural %s at frame%u: %u->%u tended=%u\n",quiet?"wait":"settled player A",began,before,after,core->busRead8(core,bed+10));
    if(quiet){
        assert(!core->busRead8(core,bed+10)&&before-after<=2&&!cropAnyCaptionShown());
        for(unsigned f=0;f<30&&!core->busRead8(core,bed+10);f++)frames(0,1);
        assert(cropSame(bed,x,y)&&core->busRead8(core,bed+10)&&!cropAnyCaptionShown());
        puts("PASS matched no-A control: initially only natural ticks; actual wildlife tended later without a player caption");
        return;
    }
    assert(core->busRead8(core,bed+10)&&before-after==150&&cropCaptionShown());
    frames(0,8);assert(cropImage(3)==29);
    unsigned repeat=core->busRead16(core,bed+8);uint32_t popup=studyPopupTask();
    frames(1,1);frames(0,1);assert(cropSame(bed,x,y)&&core->busRead8(core,bed+10));
    unsigned again=core->busRead16(core,bed+8);
    assert(again<=repeat&&repeat-again<=2&&studyPopupTask()==popup&&!core->busRead16(core,popup+14));
    mapSnapshot(&current);assert(!memcmp(saved.journal+ATLAS_PIN_OFFSET,current.journal+ATLAS_PIN_OFFSET,41));mapGuideUnchanged(&tracker);
    studyCheckResponseBanner("Tended wild plant!","build/atlas-emulator/crop-ordinary-early-success.ppm");
    studyFollowResponse();trWait();
    unsigned growth=core->busRead16(core,bed+8);
    for(unsigned f=0;f<growth+12&&cropSame(bed,x,y)&&core->busRead16(core,bed+8);f++)frames(0,1);
    assert(cropSame(bed,x,y)&&!core->busRead16(core,bed+8));
    printf("PASS actual unassisted player tend once, bud, no extra care, ordinary movement and mature bed\n");
    featureColdContinue(0);trWait();
    for(unsigned i=0;i<16;i++){
        uint32_t b=stock+12*i;if(cropSame(b,x,y))assert(!core->busRead8(core,b+10)&&!core->busRead8(core,b+11));
    }
    puts("PASS unassisted crop care stays session-only across save and cold Continue");
}

static void cropDenialTour(void)
{
    const char *mode=getenv("ATLAS_CROP_DENIAL");assert(mode);trInit();
    if(!strcmp(mode,"early-player")||!strcmp(mode,"early-wait")){
        naturalCropEarlierTour(!strcmp(mode,"early-wait"));return;
    }
    if(!strcmp(mode,"nonflower")){
        // Fresh ordinary field A toward verified dry nonflower terrain.
        int px,py,lx,ly;trPosition(&px,&py,&lx,&ly);unsigned face=core->busRead8(core,trPlayer()+0x18)&15,e,s;
        const int dx[]={0,0,0,-1,1},dy[]={0,1,-1,0,0};assert(face>=1&&face<=4);
        assert(wfRead(px+dx[face],py+dy[face],&e,&s)&&!(e&0xc00)&&!(s&3)&&!cropFlower(px+dx[face],py+dy[face]));
        uint32_t stock=symbol("sOrchard");unsigned char old[192],after[192];bytes(stock,old,sizeof old);
        frames(1,2);frames(0,4);bytes(stock,after,sizeof after);
        assert(!memcmp(old,after,sizeof old)&&!cropAnyCaptionShown()&&!core->busRead8(core,symbol("sLockFieldControls")));
        puts("PASS ordinary A facing ready nonflower terrain: all crop beds unchanged, no caption");return;
    }
    bool baseline=!strcmp(mode,"baseline"), guide=!strcmp(mode,"guide");
    bool hidden=!strcmp(mode,"hidden"), stale=!strcmp(mode,"stale");
    bool misplaced=!strcmp(mode,"misplaced"),pending=!strcmp(mode,"pending");
    bool rooting=!strcmp(mode,"rooting"),ripening=!strcmp(mode,"ripening");
    bool displayControl=hidden||stale||misplaced||pending;
    bool boundaryControl=rooting||ripening;
    assert(baseline||guide||displayControl||boundaryControl||!strcmp(mode,"visible"));
    const char *expected=rooting?"Let it take root":ripening?"Leave it to ripen":"Already tended";
    naturalCropContactRoute(25);
    int px,py,lx,ly;trPosition(&px,&py,&lx,&ly);
    uint32_t bed=symbol("sOrchard")+12*3;
    const int x=19606799,y=-5958349;
    unsigned rem=core->busRead16(core,bed+8);
    printf("CROP DENIAL frame=%u player=%d,%d local=%d,%d face=%u bed3=%u tended=%u OBJ%u popup=%u\n",
        elapsedFrames,px,py,lx,ly,core->busRead8(core,trPlayer()+0x18)&15,rem,
        core->busRead8(core,bed+10),cropImage(3),studyPopupBusy());
    assert(px==x+1&&py==y&&cropSame(bed,x,y)&&cropImage(3)==29&&rem>150
        &&core->busRead8(core,bed+10)&&(core->busRead8(core,trPlayer()+0x18)&15)==3&&!studyPopupBusy());
    shot("build/atlas-emulator/crop-denial-before.ppm");
    if(boundaryControl){
        // Separate CONTROLLED growth eligibility fixture on the existing
        // natural source. Change only time/tended eligibility, never a site,
        // actor, harvest, sprite frame, coordinates, inventory or save.
        core->busWrite16(core,bed+8,rooting?550:140);
        core->busWrite8(core,bed+10,0);
        frames(0,3);rem=core->busRead16(core,bed+8);
        assert(cropSame(bed,x,y)&&!core->busRead8(core,bed+10)
            &&(rooting?rem>480&&cropImage(3)==28:rem>0&&rem<=150&&cropImage(3)==29));
        trPosition(&px,&py,&lx,&ly);assert(px==x+1&&py==y);
        printf("CONTROLLED growth eligibility only: %s rem=%u, actual rendered OBJ=%u\n",mode,rem,cropImage(3));
    }
    uint32_t oldPopup=0;
    if(guide){
        mapOpen(ATLAS_DISCOVERY_SURFACE);mapRecenter();press(16);mapWait();press(16);mapWait();
        mapPinMenu(ATLAS_MAP_PIN_GUIDE);mapClose();cueWait(3);
        pinCueText("Pin E 2 tiles","build/atlas-emulator/crop-denial-guide-before.ppm");
        oldPopup=studyPopupTask();assert(oldPopup);rem=core->busRead16(core,bed+8);
        trPosition(&px,&py,&lx,&ly);
        assert(px==x+1&&py==y&&rem>20&&cropSame(bed,x,y)&&cropImage(3)==29&&core->busRead8(core,bed+10));
    }
    struct AtlasSaveState saved,current;mapSnapshot(&saved);
    struct MapGuideReceipt tracker;mapReadGuide(&tracker);
    struct StudyDex dex,afterDex;studyReadDex(&dex);
    if(displayControl){
        // Presentation-only counterexamples. Change one pre-A sprite's
        // visible flag or displayed frame; no crop, actor or timer write.
        uint32_t cb=symbol("SpriteCB_AtlasCrop");uint32_t found=0;
        for(unsigned i=0;i<64;i++){
            uint32_t s=spritesAddr+0x44*i;unsigned flags=core->busRead8(core,s+0x3e);
            if((flags&1)&&!(flags&4)&&(core->busRead32(core,s+0x1c)&~1u)==cb
                &&core->busRead16(core,s+0x2e)==3&&core->busRead16(core,s+0x34)==29){found=s;break;}
        }
        assert(found);
        if(hidden)core->busWrite8(core,found+0x3e,core->busRead8(core,found+0x3e)|4);
        else if(stale)core->busWrite16(core,found+0x34,30);
        else if(pending)core->busWrite16(core,found+0x34,0xffff);
        else core->busWrite16(core,found+0x20,core->busRead16(core,found+0x20)+16);
        printf("CONTROLLED pre-A display-only %s crop sprite\n",mode);
    }
    unsigned began=elapsedFrames;
    frames(1,2);frames(0,8);
    unsigned after=core->busRead16(core,bed+8);
    assert(cropSame(bed,x,y)&&core->busRead8(core,bed+10)==!boundaryControl
        &&after<=rem&&rem-after<=elapsedFrames-began+2);
    assert(!core->busRead8(core,symbol("sLockFieldControls")));
    mapSnapshot(&current);assert(!memcmp(saved.journal+ATLAS_PIN_OFFSET,current.journal+ATLAS_PIN_OFFSET,41));
    mapGuideUnchanged(&tracker);
    if(guide){
        assert(studyPopupTask()==oldPopup&&!studyFieldCaptionShown("Already tended"));
        pinCueText("Pin E 2 tiles","build/atlas-emulator/crop-denial-guide-after.ppm");
    }else if(baseline||displayControl){
        assert(!cropAnyCaptionShown());
        shot("build/atlas-emulator/crop-denial-no-caption.ppm");
    }else{
        assert(studyFieldCaptionShown(expected));
        uint32_t popup=studyPopupTask();unsigned timer=core->busRead16(core,popup+10);
        frames(1,1);frames(0,1);
        assert(studyPopupTask()==popup&&!core->busRead16(core,popup+14)
            &&core->busRead16(core,popup+10)>=timer);
        studyCheckResponseBanner(expected,"build/atlas-emulator/crop-denial-caption.ppm");
    }
    printf("PASS %s denied ordinary A on %s crop: %u->%u, unchanged guide/pin tail, no extra care\n",mode,
        boundaryControl?"CONTROLLED growth eligibility":"naturally already-tended",rem,after);
    if(!guide&&!displayControl&&!boundaryControl){
        // Study is a separate read-only observation, not another action.
        unsigned studyBefore=core->busRead16(core,bed+8),studyStart=elapsedFrames;
        studyOpen();char shown[112];studyDecode(symbol("gStringVar4"),shown,sizeof shown);
        if(baseline)studyCheckEmptyHint();
        else {
            assert(!strcmp(shown,"Wild flowers feed Pok?mon.\nA can tend a growing flower."));
            // The decoder intentionally substitutes unlisted glyphs; verify
            // the actual accented e separately, not an accidental '?' glyph.
            assert(core->busRead8(core,symbol("gStringVar4")+21)==0x1b);
        }
        shot("build/atlas-emulator/crop-denial-study.ppm");
        studyClose(2);studyReadDex(&afterDex);
        assert(!memcmp(&dex,&afterDex,sizeof dex));
        mapSnapshot(&current);assert(!memcmp(saved.journal+ATLAS_PIN_OFFSET,current.journal+ATLAS_PIN_OFFSET,41));
        mapGuideUnchanged(&tracker);
        unsigned studyAfter=core->busRead16(core,bed+8);
        assert(cropSame(bed,x,y)&&core->busRead8(core,bed+10)&&studyAfter<=studyBefore
            &&studyBefore-studyAfter<=elapsedFrames-studyStart+2);
        printf("PASS actual flower Study/cancel: %s; Dex, pins, guide unchanged, only ordinary crop ticks %u->%u\n",shown,studyBefore,studyAfter);
    }
}
