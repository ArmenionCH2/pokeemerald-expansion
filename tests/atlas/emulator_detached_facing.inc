/* Explicit controlled native adapter test. The prefix is the recorded
 * ordinary Gen54 outing used by the separate reunion proof: no actor,
 * bond, or location is created/relocated. At a naturally existing
 * detached adjacent pair change only the observer's facing through its
 * native API, then invoke exactly one real offscreen ecology poll. */
static uint32_t fixtureCall(const char *name,const uint32_t *args,unsigned count);
static unsigned detachedCalm(uint32_t bonds,unsigned from,unsigned to)
{
    for(unsigned i=0;i<16;i++){
        uint32_t b=bonds+6*i;
        if(core->busRead8(core,b)==from&&core->busRead8(core,b+1)==to)
            return core->busRead8(core,b+2);
    }
    return 0;
}
static void detachedFacingTour(void)
{
    const char *mode=getenv("ATLAS_DETACHED_FACING_PROOF");
    assert(mode&&(!strcmp(mode,"front")||!strcmp(mode,"rear")));
    assert(core->busRead32(core,symbol("gAtlasWorldSeed"))==1736181888u);
    assert(!core->busRead8(core,symbol("sAtlasHabitatFixtureMode")));
    // Actual ordinary controller prefix, stop at the previously witnessed
    // remote poll rather than continuing random movement.
    for(unsigned r=0;r<sizeof(reunionPath)/sizeof(reunionPath[0])&&elapsedFrames<3708;r++){
        unsigned n=reunionPath[r].frames;
        if(n>3708-elapsedFrames)n=3708-elapsedFrames;
        frames(reunionPath[r].keys,n);
    }
    assert(elapsedFrames==3708);
    assert(!core->busRead8(core,symbol("sWildlifeUpdating"))&&!core->busRead8(core,symbol("sAtlasCameraUpdating")));
    uint32_t pool=symbol("sRoam"),observer=pool,peer=pool+24,bonds=symbol("sBonds"),mind=symbol("sFieldMind")+1;
    assert(core->busRead8(core,pool+1201)>=2);
    // Stable existing identity: two actual actorless residents, not a
    // test-birth, historical slot number or fabricated familiarity.
    assert(core->busRead32(core,observer)==29222370u&&(int32_t)core->busRead32(core,observer+4)==-2553586);
    assert(core->busRead32(core,peer)==29222371u&&(int32_t)core->busRead32(core,peer+4)==-2553584);
    assert(core->busRead16(core,observer+16)==SPECIES_ROSERADE&&core->busRead16(core,peer+16)==SPECIES_SOBBLE);
    assert(!core->busRead8(core,observer+22)&&!core->busRead8(core,peer+22));
    assert(!((core->busRead8(core,observer+19)>>3)&3)&&!((core->busRead8(core,peer+19)>>3)&3));
    uint32_t ax=core->busRead32(core,observer+8),ay=core->busRead32(core,observer+12);
    uint32_t bx=core->busRead32(core,peer+8),by=core->busRead32(core,peer+12);
    assert(ax==bx&&(int32_t)by==(int32_t)ay-1);
    int x=huntDelta((int32_t)ax,(int32_t)core->busRead32(core,symbol("sMapX")));
    int y=(int32_t)ay-(int32_t)core->busRead32(core,symbol("sMapY"));
    assert(x==2&&y==23);
    assert(fixtureCall("FarmGround",(const uint32_t[]){x,y},2)&&fixtureCall("FarmGround",(const uint32_t[]){x,y-1},2));
    unsigned flags=core->busRead8(core,mind),wait=core->busRead8(core,observer+20);
    assert((flags&7)==2&&(flags>>5)>=2&&((flags>>3)&3)==1&&wait>50);
    assert(!core->busRead8(core,symbol("sDanger")+53)&&!core->busRead8(core,symbol("sDuel")+20));
    unsigned before=detachedCalm(bonds,1,2),reverse=detachedCalm(bonds,2,1);
    assert(before<10);
    unsigned face=!strcmp(mode,"front")?2:1;
    fixtureCall("AtlasBehavior_RecordFacing",(const uint32_t[]){1,face},2);
    assert((core->busRead8(core,mind)&7)==face);
    // No movement callback can run: the existing wait exceeds the remote
    // poll interval and no injury/clash is active. PermitStep is genuine;
    // the context is unused in this expressly stationary test.
    fixtureCall("AtlasBehavior_Offscreen",(const uint32_t[]){pool,observer,bonds,x,y,symbol("PermitStep")|1u,0},7);
    unsigned after=detachedCalm(bonds,1,2);
    assert((core->busRead8(core,mind)&7)==face&&core->busRead8(core,observer+20)==wait-50);
    assert(core->busRead32(core,observer+8)==ax&&core->busRead32(core,observer+12)==ay&&!core->busRead8(core,observer+22));
    assert(core->busRead32(core,peer+8)==bx&&core->busRead32(core,peer+12)==by&&!core->busRead8(core,peer+22));
    assert(detachedCalm(bonds,2,1)==reverse);
    printf("CONTROLLED detached Roserade/Sobble %s, calm %u->%u, reverse %u unchanged, same identities/positions, wait %u->%u\n",
        mode,before,after,reverse,wait,wait-50);
    assert(after==before+(!strcmp(mode,"front")));
    puts("PASS controlled native directed detached familiarity");
}
