// Same production field and combat logic as the three-actor suite, with
// ten host slots so two pairs can fight at the same time.
#include "behavior_fixture.h"

static int GetCollisionInDirection(struct ObjectEvent *a, int dir)
{
    return FALSE;
}

static void Place(unsigned i, int x, int y)
{
    roster.slots[i]=(struct AtlasActorAdmissionSlot){
        .generation=1, .localId=100+i, .state=ATLAS_ACTOR_LIVE,
        .bound=TRUE, .binding={.objectEventId=i+1,.spriteId=i+1}};
    assert(AtlasActor_MakeSpawnKey(&roster.slots[i].key,0,x,y,SPECIES_ZIGZAGOON,34));
    gObjectEvents[i+1]=(struct ObjectEvent){.active=1, .localId=100+i, .spriteId=i+1,
        .currentCoords={x,y}, .facingDirection=(i&1)?DIR_WEST:DIR_EAST};
    gSprites[i+1].inUse=1;
    gSprites[i+1].data[0]=i+1;
    sWild.brains[i].generation=1;
    sWild.brains[i].temper=AR_BOLD;
}

int main(void)
{
    longitude=16;
    assert(Style(SPECIES_WOOPER)==STYLE_WATER && Style(SPECIES_QUAGSIRE)==STYLE_WATER);
    assert(Style(SPECIES_WAILORD)==STYLE_WATER);
    assert(Style(SPECIES_PELIPPER)==STYLE_WATER && Style(SPECIES_CORSOLA)==STYLE_WATER);
    assert(Style(SPECIES_ROGGENROLA)==STYLE_ROCK && Style(SPECIES_NOSEPASS)==STYLE_ROCK);
    assert(Style(SPECIES_DWEBBLE)==STYLE_ROCK && Style(SPECIES_PATRAT)==STYLE_CLOSE);
    gObjectEvents[0].currentCoords.x=16;
    gObjectEvents[0].currentCoords.y=10;
    flower=1;
    sForage.active=TRUE;
    sForage.x=11;
    sForage.y=10;
    Place(0,11,10);
    waterColumn=11;
    struct ObjectEvent *fish=&gObjectEvents[1];
    assert(!AtlasField_Legal(fish,DIR_NORTH));
    // Every active aquatic default enters the same native habitat and
    // combat adapters; verify both layers and stale identity refusals.
    const u16 swimmers[]={
#define ATLAS_AQUATIC_SPECIES(species) SPECIES_##species,
#include "atlas_water_species_active.def"
#undef ATLAS_AQUATIC_SPECIES
    };
    for(unsigned i=0;i<sizeof swimmers/sizeof swimmers[0];i++)
    {
        roster.slots[0].key.species=swimmers[i];
        assert(Style(swimmers[i])==STYLE_WATER);
        assert(AtlasField_SurfaceLayer(swimmers[i],11,10,ATLAS_LAYER_SURFACE));
        assert(!AtlasField_SurfaceLayer(swimmers[i],12,10,ATLAS_LAYER_SURFACE));
        assert(AtlasField_Legal(fish,DIR_NORTH) && !AtlasField_Legal(fish,DIR_EAST));
        assert(AtlasBehavior_WaterStep(fish,11,9));
        submerged=TRUE;
        assert(!AtlasBehavior_WaterStep(fish,11,9)); // old surface ownership
        roster.slots[0].key.layer=ATLAS_LAYER_UNDERWATER;
        assert(AtlasField_Legal(fish,DIR_NORTH) && !AtlasField_Legal(fish,DIR_EAST));
        assert(AtlasBehavior_WaterStep(fish,11,9));
        assert(!AtlasField_SurfaceLayer(swimmers[i],12,10,ATLAS_LAYER_UNDERWATER));
        roster.slots[0].key.layer=ATLAS_LAYER_SURFACE;
        submerged=FALSE;
    }
    roster.slots[0].key.species=SPECIES_GOLDEEN;
    assert(AtlasField_Legal(fish,DIR_NORTH) && !AtlasField_Legal(fish,DIR_EAST));
    excursionRangeBlocked=TRUE;
    assert(!AtlasField_Legal(fish,DIR_NORTH));
    excursionRangeBlocked=FALSE;
    assert(AtlasField_Legal(fish,DIR_NORTH));
    assert(AtlasField_ClearLane(11,10,0,-2,fish,NULL));
    assert(AtlasBehavior_WaterStep(fish,11,9));
    roster.slots[0].bound=FALSE;
    assert(!AtlasBehavior_WaterStep(fish,11,9));
    roster.slots[0].bound=TRUE;
    wall=1;
    assert(!AtlasField_Legal(fish,DIR_NORTH) && !AtlasField_ClearLane(11,10,0,-2,fish,NULL));
    wall=waterColumn=0;
    roster.slots[0].key.species=SPECIES_ZIGZAGOON;
    Place(1,12,10);
    Place(2,11,12);
    Place(3,12,12);
    assert(StartEncounter(0,ENCOUNTER_FOOD,0,1,11,10));
    assert(!StartEncounter(0,ENCOUNTER_FOOD,2,3,11,12));
    assert(!StartEncounter(1,ENCOUNTER_BOUNDARY,0,3,11,12));
    assert(!StartEncounter(1,ENCOUNTER_BOUNDARY,2,2,11,12));
    assert(!ChallengeRival(2,&gObjectEvents[3],16,10));
    // A listener query and an observation reuse the same position view.
    // Attention can change while that view is still valid.
    sInTick=TRUE;
    const struct AtlasSocialFrame *sample=SocialFrame();
    int original=sample->actors[2].x;
    gObjectEvents[3].currentCoords.x++;
    sWild.brains[2].noise=1;
    ObservePeers(2,&gObjectEvents[3]);
    assert(sPublished && sample->actors[2].x==original && sample->actors[2].distracted);
    sInTick=sPublished=FALSE;
    assert(SocialFrame()->actors[2].x==original+1);
    gObjectEvents[3].currentCoords.x--;
    sWild.brains[2].noise=0;
    // A stale social warning alone is not permission to attack. The dedicated
    // production-cap test earns an actual second inward observation. Here the
    // focus is two disjoint arenas in the ten-actor architecture fixture.
    sRelations.dense[2][3].wary=10;
    assert(!ChallengeRival(2,&gObjectEvents[3],16,10));
    assert(StartEncounter(1,ENCOUNTER_BOUNDARY,2,3,11,12));
    // Both fighters know members of the other arena. Neither may be
    // recruited as a helper while already committed.
    sRelations.dense[2][0].calm=FAMILIAR;
    sRelations.dense[0][2].calm=FAMILIAR;
    sWild.phase=AtlasSchedule_Phase(2,ATLAS_ACTOR_ROSTER_CAPACITY);
    AtlasBehavior_Tick(&roster,longitude,10,NULL,NULL);
    assert(sDuel[1].active && sDuel[1].elapsed==1);
    assert(sRelations.dense[2][3].wary);
    assert(AtlasField_Encounter(2)==&sDuel[1]);
    for (unsigned t=1;t<107;t++) AtlasBehavior_Tick(&roster,longitude,10,NULL,NULL);
    for (unsigned n=0;n<2;n++)
    {
        assert(sDuel[n].elapsed==107 && sDuel[n].active && !sDuel[n].support.active);
        struct AtlasVitals v;
        bool8 charging;
        assert(AtlasDuel_Bar(2*n,1,&v,&charging) && charging && v.hp==12);
    }
    // Route a secondary ranged tell without changing the primary tackle.
    struct AtlasAction *shot=&sDuel[1].action[0];
    u8 previous=shot->move;
    shot->move=FIELD_WATER_GUN;
    int x,y;
    unsigned frame;
    assert(AtlasDuel_Shot(2,1,&x,&y,&frame) && frame==26);
    assert(!AtlasDuel_Shot(2,2,&x,&y,&frame));
    assert(!AtlasDuel_Shot(0,1,&x,&y,&frame));
    shot->move=previous;
    assert(!sForage.actor[2].interest && sForage.actor[0].interest);
    AdvanceEncounters(&roster,16,10);
    assert(AtlasDuel_Health(&roster.slots[1].key).hp==9);
    assert(AtlasDuel_Health(&roster.slots[3].key).hp==9);
    assert(AtlasDuel_Intervene(11,12));
    assert(!sDuel[1].active && sDuel[0].active && sForage.active && !sForage.regroup && !sForage.wait);
    assert(StartEncounter(1,ENCOUNTER_BOUNDARY,2,3,11,12));
    // Remove the food. The independent fight keeps its own world anchor.
    flower=0;
    AdvanceEncounters(&roster,16,10);
    assert(!sDuel[0].active && sDuel[1].active && sDuel[1].elapsed==1);
    // Stream rebasing changes local coordinates but leaves the world
    // position of the independent pair intact.
    for (unsigned i=0;i<=4;i++) gObjectEvents[i].currentCoords.x++;
    AdvanceEncounters(&roster,16,10);
    assert(sDuel[1].active && sDuel[1].elapsed==2);
    for (unsigned i=0;i<=4;i++) gObjectEvents[i].currentCoords.x--;
    flower=1;
    assert(StartEncounter(0,ENCOUNTER_FOOD,0,1,11,10));
    roster.slots[3].generation++;
    sWild.brains[3].generation++;
    assert(!AtlasField_Encounter(3));
    AdvanceEncounters(&roster,16,10);
    assert(sDuel[0].active && !sDuel[1].active);
    assert(sDuel[0].elapsed==1);
    assert(StartEncounter(1,ENCOUNTER_BOUNDARY,2,3,11,12));
    gAtlasWorldSeed++;
    AtlasBehavior_Tick(&roster,longitude,10,NULL,NULL);
    for (unsigned n=0;n<ENCOUNTERS;n++) assert(!sDuel[n].active);
    // Two fish face one another in a one-tile-wide channel. Neither
    // can sidestep onto a bank, but the open water carries a shot.
    waterColumn=14;
    Place(4,14,9);
    Place(5,14,11);
    roster.slots[4].key.species=SPECIES_GOLDEEN;
    roster.slots[5].key.species=SPECIES_BARBOACH;
    gObjectEvents[5].facingDirection=DIR_SOUTH;
    gObjectEvents[6].facingDirection=DIR_NORTH;
    assert(StartEncounter(1,ENCOUNTER_BOUNDARY,4,5,14,10));
    bool fired=FALSE;
    for (unsigned tick=0;tick<150;tick++)
    {
        AdvanceEncounters(&roster,16,10);
        if (sDuel[1].action[0].move==FIELD_WATER_GUN && AtlasDuel_Shot(4,1,&x,&y,&frame))
            fired=TRUE;
    }
    assert(fired && AtlasDuel_Health(&roster.slots[5].key).hp<12);
    puts("PASS aquatic lane, dry bank exclusion and water gun damage");
    puts("PASS two simultaneous battles, damage, bars, helper exclusion, intervention, patch loss and slot reuse");
}
