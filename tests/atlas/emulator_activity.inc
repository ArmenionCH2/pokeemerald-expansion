/* Natural Gen54 forest witnesses. Only the external cartridge RTC changes
 * after New Game selects the seed. GEO12 is the normal in-game inspector;
 * the lookout route is ordinary dry feet and no creature, resource,
 * appetite, terrain, save state or native movement is injected. */
static unsigned presentationOam(uint32_t sprite,uint32_t expectedTable,unsigned a0,unsigned a1,unsigned a2);
static bool activitySettled(uint32_t obj)
{
    return !(core->busRead8(core,obj)&0x42) && !(core->busRead8(core,obj+1)&1)
        && core->busRead16(core,obj+0x10)==core->busRead16(core,obj+0x14)
        && core->busRead16(core,obj+0x12)==core->busRead16(core,obj+0x16);
}
static bool activityOnScreen(unsigned slot)
{
    uint32_t sprite=spritesAddr+68*core->busRead8(core,rosterAddr+28*slot+21);
    unsigned a0=core->busRead16(core,sprite),a1=core->busRead16(core,sprite+2),a2=core->busRead16(core,sprite+4);
    int x=a1&511,y=a0&255;if(x>=256)x-=512;if(y>=160)y-=256;
    if((core->busRead8(core,sprite+0x3e)&4)||(core->busRead8(core,sprite+0x3f)&4)
     ||(a0&0x0300)||(a0&0x0c00)==0x0800||(a0&0x2000)
     || x<0||y<0||x+32>240||y+32>160
     ||core->busRead32(core,symbol("gPaletteFade")+12)&0x80000000u)return false;
    return presentationOam(sprite,symbol("sOamTables_32x32"),a0,a1,a2);
}
static void activityTour(void)
{
    const char *mode=getenv("ATLAS_ACTIVITY_WITNESS"),*expect=getenv("ATLAS_ACTIVITY_EXPECT");
    bool night=mode&&!strcmp(mode,"night");
    assert(mode&&(night||!strcmp(mode,"day")));
    assert(!core->busRead8(core,symbol("sAtlasHabitatFixtureMode")));
    uint32_t seed=core->busRead32(core,symbol("gAtlasWorldSeed"));
    bool combee=seed==1704718496u;assert(combee||seed==2928217779u);
    struct LayerKey target=combee?(struct LayerKey){23794479,1063873,SPECIES_COMBEE,0}
        :(struct LayerKey){18785086,1063929,SPECIES_ODDISH,0};
    int landingX=combee?23794475:18785100,landingY=1063906;
    int goalX=combee?23794475:18785087,goalY=combee?1063873:1063926;
    trInit();
    unsigned hour=core->busRead8(core,symbol("gLocalTime")+2);assert(hour<24);
    core->rtc.value+=(int64_t)(((night?0:12)+24-hour)%24)*3600000;
    mapOpen(ATLAS_DISCOVERY_SURFACE);mapClose();trWait();frames(0,120);trWait();
    unsigned phase=core->busRead8(core,symbol("gTimeOfDay"));assert(phase==(night?3u:1u));
    assert(core->busRead32(core,symbol("gAtlasWorldSeed"))==seed);
    foodGeo(12);trInit();trWait();
    int x,y,lx,ly;trPosition(&x,&y,&lx,&ly);
    printf("ACTIVITY route phase=%u seed=%u landing=%d,%d targetBirth=%u,%d targetSpecies=%u\n",phase,seed,x,y,target.x,(int32_t)target.y,target.species);
    assert(x==landingX&&y==landingY);
    unsigned steps=0;
    for(unsigned n=0;n<100&&(x!=goalX||y!=goalY);n++){
        int ox=x,oy=y;unsigned key=huntRouteKey(core->busRead32(core,trSave),goalX,goalY);
        if(!key){frames(0,20);trWait();continue;}
        frames(key,8);frames(0,24);trWait();trPosition(&x,&y,&lx,&ly);
        if(x!=ox||y!=oy){assert(abs(huntDelta(x,ox))+abs(y-oy)==1);steps++;}
    }
    assert(x==goalX&&y==goalY && !(core->busRead8(core,trAvatar)&0x20));
    printf("ACTIVITY dry lookout %d,%d ordinary settled steps=%u\n",x,y,steps);
    layerRoam=symbol("sRoam");layerAttached=symbol("sAttached");layerBreath=symbol("sBreath");
    layerFault=symbol("sLayerFault");layerMap=symbol("gBackupMapLayout");
    layerUpdating=symbol("sWildlifeUpdating");layerCamera=symbol("sAtlasCameraUpdating");
    uint32_t brains=symbol("sWild"),food=symbol("sForage"),lock=symbol("sLockFieldControls");
    unsigned samples=0,visible=0,life=0,turn=0,lives=0,decisions=0,moves=0;
    unsigned offered=0,satedOffered=0,hungryOffered=0,satedWalk=0,hungryWalk=0,quiet=0,quietVisible=0,ambiguous=0,meals=0;
    unsigned pending=0,pendingH=0,pendingDir=0,pendingFrame=0,lastH=0,digest=2166136261u;
    int pendingX=0,pendingY=0,settledX=0,settledY=0;
    bool priorSettled=false,qualify=false;
    static const int dx[]={0,0,0,-1,1},dy[]={0,1,-1,0,0};
    for(unsigned t=0;t<1800;t++){
        frames(0,1);
        if(core->busRead8(core,layerUpdating)||core->busRead8(core,layerCamera)||core->busRead8(core,lock))continue;
        struct LayerView v=observeLayers();unsigned id=nativeKey(&v,target);
        if(!id)continue;
        unsigned i=id-1,b=brains+28*i;
        if(core->busRead32(core,b)!=v.generation[i])continue;
        struct ActorView a=actors();
        if(!(a.mask&(1u<<i))||a.generation[i]!=v.generation[i])continue;
        assert(v.layer==0 && core->busRead8(core,symbol("gTimeOfDay"))==phase);
        uint32_t obj=objectsAddr+36*core->busRead8(core,rosterAddr+28*i+20);
        int wx=huntX(a.x[i]),wy=huntY(a.y[i]);
        unsigned nowTurn=core->busRead8(core,b+25),rest=core->busRead8(core,b+24);
        unsigned dir=core->busRead8(core,b+26),flags=core->busRead8(core,b+27),priority=(flags>>1)&15;
        unsigned hunger=core->busRead16(core,food+8*i);
        bool idle=activitySettled(obj),shown=activityOnScreen(i);
        samples++;visible+=shown;
        if(life!=v.generation[i]){
            if(pending)ambiguous++;
            pending=0;priorSettled=false;life=v.generation[i];lives++;turn=nowTurn;lastH=hunger;
            printf("ACTIVITY native same birth life=%u slot=%u firstSample=%u appetite=%u\n",life,i,t,hunger);
        }
        if(hunger<lastH && lastH>=600)meals++;
        lastH=hunger;
        digest=trHash(digest,life);digest=trHash(digest,wx);digest=trHash(digest,wy);
        digest=trHash(digest,nowTurn);digest=trHash(digest,rest);digest=trHash(digest,dir);digest=trHash(digest,flags);digest=trHash(digest,hunger);
        if(idle){
            if(priorSettled&&(wx!=settledX||wy!=settledY))moves++;
            priorSettled=true;settledX=wx;settledY=wy;
            if(pending && (wx!=pendingX||wy!=pendingY)){
                if(huntDelta(wx,pendingX)==dx[pendingDir] && wy-pendingY==dy[pendingDir]){
                    if(pendingH<600)satedWalk++;else hungryWalk++;
                }else ambiguous++;
                pending=0;
            }
        }
        if(pending&&t-pendingFrame>60){ambiguous++;pending=0;}
        if(turn==nowTurn)continue;
        turn=nowTurn;decisions++;
        if(priority==INTENT_IDLE&&(flags&1)&&dir&&dir<=4){
            offered++;if(hunger<600)satedOffered++;else hungryOffered++;
            if(pending)ambiguous++;
            pending=1;pendingH=hunger;pendingDir=dir;pendingX=wx;pendingY=wy;pendingFrame=t;
            printf("ACTIVITY idle offer t=%u turn=%u appetite=%u dir=%u origin=%d,%d\n",t,turn,hunger,dir,wx,wy);
        }else if(rest==72 && !dir && !flags && hunger<600 && idle
             && !core->busRead8(core,b+20) && !core->busRead8(core,b+22)){
            // A 72-tick fresh ordinary wait with no pending action. A legal
            // stride could already have been consumed only if its native
            // walk bit persisted; a blocked face could also be consumed.
            // The paired parent/day counts and host legal-step controls
            // distinguish this from universal sleep or just turning.
            quiet++;quietVisible+=shown;
            if(shown&&!qualify){qualify=true;shot("build/atlas-emulator/activity-quiet.ppm");}
            printf("ACTIVITY sated quiet beat t=%u turn=%u appetite=%u world=%d,%d shown=%u\n",t,turn,hunger,wx,wy,shown);
        }
    }
    printf("ACTIVITY RESULT %s %s life=%u lives=%u samples=%u onScreen=%u decisions=%u moves=%u offers=%u satedOffers=%u hungryOffers=%u committedSated=%u committedHungry=%u quiet=%u quietOnScreen=%u appetite=%u meals=%u ambiguous=%u pending=%u digest=%08x\n",
      combee?"Combee":"Oddish",mode,life,lives,samples,visible,decisions,moves,offered,satedOffered,hungryOffered,satedWalk,hungryWalk,quiet,quietVisible,lastH,meals,ambiguous,pending,digest);
    assert(samples>=500&&visible>=50&&lives==1&&offered&&satedWalk+hungryWalk);
    assert(ambiguous<=1);
    if(expect&&!strcmp(expect,"new")&&combee&&night)assert(quiet&&satedWalk&&hungryWalk);
    if(!combee)assert(hungryWalk&&satedOffered==0);
    // Live natural phase refresh without a new game or forced actor state.
    core->rtc.value+=43200000;
    unsigned wait=0;while(core->busRead8(core,symbol("gTimeOfDay"))==phase && wait<600){frames(0,1);wait++;}
    assert(wait<600&&core->busRead8(core,symbol("gTimeOfDay"))==(night?1:3));
    printf("PASS live RTC phase switches after %u display frames, same world %u\n",wait,seed);
    assert(core->busRead32(core,symbol("gAtlasWorldSeed"))==seed);
}
