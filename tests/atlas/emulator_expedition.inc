/* Native optional expedition, fixed RTC 1744718435000, current Gen54.
 * An ordinary journey from New Game combines a natural wildlife sighting,
 * air-aware travel, surface return and native Save/Continue. No fixtures,
 * native state writes, supplied save, or developer GEO teleport. */
static uint32_t expBreath, expAvatar;
static unsigned expViews;
static unsigned expAir(void) { return core->busRead16(core,expBreath); }
static int expX(void){return core->busRead16(core,objectsAddr+36*core->busRead8(core,expAvatar+5)+16);}
static int expY(void){return core->busRead16(core,objectsAddr+36*core->busRead8(core,expAvatar+5)+18);}
static int expFace(void){return core->busRead8(core,objectsAddr+36*core->busRead8(core,expAvatar+5)+0x18)&15;}
static void expView(const char *label)
{
    char name[100]; snprintf(name,sizeof name,"build/atlas-emulator/expedition-%02u.ppm",expViews++);
    shot(name);
    printf("VIEW %s frame %u x,y=%d,%d face=%d air=%u file=%s",label,elapsedFrames,expX(),expY(),expFace(),expAir(),name);
    // Only describe currently rendered pixels/actor positions, no offscreen tracks.
    for(unsigned i=0;i<3;i++) {
        uint32_t slot=rosterAddr+i*28;if(core->busRead8(core,slot+25)!=2)continue;
        unsigned o=core->busRead8(core,slot+20),s=core->busRead8(core,slot+21);
        if(o>=16 || s>=64 || (core->busRead8(core,spritesAddr+0x44*s+0x3e)&4))continue;
        uint32_t object=objectsAddr+36*o;
        int dx=(int)core->busRead16(core,object+16)-expX(), dy=(int)core->busRead16(core,object+18)-expY();
        if(abs(dx)>6 || abs(dy)>4)continue;
        printf(" slot%u species%u offset(%d,%d)",i,core->busRead16(core,slot+12),dx,dy);
    }
    puts(""); fflush(stdout);
}
static unsigned expeditionGauge(void)
{
    uint32_t sp=spritesAddr+0x44*core->busRead8(core,expAvatar+4);
    uint32_t obj=0x06010000+32*(core->busRead16(core,sp+4)&1023);
    return core->busRead8(core,obj+4*16+1)&15; // first pip, row 8 column 2
}
static void expeditionStep(unsigned key,unsigned duration)
{
    int x=expX(),y=expY();
    frames(key,duration);frames(0,8);
    assert(expAir());
    assert(expX()-x==((key&16)!=0)-((key&32)!=0));
    assert(expY()-y==((key&128)!=0)-((key&64)!=0));
}
static int expeditionTour(void)
{
    const char *mode=getenv("ATLAS_EXPEDITION");
    assert(mode && (!strcmp(mode,"study") || !strcmp(mode,"loop-strong") || !strcmp(mode,"loop-easy")));
    assert(core->busRead32(core,symbol("gAtlasWorldSeed"))==1571784640u);
    assert(core->busRead16(core,symbol("sAtlasGenerationVersion"))==54);
    expAvatar=symbol("gPlayerAvatar"); expBreath=symbol("sBreath");
    frames(0,240);frames(34,100);frames(130,140);frames(34,130);frames(0,60);
    assert(core->busRead8(core,symbol("sSwimming")));
    frames(1,4);frames(0,24);
    assert(expAir()>540);
    assert(!cropAnyCaptionShown()&&!studyFieldCaptionShown("Gave first aid!")); // ordinary wet A is still dive, not crop care

    if (strcmp(mode,"study"))
    {
        bool8 strong=!strcmp(mode,"loop-strong");
        unsigned before=expAir(),start=elapsedFrames;
        const char *route="WWWWWWWWNNNNEEESS";
        for(unsigned i=0;route[i];i++){
            unsigned key=route[i]=='W'?32:route[i]=='N'?64:route[i]=='E'?16:128;
            expeditionStep(key | (strong?2:0),strong?18:25);
        }
        assert(expX()==17 && expY()==22);
        unsigned used=before-expAir(), displayed=elapsedFrames-start;
        // A loop with rest/turns is not a constant-speed benchmark. These
        // non-overlapping bounds preserve the meaningful tradeoff on this
        // exact controller route, not a universal cost per tile.
        assert(strong ? (used>440 && displayed<500) : (used<440 && displayed>500));
        expView("same 17-tile route end");
        printf("PACE 17 tiles: %s used %u air, %u frames, remaining %u, first-pip palette index %u\n",strong?"strong":"easy",before-expAir(),elapsedFrames-start,expAir(),expeditionGauge());
        frames(3,4);frames(0,28);assert(!expAir());checkBed(0);
        return 0;
    }

    // Walk naturally to a revealed fish. The fish isn't teleported or forced
    // into a known cell. Four strokes were chosen from the first playthrough.
    for(unsigned i=0;i<4;i++)expeditionStep(32,25);
    assert(expeditionGauge()==10);
    int x=expX(),y=expY();
    expView("approach visible fish");
    frames(16,1);frames(0,1); // turn, don't chase through its occupied space
    assert(expX()==x && expY()==y && expFace()==4);
    struct StudyDex before,after,repeat,restored;studyReadDex(&before);
    unsigned air=expAir(),start=elapsedFrames;
    studyOpen();
    assert(studyShownText()==0xbb+'F'-'A');
    studyReadDex(&after);
    assert(!memcmp(before.caught,after.caught,sizeof before.caught));
    // Goldeen #118; no other species or ownership may be added by study.
    assert(!(before.seen[(118-1)/8] & (1u<<((118-1)%8))));
    before.seen[(118-1)/8]|=1u<<((118-1)%8);
    assert(!memcmp(before.seen,after.seen,sizeof before.seen));
    assert(expAir()==air);
    unsigned openFrames=elapsedFrames-start;
    expView("underwater first sighting");
    frames(0,90);assert(expAir()==air);
    // Real B dismissal; immediate repeat keeps the fish in its current view.
    frames(2,1);frames(0,1);
    assert(!core->busRead8(core,symbol("sLockFieldControls")));
    studyOpen();assert(studyShownText()==0xbb+'Y'-'A');
    studyReadDex(&repeat);assert(!memcmp(&after,&repeat,sizeof after));
    expView("repeat underwater sighting");
    studyClose(2);
    printf("PASS Goldeen first and repeat sighting; seen bit 118 only, caught unchanged; %u display frames +90 paused left air %u unchanged\n",openFrames,air);
    if(getenv("ATLAS_SIGHTINGS_LAYER_PROOF"))
    {
        int beforeX=expX(),beforeY=expY();
        sightingsNativeProbe(&after,"build/atlas-emulator/sightings-underwater.ppm");
        assert(expAir()&&expX()==beforeX&&expY()==beforeY);
        puts("PASS actual observed underwater Goldeen can be recalled, breath paused in Sightings, layer/position preserved");
    }
    const char *loop="WWWWNNNNEEESSSSS";
    unsigned steps=4;
    for(unsigned i=0;loop[i] && expAir()>100;i++)
    {
        unsigned key=loop[i]=='W'?32:loop[i]=='N'?64:loop[i]=='E'?16:128;
        expeditionStep(key,25);steps++;
    }
    assert(expAir()>0 && expAir()<=100 && expeditionGauge()==12);
    expView("red air reserve");
    unsigned reserve=expAir();
    // Use the existing explicit B+A escape, then continue ordinary gameplay
    // at the surface. This route proves unassisted escape, not carrier release.
    // A display can end while the last stride still owns its destination.
    // Native FieldGetPlayerInput only accepts new A/B edges at a tile
    // center/stationary field. Wait for actual, not presumed, input readiness.
    uint32_t player=objectsAddr+36*core->busRead8(core,expAvatar+5);
    unsigned transition=core->busRead8(core,expAvatar+3),settled=0;
    while(settled<12 && (core->busRead8(core,expAvatar+3)!=0
        || core->busRead16(core,player+16)!=core->busRead16(core,player+20)
        || core->busRead16(core,player+18)!=core->busRead16(core,player+22)))
    {frames(0,1);settled++;}
    assert(settled<12 && !core->busRead8(core,symbol("sLockFieldControls")));
    // A real new key edge must surface immediately with a substantial
    // reserve. It cannot pass just by waiting out a breath counter.
    assert(expAir()>20 && expAir()<=100);
    printf("Native ascent input readiness: initial transition %u, settled after %u display frames, air %u\n",transition,settled,expAir());
    for(unsigned i=0;i<4 && expAir();i++)frames(3,1);
    assert(!expAir());
    frames(0,28);checkBed(0);
    assert(!cropAnyCaptionShown()&&!studyFieldCaptionShown("Gave first aid!"));
    expView("surface after red gauge");
    printf("PASS deliberate free dive: %u total underwater steps; ascent at %u air after red gauge\n",steps,reserve);
    featureColdContinue(50);studyReadDex(&restored);assert(!memcmp(&after,&restored,sizeof after));
    assert(!expAir() && core->busRead8(core,symbol("sSwimming")));
    assert(!cropAnyCaptionShown()&&!studyFieldCaptionShown("Gave first aid!"));
    printf("PASS wet Save/cold Continue preserved the underwater sighting; not caught\n");
    return 0;
}
