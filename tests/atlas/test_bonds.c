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
    assert(sRelations.dense[2][1].wary==30-REUNION_TURNS);
    gObjectEvents[2].frozen=gObjectEvents[3].frozen=0;
    ObservePeers(1,&gObjectEvents[2]);
    assert(sRelations.dense[1][2].greet);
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
    puts("PASS resident recognition, reunion, warning aging, calls, swap, eviction and expiry");
}
