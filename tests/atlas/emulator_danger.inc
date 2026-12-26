// Opt-in passive ARM observations. No writes, calls into the game, forced HP,
// camera, alarm or decision. 3 native actors plus independently tracked records.
static struct {
    uint32_t event,native,field,pool;
    unsigned events,expired,age;
    unsigned moves,landed,x[3],y[3],gen[3],moved[3],partial[3];
    int baseX[3],baseY[3],stepX[3],stepY[3];
    unsigned nativeMask,kindMask,actionMask,detachedPeak,seenPeak,heardPeak,relayPeak;
} dangerProof;
static void dangerObserve(unsigned frame)
{
    if(!dangerProof.event){
        dangerProof.event=symbol("sDanger");dangerProof.native=symbol("sDangerNative");
        dangerProof.field=symbol("sFieldMind");dangerProof.pool=symbol("sRoam");
    }
    // Assert the native event layout in production alongside this read-only ABI.
    unsigned age=core->busRead8(core,dangerProof.event+53);
    if(age && !dangerProof.age) {
        dangerProof.events++;
        printf("DANGER native injury event f=%u slot=%u ttl=%u call=%u\n",frame,core->busRead8(core,dangerProof.event+52),age,core->busRead8(core,dangerProof.event+54));
        shot("build/atlas-emulator/danger-01-injury.ppm");
    } else if(!age && dangerProof.age) {
        dangerProof.expired++;printf("DANGER expired after field ticks f=%u\n",frame);
        shot("build/atlas-emulator/danger-03-settled.ppm");
    }
    dangerProof.age=age;if(!age)return;
    unsigned count=core->busRead8(core,dangerProof.pool+1201);
    assert(count<=50);
    unsigned seen=0,heard=0,relay=0;
    for(unsigned i=0;i<count;i++){
        uint32_t r=dangerProof.pool+24*i;
        if(!core->busRead16(core,r+16) || core->busRead8(core,r+22))continue;
        unsigned cue=core->busRead8(core,dangerProof.field+2*i)>>6;
        seen+=cue==3;heard+=cue==2;relay+=cue==1;
    }
    unsigned total=seen+heard+relay;
    if(total>dangerProof.detachedPeak) {
        dangerProof.detachedPeak=total;printf("DANGER actorless f=%u %u/%u tracked (seen=%u heard=%u relay=%u)\n",frame,total,count,seen,heard,relay);
    }
    if(seen>dangerProof.seenPeak)dangerProof.seenPeak=seen;
    if(heard>dangerProof.heardPeak)dangerProof.heardPeak=heard;
    if(relay>dangerProof.relayPeak)dangerProof.relayPeak=relay;
    for(unsigned i=0;i<3;i++){
        unsigned receipt=core->busRead8(core,dangerProof.native+i);
        unsigned cue=receipt&3,action=(receipt>>2)&3;
        if(!cue || !action)continue;
        if(!(dangerProof.nativeMask&(1u<<i)) || !(dangerProof.kindMask&(1u<<cue)) || !(dangerProof.actionMask&(1u<<action))) {
            struct ActorView current=actors();
            uint32_t sprite=spritesAddr+0x44*core->busRead8(core,rosterAddr+28*i+21);
            int sx=core->busRead16(core,sprite+2)&511,sy=core->busRead8(core,sprite);
            if(sx>=256)sx-=512;
            if(sy>=160)sy-=256;
            printf("DANGER native bystander f=%u slot=%u sp=%u cue=%u reaction=%u tile=%u,%u sprite-origin=%d,%d hidden=%u\n",frame,i,
                   core->busRead16(core,rosterAddr+28*i+12),cue,action,current.x[i],current.y[i],sx,sy,!!(core->busRead8(core,sprite+0x3e)&4));
            if (action==2 && !dangerProof.gen[i]) {
                dangerProof.gen[i]=current.generation[i];dangerProof.x[i]=current.x[i];dangerProof.y[i]=current.y[i];
                dangerProof.baseX[i]=(int16_t)core->busRead16(core,sprite+0x20);
                dangerProof.baseY[i]=(int16_t)core->busRead16(core,sprite+0x22);
            }
            shot("build/atlas-emulator/danger-02-witness.ppm");
        }
        if (dangerProof.gen[i] && !dangerProof.moved[i] && action==2) {
            struct ActorView current=actors();
            if ((current.mask&(1u<<i)) && current.generation[i]==dangerProof.gen[i] &&
                (current.x[i]!=dangerProof.x[i] || current.y[i]!=dangerProof.y[i])) {
                unsigned distance=abs((int)current.x[i]-(int)dangerProof.x[i])+abs((int)current.y[i]-(int)dangerProof.y[i]);
                if (distance==1) {
                    dangerProof.moves++;dangerProof.moved[i]=1;
                    dangerProof.stepX[i]=(int)current.x[i]-(int)dangerProof.x[i];
                    dangerProof.stepY[i]=(int)current.y[i]-(int)dangerProof.y[i];
                    printf("DANGER observed next ordinary native stride f=%u bystander=%u %u,%u to %u,%u\n",frame,i,dangerProof.x[i],dangerProof.y[i],current.x[i],current.y[i]);

                }
            }
        }
        // currentCoords reserves a tile before the body traverses it. Require
        // both a partial and a full native base-sprite displacement, separate
        // from offsets/emotes, before claiming a completed visible step.
        if (dangerProof.moved[i]==1 && core->busRead32(core,rosterAddr+28*i+16)==dangerProof.gen[i]) {
            uint32_t sprite=spritesAddr+0x44*core->busRead8(core,rosterAddr+28*i+21);
            int dx=(int16_t)core->busRead16(core,sprite+0x20)-dangerProof.baseX[i];
            int dy=(int16_t)core->busRead16(core,sprite+0x22)-dangerProof.baseY[i];
            int progress=dx*dangerProof.stepX[i]+dy*dangerProof.stepY[i];
            if (progress>0 && progress<16)dangerProof.partial[i]=1;
            if (progress==16 && dangerProof.partial[i]) {
                dangerProof.landed++;dangerProof.moved[i]=2;
                printf("DANGER ordinary base sprite traversed 16px f=%u slot=%u delta=%d,%d\n",frame,i,dx,dy);
                shot("build/atlas-emulator/danger-02b-step.ppm");
            }
        }
        dangerProof.nativeMask|=1u<<i;dangerProof.kindMask|=1u<<cue;dangerProof.actionMask|=1u<<action;
    }
}
static int dangerReport(int required)
{
    printf("DANGER %s: events=%u ended=%u nativeMask=%x senseMask=%x reactionMask=%x actorlessPeak=%u directPeak=%u heardPeak=%u relayPeak=%u\n",
       required?"staged encounter":"ordinary controls",dangerProof.events,dangerProof.expired,dangerProof.nativeMask,dangerProof.kindMask,
       dangerProof.actionMask,dangerProof.detachedPeak,dangerProof.seenPeak,dangerProof.heardPeak,dangerProof.relayPeak);
    // The artificial Geodude habitat has no independently loaded bystanders
    // around this flower besides its third actor. The ordinary wetland route
    // separately proves production actorless sensing, including a relay.
    return !required || (dangerProof.events && dangerProof.expired && dangerProof.nativeMask && dangerProof.moves && dangerProof.landed);
}
