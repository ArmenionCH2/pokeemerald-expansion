/* First aid on the documented naturally injured Psyduck (GEO habitat
 * entry, ordinary inputs thereafter) or a separately staged combat whose
 * actual native actions generate the wound. Never writes an HP result. */
struct FirstAidLife {
    uint32_t key[4],generation,obj;
    unsigned slot,hp,progress,aided,points,retreat,moving;
    int x,y;
};
static bool firstAidRead(const uint32_t key[4],struct FirstAidLife *out)
{
    struct ActorView v=actors();uint32_t wounds=symbol("sWounds");
    for(unsigned i=0;i<3;i++)if(v.mask&(1u<<i)) {
        uint32_t k[4];studyReadBirth(i,k);if(memcmp(k,key,sizeof k))continue;
        memset(out,0,sizeof(*out));memcpy(out->key,key,sizeof k);out->slot=i;out->generation=v.generation[i];
        out->obj=fixtureObject(i);out->hp=ATLAS_FIELD_MAX_HP;
        for(unsigned n=0;n<6;n++){
            uint32_t w=wounds+24*n,k2[4];bytes(w,k2,sizeof k2);if(memcmp(k2,key,sizeof k2))continue;
            out->hp=core->busRead8(core,w+16);out->progress=core->busRead8(core,w+17);out->aided=core->busRead8(core,w+18);break;
        }
        out->points=studyTrust(k).points;out->retreat=core->busRead8(core,symbol("sRetreat")+4*i);
        out->moving=!!(core->busRead8(core,out->obj)&2);
        int px,py,lx,ly;trPosition(&px,&py,&lx,&ly);out->x=px+(int)v.x[i]-lx;out->y=py+(int)v.y[i]-ly;
        return true;
    }return false;
}
static bool firstAidFacing(const struct FirstAidLife *v)
{
    int px,py,lx,ly;trPosition(&px,&py,&lx,&ly);unsigned face=core->busRead8(core,trPlayer()+0x18)&15;
    static const int dx[]={0,0,0,-1,1},dy[]={0,1,-1,0,0};
    return face>=1&&face<=4&&v->x==px+dx[face]&&v->y==py+dy[face];
}
static void firstAidLesson(const char *expected,const char *shotPath)
{
    struct StudyDex old,current;studyReadDex(&old);studyOpen();
    char cue[96];studyDecode(symbol("gStringVar3"),cue,sizeof cue);assert(!strcmp(cue,expected));
    studyReadDex(&current);assert(!memcmp(old.caught,current.caught,sizeof old.caught));
    printf("PASS actual injury Study cue: %s\n",cue);shot(shotPath);studyClose(2);
}
static bool firstAidNaturalRoute(uint32_t key[4],struct FirstAidLife *victim)
{
    assert(core->busRead32(core,symbol("gAtlasWorldSeed"))==1704718496u);foodGeo(15);trInit();
    for(unsigned f=0;f<=9510;f++){
        static const unsigned dirs[]={16,64,16,128,32,64,32,128};unsigned cycle=f/480,key=cycle&&f%480<160?dirs[(cycle-1)%8]:0;frames(key,1);
    }
    if(core->busRead8(core,symbol("sDanger")+53)!=150){
        puts("INCONCLUSIVE natural prior wetland route: no matching new native severe injury on this runtime");return false;
    }
    unsigned slot=core->busRead8(core,symbol("sDanger")+52);assert(slot<3);
    studyReadBirth(slot,key);
    const uint32_t expected[]={0x659bf0a0,0x02637ece,0x0016ba54,0x00360036};
    if(memcmp(key,expected,sizeof expected)||!firstAidRead(key,victim)||victim->hp!=6||victim->retreat<118){
        puts("INCONCLUSIVE natural prior route: different incident or exact native birth");return false;
    }
    printf("NATURAL injury exact Psyduck life=%u generation=%u HP=%u retreat=%u runtime frame=%u\n",victim->slot,victim->generation,victim->hp,victim->retreat,elapsedFrames);
    shot("build/atlas-emulator/first-aid-natural-injury.ppm");return true;
}
static void firstAidWaitReady(const uint32_t key[4],unsigned generation)
{
    struct FirstAidLife target;
    frames(0,168);assert(firstAidRead(key,&target)&&target.generation==generation&&!target.retreat&&!target.moving&&target.hp<12&&!target.aided);
    // The unprompted victim has walked to the tile southwest of the
    // player's original position. One ordinary step west, face south,
    // wait for the player's footstep to subside. No chasing during retreat.
    frames(32,16);frames(0,16);frames(128,1);frames(0,40);
    assert(firstAidRead(key,&target)&&target.generation==generation&&!target.retreat&&!target.moving&&firstAidFacing(&target)&&target.hp<12&&!target.aided);
}
static void firstAidCommit(const uint32_t key[4],unsigned generation,bool guide,bool lesson,bool save)
{
    struct FirstAidLife before,after;assert(firstAidRead(key,&before)&&before.generation==generation&&!before.retreat&&!before.moving&&!before.aided&&before.hp>0&&before.hp<12&&firstAidFacing(&before));
    uint32_t oldPopup=0;struct MapGuideReceipt tracker;
    if(lesson)firstAidLesson("If it stays, try A up close.","build/atlas-emulator/first-aid-safe-study.ppm");
    if(guide){
        mapOpen(ATLAS_DISCOVERY_SURFACE);mapRecenter();press(16);mapWait();press(16);mapWait();mapPinMenu(ATLAS_MAP_PIN_GUIDE);mapClose();cueWait(3);
        pinCueText("Pin E 2 tiles","build/atlas-emulator/first-aid-guide-before.ppm");oldPopup=studyPopupTask();assert(oldPopup);
    }
    assert(firstAidRead(key,&before)&&before.generation==generation&&!before.retreat&&!before.moving&&!before.aided&&before.hp>0&&before.hp<=9&&firstAidFacing(&before));
    struct AtlasSaveState pins,current;mapSnapshot(&pins);mapReadGuide(&tracker);struct StudyDex dex,dexAfter;studyReadDex(&dex);
    frames(1,2);assert(firstAidRead(key,&after)&&after.generation==generation&&after.hp==before.hp+3&&after.points==2);
    printf("PASS actual ordinary first aid HP%u->%u aided=%u points=%u->%u\n",before.hp,after.hp,after.aided,before.points,after.points);
    assert(after.aided==(after.hp<12));
    uint32_t popup=studyPopupTask();unsigned timer=popup?core->busRead16(core,popup+10):0;
    if(guide)assert(popup==oldPopup&&!studyFieldCaptionShown("Gave first aid!"));
    else assert(studyFieldCaptionShown("Gave first aid!"));
    // Immediate repeat while still in contact, not enough elapsed field
    // time to recover naturally or earn a separate greeting visit.
    frames(0,1);frames(1,2);frames(0,1);
    struct FirstAidLife repeat;assert(firstAidRead(key,&repeat)&&repeat.generation==generation&&repeat.hp==after.hp&&repeat.points==after.points&&repeat.aided==after.aided);
    assert(studyPopupTask()==popup&&core->busRead16(core,popup+10)>=timer&&!core->busRead16(core,popup+14));
    mapSnapshot(&current);assert(!memcmp(pins.journal+ATLAS_PIN_OFFSET,current.journal+ATLAS_PIN_OFFSET,41));mapGuideUnchanged(&tracker);
    studyReadDex(&dexAfter);assert(!memcmp(&dex,&dexAfter,sizeof dex));
    if(guide)pinCueText("Pin E 2 tiles","build/atlas-emulator/first-aid-guide-after.ppm");
    else studyCheckResponseBanner("Gave first aid!","build/atlas-emulator/first-aid-success.ppm");
    // Prove independent resumed movement on the same life, while the
    // trainer is still, instead of a forced follow/ride command.
    bool moved=repeat.x!=before.x||repeat.y!=before.y;
    for(unsigned f=0;f<160&&!moved;f++){
        frames(0,1);if(!firstAidRead(key,&after)||after.generation!=generation)break;
        moved=after.x!=before.x||after.y!=before.y;
    }
    assert(moved);puts("PASS same wounded resident independently resumed native movement; no duplicate care or trust reward");
    if(!guide)studyFollowResponse();
    if(save){
        featureColdContinue(0);studyReadDex(&dexAfter);assert(!memcmp(&dex,&dexAfter,sizeof dex));
        assert(!studyTrust(key).points);
        uint32_t w=symbol("sWounds");for(unsigned i=0;i<6;i++){uint32_t k[4];bytes(w+24*i,k,sizeof k);assert(memcmp(key,k,sizeof k));}
        puts("PASS normal Save/cold Continue retains Study flags and world journal, session-only wound and trust do not persist or transfer");
    }
}
static int firstAidNaturalTour(void)
{
    const char *mode=getenv("ATLAS_FIRST_AID");assert(mode);
    bool old=!strcmp(mode,"withdrawal-parent")||!strcmp(mode,"study-parent");
    bool withdraw=!strcmp(mode,"withdrawal-parent")||!strcmp(mode,"withdrawal");
    bool study=!strcmp(mode,"study-parent")||!strcmp(mode,"study-withdrawal");
    bool guide=!strcmp(mode,"guide"),ready=!strcmp(mode,"ready");assert(withdraw||study||guide||ready);
    struct FirstAidLife v;uint32_t key[4];if(!firstAidNaturalRoute(key,&v))return 3;unsigned generation=v.generation;
    if(withdraw||study){
        // The actor passes naturally one tile south; the trainer turns in
        // place without pursuing, then the actor pauses between retreats.
        frames(0,72);frames(128,1);frames(0,18);
        assert(firstAidRead(key,&v)&&v.generation==generation&&v.hp==6&&!v.aided&&!v.points&&v.retreat&&!v.moving&&firstAidFacing(&v));
        printf("NATURAL between-stride pause HP=%u retreat=%u frame=%u\n",v.hp,v.retreat,elapsedFrames);
        if(study){
            firstAidLesson(old?"Get close. Press A to offer care.":"It looks hurt. Give it room.","build/atlas-emulator/first-aid-withdrawal-study.ppm");
            return 0;
        }
        frames(1,2);struct FirstAidLife result;assert(firstAidRead(key,&result)&&result.generation==generation);
        if(old){assert(result.hp==9&&result.aided&&result.points==2&&result.retreat);puts("PASS parent counterexample: ordinary A heals and rewards trust while the same actor is still withdrawing");return 0;}
        assert(result.hp==6&&!result.aided&&!result.points&&result.retreat&&!studyFieldCaptionShown("Gave first aid!"));
        puts("PASS actual ordinary A during between-stride retreat grants neither care nor trust");shot("build/atlas-emulator/first-aid-withdrawal-refusal.ppm");
        // Wait beyond the remaining withdrawal without a chase. Existing
        // greeting refusal may have delayed the ordinary field clock.
        frames(0,120);assert(firstAidRead(key,&v)&&!v.retreat&&!v.moving&&v.x==40074949&&v.y==1489495);
        frames(32,16);frames(0,16);frames(128,1);frames(0,40);
        firstAidCommit(key,generation,false,true,true);return 0;
    }
    firstAidWaitReady(key,generation);firstAidCommit(key,generation,guide,!guide,true);return 0;
}


// Separate native controlled combat fixture. The initial existing duel
// harness arranges real admitted actors and invokes native combat begin;
// this branch only runs AFTER a real conscious wound and retreat from its
// completed native attacks. Direct adapter calls are explicitly not claims
// of ordinary player A; the subsequent optional approach uses real keys.
static int firstAidControlledAfterInjury(const uint8_t sourceKey[16],unsigned generation)
{
    const char *mode=getenv("ATLAS_FIRST_AID_CONTROLLED");assert(mode);
    bool parent=!strcmp(mode,"parent"),ordinary=!strcmp(mode,"ordinary");assert(parent||ordinary||!strcmp(mode,"candidate"));
    uint32_t key[4];memcpy(key,sourceKey,sizeof key);trInit();
    struct FirstAidLife v;
    for(unsigned f=0;f<40;f++){
        assert(firstAidRead(key,&v)&&v.generation==generation&&v.hp>0&&v.hp<=ATLAS_FIELD_INJURY&&v.retreat&&!v.aided&&!v.points);
        if(!v.moving)break;frames(0,1);
    }
    assert(!v.moving&&v.retreat&&v.hp>0&&v.hp<=ATLAS_FIELD_INJURY);
    unsigned old=v.hp,retreat=v.retreat;
    int x=core->busRead16(core,v.obj+0x10),y=core->busRead16(core,v.obj+0x12);
    bool offered=fixtureCall("AtlasDuel_Intervene",(const uint32_t[]){x,y},2);
    assert(firstAidRead(key,&v)&&v.generation==generation&&v.retreat==retreat);
    printf("CONTROLLED real native wound adapter during retreat: parent=%u HP=%u->%u retreat=%u result=%u aided=%u trust=%u\n",
        parent,old,v.hp,v.retreat,offered,v.aided,v.points);
    if(parent){assert(offered&&v.hp==old+3&&v.aided&&v.points==2);return 0;}
    assert(!offered&&v.hp==old&&!v.aided&&!v.points&&!studyFieldCaptionShown("Gave first aid!"));
    for(unsigned f=0;f<180;f++){
        assert(firstAidRead(key,&v)&&v.generation==generation&&v.hp<ATLAS_FIELD_MAX_HP&&!v.aided&&!v.points);
        unsigned intent=core->busRead8(core,symbol("sWild")+28*v.slot+26),priority=(core->busRead8(core,symbol("sWild")+28*v.slot+27)>>1)&15;
        if(!v.retreat&&!v.moving&&!(intent&&priority==9))break;frames(0,1);
    }
    if(v.retreat||v.moving){puts("INCONCLUSIVE controlled resident did not finish withdrawal in bound");return 3;}
    assert(fixtureCall("AtlasBehavior_CareReady",(const uint32_t[]){v.slot,generation},2));
    printf("CONTROLLED native same life naturally stopped withdrawal, HP=%u, eligible after wait\n",v.hp);
    // The mandatory matched adapter condition uses the same actual live
    // target immediately after retreat expiry. A separate optional ordinary
    // route tries to walk to the resident; failure to find a contact is an
    // inconclusive opportunity, not an injected player position.
    if(!ordinary)goto adapterControl;
    int px,py,lx,ly;trPosition(&px,&py,&lx,&ly);int best=-1,dist=999;
    for(unsigned d=0;d<4;d++){
        int gx=v.x-ttDx[d],gy=v.y-ttDy[d];unsigned e,s;
        if(!wfRead(gx,gy,&e,&s)||(e&0xc00)||(s&3))continue;
        int n=abs(huntDelta(gx,px))+abs(gy-py);if(n>=dist)continue;
        bool occupied=false;struct ActorView av=actors();for(unsigned i=0;i<3;i++)if(av.mask&(1u<<i))
            occupied|=px+(int)av.x[i]-lx==gx&&py+(int)av.y[i]-ly==gy;
        if(!occupied){best=d;dist=n;}
    }
    int beforeX=v.x,beforeY=v.y;
    if(best>=0&&dist<=8&&trWalkTo(v.x-ttDx[best],v.y-ttDy[best],10)){
        trWait();if(firstAidRead(key,&v)&&v.generation==generation&&v.x==beforeX&&v.y==beforeY&&!v.retreat&&!v.moving&&v.hp>=3&&v.hp<=9&&!v.aided){
            const unsigned facing[]={4,3,1,2};if((core->busRead8(core,trPlayer()+0x18)&15)!=facing[best]){frames(ttKeys[best],1);frames(0,12);trWait();}
            if(firstAidRead(key,&v)&&v.generation==generation&&!v.retreat&&!v.moving&&v.hp>=4&&v.hp<=9&&!v.aided&&firstAidFacing(&v)){
                puts("CONTROLLED combat setup, ordinary player approach and actual care from here");firstAidCommit(key,generation,false,false,false);return 0;
            }
        }
    }
    if(ordinary){puts("INCONCLUSIVE controlled ordinary approach: no safe settled facing contact");return 3;}
adapterControl:
    // Explicit adapter control against the same actual ARM wound, never
    // an ordinary-input claim or an assumption about player proximity.
    if(!firstAidRead(key,&v)||v.generation!=generation||v.retreat||v.moving||v.hp>=12||v.aided){
        puts("INCONCLUSIVE controlled native target moved or healed before safe contact");return 3;
    }
    old=v.hp;x=core->busRead16(core,v.obj+0x10);y=core->busRead16(core,v.obj+0x12);
    int playerX,playerY,localX,localY;trPosition(&playerX,&playerY,&localX,&localY);
    bool far=abs(huntDelta(v.x,playerX))+abs(v.y-playerY)>1;
    assert(fixtureCall("AtlasDuel_Intervene",(const uint32_t[]){x,y},2));
    if(far)assert(!studyFieldCaptionShown("Gave first aid!"));
    assert(firstAidRead(key,&v)&&v.generation==generation&&v.hp==(old+3>12?12:old+3)&&v.points==2);
    assert(!fixtureCall("AtlasDuel_Intervene",(const uint32_t[]){x,y},2));
    printf("PASS CONTROLLED adapter-only same wounded life care after natural retreat expiry: HP%u->%u, no second care\n",old,v.hp);return 0;
}
