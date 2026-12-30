/* Ordinary Gen54 controller replay (no fixture, GEO, injected
 * state or hidden target input). The route was recorded on d9dccaac from
 * an 80-step visible-terrain outing, stopping during the first real
 * Tadbulb/Azurill meeting. Each pair is {controller keys, display frames}.
 * Keep the same fresh clock when qualifying this witness. */
static const struct { unsigned short keys,frames; } reunionPath[]={
    {16,16},{0,54},{16,2},{0,46},{16,1},{0,46},{16,1},{0,526},
    {16,1},{0,46},{16,1},{0,46},{16,1},{0,46},{16,1},{0,46},
    {16,1},{0,46},{16,1},{0,46},{16,1},{0,47},{16,1},{0,47},
    {16,1},{0,47},{16,1},{0,47},{16,1},{0,47},{16,1},{0,46},
    {16,1},{0,47},{16,1},{0,48},{16,1},{0,47},{16,1},{0,46},
    {16,1},{0,46},{16,1},{0,47},{16,1},{0,47},{16,1},{0,47},
    {128,9},{0,46},{128,1},{0,46},{128,1},{0,46},{128,1},{0,47},
    {32,9},{0,46},{32,1},{0,47},{32,1},{0,46},{32,1},{0,46},
    {32,1},{0,46},{32,1},{0,46},{32,1},{0,46},{32,1},{0,46},
    {32,1},{0,46},{32,1},{0,46},{32,1},{0,46},{32,1},{0,46},
    {32,1},{0,46},{32,1},{0,46},{32,1},{0,46},{32,1},{0,46},
    {32,1},{0,46},{32,1},{0,46},{32,1},{0,46},{32,1},{0,46},
    {128,9},{0,46},{128,1},{0,46},{128,1},{0,47},{128,1},{0,46},
    {128,1},{0,46},{128,1},{0,46},{128,1},{0,46},{128,1},{0,46},
    {128,1},{0,46},{128,1},{0,47},{128,1},{0,47},{128,1},{0,47},
    {128,1},{0,47},{128,1},{0,46},{128,1},{0,526},
};

static bool reunionMusic(unsigned slot,uint32_t generation)
{
    const uint32_t callback=symbol("SpriteCB_AtlasEmote");
    for(unsigned i=0;i<64;i++){
        uint32_t s=spritesAddr+0x44*i;
        if((core->busRead8(core,s+0x3e)&5)==1
         && (core->busRead32(core,s+0x1c)&~1u)==callback
         && core->busRead16(core,s+0x2e)==slot
         && core->busRead32(core,s+0x30)==generation
         && core->busRead8(core,s+0x2a)==9)return true;
    }
    return false;
}

static void peerReunionTour(void)
{
    assert(!core->busRead8(core,symbol("sAtlasHabitatFixtureMode")));
    assert(core->busRead32(core,symbol("gAtlasWorldSeed"))==1736181888u);
    layerRoam=symbol("sRoam");layerAttached=symbol("sAttached");layerBreath=symbol("sBreath");
    layerFault=symbol("sLayerFault");layerMap=symbol("gBackupMapLayout");
    layerUpdating=symbol("sWildlifeUpdating");layerCamera=symbol("sAtlasCameraUpdating");
    uint32_t brain=symbol("sWild"),rel=symbol("sRelations");
    struct LayerKey key[2]={{0}};
    uint32_t generation[2]={0};
    unsigned last[2]={0},learned[2]={0},pending[2]={0},consumed[2]={0},emotes[2]={0};
    unsigned samples=0,firstMusic=0,lastSample=0,maxDistance=0,maxAway[2]={0},afterGreeting=0;
    bool previouslyRendered[2]={false,false},bothFamiliar=false;
    for(unsigned r=0;r<sizeof(reunionPath)/sizeof(reunionPath[0]);r++)
    for(unsigned t=0;t<reunionPath[r].frames;t++){
        unsigned keys=reunionPath[r].keys;
        frames(keys,1);
        if(!core->busRead8(core,layerUpdating)&&!core->busRead8(core,layerCamera)
           &&!core->busRead8(core,symbol("sLockFieldControls"))){
            struct LayerView l=observeLayers();
            struct ActorView v=actors();
            unsigned slot[2]={3,3};
            for(unsigned i=0;i<3;i++)if(l.mask&(1u<<i)){
                unsigned species=l.native[i].species;
                if(species==SPECIES_TADBULB)slot[0]=i;
                if(species==SPECIES_AZURILL)slot[1]=i;
            }
            // The recorded route has earlier transient bindings of these
            // species. Qualify the known two generation-8 lives; do not
            // mistake a different pair of identical species for this one.
            if(slot[0]<3&&slot[1]<3&&l.layer==0
               && l.generation[slot[0]]==8&&l.generation[slot[1]]==8
               && core->busRead32(core,brain+28*slot[0])==l.generation[slot[0]]
               && core->busRead32(core,brain+28*slot[1])==l.generation[slot[1]]){
                unsigned a=slot[0],b=slot[1];
                uint32_t row[2]={rel+4*(3*a+b),rel+4*(3*b+a)};
                assert(v.generation[a]==l.generation[a]&&v.generation[b]==l.generation[b]);
                if(!samples){
                    for(unsigned n=0;n<2;n++){
                        key[n]=l.native[slot[n]];generation[n]=l.generation[slot[n]];
                        assert(generation[n]&&core->busRead8(core,row[n])==0);
                    }
                    printf("Ordinary meeting: Tadbulb (%u,%d) and Azurill (%u,%d), first calm 0/0 at frame %u\n",key[0].x,(int32_t)key[0].y,key[1].x,(int32_t)key[1].y,elapsedFrames);
                }
                for(unsigned n=0;n<2;n++){
                    assert(layerEqual(key[n],l.native[slot[n]])&&generation[n]==l.generation[slot[n]]);
                    assert(core->busRead32(core,brain+28*slot[n])==generation[n]);
                }
                if(firstMusic){
                    assert(elapsedFrames==lastSample+1 && !keys);
                    unsigned distance=abs((int)v.x[a]-v.x[b])+abs((int)v.y[a]-v.y[b]);
                    if(distance>maxDistance)maxDistance=distance;
                    afterGreeting++;
                }
                for(unsigned n=0;n<2;n++){
                    unsigned calm=core->busRead8(core,row[n]);
                    unsigned greet=core->busRead8(core,row[n]+3);
                    assert(calm<=10 && greet<=1);
                    // Observe individual +1 transitions, not a seeded
                    // friendship or a generation-replacement jump.
                    if(samples&&calm!=last[n]){
                        assert(elapsedFrames==lastSample+1&&calm==last[n]+1);
                        learned[n]++;
                    }
                    if(firstMusic){
                        unsigned away=core->busRead8(core,row[n]+1)&127;
                        if(away>maxAway[n])maxAway[n]=away;
                    }
                    if(pending[n]&&!greet&&calm==10)consumed[n]++;
                    bool music=reunionMusic(slot[n],generation[n]);
                    if(music&&!previouslyRendered[n]){
                        emotes[n]++;
                        if(!firstMusic)firstMusic=elapsedFrames;
                        printf("Real same-life music species=%u frame=%u receipt=%u\n",key[n].species,elapsedFrames,emotes[n]);
                    }
                    last[n]=calm;pending[n]=greet;previouslyRendered[n]=music;
                }
                bothFamiliar|=last[0]==10&&last[1]==10;
                if(emotes[0]==1&&emotes[1]==1&&previouslyRendered[0]&&previouslyRendered[1]&&elapsedFrames==firstMusic+20)
                    shot("build/atlas-emulator/peer-reunion-real-greeting.ppm");
                samples++;lastSample=elapsedFrames;
                continue;
            }
        }
        // The qualifying stationary interval must not conceal a departure,
        // rebind or unsampled frame after the first real greeting.
        assert(!firstMusic);
    }
    printf("Natural peer reunion: calm increments %u/%u, consumed %u/%u, rendered %u/%u; continuous nearby frames %u, max distance %u, missed turns %u/%u\n",
           learned[0],learned[1],consumed[0],consumed[1],emotes[0],emotes[1],afterGreeting,maxDistance,maxAway[0],maxAway[1]);
    assert(samples&&bothFamiliar&&learned[0]==10&&learned[1]==10);
    assert(afterGreeting>=240&&maxDistance<=2&&maxAway[1]>=10);
    assert(consumed[0]==1&&consumed[1]==1&&emotes[0]==1&&emotes[1]==1);
    puts("PASS real nearby peers greet once despite missed sight");
}
