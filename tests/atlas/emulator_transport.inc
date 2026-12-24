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
        if(d && (!fear||greeting))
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
/* Read-only settled step receipt. The observer never changes native save,
 * object, map, trust or transport state. */
static bool mountTestSettled(void)
{
    if(mountTestBusy() || core->busRead8(core,mtAvatar+3)==1)return false;
    uint32_t p=mountTestPlayer();
    return !(core->busRead8(core,p)&2) &&
        core->busRead16(core,p+0x10)==core->busRead16(core,p+0x14) &&
        core->busRead16(core,p+0x12)==core->busRead16(core,p+0x16);
}
static void mountTestWaitSettled(void)
{
    for(unsigned f=0;f<160;f++){
        if(mountTestSettled())return;
        frames(0,1);
    }
    assert(!"Mounted native tile failed to settle");
}
static void mountTestChunk(s32 *cx,s32 *cy)
{
    uint32_t vars=core->busRead32(core,mtSave)+0x139c;
    *cx=(s32)(core->busRead16(core,vars+2*0xfb)|(u32)core->busRead16(core,vars+2*0xfc)<<16);
    *cy=(s32)(core->busRead16(core,vars+2*0xfd)|(u32)core->busRead16(core,vars+2*0xfe)<<16);
}
static uint32_t mountTestAnchor(unsigned resident)
{
    uint32_t found=0;
    for(unsigned i=0;i<4;i++){
        uint32_t a=layerRoam+1212+12*i;
        if(core->busRead8(core,a+9)&&core->busRead8(core,a+8)==resident){
            assert(!found);
            found=a;
        }
    }
    assert(found);
    return found;
}
static void mountTestRideReceipt(uint32_t mount,uint32_t pin,unsigned resident,unsigned sid,int px,int py)
{
    assert(mountTestSettled());
    s32 sx,sy;nativeWorldPosition(&sx,&sy,FALSE);
    assert(sx==px&&sy==py);
    assert(core->busRead8(core,mount+17)&&core->busRead8(core,pin)==resident);
    assert(core->busRead8(core,mount+16)==sid);
    assert((core->busRead32(core,mount+4)&0x7ffffff)==sMountTestKey.x &&
           core->busRead32(core,mount+8)==sMountTestKey.y &&
           core->busRead16(core,mount+12)==sMountTestKey.species);
    const unsigned count=core->busRead8(core,layerRoam+1201);
    assert(resident&&resident<=count&&count<=50);
    unsigned copies=0;
    for(unsigned i=0;i<count;i++){
        uint32_t r=layerRoam+24*i;
        if(core->busRead32(core,r)==sMountTestKey.x&&core->busRead32(core,r+4)==sMountTestKey.y&&
           core->busRead16(core,r+16)==sMountTestKey.species&&!(core->busRead8(core,r+19)&0x18)){
            copies++;
            assert(i+1==resident && core->busRead8(core,r+22));
            assert(core->busRead32(core,r+8)==(uint32_t)px&&core->busRead32(core,r+12)==(uint32_t)py);
        }
    }
    assert(copies==1);
    uint32_t anchor=mountTestAnchor(resident);
    assert(core->busRead8(core,anchor+9)==4);
    assert(core->busRead32(core,anchor)==(uint32_t)px && core->busRead32(core,anchor+4)==(uint32_t)py);
    struct ActorView av=actors();
    for(unsigned i=0;i<3;i++)if(av.mask&(1u<<i)){
        uint32_t slot=rosterAddr+28*i;
        assert((core->busRead32(core,slot+4)&0x7ffffff)!=sMountTestKey.x ||
            core->busRead32(core,slot+8)!=sMountTestKey.y ||
            core->busRead16(core,slot+12)!=sMountTestKey.species);
    }
    uint32_t sprite=spritesAddr+sid*0x44;
    uint32_t rider=spritesAddr+0x44*core->busRead8(core,mountTestPlayer()+0x23);
    assert((core->busRead32(core,sprite+0x1c)&~1u)==symbol("MountSpriteCallback"));
    assert((core->busRead8(core,sprite+0x3e)&5)==1);
    assert(core->busRead16(core,paletteTags+2*(core->busRead16(core,sprite+4)>>12))==(0x4000|sMountTestKey.species));
    assert(core->busRead16(core,sprite+0x20)==core->busRead16(core,rider+0x20));
    assert(core->busRead16(core,sprite+0x22)==core->busRead16(core,rider+0x22));
    assert((int16_t)core->busRead16(core,rider+0x26)==-12);
    assert(presentationOam(sprite,symbol("sOamTables_32x32"),core->busRead16(core,sprite),core->busRead16(core,sprite+2),core->busRead16(core,sprite+4)));
}
/* Send one exact cardinal D-pad step. Drop the button as soon as the native
 * logical tile changes, then await real movement and camera settlement.
 * A transient camera/reconcile frame is not a completed movement receipt. */
static bool mountTestRideStep(int direction,int px,int py)
{
    int x,y;mountTestWaitSettled();mountTestWorld(&x,&y);
    assert(x==px&&y==py);
    for(unsigned retry=0;retry<3;retry++){
        for(unsigned f=0;f<100;f++){
            frames(mtDirKey[direction],1);
            if(mountTestBusy())break;
            mountTestWorld(&x,&y);
            if(x!=px||y!=py)break;
        }
        frames(0,2);mountTestWaitSettled();mountTestWorld(&x,&y);
        if(x!=px||y!=py){
            frames(0,2);mountTestWaitSettled();
            mountTestWorld(&x,&y);
            assert(huntDelta(x,px)==mtDx[direction]&&y-py==mtDy[direction]);
            return true;
        }
        frames(0,30);
    }
    return false;
}
/* Sustain one D-pad direction across four distinct native strides.
 * The pin/anchor must acknowledge each committed cardinal move without
 * losing the carrier or skipping a tile while player input is held. */
static unsigned mountTestHoldSouth(uint32_t mount,uint32_t pin,unsigned resident,unsigned sid,int px,int py)
{
    int lastY=py;unsigned commits=0,partial=0;
    bool endpoint=false;
    uint32_t r=layerRoam+24*(resident-1);
    mountTestRideReceipt(mount,pin,resident,sid,px,py);
    for(unsigned f=0;f<240;f++){
        frames(128,1);
        if(mountTestBusy())continue;
        assert(core->busRead8(core,mount+17)&&core->busRead8(core,pin)==resident&&core->busRead8(core,mount+16)==sid);
        int cy=(int32_t)core->busRead32(core,r+12);
        assert(core->busRead32(core,r+8)==(uint32_t)px);
        uint32_t anchor=mountTestAnchor(resident);
        assert(core->busRead8(core,anchor+9)==4&&core->busRead32(core,anchor)==(uint32_t)px);
        // A VBlank probe may interrupt the few stores in the native
        // commit. Require coherence next frame, rather than count a
        // half-written resident/anchor as a completed receipt.
        if(core->busRead32(core,anchor+4)!=(uint32_t)cy){assert(++partial<=2);continue;}
        partial=0;
        if(cy!=lastY){
            assert(cy==lastY+1);
            lastY=cy;commits++;
        }
        int x,y;mountTestWorld(&x,&y);
        assert(x==px&&y>=py&&y<=py+4);
        if(y==py+4){endpoint=true;break;}
    }
    frames(0,2);mountTestWaitSettled();frames(0,2);
    if(!endpoint)return 0;
    int cy=(int32_t)core->busRead32(core,r+12);
    if(cy!=lastY){
        assert(cy==lastY+1);
        lastY=cy;commits++;
    }
    assert(lastY==py+4&&commits==4);
    mountTestRideReceipt(mount,pin,resident,sid,px,py+4);
    printf("PASS sustained SOUTH D-pad: four consecutive native strides, four exact pin receipts, no duplication\n");
    return commits;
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
    int px,py;mountTestWaitSettled();mountTestWorld(&px,&py);
    // The observed natural approaches have different
    // boarding positions because native wildlife schedules can change.
    // All are in the independently qualified flat plateau component.
    bool westernBoarding=px==4591857&&py==3617475;
    bool easternBoarding=px==4591863&&py==3617473;
    bool farEasternBoarding=px==4591865&&py==3617473;
    assert(westernBoarding||easternBoarding||farEasternBoarding||(px==4591860&&py==3617474));
    assert(core->busRead32(core,mount+20)==(uint32_t)px&&core->busRead32(core,mount+24)==(uint32_t)py);
    unsigned resident=core->busRead8(core,pin);
    mountTestRideReceipt(mount,pin,resident,sid,px,py);
    // Independent host terrain witness found this dry, constant-floor and
    // terrace routes across the actual X and Y chunk seams. All path cells
    // had normal passable terrain; no test teleport or map mutations.
    static const int oldBoardDirections[]={1,3,3,3,1,1,1,1,4,1,4,1};
    static const int westBoardDirections[]={4,4,4,3,3,3,1,1,1,1,4,1,4,1};
    static const int eastBoardDirections[]={1,3,3,3,1,3,3,3,1,1,1,1,4,1,4,1};
    // Gen34 natural schedule on the final terrain ROM reached the same
    // resident from two tiles farther east. Both added west tiles have
    // independently sampled dry rock floor/terrace semantics 0xC518.
    static const int farEastBoardDirections[]={3,3,1,3,3,3,1,3,3,3,1,1,1,1,4,1,4,1};
    const int *directions=westernBoarding?westBoardDirections:easternBoarding?eastBoardDirections:
                          farEasternBoarding?farEastBoardDirections:oldBoardDirections;
    unsigned routeLen=westernBoarding?sizeof(westBoardDirections)/sizeof(*westBoardDirections):
                     easternBoarding?sizeof(eastBoardDirections)/sizeof(*eastBoardDirections):
                     farEasternBoarding?sizeof(farEastBoardDirections)/sizeof(*farEastBoardDirections):sizeof(oldBoardDirections)/sizeof(*oldBoardDirections);
    s32 cx0,cy0;mountTestChunk(&cx0,&cy0);
    int moved=0,crossedX=0,crossedY=0;
    for(unsigned i=0;i<routeLen;i++){
        int d=directions[i],nx=px+mtDx[d],ny=py+mtDy[d];
        if(d==1 && px==4591857&&py==3617475 && i+3<routeLen &&
           directions[i+1]==1&&directions[i+2]==1&&directions[i+3]==1){
            assert(px==4591857&&py==3617475);
            unsigned commits=mountTestHoldSouth(mount,pin,resident,sid,px,py);
            if(commits!=4){fprintf(stderr,"Natural sustained south hold did not reach endpoint\n");return 3;}
            ny=py+4;i+=3;moved+=4;
        }else{
            if(!mountTestRideStep(d,px,py)){
                fprintf(stderr,"Long natural ride step %u blocked at (%d,%d), direction=%d active=%u\n",
                        i+1,px,py,d,core->busRead8(core,mount+17));
                return 3;
            }
            moved++;
        }
        px=nx;py=ny;
        mountTestRideReceipt(mount,pin,resident,sid,px,py);
        s32 cx,cy;mountTestChunk(&cx,&cy);
        assert(cx==px/20&&cy==py/20);
        if(cx!=cx0&&!crossedX){
            assert(cx==cx0+(westernBoarding?1:-1));
            crossedX=1;shot("build/atlas-emulator/transport-chunk-x.ppm");
        }
        if(cy!=cy0&&!crossedY){
            assert(cy==cy0+1);
            crossedY=1;shot("build/atlas-emulator/transport-chunk-south.ppm");
        }
        printf("Long ride step %u: world=(%d,%d) chunk=(%d,%d) home distance=%u pin=%u sprite=%u\n",
               i+1,px,py,cx,cy,mountTestDistance(px,py,sMountTestKey.x,sMountTestKey.y),resident,sid);
    }
    assert(moved==routeLen&&px==4591859&&py==3617481&&crossedX&&crossedY);
    assert(mountTestDistance(px,py,sMountTestKey.x,sMountTestKey.y)==12);
    int birthLocalX=huntDelta(sMountTestKey.x,(int32_t)core->busRead32(core,rivalryMapX));
    int birthLocalY=(int32_t)sMountTestKey.y-(int32_t)core->busRead32(core,rivalryMapY);
    assert(birthLocalX<0||birthLocalX>=35||birthLocalY<0||birthLocalY>=34);
    printf("PASS natural long ride beyond old radius5, actual chunk rebases on both axes, origin outside loaded map, one live identity with unchanged native sprite\n");
    shot("build/atlas-emulator/transport-movement.ppm");
    int nx,ny;
    frames(1,2);frames(0,24);
    assert(!core->busRead8(core,mount+17)&&!core->busRead8(core,pin));
    struct LayerView v;struct ActorView av;
    assert(mountTestRead(&v,&av) && mountTestTarget(&v)>=0);
    assert(v.generation[mountTestTarget(&v)] &&
           (mountTestTarget(&v)!=mountedSlot || v.generation[mountTestTarget(&v)]!=mountedGeneration));
    uint32_t anchor=mountTestAnchor(resident);
    assert(core->busRead8(core,anchor+9)==1);
    int ax=core->busRead32(core,anchor),ay=core->busRead32(core,anchor+4);
    assert(mountTestDistance(ax,ay,px,py)==1);
    assert(mountTestDistance(ax,ay,sMountTestKey.x,sMountTestKey.y)>6);
    assert(layerFind(&v,sMountTestKey)==resident);
    printf("PASS ordinary A dismount restores same immutable native Stantler; retained territory (%d,%d)\n",ax,ay);
    shot("build/atlas-emulator/transport-dismount.ppm");
    mountTestWorld(&px,&py);
    for(unsigned i=0;i<12;i++){
        mountTestWalk(4591860,3617481);
        mountTestWorld(&nx,&ny);
        if(nx!=px||ny!=py)break;
    }
    assert((nx!=px||ny!=py)&&!core->busRead8(core,mount+17));
    mapOpen(ATLAS_DISCOVERY_SURFACE);mapClose();
    featureColdContinue(16);
    assert(!core->busRead8(core,mount+17)&&!core->busRead8(core,pin));
    for(unsigned i=0;i<4;i++)assert(!core->busRead8(core,layerRoam+1212+12*i+9));
    assert(!mtPoints());
    printf("PASS map, save and cold Continue after natural long ride; session anchor/consent cleared\n");
    return 0;
}
