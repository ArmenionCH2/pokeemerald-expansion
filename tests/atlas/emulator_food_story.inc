// The same ordinary inputs on the parent and candidate. No writes to actor,
// hunger, coordinates, terrain, affinity, camera or combat state. The optional
// Wetland destination uses the normal GEO menu to choose the starting biome.
static void foodStoryWatch(bool8 wetland)
{
    const bool8 watchDanger=getenv("ATLAS_DANGER_SURVEY")!=NULL;
    const bool8 before=getenv("ATLAS_FOOD_BASELINE")!=NULL;
    const char *out=getenv("ATLAS_FOOD_FRAMES");
    if (wetland) foodGeo(15);
    uint32_t farm=symbol("sForage"),duel=symbol("sDuel"),crop=symbol("SpriteCB_AtlasCrop")|1;
    uint32_t bite=before ? 0 : symbol("SpriteCB_AtlasFood")|1;
    uint32_t bed=symbol("sOrchard"),busy=symbol("sWildlifeUpdating"),cam=symbol("sAtlasCameraUpdating");
    uint32_t mx=symbol("sMapX"),my=symbol("sMapY");
    bool8 linger=wetland && getenv("ATLAS_FOOD_LINGER");
    unsigned ticks=linger ? 6500 : wetland ? 10500 : 1050,oldActive=0,oldPhase=255,oldFight=0;
    unsigned cropFrames=0,omFrames=0,show[5]={0},meals=0,contests=0,restocks=0;
    unsigned gen[3]={0},app[3]={0},oldbed[16]={0},oldAct[64]={0};
    #define FOOD8(a) core->busRead8(core,(a))
    #define FOOD16(a) core->busRead16(core,(a))
    #define FOOD32(a) core->busRead32(core,(a))
    printf("FOOD ROUTE %s seed=%u frames=%u old=%u\n",wetland?"wetland":"river",FOOD32(symbol("gAtlasWorldSeed")),ticks,before);
    for(unsigned f=0;f<ticks;f++)
    {
        static const unsigned dirs[]={16,64,16,128,32,64,32,128};
        unsigned cycle=f/480,key=cycle && f%480<160 ? dirs[(cycle-1)%8] : 0;
        if (linger && f>=5520) key=0; // watch this bed instead of walking away
        frames(key,1);
        if(out && (!(f&3)) && ((linger && f>=5480 && f<=6400) || (wetland ? ((f>=9000 && f<=10400) || (f>=5456 && f<=5584)) : (f<300 || (f>=720 && f<=848)))))
        {
            char path[384];snprintf(path,sizeof(path),"%s/f%05u.ppm",out,f);shot(path);
        }
        if(FOOD8(busy)||FOOD8(cam)) continue;
        struct ActorView v=actors();
        if(watchDanger) dangerObserve(f);
        unsigned active=FOOD8(farm+38),phase=FOOD8(farm+40),fight=FOOD8(duel+20);
        int32_t wx=(int32_t)FOOD32(farm+24),wy=(int32_t)FOOD32(farm+28);
        if(active!=oldActive || (active && phase!=oldPhase))
            printf("PATCH f=%u active=%u phase=%u at=%d,%d\n",f,active,phase,wx,wy);
        oldActive=active;oldPhase=phase;
        if(fight && !oldFight && FOOD8(duel+21)==0)
        {
            unsigned a=FOOD16(duel+4),b=FOOD16(duel+12);
            assert(a<3 && b<3 && a!=b);
            printf("FOOD CONTEST f=%u trainerKey=%u pair=%u:%u,%u:%u resource=%d,%d\n",f,key,a,FOOD16(rosterAddr+28*a+12),b,FOOD16(rosterAddr+28*b+12),wx,wy);
            contests++;
        }
        oldFight=fight;
        unsigned stock[16]={0};
        for(unsigned j=0;j<16;j++){
            unsigned rem=FOOD16(bed+j*12+8);stock[j]=rem;
            if(oldbed[j]==1 && !rem){restocks++;printf("REGROWN f=%u at=%d,%d\n",f,(int32_t)FOOD32(bed+j*12),(int32_t)FOOD32(bed+j*12+4));}
        }
        for(unsigned i=0;i<3;i++)
        {
            if(!(v.mask&(1<<i))){gen[i]=0;continue;}
            unsigned now=FOOD16(farm+8*i);
            if(gen[i]==v.generation[i] && app[i]>580 && now<5)
            {
                int32_t x=(int32_t)FOOD32(mx)+v.x[i],y=(int32_t)FOOD32(my)+v.y[i];
                for(unsigned j=0;j<16;j++) if(stock[j]>=598 && oldbed[j]<5 &&
                    abs(x-(int32_t)FOOD32(bed+j*12))+abs(y-(int32_t)FOOD32(bed+j*12+4))<=1){
                    meals++;
                    printf("FOOD MEAL f=%u slot=%u sp=%u gen=%u hunger=%u>%u stock=%u site=%d,%d trainerKey=%u\n",f,i,FOOD16(rosterAddr+28*i+12),gen[i],app[i],now,stock[j],(int32_t)FOOD32(bed+j*12),(int32_t)FOOD32(bed+j*12+4),key);
                }
            }
            gen[i]=v.generation[i];app[i]=now;
        }
        memcpy(oldbed,stock,sizeof(stock));
        unsigned bg=0,fg=0,budget=0;
        for(unsigned j=0;j<64;j++)
        {
            uint32_t s=spritesAddr+0x44*j;unsigned flag=FOOD8(s+0x3e);
            uint32_t cb=(flag&1)?FOOD32(s+0x1c):0; unsigned id=FOOD16(s+0x2e);
            unsigned activity=cb==crop ? 1+id : bite && cb==bite ? 32+id : 0;
            int sx=FOOD16(s+2)&511,sy=FOOD8(s);if(sx>=256)sx-=512;if(sy>=160)sy-=256;
            if(cb==crop){if(id==16)fg++;else bg++;}
            if(linger && cb==crop && !(flag&4) && id<16 && !(f%30) &&
                FOOD32(bed+12*id)==40074954u && FOOD32(bed+12*id+4)==1489495u)
                printf("WATCH f=%u bed=%u frame=%u oam=%d,%d remaining=%u\n",f,id,FOOD16(s+0x34),sx,sy,stock[id]);
            if(bite && cb==bite)budget++;
            if(!(flag&4) && sx>=-8 && sx<236 && sy>=-4 && sy<156)
            {
                if(cb==crop && id==16){
                    cropFrames++;assert(active || oldAct[j]==17);
                    if(oldAct[j]!=17)printf("FOCAL f=%u oam=%d,%d at=%d,%d phase=%u\n",f,sx,sy,wx,wy,phase);
                }
                if(bite && cb==bite){
                    unsigned kind=id>>8,slot=id&255;assert(kind<5 && slot<3);
                    if(v.mask&(1<<slot))assert(FOOD32(s+0x30)==v.generation[slot]);
                    unsigned age=FOOD16(s+0x34)>>8;
                    if(oldAct[j]!=activity){show[kind]++;printf("FOOD CUE f=%u kind=%u slot=%u age=%u oam=%d,%d\n",f,kind,slot,age,sx,sy);}
                    omFrames++;
                }
            }
            oldAct[j]=activity;
        }
        if(!before)assert(bg<=2 && fg<=1 && budget<=2);
    }
    printf("FOOD TOTAL meals=%u contests=%u regrown=%u focalFrames=%u biteFrames=%u kinds=%u,%u,%u,%u,%u\n",meals,contests,restocks,cropFrames,omFrames,show[0],show[1],show[2],show[3],show[4]);
    assert(meals && restocks);if(wetland && !linger)assert(contests);
    if(!before)assert(cropFrames && omFrames);else assert(!cropFrames && !omFrames);
    if(getenv("ATLAS_FOOD_CONTINUE"))featureColdContinue(0);
    if(watchDanger) {
        dangerReport(0);
        if (getenv("ATLAS_DANGER_EXPECT")) {
            if (wetland) assert(dangerProof.events && dangerProof.expired && dangerProof.nativeMask && dangerProof.detachedPeak>=3
                                && dangerProof.seenPeak && dangerProof.heardPeak && dangerProof.relayPeak);
            else assert(!dangerProof.events && !dangerProof.nativeMask && !dangerProof.detachedPeak);
        }
    }
    #undef FOOD8
    #undef FOOD16
    #undef FOOD32
}
