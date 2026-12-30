/* The actual native Think and detached ecology adapters, with controlled
 * terrain/identity and appetite. Native sprite motion needs mGBA separately. */
#define ATLAS_CROP_CARE_TEST
#include "behavior_fixture.h"

// Ready, matching local semantic cells stand in for the actual loaded map.
static u16 map[35*34];
bool8 AtlasStream_ReadLocalSemantics(const u16 *m,s32 x,s32 y,u16 *e,u16 *s)
{
    if(m!=map || (u32)x>=35 || (u32)y>=34) return FALSE;
    *e=MapGridGetMetatileIdAt(x,y)|(3<<12)|(MapGridGetCollisionAt(x,y)?1<<10:0);
    *s=(waterColumn&&x==waterColumn)?ATLAS_RIVER:ATLAS_DRY;
    return TRUE;
}
static bool8 Clear(int x,int y) { return TRUE; }
static bool8 NoFlower(int x,int y) { return FALSE; }
static bool8 AtResident(int x,int y) { return x==10 && y==10; }
static bool8 Allow(const struct AtlasTrack *t,s32 x,s32 y,bool8 trail,void *context) { return TRUE; }

static void Reset(void)
{
    AtlasBehavior_LeaveLayer(NULL); AtlasBehavior_ResetFarm(); AtlasDuel_Reset();
    memset(&roster,0,sizeof(roster)); memset(gObjectEvents,0,sizeof(gObjectEvents));
    memset(gSprites,0,sizeof(gSprites)); memset(emote,0,sizeof(emote));
    wall=closed=locked=flower=waterColumn=staleRay=submerged=0;
    openField=1; localWeather=WEATHER_SUNNY; opticOverride=-1;
    gAtlasWorldSeed=37; sForage.seed=gAtlasWorldSeed; careWorldGeneration=54;
    gObjectEvents[0]=(struct ObjectEvent){.active=1,.isPlayer=1,.currentCoords={30,30}};
    longitude=30; gTimeOfDay=TIME_MORNING; gBackupMapLayout.map=map;
}

static struct Brain *Actor(u16 species,unsigned version,unsigned x,unsigned y)
{
    struct AtlasActorAdmissionSlot *s=&roster.slots[0];
    *s=(struct AtlasActorAdmissionSlot){.generation=1,.localId=100,.state=ATLAS_ACTOR_LIVE,
        .bound=TRUE,.binding={.objectEventId=1,.spriteId=1}};
    assert(AtlasActor_MakeSpawnKey(&s->key,gAtlasWorldSeed,x,y,species,version));
    gObjectEvents[1]=(struct ObjectEvent){.active=1,.localId=100,.spriteId=1,
        .currentCoords={x,y},.previousCoords={x,y},.facingDirection=DIR_EAST};
    gSprites[1].inUse=TRUE;gSprites[1].data[0]=1;
    sWild.brains[0]=(struct Brain){.generation=1,.temper=AR_STEADY};
    return &sWild.brains[0];
}

static void Decide(struct Brain *b)
{
    struct ObjectEvent *a=&gObjectEvents[1];
    Think(b,a,30-a->currentCoords.x,30-a->currentCoords.y,30,30);
}

static void Profiles(void)
{
    const u16 species[]={SPECIES_COMBEE,SPECIES_ODDISH,SPECIES_FOMANTIS,SPECIES_PIKACHU};
    unsigned cells=0,quiet=0,open=0;
    for (unsigned s=0;s<4;s++)
    for (unsigned version=53;version<=54;version++)
    for (unsigned phase=0;phase<=TIMES_OF_DAY_COUNT;phase++)
    for (unsigned appetite=599;appetite<=600;appetite++)
    {
        struct AtlasActorSpawnKey k;
        assert(AtlasActor_MakeSpawnKey(&k,37,10,-30,species[s],version));
        unsigned count=0;
        for(unsigned turn=0;turn<256;turn++)
        {
            bool8 pause=AtlasActivity_PauseOptional(&k,phase,appetite,turn);
            count+=pause;cells++;
            k.layer=ATLAS_LAYER_UNDERWATER;
            assert(!AtlasActivity_PauseOptional(&k,phase,appetite,turn));
            k.layer=ATLAS_LAYER_SURFACE;
        }
        bool8 intended=version==54 && appetite==599 &&
            ((s==0 && phase==TIME_NIGHT)||(s==1 && phase==TIME_DAY));
        if(intended){assert(count>128 && count<235);quiet+=count;open+=256-count;}
        else assert(!count);
    }
    // A neutral/unreviewed species and invalid identity never gain a quiet phase.
    assert(!AtlasActivity_PauseOptional(NULL,TIME_NIGHT,0,0));
    struct AtlasActorSpawnKey k={.worldSeed=37,.worldX=-1,.worldY=0,.species=SPECIES_COMBEE,.generationVersion=54};
    assert(!AtlasActivity_PauseOptional(&k,TIME_NIGHT,0,0));
    // Every actual individual retains both outcomes even when the native
    // turn advances by six scheduled decisions between idle opportunities.
    for(unsigned id=0;id<64;id++)
    {
        assert(AtlasActor_MakeSpawnKey(&k,37,id,10,SPECIES_COMBEE,54));
        for(unsigned start=0;start<6;start++)
        {
            unsigned count=0;
            for(unsigned j=0;j<128;j++)
                count+=AtlasActivity_PauseOptional(&k,TIME_NIGHT,100,(u8)(start+6*j));
            assert(count>32 && count<124);
        }
    }
    printf("PASS %u phase/profile/threshold decisions plus submersion controls; quiet=%u open=%u; 384 six-turn individual cycles\n",cells,quiet,open);
}

static void Native(void)
{
    Reset();struct Brain *b=Actor(SPECIES_COMBEE,54,10,10);
    const struct AtlasActorSpawnKey *key=&roster.slots[0].key;
    unsigned paused=0,ordinary=0;u8 quietTurn=0;
    for(unsigned turn=0;turn<256;turn++)
    {
        Reset();b=Actor(SPECIES_COMBEE,54,10,10);
        gTimeOfDay=TIME_DAY;b->turn=turn-1;sForage.actor[0].appetite=100;
        Decide(b);
        assert(b->turn==(u8)turn && b->rest==72 && b->intent.priority==INTENT_IDLE && b->intent.walk);
        struct AtlasIntent day=b->intent;
        Reset();b=Actor(SPECIES_COMBEE,54,10,10);
        gTimeOfDay=TIME_NIGHT;b->turn=turn-1;sForage.actor[0].appetite=100;
        Decide(b);
        assert(b->turn==(u8)turn && b->rest==72);
        if(AtlasActivity_PauseOptional(key,TIME_NIGHT,100,turn))
        {
            assert(!b->intent.direction && !b->intent.priority);paused++;quietTurn=turn;
        }
        else { assert(!memcmp(&day,&b->intent,sizeof(day)));ordinary++; }
        Reset();b=Actor(SPECIES_COMBEE,54,10,10);gTimeOfDay=TIME_NIGHT;
        sForage.actor[0].appetite=600;b->turn=turn-1;Decide(b);
        assert(!memcmp(&day,&b->intent,sizeof(day)) && b->rest==72);
    }
    assert(paused>128 && ordinary>21);
    // A day transition does not rewrite an in-progress ordinary rest timer.
    Reset();b=Actor(SPECIES_COMBEE,54,10,10);
    b->rest=30;gTimeOfDay=TIME_DAY;sForage.actor[0].appetite=100;Decide(b);
    assert(b->rest==30 && !b->intent.direction);
    Reset();b=Actor(SPECIES_COMBEE,54,10,10);gTimeOfDay=TIME_DAY;
    b->rest=0;Decide(b);assert(b->intent.priority==INTENT_IDLE && b->intent.walk);
    // A failed legal step retains its ordinary facing action, not a pause.
    Reset();b=Actor(SPECIES_COMBEE,54,10,10);
    gTimeOfDay=TIME_NIGHT;closed=1;b->rest=0;b->turn=quietTurn-1;Decide(b);
    assert(b->intent.priority==INTENT_IDLE && !b->intent.walk);
    // Actual fear, one-shot auditory investigation and active food remain
    // earlier decisions, regardless of the quiet-phase random draw.
    Reset();b=Actor(SPECIES_COMBEE,54,10,10);gTimeOfDay=TIME_NIGHT;
    closed=0;b->rest=0;b->turn=quietTurn-1;b->fear=36;b->sight=120;b->seenX=30;b->seenY=30;
    Decide(b);assert(b->intent.priority==INTENT_FLEE && b->intent.walk);
    Reset();b=Actor(SPECIES_COMBEE,54,10,10);gTimeOfDay=TIME_NIGHT;
    b->fear=b->sight=0;b->noise=12;b->heardX=11;b->heardY=10;b->rest=0;b->turn=quietTurn-1;
    Decide(b);assert(b->intent.priority==INTENT_ALERT && b->intent.direction==DIR_EAST && b->rest==24);
    Reset();b=Actor(SPECIES_COMBEE,54,8,10);gTimeOfDay=TIME_NIGHT;flower=1;
    b->rest=0;b->turn=quietTurn-1;sForage.actor[0].appetite=900;Decide(b);
    assert(b->intent.priority==INTENT_FORAGE && b->intent.walk);
    Reset();b=Actor(SPECIES_COMBEE,53,10,10);gTimeOfDay=TIME_NIGHT;
    for(unsigned turn=0;turn<256;turn++)
    {
        Reset();b=Actor(SPECIES_COMBEE,53,10,10);gTimeOfDay=TIME_NIGHT;
        b->rest=0;b->turn=turn-1;Decide(b);
        assert(b->intent.priority==INTENT_IDLE && b->intent.walk);
    }
    printf("PASS native optional legal decisions day256, night%u quiet/%u walk; hungry256, legacy256, phase/rest, blocked/fear/audio/food controls\n",paused,ordinary);
    // Oddish is the complementary reviewed profile. A hungry daytime
    // individual, the actual world witness, must never be delayed.
    unsigned oddPaused=0,oddWalk=0;
    for(unsigned turn=0;turn<256;turn++)
    {
        Reset();b=Actor(SPECIES_ODDISH,54,10,10);gTimeOfDay=TIME_DAY;
        b->turn=turn-1;sForage.actor[0].appetite=100;Decide(b);
        if(AtlasActivity_PauseOptional(&roster.slots[0].key,TIME_DAY,100,turn))
        { assert(!b->intent.direction);oddPaused++; }
        else { assert(b->intent.priority==INTENT_IDLE && b->intent.walk);oddWalk++; }
        assert(b->rest==72);
        for(unsigned phase=0;phase<TIMES_OF_DAY_COUNT;phase++)
        {
            Reset();b=Actor(SPECIES_ODDISH,54,10,10);gTimeOfDay=phase;
            b->turn=turn-1;sForage.actor[0].appetite=phase==TIME_DAY?600:100;Decide(b);
            assert(b->intent.priority==INTENT_IDLE && b->intent.walk && b->rest==72);
        }
    }
    assert(oddPaused>128 && oddWalk>21);
    printf("PASS native Oddish day%u quiet/%u walk, 1024 hungry/preferred/twilight normal decisions\n",oddPaused,oddWalk);
}

static void Detached(void)
{
    struct AtlasRoam pool={0};struct AtlasOrchard farm={0};struct AtlasBonds bonds={0};
    struct AtlasActorSpawnKey key;assert(AtlasActor_MakeSpawnKey(&key,37,10,10,SPECIES_COMBEE,54));
    struct AtlasTrack *t=AtlasRoam_Attach(&pool,&key,10,10);assert(t);t->live=FALSE;
    struct AtlasFarmView v={.x=10,.y=10,.layer=ATLAS_LAYER_SURFACE,.activityPhase=TIME_NIGHT,
        .clear=Clear,.flower=NoFlower,.permit=Allow};
    unsigned paused=0,moved=0;u8 quietTurn=0;
    Reset();
    for(unsigned turn=0;turn<256;turn++)
    {
        t->x=t->homeX;t->y=t->homeY;t->wait=0;t->turn=turn-1;farm.hunger[0]=101;
        AtlasEcology_Poll(&farm,&pool,t,&bonds,&v);
        assert(t->turn==(u8)turn && t->wait==130 && farm.hunger[0]==151);
        if(AtlasActivity_PauseOptional(&key,TIME_NIGHT,150,turn))
        {
            assert(t->x==10 && t->y==10);paused++;quietTurn=turn;
        }
        else {assert(Distance(t->x-10,t->y-10)==1);moved++;}
        t->x=10;t->y=10;t->wait=0;t->turn=turn-1;farm.hunger[0]=551;
        AtlasEcology_Poll(&farm,&pool,t,&bonds,&v);
        assert(Distance(t->x-10,t->y-10)==1 && farm.hunger[0]==601 && t->wait==130);
    }
    // This exact quiet draw must neither freeze a countdown nor cancel a
    // remembered reverse trail. Its actual meal rest and resource stock
    // are independent of the activity profile.
    t->x=t->homeX;t->y=t->homeY;t->turn=quietTurn-1;t->wait=51;farm.hunger[0]=101;
    AtlasEcology_Poll(&farm,&pool,t,&bonds,&v);
    assert(t->wait==1 && t->turn==(u8)(quietTurn-1) && t->x==10 && t->y==10);
    t->x=11;t->steps=1;t->trail=0;t->wait=0;farm.hunger[0]=101;
    AtlasEcology_Poll(&farm,&pool,t,&bonds,&v);
    assert(t->x==10 && t->y==10 && !t->steps && t->wait==130);
    AtlasRoam_DetachedMealRest(t);farm.hunger[0]=1;
    AtlasEcology_Poll(&farm,&pool,t,&bonds,&v);
    assert(t->mealRest && t->wait==100 && farm.hunger[0]==51);
    t->mealRest=FALSE;t->wait=0;t->turn=quietTurn-1;farm.hunger[0]=601;v.flower=AtResident;
    AtlasEcology_Poll(&farm,&pool,t,&bonds,&v);
    assert(t->mealRest && t->wait==150 && farm.hunger[0]==1 && !AtlasOrchard_Stock(&farm,10,10));
    v.flower=NoFlower;t->mealRest=FALSE;t->wait=0;t->turn=quietTurn-1;
    farm.hunger[0]=101;v.activityPhase=TIME_DAY;
    AtlasEcology_Poll(&farm,&pool,t,&bonds,&v);
    assert(Distance(t->x-10,t->y-10)==1 && t->wait==130);
    // Existing injured coarse movement remains unchanged; a quiet
    // profile cannot preempt actual withdrawal/recovery permissions.
    t->x=10;t->y=10;t->wait=0;t->turn=quietTurn-1;farm.hunger[0]=101;v.activityPhase=TIME_NIGHT;
    assert(AtlasDuel_Hit(&key,ATLAS_FIELD_MAX_HP-ATLAS_FIELD_INJURY));
    AtlasEcology_Poll(&farm,&pool,t,&bonds,&v);
    assert(Distance(t->x-10,t->y-10)==1 && t->wait==130);
    printf("PASS detached night%u quiet/%u roam with normal elapsed/turn, hunger crossing256, retained trail/meal/stock, actual phase transition and injury control\n",paused,moved);
}

int main(void){Profiles();Native();Detached();return 0;}
