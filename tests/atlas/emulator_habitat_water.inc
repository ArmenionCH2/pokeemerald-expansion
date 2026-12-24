/* Native ecological-range witness. Normal fixed-RTC river world, real keys,
 * no roster substitution, ROM patch, position write or save injection.
 * Reuse the layer observer's transactional native ownership assertions.
 * The expected immutable birth is forecast independently on real terrain:
 * seed 1571784640, freshwater river (22114211,-5532741), submerged layer. */
static unsigned riverMarillSeen, riverMarillNear;
static void riverMarillObserve(void)
{
    struct LayerView view=observeLayers();
    if(!view.mask)return; // observer may yield during a native transaction
    struct ActorView current=actors();
    for(unsigned i=0;i<3;i++)
    {
        if(!(view.mask&(1u<<i)))continue;
        struct LayerKey key=view.native[i];
        if(key.species!=SPECIES_MARILL || key.layer!=1
           || key.x!=22114211u || (s32)key.y!=-5532741)continue;
        assert(view.generation[i] && layerFind(&view,key));
        if(!riverMarillSeen)
        {
            printf("PASS genuinely admitted river Marill: birth=%u,%d layer=%u generation=%u frame=%u\n",
                key.x,(s32)key.y,key.layer,view.generation[i],elapsedFrames);
            shot("build/atlas-emulator/river-marill-receipt.ppm");
            riverMarillSeen=1;
        }
        unsigned sprite=spritesAddr+0x44*core->busRead8(core,rosterAddr+28*i+21);
        unsigned playerId=core->busRead8(core,symbol("gPlayerAvatar")+5);
        assert(playerId<16);
        unsigned player=objectsAddr+36*playerId;
        int dx=(int)current.x[i]-core->busRead16(core,player+0x10);
        int dy=(int)current.y[i]-core->busRead16(core,player+0x12);
        if(!(core->busRead8(core,sprite+0x3e)&4) && abs(dx)<=5 && abs(dy)<=3 && !riverMarillNear)
        {
            printf("River Marill nearby screen offset %d,%d\n",dx,dy);
            shot("build/atlas-emulator/river-marill-near.ppm");
            riverMarillNear=1;
        }
    }
}
static void riverMarillFrames(unsigned keys,unsigned count)
{
    for(unsigned i=0;i<count && !riverMarillNear;i++)
    {
        frames(keys,1);riverMarillObserve();
    }
}
static int riverMarillTour(void)
{
    assert(core->busRead32(core,symbol("gAtlasWorldSeed"))==1571784640u);
    assert(core->busRead8(core,symbol("sAtlasHabitatFixtureMode"))==0);
    layerRoam=symbol("sRoam");layerAttached=symbol("sAttached");layerBreath=symbol("sBreath");
    layerFault=symbol("sLayerFault");layerMap=symbol("gBackupMapLayout");
    layerUpdating=symbol("sWildlifeUpdating");layerCamera=symbol("sAtlasCameraUpdating");
    riverMarillFrames(0,240);riverMarillFrames(34,100);riverMarillFrames(130,140);
    riverMarillFrames(34,130);riverMarillFrames(0,60);
    if(!riverMarillNear)
    {
        assert(core->busRead8(core,symbol("sSwimming")));
        riverMarillFrames(1,4);riverMarillFrames(0,20);
        riverMarillFrames(34,180);riverMarillFrames(0,60);
    }
    // Bounded real traversal allows a resident to enter the native roster.
    for(unsigned i=0;i<12 && !riverMarillNear;i++)
    {
        if(!core->busRead16(core,layerBreath) && core->busRead8(core,symbol("sSwimming")))
            riverMarillFrames(1,4);
        riverMarillFrames(0,20);riverMarillFrames(i%3==0?130:i%3==1?34:66,160);
        riverMarillFrames(0,90);
    }
    return riverMarillSeen && riverMarillNear?0:3;
}
