/* Explicitly controlled existing trust-cache bytes only. The target and
 * all interaction input, world state, actors, and consequences remain
 * ordinary native field execution. Parent receipt proves actual routing;
 * matched no-input controls separate natural reactions from response. */
static const char *trustCacheMode(void){return getenv("ATLAS_TRUST_CACHE");}
static bool8 trustMode(const char *s){const char *mode=trustCacheMode();return mode&&!strcmp(mode,s);}
static bool8 trustModeHas(const char *s){const char *mode=trustCacheMode();return mode&&strstr(mode,s)!=NULL;}

static void trustFixture(unsigned slot,const uint32_t birth[4],unsigned char saved[88],uint32_t keys[4][4])
{
    assert(slot<3&&birth[0]==core->busRead32(core,symbol("gAtlasWorldSeed")));
    assert((birth[3]>>16)==54&&!studyTrust(birth).found);
    memset(saved,0,88);
    struct ActorView v=actors();
    for(unsigned i=0;i<4;i++)
    {
        memcpy(keys[i],birth,16);
        unsigned x=((birth[1]&0x7ffffffu)+ATLAS_WORLD_WIDTH/2+i*257)%ATLAS_WORLD_WIDTH;
        keys[i][1]=(birth[1]&~0x7ffffffu)|x;
        assert(memcmp(keys[i],birth,16));
        for(unsigned j=0;j<3;j++)if(v.mask&(1u<<j))
        {
            uint32_t current[4];studyReadBirth(j,current);assert(memcmp(keys[i],current,16));
        }
        memcpy(saved+20*i,keys[i],16);
        saved[20*i+16]=i==3?1:i+1;saved[20*i+18]=1;saved[20*i+19]=3-i;
    }
    memcpy(saved+80,birth,4);
    uint16_t version=birth[3]>>16;memcpy(saved+84,&version,2);
    uint32_t base=symbol("sRideTrust");
    for(unsigned i=0;i<88;i++)core->busWrite8(core,base+i,saved[i]); // fixture ONLY
    unsigned char actual[88];bytes(base,actual,88);assert(!memcmp(saved,actual,88));
    printf("CONTROLLED only 88 trust-cache bytes, four simulated earned records (1,2,3,1), cooldown0 apart1; no actor/world/HP/geometry/Dex writes\n");
}

static void trustScene(unsigned slot,const uint32_t birth[4],const char *stage)
{
    struct ActorView v=actors();assert(v.mask&(1u<<slot));
    uint32_t current[4];studyReadBirth(slot,current);assert(!memcmp(current,birth,16));
    uint32_t p=objectsAddr+36*core->busRead8(core,symbol("gPlayerAvatar")+5);
    uint32_t brain=symbol("sWild")+28*slot,forager=symbol("sForage")+6*slot;
    unsigned char b[28],f[6];bytes(brain,b,sizeof b);bytes(forager,f,sizeof f);
    unsigned emotes=0;
    for(unsigned i=0;i<64;i++)
    {
        uint32_t sp=spritesAddr+0x44*i;
        if((core->busRead8(core,sp+0x3e)&5)==1
          &&(core->busRead32(core,sp+0x1c)&~1u)==symbol("SpriteCB_AtlasEmote")
          &&core->busRead16(core,sp+0x2e)==slot
          &&core->busRead32(core,sp+0x30)==v.generation[slot])
            emotes|=1u<<(core->busRead8(core,sp+0x2a)&15);
    }
    printf("TRUST_SCENE_%s frame=%u key=%08x,%08x,%08x,%08x slot=%u gen=%u actor=%u,%u player=%u,%u face=%u popup=%u emotes=%u brain=",
        stage,elapsedFrames,birth[0],birth[1],birth[2],birth[3],slot,v.generation[slot],v.x[slot],v.y[slot],
        core->busRead16(core,p+16),core->busRead16(core,p+18),core->busRead8(core,p+0x18)&15,studyPopupBusy(),emotes);
    for(unsigned i=0;i<sizeof b;i++)printf("%02x",b[i]);printf(" forage=");
    for(unsigned i=0;i<sizeof f;i++)printf("%02x",f[i]);puts("");
}

static void trustCacheAction(unsigned slot,const uint32_t birth[4],bool8 request)
{
    struct StudyDex dex,dexAfter;struct AtlasSaveState world,worldAfter;
    studyReadDex(&dex);mapSnapshot(&world);
    uint32_t player=objectsAddr+36*core->busRead8(core,symbol("gPlayerAvatar")+5);
    assert(!(core->busRead8(core,player)&2)&&core->busRead32(core,player+16)==core->busRead32(core,player+20));
    assert(studyAdjacentFacing(player,actors())==(int)slot);
    assert(!studyPopupBusy()&&!core->busRead8(core,symbol("sLockFieldControls"))
      &&!core->busRead8(core,symbol("sMount")+17)&&!core->busRead8(core,symbol("sSpatial")+114)
      &&!core->busRead8(core,symbol("sSwimming"))&&!core->busRead16(core,symbol("sBreath")));
    unsigned char saved[88],after[88];uint32_t keys[4][4];
    trustFixture(slot,birth,saved,keys);
    trustScene(slot,birth,"BEFORE");
    const bool8 control=trustModeHas("control-"),parent=trustModeHas("parent-"),accepted=trustMode("candidate-accept");
    assert(control||parent||accepted||trustModeHas("candidate-"));
    frames(control?0:request?257:1,2);frames(0,4);
    bytes(symbol("sRideTrust"),after,sizeof after);
    assert(!core->busRead8(core,symbol("sMount")+17)&&!core->busRead8(core,symbol("sSpatial")+114));
    studyReadDex(&dexAfter);assert(!memcmp(&dex,&dexAfter,sizeof dex));mapSnapshot(&worldAfter);
    assert(world.magic==worldAfter.magic&&world.version==worldAfter.version&&world.seed==worldAfter.seed);
    assert(!memcmp(world.journal+ATLAS_PIN_OFFSET,worldAfter.journal+ATLAS_PIN_OFFSET,41));
    // Pending ordinary passive discovery may settle during these six frames.
    // Compare the complete payload with a same-prefix no-input control,
    // instead of incorrectly demanding that simulation stop for A.
    uint32_t hash=2166136261u;unsigned diff=0;
    for(unsigned i=0;i<sizeof world;i++)
    {
        hash=(hash^((u8 *)&worldAfter)[i])*16777619u;
        diff+=((u8 *)&world)[i]!=((u8 *)&worldAfter)[i];
    }
    printf("TRUST_WORLD frame=%u hash=%08x natural_diff=%u pins unchanged\n",elapsedFrames,hash,diff);
    trustScene(slot,birth,"AFTER");
    if(parent||accepted)
    {
        struct StudyTrustReceipt result=studyTrust(birth);
        assert(result.found && result.cooldown && result.points==(accepted?1:0));
        assert(!studyTrust(keys[0]).found);
        for(unsigned i=1;i<4;i++)
        {
            struct StudyTrustReceipt old=studyTrust(keys[i]);
            assert(old.found&&old.points==saved[20*i+16]);
        }
        printf("PASS actual routed %s, oldest displaced; new points=%u cooldown=%u, 3 other earned keys retained\n",
            accepted?"calm A":request?"parent R+A refusal":"parent A refusal",result.points,result.cooldown);
    }
    else
    {
        assert(!memcmp(saved,after,88)&&!studyTrust(birth).found&&!studyPopupBusy());
        puts("PASS full earned trust cache EXACT 88 bytes preserved; no unknown receipt, no popup or mount/spatial commitment");
    }
    char path[128];snprintf(path,sizeof path,"build/atlas-emulator/trust-%s.ppm",trustCacheMode());shot(path);
    if(accepted)
    {
        struct ActorView v=actors();
        player=objectsAddr+36*core->busRead8(core,symbol("gPlayerAvatar")+5);
        assert(studyAdjacentFacing(player,v)==(int)slot);
        frames(1,2);frames(0,4);
        assert(studyTrust(birth).points==1);
        puts("PASS actual ordinary repeated A earned no extra point");
        featureColdContinue(0);studyReadDex(&dexAfter);
        assert(!memcmp(&dex,&dexAfter,sizeof dex)&&!studyTrust(birth).found);
        puts("PASS ordinary native save/cold Continue preserved Dex and cleared session-only trust; no fixture saved");
    }
}

struct TrustTraceEvent { unsigned kind,key,ticks,points; uint32_t birth[4]; };
static void trustReplayRefusal(void)
{
    const char *path=getenv("ATLAS_TRUST_TRACE");assert(path);
    FILE *file=fopen(path,"r");assert(file);
    struct TrustTraceEvent *events=calloc(30000,sizeof *events);assert(events);
    unsigned n=0;int kind;
    while((kind=fgetc(file))!=EOF)
    {
        if(kind=='\n')continue;
        assert(n<30000);struct TrustTraceEvent *e=&events[n++];e->kind=kind;
        if(kind=='K')assert(fscanf(file,"%u %u",&e->key,&e->ticks)==2&&e->ticks<=1200&&e->key<=1023);
        else{assert(kind=='R');assert(fscanf(file,"%x %x %x %x %u",&e->birth[0],&e->birth[1],&e->birth[2],&e->birth[3],&e->points)==5);}
    }
    fclose(file);
    assert(n>=3&&events[n-1].kind=='R'&&!events[n-1].points&&events[n-2].kind=='K'&&!events[n-2].key&&events[n-2].ticks==4
      &&events[n-3].kind=='K'&&events[n-3].key==1&&events[n-3].ticks==2);
    for(unsigned i=0;i<n-3;i++)
    {
        struct TrustTraceEvent *e=&events[i];
        if(e->kind=='K')frames(e->key,e->ticks);
        else
        {
            struct StudyTrustReceipt r=studyTrust(e->birth);assert(r.found&&r.cooldown&&r.points==e->points);
        }
    }
    uint32_t birth[4];memcpy(birth,events[n-1].birth,16);free(events);
    uint32_t p=objectsAddr+36*core->busRead8(core,symbol("gPlayerAvatar")+5);
    int slot=studyAdjacentFacing(p,actors());assert(slot>=0);
    uint32_t actual[4];studyReadBirth(slot,actual);assert(!memcmp(actual,birth,16));
    printf("PASS matched ordinary pre-refusal prefix: %u input/receipt events, exact real stranger in front\n",n-3);
    trustCacheAction(slot,birth,FALSE);
}
