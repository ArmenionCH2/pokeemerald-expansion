#include "global.h"
#include "atlas_land_suitability.h"
#include <assert.h>
#include <stdio.h>

static const u16 sandy[]={SPECIES_WIGLETT,SPECIES_SANDYGAST,SPECIES_PALOSSAND};
static const u16 penguins[]={SPECIES_PIPLUP,SPECIES_PRINPLUP,SPECIES_EMPOLEON};
static const u16 frozen[]={SPECIES_SNEASLER,SPECIES_CRABOMINABLE};
static const u16 coldCrags[]={SPECIES_FRIGIBAX,SPECIES_ARCTIBAX,SPECIES_BAXCALIBUR};

static struct AtlasCell Cell(u8 elevation,u8 temp,u8 biome,u8 landform,u8 water)
{
    return (struct AtlasCell){.elevation=elevation,.temperature=temp,.biome=biome,
        .landform=landform,.waterform=water,.moisture=125,.valley=255};
}

int main(void)
{
    struct AtlasCell beach=Cell(121,120,ATLAS_GRASSLAND,ATLAS_COAST,ATLAS_DRY);
    struct AtlasCell wet=Cell(121,120,ATLAS_WETLAND,ATLAS_COAST,ATLAS_DRY);
    struct AtlasCell snow=Cell(121,44,ATLAS_TUNDRA,ATLAS_COAST,ATLAS_DRY);
    struct AtlasCell rock=Cell(154,120,ATLAS_GRASSLAND,ATLAS_ROCK_COAST,ATLAS_DRY);
    struct AtlasCell tundra=Cell(141,44,ATLAS_TUNDRA,ATLAS_PLAIN,ATLAS_DRY);
    struct AtlasCell mountain=Cell(186,44,ATLAS_TUNDRA,ATLAS_MOUNTAIN,ATLAS_DRY);
    struct AtlasCell taiga=Cell(150,84,ATLAS_TAIGA,ATLAS_PLAIN,ATLAS_DRY);
    struct AtlasCell forest=Cell(150,100,ATLAS_FOREST,ATLAS_PLAIN,ATLAS_DRY);
    struct AtlasCell inlandMarsh=Cell(130,110,ATLAS_WETLAND,ATLAS_PLAIN,ATLAS_DRY);
    inlandMarsh.moisture=200;
    struct AtlasCell backswamp=Cell(130,70,ATLAS_TAIGA,ATLAS_BACKSWAMP,ATLAS_DRY);
    struct AtlasCell coolWet=Cell(131,75,ATLAS_TAIGA,ATLAS_PLAIN,ATLAS_DRY);
    coolWet.moisture=161;
    struct AtlasCell sea=Cell(121,44,ATLAS_OCEAN,ATLAS_COAST,ATLAS_SEA);
    struct AtlasCell landInvalid=Cell(130,120,ATLAS_GRASSLAND,ATLAS_RAPID,ATLAS_DRY);

    for(unsigned i=0;i<sizeof(sandy)/sizeof(sandy[0]);i++)
    {
        u16 id=sandy[i];
        assert(AtlasLandSuitability_Allows(id,&beach));
        assert(!AtlasLandSuitability_Allows(id,&wet));
        assert(!AtlasLandSuitability_Allows(id,&snow));
        assert(!AtlasLandSuitability_Allows(id,&rock));
        assert(!AtlasLandSuitability_Allows(id,&sea));
        struct AtlasCell edge=beach;
        edge.elevation=127;assert(AtlasLandSuitability_Allows(id,&edge));
        edge.elevation=128;assert(!AtlasLandSuitability_Allows(id,&edge));
        edge.elevation=120;assert(!AtlasLandSuitability_Allows(id,&edge));
        edge.elevation=121;edge.landform=ATLAS_DUNE;
        assert(!AtlasLandSuitability_Allows(id,&edge));
        for(unsigned n=0;n<4;n++)
            assert(AtlasLandSuitability_AllowsTile(id,0x3000|(ATLAS_NATURE_SAND_FIRST+n)));
        assert(AtlasLandSuitability_AllowsTile(id,0x3000|ATLAS_NATURE_SAND_EDGE_NORTH));
        assert(AtlasLandSuitability_AllowsTile(id,0x3000|ATLAS_SAND_NOTCH_FIRST));
        assert(!AtlasLandSuitability_AllowsTile(id,0x3400|ATLAS_NATURE_SAND_FIRST));
        assert(!AtlasLandSuitability_AllowsTile(id,0x3000|ATLAS_NATURE_GRASS_FIRST));
        assert(!AtlasLandSuitability_AllowsTile(id,0x3000|ATLAS_ROCK_FLOOR_FIRST));
        assert(!AtlasLandSuitability_AllowsTile(id,0x3000|ATLAS_NATURE_WATER_FIRST));
    }
    for(unsigned i=0;i<sizeof(penguins)/sizeof(penguins[0]);i++)
    {
        u16 id=penguins[i];
        assert(AtlasLandSuitability_Allows(id,&snow));
        assert(!AtlasLandSuitability_Allows(id,&tundra));
        assert(!AtlasLandSuitability_Allows(id,&beach));
        assert(!AtlasLandSuitability_Allows(id,&sea));
        struct AtlasCell edge=rock;
        edge.temperature=84;edge.biome=ATLAS_TAIGA;
        assert(AtlasLandSuitability_Allows(id,&edge));
        edge.temperature=85;assert(!AtlasLandSuitability_Allows(id,&edge));
    }
    for(unsigned i=0;i<sizeof(frozen)/sizeof(frozen[0]);i++)
    {
        u16 id=frozen[i];assert(AtlasLandSuitability_Allows(id,&mountain));
        assert(!AtlasLandSuitability_Allows(id,&tundra));
        assert(!AtlasLandSuitability_Allows(id,&snow));
        struct AtlasCell edge=mountain;
        edge.elevation=185;assert(!AtlasLandSuitability_Allows(id,&edge));
        edge.elevation=186;edge.temperature=45;
        assert(!AtlasLandSuitability_Allows(id,&edge));
    }
    for(unsigned i=0;i<sizeof(coldCrags)/sizeof(coldCrags[0]);i++)
    {
        u16 id=coldCrags[i];
        assert(AtlasLandSuitability_Allows(id,&mountain));
        assert(AtlasLandSuitability_Allows(id,&taiga));
        assert(AtlasLandSuitability_Allows(id,&forest));
        assert(!AtlasLandSuitability_Allows(id,&tundra));
        assert(!AtlasLandSuitability_Allows(id,&snow));
        assert(!AtlasLandSuitability_Allows(id,&beach));
        struct AtlasCell edge=forest;
        edge.temperature=124;assert(AtlasLandSuitability_Allows(id,&edge));
        edge.temperature=125;assert(!AtlasLandSuitability_Allows(id,&edge));
        edge=mountain;edge.temperature=84;assert(AtlasLandSuitability_Allows(id,&edge));
        edge.temperature=85;assert(!AtlasLandSuitability_Allows(id,&edge));
    }
    assert(AtlasLandSuitability_Rule(SPECIES_PACHIRISU)==ATLAS_LAND_RULE_WOODLAND);
    assert(AtlasLandSuitability_Allows(SPECIES_PACHIRISU,&forest));
    assert(AtlasLandSuitability_Allows(SPECIES_PACHIRISU,&taiga));
    assert(!AtlasLandSuitability_Allows(SPECIES_PACHIRISU,&tundra));
    assert(!AtlasLandSuitability_Allows(SPECIES_PACHIRISU,&inlandMarsh));
    assert(!AtlasLandSuitability_Allows(SPECIES_PACHIRISU,&backswamp));
    struct AtlasCell woodlandEdge=forest;
    woodlandEdge.elevation=185;assert(AtlasLandSuitability_Allows(SPECIES_PACHIRISU,&woodlandEdge));
    woodlandEdge.elevation=186;assert(!AtlasLandSuitability_Allows(SPECIES_PACHIRISU,&woodlandEdge));
    woodlandEdge=forest;
    const u8 bareForms[]={ATLAS_COAST,ATLAS_ROCK_COAST,ATLAS_SINKHOLE,ATLAS_CANYON,ATLAS_BACKSWAMP,ATLAS_LEVEE};
    for(unsigned i=0;i<sizeof(bareForms)/sizeof(bareForms[0]);i++)
    {
        woodlandEdge.landform=bareForms[i];
        assert(!AtlasLandSuitability_Allows(SPECIES_PACHIRISU,&woodlandEdge));
    }
    assert(AtlasLandSuitability_Rule(SPECIES_URSALUNA)==ATLAS_LAND_RULE_PEAT_WETLAND);
    assert(AtlasLandSuitability_Allows(SPECIES_URSALUNA,&inlandMarsh));
    assert(AtlasLandSuitability_Allows(SPECIES_URSALUNA,&backswamp));
    assert(AtlasLandSuitability_Allows(SPECIES_URSALUNA,&coolWet));
    assert(!AtlasLandSuitability_Allows(SPECIES_URSALUNA,&taiga));
    assert(!AtlasLandSuitability_Allows(SPECIES_URSALUNA,&forest));
    assert(!AtlasLandSuitability_Allows(SPECIES_URSALUNA,&sea));
    struct AtlasCell mireEdge=coolWet;
    mireEdge.elevation=132;assert(!AtlasLandSuitability_Allows(SPECIES_URSALUNA,&mireEdge));
    mireEdge=coolWet;mireEdge.moisture=160;assert(!AtlasLandSuitability_Allows(SPECIES_URSALUNA,&mireEdge));
    mireEdge=inlandMarsh;mireEdge.landform=ATLAS_COAST;
    assert(!AtlasLandSuitability_Allows(SPECIES_URSALUNA,&mireEdge));
    mireEdge.landform=ATLAS_ROCK_COAST;
    assert(!AtlasLandSuitability_Allows(SPECIES_URSALUNA,&mireEdge));
    const u16 riverSpecies[]={SPECIES_BIBAREL,SPECIES_LOMBRE};
    for(unsigned i=0;i<sizeof(riverSpecies)/sizeof(riverSpecies[0]);i++)
    {
        u16 id=riverSpecies[i];
        assert(AtlasLandSuitability_Rule(id)==ATLAS_LAND_RULE_RIVER_MARGIN);
        assert(AtlasLandSuitability_Allows(id,&backswamp));
        struct AtlasCell bank=backswamp;
        bank.landform=ATLAS_LEVEE;assert(AtlasLandSuitability_Allows(id,&bank));
        bank=inlandMarsh;assert(!AtlasLandSuitability_Allows(id,&bank));
        bank.valley=0;assert(AtlasLandSuitability_Allows(id,&bank));
        bank.moisture=160;assert(!AtlasLandSuitability_Allows(id,&bank));
        bank.moisture=161;bank.valley=254;assert(AtlasLandSuitability_Allows(id,&bank));
        bank.valley=255;assert(!AtlasLandSuitability_Allows(id,&bank));
        bank.valley=0;bank.landform=ATLAS_COAST;assert(!AtlasLandSuitability_Allows(id,&bank));
        bank.landform=ATLAS_ROCK_COAST;assert(!AtlasLandSuitability_Allows(id,&bank));
        bank.landform=ATLAS_BACKSWAMP;bank.waterform=ATLAS_RIVER;
        assert(!AtlasLandSuitability_Allows(id,&bank));
    }
    assert(AtlasLandSuitability_Allows(SPECIES_KLAWF,&rock));
    assert(AtlasLandSuitability_Allows(SPECIES_KLAWF,&mountain));
    assert(!AtlasLandSuitability_Allows(SPECIES_KLAWF,&beach));
    assert(!AtlasLandSuitability_Allows(SPECIES_KLAWF,&wet));
    assert(!AtlasLandSuitability_Allows(SPECIES_KLAWF,&sea));
    assert(AtlasLandSuitability_Rule(SPECIES_PIKACHU)==ATLAS_LAND_RULE_NONE);
    assert(AtlasLandSuitability_Allows(SPECIES_PIKACHU,&wet));
    assert(!AtlasLandSuitability_Allows(SPECIES_PIKACHU,&sea));
    assert(!AtlasLandSuitability_Allows(SPECIES_PIKACHU,&landInvalid));
    // A solid hydraulic wall is not a birth surface. A walkable exposed
    // shoulder is genuine crag, not woodland or a sandy coast.
    struct AtlasCell shoulder=forest;
    shoulder.landform=ATLAS_HYDRAULIC_SHOULDER;
    assert(AtlasLandSuitability_Allows(SPECIES_PIKACHU,&shoulder));
    assert(AtlasLandSuitability_Allows(SPECIES_KLAWF,&shoulder));
    assert(!AtlasLandSuitability_Allows(SPECIES_PACHIRISU,&shoulder));
    assert(!AtlasLandSuitability_Allows(SPECIES_WIGLETT,&shoulder));
    shoulder.landform=ATLAS_HYDRAULIC_WALL;
    assert(!AtlasLandSuitability_Allows(SPECIES_PIKACHU,&shoulder));
    assert(!AtlasLandSuitability_Allows(SPECIES_NONE,&beach));
    assert(!AtlasLandSuitability_Allows(SPECIES_WIGLETT,NULL));
    puts("PASS 16 reviewed land species suitability rules, woodland/wetland/river/climate/medium boundaries and optional native sand check");
}
