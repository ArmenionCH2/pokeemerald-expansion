// Production three-slot field scheduling, real duel/relations/wounds, mock native
// terrain and actors. Deliberately controlled occupancy changes are not gameplay.
#include "behavior_fixture.h"
_Static_assert(ATLAS_ACTOR_ROSTER_CAPACITY==3 && ENCOUNTERS==1,"production encounter budget");
#define D sDuel[0]
#define OWNER 0
#define VISITOR 1
static struct ObjectEvent *Actor(unsigned i){return &gObjectEvents[i+1];}
static void Bind(unsigned i,u16 species,int x,int y,u8 face)
{
    unsigned n=i+1;
    roster.slots[i]=(struct AtlasActorAdmissionSlot){.generation=n,.state=ATLAS_ACTOR_LIVE,.localId=100+i,
        .bound=TRUE,.binding={.objectEventId=n,.spriteId=n}};
    assert(AtlasActor_MakeSpawnKey(&roster.slots[i].key,17,x,y,species,34));
    *Actor(i)=(struct ObjectEvent){.active=1,.localId=100+i,.spriteId=n,.currentCoords={x,y},
        .previousCoords={x,y},.facingDirection=face};
    gSprites[n].inUse=1;gSprites[n].data[0]=n;
    sWild.brains[i]=(struct Brain){.generation=n,.temper=AR_BOLD,.rest=240};
}
static void Reset(void)
{
    memset(gObjectEvents,0,sizeof gObjectEvents);memset(gSprites,0,sizeof gSprites);
    memset(&roster,0,sizeof roster);memset(&sWild,0,sizeof sWild);memset(&sForage,0,sizeof sForage);
    memset(sDuel,0,sizeof sDuel);memset(sRetreat,0,sizeof sRetreat);memset(sGroup,0,sizeof sGroup);
    memset(sRivalry,0,sizeof sRivalry);memset(&sCalls,0,sizeof sCalls);memset(emote,0,sizeof emote);
    AtlasRelations_Reset(&sRelations);AtlasDuel_Reset();AtlasBehavior_ResetFarm();
    gAtlasWorldSeed=sForage.seed=17;openField=1;closed=locked=waterColumn=wall=flower=0;
    submerged=FALSE;sInTick=sPublished=FALSE;
    gObjectEvents[0]=(struct ObjectEvent){.active=1,.isPlayer=1,.currentCoords={25,10},.previousCoords={25,10}};
    longitude=25;
    Bind(OWNER,SPECIES_POOCHYENA,10,10,DIR_EAST);
    Bind(VISITOR,SPECIES_ZIGZAGOON,12,10,DIR_WEST);
    Bind(2,SPECIES_MARILL,9,15,DIR_NORTH);
}
static unsigned hp(unsigned i){return AtlasDuel_Health(&roster.slots[i].key).hp;}
static void Tick(unsigned count){while(count--)AtlasBehavior_Tick(&roster,longitude,10,NULL,NULL);}
static void Notice(void)
{
    Tick(1);
    assert(D.kind==ENCOUNTER_BOUNDARY && D.notice==NOTICE_OPEN && !D.active && !AtlasField_Encounter(OWNER));
    assert(emote[OWNER]==1+FOLLOWER_EMOTION_ANGRY && emote[VISITOR]==1+FOLLOWER_EMOTION_SURPRISE);
    assert(hp(OWNER)==12 && hp(VISITOR)==12 && !sForage.active);
}
static void Inward(void)
{
    struct ObjectEvent *v=Actor(VISITOR);
    v->previousCoords=v->currentCoords;v->currentCoords.x=11;
}
static void Start(void)
{
    Reset();Notice();Tick(10);Inward();
    Tick(1);assert(!D.active); // never attack in the very frame the notice was given
    Tick(1);assert(D.active && D.kind==ENCOUNTER_BOUNDARY && D.elapsed==1 && D.action[0].phase==DUEL_WARNING);
    assert(!FoodCombat() && D.pair[0].slot==OWNER && D.pair[1].slot==VISITOR && !D.support.active);
}
int main(void)
{
    // No player trigger or invisible neighbours: neither proximity, old social
    // warnings, friendship, mixed-species associates, noise nor hunger starts a fight.
    for(unsigned condition=0;condition<12;condition++)
    {
        Reset();
        switch(condition)
        {
        case 0:Actor(OWNER)->facingDirection=DIR_WEST;break;
        case 1:Actor(VISITOR)->facingDirection=DIR_EAST;break;
        case 2:wall=1;break;
        case 3:sRelations.dense[VISITOR][OWNER].calm=FAMILIAR;break;
        case 4:sWild.brains[OWNER].temper=AR_STEADY;roster.slots[OWNER].key.worldX=9;break;
        case 5:sForage.actor[OWNER].appetite=BERRY_HUNGRY;flower=1;break; // a perceived environmental meal wins
        case 6:roster.slots[OWNER].key.worldX=1;break; // away from home
        case 7:roster.slots[VISITOR].key.layer=ATLAS_LAYER_UNDERWATER;break;
        case 8:gObjectEvents[0].currentCoords.x=11;longitude=11;break; // player is cover, never target
        case 9:roster.slots[0].key.species=SPECIES_PYROAR;roster.slots[1].key.species=SPECIES_LITLEO;break;
        case 10:sWild.brains[OWNER].fear=12;break;
        case 11:sRelations.dense[OWNER][VISITOR].wary=MEMORY_TURNS;break;
        }
        Tick(1);assert(!D.notice && !D.active && hp(0)==12 && hp(1)==12);
    }
    Reset();sForage.actor[OWNER].appetite=BERRY_HUNGRY;Notice(); // no food stimulus: hunger is not an AI lock
    // Remaining still is no escalation. A cautious visitor can take one
    // unoccupied native step away; a cornered one is never punished.
    Reset();Notice();Tick(160);assert(!D.active && hp(VISITOR)==12);
    Reset();sWild.brains[VISITOR].temper=AR_TIMID;Notice();Tick(4);
    assert(!D.active && D.notice==NOTICE_SPENT && sWild.brains[VISITOR].intent.priority==INTENT_FLEE);
    u8 action=0;assert(AtlasBehavior_Action(Actor(VISITOR),&action) && action>=8);
    assert(!sForage.actor[VISITOR].avoid && !sRetreat[VISITOR].remaining);
    // Personalities change the evidence threshold, not the list of actions.
    // The steady owner is standing on its doorstep. The timid visitor is
    // one legal step away from *its own* home; it can finish that movement.
    Reset();sWild.brains[OWNER].temper=AR_STEADY;sWild.brains[VISITOR].temper=AR_TIMID;
    roster.slots[VISITOR].key.worldX=11;Notice();Tick(4);
    assert(sWild.brains[VISITOR].intent.walk && sWild.brains[VISITOR].intent.direction==DIR_WEST);
    Inward();Tick(8);assert(D.active && D.action[0].phase==DUEL_WARNING);
    Reset();sWild.brains[VISITOR].temper=AR_TIMID;closed=1;Notice();Inward();Tick(80);
    assert(!D.active && hp(VISITOR)==12);
    // Single real slot: active food wins and a pending boundary warning is
    // pre-emptible, not a second reservation. Non-food never refreshes berries.
    Reset();Notice();flower=1;sForage.active=1;sForage.x=11;sForage.y=10;sForage.idle=240;
    assert(FreeEncounter(TRUE)==0 && StartEncounter(0,ENCOUNTER_FOOD,0,1,11,10));Tick(1);
    assert(FoodCombat() && sForage.actor[0].interest && FreeEncounter(FALSE)==ENCOUNTERS);
    assert(AtlasField_Wary(OWNER,VISITOR));EndEncounter(&D);sForage.active=0;
    sForage.actor[0].interest=sForage.actor[1].interest=0;
    assert(!ChallengeRival(OWNER,Actor(OWNER),longitude,10)); // another context did not erase warning memory
    // Breaking contact before escalation consumes the warning, including new
    // slot generations, unseen turns, a blocked line, or retreat outside home.
    for(unsigned failure=0;failure<5;failure++)
    {
        Reset();Notice();
        if(failure==0)Actor(1)->facingDirection=DIR_EAST;
        if(failure==1)wall=1;
        if(failure==2)Actor(1)->currentCoords.x=15;
        if(failure==3){roster.slots[1].generation++;sWild.brains[1].generation++;}
        if(failure==4)sWild.brains[0].fear=36;
        Tick(1);Inward();wall=0;Actor(1)->facingDirection=DIR_WEST;Tick(60);
        assert(!D.active && hp(0)==12 && hp(1)==12);
    }
    // Existing combat plans/animates and commits its own actions. No move on
    // warning, no help recruitment or artificial trust/food/injury on bystanders.
    Start();unsigned wind=0,recovery=0;
    for(unsigned t=0;t<175 && D.active;t++)
    {
        Tick(1);wind+=D.action[0].phase==DUEL_WINDUP;recovery+=D.action[0].phase==DUEL_RECOVERY;
        assert(!D.support.active && !sForage.actor[0].interest && !sForage.actor[1].interest && hp(2)==12);
    }
    printf("boundary timeline: windup=%u recovery=%u HP=%u/%u bystander=%u elapsed=%u\n",wind,recovery,hp(0),hp(1),hp(2),D.elapsed);
    assert(wind && recovery && hp(VISITOR)<12 && hp(2)==12);
    Tick(200);assert(!D.active && D.notice!=NOTICE_OPEN && !sForage.regroup);
    // Second life/time receipt: intervention and invalidation unwind ordinary
    // intents/offsets and do not drop an unrelated patch or reset its timers.
    Start();sForage.active=1;sForage.x=11;sForage.y=10;sForage.wait=78;flower=1;
    assert(AtlasDuel_Intervene(10,10) && sForage.active && sForage.wait==78 && !sForage.regroup);
    assert(!AtlasField_Encounter(OWNER) && sWild.brains[OWNER].rest==60);
    Start();Tick(63);assert(D.active);Actor(1)->currentCoords.x=15;Tick(1);
    assert(!D.active && hp(VISITOR)==12 && !gSprites[1].x2 && !gSprites[2].x2);
    Start();Tick(67);assert(D.active && D.action[0].phase==DUEL_WINDUP);wall=1;Tick(1);
    assert(!D.active && hp(OWNER)==12 && hp(VISITOR)==12 && hp(2)==12);
    Start();assert(AtlasDuel_Hit(&roster.slots[VISITOR].key,6));Tick(1);
    assert(!D.active && hp(OWNER)==12 && hp(VISITOR)==6);
    Start();sWild.brains[VISITOR].fear=24;Tick(1);assert(!D.active && hp(0)==12);
    Start();roster.slots[1].generation++;Tick(1);assert(!D.active && hp(0)==12);
    puts("PASS production single encounter: perception, warning, yield, inward move, native move phases, de-escalation, reuse and food isolation");
}
