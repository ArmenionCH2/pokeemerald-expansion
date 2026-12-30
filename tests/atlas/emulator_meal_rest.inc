/* A real, ordinary two-way controller outing from seed 1571784640.
 * Read actual meal and detail transitions only; do not change appetite,
 * native positions, stock, identity, clock or terrain. */
struct MealBedSeen { int x,y;unsigned wait,tended; };
struct MealRestWitness { unsigned seen,live,life,hunger,raw,age,rest,flag,frame;int x,y; };
static uint32_t mealFarm,mealBrain;
static struct MealRestWitness mealWing,mealDwebble;
static struct MealBedSeen mealBeds[16];
static unsigned mealFed,mealRebound,mealNativeSamples,mealInterrupted,mealReverse,mealDwebbleFed,mealOriginX;
static int mealOriginY;
static const struct LayerKey mealWingKey={22114243,(uint32_t)-5532751,SPECIES_WINGULL,0};
static const struct LayerKey mealDwebbleKey={22114268,(uint32_t)-5532757,SPECIES_DWEBBLE,0};
static struct MealRestWitness mealWitness(const struct LayerView *v,struct LayerKey key)
{
    struct MealRestWitness w={0};unsigned id=layerFind(v,key);
    if(!id)return w;
    uint32_t t=layerRoam+24*(id-1);
    w.seen=1;w.live=core->busRead8(core,t+22);w.flag=(core->busRead8(core,t+19)>>5)&1;
    w.hunger=core->busRead16(core,mealFarm+192+2*(id-1));w.raw=core->busRead8(core,t+20);
    w.age=(core->busRead8(core,layerRoam+1202)+50-id)%50;w.frame=elapsedFrames;
    w.x=(int32_t)core->busRead32(core,t+8);w.y=(int32_t)core->busRead32(core,t+12);
    for(unsigned i=0;i<3;i++)if((v->mask&(1u<<i))&&layerEqual(v->native[i],key)
        && core->busRead32(core,mealBrain+28*i)==v->generation[i]){
        w.life=v->generation[i];w.rest=core->busRead8(core,mealBrain+28*i+24);break;
    }
    return w;
}
static void mealRestFrame(void)
{
    if(core->busRead8(core,layerUpdating)||core->busRead8(core,layerCamera)
        ||core->busRead8(core,symbol("sLockFieldControls")))return;
    struct LayerView v=observeLayers();if(!v.count||v.layer)return;
    struct MealBedSeen beds[16];
    for(unsigned i=0;i<16;i++){
        uint32_t b=mealFarm+12*i;
        beds[i]=(struct MealBedSeen){(int32_t)core->busRead32(core,b),(int32_t)core->busRead32(core,b+4),
            core->busRead16(core,b+8),core->busRead8(core,b+10)};
    }
    struct MealRestWitness w=mealWitness(&v,mealWingKey),d=mealWitness(&v,mealDwebbleKey);
    if(w.seen&&mealWing.seen&&!w.live&&!mealWing.live&&mealWing.hunger>=601&&w.hunger==1&&w.raw==150){
        assert(w.flag && w.age==0);
        mealFed=w.frame;mealOriginX=w.x;mealOriginY=w.y;
        printf("MEAL REST detached Wingull meal frame=%u hunger=%u->1 raw=%u phaseAge=%u\n",w.frame,mealWing.hunger,w.raw,w.age);
    }
    if(mealFed&&!mealRebound&&w.live&&mealWing.seen&&!mealWing.live&&w.frame-mealFed<120&&mealWing.raw>w.age+24){
        assert(w.flag && w.raw==mealWing.raw && w.x==(int)mealOriginX && w.y==mealOriginY);
        mealRebound=w.frame;
        printf("MEAL REST same-birth admission frame=%u raw=%u phaseAge=%u remaining=%u\n",w.frame,w.raw,w.age,w.raw-w.age);
    }
    if(mealRebound&&!mealInterrupted&&w.live&&w.life){
        if(w.flag){
            assert(w.raw>w.age && w.rest==w.raw-w.age);
            assert(w.x==(int)mealOriginX && w.y==mealOriginY);
            if(!mealNativeSamples)printf("MEAL REST native life=%u frame=%u rest=%u\n",w.life,w.frame,w.rest);
            mealNativeSamples++;
        } else if(mealNativeSamples){
            // The natural fixed route actually offers a crop to tend
            // before the entire remaining pause expires. That is a real
            // change of goal, not premature ordinary idle roaming.
            unsigned tend=0;
            for(unsigned i=0;i<16;i++)if(beds[i].tended&&!mealBeds[i].tended
               && beds[i].x==mealBeds[i].x&&beds[i].y==mealBeds[i].y
               && mealBeds[i].wait>=beds[i].wait+150 && mealBeds[i].wait<=beds[i].wait+153
               && abs(beds[i].x-w.x)+abs(beds[i].y-w.y)<=1)tend++;
            assert(w.rest==36 && tend==1 && w.x==(int)mealOriginX && w.y==mealOriginY);
            mealInterrupted=w.frame;
            printf("MEAL REST actual adjacent crop interrupts pause frame=%u nativeRest=%u samples=%u\n",w.frame,w.rest,mealNativeSamples);
        }
    }
    if(d.seen&&mealDwebble.seen&&d.live&&d.life&&mealDwebble.live&&mealDwebble.hunger>=601&&d.hunger==1&&d.rest==144)
        mealDwebbleFed=d.frame;
    if(mealDwebbleFed&&mealDwebble.live&&d.seen&&!d.live&&mealDwebble.flag&&mealDwebble.rest>24){
        assert(d.flag && d.raw>d.age && d.raw-d.age<=mealDwebble.rest && d.raw-d.age+3>=mealDwebble.rest);
        mealReverse++;
        printf("MEAL REST native Dwebble cull frame=%u previous rest=%u detached remaining=%u\n",d.frame,mealDwebble.rest,d.raw-d.age);
    }
    mealWing=w;mealDwebble=d;memcpy(mealBeds,beds,sizeof beds);
}
static void mealRestFrames(unsigned keys,unsigned count){for(unsigned n=0;n<count;n++){frames(keys,1);mealRestFrame();}}
static void mealRestTour(void)
{
    assert(!core->busRead8(core,symbol("sAtlasHabitatFixtureMode")));
    assert(core->busRead32(core,symbol("gAtlasWorldSeed"))==1571784640);
    layerRoam=symbol("sRoam");layerAttached=symbol("sAttached");layerBreath=symbol("sBreath");
    layerFault=symbol("sLayerFault");layerMap=symbol("gBackupMapLayout");layerUpdating=symbol("sWildlifeUpdating");
    layerCamera=symbol("sAtlasCameraUpdating");mealFarm=symbol("sOrchard");mealBrain=symbol("sWild");
    for(unsigned i=0;i<40;i++){mealRestFrames(i<20?16:32,16);mealRestFrames(0,28);}
    mealRestFrames(0,1200);
    for(unsigned i=0;i<36;i++){mealRestFrames(i<18?16:32,16);mealRestFrames(0,28);}
    mealRestFrames(0,500);
    assert(mealFed&&mealRebound&&mealNativeSamples>=65&&mealInterrupted&&mealReverse);
    puts("PASS ordinary exact-birth postmeal pause carries both directions; no early walk, actual care interrupts");
}
