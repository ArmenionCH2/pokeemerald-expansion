#include "behavior_fixture.h"

static void BindGroup(unsigned i,u16 species,int x,int y,u8 face,u8 layer)
{
    unsigned n=i+1;struct AtlasActorSpawnKey k;
    assert(AtlasActor_MakeSpawnKeyLayer(&k,17,x,y,species,34,layer));
    roster.slots[i]=(struct AtlasActorAdmissionSlot){.key=k,.generation=n,.state=ATLAS_ACTOR_LIVE,.localId=100+i,.bound=TRUE,.binding={.objectEventId=n,.spriteId=n}};
    gObjectEvents[n]=(struct ObjectEvent){.active=1,.localId=100+i,.spriteId=n,.currentCoords={x,y},.previousCoords={x,y},.facingDirection=face};
    gSprites[n].inUse=1;gSprites[n].data[0]=n;
    sWild.brains[i].generation=n;
}
static void ResetGroup(u16 species,bool8 fish)
{
    memset(&roster,0,sizeof roster);memset(gObjectEvents,0,sizeof gObjectEvents);memset(gSprites,0,sizeof gSprites);
    memset(&sWild,0,sizeof sWild);memset(&sForage,0,sizeof sForage);memset(sGroup,0,sizeof sGroup);memset(sRivalry,0,sizeof sRivalry);
    memset(&sRelations,0,sizeof sRelations);memset(&sCalls,0,sizeof sCalls);memset(&sRetreat,0,sizeof sRetreat);
    memset(sDuel,0,sizeof sDuel);AtlasBehavior_ResetFarm();AtlasDuel_Reset();
    gAtlasWorldSeed=17;sForage.seed=17;wall=closed=locked=flower=landCover=0;
    openField=1;submerged=fish;waterColumn=fish?10:0;
    gObjectEvents[0]=(struct ObjectEvent){.active=1,.isPlayer=1,.currentCoords={25,25}};
    BindGroup(0,species,10,10,fish?DIR_SOUTH:DIR_EAST,fish?1:0);
    BindGroup(1,species,fish?10:14,fish?14:10,fish?DIR_NORTH:DIR_WEST,fish?1:0);
    // Construct deterministic ranks without changing local positions.
    for (unsigned n=0;AtlasGroup_Rank(&roster.slots[0].key)<=AtlasGroup_Rank(&roster.slots[1].key);n++)
    {
        assert(n<200);
        roster.slots[0].key.worldX++;
    }
    sRelations.dense[0][1].calm=FAMILIAR;
    sRelations.dense[1][0].calm=FAMILIAR;
}
static void ThinkGroup(void)
{
    sWild.brains[0].turn=1;
    Think(&sWild.brains[0],&gObjectEvents[1],15,15,25,25);
}
enum MixedKind { MIXED_PRIDE, MIXED_WATER, MIXED_POND, MIXED_KIND_COUNT };
static const u16 MixedFollowers[]={SPECIES_LITLEO,SPECIES_REMORAID,SPECIES_POLIWHIRL};
static const u16 MixedGuides[]={SPECIES_PYROAR,SPECIES_MANTINE,SPECIES_POLITOED};
static void ResetMixed(enum MixedKind pair)
{
    bool8 fish=pair==MIXED_WATER;
    assert(pair<MIXED_KIND_COUNT);
    ResetGroup(MixedFollowers[pair],fish);
    BindGroup(1,MixedGuides[pair],fish?10:14,fish?14:10,
              fish?DIR_NORTH:DIR_WEST,fish?ATLAS_LAYER_UNDERWATER:ATLAS_LAYER_SURFACE);
    AtlasRelations_Reset(&sRelations);
    sInTick=sPublished=FALSE;
}
static void ThinkMixed(unsigned i)
{
    struct ObjectEvent *a=&gObjectEvents[i+1];
    sWild.brains[i].turn=1;
    Think(&sWild.brains[i],a,25-a->currentCoords.x,25-a->currentCoords.y,25,25);
}
static void EarnMixed(enum MixedKind pair)
{
    ResetMixed(pair);
    for(unsigned n=0;n<FAMILIAR;n++)
    {
        ObservePeers(0,&gObjectEvents[1]);
        ObservePeers(1,&gObjectEvents[2]);
    }
    assert(AtlasField_Calm(0,1)==FAMILIAR && AtlasField_Calm(1,0)==FAMILIAR);
}
static void PendingMixed(enum MixedKind pair)
{
    EarnMixed(pair);
    ThinkMixed(0);
    assert(sGroup[0].state==1 && sGroup[0].action==ATLAS_GROUP_COHERE && sGroup[0].targetSlot==1
        && sGroup[0].ownerGeneration==1 && sGroup[0].targetGeneration==2);
}
static void MixedPairs(void)
{
    u8 action;
    for(enum MixedKind pair=MIXED_PRIDE;pair<MIXED_KIND_COUNT;pair++)
    {
        bool8 fish=pair==MIXED_WATER;
        ResetMixed(pair);
        assert(!AtlasField_Calm(0,1) && !AtlasField_Calm(1,0));
        ThinkMixed(0);assert(!sGroup[0].state);
        // Familiarity must be earned by observation, not supplied by species.
        // One-sided recognition cannot authorize the special guided movement.
        for(unsigned n=0;n<FAMILIAR;n++)
        {
            ObservePeers(0,&gObjectEvents[1]);
            assert(AtlasField_Calm(0,1)==n+1 && !AtlasField_Calm(1,0));
            ThinkMixed(0);assert(!sGroup[0].state);
        }
        assert(!PeerAction(&sWild.brains[0],&gObjectEvents[1],FALSE));
        for(unsigned n=0;n<FAMILIAR;n++)
        {
            ObservePeers(1,&gObjectEvents[2]);
            assert(AtlasField_Calm(1,0)==n+1);
            if(n+1<FAMILIAR){ThinkMixed(0);assert(!sGroup[0].state);}
        }
        const struct Relation a=*AtlasRelations_Read(&sRelations,0,1),b=*AtlasRelations_Read(&sRelations,1,0);
        ThinkMixed(0);
        assert(sGroup[0].state==1 && sGroup[0].action==ATLAS_GROUP_COHERE && sGroup[0].targetSlot==1);
        assert(AtlasBehavior_Action(&gObjectEvents[1],&action) && action==8+(fish?DIR_SOUTH:DIR_EAST) && sGroup[0].state==3);
        assert(!AtlasBehavior_Action(&gObjectEvents[1],&action) && !sGroup[0].state);
        ThinkMixed(1);assert(!sGroup[1].state);
        assert(!PeerAction(&sWild.brains[1],&gObjectEvents[2],FALSE));
        assert(!memcmp(&a,AtlasRelations_Read(&sRelations,0,1),sizeof a)
            && !memcmp(&b,AtlasRelations_Read(&sRelations,1,0),sizeof b));
        assert(!sForage.actor[0].appetite && !sForage.actor[1].appetite
            && AtlasDuel_Health(&roster.slots[0].key).hp==ATLAS_FIELD_MAX_HP
            && AtlasDuel_Health(&roster.slots[1].key).hp==ATLAS_FIELD_MAX_HP);

        // Exercise the actual scheduled tick, not just the observation helper.
        // Positions remain fixed in this host fixture; movement is accepted via
        // the real native adapter, not asserted as rendered animation.
        ResetMixed(pair);
        bool8 accepted=FALSE;
        for(unsigned n=0;n<(FAMILIAR+4)*ATLAS_SCHEDULE_TICKS;n++)
        {
            bool8 known=AtlasField_Calm(0,1)>=FAMILIAR && AtlasField_Calm(1,0)>=FAMILIAR;
            AtlasBehavior_Tick(&roster,25,25,NULL,NULL);
            assert(!sGroup[1].state);
            if(sGroup[0].state==1)
            {
                assert(known && sGroup[0].action==ATLAS_GROUP_COHERE);
                assert(AtlasBehavior_Action(&gObjectEvents[1],&action) && action==8+(fish?DIR_SOUTH:DIR_EAST));
                accepted=TRUE;
                break;
            }
        }
        assert(accepted);

        PendingMixed(pair);sRelations.dense[1][0].calm=FAMILIAR-1;
        assert(!AtlasBehavior_Action(&gObjectEvents[1],&action) && !sGroup[0].state);
        PendingMixed(pair);sRelations.dense[1][0].wary=MEMORY_TURNS;
        assert(!AtlasBehavior_Action(&gObjectEvents[1],&action) && !sGroup[0].state);
        EarnMixed(pair);sRelations.dense[0][1].wary=MEMORY_TURNS;ThinkMixed(0);
        assert(!sGroup[0].state);
        PendingMixed(pair);gObjectEvents[2].frozen=TRUE;
        assert(!AtlasBehavior_Action(&gObjectEvents[1],&action) && !sGroup[0].state);
        PendingMixed(pair);assert(AtlasDuel_Hit(&roster.slots[1].key,ATLAS_FIELD_MAX_HP-ATLAS_FIELD_INJURY));
        assert(!AtlasBehavior_Action(&gObjectEvents[1],&action) && !sGroup[0].state);
        EarnMixed(pair);assert(AtlasDuel_Hit(&roster.slots[0].key,ATLAS_FIELD_MAX_HP-ATLAS_FIELD_INJURY));
        ThinkMixed(0);assert(!sGroup[0].state);
        PendingMixed(pair);roster.slots[1].key.layer=!roster.slots[1].key.layer;
        assert(!AtlasBehavior_Action(&gObjectEvents[1],&action) && !sGroup[0].state);
        PendingMixed(pair);
        if(fish)gObjectEvents[2].currentCoords.y++;else gObjectEvents[2].currentCoords.x++;
        assert(!AtlasBehavior_Action(&gObjectEvents[1],&action) && !sGroup[0].state);
        PendingMixed(pair);closed=TRUE;
        assert(!AtlasBehavior_Action(&gObjectEvents[1],&action) && !sGroup[0].state);
        PendingMixed(pair);roster.slots[1].generation++;roster.slots[1].key.worldX++;
        assert(!AtlasBehavior_Action(&gObjectEvents[1],&action) && !sGroup[0].state);
        AtlasBehavior_Tick(&roster,25,25,NULL,NULL);
        assert(AtlasField_Calm(0,1)<FAMILIAR && AtlasField_Calm(1,0)<FAMILIAR);
        ThinkMixed(0);assert(!sGroup[0].state);
        EarnMixed(pair);roster.slots[1].key.species=fish?SPECIES_GOLDEEN:SPECIES_POOCHYENA;
        ThinkMixed(0);assert(!sGroup[0].state);
        if(fish)
        {
            PendingMixed(pair);gObjectEvents[2].currentCoords.x=11;
            assert(!AtlasBehavior_Action(&gObjectEvents[1],&action) && !sGroup[0].state);
        }
        else
        {
            // No new same-species group style is accidentally assigned by
            // adding the mixed role to an otherwise solitary species.
            ResetGroup(MixedFollowers[pair],FALSE);ThinkMixed(0);assert(!sGroup[0].state);
            ResetGroup(MixedGuides[pair],FALSE);ThinkMixed(0);assert(!sGroup[0].state);
        }
    }
    // At the voluntary two-tile spacing, only an actually moving guide's
    // current heading can prompt a matching legal step. A stale heading
    // cannot survive the native receipt's second authorization.
    EarnMixed(MIXED_POND);
    gObjectEvents[2].currentCoords.x=gObjectEvents[2].previousCoords.x=12;
    gObjectEvents[2].previousCoords.y=9;
    gObjectEvents[2].singleMovementActive=TRUE;
    ThinkMixed(0);
    assert(sGroup[0].state==1 && sGroup[0].action==ATLAS_GROUP_ALIGN
        && sGroup[0].direction==DIR_SOUTH);
    gObjectEvents[2].singleMovementActive=FALSE;
    assert(!AtlasBehavior_Action(&gObjectEvents[1],&action)&&!sGroup[0].state);
    gObjectEvents[2].singleMovementActive=TRUE;
    ThinkMixed(0);
    assert(AtlasBehavior_Action(&gObjectEvents[1],&action)&&action==8+DIR_SOUTH&&sGroup[0].state==3);

    // Wetland amphibian guidance is surface-land only in the current
    // roster. A Water type alone does not grant a swimming locomotion profile.
    assert(!AtlasAquatic_Species(SPECIES_POLIWHIRL) && !AtlasAquatic_Species(SPECIES_POLITOED));
    assert(AtlasAquatic_Species(SPECIES_POLIWAG));
    EarnMixed(MIXED_POND);roster.slots[1].key.species=SPECIES_POLIWAG;
    ThinkMixed(0);assert(!sGroup[0].state);
    EarnMixed(MIXED_POND);roster.slots[0].key.species=SPECIES_POLIWAG;
    ThinkMixed(0);assert(!sGroup[0].state);
    EarnMixed(MIXED_POND);roster.slots[0].key.layer=roster.slots[1].key.layer=ATLAS_LAYER_UNDERWATER;
    submerged=TRUE;waterColumn=10;
    ThinkMixed(0);assert(!sGroup[0].state);
    // The new pair still refuses a visible but blocked route and superseded
    // native action. Neither relationship nor guidance creates hunger.
    PendingMixed(MIXED_POND);wall=TRUE;
    assert(!AtlasBehavior_Action(&gObjectEvents[1],&action) && !sGroup[0].state);
    PendingMixed(MIXED_POND);AtlasIntent_Offer(&sWild.brains[0].intent,INTENT_FLEE,DIR_SOUTH,TRUE);
    assert(AtlasBehavior_Action(&gObjectEvents[1],&action) && action==8+DIR_SOUTH && !sGroup[0].state);

    // Connected surface water uses the same earned relationship, but a
    // surface fish must not inherit an underwater actor's live receipt.
    ResetMixed(MIXED_WATER);
    submerged=FALSE;
    roster.slots[0].key.layer=roster.slots[1].key.layer=ATLAS_LAYER_SURFACE;
    for(unsigned n=0;n<FAMILIAR;n++)
    {
        ObservePeers(0,&gObjectEvents[1]);
        ObservePeers(1,&gObjectEvents[2]);
    }
    assert(AtlasField_Calm(0,1)==FAMILIAR && AtlasField_Calm(1,0)==FAMILIAR);
    ThinkMixed(0);assert(sGroup[0].state==1 && sGroup[0].action==ATLAS_GROUP_COHERE);
    assert(AtlasBehavior_Action(&gObjectEvents[1],&action) && action==8+DIR_SOUTH);
    ThinkMixed(1);assert(!sGroup[1].state);
}

int main(void)
{
    MixedPairs();
    const u16 species[]={SPECIES_BERGMITE,SPECIES_HOUNDOUR,SPECIES_GOLDEEN};
    u8 action=0;
    for(unsigned i=0;i<3;i++)
    {
        ResetGroup(species[i],i==2); ThinkGroup();
        assert(sGroup[0].action==ATLAS_GROUP_COHERE && sGroup[0].state==1 && sGroup[0].targetSlot==1);
        assert(AtlasBehavior_Action(&gObjectEvents[1],&action) && action==8+(i==2?DIR_SOUTH:DIR_EAST) && sGroup[0].state==3);
        assert(!AtlasBehavior_Action(&gObjectEvents[1],&action)&&!sGroup[0].state);
    }
    ResetGroup(SPECIES_HOUNDOUR,FALSE);ThinkGroup();roster.slots[1].generation++;
    assert(!AtlasBehavior_Action(&gObjectEvents[1],&action)&&!sGroup[0].state);
    ResetGroup(SPECIES_HOUNDOUR,FALSE);ThinkGroup();closed=1;
    assert(!AtlasBehavior_Action(&gObjectEvents[1],&action)&&!sGroup[0].state);
    ResetGroup(SPECIES_HOUNDOUR,FALSE);ThinkGroup();locked=1;
    assert(!AtlasBehavior_Action(&gObjectEvents[1],&action)&&!sGroup[0].state);
    ResetGroup(SPECIES_HOUNDOUR,FALSE);sRelations.dense[0][1].calm=0;ThinkGroup();assert(!sGroup[0].state);
    ResetGroup(SPECIES_HOUNDOUR,FALSE);wall=1;ThinkGroup();assert(!sGroup[0].state);
    ResetGroup(SPECIES_HOUNDOUR,FALSE);gObjectEvents[2].frozen=TRUE;ThinkGroup();assert(!sGroup[0].state);
    ResetGroup(SPECIES_HOUNDOUR,FALSE);roster.slots[1].key.species=SPECIES_SENTRET;ThinkGroup();assert(!sGroup[0].state);
    ResetGroup(SPECIES_GOLDEEN,TRUE);submerged=FALSE;ThinkGroup();assert(!sGroup[0].state);
    ResetGroup(SPECIES_GOLDEEN,TRUE);gObjectEvents[2].currentCoords.x=11;ThinkGroup();assert(!sGroup[0].state);
    ResetGroup(SPECIES_HOUNDOUR,FALSE);ThinkGroup();AtlasIntent_Offer(&sWild.brains[0].intent,INTENT_FLEE,DIR_SOUTH,TRUE);
    assert(AtlasBehavior_Action(&gObjectEvents[1],&action)&&action==8+DIR_SOUTH&&!sGroup[0].state);
    ResetGroup(SPECIES_HOUNDOUR,FALSE);ThinkGroup();AtlasBehavior_LeaveLayer(NULL);assert(!sGroup[0].state);
    puts("PASS group native adapter: earned mutual calm, directional mixed guidance, herd, pack, school, accepted movement, stale handles, visibility, layer, blocked and superseded action");
}
