#include "behavior_fixture.h"

#define primary sDuel[0]

static void Bind(unsigned i,u16 species,int x,int y,u8 face)
{
    unsigned n=i+1;
    struct AtlasActorSpawnKey key;
    assert(AtlasActor_MakeSpawnKey(&key,17,x,y,species,34));
    roster.slots[i]=(struct AtlasActorAdmissionSlot){.key=key,.generation=n,
        .state=ATLAS_ACTOR_LIVE,.localId=100+i,.bound=TRUE,.binding={.objectEventId=n,.spriteId=n}};
    gObjectEvents[n]=(struct ObjectEvent){.active=1,.localId=100+i,.spriteId=n,
        .currentCoords={x,y},.previousCoords={x,y},.facingDirection=face};
    gSprites[n].inUse=1;
    gSprites[n].data[0]=n;
    sWild.brains[i].generation=n;
    sWild.brains[i].temper=AR_BOLD;
}

static void Reset(u16 principal,u16 helper)
{
    memset(&roster,0,sizeof roster);
    memset(gObjectEvents,0,sizeof gObjectEvents);
    memset(gSprites,0,sizeof gSprites);
    memset(&sWild,0,sizeof sWild);
    memset(&sForage,0,sizeof sForage);
    memset(sGroup,0,sizeof sGroup);
    memset(sRivalry,0,sizeof sRivalry);
    memset(&sRelations,0,sizeof sRelations);
    memset(&sCalls,0,sizeof sCalls);
    memset(sRetreat,0,sizeof sRetreat);
    memset(sDuel,0,sizeof sDuel);
    AtlasBehavior_ResetFarm();
    AtlasDuel_Reset();
    gAtlasWorldSeed=17;
    sForage.seed=17;
    wall=closed=locked=flower=landCover=waterColumn=0;
    openField=1;
    submerged=FALSE;
    sInTick=sPublished=FALSE;
    gObjectEvents[0]=(struct ObjectEvent){.active=1,.isPlayer=1,.currentCoords={25,25}};
    Bind(0,principal,11,10,DIR_EAST);
    Bind(1,SPECIES_GEODUDE,13,10,DIR_WEST);
    Bind(2,helper,11,9,DIR_SOUTH);
}

static void Earn(bool reciprocal)
{
    for(unsigned t=0;t<FAMILIAR;t++)
    {
        ObservePeers(2,&gObjectEvents[3]);
        if(reciprocal) ObservePeers(0,&gObjectEvents[1]);
    }
    // The fixture delays the unrelated rival outside visual range while
    // familiarity is earned, returning it for the encounter below.
    assert(AtlasField_Calm(2,0)==FAMILIAR);
    assert(AtlasField_Calm(0,2)==(reciprocal?FAMILIAR:0));
}

static void Meet(bool reciprocal)
{
    // Different native actors observe one another, with no species bond or
    // relationship writes from the fixture. The third actor arrives later.
    gObjectEvents[2].currentCoords.x=25;
    gObjectEvents[1].facingDirection=DIR_NORTH;
    Earn(reciprocal);
    gObjectEvents[1].facingDirection=DIR_EAST;
    gObjectEvents[2].currentCoords.x=13;
}

static void Begin(void)
{
    AtlasCombat_Begin(&primary,0,1,11,10);
    assert(primary.active);
    primary.elapsed=ATLAS_WARNING;
    primary.action[0]=(struct AtlasAction){.phase=DUEL_RECOVERY,.remaining=100};
    primary.action[1]=(struct AtlasAction){.phase=DUEL_WINDUP,.remaining=12,.move=FIELD_ROCK_THROW,.aimX=-2};
}

int main(void)
{
    struct ObjectEvent *actors[]={&gObjectEvents[1],&gObjectEvents[2]};
    struct ObjectEvent *helper=&gObjectEvents[3];

    Reset(SPECIES_LITLEO,SPECIES_PYROAR);
    Begin();
    // Compatible species do not automatically become support allies.
    assert(!Supporter(&primary,&roster,actors));
    assert(!primary.support.active);

    Reset(SPECIES_LITLEO,SPECIES_PYROAR);
    Meet(FALSE);
    Begin();
    assert(Supporter(&primary,&roster,actors)==helper);
    assert(!PrideProtection(&primary,&roster,actors,helper)); // Generic individual familiarity, not the new trait.
    SupportPlan(&primary,&roster,actors,helper,FALSE);
    assert(primary.support.action.phase!=DUEL_GUARD);

    Reset(SPECIES_PYROAR,SPECIES_LITLEO);
    Meet(TRUE);
    Begin();
    assert(Supporter(&primary,&roster,actors)==helper);
    assert(!PrideProtection(&primary,&roster,actors,helper)); // Not the reverse direction.

    Reset(SPECIES_LITLEO,SPECIES_PYROAR);
    Meet(TRUE);
    Begin();
    assert(Supporter(&primary,&roster,actors)==helper);
    assert(PrideProtection(&primary,&roster,actors,helper));
    // A healthy, bold helper guards rather than attacking, then absorbs
    // two damage through the normal combat release, without damaging the
    // opponent or receiving any food/health reward itself.
    assert(AtlasDuel_Health(&roster.slots[0].key).hp==ATLAS_FIELD_MAX_HP);
    SupportPlan(&primary,&roster,actors,helper,FALSE);
    assert(primary.support.action.phase==DUEL_GUARD);
    assert(emote[2]==FOLLOWER_EMOTION_LOVE+1);
    for(unsigned t=0;t<12;t++) assert(AtlasCombat_TickAt(&primary,&roster,11,10));
    assert(AtlasDuel_Health(&roster.slots[0].key).hp==ATLAS_FIELD_MAX_HP-2);
    assert(AtlasDuel_Health(&roster.slots[1].key).hp==ATLAS_FIELD_MAX_HP);
    assert(AtlasDuel_Health(&roster.slots[2].key).hp==ATLAS_FIELD_MAX_HP);
    assert(primary.support.action.phase==DUEL_RECOVERY && primary.support.action.remaining==96);
    assert(sForage.actor[2].appetite==0);

    // The receipt is valid only for the current helper and the real threat.
    for(unsigned n=0;n<9;n++)
    {
        Reset(SPECIES_LITLEO,SPECIES_PYROAR);
        Meet(TRUE);
        Begin();
        assert(Supporter(&primary,&roster,actors)==helper);
        switch(n)
        {
        case 0: primary.action[1].phase=DUEL_RECOVERY;break;
        case 1: primary.action[1].targetsSupport=TRUE;break;
        case 2: primary.action[1].missed=TRUE;break;
        case 3: sRelations.dense[0][2].wary=1;break;
        case 4: sRelations.dense[2][0].wary=1;break;
        case 5: sRelations.dense[0][2].calm=0;break;
        case 6: helper->facingDirection=DIR_WEST;break; // Litleo visible sideways, opponent behind.
        case 7: roster.slots[2].generation++;break;
        case 8: roster.slots[2].key.layer=ATLAS_LAYER_UNDERWATER;break;
        }
        assert(!PrideProtection(&primary,&roster,actors,helper));
        if(n==7 || n==8) assert(!Supporter(&primary,&roster,actors));
    }

    // No special enlistment on behalf of both contenders or a frightened,
    // wounded or inactive helper, even when the pair has met before.
    for(unsigned n=0;n<5;n++)
    {
        Reset(SPECIES_LITLEO,SPECIES_PYROAR);
        Meet(TRUE);
        Begin();
        switch(n)
        {
        case 0: sRelations.dense[2][1].calm=FAMILIAR;break;
        case 1: sWild.brains[2].fear=1;break;
        case 2: assert(AtlasDuel_Hit(&roster.slots[2].key,8));break;
        case 3: helper->active=FALSE;break;
        case 4: submerged=TRUE;break;
        }
        assert(!Supporter(&primary,&roster,actors));
    }

    puts("Pride guard: earned, directional, visible threat; guarded native hit and eligibility refusals passed");
}
