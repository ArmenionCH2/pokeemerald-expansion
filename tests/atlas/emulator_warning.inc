/* Explicit post-emission controlled response fixture for the production ROM.
 * The ordinary route must first earn both relationships and emit its own
 * exact-life RIVAL call. Branching from that live emulator state, the only
 * fixture write is an idle listener's facing nibble, once per branch. No
 * relationship, intent, actor position, generation, health or call is written.
 * Failed branches are rewound to the original state and the route continues.
 * Native ARM instructions and the native object event callback must consume
 * the message, issue its own alert, and actually turn the stationary listener.
 */
#include "../../include/constants/event_object_movement.h"
static unsigned warningControlAttempts;
static bool warningControlAccepted;
static uint32_t warningControlTriedGeneration[3];
static uint32_t warningControlHearStart,warningControlHearEnd;
static unsigned warningControlTriedLifetime[3];
static uint32_t warningControlObject(unsigned slot)
{
    return objectsAddr+36*core->busRead8(core,rosterAddr+28*slot+20);
}
static bool warningControlPending(unsigned speaker,unsigned listener,
                                  uint32_t speakerGen,uint32_t listenerGen)
{
    uint32_t p=warningCalls+8*speaker;
    return core->busRead32(core,p)==speakerGen
        && core->busRead8(core,p+6)==ATLAS_CALL_RIVAL && core->busRead8(core,p+7)
        && (core->busRead8(core,p+4)&(1u<<listener))
        && core->busRead32(core,warningCalls+8*listener)==listenerGen;
}
static bool warningControlOwner(unsigned i,uint32_t generation)
{
    uint32_t slot=rosterAddr+28*i;
    unsigned objectId=core->busRead8(core,slot+20),spriteId=core->busRead8(core,slot+21);
    if(objectId>=16||spriteId>=64||core->busRead8(core,slot+25)!=2||!core->busRead8(core,slot+26)
       || core->busRead32(core,slot+16)!=generation)return false;
    uint32_t object=objectsAddr+36*objectId,sprite=spritesAddr+0x44*spriteId;
    return (core->busRead8(core,object)&1) && !(core->busRead8(core,object+2)&1)
        && core->busRead8(core,object+8)==core->busRead8(core,slot+24)
        && core->busRead8(core,object+9)==core->busRead8(core,slot+22)
        && core->busRead8(core,object+10)==core->busRead8(core,slot+23)
        && core->busRead8(core,object+0x23)==spriteId
        && core->busRead16(core,object+4)==(0x4000|core->busRead16(core,slot+12))
        && ((core->busRead32(core,slot+4)>>27)&3)==!!core->busRead16(core,layerBreath)
        && (core->busRead8(core,sprite+0x3e)&1)
        && core->busRead16(core,sprite+0x2e)==objectId;
}
static bool warningControlUpdating(void)
{
    return core->busRead8(core,layerUpdating)||core->busRead8(core,layerCamera);
}
static bool warningControlLive(unsigned speaker,unsigned listener,
                               uint32_t speakerGen,uint32_t listenerGen)
{
    return warningControlOwner(speaker,speakerGen) && warningControlOwner(listener,listenerGen)
        && ((core->busRead32(core,rosterAddr+28*speaker+4)>>27)&3)
            ==((core->busRead32(core,rosterAddr+28*listener+4)>>27)&3)
        && layerFish(core->busRead16(core,rosterAddr+28*speaker+12))
            ==layerFish(core->busRead16(core,rosterAddr+28*listener+12))
        && core->busRead8(core,warningRelations+4*(3*speaker+listener))==10
        && core->busRead8(core,warningRelations+4*(3*listener+speaker))==10
        && !core->busRead8(core,warningRelations+4*(3*speaker+listener)+2)
        && !core->busRead8(core,warningRelations+4*(3*listener+speaker)+2);
}

// Corroborate the alert store inside the actual HearSignal routine (or its
// out-of-line helper), when the compiled symbol survived optimization.
static void warningControlLocateHear(void)
{
    if(warningControlHearEnd)return;
    FILE *f=fopen(symbolFile,"r");assert(f);
    unsigned addr;char type,name[200];
    while(fscanf(f,"%x %c %199s",&addr,&type,name)==3)
        if((type=='t'||type=='T')&&!strncmp(name,"HearSignal",10))
        {warningControlHearStart=addr&~1u;break;}
    warningControlHearEnd=0xffffffffu;
    if(warningControlHearStart)
    {
        rewind(f);
        while(fscanf(f,"%x %c %199s",&addr,&type,name)==3)
            if((type=='t'||type=='T')&&(addr&~1u)>warningControlHearStart
               && (addr&~1u)<warningControlHearEnd)warningControlHearEnd=addr&~1u;
    }
    fclose(f);
}
static bool warningControlHearPc(void)
{
    warningControlLocateHear();
    if(!warningControlHearStart)return true; // source function fully inlined
    uint32_t pc=0,lr=0;
    if(!core->readRegister(core,"pc",&pc)||!core->readRegister(core,"lr",&lr))return false;
    pc&=~1u;lr&=~1u;
    return (pc>=warningControlHearStart && pc<=warningControlHearEnd+2)
        || (lr>=warningControlHearStart && lr<warningControlHearEnd);
}
static bool warningControlRenderedTurn(unsigned slot,unsigned direction)
{
    uint32_t sprite=spritesAddr+0x44u*core->busRead8(core,rosterAddr+28*slot+21);
    static const unsigned animations[]={0,ANIM_STD_GO_SOUTH,ANIM_STD_GO_NORTH,ANIM_STD_GO_WEST,ANIM_STD_GO_EAST};
    // FaceDirection's original native callback sets the corresponding move
    // animation and pauses it on the standing frame (no tile displacement).
    return direction>=1 && direction<=4 && core->busRead8(core,sprite+0x2a)==animations[direction]
        && (core->busRead8(core,sprite+0x2c)&0x40);
}
static bool warningControlTrace(unsigned speaker,unsigned listener,
                                uint32_t speakerGen,uint32_t listenerGen,
                                unsigned face)
{
    const uint32_t call=warningCalls+8*speaker,brain=warningBrains+28*listener;
    const uint32_t object=warningControlObject(listener);
    const unsigned lifetime=core->busRead8(core,call+7);
    const unsigned beforeX=core->busRead16(core,object+0x10),
                   beforeY=core->busRead16(core,object+0x12);
    const uint32_t oldHeardX=core->busRead32(core,brain+4),oldHeardY=core->busRead32(core,brain+8),
                   oldSeenX=core->busRead32(core,brain+12),oldSeenY=core->busRead32(core,brain+16);
    const unsigned oldIntent=core->busRead16(core,brain+26);
    uint32_t fc=core->frameCounter(core);
    if((oldIntent&255) || warningControlUpdating() || !warningControlLive(speaker,listener,speakerGen,listenerGen))
        return false;
    // The low nibble is ObjectEvent.facingDirection; movement direction,
    // animation state, and every other byte are kept exactly as they were.
    unsigned prior=core->busRead8(core,object+0x18);
    if((prior&15)!=face)core->busWrite8(core,object+0x18,(prior&0xf0)|face);
    printf("CONTROLLED warning branch: listener slot=%u gen=%u idle face=%u->%u remaining=%u phase=%u all actor positions untouched\n",
           listener,listenerGen,prior&15,face,lifetime,core->busRead8(core,warningBrains+84));

    // Inspect up to three real display frames instruction by instruction. A
    // same-generation audience bit can clear only when AtlasCalls_Receive
    // acknowledges it (slot turnover would violate our live identity check).
    // Catch INTENT_ALERT before the native callback consumes these two bytes.
    unsigned consumed=0,alert=0,alertDirection=0,steps=0;
    uint32_t observedFrame=fc;
    while(core->frameCounter(core)-fc<3 && steps++<1000000)
    {
        core->step(core);
        if(core->frameCounter(core)!=observedFrame)
        {
            observedFrame=core->frameCounter(core);
            if(alert)break; // the native frame containing the alert finished
        }
        if(core->busRead32(core,call)!=speakerGen || core->busRead8(core,call+6)!=ATLAS_CALL_RIVAL
           || !core->busRead8(core,call+7) || core->busRead8(core,call+7)>lifetime
           || core->busRead32(core,warningCalls+8*listener)!=listenerGen
           || core->busRead32(core,rosterAddr+28*speaker+16)!=speakerGen
           || core->busRead32(core,rosterAddr+28*listener+16)!=listenerGen
           || core->busRead8(core,rosterAddr+28*speaker+25)!=2
           || core->busRead8(core,rosterAddr+28*listener+25)!=2)
            break;
        if(!(core->busRead8(core,call+4)&(1u<<listener)))
        {
            if(!consumed)
            {
                consumed=steps;
                printf("NATIVE controlled listener acknowledged caller=%u listener=%u remaining=%u step=%u\n",
                       speakerGen,listenerGen,core->busRead8(core,call+7),steps);
            }
            uint32_t a=warningControlObject(speaker);
            int dx=(int16_t)core->busRead16(core,a+0x10)-(int16_t)core->busRead16(core,object+0x10);
            int dy=(int16_t)core->busRead16(core,a+0x12)-(int16_t)core->busRead16(core,object+0x12);
            unsigned want=towards(dx,dy);
            unsigned intentDir=core->busRead8(core,brain+26),intentBits=core->busRead8(core,brain+27);
            if(want && want!=face && intentDir==want && intentBits==(INTENT_ALERT<<1)
               && abs(dx)+abs(dy)<=5 && core->busRead32(core,brain+4)==oldHeardX
               && core->busRead32(core,brain+8)==oldHeardY && core->busRead32(core,brain+12)==oldSeenX
               && core->busRead32(core,brain+16)==oldSeenY && !core->busRead8(core,brain+20)
               && !core->busRead8(core,brain+22) && warningControlHearPc())
            {
                if(!alert)
                {
                    uint32_t pc=0,lr=0;
                    core->readRegister(core,"pc",&pc);core->readRegister(core,"lr",&lr);
                    printf("NATIVE controlled INTENT_ALERT listener=%u direction=%u nonwalk=%u no shared threat coordinates PC=%08x LR=%08x HearSignal=%08x..%08x\n",
                           listenerGen,want,!(intentBits&1),pc,lr,warningControlHearStart,warningControlHearEnd);
                }
                alert=steps;alertDirection=want;
            }
        }
    }
    unsigned advanced=core->frameCounter(core)-fc;
    if(!advanced)return false;
    elapsedFrames+=advanced;
    if(!consumed || !alert || steps>=1000000)return false;
    for(unsigned t=0;t<12;t++)
    {
        if(!warningControlLive(speaker,listener,speakerGen,listenerGen)
           || core->busRead16(core,object+0x10)!=beforeX || core->busRead16(core,object+0x12)!=beforeY)
             return false;
        if(!warningControlUpdating() && actorDirection(listener)==alertDirection && !core->busRead8(core,brain+26)
           && !(core->busRead8(core,brain+27)&1) && warningControlRenderedTurn(listener,alertDirection))
        {
            // Allow the display to catch up, rather than grabbing a midframe
            // sprite. The stationary actual facing remains the authority.
            frames(0,1);
            if(!warningControlLive(speaker,listener,speakerGen,listenerGen)
               || core->busRead16(core,object+0x10)!=beforeX || core->busRead16(core,object+0x12)!=beforeY
               || actorDirection(listener)!=alertDirection || !warningControlRenderedTurn(listener,alertDirection))return false;
            printf("PASS controlled native warning response: real acknowledged audience, INTENT_ALERT, stationary direction=%u -> %u and matching paused native sprite animation, mutual calm=10/10; only idle facing prepared\n",
                   face,alertDirection);
            shot("build/atlas-emulator/rival-warning-response.ppm");
            return true;
        }
        frames(0,1);
    }
    return false;
}

static void warningControlledAttempt(void)
{
    if(!warningResponseFixture || warningHeard || warningControlAttempts>=8)return;
    for(unsigned i=0;i<3;i++)for(unsigned j=0;j<3;j++)
    {
        struct WarningSeen h=warningPrev[i][j];
        if(warningControlAttempts>=8 || !warningValidated[i] || !h.caller || !h.listener
           || !warningControlPending(i,j,h.caller,h.listener)
           || !warningControlLive(i,j,h.caller,h.listener))continue;
        unsigned life=core->busRead8(core,warningCalls+8*i+7);
        if(warningControlTriedGeneration[i]==h.caller && life<=warningControlTriedLifetime[i])continue;
        warningControlTriedGeneration[i]=h.caller;
        warningControlTriedLifetime[i]=life;
        warningControlAttempts++;
        size_t bytes=core->stateSize(core);
        void *snapshot=malloc(bytes);
        assert(snapshot && core->saveState(core,snapshot));
        unsigned originalFrames=elapsedFrames,originalKeys=core->getKeys(core);

        for(unsigned face=1;face<=4;face++)
        {
            assert(core->loadState(core,snapshot));
            elapsedFrames=originalFrames;
            core->setKeys(core,0);
            // Wait for the listener's genuine staggered decision turn and
            // stationary idle state. No timer, movement, or AI reset.
            unsigned pendingTicks=0,decisionTicks=0;
            for(unsigned n=0;n<72;n++)
            {
                if(!warningControlPending(i,j,h.caller,h.listener)
                   || !warningControlLive(i,j,h.caller,h.listener))break;
                pendingTicks++;
                uint32_t a=warningControlObject(j),b=warningControlObject(i);
                unsigned phase=core->busRead8(core,warningBrains+84);
                uint32_t brain=warningBrains+28*j;
                int dx=(int16_t)core->busRead16(core,b+0x10)-(int16_t)core->busRead16(core,a+0x10);
                int dy=(int16_t)core->busRead16(core,b+0x12)-(int16_t)core->busRead16(core,a+0x12);
                if(phase==4*j)decisionTicks++;
                if(!warningControlUpdating() && phase==4*j && !(core->busRead8(core,a)&0x42)
                   && !(core->busRead8(core,a+1)&1) && !core->busRead8(core,brain+20)
                   && !core->busRead8(core,brain+22) && !core->busRead8(core,brain+26)
                   && towards(dx,dy)!=face && abs(dx)+abs(dy)<=5)
                {
                    if(warningControlTrace(i,j,h.caller,h.listener,face))
                    {
                        warningControlAccepted=true;
                        warningHeard++;
                        free(snapshot);
                        return;
                    }
                    break;
                }
                frames(0,1);
            }
            printf("CONTROLLED branch face=%u pending frames=%u scheduled frames=%u (no successful qualified turn)\n",face,pendingTicks,decisionTicks);
        }
        assert(core->loadState(core,snapshot));
        elapsedFrames=originalFrames;core->setKeys(core,originalKeys);
        free(snapshot);
        printf("CONTROLLED warning response not observed after four facing branches; restored unmodified route state\n");
    }
}
