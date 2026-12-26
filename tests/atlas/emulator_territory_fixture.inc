/* Explicitly controlled native inputs, not an incidence test. No actor,
 * species, birth key, emote, warning, encounter, target, wound or outcome
 * is fabricated. Place two real residents in their validated native terrain
 * with the normal movement API; choose bold, rested, fed starting variables;
 * after *observing* a warning, move the visitor one cell closer. All
 * decisions, animations, misses, HP and retirement come from field ticks. */
static void territoryFixture(void)
{
    uint32_t d=symbol("sDuel"),w=symbol("sWild"),f=symbol("sForage"),wounds=symbol("sWounds");
    uint32_t busy=symbol("sWildlifeUpdating"),camera=symbol("sAtlasCameraUpdating"),sx=symbol("sMapX"),sy=symbol("sMapY");
    uint32_t sp=symbol("gSaveBlock1Ptr");
    const unsigned sites[]={38,17,36,37,31};
    const int dx[]={0,0,0,-1,1},dy[]={0,1,-1,0,0},op[]={0,2,1,4,3};
    for(unsigned visit=0;visit<=sizeof sites/sizeof *sites;visit++)
    {
        if(visit){foodGeo(sites[visit-1]);frames(0,200);} // wait for the actual area-name banner to leave
        for(unsigned trial=0;trial<36;trial++)
        {
            if(trial%6==5){const unsigned keys[]={16,128,32,64};frames(keys[(trial/6)%4],36);frames(0,48);}
            else frames(0,12);
            if(core->busRead8(core,busy)||core->busRead8(core,camera)||core->busRead8(core,d+20)||core->busRead8(core,f+38))continue;
            struct ActorView v=actors();
            uint32_t map=duelFixtureMap(),save=core->busRead32(core,sp);
            int px=(int16_t)core->busRead16(core,save)+7,py=(int16_t)core->busRead16(core,save+2)+7;
            for(unsigned i=0;i<3;i++)for(unsigned j=0;j<3;j++)
            {
                if(i==j || !(v.mask&(1u<<i)) || !(v.mask&(1u<<j)))continue;
                uint32_t a=fixtureObject(i),b=fixtureObject(j);
                if((core->busRead8(core,a)&0x42)||(core->busRead8(core,a+1)&1) ||
                   (core->busRead8(core,b)&0x42)||(core->busRead8(core,b+1)&1))continue;
                uint32_t ka=rosterAddr+28*i,kb=rosterAddr+28*j;
                uint16_t speciesA=core->busRead16(core,ka+12),speciesB=core->busRead16(core,kb+12);
                if(speciesA==speciesB || core->busRead8(core,w+28*i+22)||core->busRead8(core,w+28*j+22)
                 || core->busRead8(core,f+8*i+2)||core->busRead8(core,f+8*j+2))continue;
                int x=huntDelta((int)(core->busRead32(core,ka+4)&0x7ffffff),(int32_t)core->busRead32(core,sx)),y=(int32_t)core->busRead32(core,ka+8)-(int32_t)core->busRead32(core,sy);
                if(abs(x-px)>5||abs(y-py)>4||abs(x-px)+abs(y-py)<4||!duelFixtureDry(map,x,y)||!fixtureInMovementRange(i,x,y))continue;
                for(unsigned dir=1;dir<=4;dir++)
                {
                    int vx=x+dx[dir]*2,vy=y+dy[dir]*2,mx=x+dx[dir],my=y+dy[dir];
                    if(abs(vx-px)>6||abs(vy-py)>4||abs(px-vx)+abs(py-vy)<3||abs(px-mx)+abs(py-my)<3
                     || !duelFixtureDry(map,vx,vy)||!duelFixtureDry(map,mx,my)
                     || !fixtureInMovementRange(j,vx,vy)||!fixtureInMovementRange(j,mx,my))continue;
                    unsigned occupied=0;
                    for(unsigned k=0;k<3;k++)if(k!=i&&k!=j&&(v.mask&(1u<<k)) &&
                        ((v.x[k]==x && v.y[k]==y)||(v.x[k]==mx && v.y[k]==my)||(v.x[k]==vx && v.y[k]==vy)))occupied=1;
                    if(occupied)continue;
                    uint8_t key[2][16];bytes(ka,key[0],16);bytes(kb,key[1],16);
                    if(duelFixtureHP(wounds,key[0])!=12||duelFixtureHP(wounds,key[1])!=12)continue;
                    fixtureRelocate(i,x,y,dir);fixtureRelocate(j,vx,vy,op[dir]);
                    for(unsigned k=0;k<2;k++)
                    {
                        unsigned who=k?j:i;
                        core->busWrite8(core,w+28*who+23,2); // bold
                        core->busWrite8(core,w+28*who+24,200); // suppress random idle walk during measurement
                        core->busWrite16(core,f+8*who,0); // not hungry; does not create or discard a patch
                    }
                    unsigned arranged=0,noticed=0,engaged=0,windup=0,hit=0,ended=0;
                    for(unsigned t=0;t<340;t++)
                    {
                        frames(0,1);
                        if(core->busRead32(core,ka+16)!=v.generation[i]||core->busRead32(core,kb+16)!=v.generation[j])break;
                        unsigned active=core->busRead8(core,d+20),kind=core->busRead8(core,d+21),notice=core->busRead8(core,d+22);
                        if(kind==ENCOUNTER_BOUNDARY&&core->busRead8(core,d+4)==i&&core->busRead8(core,d+12)==j)
                        {
                            if(!noticed && notice==NOTICE_OPEN)
                            {
                                noticed=t+1;printf("CONTROLLED TERRITORY warning slots=%u,%u species=%u,%u native-home=%d,%d trainer-distance=%d/%d\n",i,j,speciesA,speciesB,x,y,abs(x-px)+abs(y-py),abs(vx-px)+abs(vy-py));

                            }
                            if(noticed && t+1==noticed+7)shot("build/atlas-emulator/territory-fixture-01-warning.ppm");
                            if(noticed && !arranged && t+1>=noticed+12 && notice==NOTICE_OPEN &&
                             !(core->busRead8(core,b)&0x42) && !(core->busRead8(core,b+1)&1))
                            { if((int)core->busRead16(core,b+0x10)==mx && (int)core->busRead16(core,b+0x12)==my)arranged=2;
                              else {fixtureRelocate(j,mx,my,op[dir]);arranged=1;} }
                            if(active)
                            {
                                assert(noticed&&arranged&&!core->busRead8(core,d+60+22));
                                unsigned phase0=core->busRead8(core,d+24),phase1=core->busRead8(core,d+36);
                                if(!engaged){engaged=t+1;printf("CONTROLLED TERRITORY independently escalated at %u after warning %u\n",t+1,noticed);}
                                if(!windup && (phase0==DUEL_WINDUP||phase1==DUEL_WINDUP))
                                {windup=t+1;shot("build/atlas-emulator/territory-fixture-02-windup.ppm");}
                                if(!hit && (duelFixtureHP(wounds,key[0])<12||duelFixtureHP(wounds,key[1])<12))
                                {assert(windup);hit=t+1;shot("build/atlas-emulator/territory-fixture-03-hit.ppm");}
                            }
                            else if(engaged){ended=1;break;}
                        }
                        if(!noticed && t>=60)break;
                        if(noticed && !engaged && (notice!=NOTICE_OPEN||t>=noticed+80))break;
                    }
                    if(hit&&ended)
                    {
                        printf("PASS controlled native boundary action warning=%u escalation=%u windup=%u hit=%u HP=%u/%u retired=1 without food or player attack\n",noticed,engaged,windup,hit,duelFixtureHP(wounds,key[0]),duelFixtureHP(wounds,key[1]));return;
                    }
                    printf("CONTROLLED TERRITORY trial site=%u slots=%u,%u warning=%u inward=%u active=%u windup=%u hit=%u\n",visit,i,j,noticed,arranged,engaged,windup,hit);
                    goto nextTrial; // recapture flags and ownership after every actual simulation attempt
                }
            }
            nextTrial:;
        }
    }
    fprintf(stderr,"CONTROLLED TERRITORY: no full qualifying native exchange on this route\n");assert(0);
}
