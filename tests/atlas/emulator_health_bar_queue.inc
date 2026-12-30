/* Controlled rendering-only pressure, after the ordinary duel genuinely
 * creates exact-lifetime injury. No HP, biography, wound, motion or
 * combat-result substitution. No attempt to infer normal queue frequency.
 * Run ATLAS_HEALTH_BAR_QUEUE=parent or candidate --tour duel-controlled.
 */
static unsigned healthBarTileFrameMatches(uint32_t frames,uint32_t dest,unsigned image)
{
    uint32_t entry=frames+8*image,src=core->busRead32(core,entry);
    if(core->busRead16(core,entry+4)!=64 || core->busRead8(core,entry+6))return 0;
    for(unsigned i=0;i<64;i+=4)
        if(core->busRead32(core,dest+i)!=core->busRead32(core,src+i))return 0;
    return 1;
}
static uint32_t healthBarFind(unsigned slot,uint32_t generation)
{
    uint32_t cb=symbol("SpriteCB_AtlasHealth");
    for(unsigned i=0;i<64;i++){
        uint32_t s=spritesAddr+0x44*i;
        if((core->busRead8(core,s+0x3e)&1) &&
           (core->busRead32(core,s+0x1c)&~1u)==cb &&
           core->busRead16(core,s+0x2e)==slot && core->busRead32(core,s+0x30)==generation)
            return s;
    }
    return 0;
}
static unsigned healthBarVisible(uint32_t sprite)
{
    unsigned attr=core->busRead16(core,sprite+4);
    if(core->busRead8(core,sprite+0x3e)&4)return 0;
    for(unsigned i=0;i<128;i++) {
        uint32_t oam=0x07000000+8*i;
        unsigned a0=core->busRead16(core,oam),a1=core->busRead16(core,oam+2);
        if(!(a0&0x0200) && (a0>>14)==1 && (a1>>14)==0 &&
           core->busRead16(core,oam+4)==attr &&
           (a0&255)<160 && (a1&511)<240)return 1;
    }
    return 0;
}
static void healthBarDrain(void)
{
    /* Only the existing renderer processing flag: run all accepted jobs in
     * native code. No direct queue count, destination or VRAM synthesis. */
    core->busWrite8(core,symbol("sShouldProcessSpriteCopyRequests"),1);
    fixtureCall("ProcessSpriteCopyRequests",NULL,0);
    assert(!core->busRead8(core,symbol("sSpriteCopyRequestCount")));
}
static int healthBarQueueAfterInjury(unsigned slot,const uint8_t key[16],unsigned generation,
                                      unsigned oldHP,unsigned hp)
{
    const char *mode=getenv("ATLAS_HEALTH_BAR_QUEUE");
    assert(mode && (!strcmp(mode,"parent") || !strcmp(mode,"candidate")));
    unsigned candidate=!strcmp(mode,"candidate");
    uint32_t count=symbol("sSpriteCopyRequestCount"),wounds=symbol("sWounds"),s=0;
    if(oldHP<=hp || !hp || hp>ATLAS_FIELD_INJURY)return 3;
    /* Bounded early actual injury observation; no camera hunt. Sprite
     * qualification is exact binding plus legitimate allocated OBJ image,
     * whether or not the hardware OAM lies within the current viewport. */
    for(unsigned t=0;t<16;t++){
        if(duelFixtureHP(wounds,key)!=hp ||
           !(actors().mask&(1u<<slot)) || actors().generation[slot]!=generation)return 3;
        s=healthBarFind(slot,generation);
        if(s && core->busRead16(core,s+0x34)==hp) {
            healthBarDrain();
            if(healthBarTileFrameMatches(core->busRead32(core,s+0x0c),
                        0x06010000+32*(core->busRead16(core,s+4)&1023),hp))break;
        }
        s=0;frames(0,1);
    }
    if(!s){puts("BAR QUEUE CENSORED: actual injury has no qualified current bar");return 3;}
    unsigned tile=core->busRead16(core,s+4)&1023;
    uint32_t images=core->busRead32(core,s+0x0c),dest=0x06010000+tile*32;
    uint32_t bitmap=symbol("sSpriteTileAllocBitmap");
    assert(tile<1023);
    for(unsigned i=tile;i<tile+2;i++)
        assert(core->busRead8(core,bitmap+i/8)&(1u<<(i&7)));
    for(unsigned f=hp;f<=oldHP;f++){
        assert(core->busRead16(core,images+8*f+4)==64);
        assert(!core->busRead8(core,images+8*f+6));
        uint32_t ptr=core->busRead32(core,images+8*f);
        assert(ptr>=0x08000000u && ptr<0x0a000000u);
    }
    uint8_t original[144],after[144];
    bytes(wounds,original,sizeof original);
    unsigned initialVisible=healthBarVisible(s);
    printf("BAR QUEUE INITIAL exact injury slot=%u generation=%u HP=%u oldHP=%u tile=%u initialVisible=%u elapsed=%u\n",
           slot,generation,hp,oldHP,tile,initialVisible,elapsedFrames);
    /* Reconstruct only prior published visual receipt (oldHP was the actual
     * previous native observed HP). Legitimate image queue + processing;
     * this assignment models precisely the earlier rendering cache. */
    assert(fixtureCall("TryRequestSpriteFrameImageCopy",
                       (const uint32_t[]){oldHP,tile,images},3));
    healthBarDrain();
    assert(healthBarTileFrameMatches(images,dest,oldHP));
    assert(!healthBarTileFrameMatches(images,dest,hp));
    core->busWrite16(core,s+0x34,oldHP);
    for(unsigned i=0;i<64;i++)
        assert(fixtureCall("TryRequestSpriteFrameImageCopy",
                           (const uint32_t[]){oldHP,tile,images},3));
    assert(core->busRead8(core,count)==64);
    assert(!fixtureCall("TryRequestSpriteFrameImageCopy",
                        (const uint32_t[]){hp,tile,images},3));
    fixtureCall("SpriteCB_AtlasHealth",(const uint32_t[]){s},1);
    unsigned saturatedMarker=core->busRead16(core,s+0x34);
    assert(core->busRead8(core,count)==64 && healthBarTileFrameMatches(images,dest,oldHP));
    assert(saturatedMarker==(candidate?oldHP:hp));
    healthBarDrain();
    fixtureCall("SpriteCB_AtlasHealth",(const uint32_t[]){s},1);
    unsigned retry=core->busRead8(core,count),marker=core->busRead16(core,s+0x34);
    assert(marker==hp && retry==candidate);
    healthBarDrain();
    unsigned actual=healthBarTileFrameMatches(images,dest,candidate?hp:oldHP);
    assert(actual && !healthBarTileFrameMatches(images,dest,candidate?oldHP:hp));
    bytes(wounds,after,sizeof after);
    assert(!memcmp(original,after,sizeof original));
    assert(duelFixtureHP(wounds,key)==hp && healthBarFind(slot,generation)==s);
    printf("BAR QUEUE RELEASE saturatedMarker=%u retry=%u finalMarker=%u actualOBJFrame=%u woundBytesUnchanged=1\n",
           saturatedMarker,retry,marker,candidate?hp:oldHP);
    // Genuine subsequent displays; no extra camera path or manual receipt
    // invalidation. If native owner retires or HP changes, censor that part.
    frames(0,3);
    if(duelFixtureHP(wounds,key)!=hp || healthBarFind(slot,generation)!=s){
        puts("BAR QUEUE DISPLAY CENSORED: native lifetime/state changed after controlled proof");return 3;
    }
    assert(healthBarTileFrameMatches(images,dest,candidate?hp:oldHP));
    unsigned visible=healthBarVisible(s);
    printf("BAR QUEUE NORMAL FRAMES HP=%u generation=%u actualOBJFrame=%u visibleHardwareOAM=%u\n",
           hp,generation,candidate?hp:oldHP,visible);
    if(visible)shot("build/atlas-emulator/health-bar-queue.ppm");
    if(candidate) {
        /* Separate controlled native lifecycle check AFTER the pressure
         * proof. Drain all valid outstanding renderer jobs before retiring
         * exact owner; this does not claim safety for pending retired jobs. */
        healthBarDrain();
        bytes(wounds,original,sizeof original);
        assert(fixtureCall("AtlasActorSpawn_TryRetireBound",
                           (const uint32_t[]){rosterAddr,generation,slot},3)==4);
        assert(!fixtureCall("AtlasBehavior_Owner",
                            (const uint32_t[]){slot,generation},2));
        if(healthBarFind(slot,generation)==s)
            fixtureCall("SpriteCB_AtlasHealth",(const uint32_t[]){s},1);
        assert(!(core->busRead8(core,s+0x3e)&1));
        assert(!core->busRead8(core,count));
        for(unsigned i=tile;i<tile+2;i++)
            assert(!(core->busRead8(core,bitmap+i/8)&(1u<<(i&7))));
        bytes(wounds,after,sizeof after);
        // Snapshot immediately before retirement, because the prior
        // three routine displays may legitimately advance recovery.
        assert(!memcmp(original,after,sizeof original));
        assert(duelFixtureHP(wounds,key)==hp);
        printf("PASS exact native owner retirement rejected stale health bar, two owned tile leases freed, no stale image request\n");
    }
    printf("PASS controlled native health bar queue %s (not natural incidence)\n",candidate?"receipt retry":"parent stale receipt reproduced");
    return 0;
}
