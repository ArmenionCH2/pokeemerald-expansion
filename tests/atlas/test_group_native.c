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
    memset(&sWild,0,sizeof sWild);memset(&sForage,0,sizeof sForage);memset(sGroup,0,sizeof sGroup);memset(sPredation,0,sizeof sPredation);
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
int main(void)
{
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
    puts("PASS group native adapter: herd, pack, school, accepted movement, stale handles, visibility, layer, blocked and superseded action");
}
