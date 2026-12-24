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
        assert(!AtlasLandSuitability_Allows(id,&tundra));
        assert(!AtlasLandSuitability_Allows(id,&snow));
        assert(!AtlasLandSuitability_Allows(id,&beach));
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
    assert(!AtlasLandSuitability_Allows(SPECIES_NONE,&beach));
    assert(!AtlasLandSuitability_Allows(SPECIES_WIGLETT,NULL));
    puts("PASS 12 reviewed land species suitability rules, terrain/climate/medium boundaries and optional native sand check");
}
