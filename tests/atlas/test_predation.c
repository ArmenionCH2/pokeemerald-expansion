#include "behavior_fixture.h"

static void Bind(unsigned i,u16 species,int x,int y,int face,unsigned layer)
{
    unsigned n=i+1;struct AtlasActorSpawnKey k;
    assert(AtlasActor_MakeSpawnKeyLayer(&k,17,x,y,species,34,layer));
    roster.slots[i]=(struct AtlasActorAdmissionSlot){.key=k,.generation=n,.state=ATLAS_ACTOR_LIVE,.localId=100+i,.bound=TRUE,.binding={.objectEventId=n,.spriteId=n}};
    gObjectEvents[n]=(struct ObjectEvent){.active=1,.localId=100+i,.spriteId=n,.currentCoords={x,y},.facingDirection=face};
    gSprites[n].inUse=1;gSprites[n].data[0]=n;
    sWild.brains[i].generation=n;sForage.actor[i].appetite=1000;
}
static void ResetPair(bool8 fish)
{
    memset(&roster,0,sizeof roster);memset(gObjectEvents,0,sizeof gObjectEvents);memset(gSprites,0,sizeof gSprites);
    memset(&sWild,0,sizeof sWild);memset(&sForage,0,sizeof sForage);memset(sRivalry,0,sizeof sRivalry);
    memset(&sRelations,0,sizeof sRelations);memset(&sCalls,0,sizeof sCalls);memset(&sRetreat,0,sizeof sRetreat);
    memset(sDuel,0,sizeof sDuel);AtlasBehavior_ResetFarm();AtlasDuel_Reset();
    gAtlasWorldSeed=17;sForage.seed=17;wall=closed=locked=flower=landCover=0;
    openField=1;submerged=fish;waterColumn=fish?10:0;
    gObjectEvents[0]=(struct ObjectEvent){.active=1,.isPlayer=1,.currentCoords={25,25}};
    Bind(0,fish?SPECIES_SHARPEDO:SPECIES_POOCHYENA,10,10,fish?DIR_SOUTH:DIR_EAST,fish?1:0);
    Bind(1,fish?SPECIES_REMORAID:SPECIES_BUNEARY,fish?10:13,fish?13:10,fish?DIR_NORTH:DIR_WEST,fish?1:0);
}
static void ThinkFar(unsigned i)
{
    struct ObjectEvent*a=&gObjectEvents[i+1];
    Think(&sWild.brains[i],a,25-a->currentCoords.x,25-a->currentCoords.y,25,25);
}
static void Expect(unsigned i,unsigned target,unsigned mode)
{
    u8 action=0,dir=sRivalry[i].direction;
    assert(sRivalry[i].mode==mode && sRivalry[i].targetSlot==target
        && sRivalry[i].ownerGeneration==i+1 && sRivalry[i].targetGeneration==target+1 && sRivalry[i].walk==1);
    assert(sWild.brains[i].intent.source==INTENT_SOURCE_RIVALRY);
    struct ObjectEvent *a=&gObjectEvents[i+1],*o=&gObjectEvents[target+1];
    int dx=o->currentCoords.x-a->currentCoords.x,dy=o->currentCoords.y-a->currentCoords.y;
    int old=Distance(dx,dy),next=Distance(dx-sX[dir],dy-sY[dir]);
    assert(mode==ATLAS_RIVALRY_FLEE ? next>old : next<old && next>=2);
    assert(AtlasBehavior_Action(a,&action) && action==8+dir && sRivalry[i].walk==3);
    assert(!AtlasBehavior_Action(a,&action) && !sRivalry[i].mode);
}
int main(void)
{
    assert(AtlasRivalry_Threatens(SPECIES_POOCHYENA,SPECIES_RATTATA));
    assert(AtlasRivalry_Threatens(SPECIES_POOCHYENA,SPECIES_PIDGEY));
    assert(!AtlasRivalry_Threatens(SPECIES_PIDGEY,SPECIES_POOCHYENA));
    assert(!AtlasRivalry_Threatens(SPECIES_POOCHYENA,SPECIES_ZIGZAGOON));
    for(unsigned fish=0;fish<2;fish++)
    {
        ResetPair(fish);ThinkFar(0);Expect(0,1,ATLAS_RIVALRY_APPROACH);
        assert(sForage.actor[0].appetite==1000 && AtlasDuel_Health(&roster.slots[1].key).hp==ATLAS_FIELD_MAX_HP);
        ResetPair(fish);sForage.actor[1].interest=40;ThinkFar(1);Expect(1,0,ATLAS_RIVALRY_FLEE);
        assert(!sForage.actor[1].interest && sForage.actor[1].avoid>=36 && sWild.brains[1].rest>=24);
        assert(!sWild.brains[1].fear && AtlasDuel_Health(&roster.slots[0].key).hp==ATLAS_FIELD_MAX_HP);
    }
    const u16 territorialOpponents[]={SPECIES_KRABBY,SPECIES_DWEBBLE};
    for(unsigned i=0;i<sizeof territorialOpponents/sizeof territorialOpponents[0];i++)
    {
        u16 species=territorialOpponents[i];
        assert(AtlasRivalry_Threatens(SPECIES_CRAWDAUNT,species));
        assert(!AtlasRivalry_Threatens(species,SPECIES_CRAWDAUNT));
        ResetPair(FALSE);
        Bind(0,SPECIES_CRAWDAUNT,10,10,DIR_EAST,ATLAS_LAYER_SURFACE);
        Bind(1,species,13,10,DIR_WEST,ATLAS_LAYER_SURFACE);
        sForage.actor[0].appetite=0;
        ThinkFar(0);Expect(0,1,ATLAS_RIVALRY_APPROACH);
        assert(sForage.actor[0].appetite==0 && AtlasDuel_Health(&roster.slots[1].key).hp==ATLAS_FIELD_MAX_HP);
        ThinkFar(1);Expect(1,0,ATLAS_RIVALRY_FLEE);
    }
    ResetPair(FALSE);ThinkFar(0);assert(sRivalry[0].mode==2);roster.slots[1].generation++;
    u8 action=0;assert(!AtlasBehavior_Action(&gObjectEvents[1],&action));assert(!sRivalry[0].mode);
    ResetPair(FALSE);wall=1;ThinkFar(0);assert(!sRivalry[0].mode);
    // Appetite does not initiate or prohibit a confrontation, and changing it after
    // the decision cannot revoke the receipt. No food or damage is awarded.
    for (unsigned fish=0;fish<2;fish++)
        for (unsigned hunger=0;hunger<=1200;hunger+=300)
        {
            ResetPair(fish);sForage.actor[0].appetite=hunger;
            ThinkFar(0);
            assert(sForage.actor[0].appetite==hunger);
            sForage.actor[0].appetite=1200-hunger;
            Expect(0,1,ATLAS_RIVALRY_APPROACH);
            assert(sForage.actor[0].appetite==1200-hunger
                && AtlasDuel_Health(&roster.slots[1].key).hp==ATLAS_FIELD_MAX_HP);
        }
    for (unsigned fish=0;fish<2;fish++)
        for (unsigned hunger=0;hunger<=1200;hunger+=300)
        {
            ResetPair(fish);sForage.actor[0].appetite=1200-hunger;sForage.actor[1].appetite=hunger;
            ThinkFar(1);Expect(1,0,ATLAS_RIVALRY_FLEE);
            assert(sForage.actor[0].appetite==1200-hunger && sForage.actor[1].appetite==hunger);
        }
    ResetPair(FALSE);sForage.actor[0].appetite=899;ThinkFar(0);Expect(0,1,ATLAS_RIVALRY_APPROACH);
    ResetPair(FALSE);ThinkFar(0);roster.slots[1].key.layer=ATLAS_LAYER_UNDERWATER;
    assert(!AtlasBehavior_Action(&gObjectEvents[1],&action));
    ResetPair(FALSE);ThinkFar(0);gObjectEvents[2].currentCoords.x=17;
    assert(!AtlasBehavior_Action(&gObjectEvents[1],&action));
    ResetPair(FALSE);sForage.actor[0].interest=40;ThinkFar(0);assert(!sRivalry[0].mode);
    ResetPair(FALSE);ThinkFar(0);sForage.actor[0].interest=40;assert(!AtlasBehavior_Action(&gObjectEvents[1],&action));
    ResetPair(FALSE);sRelations.dense[0][1].calm=FAMILIAR;ThinkFar(0);assert(!sRivalry[0].mode);
    ResetPair(FALSE);roster.slots[1].key.species=SPECIES_ZIGZAGOON;ThinkFar(0);assert(!sRivalry[0].mode);
    ResetPair(FALSE);gObjectEvents[2].currentCoords.x=12;ThinkFar(0);assert(sRivalry[0].mode==2&&!sRivalry[0].walk);
    assert(AtlasBehavior_Action(&gObjectEvents[1],&action)&&action<8&&sRivalry[0].walk==2);
    ResetPair(FALSE);ThinkFar(0);gObjectEvents[2].currentCoords.x=9;assert(!AtlasBehavior_Action(&gObjectEvents[1],&action));
    ResetPair(FALSE);sWild.brains[0].rest=12;ThinkFar(0);assert(!sRivalry[0].mode);
    ResetPair(FALSE);closed=1;ThinkFar(0);assert(!sRivalry[0].mode);
    ResetPair(FALSE);gObjectEvents[2].frozen=TRUE;ThinkFar(0);assert(!sRivalry[0].mode);
    ResetPair(FALSE);ThinkFar(0);closed=1;assert(!AtlasBehavior_Action(&gObjectEvents[1],&action));
    ResetPair(FALSE);ThinkFar(0);locked=1;assert(!AtlasBehavior_Action(&gObjectEvents[1],&action)&&!sRivalry[0].mode);
    ResetPair(TRUE);submerged=FALSE;ThinkFar(0);assert(!sRivalry[0].mode);
    ResetPair(TRUE);gObjectEvents[2].currentCoords.x=11;ThinkFar(0);assert(!sRivalry[0].mode);
    // A new unrelated ordinary movement supersedes the tagged receipt.
    ResetPair(FALSE);ThinkFar(0);assert(AtlasIntent_Offer(&sWild.brains[0].intent,INTENT_FLEE,DIR_SOUTH,TRUE));
    roster.slots[1].generation++;
    assert(!sWild.brains[0].intent.source && AtlasBehavior_Action(&gObjectEvents[1],&action) && action==8+DIR_SOUTH && !sRivalry[0].mode);
    ResetPair(FALSE);ThinkFar(0);AtlasBehavior_LeaveLayer(NULL);assert(!sRivalry[0].mode);
    puts("PASS actual rivalry adapter: land and aquatic intimidation/escape, spacing, stale target, layer, sight, appetite independence, familiarity, legal path");
}
