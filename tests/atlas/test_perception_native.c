/* Exercise the actual field Tick/Think/Action adapter. Objects/collision are
 * mocked; the emulator is a separate acceptance gate. */
#include "behavior_fixture.h"

static void Bind(unsigned i,u16 species,unsigned generation)
{
    struct AtlasActorAdmissionSlot *slot=&roster.slots[i];
    unsigned n=i+1;
    *slot=(struct AtlasActorAdmissionSlot){.generation=generation,.localId=100+i,.state=ATLAS_ACTOR_LIVE,
          .bound=TRUE,.binding={.objectEventId=n,.spriteId=n}};
    assert(AtlasActor_MakeSpawnKey(&slot->key,0,10,10+i,species,34));
    gObjectEvents[n]=(struct ObjectEvent){.active=1,.localId=100+i,.spriteId=n,
          .currentCoords={10,10+i},.facingDirection=DIR_EAST};
    gSprites[n].inUse=TRUE;
    gSprites[n].data[0]=n;
}

static void Frames(unsigned count,int x,int y)
{
    gObjectEvents[0].currentCoords.x=x;gObjectEvents[0].currentCoords.y=y;
    while(count--) AtlasBehavior_Tick(&roster,x,y,NULL,NULL);
}

int main(void)
{
    Bind(0,SPECIES_PSYDUCK,1);
    struct Brain *b=sWild.brains;
    struct ObjectEvent *a=&gObjectEvents[1];
    openField=1;
    wall=1;
    Frames(48,14,10);
    assert(!b->sight && !b->fear && !b->noise);

    gPlayerAvatar.flags=PLAYER_AVATAR_FLAG_DASH;
    gPlayerAvatar.tileTransitionState=T_TILE_TRANSITION;
    Frames(1,14,10);
    gPlayerAvatar.tileTransitionState=T_TILE_CENTER;
    Frames(1,14,10);
    assert(!b->sight && !b->fear && b->noise && b->heardX==11 && b->heardY==10);
    assert(b->heardX!=gObjectEvents[0].currentCoords.x);
    gPlayerAvatar.flags=0;gPlayerAvatar.tileTransitionState=T_NOT_MOVING;
    a->facingDirection=DIR_WEST;
    Frames(24,8,11); // walking the mock coordinates without a new footstep supplies no new sound
    assert(b->heardX==11 && b->heardY==10);

    /* A real berry goal beats a neutral sighting; read look and food intent
     * separately. Native motion ownership still applies at consumption. */
    wall=0;flower=1; a->facingDirection=DIR_EAST;
    b->temper=AR_BOLD;b->fear=0;b->sight=0;b->noise=0;
    b->rest=0;sForage.actor[0].evidence=0;sForage.actor[0].appetite=1100;
    sForage.active=0;
    Think(b,a,4,0,14,10);
    assert(b->sight && !b->fear && sForage.actor[0].interest && sForage.active);
    assert(sForage.x==11 && sForage.y==10 && b->intent.priority!=INTENT_ALERT);
    flower=0;sForage.active=0;sForage.actor[0].appetite=0;sForage.actor[0].interest=0;
    b->rest=0;Think(b,a,4,0,14,10);
    assert(b->sight && b->intent.priority==INTENT_IDLE); // no perpetual staring
    u8 action=0;assert(AtlasBehavior_Action(a,&action));
    assert(!AtlasBehavior_Action(a,&action));

    /* Strong safety reaction retains precedence over a nearby meal. */
    flower=1;sForage.actor[0].appetite=1200;b->temper=AR_TIMID;
    Think(b,a,2,0,12,10);
    assert(b->fear && b->intent.priority==INTENT_FLEE && b->intent.walk);
    /* Clearing sight by cover never refreshes a moving target. */
    wall=1;Think(b,a,4,0,14,10);assert(b->seenX==12 && b->seenY==10);

    /* Stable individual concentration, overlapping species ranges; no
     * false recognition when an interrupted glimpse is followed by a wall. */
    unsigned profiles=0;
    for (unsigned h=0;h<32;h++) profiles|=1u<<(2+(AttentionProfile(SPECIES_PSYDUCK,h<<24)>>2));
    assert(profiles==(1u<<2|1u<<3|1u<<4));
    struct Forager cue={.evidence=8};
    assert(!Recognized(&cue,1) && !Recognized(&cue,1) && !Recognized(&cue,0));
    assert(!Recognized(&cue,1) && !Recognized(&cue,1) && !Recognized(&cue,1));
    assert(Recognized(&cue,1) && !Recognized(&cue,0));

    /* No transfer of evidence between slot ownership generations. */
    b->noise=35;b->fear=30;b->sight=91;sForage.actor[0].evidence=11;
    Bind(0,SPECIES_ZIGZAGOON,2);Frames(1,14,10);
    assert(b->generation==2 && !b->noise && !b->fear && !b->sight && !(sForage.actor[0].evidence&3));
    sForage.actor[0].evidence=11;b->sight=80;b->noise=20;
    AtlasBehavior_LeaveLayer(NULL);assert(!b->sight && !b->noise && !sForage.actor[0].evidence);
    Frames(1,14,10);assert(b->generation==2 && !b->sight && !b->noise);

    /* Land movement geometry is not a vision barrier on open water. */
    wall=0;waterColumn=11;gObjectEvents[1].facingDirection=DIR_EAST;
    assert(!AtlasField_Habitable(a,11,10) && !OpaqueToObserver(1,0,a));
    assert(AtlasSight_Evidence(4,0,1,0,0,0,OpaqueToObserver,a));
    puts("PASS native policy adapter: ambiguous sound, calm berry, idle return, threat, confidence, identity");
    return 0;
}
