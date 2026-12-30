#include "behavior_fixture.h"
#define primary sDuel[0]

static void Advance(int frames)
{
    while (frames--) AtlasBehavior_Tick(&roster,longitude,10,NULL,NULL);
}

static void Contest(int reverse, int bold)
{
    // Mirror the roster without changing the individual spawn keys.
    unsigned first = reverse, second = 1 - first;
    AtlasRelations_Reset(&sRelations);
    memset(&sForage,0,sizeof(sForage));
    AtlasBehavior_ResetFarm();
    memset(&sWild,0,sizeof(sWild));
    memset(emote,0,sizeof(emote));
    wall = 0;
    flower = 1;
    gObjectEvents[0].currentCoords.x = 16;
    longitude = 16;
    for (unsigned i=0; i<3; i++)
    {
        struct ObjectEvent *a = &gObjectEvents[i+1];
        a->currentCoords.x = i == first ? 10 : 12;
        a->currentCoords.y = i == 2 ? 11 : 10;
        a->facingDirection = i == first ? DIR_EAST : DIR_WEST;
        roster.slots[i].key.worldX = a->currentCoords.x;
        sWild.brains[i].generation = roster.slots[i].generation;
        sWild.brains[i].temper = bold ? AR_BOLD : AR_TIMID;
        sForage.actor[i].appetite = i == 2 ? 0 : 1200;
        assert(Forage(&sWild.brains[i],a,16-a->currentCoords.x,10-a->currentCoords.y,16,10) == (i!=2));
    }
    ResolvePatch(&roster,16,10);
    assert(sForage.phase == CONTESTED && sForage.wait == 60);
    assert(emote[first] == FOLLOWER_EMOTION_ANGRY + 1);
    assert(sForage.actor[second].avoid == (bold ? 0 : 120));
    if (!bold) assert(emote[second] == FOLLOWER_EMOTION_SURPRISE + 1);
    assert(!Depleted(11,10));
    sForage.wait = 0;
    ResolvePatch(&roster,16,10);
    assert(!sForage.active && Depleted(11,10) && !Depleted(12,10));
    assert(Depleted(11-ATLAS_WORLD_WIDTH,10));
    assert(!sForage.actor[first].appetite && sForage.actor[second].appetite == 1200);
    assert(emote[first] == FOLLOWER_EMOTION_HAPPY + 1);
    ResolvePatch(&roster,16,10);
    assert(sForage.actor[second].appetite && !sOrchard.beds[1].remaining);
    flower = 0;
    Advance(599);
    assert(Depleted(11,10));
    Advance(1);
    assert(!Depleted(11,10));
}

static void Social(void)
{
    struct ObjectEvent *a = &gObjectEvents[1], *peer = &gObjectEvents[2];
    struct Brain *b = &sWild.brains[0];
    struct Relation *memory = &sRelations.dense[0][1];
    AtlasRelations_Reset(&sRelations);
    memset(&sForage,0,sizeof(sForage));
    AtlasBehavior_ResetFarm();
    memset(&sWild,0,sizeof(sWild));
    memset(emote,0,sizeof(emote));
    for (unsigned i=0; i<3; i++) sWild.brains[i].generation = roster.slots[i].generation;
    a->currentCoords.x = 12;
    a->currentCoords.y = peer->currentCoords.y = 10;
    a->facingDirection = DIR_WEST;
    peer->currentCoords.x = 9;
    gObjectEvents[3].currentCoords.x = 25;
    wall = 1;
    for (int t=0; t<12; t++) ObservePeers(0,a);
    assert(!memory->calm);
    wall = 0;
    sWild.brains[1].fear = 1;
    ObservePeers(0,a);
    assert(!memory->calm);
    sWild.brains[1].fear = 0;
    for (int t=0; t<9; t++) ObservePeers(0,a);
    assert(!PeerAction(b,a,FALSE));
    ObservePeers(0,a);
    assert(!sRelations.dense[1][0].calm && PeerAction(b,a,FALSE));
    assert(emote[0] == FOLLOWER_EMOTION_MUSIC+1 && b->intent.direction == DIR_WEST && b->intent.walk);
    assert(!memory->greet);
    peer->currentCoords.x = 10;
    // The same friend remains beside us. Turning away or an obstruction
    // interrupts sight, not the physical meeting; neither is a reunion.
    a->facingDirection = DIR_EAST;
    for (int t=0; t<12; t++) ObservePeers(0,a);
    a->facingDirection = DIR_WEST;
    ObservePeers(0,a);
    assert(memory->calm==FAMILIAR && !memory->greet);
    wall = 1;
    for (int t=0; t<10; t++) ObservePeers(0,a);
    assert(!PeerAction(b,a,FALSE));
    wall = 0;
    ObservePeers(0,a);
    assert(memory->calm==FAMILIAR && !memory->greet);
    // An actual separation needs the normal minimum absence; a short
    // departure cannot cause the same greeting every few turns.
    peer->currentCoords.x = 6;
    for (int t=0; t<9; t++) ObservePeers(0,a);
    peer->currentCoords.x = 10;
    ObservePeers(0,a);
    assert(memory->calm==FAMILIAR && !memory->greet);
    peer->currentCoords.x = 6;
    for (int t=0; t<10; t++) ObservePeers(0,a);
    peer->currentCoords.x = 10;
    ObservePeers(0,a);
    assert(memory->greet);
    sForage.actor[0].quiet = 0;
    b->intent.walk = FALSE;
    assert(PeerAction(b,a,FALSE) && !b->intent.walk && !memory->greet);
    assert(!PeerAction(b,a,FALSE)); // no permanent lock on a neighbor
    // Looking away for the full memory expiry still forgets the individual;
    // the new proximity rule is not permanent friendship.
    a->facingDirection = DIR_EAST;
    for (int t=0; t<MEMORY_TURNS; t++) ObservePeers(0,a);
    assert(!memory->calm && !memory->away && !memory->separated && !memory->greet);
    a->facingDirection = DIR_WEST;
    for (int t=0; t<FAMILIAR; t++) ObservePeers(0,a);
    assert(memory->calm==FAMILIAR && memory->greet);
    sForage.actor[0].quiet=0;
    assert(PeerAction(b,a,FALSE) && !memory->greet);

    // A familiar rival gets a peaceful meal, with stock still consumed once.
    a->facingDirection = DIR_WEST;
    peer->facingDirection = DIR_EAST;
    gObjectEvents[0].currentCoords.x = 16;
    gObjectEvents[0].currentCoords.y = 10;
    flower = 1;
    sForage.actor[0].appetite = 1200;
    sForage.actor[1].appetite = 600;
    assert(Forage(b,a,4,0,16,10));
    assert(Forage(&sWild.brains[1],peer,6,0,16,10));
    ResolvePatch(&roster,16,10);
    assert(sForage.phase == FEEDING && !sForage.actor[1].avoid);
    sForage.wait = 0;
    ResolvePatch(&roster,16,10);
    assert(!sForage.actor[0].appetite && sForage.actor[1].appetite == 600);
    flower = 0;

    // The same pair meets again after a warning. Only the recipient yields.
    Warned(0,1);
    assert(!memory->calm && memory->wary && !sRelations.dense[1][0].wary);
    peer->currentCoords.x = 14;
    a->facingDirection = DIR_EAST;
    sForage.actor[0].quiet = 0;
    b->temper = AR_BOLD;
    assert(!PeerAction(b,a,TRUE));
    b->temper = AR_TIMID;
    assert(PeerAction(b,a,TRUE) && b->intent.direction == DIR_WEST && b->intent.walk);
    assert(emote[0] == FOLLOWER_EMOTION_UPSET+1);
    for (int t=0; t<75; t++) ObservePeers(0,a);
    assert(!PeerAction(b,a,TRUE));
    Warned(0,1);
    sRelations.dense[1][0].calm = FAMILIAR;
    sRelations.dense[0][2].wary = 30;
    roster.slots[1].generation++;
    assert(!PeerAction(b,a,TRUE));
    Advance(1);
    assert(!memory->wary && !sRelations.dense[1][0].calm && sRelations.dense[0][2].wary);
    puts("Wildlife greeting, reunion, peaceful claim, avoidance, expiry and replacement passed");
}

static void Duel(void)
{
    openField = 1;
    AtlasDuel_Reset();
    memset(&sForage,0,sizeof(sForage));
    AtlasBehavior_ResetFarm();
    AtlasRelations_Reset(&sRelations);
    memset(&sWild,0,sizeof(sWild));
    struct ObjectEvent *a = &gObjectEvents[1], *other = &gObjectEvents[2];
    gObjectEvents[0].currentCoords.x = 16;
    gObjectEvents[0].currentCoords.y = 10;
    longitude = 16;
    a->currentCoords.x = 11;
    other->currentCoords.x = 12;
    a->currentCoords.y = other->currentCoords.y = 10;
    a->facingDirection = DIR_EAST;
    other->facingDirection = DIR_WEST;
    flower = 1;
    wall = 0;
    sForage.active = 1;
    sForage.idle = 240;
    sForage.x = 11;
    sForage.y = 10;
    for (unsigned i=0; i<2; i++)
    {
        assert(AtlasActor_MakeSpawnKey(&roster.slots[i].key,0,11+i,10,SPECIES_ZIGZAGOON,34));
        sWild.brains[i].generation = roster.slots[i].generation;
        sWild.brains[i].temper = AR_BOLD;
        sForage.actor[i].appetite = 1200;
        sForage.actor[i].interest = 72;
    }
    struct AtlasActorSpawnKey *target = &roster.slots[1].key;
    ResolvePatch(&roster,16,10);
    assert(primary.action[0].phase == DUEL_WARNING && primary.action[0].remaining == 60);
    for (int t=0; t<107; t++) assert(TickEncounter(&primary, &roster,16,10));
    assert(primary.action[0].phase==DUEL_WINDUP && primary.action[0].remaining==1);
    assert(AtlasDuel_Health(target).hp==12);
    closed = 1;
    assert(!TickEncounter(&primary, &roster,16,10));
    closed = 0;
    other->currentCoords.x++;
    assert(!TickEncounter(&primary, &roster,16,10));
    other->currentCoords.x--;
    wall=1;
    assert(!TickEncounter(&primary, &roster,16,10));
    wall=0;
    sWild.brains[1].fear=1;
    assert(!TickEncounter(&primary, &roster,16,10));
    sWild.brains[1].fear=0;
    roster.slots[1].generation++;
    assert(!TickEncounter(&primary, &roster,16,10));
    EndEncounter(&primary);
    assert(AtlasDuel_Health(target).hp==12);
    // Mirror the field tick that initializes the replacement before admission.
    sWild.brains[1].generation=roster.slots[1].generation;
    AtlasCombat_Begin(&primary, 0,1,11,10);
    for (int t=0; t<108; t++) assert(TickEncounter(&primary, &roster,16,10));
    assert(AtlasDuel_Health(target).hp==9 && primary.action[0].phase==DUEL_RECOVERY);
    for (int t=0; t<83; t++) assert(TickEncounter(&primary, &roster,16,10));
    assert(!TickEncounter(&primary, &roster,16,10));
    EndEncounter(&primary);
    assert(AtlasDuel_Health(target).hp==6 && AtlasDuel_Health(&roster.slots[0].key).hp==9);
    assert(!gSprites[1].x2 && !gSprites[2].x2);
    // Independent releases can overlap and a committed counter survives.
    AtlasDuel_Reset();
    AtlasCombat_Begin(&primary, 0,1,11,10);
    for (int t=0;t<108;t++) assert(TickEncounter(&primary, &roster,16,10));
    assert(primary.action[0].phase==DUEL_RECOVERY && primary.action[1].remaining==12);
    for (int t=0;t<12;t++) assert(TickEncounter(&primary, &roster,16,10));
    assert(AtlasDuel_Health(&roster.slots[0].key).hp==9);
    EndEncounter(&primary);

    // A slower response gets interrupted and retries before the hitter recovers.
    // These tests isolate stationary exchange timing in a one-tile-wide lane.
    // Open-field maneuvering is observed separately, not ignored by a fake clock.
    narrowLane=1;
    AtlasDuel_Reset();
    sWild.brains[1].temper=AR_STEADY;
    AtlasCombat_Begin(&primary, 0,1,11,10);
    for (int t=0;t<108;t++) assert(TickEncounter(&primary, &roster,16,10));
    assert(primary.action[1].phase==DUEL_STAGGER);
    for (int t=0;t<18;t++) assert(TickEncounter(&primary, &roster,16,10));
    assert(primary.action[1].phase==DUEL_WINDUP && primary.action[0].phase==DUEL_RECOVERY);
    assert(AtlasDuel_Health(&roster.slots[0].key).hp==12);
    EndEncounter(&primary);

    // Both second hits land before either injury can cancel its rival.
    AtlasDuel_Reset();
    AtlasCombat_Begin(&primary, 0,1,11,10);
    primary.action[1].remaining=ATLAS_WARNING;
    for (int t=0;t<191;t++) assert(TickEncounter(&primary, &roster,16,10));
    assert(!TickEncounter(&primary, &roster,16,10));
    assert(AtlasDuel_Health(target).hp==6 && AtlasDuel_Health(&roster.slots[0].key).hp==6);
    EndEncounter(&primary);
    puts("Overlapping attacks, interruption, counter timing and simultaneous injury passed");
    struct AtlasActorSpawnKey original=*target;
    target->worldX++;
    assert(AtlasDuel_Health(target).hp==12 && AtlasDuel_Health(&original).hp==6);
    for (int t=0;t<6;t++) AtlasDuel_Second();
    assert(AtlasDuel_Health(&original).hp==7);
    AtlasDuel_Reset();
    for (unsigned i=0;i<6;i++)
    {
        target->worldX=i;
        if (i==5) assert(!AtlasDuel_CanTrade(target,&roster.slots[0].key));
        assert(AtlasDuel_Hit(target,20));
        assert(!AtlasDuel_Hit(target,1));
    }
    target->worldX=6;
    assert(!AtlasDuel_Hit(target,1));
    target->worldX=0;
    assert(AtlasVitals_Gray(AtlasDuel_Health(target))==16);
    for (int t=0;t<85;t++) AtlasDuel_Second();
    assert(AtlasDuel_Health(target).hp==1);
    for (int t=0;t<55;t++) AtlasDuel_Second();
    assert(AtlasDuel_Health(target).hp==12);
    target->worldX=6;
    assert(AtlasDuel_Hit(target,1));
    AtlasDuel_Reset();
    // A wounded bold rock thrower commits at three tiles against a rival
    // that already used its sidestep.
    assert(AtlasActor_MakeSpawnKey(target,0,14,10,SPECIES_ZIGZAGOON,34));
    assert(AtlasActor_MakeSpawnKey(&roster.slots[0].key,0,11,10,SPECIES_GEODUDE,34));
    sWild.brains[1].generation=roster.slots[1].generation;
    other->currentCoords.x=14;
    gObjectEvents[0].active=1;
    gObjectEvents[0].currentCoords.x=13;
    assert(!AtlasField_ClearLane(11,10,3,0,a,other));
    gObjectEvents[0].currentCoords.x=16;
    assert(AtlasField_ClearLane(11,10,3,0,a,other));
    AtlasCombat_Begin(&primary, 0,1,11,10);
    roster.slots[1].generation++;
    assert(!AtlasDuel_Intervene(11,10));
    roster.slots[1].generation--;
    assert(AtlasDuel_Intervene(11,10));
    assert(!primary.active && !sForage.active && sForage.regroup==180);
    sForage.active=1;
    sForage.regroup=0;
    assert(AtlasDuel_Hit(target,4));
    assert(AtlasDuel_Hit(&roster.slots[0].key,4));
    AtlasCombat_Begin(&primary, 0,1,11,10);
    primary.action[1].remaining=150;
    primary.dodgeCooldown[1]=360;
    for(int t=0;t<60;t++) assert(TickEncounter(&primary, &roster,16,10));
    assert(primary.action[0].move==FIELD_ROCK_THROW && primary.action[0].committed && primary.action[0].remaining==72);
    for(int t=0;t<71;t++) assert(TickEncounter(&primary, &roster,16,10));
    assert(!TickEncounter(&primary, &roster,16,10));
    EndEncounter(&primary);
    assert(!AtlasDuel_Health(target).hp && AtlasVitals_Gray(AtlasDuel_Health(target))==22);
    assert(AtlasDuel_Intervene(14,10));
    assert(!AtlasDuel_Intervene(14,10));
    assert(AtlasDuel_Health(target).progress==10);
    for(int t=0;t<10;t++) AtlasDuel_Second();
    assert(AtlasDuel_Health(target).hp==1);
    AtlasDuel_Reset();
    // Same position and HP, different information about the rival.
    struct ObjectEvent *fighters[]={a,other};
    assert(AtlasDuel_Hit(&roster.slots[0].key,4));
    AtlasCombat_Begin(&primary, 0,1,11,10);
    assert(PlanAttack(&primary, &roster,fighters,0));
    assert(!primary.action[0].committed && primary.action[0].remaining==48);
    primary.dodgeCooldown[1]=100;
    primary.action[1].phase=DUEL_WINDUP;
    assert(PlanAttack(&primary, &roster,fighters,0));
    assert(!primary.action[0].committed);
    primary.action[1].phase=DUEL_RECOVERY;
    primary.action[1].missed=1;
    primary.dodgeCooldown[1]=38;
    primary.action[1].remaining=11;
    assert(PlanAttack(&primary, &roster,fighters,0) && primary.action[0].remaining==48);
    primary.action[1].remaining=12;
    assert(PlanAttack(&primary, &roster,fighters,0) && primary.action[0].remaining==40);
    primary.dodgeCooldown[1]=39;
    assert(PlanAttack(&primary, &roster,fighters,0) && primary.action[0].committed);
    sWild.brains[0].temper=AR_STEADY;
    primary.action[1].phase=DUEL_WINDUP;
    assert(PlanAttack(&primary, &roster,fighters,0));
    primary.action[1].phase=DUEL_RECOVERY;
    closed=1;
    assert(PlanAttack(&primary, &roster,fighters,0));
    closed=0;
    assert(!PlanAttack(&primary, &roster,fighters,0));
    assert(sForage.actor[0].avoid==180 && !sForage.actor[0].interest);
    assert(sRetreat[0].direction==DIR_WEST && sRetreat[0].remaining==60);
    EndEncounter(&primary);
    sForage.actor[0].avoid=0;
    sRetreat[0].remaining=0;
    sWild.brains[0].temper=AR_BOLD;
    AtlasDuel_Reset();
    puts("Counter window, probe, charge, incoming threat and safe disengagement passed");
    narrowLane=0;
    // Lead lanes must also clear the strip beside the original path.
    assert(ShotClear(a,other,3,1,DIR_SOUTH));
    gObjectEvents[0].currentCoords.x=13;
    gObjectEvents[0].currentCoords.y=11;
    assert(!ShotClear(a,other,3,1,DIR_SOUTH));
    gObjectEvents[0].currentCoords.x=16;
    gObjectEvents[0].currentCoords.y=10;

    // A failed prediction stays locked even if the defender cannot dodge.
    other->currentCoords.x=13;
    AtlasCombat_Begin(&primary, 0,1,11,10);
    primary.action[1].remaining=150;
    primary.lastDodge[1]=DIR_SOUTH;
    for(int t=0;t<60;t++) assert(TickEncounter(&primary, &roster,16,10));
    assert(primary.action[0].lead==DIR_SOUTH);
    closed=1;
    for(int t=0;t<48;t++) assert(TickEncounter(&primary, &roster,16,10));
    assert(primary.action[0].missed && AtlasDuel_Health(target).hp==12);
    closed=0;
    EndEncounter(&primary);

    // A bold defender reacts to the original lane and moves into the lead.
    sWild.brains[1].temper=AR_BOLD;
    // Simulate native
    // acceptance of the pending step when the decision is issued.
    AtlasCombat_Begin(&primary, 0,1,11,10);
    primary.action[1].remaining=150;
    primary.lastDodge[1]=DIR_SOUTH;
    for (int t=0;t<74;t++) assert(TickEncounter(&primary, &roster,16,10));
    assert(sWild.brains[1].intent.direction==DIR_SOUTH && primary.dodgeCooldown[1]==360);
    other->currentCoords.y++;
    for (int t=0;t<34;t++) assert(TickEncounter(&primary, &roster,16,10));
    assert(AtlasDuel_Health(target).hp==8 && !primary.action[0].missed);
    sWild.brains[1].temper=AR_STEADY; // restore the subsequent cooperative fixtures
    EndEncounter(&primary);
    other->currentCoords.y--;
    AtlasDuel_Reset();

    struct ObjectEvent *ally=&gObjectEvents[3];
    ally->currentCoords.x=14;
    ally->currentCoords.y=10;
    ally->facingDirection=DIR_WEST;
    sWild.brains[2].generation=roster.slots[2].generation;
    sWild.brains[2].temper=AR_STEADY;
    sRelations.dense[2][0].calm=FAMILIAR;
    AtlasCombat_Begin(&primary, 0,1,11,10);
    sRelations.dense[2][1].calm=FAMILIAR;
    assert(Flanker(&primary, &roster,0,1,other,2,0)<0);
    sRelations.dense[2][1].calm=0;
    assert(Flanker(&primary, &roster,0,1,other,2,0)==2);
    primary.action[1].remaining=150;
    primary.dodgeCooldown[1]=360;
    for(int t=0;t<107;t++) assert(TickEncounter(&primary, &roster,16,10));
    assert(AtlasCombat_Supporting(&primary, 2) && primary.support.action.remaining==1);
    assert(gSprites[3].x2<0 && AtlasDuel_Health(target).hp==12);
    assert(!TickEncounter(&primary, &roster,16,10));
    assert(AtlasDuel_Health(target).hp==6);
    EndEncounter(&primary);
    assert(!gSprites[3].x2 && !AtlasCombat_Supporting(&primary, 2));
    AtlasDuel_Reset();

    // Test a third independent clock and a ranged helper's locked shot.
    struct ObjectEvent *group[]={a,other};
    assert(AtlasActor_MakeSpawnKey(&roster.slots[2].key,0,15,10,SPECIES_WINGULL,34));
    ally->currentCoords.x=15;
    AtlasCombat_Begin(&primary, 0,1,11,10);
    primary.elapsed=60;
    sRelations.dense[2][1].calm=FAMILIAR;
    assert(!Supporter(&primary, &roster,group));
    sRelations.dense[2][1].calm=0;
    sWild.brains[2].temper=AR_TIMID;
    assert(!Supporter(&primary, &roster,group));
    sWild.brains[2].temper=AR_BOLD;
    assert(Supporter(&primary, &roster,group)==ally);
    SupportPlan(&primary, &roster,group,ally,FALSE);
    assert(primary.support.action.phase==DUEL_WINDUP);
    int shotX,shotY;
    unsigned frame, damage[2]={0};
    assert(AtlasDuel_Shot(2,roster.slots[2].generation,&shotX,&shotY,&frame));
    assert(shotX==-32 && !shotY && frame==25);
    for (int t=0;t<36;t++) assert(TickEncounter(&primary, &roster,16,10));
    assert(AtlasDuel_Health(target).hp==10 && primary.support.action.remaining==96);
    assert(!AtlasDuel_Shot(2,roster.slots[2].generation,&shotX,&shotY,&frame));
    assert(AtlasDuel_Intervene(15,10) && !primary.active);
    sForage.active=1;
    sForage.regroup=0;
    AtlasDuel_Reset();

    // Lone fighter can punish an exposed helper without redirecting its
    // shot to the principal. Keep the two legal lanes perpendicular.
    struct AtlasActorSpawnKey saved=*target;
    assert(AtlasActor_MakeSpawnKey(target,0,13,10,SPECIES_AZURILL,34));
    ally->currentCoords.x=13;
    ally->currentCoords.y=8;
    ally->facingDirection=DIR_SOUTH;
    other->facingDirection=DIR_WEST;
    struct AtlasActorSpawnKey *peerKey=&roster.slots[2].key;
    for (unsigned scenario=0;scenario<5;scenario++)
    {
        AtlasCombat_Begin(&primary, 0,1,11,10);
        primary.elapsed=60;
        assert(Supporter(&primary, &roster,group)==ally);
        primary.support.action=(struct AtlasAction){.phase=DUEL_RECOVERY,.remaining=96};
        assert(!ExposedSupport(&primary, a,0,STYLE_WATER,FALSE));
        assert(!ExposedSupport(&primary, other,1,STYLE_CLOSE,FALSE));
        if (scenario==0)
        {
            assert(AtlasDuel_Hit(&roster.slots[0].key,3));
            assert(PlanAttack(&primary, &roster,group,1) && !primary.action[1].targetsSupport);
            EndEncounter(&primary);
            AtlasDuel_Reset();
            continue;
        }
        if (scenario==1) assert(AtlasDuel_Hit(peerKey,3));
        assert(PlanAttack(&primary, &roster,group,1));
        assert(primary.action[1].targetsSupport && primary.action[1].aimY==-2);
        if (scenario==2) ally->currentCoords.x++;
        if (scenario==3) roster.slots[2].generation++;
        if (scenario==4)
        {
            // A simultaneous shot from the other side must resolve too.
            primary.action[0]=(struct AtlasAction){.phase=DUEL_WINDUP,.move=FIELD_WATER_GUN,
                .remaining=40,.aimX=2};
            primary.dodgeCooldown[1]=360;
        }
        for (int t=0;t<40;t++) assert(TickEncounter(&primary, &roster,16,10));
        if (scenario==2) ally->currentCoords.x--;
        if (scenario==3) roster.slots[2].generation--;
        assert(AtlasDuel_Health(&roster.slots[0].key).hp==12);
        assert(AtlasDuel_Health(target).hp==(scenario==4 ? 9 : 12));
        assert(AtlasDuel_Health(peerKey).hp==(scenario==1 ? 6 : scenario==4 ? 9 : 12));
        assert(primary.action[1].missed==(scenario==2 || scenario==3));
        if (scenario==1) assert(primary.support.lost && sRetreat[2].remaining==120);
        EndEncounter(&primary);
        AtlasDuel_Reset();
    }
    *target=saved;
    ally->currentCoords.x=15;
    ally->currentCoords.y=10;
    ally->facingDirection=DIR_WEST;
    sRetreat[2].remaining=0;
    puts("Helper targeting, finish priority, stale aim, retreat and concurrent damage passed");

    // A sidestep defeats the shot. A replacement cannot inherit the action.
    AtlasCombat_Begin(&primary, 0,1,11,10);
    primary.elapsed=60;
    assert(Supporter(&primary, &roster,group)==ally);
    SupportPlan(&primary, &roster,group,ally,FALSE);
    other->currentCoords.y++;
    for (int t=0;t<36;t++) SupportResolve(&primary, group,ally,damage,NULL);
    assert(!damage[0] && !damage[1]);
    other->currentCoords.y--;
    primary.support.action.remaining=0;
    SupportPlan(&primary, &roster,group,ally,FALSE);
    roster.slots[2].generation++;
    assert(!Supporter(&primary, &roster,group) && primary.support.lost);
    roster.slots[2].generation--;
    assert(!Supporter(&primary, &roster,group));
    EndEncounter(&primary);

    // Protect either side. Move towards a threatened friend, then absorb
    // two points once, even if the rival keeps attacking during cooldown.
    ally->currentCoords.x=15;
    sWild.brains[2].temper=AR_STEADY;
    sRelations.dense[2][0].calm=0;
    sRelations.dense[2][1].calm=FAMILIAR;
    AtlasCombat_Begin(&primary, 0,1,11,10);
    primary.elapsed=60;
    primary.action[0].phase=DUEL_WINDUP;
    assert(Supporter(&primary, &roster,group)==ally && primary.support.side==1);
    SupportPlan(&primary, &roster,group,ally,TRUE);
    assert(!primary.support.action.remaining);
    SupportPlan(&primary, &roster,group,ally,FALSE);
    assert(sWild.brains[2].intent.direction==DIR_WEST && sWild.brains[2].intent.walk);
    ally->currentCoords.x=14;
    for (int t=0;t<22;t++) SupportResolve(&primary, group,ally,damage,NULL);
    SupportPlan(&primary, &roster,group,ally,FALSE);
    assert(primary.support.action.phase==DUEL_GUARD);
    damage[0]=4;
    SupportResolve(&primary, group,ally,damage,NULL);
    assert(damage[0]==2 && primary.support.action.remaining==96);
    SupportResolve(&primary, group,ally,damage,NULL);
    assert(damage[0]==2);
    EndEncounter(&primary);
    // A perpendicular body block needs a real native step. Compare arrival,
    // failed reservation, injury on impact, and a helper lost in transit.
    for (unsigned scenario=0;scenario<4;scenario++)
    {
        ally->currentCoords.x=12;
        ally->currentCoords.y=9;
        ally->facingDirection=DIR_SOUTH;
        AtlasCombat_Begin(&primary, 0,1,11,10);
        primary.elapsed=60;
        assert(Supporter(&primary, &roster,group)==ally);
        primary.action[0]=(struct AtlasAction){.phase=DUEL_WINDUP,.move=FIELD_ROCK_THROW,
            .remaining=48,.aimX=2};
        assert(!TryBlock(&primary, &roster,group,ally)); // Healthy friend.
        assert(AtlasDuel_Hit(target,4));
        assert(!TryBlock(&primary, &roster,group,ally)); // Friend can dodge.
        primary.dodgeCooldown[1]=90;
        closed=1;
        assert(!TryBlock(&primary, &roster,group,ally));
        // The shooter's old tile can still be reserved while backing up.
        // Wait for it to clear, but never bypass collision on the actual step.
        primary.action[0].phase=DUEL_POSITION;
        SupportPlan(&primary, &roster,group,ally,FALSE);
        assert(!sWild.brains[2].intent.walk && !primary.support.action.remaining);
        primary.action[0].phase=DUEL_WINDUP;
        closed=0;
        if (scenario==2) assert(AtlasDuel_Hit(peerKey,2));
        SupportPlan(&primary, &roster,group,ally,FALSE);
        assert(primary.support.action.phase==DUEL_BLOCK && sWild.brains[2].intent.direction==DIR_SOUTH);
        assert(!primary.action[0].targetsSupport);
        if (scenario==0 || scenario==2) ally->currentCoords.y++;
        if (scenario==3) sWild.brains[2].fear=1;
        for (int t=0;t<47;t++) assert(TickEncounter(&primary, &roster,16,10));
        bool arrived=scenario==0 || scenario==2;
        assert(primary.action[0].targetsSupport==arrived);
        assert(primary.action[0].aimX==(arrived ? 1 : 2));
        assert(TickEncounter(&primary, &roster,16,10)==arrived);
        assert(AtlasDuel_Health(target).hp==(arrived ? 8 : 4));
        assert(AtlasDuel_Health(peerKey).hp==(scenario==2 ? 6 : arrived ? 8 : 12));
        if (!scenario) assert(sWild.brains[2].intent.direction==DIR_NORTH && primary.support.action.remaining==96);
        if (scenario==2) assert(!AtlasCombat_Supporting(&primary, 2) && sRetreat[2].remaining==120);
        EndEncounter(&primary);
        sWild.brains[2].fear=0;
        sRetreat[1].remaining=sRetreat[2].remaining=0;
        AtlasDuel_Reset();
    }
    // An outmatched friend yields while the helper is present.
    ally->currentCoords.x=15;
    ally->currentCoords.y=10;
    ally->facingDirection=DIR_WEST;
    AtlasCombat_Begin(&primary, 0,1,11,10);
    primary.elapsed=60;
    assert(Supporter(&primary, &roster,group)==ally);
    assert(AtlasDuel_Hit(target,4));
    assert(!PlanAttack(&primary, &roster,group,1));
    EndEncounter(&primary);
    assert(primary.support.escort==60 && Escort(2,ally));
    assert(!sWild.brains[2].intent.walk); // Leave the east exit open.
    ally->currentCoords.x=14;
    assert(Escort(2,ally) && sWild.brains[2].intent.walk && !sX[sWild.brains[2].intent.direction]);
    ally->currentCoords.x=13;
    ally->currentCoords.y=8;
    ally->facingDirection=DIR_SOUTH;
    assert(Escort(2,ally) && sWild.brains[2].intent.walk && sWild.brains[2].intent.direction==DIR_SOUTH);
    ally->currentCoords.y=9;
    assert(Escort(2,ally) && !sWild.brains[2].intent.walk);
    roster.slots[1].generation++;
    assert(!Escort(2,ally) && !primary.support.escort);
    roster.slots[1].generation--;
    AtlasDuel_Reset();
    sForage.actor[1].avoid=0;
    sRetreat[1].remaining=0;
    puts("Withdrawal escort, exit clearance, follow distance and generation invalidation passed");
    puts("Rescue eligibility, path shortening, failed reservation, fear and injury passed");
    sRelations.dense[2][1].calm=0;
    sRelations.dense[2][0].calm=FAMILIAR;
    puts("Group recruitment, coordinated hit, independent shot, guard, intervention and stale slot passed");
    // North is nearer the food, but east pins the rival against an ally.
    a->currentCoords.x=12;
    a->currentCoords.y=11;
    ally->currentCoords.x=13;
    ally->currentCoords.y=9;
    ally->facingDirection=DIR_SOUTH;
    struct ObjectEvent *pair[]={a,other};
    AtlasCombat_Begin(&primary, 0,1,11,10);
    assert(Maneuver(&primary, pair,0,STYLE_CLOSE,12,FALSE));
    assert(sWild.brains[0].intent.direction==DIR_EAST);
    EndEncounter(&primary);
    sRelations.dense[2][0].calm=0;
    AtlasCombat_Begin(&primary, 0,1,11,10);
    assert(Maneuver(&primary, pair,0,STYLE_CLOSE,12,FALSE));
    assert(sWild.brains[0].intent.direction==DIR_NORTH);
    EndEncounter(&primary);
    puts("Lead lane, failed prediction, neutral peer and flank positioning passed");
    puts("Duel timing, cancellation, recoil cleanup, wound identity, capacity and gray recovery passed");
}

static void Calls(void)
{
    ClearDanger(); // independent scene after the preceding committed injury
    memset(&sCalls,0,sizeof(sCalls));
    AtlasRelations_Reset(&sRelations);
    struct ObjectEvent *a=&gObjectEvents[1], *listener=&gObjectEvents[3];
    for (unsigned i=0;i<3;i++)
    {
        sWild.brains[i]=(struct Brain){.generation=roster.slots[i].generation};
        gObjectEvents[i+1].currentCoords.x=10+i;
        gObjectEvents[i+1].currentCoords.y=10;
    }
    struct AtlasActorHandle from=AtlasField_Voice(0), to=AtlasField_Voice(2), replacement=to;
    replacement.generation++;
    sRelations.dense[2][0].calm=FAMILIAR;
    sRelations.dense[1][0].calm=FAMILIAR;
    AtlasField_CallPeers(0,ATLAS_CALL_STRIKE,48);
    for (int t=0;t<8;t++) AtlasCalls_Tick(&sCalls);
    assert(!AtlasCalls_Receive(&sCalls,from,replacement,ATLAS_CALL_STRIKE));
    assert(!AtlasCalls_Receive(&sCalls,from,to,ATLAS_CALL_HELP));
    assert(AtlasCalls_Receive(&sCalls,from,to,ATLAS_CALL_STRIKE)==40);
    assert(!AtlasCalls_Receive(&sCalls,from,to,ATLAS_CALL_STRIKE));
    assert(AtlasCalls_Receive(&sCalls,from,AtlasField_Voice(1),ATLAS_CALL_STRIKE)==40);
    assert(!AtlasCalls_Receive(&sCalls,from,from,ATLAS_CALL_STRIKE));
    AtlasField_CallPeers(0,ATLAS_CALL_HELP,2);
    AtlasCalls_Tick(&sCalls);
    AtlasCalls_Tick(&sCalls);
    assert(!AtlasCalls_Receive(&sCalls,from,to,ATLAS_CALL_HELP));
    AtlasField_CallPeers(0,ATLAS_CALL_STRIKE,48);
    AtlasCalls_Cancel(&sCalls,from,ATLAS_CALL_STRIKE);
    assert(!AtlasCalls_Receive(&sCalls,from,to,ATLAS_CALL_STRIKE));
    AtlasField_CallPeers(0,ATLAS_CALL_STRIKE,48);
    AtlasField_CallPeers(0,ATLAS_CALL_RETREAT,60);
    AtlasCalls_Cancel(&sCalls,from,ATLAS_CALL_STRIKE);
    assert(AtlasCalls_Receive(&sCalls,from,to,ATLAS_CALL_RETREAT)==60);

    // Only those present and familiar at emission can hear the call.
    listener->currentCoords.x=16;
    AtlasField_CallPeers(0,ATLAS_CALL_ALARM,36);
    listener->currentCoords.x=15;
    assert(!HearAlarm(2,listener));
    sRelations.dense[2][0].calm=0;
    AtlasField_CallPeers(0,ATLAS_CALL_ALARM,36);
    sRelations.dense[2][0].calm=FAMILIAR;
    assert(!HearAlarm(2,listener));

    // A real sighting sends an alarm even when icons are rate limited.
    sForage.actor[0].quiet=100;
    sForage.actor[0].priority=FOLLOWER_EMOTION_SURPRISE;
    sForage.actor[2].quiet=100;
    a->facingDirection=DIR_EAST;
    listener->facingDirection=DIR_EAST;
    sWild.brains[0].temper=AR_TIMID;
    int icon=emote[0];
    submerged=TRUE;
    Think(&sWild.brains[0],a,1,0,11,10);
    assert(!sWild.brains[0].fear && !sWild.brains[0].sight);
    submerged=FALSE;
    Think(&sWild.brains[0],a,1,0,11,10);
    assert(sWild.brains[0].fear && emote[0]==icon);
    Think(&sWild.brains[2],listener,-4,0,11,10);
    assert(sWild.brains[2].intent.direction==DIR_WEST && !sWild.brains[2].intent.walk);
    assert(!sWild.brains[2].fear && !sWild.brains[2].sight && !HearAlarm(2,listener));
    assert(!AtlasCalls_Receive(&sCalls,to,from,ATLAS_CALL_ALARM));
    // A call for help can turn a peer around. Joining still requires sight.
    struct ObjectEvent *pair[]={a,&gObjectEvents[2]};
    sWild.brains[0].fear=0;
    sWild.brains[2].temper=AR_STEADY;
    sWild.brains[2].intent.direction=DIR_NONE;
    AtlasCombat_Begin(&primary, 0,1,10,10);
    primary.elapsed=60;
    assert(!Supporter(&primary, &roster,pair) && sWild.brains[2].intent.direction==DIR_WEST);
    listener->facingDirection=DIR_WEST;
    assert(Supporter(&primary, &roster,pair)==listener);
    EndEncounter(&primary);
    puts("Peer calls: audience, timing, cancellation, quiet alarm and no false sight passed");
}

static void FoodCalls(void)
{
    memset(&sWild,0,sizeof(sWild));
    memset(&sForage,0,sizeof(sForage));
    memset(&sCalls,0,sizeof(sCalls));
    memset(sDuel,0,sizeof(sDuel));
    memset(sRetreat,0,sizeof(sRetreat));
    memset(emote,0,sizeof(emote));
    AtlasRelations_Reset(&sRelations);
    AtlasBehavior_ResetFarm();
    AtlasDuel_Reset();
    sPublished=sInTick=FALSE;
    wall=waterColumn=0;
    flower=1;
    submerged=FALSE;
    longitude=26;
    gObjectEvents[0].currentCoords.x=26;
    gObjectEvents[0].currentCoords.y=10;
    for (unsigned i=0;i<3;i++)
    {
        roster.slots[i]=(struct AtlasActorAdmissionSlot){.generation=10+i,.localId=100+i,
            .state=ATLAS_ACTOR_LIVE,.bound=TRUE,.binding={.objectEventId=i+1,.spriteId=i+1}};
        gObjectEvents[i+1]=(struct ObjectEvent){.active=1,.localId=100+i,.spriteId=i+1,
            .currentCoords={i==0 ? 10 : i==1 ? 14 : 12,10},.facingDirection=DIR_EAST};
        gSprites[i+1].inUse=1;
        gSprites[i+1].data[0]=i+1;
        assert(AtlasActor_MakeSpawnKey(&roster.slots[i].key,0,10+i,10,SPECIES_ZIGZAGOON,34));
        sWild.brains[i].generation=roster.slots[i].generation;
        sForage.actor[i].appetite=1200;
    }
    struct ObjectEvent *speaker=&gObjectEvents[1], *listener=&gObjectEvents[3];
    sRelations.dense[2][0].calm=FAMILIAR;
    struct AtlasActorHandle from=AtlasField_Voice(0), to=AtlasField_Voice(2);
    speaker->facingDirection=DIR_WEST;
    assert(!Forage(&sWild.brains[0],speaker,16,0,26,10));
    assert(!AtlasCalls_Peek(&sCalls,from,to,ATLAS_CALL_FOOD));
    speaker->facingDirection=DIR_EAST;
    assert(Forage(&sWild.brains[0],speaker,16,0,26,10));
    assert(AtlasCalls_Peek(&sCalls,from,to,ATLAS_CALL_FOOD)==48);
    assert(!AtlasCalls_Peek(&sCalls,from,AtlasField_Voice(1),ATLAS_CALL_FOOD));
    sForage.actor[2].appetite=BERRY_HUNGRY-1;
    assert(!HearFood(2,listener));
    assert(AtlasCalls_Peek(&sCalls,from,to,ATLAS_CALL_FOOD)==48);
    sForage.actor[2].appetite=BERRY_HUNGRY;
    Think(&sWild.brains[2],listener,14,0,26,10);
    assert(sWild.brains[2].intent.direction==DIR_WEST && !sWild.brains[2].intent.walk);
    assert(!sWild.brains[2].sight && !sWild.brains[2].fear && !sForage.actor[2].interest);
    assert(!HearFood(2,listener) && !Depleted(11,10));
    listener->facingDirection=DIR_WEST;
    Think(&sWild.brains[2],listener,14,0,26,10);
    assert(sForage.actor[2].interest==72 && !Depleted(11,10));
    puts("PASS food discovery: emitted from sight, familiar hungry cue only, no omniscient claim");
}

int main(void)
{
    struct ObjectEvent *a = &gObjectEvents[1];
    struct Brain *b = &sWild.brains[0];
    u8 action = 0;
    for (int i = 0; i < 3; i++)
    {
        roster.slots[i] = (struct AtlasActorAdmissionSlot){
            .generation = 1, .localId = 100+i, .state = ATLAS_ACTOR_LIVE,
            .bound = TRUE, .binding = {.objectEventId = i+1, .spriteId = i+1}};
        assert(AtlasActor_MakeSpawnKey(&roster.slots[i].key,0,10,10+i,SPECIES_ZIGZAGOON,34));
        gObjectEvents[i+1] = (struct ObjectEvent){.active=1, .localId=100+i, .spriteId=i+1,
            .currentCoords={10,10+i}, .facingDirection=DIR_EAST};
        gSprites[i+1].inUse = 1;
        gSprites[i+1].data[0] = i+1;
    }
    gObjectEvents[0].currentCoords.x = 14;
    gObjectEvents[0].currentCoords.y = 10;
    wall = 1;
    Advance(12);
    assert(!b->sight && !b->noise && !b->intent.direction);
    gPlayerAvatar.tileTransitionState = T_TILE_TRANSITION;
    Advance(1);
    gPlayerAvatar.tileTransitionState = T_TILE_CENTER;
    Advance(1);
    assert(!b->noise);
    gPlayerAvatar.flags = PLAYER_AVATAR_FLAG_DASH;
    gPlayerAvatar.tileTransitionState = T_TILE_TRANSITION;
    Advance(1);
    gPlayerAvatar.tileTransitionState = T_TILE_CENTER;
    Advance(1);
    assert(b->noise == 36 && !b->sight && !b->fear && !sWild.brains[2].noise);
    a->facingDirection = DIR_WEST;
    gPlayerAvatar.tileTransitionState = T_NOT_MOVING;
    Advance(9);
    assert(AtlasBehavior_Action(a, &action) && action == DIR_EAST && !b->sight);
    assert(!AtlasBehavior_Action(a, &action));

    wall = 0;
    a->facingDirection = DIR_EAST;
    Advance(12);
    // Farther and peripheral silhouettes require repeated looks; none sees
    // through the earlier wall. All three are within the clear frontal cone.
    Advance(36);
    for (int i = 0; i < 3; i++) assert(sWild.brains[i].sight);
    gObjectEvents[0].currentCoords.x = 11;
    longitude = ATLAS_WORLD_WIDTH - 1;
    closed = 1;
    Advance(12);
    assert(b->fear && !b->intent.walk);
    closed = 0;
    Advance(12);
    assert(b->intent.walk && b->intent.direction == DIR_WEST);
    closed = 1;
    assert(AtlasBehavior_Action(a, &action) && action == DIR_WEST);
    closed = 0;
    wall = 1;
    longitude = 0;
    gObjectEvents[0].currentCoords.x = 12;
    Advance(12);
    assert(AtlasBehavior_Action(a, &action) && action == 8 + DIR_WEST);
    Advance(108);
    assert(!b->sight && !b->fear);
    b->intent.direction = DIR_WEST;
    locked = 1;
    assert(!AtlasBehavior_Action(a, &action));
    locked = 0;
    b->noise = 30;
    b->intent.direction = DIR_WEST;
    gSprites[1].data[0] = 3;
    assert(!AtlasBehavior_Action(a, &action));
    gSprites[1].data[0] = 1;
    roster.slots[0].generation++;
    assert(!AtlasBehavior_Action(a, &action));
    Advance(1);
    assert(!b->noise && !b->intent.direction && b->generation == 2);
    for (int reverse=0; reverse<2; reverse++)
        for (int bold=0; bold<2; bold++) Contest(reverse,bold);
    Social();
    Duel();
    Calls();
    FoodCalls();
    puts("Wildlife competition, warning, temperament, single harvest and renewal passed");
    puts("Wildlife scheduling, noise, sight, escape, wrap, expiry and stale ownership passed");
}
