/* Natural Xatu spatial transport witness. Gen54 seed1704718496, RTC
 * 1744718479000, fifth ordinary GEO Low Hills destination. The sampler
 * observes actual settled native individual positions and its exact
 * remembered coordinates. All state changes use controller inputs. */
static const struct LayerKey spBirth={25464309,3617522,SPECIES_XATU,0};
static const struct LayerKey spPeer={25464301,3617526,SPECIES_XATU,0};
struct SpPlace { int32_t x,y; unsigned strength,visits,index; };
static uint32_t spMemory,spMain,spOverworld;
static struct SpPlace spInitial[4],spVisited[256],spNew[64],spArrivalTarget;
static unsigned spInitialCount,spVisitedCount,spNewCount,spMemorySamples;
static bool spObserveArrival,spArrived,spResetPhase,spResetSeen;
static unsigned spArrivalResident,spArrivalGeneration;
static int spLastX,spLastY;static bool spLastSeen;

static bool spSame(struct SpPlace a,struct SpPlace b){return a.x==b.x&&a.y==b.y;}
static bool spContains(const struct SpPlace *places,unsigned count,struct SpPlace p)
{
    for(unsigned i=0;i<count;i++)if(spSame(places[i],p))return true;
    return false;
}
static bool spKey(uint32_t addr,struct LayerKey k)
{
    uint32_t packed=core->busRead32(core,addr+4);
    return core->busRead32(core,addr)==core->busRead32(core,symbol("gAtlasWorldSeed"))
      &&(packed&0x7ffffff)==k.x&&((packed>>27)&3)==k.layer
      &&core->busRead32(core,addr+8)==k.y
      &&core->busRead16(core,addr+12)==k.species
      &&core->busRead16(core,addr+14)==54;
}
/* Exactly read the fixed 396-byte live ARM memory contract. No native
 * function calls, and no observer-owned shadow memory grants permission. */
static unsigned spReadMemory(struct LayerKey key,struct SpPlace out[4])
{
    if(core->busRead32(core,spMemory+384)!=1704718496u ||
       core->busRead16(core,spMemory+392)!=54)return 0;
    for(unsigned k=0;k<4;k++){
        uint32_t a=spMemory+96*k;
        if(!spKey(a,key))continue;
        unsigned n=0;
        for(unsigned p=0;p<4;p++){
            uint32_t r=a+16+16*p;
            unsigned strength=core->busRead8(core,r+12),visits=core->busRead8(core,r+13);
            if(!strength)continue;
            assert(strength<=15&&visits&&visits<=15);
            struct SpPlace place={(int32_t)core->busRead32(core,r),(int32_t)core->busRead32(core,r+4),strength,visits,p};
            for(unsigned j=0;j<n;j++)assert(mountTestDistance(place.x,place.y,out[j].x,out[j].y)>=4);
            out[n++]=place;
        }
        return n;
    }
    return 0;
}
static bool spDeparted(struct LayerKey key,unsigned index)
{
    assert(index<4);
    for(unsigned k=0;k<4;k++){
        uint32_t a=spMemory+96*k;
        if(spKey(a,key))return !!core->busRead8(core,a+16+16*index+14);
    }
    return false;
}
static int spNativeKey(struct LayerKey key,unsigned *resident,unsigned *generation,int *x,int *y,bool settled)
{
    if(core->busRead32(core,spMain+4)!=spOverworld || mountTestBusy())return -1;
    for(unsigned i=0;i<3;i++){
        uint32_t slot=rosterAddr+28*i;
        if(core->busRead8(core,slot+25)!=2||!spKey(slot,key))continue;
        unsigned id=core->busRead8(core,slot+20),rid=core->busRead8(core,layerAttached+i);
        if(id>=16||!rid||rid>50)continue;
        uint32_t o=objectsAddr+36*id;
        if(!(core->busRead8(core,o)&1)||(core->busRead8(core,o+2)&1))continue;
        int cx=(int16_t)core->busRead16(core,o+0x10),cy=(int16_t)core->busRead16(core,o+0x12);
        int ox=(int16_t)core->busRead16(core,o+0x14),oy=(int16_t)core->busRead16(core,o+0x16);
        if(settled&&((core->busRead8(core,o)&0x42)||cx!=ox||cy!=oy))continue;
        *x=huntX(cx);*y=huntY(cy);*resident=rid;*generation=core->busRead32(core,slot+16);
        return i;
    }
    return -1;
}
static void spatialObserveFrame(void)
{
    if(spResetPhase){
        if(core->busRead32(core,spMemory+384)!=1704718496u)spResetSeen=true;
        return;
    }
    if(core->busRead32(core,spMain+4)!=spOverworld||mountTestBusy())return;
    int x,y;unsigned id,gen;
    if(spNativeKey(spBirth,&id,&gen,&x,&y,true)>=0){
        struct SpPlace p={.x=x,.y=y};
        spLastX=x;spLastY=y;spLastSeen=true;
        if(skDry(x,y,NULL)&&!spContains(spVisited,spVisitedCount,p)){
            assert(spVisitedCount<sizeof(spVisited)/sizeof(spVisited[0]));
            spVisited[spVisitedCount++]=p;
        }
        if(spObserveArrival&&!spArrived&&spSame(p,spArrivalTarget)){
            spArrived=true;spArrivalResident=id;spArrivalGeneration=gen;
        }
    }
    if(spObserveArrival)return;
    struct SpPlace known[4];
    unsigned n=spReadMemory(spBirth,known);
    spMemorySamples++;
    for(unsigned i=0;i<n;i++){
        if(spContains(spInitial,spInitialCount,known[i])||spContains(spNew,spNewCount,known[i]))continue;
        assert(spNewCount<sizeof(spNew)/sizeof(spNew[0]));
        spNew[spNewCount++]=known[i];
        printf("NPC memory observed new destination %d,%d strength=%u visits=%u frame=%u, native settled witness=%u\n",
            known[i].x,known[i].y,known[i].strength,known[i].visits,elapsedFrames,
            spContains(spVisited,spVisitedCount,known[i]));
    }
}
static unsigned spWitnessedCurrent(void)
{
    struct SpPlace known[4];unsigned n=spReadMemory(spBirth,known),count=0;
    for(unsigned i=0;i<n;i++)
        if(spContains(spNew,spNewCount,known[i])&&spContains(spVisited,spVisitedCount,known[i]))count++;
    return count;
}
/* A real nearby animal can walk autonomously only while the player does
 * not chase its immediate position. Ordinary walking to a dry out-of-
 * sight spot restarts observations when actor admission shifts. */
static void spWaitMemory(void)
{
    for(unsigned i=0;i<3600;i++){
        frames(0,1);
        if(spMemorySamples&&spWitnessedCurrent()&&spVisitedCount>=2){
            struct SpPlace known[4];if(spReadMemory(spBirth,known)>=2)return;
        }
        if(i%180!=179||mountTestBusy())continue;
        int px,py;mountTestWorld(&px,&py);
        int ax=(int32_t)spBirth.x,ay=(int32_t)spBirth.y;
        unsigned resident=0,gen=0;
        int slot=spNativeKey(spBirth,&resident,&gen,&ax,&ay,false);
        // Wait behind its actual facing when it is present. When culled,
        // visit different birth-neighborhood standpoints through real keys.
        int dir=slot>=0?(int)actorDirection(slot):1+(i/180)%4;
        assert(dir>=1&&dir<=4);
        int gx=ax-5*mtDx[dir],gy=ay-5*mtDy[dir];
        if(!skDry(gx,gy,NULL)){gx=(int32_t)spBirth.x;gy=(int32_t)spBirth.y+5;}
        if(px!=gx||py!=gy)skWalk(gx,gy);
        printf("Spatial memory watch frame=%u target=%d,%d resident=%u native=%d places=%u witnessed=%u\n",
            i,ax,ay,resident,slot,spNewCount,spWitnessedCurrent());
    }
    assert(!"Natural Xatu did not establish distinct witnessed destinations");
}

static uint32_t spMenu;
struct SpChoice { struct SpPlace companion; int32_t playerX,playerY; };
static bool spMenuActive(void){return !!core->busRead8(core,spMenu+114);}
static struct SpChoice spChoice(unsigned i)
{
    assert(i<core->busRead8(core,spMenu+112)&&i<4);
    uint32_t r=spMenu+32+20*i;
    return (struct SpChoice){
        {(int32_t)core->busRead32(core,r),(int32_t)core->busRead32(core,r+4),
            core->busRead8(core,r+16),core->busRead8(core,r+17),core->busRead8(core,r+18)},
        (int32_t)core->busRead32(core,r+8),(int32_t)core->busRead32(core,r+12)};
}
static unsigned spCheckMenu(void)
{
    assert(spMenuActive()&&spKey(spMenu,spBirth));
    unsigned n=core->busRead8(core,spMenu+112),cursor=core->busRead8(core,spMenu+113);
    assert(n>=1&&n<=4&&cursor<n);
    int px,py;mountTestWorld(&px,&py);
    assert((int32_t)core->busRead32(core,spMenu+24)==px&&(int32_t)core->busRead32(core,spMenu+28)==py);
    struct SpPlace known[4];unsigned count=spReadMemory(spBirth,known);
    for(unsigned i=0;i<n;i++){
        struct SpChoice c=spChoice(i);bool found=false;
        for(unsigned j=0;j<count;j++)
            if(spSame(c.companion,known[j])){
                assert(c.companion.index==known[j].index&&
                    c.companion.strength==known[j].strength&&c.companion.visits==known[j].visits);
                found=true;
            }
        assert(found&&mountTestDistance(c.companion.x,c.companion.y,c.playerX,c.playerY)==1);
        unsigned ca,pa;
        assert(skDry(c.companion.x,c.companion.y,&ca)&&skDry(c.playerX,c.playerY,&pa)&&ca==pa);
        assert(!skOccupied(c.companion.x,c.companion.y)&&!skOccupied(c.playerX,c.playerY));
        assert(mountTestDistance(px,py,c.playerX,c.playerY)>=3);
        for(unsigned j=0;j<i;j++)assert(!spSame(c.companion,spChoice(j).companion));
        printf("Spatial UI row %u exact individual memory (%d,%d) player (%d,%d) strength=%u visits=%u index=%u native witnessed=%u\n",
            i,c.companion.x,c.companion.y,c.playerX,c.playerY,c.companion.strength,c.companion.visits,
            c.companion.index,spContains(spVisited,spVisitedCount,c.companion));
    }
    return n;
}
/* Native same-key actor binding is first committed before an OBJ refresh.
 * Capture presentation only after its actual hardware OAM appears, without
 * changing player controls or substituting art. */
static void spWaitVisual(unsigned resident,int px,int py)
{
    for(unsigned f=0;f<90;f++){
        if(!mountTestBusy()&&core->busRead32(core,spMain+4)==spOverworld){
            unsigned id,gen;int x,y;
            int slot=spNativeKey(spBirth,&id,&gen,&x,&y,false);
            if(slot>=0&&id==resident&&mountTestDistance(px,py,x,y)<=6){
                unsigned sid=core->busRead8(core,rosterAddr+28*slot+21);
                assert(sid<64);
                uint32_t spr=spritesAddr+0x44*sid;
                if((core->busRead8(core,spr+0x3e)&5)==1&&
                   presentationOam(spr,symbol("sOamTables_32x32"),core->busRead16(core,spr),core->busRead16(core,spr+2),core->busRead16(core,spr+4))){
                    printf("PASS Xatu original resident %u native hardware OAM visible at %d,%d after %u neutral frames\n",resident,x,y,f);
                    return;
                }
            }
        }
        frames(0,1);
        int bx,by;mountTestWorld(&bx,&by);assert(px==bx&&py==by);
    }
    assert(!"Xatu exact native presentation not visible after settled spatial menu/arrival");
}
static bool spWalkTo(int gx,int gy,unsigned limit)
{
    for(unsigned i=0;i<limit;i++){
        mountTestWaitSettled();int x,y;mountTestWorld(&x,&y);
        if(x==gx&&y==gy)return true;
        skWalk(gx,gy);
    }
    return false;
}
static bool spOpenMenu(void)
{
    for(unsigned attempt=0;attempt<6;attempt++){
        mtWaitCooldown();int slot=skApproach(240,false);
        if(slot<0)continue;
        assert(mtPoints()==3);
        frames(257,2);frames(0,6);
        for(unsigned w=0;w<30&&!spMenuActive();w++)frames(0,1);
        if(spMenuActive()&&core->busRead8(core,spMenu+112))return true;
        if(spMenuActive()){
            puts("Spatial selector had no safe currently remembered pair; cancel and let native actor move");
            frames(2,2);frames(0,12);assert(!spMenuActive());
        }
        skWithdraw();
    }
    return false;
}
static int transportSpatialTour(void)
{
    assert(core->busRead32(core,symbol("gAtlasWorldSeed"))==1704718496u);
    assert(!core->busRead8(core,symbol("sAtlasHabitatFixtureMode")));
    assert(core->busRead16(core,symbol("sAtlasGenerationVersion"))==54);
    skBirth=spBirth;sMountTestKey=spBirth;
    layerRoam=symbol("sRoam");layerAttached=symbol("sAttached");
    layerBreath=symbol("sBreath");layerFault=symbol("sLayerFault");
    layerMap=symbol("gBackupMapLayout");layerUpdating=symbol("sWildlifeUpdating");
    layerCamera=symbol("sAtlasCameraUpdating");
    rivalryMapX=symbol("sMapX");rivalryMapY=symbol("sMapY");
    mtSave=symbol("gSaveBlock1Ptr");mtAvatar=symbol("gPlayerAvatar");mtBrain=symbol("sWild");
    skMount=symbol("sMount");skPin=symbol("sMountedResident");
    spMemory=symbol("sSpatialMemory");spMenu=symbol("sSpatial");
    spMain=symbol("gMain");spOverworld=symbol("CB2_Overworld")|1u;
    uint32_t geo=symbol("gAtlasGeoResult");
    trInit();for(unsigned i=0;i<5;i++)assert(gvGeo(43));
    assert(core->busRead32(core,geo)==25464308u&&core->busRead32(core,geo+4)==3617524u);
    spInitialCount=spReadMemory(spBirth,spInitial);
    spatialObserveFrames=true;
    assert(spWalkTo(25464308,3617526,30));
    spWaitMemory();
    assert(spWitnessedCurrent()&&spMemorySamples);
    printf("PASS actual Xatu walked to new personally remembered dry destination; initial=%u settled positions=%u new memory slots=%u witnessed retained=%u\n",
        spInitialCount,spVisitedCount,spNewCount,spWitnessedCurrent());
    shot("build/atlas-emulator/transport-spatial-witness.ppm");

    // A deliberately visited player-only coordinate, outside all three
    // forecast Xatu natal neighborhoods, is not granted as Xatu memory.
    struct SpPlace playerOnly={.x=25464320,.y=3617516};
    assert(spWalkTo(playerOnly.x,playerOnly.y,65));
    struct SpPlace check[4];unsigned checked=spReadMemory(spBirth,check);
    assert(checked>0&&!spContains(check,checked,playerOnly)&&!spContains(spVisited,spVisitedCount,playerOnly));
    printf("PASS player-only explored tile %d,%d did not grant Xatu memory\n",playerOnly.x,playerOnly.y);

    int slot=skApproach(280,true);
    if(slot<0){fprintf(stderr,"Natural Xatu quiet approach unobserved\n");return 3;}
    assert(!mtPoints()&&!spMenuActive());
    struct ActorView native=actors();int px,py;mountTestWorld(&px,&py);
    assert(mountTestDistance(px,py,huntX(native.x[slot]),huntY(native.y[slot]))==3);
    frames(257,2);frames(0,15);
    assert(!mtTrustEntry()&&!mtPoints()&&!spMenuActive()&&!core->busRead8(core,skMount+17));
    puts("PASS Xatu R+A from three tiles cannot authorize spatial transport");
    for(unsigned g=1;g<=3;g++){
        bool earned=false;
        for(unsigned attempt=0;attempt<8&&!earned;attempt++){
            skWithdraw();mtWaitCooldown();slot=skApproach(250,true);
            if(slot<0)continue;
            assert(mtPoints()==g-1);
            native=actors();mountTestWorld(&px,&py);
            assert(mountTestDistance(px,py,huntX(native.x[slot]),huntY(native.y[slot]))==3);
            frames(1,2);frames(0,12);
            printf("Xatu quiet greeting %u attempt %u points=%u\n",g,attempt,mtPoints());
            earned=mtPoints()==g;
        }
        if(!earned){fprintf(stderr,"Natural Xatu greeting %u unobserved\n",g);return 3;}
        if(g==1){
            mtWaitCooldown();slot=skApproach(240,false);
            if(slot<0){fprintf(stderr,"Natural untrusted Xatu adjacent approach unobserved\n");return 3;}
            native=actors();mountTestWorld(&px,&py);
            assert(mountTestDistance(px,py,huntX(native.x[slot]),huntY(native.y[slot]))==1);
            frames(257,2);frames(0,15);
            assert(mtPoints()==1&&!spMenuActive()&&!core->busRead8(core,skMount+17));
            puts("PASS adjacent one-point Xatu refuses spatial selector and does not earn consent");
        }
    }
    assert(spOpenMenu());
    unsigned n=spCheckMenu(),cursor=core->busRead8(core,spMenu+113);
    struct LayerView live=observeLayers();
    unsigned resident=layerFind(&live,spBirth);
    assert(resident&&mountTestTarget(&live)>=0&&mtPoints()==3);
    unsigned other=layerFind(&live,spPeer);
    if(other){
        assert(other!=resident);
        struct SpPlace peerMem[4];unsigned peerCount=spReadMemory(spPeer,peerMem);
        for(unsigned i=0;i<n;i++)assert(!spContains(peerMem,peerCount,spChoice(i).companion));
        sMountTestKey=spPeer;assert(!mtPoints());sMountTestKey=spBirth;
        printf("PASS independent same-species tracks %u/%u: other memory records=%u, no menu destination or consent leakage\n",resident,other,peerCount);
    }
    mountTestWorld(&px,&py);
    shot("build/atlas-emulator/transport-spatial-menu.ppm");
    // B is a genuine cancel; UI never mutates source position or trust.
    frames(2,2);frames(0,15);assert(!spMenuActive());
    settle();int bx,by;mountTestWorld(&bx,&by);
    assert(px==bx&&py==by&&mtPoints()==3&&!core->busRead8(core,skMount+17));
    live=observeLayers();assert(layerFind(&live,spBirth)==resident);
    spWaitVisual(resident,bx,by);shot("build/atlas-emulator/transport-spatial-cancel.ppm");
    puts("PASS B cancels individual transport selector without moving player or consuming trust");

    assert(spOpenMenu());n=spCheckMenu();cursor=core->busRead8(core,spMenu+113);
    int selected=-1;
    for(unsigned i=0;i<n;i++){
        struct SpChoice c=spChoice(i);
        if(!spContains(spVisited,spVisitedCount,c.companion))continue;
        if(selected<0||spContains(spNew,spNewCount,c.companion))selected=i;
    }
    assert(selected>=0);
    // Explicit D-pad selection only; menu records may not be mutated by test.
    for(unsigned i=0;i<n&&cursor!=(unsigned)selected;i++){
        frames(128,2);frames(0,5);cursor=core->busRead8(core,spMenu+113);
    }
    assert(cursor==(unsigned)selected&&spMenuActive());
    struct SpChoice chosen=spChoice(cursor);
    assert(spContains(spVisited,spVisitedCount,chosen.companion));
    bool wasNew=spContains(spNew,spNewCount,chosen.companion);
    bool decayed=false;
    for(unsigned i=0;i<spNewCount;i++)if(spSame(spNew[i],chosen.companion)&&spNew[i].visits==chosen.companion.visits){
        decayed=chosen.companion.strength<spNew[i].strength;
        if(decayed)printf("PASS actual memory strength decayed %u to %u over ordinary active field ticks without extra visits\n",
            spNew[i].strength,chosen.companion.strength);
    }
    assert(decayed);
    mountTestWorld(&px,&py);
    assert(px!=chosen.playerX||py!=chosen.playerY);
    unsigned oldResid=0,oldGeneration=0;int ax,ay;
    assert(spNativeKey(spBirth,&oldResid,&oldGeneration,&ax,&ay,true)>=0&&oldResid==resident);
    assert(mountTestDistance(ax,ay,chosen.companion.x,chosen.companion.y)>2);
    assert(spDeparted(spBirth,chosen.companion.index));
    shot("build/atlas-emulator/transport-spatial-destination.ppm");

    // Capture exact same-key admission at the remembered companion tile.
    // The player's adjacent pad comes directly from the published UI row.
    spArrivalTarget=chosen.companion;spObserveArrival=true;
    frames(1,2);frames(0,2);
    settle();
    for(unsigned w=0;w<160&&!spArrived;w++)frames(0,1);
    assert(!spMenuActive()&&spArrived&&spArrivalResident==resident&&spArrivalGeneration!=oldGeneration);
    mountTestWorld(&bx,&by);
    assert(bx==chosen.playerX&&by==chosen.playerY&&mountTestDistance(bx,by,chosen.companion.x,chosen.companion.y)==1);
    assert(skDry(bx,by,NULL)&&skDry(chosen.companion.x,chosen.companion.y,NULL));
    assert(!core->busRead8(core,skMount+17)&&!core->busRead8(core,skPin)&&!core->busRead16(core,layerBreath));
    live=observeLayers();assert(layerFind(&live,spBirth)==resident&&mountTestTarget(&live)>=0);
    spWaitVisual(resident,bx,by);
    bool reinforced=false;
    for(unsigned f=0;f<16&&!reinforced;f++){
        struct SpPlace returned[4];unsigned returnedCount=spReadMemory(spBirth,returned);
        for(unsigned i=0;i<returnedCount;i++)if(spSame(returned[i],chosen.companion)&&returned[i].visits!=chosen.companion.visits){
            unsigned strength=chosen.companion.strength+4;
            if(strength>15)strength=15;
            assert(returned[i].visits==chosen.companion.visits+1&&returned[i].strength==strength);
            assert(!spDeparted(spBirth,returned[i].index));
            printf("PASS native return reinforces genuinely departed place strength %u→%u visits %u→%u after %u neutral frames\n",
                chosen.companion.strength,returned[i].strength,chosen.companion.visits,returned[i].visits,f);
            reinforced=true;
        }
        if(!reinforced){frames(0,1);int x,y;mountTestWorld(&x,&y);assert(x==bx&&y==by);}
    }
    assert(reinforced);
    shot("build/atlas-emulator/transport-spatial-arrival.ppm");
    printf("PASS native spatial transport landed at shown player pad %d,%d; exact Xatu resident %u on observed remembered tile %d,%d, new witness=%u, generations %u→%u\n",
        bx,by,resident,chosen.companion.x,chosen.companion.y,wasNew,oldGeneration,spArrivalGeneration);
    // Ordinary D-pad is restored, not trapped in menu or a mount state.
    bool walked=false;
    for(int d=1;d<=4&&!walked;d++){
        int nx=bx+mtDx[d],ny=by+mtDy[d];
        if(skDry(nx,ny,NULL)&&!skOccupied(nx,ny))walked=mountTestRideStep(d,bx,by);
    }
    assert(walked);mountTestWorld(&bx,&by);
    assert(!spMenuActive()&&!core->busRead8(core,skMount+17));
    spResetPhase=true;
    featureColdContinue(0);
    spatialObserveFrames=false;
    mountTestWorld(&px,&py);
    assert(px==bx&&py==by&&spResetSeen&&!spMenuActive()&&!core->busRead8(core,skMount+17)&&!mtPoints());
    puts("PASS normal walking, native save/cold Continue, transient Xatu memory and consent reset");
    return 0;
}
