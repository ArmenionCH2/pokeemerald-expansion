/* Read-only observations from an unmodified game world. Keep the trainer
 * stationary between short ordinary D-pad routes. Positions are compared
 * only across stable player/actor frames, never across a camera rebase. */
static void perceptionTour(void)
{
    uint32_t wild=symbol("sWild"), forage=symbol("sForage"), seed=symbol("gAtlasWorldSeed");
    unsigned calmLooks=0,autonomous=0,calmWalk=0,foodLooks=0,scares=0,bearings=0,quiet=0,sampled=0;
    bool peerAudit=getenv("ATLAS_POPULATION_SENSES")!=NULL;
    uint32_t liveMind=peerAudit?symbol("sNearMind"):0,fieldMind=peerAudit?symbol("sFieldMind"):0;
    uint32_t pool=peerAudit?symbol("sRoam"):0,mapX=peerAudit?symbol("sMapX"):0,mapY=peerAudit?symbol("sMapY"):0;
    unsigned remoteEvents=0,offEvents=0,maxPeer=0,liveFromRemote=0;
    uint8_t prevFlags[50]={0};
    uint32_t oldMemory[3]={0};
    unsigned pending=0,pSlot=0,pGen=0,pFrame=0,pPX=0,pPY=0,pX=0,pY=0,settled=0;
    int startX=0,startY=0;
    struct ActorView prev={0};
    uint16_t prevPX=0,prevPY=0;
    static const unsigned path[]={16,128,32,64,128,16,16,64,32,32,128,64};
    // Keep the original two-minute witness. If it has not happened yet,
    // continue the ordinary route instead of injecting a response or
    // counting a face/approach as an independent completed stride.
    unsigned frame;
    for(frame=0;frame<18000;frame++)
    {
        if(frame>=7200 && sampled && calmLooks && autonomous && settled && bearings && scares
           && (!peerAudit || (remoteEvents && offEvents && maxPeer>7 && liveFromRemote))) break;
        unsigned cycle=frame/480,phase=frame%480;
        unsigned keys=cycle && phase<(cycle%3 ? 78u:120u) ? path[(cycle-1)%12] : 0;
        if(keys && cycle%3==0)keys|=2;
        frames(keys,1);
        struct ActorView v=actors();
        uint16_t px=core->busRead16(core,objectsAddr+0x10),py=core->busRead16(core,objectsAddr+0x12);
        if(peerAudit) {
            // No inputs or engine changes. A rising stored TTL=4 is a NEW
            // optical peer receipt at the ordinary detached polling rate.
            int wx=(int32_t)core->busRead32(core,mapX)+px,wy=(int32_t)core->busRead32(core,mapY)+py;
            unsigned count=core->busRead8(core,pool+1201);assert(count<=50);
            for(unsigned j=0;j<count;j++) {
                uint32_t rec=pool+24*j;unsigned f=core->busRead8(core,fieldMind+2*j+1);
                if(!core->busRead8(core,rec+22) && (f>>5)==4 && (prevFlags[j]>>5)!=4 && ((f>>3)&3)==1) {
                    int dx=(int32_t)core->busRead32(core,rec+8)-wx,dy=(int32_t)core->busRead32(core,rec+12)-wy;
                    if(dx>20037500)dx-=40075000;else if(dx< -20037500)dx+=40075000;
                    if(abs(dx)>8 || abs(dy)>6) {
                        if(!offEvents)printf("OFF-CAMERA PEER observer frame=%u resident=%u species=%u delta-from-player=(%d,%d) facing=%u, no native actor\n",
                            frame,j+1,core->busRead16(core,rec+16),dx,dy,f&7);
                        offEvents++;
                    }
                    remoteEvents++;
                }
                prevFlags[j]=f;
            }
            for(unsigned i=0;i<3;i++) if((v.mask&(1u<<i)) &&
                core->busRead8(core,liveMind+5*i+1)==150 && core->busRead8(core,liveMind+5*i+2)==1) {
                unsigned d=core->busRead8(core,liveMind+5*i+4);if(d>maxPeer)maxPeer=d;
                // No other live actor at this distance on this stable frame:
                // a live slot saw a genuine actorless resident, not the trainer.
                bool couldBeLive=false;
                for(unsigned j=0;j<3;j++)if(j!=i && (v.mask&(1u<<j)) &&
                    (unsigned)(abs((int)v.x[i]-v.x[j])+abs((int)v.y[i]-v.y[j]))==d)couldBeLive=true;
                if(!couldBeLive && d>7)liveFromRemote++;
            }
        }
        quiet=!keys && px==prevPX && py==prevPY ? quiet+1 : 0;
        for(unsigned i=0;i<3;i++)
        {
            if(!(v.mask&(1u<<i)))continue;
            uint32_t b=wild+28*i,generation=core->busRead32(core,b);
            if(!generation || generation!=v.generation[i])continue;
            unsigned memory=core->busRead8(core,b+21),fear=core->busRead8(core,b+22);
            unsigned dist=abs((int)px-v.x[i])+abs((int)py-v.y[i]),species=core->busRead16(core,rosterAddr+i*28+12);
            unsigned interest=core->busRead8(core,forage+8*i+2);
            unsigned visible=dist<=6 && generation==prev.generation[i] && (prev.mask&(1u<<i));
            uint32_t spr=spritesAddr+0x44*core->busRead8(core,rosterAddr+i*28+21);
            /* Native shadow-OAM coordinates; 32×32 reviewed wildlife sheets,
             * signing 9/8-bit screen origins so annotations match real pixels. */
            int screenX=core->busRead16(core,spr+2)&511,screenY=core->busRead8(core,spr);
            if(screenX>=256)screenX-=512;
            if(screenY>=160)screenY-=256;
            if (pending && i==pSlot && frame-pFrame>=14 && frame-pFrame<=30 && !keys && !fear
             && generation==pGen && px==pPX && py==pPY && v.x[i]==pX && v.y[i]==pY
             && abs(screenX-startX)+abs(screenY-startY)>=14)
            {
                printf("COMPLETED INDEPENDENT STEP frame=%u species=%u slot=%u life=%u pixels=%u screen=%d,%d\n",
                       frame,species,i,generation,(unsigned)(abs(screenX-startX)+abs(screenY-startY)),screenX,screenY);
                shot("build/atlas-emulator/perception-04-completed.ppm");
                settled++;pending=0;
            }
            if (pending && frame-pFrame>30) pending=0;
            if(core->busRead8(core,b+20))bearings++;
            if(visible && quiet>16 && dist<8)sampled++;
            if(visible && quiet>16 && memory==120 && !fear)
            {
                if(!calmLooks) {
                    printf("FIRST CALM LOOK seed=%u frame=%u species=%u life=%u slot=%u distance=%u\n",core->busRead32(core,seed),frame,species,generation,i,dist);
                    printf("  ACTOR SCREEN origin=%d,%d local=%u,%u trainer=%u,%u\n",screenX,screenY,v.x[i],v.y[i],px,py);
                    shot("build/atlas-emulator/perception-01-notice.ppm");
                }
                calmLooks++;
                if(interest)foodLooks++;
            }
            /* A refreshed recognition followed by a live cell movement with
             * no trainer input, no fear, and no movement toward the trainer.
             * This directly distinguishes ordinary movement from following. */
            if(visible && quiet>32 && oldMemory[i]>=118 && memory>=118 && !fear &&
               (v.x[i]!=prev.x[i] || v.y[i]!=prev.y[i]))
            {
                calmWalk++;
                unsigned oldDist=abs((int)px-prev.x[i])+abs((int)py-prev.y[i]);
                if(dist>=oldDist)
                {
                    if(!autonomous)
                    {
                        printf("FIRST INDEPENDENT STEP seed=%u frame=%u species=%u life=%u slot=%u distance=%u->%u memory=%u forageInterest=%u\n",
                               core->busRead32(core,seed),frame,species,generation,i,oldDist,dist,memory,interest);
                        printf("  ACTOR SCREEN origin=%d,%d local=%u,%u trainer=%u,%u\n",screenX,screenY,v.x[i],v.y[i],px,py);
                    shot("build/atlas-emulator/perception-02-continue.ppm");
                    }
                    if(!settled && !pending)
                    {
                        pending=1;pSlot=i;pGen=generation;pFrame=frame;pPX=px;pPY=py;pX=v.x[i];pY=v.y[i];
                        startX=screenX;startY=screenY;
                    }
                    autonomous++;
                }
            }
            if(visible && fear && memory && px==prevPX && py==prevPY &&
               (v.x[i]!=prev.x[i]||v.y[i]!=prev.y[i]) &&
               dist>abs((int)px-prev.x[i])+abs((int)py-prev.y[i]))
            {
                if(!scares){
                    printf("FIRST WITHDRAWAL seed=%u frame=%u species=%u life=%u slot=%u distance=%u\n",core->busRead32(core,seed),frame,species,generation,i,dist);
                    printf("  ACTOR SCREEN origin=%d,%d local=%u,%u trainer=%u,%u\n",screenX,screenY,v.x[i],v.y[i],px,py);
                    shot("build/atlas-emulator/perception-03-withdraw.ppm");
                }
                scares++;
            }
            oldMemory[i]=memory;
        }
        prev=v;prevPX=px;prevPY=py;
    }
    printf("PERCEPTION seed=%u stationary actor-frames=%u calm looks=%u post-recognition steps=%u non-approach=%u food-interest-looks=%u audible frames=%u withdrawals=%u\n",
           core->busRead32(core,seed),sampled,calmLooks,calmWalk,autonomous,foodLooks,bearings,scares);
    printf("Native perception observation window: %u field-route frames\n",frame);
    if(peerAudit) {
        printf("NATURAL PEERS new detached optical receipts=%u, outside viewport=%u, maximum live peer L1=%u, live-to-actorless L1>7 receipts=%u\n",
               remoteEvents,offEvents,maxPeer,liveFromRemote);
        assert(remoteEvents && offEvents && maxPeer>7 && liveFromRemote);
    }
    assert(sampled && calmLooks && autonomous && settled && bearings && scares);
    puts("PASS actual native frames: calm visual recognition, self-directed step, footstep cue and withdrawal");
}
