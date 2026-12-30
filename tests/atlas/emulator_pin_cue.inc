/* Natural field-pin tour. Replays the previously observed ordinary Gen54
 * route on seed 2811747619 (or default river approach for layer checks).
 * Only genuine controller inputs; memory reads are observations, not writes. */
static unsigned pinCueKind(void)
{
    return core->busRead8(core,symbol("sGuidePopup"));
}
static void pinCueText(const char *expected,const char *image)
{
    uint32_t popup=symbol("sAtlasLocationPopup"); char name[21];unsigned n;
    for(n=0;n<20;n++){
        unsigned c=core->busRead8(core,popup+n);if(c==255)break;
        name[n]=c>=0xbb && c<=0xd4?'A'+c-0xbb:c>=0xd5 && c<=0xee?'a'+c-0xd5:
            c>=0xa1 && c<=0xaa?'0'+c-0xa1:c==0xab?'!':c==0xf0?':':' ';
    }
    name[n]=0;
    printf("Field cue %u text <%s> at frame %u\n",pinCueKind(),name,elapsedFrames);
    assert(!strcmp(name,expected));
    unsigned win=core->busRead8(core,symbol("sMapNamePopupWindowId"));
    assert(win<32);
    uint32_t w=symbol("gWindows")+win*12;
    unsigned width=core->busRead8(core,w+3),height=core->busRead8(core,w+4),base=core->busRead16(core,w+6);
    assert(width==22 && height==3 && base==0x107 && base+width*height<=1024);
    assert(!core->busRead8(core,symbol("sLockFieldControls")));
    shot(image);
}
static void cueWait(unsigned kind)
{
    for(unsigned i=0;i<160 && pinCueKind()!=kind;i++)frames(0,1);
    assert(pinCueKind()==kind);
    frames(0,28); // native popup is now completely visible
    assert(pinCueKind()==kind);
}
// Ordinary held D-pad input until the engine first names the destination;
// release and settle the committed step, never inject the world position.
static void rememberWalkX(s32 goal,s32 y)
{
    s32 x,actualY;
    for(unsigned i=0;i<300;i++){
        nativeWorldPosition(&x,&actualY,FALSE);
        assert(actualY==y && abs(goal-x)<=10);
        if(x==goal)break;
        frames(goal>x?16:32,1);
    }
    frames(0,50);settle();
    nativeWorldPosition(&x,&actualY,FALSE);
    assert(x==goal && actualY==y);
}
static void rememberPinSurfaceTour(s32 startX,s32 y)
{
    struct AtlasSaveState remembered,after;
    struct MapGuideReceipt guide;
    const s32 observationX=startX+2,originalX=startX+5;
    // Stop at a genuinely occupied second vantage before the original
    // arrival, as a player observing wildlife would do.
    rememberWalkX(observationX,y);
    mapOpen(ATLAS_DISCOVERY_SURFACE);mapZoom(0);mapRecenter();
    mapReadGuide(&guide);
    assert(guide.tracker.valid && guide.tracker.slot==0 && guide.tracker.target.x==originalX);
    mapRememberExpected(1,observationX,y,1,"build/atlas-emulator/remember-menu.ppm","build/atlas-emulator/remember-surface.ppm");
    mapPinNoMutation(ATLAS_MAP_PIN_REMEMBER,"Already pinned");
    mapPinNoMutation(ATLAS_MAP_PIN_CANCEL,NULL);
    mapPinBackCancel();
    puts("PASS exact duplicate and both cancel paths keep the active field cue identity");
    // At this non-exact wide cursor the two nearby surface pins occupy
    // the same projected cell; neither can be chosen by guesswork.
    press(32);mapWait();mapZoom(2);
    mapPinNoMutation(ATLAS_MAP_PIN_REMEMBER,"Zoom in to choose pin");
    mapPinNoMutation(ATLAS_MAP_PIN_GUIDE,"Zoom in to choose pin");
    puts("PASS projected ambiguity refuses Remember and Guide without state or cue change");
    mapZoom(0);mapRecenter();
    press(4);mapWait();
    assert(core->busRead8(core,symbol("sDiscoveryLayer"))==ATLAS_DISCOVERY_UNDERWATER);
    // Same coordinate in a different map layer is a separate location.
    mapRememberExpected(2,observationX,y,2,NULL,NULL);
    press(16);mapWait();
    mapRememberExpected(3,observationX+1,y,2,NULL,NULL);
    press(16);mapWait();
    mapPinNoMutation(ATLAS_MAP_PIN_REMEMBER,"Pin slots full (4)");
    mapPinNoMutation(ATLAS_MAP_PIN_GUIDE,"Pin slots full (4)");
    press(32);mapWait();
    mapPinNoMutation(ATLAS_MAP_PIN_REMEMBER,"Already pinned");
    puts("PASS full four-pin table refuses a new slot, but accepts a duplicate without eviction");
    mapRecenter();mapSnapshot(&remembered);
    assert(remembered.journal[ATLAS_DESTINATION_OFFSET]==1);
    mapClose();
    assert(pinCueKind()==0); // no synthetic arrival or renewed snapshot
    frames(4,2);frames(0,28);cueWait(3);
    pinCueText("Pin E 3 tiles","build/atlas-emulator/remember-resumed-guide.ppm");
    rememberWalkX(originalX,y);cueWait(4);
    pinCueText("Pin reached!","build/atlas-emulator/remember-original-arrival.ppm");
    featureColdContinue(0);mapSnapshot(&after);
    assert(!memcmp(remembered.journal+ATLAS_PIN_OFFSET,after.journal+ATLAS_PIN_OFFSET,
        ATLAS_JOURNAL_BYTES-ATLAS_PIN_OFFSET));
    // Later, deliberately route to the remembered location, without any
    // claim that its previous wildlife is still present.
    mapOpen(ATLAS_DISCOVERY_SURFACE);mapRecenter();
    for(unsigned i=0;i<3;i++){press(32);mapWait();}
    mapPinMenu(ATLAS_MAP_PIN_GUIDE);mapSnapshot(&after);
    assert(after.journal[ATLAS_DESTINATION_OFFSET]==2);
    assert(!memcmp(remembered.journal+ATLAS_PIN_OFFSET,after.journal+ATLAS_PIN_OFFSET,
        ATLAS_MAP_PIN_COUNT*ATLAS_PIN_BYTES));
    mapClose();cueWait(3);
    pinCueText("Pin W 3 tiles","build/atlas-emulator/remember-revisit-guide.ppm");
    rememberWalkX(observationX,y);cueWait(4);
    pinCueText("Pin reached!","build/atlas-emulator/remember-revisit-arrival.ppm");
    puts("PASS kept original arrival, four actual pins and active destination through cold Continue; explicitly guided back to the exact remembered vantage");
}
static void fieldPinCueTour(void)
{
    const char *mode=getenv("ATLAS_PIN_CUE");
    bool8 layers=!strcmp(mode,"layers");
    assert(layers || !strcmp(mode,"surface"));
    if(layers){frames(0,240);frames(34,100);frames(130,140);frames(34,130);frames(0,60);assert(core->busRead8(core,symbol("sSwimming")));}
    s32 x,y;nativeWorldPosition(&x,&y,FALSE);
    mapOpen(ATLAS_DISCOVERY_SURFACE);mapZoom(0);mapRecenter();
    struct AtlasSaveState before,selected,after;
    mapSnapshot(&before);
    if(!layers)for(unsigned i=0;i<5;i++){press(16);mapWait();}
    unsigned distance=layers?0:5;
    assert(core->busRead32(core,symbol("sAtlasMapCursorX"))==(u32)(x+distance)%ATLAS_WORLD_WIDTH);
    if(!layers)assert(!mapExactSurfaceAt(&before,(x+distance)%ATLAS_WORLD_WIDTH,y));
    mapPinMenu(ATLAS_MAP_PIN_GUIDE);mapSnapshot(&selected);
    assert(selected.journal[ATLAS_DESTINATION_OFFSET]==1);
    assert(!memcmp(before.journal,selected.journal,ATLAS_PIN_OFFSET));
    shot("build/atlas-emulator/pin-cue-map.ppm");
    mapClose();
    if(layers)
    {
        cueWait(4);pinCueText("Pin reached!","build/atlas-emulator/pin-cue-surface-arrival.ppm");
        frames(1,4);frames(0,35);assert(core->busRead16(core,symbol("sBreath"))>500);
        if(getenv("ATLAS_PIN_REMEMBER"))
        {
            s32 ux,uy;nativeWorldPosition(&ux,&uy,FALSE);
            mapOpen(ATLAS_DISCOVERY_UNDERWATER);mapRecenter();
            mapRememberExpected(1,ux,uy,2,NULL,"build/atlas-emulator/remember-real-underwater.ppm");
            mapSnapshot(&selected);assert(selected.journal[ATLAS_DESTINATION_OFFSET]==1);
            mapClose();
        }
        frames(4,2);frames(0,32);
        cueWait(3);pinCueText("Pin: change layer","build/atlas-emulator/pin-cue-other-layer.ppm");
        frames(3,4);frames(0,30);assert(!core->busRead16(core,symbol("sBreath")));
        cueWait(4);pinCueText("Pin reached!","build/atlas-emulator/pin-cue-layer-return.ppm");
        mapSnapshot(&after);assert(!memcmp(selected.journal+ATLAS_PIN_OFFSET,after.journal+ATLAS_PIN_OFFSET,ATLAS_JOURNAL_BYTES-ATLAS_PIN_OFFSET));
        puts("PASS underwater request identifies the wrong layer and returns to actual surface arrival without changing pins");
        featureColdContinue(50);mapSnapshot(&after);
        assert(!memcmp(selected.journal+ATLAS_PIN_OFFSET,after.journal+ATLAS_PIN_OFFSET,ATLAS_JOURNAL_BYTES-ATLAS_PIN_OFFSET));
        assert(core->busRead8(core,symbol("sSwimming")) && !core->busRead16(core,symbol("sBreath")));
        cueWait(4);pinCueText("Pin reached!","build/atlas-emulator/pin-cue-layer-continue.ppm");
        puts("PASS active pin and actual surface arrival recover after ordinary wet Save/Continue");
        return;
    }
    cueWait(3);pinCueText("Pin E 5 tiles","build/atlas-emulator/pin-cue-east.ppm");
    if(getenv("ATLAS_PIN_REMEMBER")){rememberPinSurfaceTour(x,y);return;}
    // Hold the original ordinary west/east inputs, not a scripted teleport.
    // Record the visible cue kind on every frame to prove passage across
    // the pin emits arrival before the player overshoots it.
    unsigned arrivals=0,last=pinCueKind();
    bool8 oldSnapshotCleared=FALSE;
    for(unsigned i=0;i<160;i++){
        frames(16,1);unsigned now=pinCueKind();
        if(now==0 && !arrivals)oldSnapshotCleared=TRUE;
        if(now==4 && last!=4)arrivals++;
        last=now;
    }
    frames(0,35);
    s32 px,py;nativeWorldPosition(&px,&py,FALSE);
    printf("Surface traversal after EAST: from %d,%d to %d,%d; arrivals=%u\n",x,y,px,py,arrivals);
    assert(px==x+7 && py==y && arrivals==1 && oldSnapshotCleared);
    frames(4,2);frames(0,28);cueWait(3);
    pinCueText("Pin W 2 tiles","build/atlas-emulator/pin-cue-west.ppm");
    // The west bearing is available without another Start/map reopening.
    frames(32,32);frames(0,50);
    nativeWorldPosition(&px,&py,FALSE);
    assert(px==x+5 && py==y);cueWait(4);
    pinCueText("Pin reached!","build/atlas-emulator/pin-cue-arrival.ppm");
    frames(0,200);assert(pinCueKind()==0);
    nativeWorldPosition(&px,&py,FALSE);assert(px==x+5 && py==y);
    // Manual glance remains available, but opening Start must release the
    // cue before an ordinary Study/map/menu can acquire its window.
    frames(4,2);frames(0,32);cueWait(4);
    openStartMenu();assert(core->busRead8(core,symbol("sMapNamePopupWindowId"))==0xff);
    press(2);settle();frames(0,30);
    mapOpen(ATLAS_DISCOVERY_SURFACE);mapSnapshot(&after);
    assert(!memcmp(selected.journal+ATLAS_PIN_OFFSET,after.journal+ATLAS_PIN_OFFSET,ATLAS_JOURNAL_BYTES-ATLAS_PIN_OFFSET));
    mapPinMenu(ATLAS_MAP_PIN_CLEAR);mapSnapshot(&after);
    assert(!after.journal[ATLAS_DESTINATION_OFFSET] && readJournal16(after.journal+ATLAS_PIN_OFFSET+8)==1);
    mapClose();frames(0,200);assert(pinCueKind()==0);
    // Clearing selection restores the ordinary no-registered-item SELECT
    // script, rather than silently consuming the game's normal control.
    frames(4,2);frames(0,120);
    assert(pinCueKind()==0 && core->busRead8(core,symbol("sLockFieldControls")));
    shot("build/atlas-emulator/pin-cue-cleared-native-select.ppm");
    // The native sign prints a longer page than 120 display frames. Pulse
    // A only while the normal message owns field controls; never feed a
    // second confirmation after control returns.
    for(unsigned i=0;i<8 && core->busRead8(core,symbol("sLockFieldControls"));i++)
    {frames(1,2);frames(0,50);}
    assert(!core->busRead8(core,symbol("sLockFieldControls")));
    settle();frames(0,30);
    puts("PASS one map selection, crossing and visible snapshot/reverse/arrival cues, normal menu release and clearing selection restores native SELECT, retains marker");
    featureColdContinue(0);mapSnapshot(&after);
    assert(!after.journal[ATLAS_DESTINATION_OFFSET] && readJournal16(after.journal+ATLAS_PIN_OFFSET+8)==1);
    assert(pinCueKind()==0);
    puts("PASS ordinary Save/Continue keeps pin but no cleared guidance");
}
