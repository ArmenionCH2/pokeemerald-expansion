#include "behavior_fixture.h"

static void Ready(unsigned hp,unsigned retreat,unsigned fleeing,unsigned moving)
{
    AtlasDuel_Reset();memset(&sRideTrust,0,sizeof(sRideTrust));memset(&roster,0,sizeof(roster));
    memset(sDuel,0,sizeof(sDuel));memset(sRetreat,0,sizeof(sRetreat));memset(&sWild,0,sizeof(sWild));
    memset(gObjectEvents,0,sizeof(gObjectEvents));memset(gSprites,0,sizeof(gSprites));
    submerged=FALSE;wall=waterColumn=locked=0;
    gPlayerAvatar.objectEventId=0;gPlayerAvatar.flags=PLAYER_AVATAR_FLAG_ON_FOOT;
    gObjectEvents[0]=(struct ObjectEvent){.active=TRUE,.isPlayer=TRUE,.currentCoords={10,10},.previousCoords={10,10}};
    gObjectEvents[1]=(struct ObjectEvent){.active=TRUE,.localId=100,.spriteId=1,.currentCoords={11,10},.previousCoords={11,10},.singleMovementActive=moving};
    gSprites[1].inUse=TRUE;gSprites[1].data[0]=1;
    roster.slots[0]=(struct AtlasActorAdmissionSlot){.state=ATLAS_ACTOR_LIVE,.bound=TRUE,.generation=1,.localId=100,.binding={.objectEventId=1,.spriteId=1}};
    assert(AtlasActor_MakeSpawnKey(&roster.slots[0].key,gAtlasWorldSeed,11,10,SPECIES_ZIGZAGOON,34));
    sWild.brains[0].generation=1;sRetreat[0].remaining=retreat?29:0;
    if(fleeing)assert(AtlasIntent_Offer(&sWild.brains[0].intent,INTENT_FLEE,DIR_EAST,TRUE));
    if(hp<ATLAS_FIELD_MAX_HP)assert(AtlasDuel_Hit(&roster.slots[0].key,hp?12-hp:20));
    AtlasRideTrust_SetWorld(&sRideTrust,gAtlasWorldSeed,34);careFeedbackCalls=dryCareFeedbackCalls=0;
}

int main(void)
{
    unsigned cases=0;
    for(unsigned hp=0;hp<=ATLAS_FIELD_MAX_HP;hp++)
    for(unsigned retreat=0;retreat<=1;retreat++)
    for(unsigned fleeing=0;fleeing<=1;fleeing++)
    for(unsigned moving=0;moving<=1;moving++)
    {
        Ready(hp,retreat,fleeing,moving);
        const struct AtlasActorSpawnKey *key=&roster.slots[0].key;
        struct AtlasVitals want=AtlasDuel_Health(key);
        bool8 expected=hp<ATLAS_FIELD_MAX_HP && !moving && (!hp || (!retreat&&!fleeing));
        assert(AtlasBehavior_CareReady(0,1)==expected);
        if(expected)assert(AtlasVitals_Care(&want));
        assert(AtlasDuel_Intervene(11,10)==expected);
        struct AtlasVitals actual=AtlasDuel_Health(key);
        assert(!memcmp(&want,&actual,sizeof actual));
        assert(AtlasRideTrust_Points(&sRideTrust,key)==(expected?2:0));
        assert(careFeedbackCalls==(unsigned)expected&&dryCareFeedbackCalls==(unsigned)expected);
        assert(!AtlasBehavior_CareReady(0,1)&&!AtlasDuel_Intervene(11,10));
        assert(AtlasRideTrust_Points(&sRideTrust,key)==(expected?2:0)&&careFeedbackCalls==(unsigned)expected);
        // No action may erase or pause the native withdrawal reason.
        assert(sRetreat[0].remaining==(retreat?29:0));
        cases++;
    }
    Ready(6,1,1,0);const struct AtlasActorSpawnKey *key=&roster.slots[0].key;
    assert(!AtlasDuel_Intervene(11,10));sRetreat[0].remaining=0;
    assert(!AtlasDuel_Intervene(11,10));AtlasIntent_Cancel(&sWild.brains[0].intent);
    assert(AtlasBehavior_CareReady(0,1)&&AtlasDuel_Intervene(11,10));
    assert(AtlasDuel_Health(key).hp==9&&AtlasRideTrust_Points(&sRideTrust,key)==2);
    Ready(6,0,0,0);assert(AtlasIntent_Offer(&sWild.brains[0].intent,INTENT_ALERT,DIR_EAST,FALSE));
    assert(AtlasBehavior_CareReady(0,1)&&AtlasDuel_Intervene(11,10));
    Ready(6,0,0,0);roster.slots[0].generation++;
    assert(!AtlasBehavior_CareReady(0,1)&&!AtlasBehavior_CareReady(0,2)&&!AtlasDuel_Intervene(11,10));
    Ready(6,0,0,0);submerged=TRUE;
    assert(!AtlasBehavior_CareReady(0,1)&&!AtlasDuel_Intervene(11,10));
    Ready(6,0,0,0);waterColumn=11;
    // Existing surface care action is unchanged; dry-only caption is silent.
    assert(AtlasDuel_Intervene(11,10)&&careFeedbackCalls==1&&!dryCareFeedbackCalls);
    Ready(6,0,0,0);
    struct AtlasActorSpawnKey bonds[ATLAS_RIDE_TRUST_SLOTS]={0};
    key=&roster.slots[0].key;
    for(unsigned i=0;i<ATLAS_RIDE_TRUST_SLOTS;i++)
    {
        assert(AtlasActor_MakeSpawnKey(&bonds[i],gAtlasWorldSeed,100+i,10,SPECIES_ZIGZAGOON,34));
        assert(AtlasRideTrust_Greet(&sRideTrust,&bonds[i],TRUE)==ATLAS_RIDE_TRUST_GREETING);
    }
    assert(!AtlasRideTrust_Points(&sRideTrust,key));
    assert(AtlasBehavior_CareReady(0,1)&&AtlasDuel_Intervene(11,10));
    assert(AtlasRideTrust_Points(&sRideTrust,key)==2);
    assert(!AtlasRideTrust_Points(&sRideTrust,&bonds[0]));
    for(unsigned i=1;i<ATLAS_RIDE_TRUST_SLOTS;i++)assert(AtlasRideTrust_Points(&sRideTrust,&bonds[i])==1);
    struct AtlasRideTrust saved;memcpy(&saved,&sRideTrust,sizeof saved);
    assert(!AtlasDuel_Intervene(11,10));
    assert(!memcmp(&saved,&sRideTrust,sizeof saved)&&careFeedbackCalls==1);
    puts("PASS actual first-aid full earned-cache: only genuine new care displaced oldest; +2 once, repeated no-op");
    printf("PASS %u native adapter HP/withdrawal/pending-flight/motion cases; exact care, gray, trust and one episode\n",cases);
    puts("PASS calm first aid after actual retreat/intent clear, other face intent allowed, stale/layer refusal and unchanged surface contact with dry-only caption");
}
