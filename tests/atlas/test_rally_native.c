#include "behavior_fixture.h"

static void Bind(unsigned i,u16 species,int x,int y,u8 face,u8 layer)
{
    unsigned n=i+1;
    struct AtlasActorSpawnKey k;
    assert(AtlasActor_MakeSpawnKeyLayer(&k,17,x,y,species,34,layer));
    roster.slots[i]=(struct AtlasActorAdmissionSlot){.key=k,.generation=n,.state=ATLAS_ACTOR_LIVE,
        .localId=100+i,.bound=TRUE,.binding={.objectEventId=n,.spriteId=n}};
    gObjectEvents[n]=(struct ObjectEvent){.active=1,.localId=100+i,.spriteId=n,
        .currentCoords={x,y},.previousCoords={x,y},.facingDirection=face};
    gSprites[n].inUse=1;gSprites[n].data[0]=n;
    sWild.brains[i].generation=n;
}

static void Reset(void)
{
    memset(&roster,0,sizeof roster);memset(gObjectEvents,0,sizeof gObjectEvents);memset(gSprites,0,sizeof gSprites);
    memset(&sWild,0,sizeof sWild);memset(&sForage,0,sizeof sForage);memset(sGroup,0,sizeof sGroup);memset(sRivalry,0,sizeof sRivalry);
    AtlasRelations_Reset(&sRelations);memset(&sCalls,0,sizeof sCalls);memset(&sRetreat,0,sizeof sRetreat);
    memset(sDuel,0,sizeof sDuel);memset(emote,0,sizeof emote);AtlasBehavior_ResetFarm();AtlasDuel_Reset();
    gAtlasWorldSeed=17;sForage.seed=17;wall=closed=locked=flower=landCover=waterColumn=submerged=0;
    sInTick=sPublished=FALSE;
    openField=1;longitude=25;
    gObjectEvents[0]=(struct ObjectEvent){.active=1,.isPlayer=1,.currentCoords={25,25}};
    Bind(0,SPECIES_POLITOED,10,10,DIR_SOUTH,ATLAS_LAYER_SURFACE);
    Bind(1,SPECIES_POLIWHIRL,10,13,DIR_NORTH,ATLAS_LAYER_SURFACE);
    Bind(2,SPECIES_POLIWAG,15,15,DIR_EAST,ATLAS_LAYER_SURFACE);
}
static void Earn(void)
{
    for(unsigned n=0;n<FAMILIAR;n++)
    {
        ObservePeers(0,&gObjectEvents[1]);ObservePeers(1,&gObjectEvents[2]);
    }
    assert(AtlasField_Calm(0,1)==FAMILIAR && AtlasField_Calm(1,0)==FAMILIAR);
}
static void ThinkSlot(unsigned i)
{
    struct ObjectEvent *a=&gObjectEvents[i+1];
    const struct ObjectEvent *p=&gObjectEvents[0];
    Think(&sWild.brains[i],a,p->currentCoords.x-a->currentCoords.x,
          p->currentCoords.y-a->currentCoords.y,25,25);
}
static void Emit(void)
{
    sWild.brains[0].turn=ATLAS_RALLY_DECISIONS-1;
    ThinkSlot(0);
}
static unsigned Remaining(void)
{
    return AtlasCalls_Peek(&sCalls,AtlasField_Voice(0),AtlasField_Voice(1),ATLAS_CALL_RALLY);
}
static void Ready(void)
{
    Reset();Earn();
    gObjectEvents[2].facingDirection=DIR_EAST; // hears the caller without seeing it
}
static void Valid(void){Ready();Emit();assert(Remaining()==ATLAS_RALLY_TICKS);}

int main(void)
{
    Reset();Emit();assert(!Remaining());
    Reset();
    for(unsigned n=0;n<FAMILIAR;n++)ObservePeers(0,&gObjectEvents[1]);
    assert(AtlasField_Calm(0,1)==FAMILIAR && !AtlasField_Calm(1,0));
    Emit();assert(!Remaining());
    Ready();AtlasField_CallPeers(0,ATLAS_CALL_RALLY,ATLAS_RALLY_TICKS);assert(!Remaining());
    // No automatic gathering by Poliwag or the reverse evolutionary role.
    Ready();roster.slots[1].key.species=SPECIES_POLIWAG;Emit();assert(!Remaining());
    Ready();roster.slots[0].key.species=SPECIES_POLIWHIRL;roster.slots[1].key.species=SPECIES_POLITOED;Emit();assert(!Remaining());
    Ready();roster.slots[1].key.species=SPECIES_PYROAR;Emit();assert(!Remaining());
    Ready();gObjectEvents[1].facingDirection=DIR_NORTH;Emit();assert(!Remaining());
    Ready();gObjectEvents[2].currentCoords.x=12;wall=1;Emit();assert(!Remaining());
    Ready();waterColumn=10;Emit();assert(!Remaining());
    Ready();gObjectEvents[2].currentCoords.y=12;Emit();assert(!Remaining());
    Ready();gObjectEvents[2].currentCoords.y=15;Emit();assert(Remaining()==ATLAS_RALLY_TICKS);
    Ready();gObjectEvents[2].currentCoords.y=16;Emit();assert(!Remaining());
    // Cadence is based on scheduled decisions; neither a premature decision
    // nor an active broadcast may replenish its lifetime or audience.
    Ready();sWild.brains[0].turn=2;ThinkSlot(0);assert(!Remaining());
    Valid();AtlasCalls_Tick(&sCalls);Emit();assert(Remaining()==ATLAS_RALLY_TICKS-1);
    AtlasCalls_Cancel(&sCalls,AtlasField_Voice(0),ATLAS_CALL_RALLY);
    sWild.brains[0].turn=8;ThinkSlot(0);assert(!Remaining());

    // Emission gates both actors' real ownership, health and safety.
    for(unsigned i=0;i<2;i++)
    {
        Ready();sRelations.dense[i][i^1].wary=MEMORY_TURNS;Emit();assert(!Remaining());
        Ready();sWild.brains[i].fear=36;Emit();assert(!Remaining());
        Ready();sWild.brains[i].noise=36;Emit();assert(!Remaining());
        Ready();sForage.actor[i].interest=12;Emit();assert(!Remaining());
        Ready();sForage.actor[i].avoid=12;Emit();assert(!Remaining());
        Ready();sRetreat[i].remaining=60;Emit();assert(!Remaining());
        Ready();assert(StartEncounter(0,ENCOUNTER_FOOD,i,2,10,10));Emit();assert(!Remaining());
        Ready();gObjectEvents[i+1].singleMovementActive=TRUE;Emit();assert(!Remaining());
        Ready();gObjectEvents[i+1].heldMovementActive=TRUE;Emit();assert(!Remaining());
        Ready();gObjectEvents[i+1].frozen=TRUE;Emit();assert(!Remaining());
        Ready();roster.slots[i].generation++;Emit();assert(!Remaining());
        Ready();assert(AtlasDuel_Hit(&roster.slots[i].key,ATLAS_FIELD_MAX_HP-ATLAS_FIELD_INJURY));Emit();assert(!Remaining());
        Ready();roster.slots[i].key.layer=ATLAS_LAYER_UNDERWATER;Emit();assert(!Remaining());
    }
    Ready();sForage.regroup=60;Emit();assert(!Remaining());
    Ready();sRivalry[1]=(struct RivalryReceipt){.ownerGeneration=sWild.brains[1].generation,.mode=ATLAS_RIVALRY_FLEE};Emit();assert(!Remaining());
    Ready();gObjectEvents[0].currentCoords.x=10;gObjectEvents[0].currentCoords.y=11;Emit();assert(!Remaining());

    // A real Think/Action pipeline consumes once, with stationary attention
    // and no shared coordinates, forced walking, rebroadcast, or new memory.
    Valid();
    const struct Relation a=*AtlasRelations_Read(&sRelations,0,1),b=*AtlasRelations_Read(&sRelations,1,0);
    unsigned callerHp=AtlasDuel_Health(&roster.slots[0].key).hp,listenerHp=AtlasDuel_Health(&roster.slots[1].key).hp;
    ThinkSlot(1);
    assert(sWild.brains[1].intent.direction==DIR_NORTH && !sWild.brains[1].intent.walk
        && sWild.brains[1].intent.priority==INTENT_ALERT && !sWild.brains[1].intent.source);
    assert(!sWild.brains[1].fear && !sWild.brains[1].sight && !sWild.brains[1].noise
        && !sWild.brains[1].seenX && !sWild.brains[1].seenY
        && !sWild.brains[1].heardX && !sWild.brains[1].heardY);
    assert(!sGroup[1].state && !sRivalry[1].mode && !Remaining());
    assert(!AtlasCalls_Peek(&sCalls,AtlasField_Voice(1),AtlasField_Voice(0),ATLAS_CALL_RALLY));
    u8 action=0;assert(AtlasBehavior_Action(&gObjectEvents[2],&action) && action==DIR_NORTH);
    assert(!HearRally(1,&gObjectEvents[2]) && !memcmp(&a,AtlasRelations_Read(&sRelations,0,1),sizeof a)
        && !memcmp(&b,AtlasRelations_Read(&sRelations,1,0),sizeof b));
    assert(gObjectEvents[2].currentCoords.x==10 && gObjectEvents[2].currentCoords.y==13);
    assert(!sForage.actor[0].appetite && !sForage.actor[1].appetite
        && AtlasDuel_Health(&roster.slots[0].key).hp==callerHp
        && AtlasDuel_Health(&roster.slots[1].key).hp==listenerHp);

    // An already-facing recipient acknowledges without wasting its turn.
    // It may freely use its normal group decision; the call does not make
    // an intent or movement command by itself.
    Valid();gObjectEvents[2].facingDirection=DIR_NORTH;
    assert(!HearRally(1,&gObjectEvents[2]) && !Remaining());
    assert(!sWild.brains[1].intent.direction && !sWild.brains[1].intent.walk && !sGroup[1].state);
    Valid();gObjectEvents[2].facingDirection=DIR_NORTH;sWild.brains[1].turn=1;
    ThinkSlot(1);
    assert(!Remaining() && sGroup[1].state==1 && sWild.brains[1].intent.walk
        && sWild.brains[1].intent.source==INTENT_SOURCE_GROUP);
    // Native food and danger decisions take precedence over gathering.
    Valid();flower=1;sForage.actor[1].appetite=1200;ThinkSlot(1);
    assert(sForage.actor[1].interest && sWild.brains[1].intent.priority==INTENT_FORAGE
        && Remaining()==ATLAS_RALLY_TICKS);
    Valid();sWild.brains[1].noise=36;sWild.brains[1].heardX=8;sWild.brains[1].heardY=13;
    ThinkSlot(1);assert(Remaining()==ATLAS_RALLY_TICKS);
    Valid();sWild.brains[1].fear=36;sWild.brains[1].sight=120;
    sWild.brains[1].seenX=12;sWild.brains[1].seenY=13;
    ThinkSlot(1);assert(sWild.brains[1].intent.priority==INTENT_FLEE && Remaining()==ATLAS_RALLY_TICKS);
    // Current conditions can invalidate a once-addressed rally. A temporarily
    // busy listener does not acknowledge until eligible, and cannot rearm it.
    Valid();sForage.actor[1].interest=12;assert(!HearRally(1,&gObjectEvents[2]) && Remaining()==ATLAS_RALLY_TICKS);
    sForage.actor[1].interest=0;assert(HearRally(1,&gObjectEvents[2]) && !Remaining());
    Valid();gObjectEvents[2].currentCoords.y=16;assert(!HearRally(1,&gObjectEvents[2]));
    Valid();sRelations.dense[0][1].calm=FAMILIAR-1;assert(!HearRally(1,&gObjectEvents[2]));
    Valid();sRelations.dense[0][1].wary=MEMORY_TURNS;assert(!HearRally(1,&gObjectEvents[2]));
    Valid();roster.slots[0].generation++;assert(!HearRally(1,&gObjectEvents[2]));
    Valid();roster.slots[1].generation++;assert(!HearRally(1,&gObjectEvents[2]));
    Valid();roster.slots[1].key.layer=ATLAS_LAYER_UNDERWATER;assert(!HearRally(1,&gObjectEvents[2]));
    Valid();assert(AtlasDuel_Hit(&roster.slots[0].key,ATLAS_FIELD_MAX_HP-ATLAS_FIELD_INJURY));assert(!HearRally(1,&gObjectEvents[2]));
    Valid();assert(AtlasDuel_Hit(&roster.slots[1].key,ATLAS_FIELD_MAX_HP-ATLAS_FIELD_INJURY));assert(!HearRally(1,&gObjectEvents[2]));
    Valid();gObjectEvents[0].currentCoords.x=12;gObjectEvents[0].currentCoords.y=13;ThinkSlot(1);
    assert(Remaining()==ATLAS_RALLY_TICKS); // direct nearby player awareness wins
    Valid();for(unsigned t=0;t<ATLAS_RALLY_TICKS;t++)AtlasCalls_Tick(&sCalls);
    assert(!HearRally(1,&gObjectEvents[2]) && !Remaining());
    Valid();AtlasBehavior_LeaveLayer(NULL);assert(!Remaining());
    puts("Rally: local visible caller with earned mutual familiarity, bounded cadence, advisory nonwalking native attention, priority, ownership, safety and expiry passed");
}
