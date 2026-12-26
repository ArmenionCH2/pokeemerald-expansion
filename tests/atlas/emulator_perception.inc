/* Read-only observations from an unmodified game world. Keep the trainer
 * stationary between short ordinary D-pad routes. Positions are compared
 * only across stable player/actor frames, never across a camera rebase. */
static void perceptionTour(void)
{
    uint32_t wild=symbol("sWild"), forage=symbol("sForage"), seed=symbol("gAtlasWorldSeed");
    unsigned calmLooks=0,autonomous=0,calmWalk=0,foodLooks=0,scares=0,bearings=0,quiet=0,sampled=0;
    uint32_t oldMemory[3]={0};
    unsigned pending=0,pSlot=0,pGen=0,pFrame=0,pPX=0,pPY=0,pX=0,pY=0,settled=0;
    int startX=0,startY=0;
    struct ActorView prev={0};
    uint16_t prevPX=0,prevPY=0;
    static const unsigned path[]={16,128,32,64,128,16,16,64,32,32,128,64};
    for(unsigned frame=0;frame<7200;frame++)
    {
        unsigned cycle=frame/480,phase=frame%480;
        unsigned keys=cycle && phase<(cycle%3 ? 78u:120u) ? path[(cycle-1)%12] : 0;
        if(keys && cycle%3==0)keys|=2;
        frames(keys,1);
        struct ActorView v=actors();
        uint16_t px=core->busRead16(core,objectsAddr+0x10),py=core->busRead16(core,objectsAddr+0x12);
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
    assert(sampled && calmLooks && autonomous && settled && bearings && scares);
    puts("PASS actual native frames: calm visual recognition, self-directed step, footstep cue and withdrawal");
}
