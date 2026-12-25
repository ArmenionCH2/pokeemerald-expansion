/* Native mounted surface swimming, no fixtures or state writes.
 * Gen54 host GEO survey predicts steady Floatzel at (21916161,626023), depth6
 * in the ordinary river reached by the second GEO River landing
 * (21916160,626010). The dry north bank and deep southern water are
 * genuine generated geometry. The route replans from committed live
 * tiles and follows only ordinary D-pad/A/R+A interactions. */
static uint32_t mwSwim,mwBreath,mwStroke;
static uint32_t mwMount,mwPin;
static int mwGoalX=21916161,mwGoalY=626023;
static unsigned (*mwCellFilter)(int x,int y);
static unsigned mwCell(int x,int y)
{
    unsigned e,s;
    if(mwCellFilter&&!mwCellFilter(x,y))return 0;
    if(!mtRampRing(x,y,&e,&s))return 0;
    unsigned role=(s>>4)&15;
    if((s&3)&&(e&1023)>=ATLAS_NATURE_WATER_FIRST&&(e&1023)<ATLAS_NATURE_WATER_FIRST+ATLAS_NATURE_WATER_COUNT
       &&((s&3)!=ATLAS_RIVER||!role||role==7||role==8))return 2;
    if(!(s&3)&&!(e&0xc00)&&(e&1023)!=558)return 1;
    return 0;
}
/* Read-only route through real terrain. Actor occupancy is a veto on its
 * next step; actual native collision/mount policy remain authoritative. */
static int mwRoute(int gx,int gy,bool waterOnly)
{
    uint32_t p=mountTestPlayer();
    int sx=(int16_t)core->busRead16(core,p+0x10),sy=(int16_t)core->busRead16(core,p+0x12);
    assert(sx>=0&&sx<35&&sy>=0&&sy<34);
    int start=sy*35+sx,q[1190],seen[1190],first[1190],head=0,tail=0;
    int best=start,score=mountTestDistance(huntX(sx),huntY(sy),gx,gy);
    struct ActorView av=actors();
    unsigned char cell[1190]={0};
    for(int y=1;y<33;y++)for(int x=1;x<34;x++)
        cell[y*35+x]=mwCell(huntX(x),huntY(y));
    for(int i=0;i<1190;i++)seen[i]=-1;
    q[tail++]=start;seen[start]=0;first[start]=0;
    while(head<tail){
        int at=q[head++],x=at%35,y=at/35;
        int cost=mountTestDistance(huntX(x),huntY(y),gx,gy);
        if(cost<score){score=cost;best=at;}
        if(!cost)break;
        for(int d=1;d<=4;d++){
            int nx=x+mtDx[d],ny=y+mtDy[d],n=ny*35+nx;
            if(nx<1||nx>=34||ny<1||ny>=33||seen[n]>=0||abs(nx-sx)>14||abs(ny-sy)>14
               ||!cell[n]||(waterOnly&&cell[n]!=2))continue;
            if(at==start){
                bool blocked=false;
                for(unsigned i=0;i<3;i++)if((av.mask&(1u<<i))&&av.x[i]==nx&&av.y[i]==ny)blocked=true;
                if(blocked)continue;
            }
            seen[n]=seen[at]+1;first[n]=at==start?d:first[at];q[tail++]=n;
        }
    }
    return first[best];
}
static bool mwWalk(int gx,int gy,bool waterOnly)
{
    mountTestWaitSettled();
    int px,py;mountTestWorld(&px,&py);
    int d=mwRoute(gx,gy,waterOnly);
    if(!d){frames(0,8);return false;}
    return mountTestRideStep(d,px,py);
}
static int mwApproach(unsigned maxSteps,bool greeting)
{
    for(unsigned attempt=0;attempt<maxSteps;attempt++){
        mountTestWaitSettled();
        struct LayerView v;struct ActorView av;
        if(!mountTestRead(&v,&av)){frames(0,1);continue;}
        int slot=mountTestTarget(&v),px,py;mountTestWorld(&px,&py);
        if(slot<0){
            if(attempt%20==0)printf("Water target waiting at %d,%d count=%u mask=%u\n",px,py,v.count,v.mask);
            if(mountTestDistance(px,py,mwGoalX,mwGoalY)>3)mwWalk(mwGoalX,mwGoalY-3,false);
            else{frames(0,40);if(attempt%5==4)mwWalk(mwGoalX-3,mwGoalY,false);}
            continue;
        }
        int ax=huntX(av.x[slot]),ay=huntY(av.y[slot]);
        const unsigned face=actorDirection(slot);assert(face>=1&&face<=4);
        const int d=mountTestFacing(ax,ay);
        unsigned fear=core->busRead8(core,mtBrain+28*slot+22);
        unsigned noise=core->busRead8(core,mtBrain+28*slot+20);
        uint32_t p=mountTestPlayer();
        unsigned playerFace=core->busRead8(core,p+0x18)&15;
        if(attempt%12==0)printf("Floatzel approach %u P=%d,%d F=%d,%d fear/noise=%u/%u adjacent=%d swim=%u\n",
            attempt,px,py,ax,ay,fear,noise,d,core->busRead8(core,mwSwim));
        if(d&&mwCell(px,py)==2&&core->busRead8(core,mwSwim)&&(!fear||greeting)){
            if(playerFace!=(unsigned)d){frames(mtDirKey[d],2);frames(0,4);continue;}
            uint32_t o=objectsAddr+36*core->busRead8(core,rosterAddr+28*slot+20);
            if((!mtReady||!noise)&&!(core->busRead8(core,o)&0x42)&&!(core->busRead8(core,o+1)&1)
               &&core->busRead16(core,o+0x10)==core->busRead16(core,o+0x14)
               &&core->busRead16(core,o+0x12)==core->busRead16(core,o+0x16)
               &&((core->busRead8(core,mtBrain+28*slot+27)>>1)&15)<=4)
                return slot;
            frames(0,1);continue;
        }
        if(d&&fear&&!mtReady){frames(0,1);continue;}
        // Do not chase the creature around its birth territory with noisy
        // repeated strokes. Pause within its two/three-tile neighborhood;
        // quiet lets voluntary movement and the ordinary noise/fear decay
        // supply a genuine adjacent encounter before another short step.
        unsigned dist=mountTestDistance(px,py,ax,ay);
        if(dist<=3&&!fear&&(attempt%5!=4||noise)){
            frames(0,24);continue;
        }
        int desired=-1;unsigned best=~0u;
        for(int k=1;k<=4;k++){
            int gx=ax-mtDx[k],gy=ay-mtDy[k];
            if(mwCell(gx,gy)!=2)continue;
            unsigned score=2*mountTestDistance(px,py,gx,gy)+(k==face?0:(fear?12:3));
            if(score<best){best=score;desired=k;}
        }
        if(desired>=1)mwWalk(ax-mtDx[desired],ay-mtDy[desired],false);
        else frames(0,12);
    }
    return -1;
}
static void mwWithdraw(void)
{
    for(unsigned a=0;a<80;a++){
        mountTestWaitSettled();
        struct LayerView v;struct ActorView av;
        if(!mountTestRead(&v,&av)){frames(0,1);continue;}
        int slot=mountTestTarget(&v),px,py;mountTestWorld(&px,&py);
        if(slot<0){frames(0,120);return;}
        int ax=huntX(av.x[slot]),ay=huntY(av.y[slot]);
        if(mountTestDistance(px,py,ax,ay)>=5){frames(0,112);return;}
        // Retreat into the river's open southern or eastward side. Keep
        // within local admission radius but outside the five-tile bond visit.
        int gx=ax+(px>=ax?6:-6),gy=ay;
        if(mwCell(gx,gy)!=2){gx=ax;gy=ay+6;}
        if(!mwWalk(gx,gy,false))frames(0,8);
    }
    assert(!"Natural aquatic greeting separation not achieved");
}
static uint32_t mwRider(void)
{
    return spritesAddr+0x44*core->busRead8(core,mountTestPlayer()+0x23);
}
static void mwReadArt(unsigned char out[256])
{
    uint32_t r=mwRider();unsigned tile=core->busRead16(core,r+4)&1023;
    bytes(0x06010000+32*tile,out,256);
}
/* Compare actual OBJ VRAM to the real trainer facing source, or ordinary
 * swim-frame buffer; this distinguishes restoration from a different
 * arbitrary sprite. A bounded normal frame wait permits VBlank copies. */
static void mwArtMatches(bool swimming)
{
    unsigned char art[256],expected[256];
    bool matched=false;
    for(unsigned f=0;f<50;f++){
        frames(0,1);
        if(mountTestBusy())continue;
        uint32_t rider=mwRider(),images=core->busRead32(core,rider+0x0c);
        assert(images>=0x08000000u&&images<0x0a000000u);
        assert(core->busRead16(core,images+4)==256&&core->busRead8(core,images+6));
        unsigned d=core->busRead8(core,mountTestPlayer()+0x18)&15,pose=d==1?0:d==2?1:2;
        uint32_t native=core->busRead32(core,images)+pose*256;
        mwReadArt(art);bytes(swimming?symbol("sSwimFrame"):native,expected,256);
        if(!memcmp(art,expected,256)){
            if(swimming){bytes(native,expected,256);assert(memcmp(art,expected,256));}
            matched=true;break;
        }
    }
    assert(matched);
}
static void mwReceipt(unsigned resident,unsigned sid,int x,int y)
{
    mountTestWaitSettled();
    assert(core->busRead8(core,mwMount+19)==2&&!core->busRead8(core,mwSwim)&&!core->busRead16(core,mwBreath));
    assert(mwCell(x,y)==2);
    mountTestRideReceipt(mwMount,mwPin,resident,sid,x,y);
}
static void mwTo(unsigned resident,unsigned sid,int gx,int gy)
{
    for(unsigned i=0;i<80;i++){
        mountTestWaitSettled();int px,py;mountTestWorld(&px,&py);
        if(px==gx&&py==gy)return;
        int d=mwRoute(gx,gy,true);
        if(!d){frames(0,8);continue;}
        if(mountTestRideStep(d,px,py)){
            mwReceipt(resident,sid,px+mtDx[d],py+mtDy[d]);
            printf("PASS mounted water cardinal receipt at %d,%d, identity %u sprite %u\n",px+mtDx[d],py+mtDy[d],resident,sid);
        }
    }
    assert(!"Natural water mount route not reached");
}
/* Prove a deep Floatzel stride uses the native six-tick current movement
 * rather than the ordinary 20-tick swimming cadence. The immutable
 * identity and physical tile receipt are checked separately. */
static void mwDeepStride(unsigned resident,unsigned sid)
{
    int px,py;mountTestWaitSettled();mountTestWorld(&px,&py);
    assert(px==21916164&&py==626019);
    bool began=false,saw=false;
    for(unsigned f=0;f<120;f++){
        frames(began?0:128,1);
        if(mountTestBusy()){
            uint32_t frame=core->frameCounter(core);unsigned steps=0;
            while(mountTestBusy()&&steps<250000){core->step(core);steps++;assert(core->frameCounter(core)-frame<=2);}
            assert(!mountTestBusy());
            elapsedFrames+=core->frameCounter(core)-frame;
        }
        int x,y;mountTestWorld(&x,&y);
        if(x!=px||y!=py)began=true;
        uint32_t r=mwRider();
        if(core->busRead8(core,mountTestPlayer()+0x1c)==0x29&&core->busRead16(core,r+0x32)==1){
            assert(core->busRead16(core,r+0x36)==2); // MOVE_SPEED_FAST_2
            unsigned tick=core->busRead16(core,r+0x38);assert(tick>=1&&tick<6);saw=true;
        }
        assert(core->busRead8(core,mwMount+17)&&core->busRead8(core,mwMount+16)==sid&&core->busRead8(core,mwPin)==resident);
        if(began&&mountTestSettled())break;
    }
    assert(began&&saw&&core->busRead16(core,mwRider()+0x38)==6);
    mwReceipt(resident,sid,px,py+1);
    printf("PASS deep Floatzel stride used native current action, exact six update timer and one cardinal tile\n");
}
static int transportWaterTour(void)
{
    assert(core->busRead32(core,symbol("gAtlasWorldSeed"))==2928217779u);
    assert(!core->busRead8(core,symbol("sAtlasHabitatFixtureMode")));
    sMountTestKey=(struct LayerKey){21916161,626023,SPECIES_FLOATZEL,0};
    layerRoam=symbol("sRoam");layerAttached=symbol("sAttached");
    layerBreath=symbol("sBreath");layerFault=symbol("sLayerFault");
    layerMap=symbol("gBackupMapLayout");layerUpdating=symbol("sWildlifeUpdating");
    layerCamera=symbol("sAtlasCameraUpdating");
    rivalryMapX=symbol("sMapX");rivalryMapY=symbol("sMapY");
    mtSave=symbol("gSaveBlock1Ptr");mtAvatar=symbol("gPlayerAvatar");mtBrain=symbol("sWild");
    mwMount=symbol("sMount");mwPin=symbol("sMountedResident");
    mwSwim=symbol("sSwimming");mwBreath=symbol("sBreath");mwStroke=symbol("sStrokeClock");
    uint32_t geo=symbol("gAtlasGeoResult");
    trInit();for(unsigned i=0;i<2;i++)assert(gvGeo(3));
    assert(core->busRead32(core,geo)==21916160u&&core->busRead32(core,geo+4)==626010u);
    int slot=mwApproach(160,false);
    if(slot<0){fprintf(stderr,"Natural Floatzel not approached\n");return 3;}
    assert(core->busRead8(core,mwSwim)&&!mtPoints()&&!core->busRead8(core,mwMount+17));
    unsigned gen=core->busRead32(core,rosterAddr+28*slot+16);
    printf("Natural Floatzel surface identity admitted and approached: birth=%d,%d slot=%d gen=%u\n",mwGoalX,mwGoalY,slot,gen);
    frames(257,2);unsigned refused=0;
    for(unsigned f=0;f<80&&!refused;f++){
        frames(0,1);
        for(unsigned i=0;i<64;i++){
            uint32_t s=spritesAddr+0x44*i;
            if((core->busRead8(core,s+0x3e)&5)!=1||(core->busRead32(core,s+0x1c)&~1u)!=symbol("SpriteCB_AtlasEmote")
               ||core->busRead16(core,s+0x2e)!=(unsigned)slot||core->busRead32(core,s+0x30)!=gen)continue;
            unsigned mood=core->busRead8(core,s+0x2a);
            if(mood!=2&&mood!=3&&mood!=5&&mood!=7&&mood!=8)continue;
            refused=oamMatch(core->busRead16(core,s),core->busRead16(core,s+2),core->busRead16(core,s+4));
            if(refused)break;
        }
    }
    assert(refused&&mtTrustEntry()&&!mtPoints()&&!core->busRead8(core,mwMount+17)&&!core->busRead16(core,mwBreath));
    shot("build/atlas-emulator/transport-water-refusal.ppm");
    printf("PASS native unearned aquatic mount refusal (no dive, trust or ownership gain)\n");
    for(unsigned g=1;g<=3;g++){
        bool earned=false;
        for(unsigned a=0;a<7;a++){
            mwWithdraw();mtWaitCooldown();slot=mwApproach(180,true);
            if(slot<0)continue;
            assert(mtPoints()==g-1);
            frames(1,2);frames(0,12);
            assert(!core->busRead16(core,mwBreath));
            printf("Aquatic greeting %u attempt %u points=%u\n",g,a,mtPoints());
            if(mtPoints()==g){earned=true;break;}
        }
        if(!earned){fprintf(stderr,"Natural aquatic greeting %u unobserved\n",g);return 3;}
    }
    mtWaitCooldown();mtReady=true;
    bool boarded=false;
    unsigned char swimArt[256],mountedArt[256];
    for(unsigned a=0;a<5;a++){
        slot=mwApproach(180,false);
        if(slot>=0){
            assert(mtPoints()==3&&core->busRead8(core,mwSwim));
            mwReadArt(swimArt);
            frames(257,2);frames(0,16);
        }
        if(core->busRead8(core,mwMount+17)){boarded=true;break;}
        mwWithdraw();mtWaitCooldown();
    }
    if(!boarded){fprintf(stderr,"Natural consenting Floatzel mount unobserved\n");return 3;}
    unsigned sid=core->busRead8(core,mwMount+16),resident=core->busRead8(core,mwPin);
    int px,py;mountTestWaitSettled();mountTestWorld(&px,&py);
    mwReceipt(resident,sid,px,py);
    assert(core->busRead8(core,mwStroke)==0);
    mwArtMatches(false);mwReadArt(mountedArt);assert(memcmp(swimArt,mountedArt,256));
    shot("build/atlas-emulator/transport-water-mounted.ppm");
    printf("PASS natural Floatzel boarding %d,%d resident=%u sprite=%u, swimmer art replaced by mounted trainer art\n",px,py,resident,sid);

    // The verified shore step (at x=21916164) is ordinary shallow water
    // on y=626013 with dry ground directly north at y=626012.
    mwTo(resident,sid,21916164,626013);
    assert(mwCell(21916164,626013)==2&&mwCell(21916164,626012)==1);
    frames(64,48);frames(0,5);mwReceipt(resident,sid,21916164,626013);
    shot("build/atlas-emulator/transport-water-shore-refusal.ppm");
    printf("PASS mounted water carrier refuses dry north bank for 48 held frames\n");
    mwTo(resident,sid,21916164,626019);
    mwDeepStride(resident,sid);
    // Exact selected deep wet location. A safely releases the original
    // resident into a vacant adjacent water tile, not a cloned identity.
    frames(1,2);frames(0,24);
    assert(!core->busRead8(core,mwMount+17)&&!core->busRead8(core,mwPin));
    assert(core->busRead8(core,mwSwim)&&!core->busRead16(core,mwBreath));
    struct LayerView v;struct ActorView av;
    assert(mountTestRead(&v,&av)&&mountTestTarget(&v)>=0&&layerFind(&v,sMountTestKey)==resident);
    assert((int16_t)core->busRead16(core,mwRider()+0x26)==0);
    mwArtMatches(true);unsigned char releasedArt[256];mwReadArt(releasedArt);assert(memcmp(mountedArt,releasedArt,256));
    shot("build/atlas-emulator/transport-water-released.ppm");
    printf("PASS release same Floatzel identity, ordinary swimming and neutral sprite offset restored\n");

    // The independent Gen54 host survey established all 45 cells in the
    // exact rectangle x21916160..68/y626019..23 as ordinary water with
    // depth 5 or 6 and a passable submerged destination. Find a genuinely
    // empty adjacent facing position with ordinary swimmer keys rather than
    // forcing a fixed stroke through a naturally released wildlife actor.
    bool dived=false;
    for(unsigned attempt=0;attempt<35&&!dived;attempt++){
        mountTestWaitSettled();mountTestWorld(&px,&py);
        unsigned face=core->busRead8(core,mountTestPlayer()+0x18)&15;assert(face>=1&&face<=4);
        struct ActorView actor=actors();int aheadX=px+mtDx[face],aheadY=py+mtDy[face];
        bool frontOccupied=false;
        for(unsigned k=0;k<3;k++)if((actor.mask&(1u<<k))&&huntX(actor.x[k])==aheadX&&huntY(actor.y[k])==aheadY)
            frontOccupied=true;
        assert(px>=21916160&&px<=21916168&&py>=626019&&py<=626023);
        if(!frontOccupied&&mwCell(aheadX,aheadY)==2){
            frames(257,2);frames(0,16);
            assert(!core->busRead16(core,mwBreath)&&!core->busRead8(core,mwMount+17));
            // Recheck after the refused request: a native actor may have
            // walked into the player's facing tile in the meantime.
            mountTestWaitSettled();mountTestWorld(&px,&py);
            face=core->busRead8(core,mountTestPlayer()+0x18)&15;
            aheadX=px+mtDx[face];aheadY=py+mtDy[face];actor=actors();
            bool stillEmpty=true;
            for(unsigned k=0;k<3;k++)if((actor.mask&(1u<<k))&&huntX(actor.x[k])==aheadX&&huntY(actor.y[k])==aheadY)stillEmpty=false;
            if(stillEmpty){
                frames(1,2);frames(0,24);
                assert(core->busRead16(core,mwBreath)>0);
                dived=true;
                shot("build/atlas-emulator/transport-water-post-dive.ppm");
                printf("PASS empty-facing R+A refusal then ordinary A dive at %d,%d\n",px,py);
                break;
            }
        }
        int best=-1,clearance=-1;
        // Native occupancy stays authoritative; prefer a free stroke away
        // from all nearby actors, retaining the surveyed deep rectangle.
        for(int d=1;d<=4;d++){
            int nx=px+mtDx[d],ny=py+mtDy[d],fx=nx+mtDx[d],fy=ny+mtDy[d];
            if(nx<21916160||nx>21916168||ny<626019||ny>626023||mwCell(nx,ny)!=2||mwCell(fx,fy)!=2)continue;
            int near=20;bool blocked=false;
            for(unsigned k=0;k<3;k++)if(actor.mask&(1u<<k)){
                int ax=huntX(actor.x[k]),ay=huntY(actor.y[k]);
                if((ax==nx&&ay==ny)||(ax==fx&&ay==fy))blocked=true;
                int dst=mountTestDistance(nx,ny,ax,ay);if(dst<near)near=dst;
            }
            if(!blocked&&near>clearance){best=d;clearance=near;}
        }
        if(best>=1)mountTestRideStep(best,px,py);else frames(0,18);
    }
    assert(dived);
    frames(1,2);frames(0,24);assert(!core->busRead16(core,mwBreath));
    printf("PASS ordinary dive and surface controls after aquatic mount release\n");

    for(unsigned i=0;i<45;i++){
        mountTestWaitSettled();mountTestWorld(&px,&py);
        if(px==21916164&&py==626010)break;
        mwWalk(21916164,626010,false);
    }
    mountTestWaitSettled();mountTestWorld(&px,&py);
    assert(px==21916164&&py==626010&&!core->busRead8(core,mwSwim));
    shot("build/atlas-emulator/transport-water-return-ashore.ppm");
    featureColdContinue(3);
    mountTestWorld(&px,&py);
    assert(px==21916164&&py==626010&&!core->busRead8(core,mwMount+17)&&!core->busRead8(core,mwPin)&&!core->busRead16(core,mwBreath)&&!mtPoints());
    printf("PASS ordinary shore return, save and cold Continue after natural surface-water riding\n");
    return 0;
}
