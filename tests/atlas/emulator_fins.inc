/* Same displayed OBJ witness as hovering wings, but a distinct test for
 * water-treading fish. Ordinary native input only, no actor creation. */
struct FinCensus {
    struct HoverReading prev[3];
    unsigned pairs[4], turns[4], facing[4], settled[4], samples[4];
    unsigned pictured[4],samplesOfMechanics,actorDigest,pixelDigest;
};
static struct FinCensus sFinCensus[2];

static unsigned FinKind(unsigned species)
{
    switch(species){
    case SPECIES_GOLDEEN:return 0;
    case SPECIES_MAGIKARP:return 1;
    case SPECIES_BUIZEL:return 2;
    case SPECIES_ARAQUANID:return 3;
    default:return 4;
    }
}

static void finsObserve(unsigned t, unsigned layer, struct ActorView v)
{
    struct FinCensus *c=&sFinCensus[!!layer];
    if(!c->samplesOfMechanics++){
        c->actorDigest=c->pixelDigest=2166136261u;
    }
    c->actorDigest=(c->actorDigest^v.mask)*16777619u;
    for(unsigned i=0;i<3;i++){
        if(v.mask&(1u<<i)){
            unsigned r=rosterAddr+28*i, actor=objectsAddr+36*core->busRead8(core,r+20);
            unsigned sprite=spritesAddr+68*core->busRead8(core,r+21);
            const uint32_t motion[]={i,v.generation[i],core->busRead16(core,r+12),
                (v.x[i]<<16)|v.y[i],core->busRead32(core,actor+0x14),
                core->busRead8(core,actor)&0x42,core->busRead16(core,actor+0x18),
                core->busRead8(core,actor+0x1c),
                ((uint32_t)core->busRead16(core,sprite+0x36)<<16)|core->busRead16(core,sprite+0x38),
                core->busRead8(core,sprite+0x2a),core->busRead8(core,sprite+0x2b)};
            for(unsigned j=0;j<sizeof motion/sizeof *motion;j++)
                c->actorDigest=(c->actorDigest^motion[j])*16777619u;
            c->pixelDigest=(c->pixelDigest^core->busRead32(core,sprite+0x20))*16777619u;
            c->pixelDigest=(c->pixelDigest^core->busRead32(core,sprite+0x24))*16777619u;
        }
    }
    for(unsigned i=0;i<3;i++){
        if(!(v.mask&(1u<<i)))continue;
        unsigned slot=rosterAddr+28*i,species=core->busRead16(core,slot+12),kind=FinKind(species);
        if(kind>=4)continue;
        /* Actor key layout packs layer at bits 27..28. The ordinary
         * layer observer independently checks the binding transaction. */
        if(((core->busRead32(core,slot+4)>>27)&3)!=layer)continue;
        uint32_t ob=objectsAddr+36*core->busRead8(core,slot+20);
        uint32_t ss=spritesAddr+68*core->busRead8(core,slot+21);
        if((core->busRead8(core,ob)&0x42) || (core->busRead8(core,ob+1)&0x75))continue;
        unsigned dir=core->busRead8(core,ob+0x18)&15;
        if(dir<1 || dir>4)continue;
        struct HoverReading now={.t=t,.generation=v.generation[i],.species=species,
            .x=v.x[i],.y=v.y[i],.direction=dir,.run=1};
        int sx=0,sy=0;
        if(!hoverDisplayed(ss,dir,&now.cel,now.pixels,&sx,&sy))continue;
        c->samples[kind]++;
        struct HoverReading *p=&c->prev[i];
        if(p->t+1==t && p->generation==now.generation && p->species==species &&
           p->x==now.x && p->y==now.y && p->direction==dir){
            now.run=p->run+1;
            if(now.run>3){
                c->pairs[kind]++;
                bool changed=memcmp(p->pixels,now.pixels,sizeof now.pixels)!=0;
                assert(changed==(p->cel!=now.cel));
                if(changed){
                    c->turns[kind]++;
                    c->facing[kind]|=1u<<dir;
                    /* Save two actual poses of this same settled run. */
                    if(kind<2 && sx>10 && sx<200 && sy>10 && sy<120 && !(c->pictured[kind]&(1u<<now.cel))){
                        char path[128];snprintf(path,sizeof path,"build/atlas-emulator/fins-%u-%u-%u.ppm",layer,species,now.cel);
                        shot(path);c->pictured[kind]|=1u<<now.cel;
                    }
                }
            }
        }
        if(now.run>c->settled[kind])c->settled[kind]=now.run;
        *p=now;
    }
}

static void finsFinish(unsigned layer)
{
    struct FinCensus *c=&sFinCensus[!!layer];
    printf("FINS layer=%u (Goldeen/Magikarp/Buizel/Araquanid)\n",layer);
    for(unsigned k=0;k<4;k++)
        printf("FINS kind=%u samples=%u comparisons=%u changes=%u facing=%u longest=%u\n",
                k,c->samples[k],c->pairs[k],c->turns[k],c->facing[k],c->settled[k]);
    printf("FINS mechanics samples=%u actors=%08x base-and-offset=%08x\n",c->samplesOfMechanics,c->actorDigest,c->pixelDigest);
    fflush(stdout);
    assert(!c->turns[2] && !c->turns[3]);
    if(!layer){
        assert(c->pairs[0]>=20 && c->pairs[1]>=20 && c->pairs[2]>=20 && c->pairs[3]>=20);
        if(strcmp(getenv("ATLAS_FINS_PROOF"),"observe")){
            assert(c->turns[0]>=2 && c->turns[1]>=2);
            puts("PASS actual surface fin strokes while settled; unreviewed water bodies remain unchanged");
        }
    }else if(strcmp(getenv("ATLAS_FINS_PROOF"),"observe")){
        /* This fixed natural route must actually encounter both reviewed
         * fish. No witness is not a successful fin-stroke regression. */
        assert(c->pairs[0]>=20 && c->pairs[1]>=20 && c->turns[0]>=2 && c->turns[1]>=2);
        puts("PASS actual submerged fin strokes after ordinary dive");
    }
}
