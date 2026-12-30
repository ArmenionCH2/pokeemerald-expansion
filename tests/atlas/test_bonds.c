#include "behavior_fixture.h"

static struct AtlasBonds history;
static u8 residents[ATLAS_ACTOR_ROSTER_CAPACITY];

static void Bind(unsigned slot, u8 id, int x, unsigned direction)
{
    unsigned obj=slot+1;
    struct AtlasActorAdmissionSlot *entry=&roster.slots[slot];
    residents[slot]=id;
    entry->generation++;
    entry->state=id ? ATLAS_ACTOR_LIVE : ATLAS_ACTOR_EMPTY;
    entry->localId=100+slot;
    entry->bound=!!id;
    entry->binding=(struct AtlasActorNativeBinding){.objectEventId=obj,.spriteId=obj};
    if (id) assert(AtlasActor_MakeSpawnKey(&entry->key,0,id,10,SPECIES_ZIGZAGOON,34));
    gObjectEvents[obj]=(struct ObjectEvent){.active=!!id,.localId=100+slot,.spriteId=obj,
        .currentCoords={x,10},.facingDirection=direction,.frozen=1};
    gSprites[obj].inUse=!!id;
    gSprites[obj].data[0]=obj;
}

static void Tick(unsigned ticks)
{
    while (ticks--) AtlasBehavior_Tick(&roster,longitude,10,&history,residents);
}

int main(void)
{
    longitude=26;
    gObjectEvents[0].currentCoords.x=26;
    gObjectEvents[0].currentCoords.y=10;
    Bind(0,42,10,DIR_EAST);
    Bind(1,50,12,DIR_WEST);
    Tick(1);
    // Earn recognition using actual visibility, then leave before greeting.
    gObjectEvents[1].frozen=gObjectEvents[2].frozen=0;
    for (unsigned n=0;n<FAMILIAR;n++) ObservePeers(0,&gObjectEvents[1]);
    assert(sRelations.dense[0][1].greet);
    sRelations.dense[1][0].wary=30;
    Bind(0,0,0,0);
    Bind(1,0,0,0);
    Tick(1);
    assert(!AtlasField_Calm(0,1));
    Tick(REUNION_TURNS*12);
    Bind(1,42,10,DIR_EAST);
    Bind(2,50,12,DIR_WEST);
    Tick(1);
    assert(AtlasField_Calm(1,2)==FAMILIAR && !sRelations.dense[1][2].greet);
    assert(sRelations.dense[1][2].away==REUNION_TURNS);
    assert(sRelations.dense[1][2].separated);
    assert(sRelations.dense[2][1].wary==30-REUNION_TURNS);
    gObjectEvents[2].frozen=gObjectEvents[3].frozen=0;
    ObservePeers(1,&gObjectEvents[2]);
    assert(sRelations.dense[1][2].greet && !sRelations.dense[1][2].separated);
    // A genuine calm sighting while detached starts a new missed-sight
    // episode, not a stale greeting when a native slot becomes available.
    struct AtlasBonds remote = {0};
    remote.entries[0]=(struct AtlasBond){42,50,{.calm=FAMILIAR,.away=REUNION_TURNS,.separated=TRUE}};
    AtlasBonds_Observe(&remote,42,50);
    assert(remote.entries[0].memory.calm==FAMILIAR && !remote.entries[0].memory.away
       && !remote.entries[0].memory.separated && !remote.entries[0].memory.greet);
    assert(PeerAction(&sWild.brains[1],&gObjectEvents[2],FALSE));
    assert(emote[1]==FOLLOWER_EMOTION_MUSIC+1);
    assert(!sRelations.dense[1][2].greet);
    AtlasField_CallPeers(2,ATLAS_CALL_ALARM,36);
    assert(AtlasCalls_Receive(&sCalls,AtlasField_Voice(2),AtlasField_Voice(1),ATLAS_CALL_ALARM)==36);
    // Simultaneous slot swaps retain direction.
    Bind(1,50,12,DIR_WEST);
    Bind(2,42,10,DIR_EAST);
    Tick(1);
    assert(AtlasField_Calm(2,1)==FAMILIAR && !AtlasField_Calm(1,2));
    Bind(1,0,0,0);
    Tick(1);
    AtlasBonds_Evict(&history,50);
    Bind(1,50,12,DIR_WEST);
    Tick(1);
    assert(!AtlasField_Calm(2,1) && !sRelations.dense[1][2].wary);
    sRelations.dense[2][1].calm=FAMILIAR;
    Bind(1,0,0,0);
    Tick(1+12*MEMORY_TURNS);
    Bind(1,50,12,DIR_WEST);
    Tick(1);
    assert(!AtlasField_Calm(2,1));
    // Layer transition archives logical state, not native life handles.
    memset(&history,0,sizeof(history));
    memset(&sWild,0,sizeof(sWild));
    memset(&sForage,0,sizeof(sForage));
    memset(&sCalls,0,sizeof(sCalls));
    memset(sDuel,0,sizeof(sDuel));
    AtlasRelations_Reset(&sRelations);
    AtlasBehavior_ResetFarm();
    AtlasDuel_Reset();
    submerged=FALSE;
    Bind(0,1,10,DIR_EAST);
    Bind(1,2,12,DIR_WEST);
    Bind(2,0,0,0);
    Tick(1);
    struct AtlasActorSpawnKey surface=roster.slots[0].key, under=surface;
    under.layer=ATLAS_LAYER_UNDERWATER;
    assert(!AtlasDuel_CanTrade(&surface,&under));
    assert(AtlasDuel_Hit(&surface,3));
    assert(AtlasDuel_Health(&surface).hp==ATLAS_FIELD_MAX_HP-3);
    assert(AtlasDuel_Health(&under).hp==ATLAS_FIELD_MAX_HP);
    struct AtlasDuel cross={0};
    roster.slots[1].key.layer=ATLAS_LAYER_UNDERWATER;
    AtlasCombat_Begin(&cross,0,1,11,10);
    assert(!cross.active);
    roster.slots[1].key.layer=ATLAS_LAYER_SURFACE;
    sRelations.dense[0][1].calm=FAMILIAR;
    sRelations.dense[1][0].wary=25;
    AtlasCombat_Begin(&sDuel[0],0,1,11,10);
    assert(sDuel[0].active);
    struct AtlasActorHandle oldFrom=AtlasField_Voice(1), oldTo=AtlasField_Voice(0);
    assert(AtlasCalls_Peek(&sCalls,oldFrom,oldTo,ATLAS_CALL_HELP)==96);
    sForage.active=TRUE;
    sForage.wait=12;
    sRetreat[0].remaining=30;
    sOrchard.hunger[0]=778;
    assert(AtlasOrchard_Pick(&sOrchard,11,10,FALSE));
    gSprites[1].x2=5;
    AtlasIntent_Offer(&sWild.brains[0].intent,INTENT_POSITION,DIR_EAST,TRUE);
    AtlasBehavior_LeaveLayer(&history);
    assert(!sDuel[0].active && !sForage.active && !sRetreat[0].remaining);
    assert(!sWild.brains[0].generation && !sWild.brains[0].intent.direction && !gSprites[1].x2);
    assert(!AtlasCalls_Peek(&sCalls,oldFrom,oldTo,ATLAS_CALL_HELP));
    assert(!history.bound[0] && !history.bound[1] && !AtlasField_Calm(0,1));
    assert(sOrchard.hunger[0]==778 && !AtlasOrchard_Stock(&sOrchard,11,10));
    submerged=TRUE;
    assert(!AtlasBehavior_Owner(0,oldTo.generation));
    assert(AtlasBehavior_IsOtherLayer(&gObjectEvents[1]));
    s16 cropX,cropY;
    assert(!AtlasBehavior_Crop(0,16,10,&cropX,&cropY));
    Bind(0,3,10,DIR_EAST);
    Bind(1,4,12,DIR_WEST);
    roster.slots[0].key.layer=roster.slots[1].key.layer=ATLAS_LAYER_UNDERWATER;
    roster.slots[0].key.species=roster.slots[1].key.species=SPECIES_MAGIKARP;
    Tick(1);
    assert(!AtlasField_Calm(0,1) && !sRelations.dense[1][0].wary);
    assert(!AtlasCalls_Peek(&sCalls,oldFrom,AtlasField_Voice(0),ATLAS_CALL_HELP));
    sRelations.dense[0][1].calm=3;
    AtlasBehavior_LeaveLayer(&history);
    submerged=FALSE;
    Bind(0,1,10,DIR_EAST);
    Bind(1,2,12,DIR_WEST);
    Tick(1);
    assert(AtlasField_Calm(0,1)==FAMILIAR && sRelations.dense[1][0].wary);
    assert(AtlasDuel_Health(&surface).hp==ATLAS_FIELD_MAX_HP-3);
    assert(AtlasDuel_Health(&under).hp==ATLAS_FIELD_MAX_HP);
    assert(sOrchard.hunger[0]>=778 && !AtlasOrchard_Stock(&sOrchard,11,10));
    puts("PASS layer switch archives resident bonds/wounds/hunger, cancels duel/intents/calls/overlay");
    puts("PASS resident recognition, reunion, warning aging, calls, swap, eviction and expiry");
}
