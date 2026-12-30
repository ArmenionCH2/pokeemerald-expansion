/* Actual field intent-consumption adapter, mocked native collision/resources.
 * The emulator separately qualifies native reservations, sprite clocks and
 * rendered movement. This does not pretend a host action is a completed tile. */
#define ATLAS_FLEE_NATIVE_TEST
#include "behavior_fixture.h"

static unsigned checked;
static struct ObjectEvent *SetActor(u16 species,unsigned layer)
{
    memset(&roster,0,sizeof roster);
    memset(&sWild,0,sizeof sWild);
    memset(gObjectEvents,0,sizeof gObjectEvents);
    memset(gSprites,0,sizeof gSprites);
    memset(sDuel,0,sizeof sDuel);
    memset(sGroup,0,sizeof sGroup);memset(sRivalry,0,sizeof sRivalry);
    AtlasDuel_Reset();
    wall=locked=flower=waterColumn=closed=narrowLane=edgeGrade=0;
    excursionRangeBlocked=FALSE;openField=1;
    submerged=layer==ATLAS_LAYER_UNDERWATER;
    if(AtlasAquatic_Species(species))waterColumn=10;
    struct AtlasActorSpawnKey key;
    assert(AtlasActor_MakeSpawnKeyLayer(&key,17,10,10,species,34,layer));
    roster.slots[0]=(struct AtlasActorAdmissionSlot){.key=key,.generation=77,.state=ATLAS_ACTOR_LIVE,
        .localId=100,.bound=TRUE,.binding={.objectEventId=1,.spriteId=1}};
    gObjectEvents[1]=(struct ObjectEvent){.active=1,.localId=100,.spriteId=1,.facingDirection=DIR_EAST,
        .currentCoords={10,10},.previousCoords={10,10}};
    gSprites[1].inUse=1;gSprites[1].data[0]=1;
    sWild.brains[0]=(struct Brain){.generation=77,.fear=20,.sight=80,.rest=12};
    return &gObjectEvents[1];
}
static void Expect(struct ObjectEvent *a,unsigned priority,unsigned dir,bool8 walk,unsigned expected)
{
    struct Brain *b=&sWild.brains[0];
    unsigned fear=b->fear,sight=b->sight,rest=b->rest;
    assert(AtlasIntent_Offer(&b->intent,priority,dir,walk));
    u8 action=0xff,face=0xff,evade=0xff;
    bool8 accepted=AtlasBehavior_ActionFacing(a,&action,&face,&evade);
    if(!accepted || action!=expected)
        fprintf(stderr,"case=%u species=%u priority=%u dir=%u walk=%u accepted=%u action=%u expected=%u health=%u\n",
            checked,roster.slots[0].key.species,priority,dir,walk,accepted,action,expected,AtlasDuel_Health(&roster.slots[0].key).hp);
    assert(accepted && action==expected);
    assert(face==DIR_NONE && evade==DIR_NONE && !b->intent.direction && !b->intent.priority && !b->intent.source);
    assert(b->fear==fear && b->sight==sight && b->rest==rest && b->intent.walk==walk);
    assert(a->currentCoords.x==10 && a->currentCoords.y==10 && !a->singleMovementActive);
    checked++;
}

int main(void)
{
    struct ObjectEvent *a;
    for(unsigned dir=DIR_SOUTH;dir<=DIR_EAST;dir++){
        a=SetActor(SPECIES_SOBBLE,ATLAS_LAYER_SURFACE);
        Expect(a,INTENT_FLEE,dir,TRUE,GetWalkFastMovementAction(dir));
        a=SetActor(SPECIES_TAUROS,ATLAS_LAYER_SURFACE);
        Expect(a,INTENT_FLEE,dir,TRUE,GetWalkFastMovementAction(dir));
        for(unsigned p=INTENT_IDLE;p<=INTENT_RESCUE;p++){
            a=SetActor(SPECIES_SOBBLE,ATLAS_LAYER_SURFACE);
            Expect(a,p,dir,TRUE,GetWalkNormalMovementAction(dir));
        }
        a=SetActor(SPECIES_SOBBLE,ATLAS_LAYER_SURFACE);
        Expect(a,INTENT_FLEE,dir,FALSE,GetFaceDirectionMovementAction(dir));
    }
    const u16 slow[]={SPECIES_TORKOAL,SPECIES_RHYHORN,SPECIES_WINGULL};
    for(unsigned i=0;i<sizeof slow/sizeof *slow;i++){
        a=SetActor(slow[i],ATLAS_LAYER_SURFACE);
        Expect(a,INTENT_FLEE,DIR_EAST,TRUE,GetWalkNormalMovementAction(DIR_EAST));
    }
    for(unsigned layer=ATLAS_LAYER_SURFACE;layer<=ATLAS_LAYER_UNDERWATER;layer++){
        a=SetActor(SPECIES_MAGIKARP,layer);
        Expect(a,INTENT_FLEE,DIR_SOUTH,TRUE,GetWalkNormalMovementAction(DIR_SOUTH));
    }
    a=SetActor(SPECIES_SOBBLE,ATLAS_LAYER_SURFACE);sWild.brains[0].fear=0;
    Expect(a,INTENT_FLEE,DIR_EAST,TRUE,GetWalkNormalMovementAction(DIR_EAST));
    a=SetActor(SPECIES_SOBBLE,ATLAS_LAYER_SURFACE);sWild.brains[0].sight=0;
    Expect(a,INTENT_FLEE,DIR_EAST,TRUE,GetWalkNormalMovementAction(DIR_EAST));
    a=SetActor(SPECIES_SOBBLE,ATLAS_LAYER_SURFACE);
    assert(AtlasDuel_Hit(&roster.slots[0].key,2));
    Expect(a,INTENT_FLEE,DIR_EAST,TRUE,GetWalkFastMovementAction(DIR_EAST));
    for(unsigned damage=3;damage<=8;damage++){
        a=SetActor(SPECIES_SOBBLE,ATLAS_LAYER_SURFACE);
        assert(AtlasDuel_Hit(&roster.slots[0].key,damage));
        Expect(a,INTENT_FLEE,DIR_EAST,TRUE,GetWalkNormalMovementAction(DIR_EAST));
    }
    a=SetActor(SPECIES_SOBBLE,ATLAS_LAYER_SURFACE);waterColumn=10;
    Expect(a,INTENT_FLEE,DIR_EAST,TRUE,GetWalkNormalMovementAction(DIR_EAST)); // wet source
    a=SetActor(SPECIES_SOBBLE,ATLAS_LAYER_SURFACE);waterColumn=11;
    Expect(a,INTENT_FLEE,DIR_EAST,TRUE,GetFaceDirectionMovementAction(DIR_EAST));
    a=SetActor(SPECIES_SOBBLE,ATLAS_LAYER_SURFACE);edgeGrade=1;gradeX=11;gradeY=10;
    Expect(a,INTENT_FLEE,DIR_EAST,TRUE,GetFaceDirectionMovementAction(DIR_EAST));
    a=SetActor(SPECIES_SOBBLE,ATLAS_LAYER_SURFACE);closed=1;
    Expect(a,INTENT_FLEE,DIR_EAST,TRUE,GetFaceDirectionMovementAction(DIR_EAST));
    a=SetActor(SPECIES_SOBBLE,ATLAS_LAYER_SURFACE);excursionRangeBlocked=TRUE;
    Expect(a,INTENT_FLEE,DIR_EAST,TRUE,GetFaceDirectionMovementAction(DIR_EAST));
    for(unsigned f=0;f<5;f++){
        a=SetActor(SPECIES_SOBBLE,ATLAS_LAYER_SURFACE);
        if(f==0)a->heldMovementActive=1;
        if(f==1)a->frozen=1;
        if(f==2)a->directionOverwrite=DIR_NORTH;
        if(f==3)a->inanimate=1;
        if(f==4)a->isPlayer=1;
        Expect(a,INTENT_FLEE,DIR_EAST,TRUE,GetWalkNormalMovementAction(DIR_EAST));
    }
    a=SetActor(SPECIES_SOBBLE,ATLAS_LAYER_SURFACE);
    sDuel[0].active=TRUE;sDuel[0].pair[0]=(struct AtlasActorHandle){.slot=0,.generation=77};
    sDuel[0].pair[1]=(struct AtlasActorHandle){.slot=1,.generation=78};
    Expect(a,INTENT_FLEE,DIR_EAST,TRUE,GetWalkNormalMovementAction(DIR_EAST));
    a=SetActor(SPECIES_SOBBLE,ATLAS_LAYER_SURFACE);
    sWild.brains[0].generation=76;
    assert(AtlasIntent_Offer(&sWild.brains[0].intent,INTENT_FLEE,DIR_EAST,TRUE));
    u8 action=0xff;
    assert(!AtlasBehavior_Action(a,&action) && action==0xff);checked++;
    a=SetActor(SPECIES_SOBBLE,ATLAS_LAYER_SURFACE);
    a->singleMovementActive=1;action=0xff;
    assert(AtlasIntent_Offer(&sWild.brains[0].intent,INTENT_FLEE,DIR_EAST,TRUE));
    assert(AtlasBehavior_Action(a,&action) && action==0xff && sWild.brains[0].intent.direction==DIR_EAST);checked++;
    a=SetActor(SPECIES_SOBBLE,ATLAS_LAYER_SURFACE);
    locked=1;
    assert(AtlasIntent_Offer(&sWild.brains[0].intent,INTENT_FLEE,DIR_EAST,TRUE));
    assert(!AtlasBehavior_Action(a,&action) && !sWild.brains[0].intent.direction);checked++;
    for(unsigned source=INTENT_SOURCE_RIVALRY;source<=INTENT_SOURCE_GROUP;source++){
        a=SetActor(SPECIES_SOBBLE,ATLAS_LAYER_SURFACE);
        assert(AtlasIntent_Offer(&sWild.brains[0].intent,INTENT_FLEE,DIR_EAST,TRUE));
        sWild.brains[0].intent.source=source;
        assert(!AtlasBehavior_Action(a,&action));checked++;
    }
    printf("PASS %u actual native-adapter cases: brisk eligible withdrawal only; no coordinate, intent clock, terrain or passenger change\n",checked);
    return 0;
}
