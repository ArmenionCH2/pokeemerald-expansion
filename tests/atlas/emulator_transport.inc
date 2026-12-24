/* Native ground-ride acceptance uses normal key input in a new production
 * world. The chosen individual is a natural host-qualified Stantler, not a
 * substituted pool or injected game state. RTC 1744718405000; seed
 * 2928217779; fifth normal GEO Plateau destination (4591863,3617476).
 * Exact birth (4591862,3617472) is the second naturally selected Stantler.
 * Every interaction and position change below is ordinary controller input.
 * Runtime reads are assertions/route observations, never state writes. */
static struct LayerKey sMountTestKey={4591862,3617472,SPECIES_STANTLER,0};
static uint32_t mtSave,mtAvatar,mtBrain;
static bool mtReady;
static const int mtDx[]={0,0,0,-1,1},mtDy[]={0,1,-1,0,0};
static const unsigned mtDirKey[]={0,128,64,32,16};
static uint32_t mountTestPlayer(void)
{
    return objectsAddr+36*core->busRead8(core,mtAvatar+5);
}
static void mountTestWorld(int *x,int *y)
{
    uint32_t p=mountTestPlayer();
    *x=huntX(core->busRead16(core,p+0x10));*y=huntY(core->busRead16(core,p+0x12));
}
static bool mountTestBusy(void)
{
    return core->busRead8(core,layerUpdating) || core->busRead8(core,layerCamera);
}
static bool mountTestRead(struct LayerView *view,struct ActorView *actorsOut)
{
    *view=observeLayers();
    if(incompleteSince)return false;
    assert(!view->layer);
    *actorsOut=actors();return true;
}
static int mountTestTarget(const struct LayerView *view)
{
    for(unsigned i=0;i<3;i++)
        if((view->mask&(1u<<i)) && layerEqual(view->native[i],sMountTestKey))return i;
    return -1;
}
static void mountTestWalk(int gx,int gy)
{
    if(mountTestBusy()){frames(0,8);return;}
    unsigned key=huntRouteKey(core->busRead32(core,mtSave),gx,gy);
    frames(key,8);frames(0,12);
}
static unsigned mountTestDistance(int x,int y,int ax,int ay)
{
    return abs(huntDelta(x,ax))+abs(y-ay);
}
static bool mountTestDry(int x,int y)
{
    if(x<0||x>=35||y<0||y>=34)return false;
    uint32_t map=core->busRead32(core,layerMap+8);
    unsigned entry=core->busRead16(core,map+2*(35*y+x));
    return !(entry&0xc00) && (entry&1023)!=558;
}
static int mountTestFacing(int ax,int ay)
{
    int px,py;mountTestWorld(&px,&py);
    for(int d=1;d<=4;d++)
        if(huntDelta(ax,px)==mtDx[d] && ay-py==mtDy[d])return d;
    return 0;
}
/* Target must be within the native admission neighborhood. Approach behind
 * its actual current facing direction so unearned trust never bypasses
 * natural fear, and avoid dashing. */
static int mountTestApproach(unsigned maxSteps,bool greeting)
{
    for(unsigned attempt=0;attempt<maxSteps;attempt++)
    {
        struct LayerView v;struct ActorView av;
        if(!mountTestRead(&v,&av)){frames(0,1);continue;}
        int slot=mountTestTarget(&v),px,py;mountTestWorld(&px,&py);
        if(slot<0)
        {
            if(attempt%32==0)printf("Mount target waiting player %d,%d residents=%u mask=%u\n",px,py,v.count,v.mask);
            mountTestWalk(4591863,3617475);continue;
        }
        int ax=huntX(av.x[slot]),ay=huntY(av.y[slot]);
        unsigned face=actorDirection(slot);
        assert(face>=1 && face<=4);
        int d=mountTestFacing(ax,ay);
        unsigned fear=core->busRead8(core,mtBrain+28*slot+22);
        uint32_t p=mountTestPlayer();
        unsigned playerFace=core->busRead8(core,p+0x18)&15;
        if(attempt%16==0)printf("Approach %u player=%d,%d actor=%d,%d face=%u playerFace=%u fear/noise=%u/%u adjacent=%d avatar=%u\n",attempt,px,py,ax,ay,face,playerFace,core->busRead8(core,mtBrain+28*slot+22),core->busRead8(core,mtBrain+28*slot+20),d,core->busRead8(core,mtAvatar+3));
        if(d && (!fear||greeting) && (!mtReady || mountTestDistance(px,py,sMountTestKey.x,sMountTestKey.y)<=5))
        {
            if(playerFace!=(unsigned)d){frames(mtDirKey[d],2);frames(0,4);continue;}
            // Do not insist on a held position while a native actor is
            // actually moving. The ordinary greet/request handler enforces
            // the remaining movement/health/encounter conditions.
            uint32_t o=objectsAddr+36*core->busRead8(core,rosterAddr+28*slot+20);
            if((!mtReady || !core->busRead8(core,mtBrain+28*slot+20)) &&
               !(core->busRead8(core,o)&0x42) && !(core->busRead8(core,o+1)&1) &&
               core->busRead16(core,o+0x10)==core->busRead16(core,o+0x14) &&
               core->busRead16(core,o+0x12)==core->busRead16(core,o+0x16) &&
               core->busRead8(core,mtAvatar+3)!=1 &&
               !(core->busRead8(core,p)&2) &&
               core->busRead16(core,p+0x10)==core->busRead16(core,p+0x14) &&
               core->busRead16(core,p+0x12)==core->busRead16(core,p+0x16) &&
               ((core->busRead8(core,mtBrain+28*slot+27)>>1)&15)<=4)
                return slot;
            frames(0,1);continue;
        }
        if(d && fear && !mtReady){frames(0,1);continue;}
        // Prefer the tile behind the actor, then a perpendicular side.
        // Choose only native passable cells, not the creature's occupied tile.
        int desired=-1;unsigned best=~0u;
        for(int k=1;k<=4;k++)
        {
            int gx=av.x[slot]-mtDx[k],gy=av.y[slot]-mtDy[k];
            if(!mountTestDry(gx,gy))continue;
            if(mtReady && mountTestDistance(huntX(gx),huntY(gy),sMountTestKey.x,sMountTestKey.y)>5)continue;
            unsigned distance=mountTestDistance(px,py,huntX(gx),huntY(gy));
            unsigned score=2*distance+(k==face?0:1);
            if(score<best){best=score;desired=k;}
        }
        if(desired>=1)
            mountTestWalk(huntX(av.x[slot]-mtDx[desired]),huntY(av.y[slot]-mtDy[desired]));
        else frames(0,16);
    }
    return -1;
}

static void mountTestWithdraw(void)
{
    for(unsigned attempt=0;attempt<110;attempt++)
    {
        struct LayerView v;struct ActorView av;
        if(!mountTestRead(&v,&av)){frames(0,1);continue;}
        int slot=mountTestTarget(&v),px,py;mountTestWorld(&px,&py);
        if(slot<0){frames(0,120);return;}
        int ax=huntX(av.x[slot]),ay=huntY(av.y[slot]);
        if(mountTestDistance(px,py,ax,ay)>=5)
        {
            frames(0,112);
            return;
        }
        // Withdraw toward the open east of the known plateau.
        mountTestWalk(ax+6,ay);
    }
    assert(!"Natural greeting separation not achieved");
}
static uint32_t mtTrustEntry(void)
{
    uint32_t base=symbol("sRideTrust");
    for(unsigned i=0;i<4;i++){
        uint32_t e=base+i*20;
        if((core->busRead32(core,e+4)&0x7ffffff)==sMountTestKey.x &&
            core->busRead32(core,e+8)==sMountTestKey.y &&
            core->busRead16(core,e+12)==sMountTestKey.species)return e;
    }
    return 0;
}
static unsigned mtPoints(void)
{
    uint32_t e=mtTrustEntry();
    return e?core->busRead8(core,e+16):0;
}
static void mtWaitCooldown(void)
{
    for(unsigned i=0;i<300;i++){
        uint32_t e=mtTrustEntry();if(!e||!core->busRead8(core,e+17))return;
        frames(0,1);
    }
    assert(!"Ride cooldown did not expire");
}
static int transportGroundTour(void)
{
    assert(core->busRead32(core,symbol("gAtlasWorldSeed"))==2928217779u);
    assert(core->busRead8(core,symbol("sAtlasHabitatFixtureMode"))==0);
    layerRoam=symbol("sRoam");layerAttached=symbol("sAttached");
    layerBreath=symbol("sBreath");layerFault=symbol("sLayerFault");
    layerMap=symbol("gBackupMapLayout");layerUpdating=symbol("sWildlifeUpdating");
    layerCamera=symbol("sAtlasCameraUpdating");
    rivalryMapX=symbol("sMapX");rivalryMapY=symbol("sMapY");
    mtSave=symbol("gSaveBlock1Ptr");mtAvatar=symbol("gPlayerAvatar");
    mtBrain=symbol("sWild");
    uint32_t mount=symbol("sMount"),pin=symbol("sMountedResident");
    for(unsigned i=0;i<5;i++)foodGeo(16);
    uint32_t geo=symbol("gAtlasGeoResult");
    assert(core->busRead32(core,geo)==4591863 && core->busRead32(core,geo+4)==3617476);
    int slot=mountTestApproach(220,false);
    if(slot<0){fprintf(stderr,"Stantler approach unobserved\n");return 3;}
    printf("Natural Stantler adjacent after ordinary approach: slot=%d frame=%u\n",slot,elapsedFrames);
    assert(mtPoints()==0 && !core->busRead8(core,mount+17));
    unsigned generation=core->busRead32(core,rosterAddr+28*slot+16);
    frames(257,2);
    unsigned refusalVisible=0,refusalMood=0;
    for(unsigned f=0;f<60&&!refusalVisible;f++){
        frames(0,1);
        for(unsigned i=0;i<64;i++){
            uint32_t s=spritesAddr+0x44*i;
            if((core->busRead8(core,s+0x3e)&5)!=1 ||
               (core->busRead32(core,s+0x1c)&~1u)!=symbol("SpriteCB_AtlasEmote") ||
               core->busRead16(core,s+0x2e)!=(unsigned)slot ||
               core->busRead32(core,s+0x30)!=generation)continue;
            unsigned mood=core->busRead8(core,s+0x2a);
            if(mood!=2&&mood!=3&&mood!=5&&mood!=7&&mood!=8)continue;
            refusalMood=mood;
            refusalVisible=oamMatch(core->busRead16(core,s),core->busRead16(core,s+2),core->busRead16(core,s+4));
            if(refusalVisible)break;
        }
    }
    assert(mtTrustEntry() && !core->busRead8(core,mount+17) && !mtPoints());
    assert(refusalVisible);
    printf("PASS unearned ride refused with native emotion %u OAM: no trust gain or mount\n",refusalMood);
    shot("build/atlas-emulator/transport-refusal.ppm");
    for(unsigned g=1;g<=3;g++){
        bool earned=false;
        for(unsigned attempt=0;attempt<8;attempt++){
            mountTestWithdraw();mtWaitCooldown();
            slot=mountTestApproach(260,true);
            if(slot<0)continue;
            assert(mtPoints()==g-1);
            frames(1,2);frames(0,12);
            printf("Greeting %u attempt %u: points=%u\n",g,attempt,mtPoints());
            if(mtPoints()==g){earned=true;break;}
        }
        if(!earned){fprintf(stderr,"Natural greeting %u unobserved\n",g);return 3;}
    }
    mtWaitCooldown();assert(mtPoints()==3);mtReady=true;
    bool rode=false;
    unsigned mountedGeneration=0;
    int mountedSlot=-1;
    for(unsigned attempt=0;attempt<5;attempt++){
        slot=mountTestApproach(240,false);
        if(slot>=0){
            int x,y;mountTestWorld(&x,&y);
            mountedSlot=slot;
            mountedGeneration=core->busRead32(core,rosterAddr+28*slot+16);
            printf("MOUNT attempt %u at %d,%d fear=%u noise=%u\n",attempt,x,y,core->busRead8(core,mtBrain+28*slot+22),core->busRead8(core,mtBrain+28*slot+20));
            frames(257,2);frames(0,12);
        }
        if(core->busRead8(core,mount+17)){rode=true;break;}
        mountTestWithdraw();mtWaitCooldown();
    }
    if(!rode){fprintf(stderr,"Natural consenting mount unobserved\n");return 3;}
    assert(core->busRead8(core,pin));
    assert((core->busRead32(core,mount+4)&0x7ffffff)==sMountTestKey.x &&
           core->busRead32(core,mount+8)==sMountTestKey.y &&
           core->busRead16(core,mount+12)==SPECIES_STANTLER);
    unsigned mountedCount=core->busRead8(core,layerRoam+1201),copies=0;
    for(unsigned i=0;i<mountedCount;i++){
        uint32_t r=layerRoam+24*i;
        if(core->busRead32(core,r)==sMountTestKey.x&&core->busRead32(core,r+4)==sMountTestKey.y&&
           core->busRead16(core,r+16)==SPECIES_STANTLER){
            copies++;
            assert(i+1==core->busRead8(core,pin) && core->busRead8(core,r+22));
        }
    }
    assert(copies==1);
    struct ActorView live=actors();
    for(unsigned i=0;i<3;i++)if(live.mask&(1u<<i))
        assert((core->busRead32(core,rosterAddr+28*i+4)&0x7ffffff)!=sMountTestKey.x ||
            core->busRead32(core,rosterAddr+28*i+8)!=sMountTestKey.y ||
            core->busRead16(core,rosterAddr+28*i+12)!=SPECIES_STANTLER);
    unsigned sid=core->busRead8(core,mount+16);assert(sid<64);
    uint32_t sprite=spritesAddr+0x44*sid;
    assert((core->busRead32(core,sprite+0x1c)&~1u)==symbol("MountSpriteCallback"));
    assert((core->busRead8(core,sprite+0x3e)&5)==1);
    uint32_t rider=spritesAddr+0x44*core->busRead8(core,mountTestPlayer()+0x23);
    assert(core->busRead16(core,paletteTags+2*(core->busRead16(core,sprite+4)>>12))==(0x4000|SPECIES_STANTLER));
    assert(core->busRead16(core,sprite+0x20)==core->busRead16(core,rider+0x20));
    assert(core->busRead16(core,sprite+0x22)==core->busRead16(core,rider+0x22));
    assert((int16_t)core->busRead16(core,rider+0x26)==-12);
    assert(presentationOam(sprite,symbol("sOamTables_32x32"),core->busRead16(core,sprite),core->busRead16(core,sprite+2),core->busRead16(core,sprite+4)));
    printf("PASS natural mount after three deliberate greetings: carrier sprite=%u resident=%u\n",sid,core->busRead8(core,pin));
    shot("build/atlas-emulator/transport-mounted.ppm");
    int px,py;mountTestWorld(&px,&py);
    int moved=0;
    for(int d=1;d<=4;d++){
        int x=px+mtDx[d],y=py+mtDy[d];
        if(mountTestDistance(x,y,sMountTestKey.x,sMountTestKey.y)>5)continue;
        frames(mtDirKey[d],24);frames(0,24);
        int nx,ny;mountTestWorld(&nx,&ny);
        printf("Ride direction=%d world %d,%d -> %d,%d active=%u pin=%u avatar=%u\n",d,px,py,nx,ny,core->busRead8(core,mount+17),core->busRead8(core,pin),core->busRead8(core,mtAvatar+3));
        if(nx!=px||ny!=py){moved=1;break;}
    }
    assert(moved&&core->busRead8(core,mount+17));
    mountTestWorld(&px,&py);
    unsigned resident=core->busRead8(core,pin)-1;
    uint32_t r=layerRoam+24*resident;
    assert(core->busRead32(core,r+8)==(uint32_t)px && core->busRead32(core,r+12)==(uint32_t)py);
    shot("build/atlas-emulator/transport-movement.ppm");
    // The first southward step is at the actual local territory edge.
    // Continue one more tile south: even a sustained direction cannot
    // drag the carrier farther from its immutable birth.
    assert(mountTestDistance(px,py,sMountTestKey.x,sMountTestKey.y)==5);
    frames(128,40);frames(0,24);
    int nx,ny;mountTestWorld(&nx,&ny);
    assert(nx==px&&ny==py&&core->busRead8(core,mount+17));
    printf("PASS mounted local territory boundary preserves position and carrier\n");
    frames(1,2);frames(0,24);
    assert(!core->busRead8(core,mount+17)&&!core->busRead8(core,pin));
    struct LayerView v;struct ActorView av;
    assert(mountTestRead(&v,&av) && mountTestTarget(&v)>=0);
    assert(v.generation[mountTestTarget(&v)] &&
           (mountTestTarget(&v)!=mountedSlot || v.generation[mountTestTarget(&v)]!=mountedGeneration));
    printf("PASS ordinary A dismount restores same immutable native Stantler\n");
    shot("build/atlas-emulator/transport-dismount.ppm");
    mountTestWorld(&px,&py);
    for(unsigned i=0;i<12;i++){
        mountTestWalk(4591861,3617475);
        mountTestWorld(&nx,&ny);
        if(nx!=px||ny!=py)break;
    }
    assert((nx!=px||ny!=py)&&!core->busRead8(core,mount+17));
    mapOpen(ATLAS_DISCOVERY_SURFACE);mapClose();
    featureColdContinue(16);
    assert(!core->busRead8(core,mount+17)&&!core->busRead8(core,pin));
    printf("PASS map, save and cold Continue after natural ride\n");
    return 0;
}
