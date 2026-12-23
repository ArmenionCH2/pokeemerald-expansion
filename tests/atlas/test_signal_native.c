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
    Bind(0,SPECIES_POOCHYENA,5,10,DIR_EAST,ATLAS_LAYER_SURFACE);
    Bind(1,SPECIES_BUNEARY,13,10,DIR_SOUTH,ATLAS_LAYER_SURFACE);
    Bind(2,SPECIES_BUNEARY,13,12,DIR_NORTH,ATLAS_LAYER_SURFACE);
}

static void ResetFish(void)
{
    Reset();
    submerged=TRUE;waterColumn=10;
    Bind(0,SPECIES_SHARPEDO,10,5,DIR_SOUTH,ATLAS_LAYER_UNDERWATER);
    Bind(1,SPECIES_REMORAID,10,13,DIR_SOUTH,ATLAS_LAYER_UNDERWATER);
    Bind(2,SPECIES_MANTINE,10,15,DIR_NORTH,ATLAS_LAYER_UNDERWATER);
}

static void Earn(void)
{
    for(unsigned n=0;n<FAMILIAR;n++)
    {
        ObservePeers(1,&gObjectEvents[2]);
        ObservePeers(2,&gObjectEvents[3]);
    }
    assert(AtlasField_Calm(1,2)==FAMILIAR && AtlasField_Calm(2,1)==FAMILIAR);
}

static void ThinkSlot(unsigned i)
{
    struct ObjectEvent *a=&gObjectEvents[i+1];
    Think(&sWild.brains[i],a,25-a->currentCoords.x,25-a->currentCoords.y,25,25);
}

static void Pending(void)
{
    gObjectEvents[1].currentCoords.x=10;
    gObjectEvents[1].currentCoords.y=10;
    gObjectEvents[2].facingDirection=submerged?DIR_NORTH:DIR_WEST;
    gObjectEvents[3].facingDirection=DIR_EAST;
    ThinkSlot(1);
    assert(sRivalry[1].mode==ATLAS_RIVALRY_FLEE && sRivalry[1].targetSlot==0);
    assert(!AtlasCalls_Peek(&sCalls,AtlasField_Voice(1),AtlasField_Voice(2),ATLAS_CALL_RIVAL));
}
static void Accept(void)
{
    u8 action=0;
    assert(AtlasBehavior_Action(&gObjectEvents[2],&action) && sRivalry[1].walk==3);
}
static unsigned Remaining(void)
{
    return AtlasCalls_Peek(&sCalls,AtlasField_Voice(1),AtlasField_Voice(2),ATLAS_CALL_RIVAL);
}
static void Valid(void){Reset();Earn();Pending();Accept();assert(Remaining()==36);}

int main(void)
{
    Reset();Pending();Accept();assert(!Remaining());
    Reset();
    for(unsigned n=0;n<FAMILIAR;n++) ObservePeers(2,&gObjectEvents[3]);
    assert(AtlasField_Calm(2,1)==FAMILIAR && !AtlasField_Calm(1,2));
    Pending();Accept();assert(!Remaining());

    // No private provisional receipt can emit anything, even with a friend.
    Reset();Earn();Pending();wall=1;
    u8 action=0;
    assert(!AtlasBehavior_Action(&gObjectEvents[2],&action) && !Remaining());
    Reset();Earn();Pending();roster.slots[0].generation++;
    assert(!AtlasBehavior_Action(&gObjectEvents[2],&action) && !Remaining());

    Valid();
    const struct Relation a=*AtlasRelations_Read(&sRelations,1,2),b=*AtlasRelations_Read(&sRelations,2,1);
    // Real behavior decision turns only, with no threat coordinates, fear,
    // damage, food claim, friendship changes, or secondary broadcast.
    ThinkSlot(2);
    assert(sWild.brains[2].intent.direction==DIR_NORTH && !sWild.brains[2].intent.walk);
    assert(!sWild.brains[2].fear && !sWild.brains[2].sight && !sWild.brains[2].noise);
    assert(!sRivalry[2].mode && !Remaining());
    assert(!AtlasCalls_Peek(&sCalls,AtlasField_Voice(2),AtlasField_Voice(1),ATLAS_CALL_RIVAL));
    assert(AtlasBehavior_Action(&gObjectEvents[3],&action) && action==DIR_NORTH);
    assert(!HearRival(2,&gObjectEvents[3]) && !memcmp(&a,AtlasRelations_Read(&sRelations,1,2),sizeof a)
        && !memcmp(&b,AtlasRelations_Read(&sRelations,2,1),sizeof b));

    Reset();Earn();Pending();gObjectEvents[3].currentCoords.y=16;Accept();assert(!Remaining());
    Valid();gObjectEvents[3].currentCoords.y=16;assert(!HearRival(2,&gObjectEvents[3]));
    Valid();sRelations.dense[1][2].wary=MEMORY_TURNS;assert(!HearRival(2,&gObjectEvents[3]));
    Valid();sRelations.dense[1][2].calm=FAMILIAR-1;assert(!HearRival(2,&gObjectEvents[3]));
    Valid();roster.slots[2].generation++;assert(!HearRival(2,&gObjectEvents[3]));
    Valid();roster.slots[1].generation++;assert(!HearRival(2,&gObjectEvents[3]));
    Valid();roster.slots[2].key.layer=ATLAS_LAYER_UNDERWATER;assert(!HearRival(2,&gObjectEvents[3]));
    Valid();roster.slots[2].key.species=SPECIES_REMORAID;assert(!HearRival(2,&gObjectEvents[3]));
    Valid();assert(AtlasDuel_Hit(&roster.slots[2].key,ATLAS_FIELD_MAX_HP-ATLAS_FIELD_INJURY));
    assert(!HearRival(2,&gObjectEvents[3]));
    Valid();for(unsigned t=0;t<36;t++) AtlasCalls_Tick(&sCalls);
    assert(!HearRival(2,&gObjectEvents[3]));
    Valid();AtlasBehavior_LeaveLayer(NULL);assert(!Remaining());

    // Same medium must be actual habitat, not just an aquatic label.
    ResetFish();Earn();Pending();Accept();assert(Remaining()==36);
    ThinkSlot(2);assert(sWild.brains[2].intent.direction==DIR_NORTH && !sWild.brains[2].intent.walk);
    assert(AtlasBehavior_Action(&gObjectEvents[3],&action) && action==DIR_NORTH);
    ResetFish();Earn();Pending();Accept();assert(Remaining()==36);
    gObjectEvents[3].currentCoords.x=11;
    assert(!HearRival(2,&gObjectEvents[3]));

    // Cornered witnesses may sound the warning too, without moving.
    Reset();Earn();closed=TRUE;Pending();
    assert(!sRivalry[1].walk);
    assert(AtlasBehavior_Action(&gObjectEvents[2],&action) && action==DIR_WEST && Remaining()==36);

    // A listener facing its own direct threat gets a native flee decision,
    // not a distracting advisory turn from the other evader.
    Valid();gObjectEvents[3].currentCoords.x=11;gObjectEvents[3].currentCoords.y=10;
    gObjectEvents[3].facingDirection=DIR_WEST;ThinkSlot(2);
    assert(sRivalry[2].mode==ATLAS_RIVALRY_FLEE && Remaining());
    puts("Rival warnings: accepted escape or threat-facing, earned mutual calm, bounded audible advisory, direct danger priority, no rebroadcast, stale/range/layer/health/expiry checks passed");
}
