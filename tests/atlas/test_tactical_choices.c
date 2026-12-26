// Source-backed tactical decisions with exactly three ordinary actor slots.
// Native animation/coordinates remain the emulator's separate responsibility.
#include "behavior_fixture.h"
#define D sDuel[0]
static void setup(u16 aSpecies,u16 bSpecies,unsigned gap,unsigned temper)
{
    memset(gObjectEvents,0,sizeof gObjectEvents);memset(gSprites,0,sizeof gSprites);
    memset(&roster,0,sizeof roster);memset(&sWild,0,sizeof sWild);
    memset(sDuel,0,sizeof sDuel);memset(&sForage,0,sizeof sForage);
    memset(sRetreat,0,sizeof sRetreat);memset(&sCalls,0,sizeof sCalls);
    AtlasRelations_Reset(&sRelations);AtlasDuel_Reset();AtlasBehavior_ResetFarm();
    gAtlasWorldSeed=sForage.seed=17;openField=1;closed=locked=wall=flower=waterColumn=0;
    longitude=25;gObjectEvents[0]=(struct ObjectEvent){.active=1,.isPlayer=1,.currentCoords={25,10}};
    for(unsigned i=0;i<3;i++)
    {
        unsigned n=i+1; int x=i==0?10:i==1?10+(int)gap:17,y=i==2?14:10;
        roster.slots[i]=(struct AtlasActorAdmissionSlot){.generation=n,.state=ATLAS_ACTOR_LIVE,.localId=100+i,
            .bound=TRUE,.binding={.objectEventId=n,.spriteId=n}};
        assert(AtlasActor_MakeSpawnKey(&roster.slots[i].key,17,x,y,i==0?aSpecies:i==1?bSpecies:SPECIES_ZIGZAGOON,34));
        gObjectEvents[n]=(struct ObjectEvent){.active=1,.localId=100+(int)i,.spriteId=n,.currentCoords={x,y},
                         .previousCoords={x,y},.facingDirection=i==0?DIR_EAST:DIR_WEST};
        gSprites[n].inUse=1;gSprites[n].data[0]=n;
        sWild.brains[i]=(struct Brain){.generation=n,.temper=i==1?temper:AR_STEADY,.rest=240};
    }
    AtlasCombat_BeginContext(&D,ENCOUNTER_BOUNDARY,0,1,10,10);
    assert(D.active);
}
static bool plan(unsigned k)
{
    struct ObjectEvent *actors[]={&gObjectEvents[1],&gObjectEvents[2]};
    return PlanAttack(&D,&roster,actors,k);
}
static void tick(void){assert(AtlasCombat_TickAt(&D,&roster,10,10));}
static void direct(unsigned lead,unsigned remaining)
{
    D.action[0]=(struct AtlasAction){.phase=DUEL_WINDUP,.move=FIELD_ROCK_THROW,
                .aimX=2,.aimY=lead?1:0,.lead=lead,.remaining=remaining};
    D.action[1].remaining=150;
}
int main(void)
{
    // Every candidate is bounded to four steps from the dispute. Only an
    // available move in a cardinal lane can attack; all actors can tackle.
    unsigned n=0;
    for(unsigned style=0;style<=STYLE_ROCK;style++)
        for(int x=-5;x<=5;x++)for(int y=-5;y<=5;y++,n++)
        {
            int d=Distance(x,y);
            assert(AtlasTactics_InReach(style,x,y)==((!x||!y)&&d>=1&&d<=(style==STYLE_CLOSE?1:3)));
            if(style==STYLE_CLOSE || d==1)assert(AtlasTactics_Attack(style,d)==FIELD_TACKLE);
        }
    const unsigned gaps[]={2,3};
    for(unsigned j=0;j<2;j++)
    {
        // Same individual holds both ends of its useful band, instead of
        // spending time moving inward whilst its existing shot would reach.
        setup(SPECIES_GEODUDE,SPECIES_ZIGZAGOON,gaps[j],AR_STEADY);
        assert(plan(0)&&D.action[0].phase==DUEL_WINDUP&&D.action[0].move==FIELD_ROCK_THROW);
        assert(!sWild.brains[0].intent.walk && !D.action[0].steps);
        assert(plan(1)&&D.action[1].phase==DUEL_POSITION&&sWild.brains[1].intent.direction==DIR_WEST);
    }
    // Same shooter and coordinates. A new inward step (not stale previous
    // coordinates) changes its plan. Neither endpoint nor bystander gets hit.
    setup(SPECIES_GEODUDE,SPECIES_ZIGZAGOON,2,AR_STEADY);
    gObjectEvents[2].previousCoords.x++;
    assert(plan(0)&&D.action[0].phase==DUEL_WINDUP);
    setup(SPECIES_GEODUDE,SPECIES_ZIGZAGOON,2,AR_STEADY);
    gObjectEvents[2].previousCoords.x++;gObjectEvents[2].singleMovementActive=1;
    assert(plan(0)&&D.action[0].phase==DUEL_POSITION&&sWild.brains[0].intent.direction==DIR_WEST);
    setup(SPECIES_GEODUDE,SPECIES_ZIGZAGOON,2,AR_STEADY);
    assert(AtlasDuel_Hit(&roster.slots[0].key,3));
    assert(plan(0)&&D.action[0].phase==DUEL_POSITION&&sWild.brains[0].intent.direction==DIR_WEST);
    setup(SPECIES_GEODUDE,SPECIES_ZIGZAGOON,2,AR_STEADY);
    D.action[1]=(struct AtlasAction){.phase=DUEL_RECOVERY,.missed=1,.remaining=20};
    assert(AtlasDuel_Hit(&roster.slots[0].key,3));
    assert(plan(0)&&D.action[0].phase==DUEL_WINDUP&&D.action[0].remaining==40);
    // The readout is the observable marked square, not future dodge intent.
    // A cautious actor outside the ring doesn't walk into a predicted shot.
    setup(SPECIES_GEODUDE,SPECIES_ZIGZAGOON,2,AR_STEADY);direct(DIR_SOUTH,35);
    tick();assert(!D.dodgeCooldown[1]);for(int t=0;t<34;t++)tick();
    assert(D.action[0].missed&&AtlasDuel_Health(&roster.slots[1].key).hp==12);
    setup(SPECIES_GEODUDE,SPECIES_ZIGZAGOON,2,AR_STEADY);direct(0,35);
    tick();assert(D.dodgeCooldown[1]&&sWild.brains[1].intent.priority==INTENT_EVADE);
    u8 dir=sWild.brains[1].intent.direction;assert(dir==DIR_NORTH||dir==DIR_SOUTH);
    gObjectEvents[2].currentCoords.y+=sY[dir];for(int t=0;t<34;t++)tick();
    assert(D.action[0].missed&&AtlasDuel_Health(&roster.slots[1].key).hp==12);
    // Slower defenders have a later cue. They may miss it due to native
    // movement or facing. No perfect second read on the very next tick.
    setup(SPECIES_GEODUDE,SPECIES_GEODUDE,2,AR_STEADY);direct(0,35);
    for(int t=0;t<5;t++){tick();}assert(!D.dodgeCooldown[1]);
    gObjectEvents[2].facingDirection=DIR_EAST;tick();assert(!D.dodgeCooldown[1]);
    gObjectEvents[2].facingDirection=DIR_WEST;tick();assert(!D.dodgeCooldown[1]);
    setup(SPECIES_GEODUDE,SPECIES_GEODUDE,2,AR_STEADY);direct(0,30);
    tick();assert(D.dodgeCooldown[1]);
    setup(SPECIES_GEODUDE,SPECIES_ZIGZAGOON,2,AR_STEADY);direct(0,35);
    D.action[1]=(struct AtlasAction){.phase=DUEL_WINDUP,.remaining=22,.move=FIELD_ROCK_THROW,.aimX=-2};
    tick();assert(!D.dodgeCooldown[1] && D.action[1].phase==DUEL_WINDUP);
    setup(SPECIES_GEODUDE,SPECIES_ZIGZAGOON,2,AR_STEADY);direct(0,35);
    closed=1;tick();assert(!D.dodgeCooldown[1]);closed=0;
    gObjectEvents[3].currentCoords.x=11;gObjectEvents[3].currentCoords.y=10;
    assert(!AtlasCombat_TickAt(&D,&roster,10,10)&&AtlasDuel_Health(&roster.slots[2].key).hp==12);
    AtlasCombat_End(&D);assert(!D.active);assert(!AtlasCombat_TickAt(&D,&roster,10,10));
    // A voluntary territorial yield must actually walk away. It deliberately
    // sets no food avoidance flag and does not need a pretend berry patch.
    setup(SPECIES_GEODUDE,SPECIES_ZIGZAGOON,2,AR_STEADY);
    assert(AtlasDuel_Hit(&roster.slots[0].key,4));
    assert(!plan(0) && sRetreat[0].remaining && !sForage.actor[0].avoid);
    AtlasCombat_End(&D);unsigned moved=0;
    for(unsigned n=0;n<48;n++){
        AtlasBehavior_Tick(&roster,longitude,10,NULL,NULL);
        if(sWild.brains[0].intent.priority==INTENT_FLEE)
        {assert(sWild.brains[0].intent.walk && sWild.brains[0].intent.direction==DIR_WEST);moved++;}
    }
    assert(moved && !D.active && !sForage.active && !sForage.actor[0].avoid);
    printf("PASS %u move-reach layouts; holding, approach, visible pressure, counter, lead refusal, real miss, slow/missed cue, recovery, blocked ally lane and disengagement\n",n);
    return 0;
}
