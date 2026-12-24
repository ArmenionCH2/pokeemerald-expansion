/* Real generation-34 candidate overlap across three representative seeds.
 * These are passable birth candidates from broad stratified surveys plus
 * one targeted 257x257 local survey, not simultaneous native actor sightings.
 */
#include "global.h"
#include "atlas_world.h"
#include "atlas_plan.h"
#include "atlas_range.h"
#include "atlas_pokemon.h"
#include "atlas_land_suitability.h"
#include "atlas_water_suitability.h"
#include "atlas_swim.h"
#include "constants/species.h"
#include <assert.h>
#include <stdio.h>

#include "../../src/data/atlas_habitats.h"
#include "../../src/data/atlas_habitat_supplements.h"
#include "../../src/data/atlas_land_calibration.h"

struct FamilyWitness
{
    u32 seed;
    enum LandPool pool;
    unsigned count;
    struct {u16 species; s32 x,y;} members[3];
};
static const struct FamilyWitness sWitnesses[] =
{
    {42u, POOL_GRASSLAND, 2, {
        {SPECIES_PATRAT, 32404360, -4844517},
        {SPECIES_WATCHOG, 32404410, -4844431},
    }},
    {42u, POOL_GRASSLAND, 3, {
        {SPECIES_PICHU, 9862218, -5678003},
        {SPECIES_PIKACHU, 9862167, -5677974},
        {SPECIES_RAICHU, 9862254, -5677979},
    }},
    {42u, POOL_TAIGA, 2, {
        {SPECIES_PINECO, 37205029, 7449058},
        {SPECIES_FORRETRESS, 37205075, 7448996},
    }},
    {42u, POOL_GRASSLAND, 2, {
        {SPECIES_POOCHYENA, 9340421, -6928002},
        {SPECIES_MIGHTYENA, 9340426, -6928099},
    }},
    {42u, POOL_FOREST, 2, {
        {SPECIES_RATTATA, 15810783, 1198204},
        {SPECIES_RATICATE, 15810787, 1198134},
    }},
    {42u, POOL_GRASSLAND, 2, {
        {SPECIES_SENTRET, 33552420, -5365434},
        {SPECIES_FURRET, 33552371, -5365451},
    }},
    {42u, POOL_GRASSLAND, 2, {
        {SPECIES_SKWOVET, 678286, 3385931},
        {SPECIES_GREEDENT, 678348, 3385901},
    }},
    {1704718496u, POOL_GRASSLAND, 2, {
        {SPECIES_PATRAT, 20402758, 4011011},
        {SPECIES_WATCHOG, 20402802, 4011045},
    }},
    {1704718496u, POOL_GRASSLAND, 3, {
        {SPECIES_PICHU, 15915186, -6719817},
        {SPECIES_PIKACHU, 15915218, -6719747},
        {SPECIES_RAICHU, 15915169, -6719713},
    }},
    {1704718496u, POOL_TAIGA, 2, {
        {SPECIES_PINECO, 28125556, -6094673},
        {SPECIES_FORRETRESS, 28125531, -6094636},
    }},
    {1704718496u, POOL_FOREST, 2, {
        {SPECIES_POOCHYENA, 27395047, -1718909},
        {SPECIES_MIGHTYENA, 27394942, -1718970},
    }},
    {1704718496u, POOL_GRASSLAND, 2, {
        {SPECIES_RATTATA, 37205091, 2552475},
        {SPECIES_RATICATE, 37205089, 2552499},
    }},
    {1704718496u, POOL_GRASSLAND, 2, {
        {SPECIES_SENTRET, 19985322, -4740269},
        {SPECIES_FURRET, 19985291, -4740260},
    }},
    {1704718496u, POOL_FOREST, 2, {
        {SPECIES_SKWOVET, 38770530, 989748},
        {SPECIES_GREEDENT, 38770436, 989594},
    }},
    // New rare upland family overlap in targeted passable 513x513 windows,
    // rather than widening the primary pools or loosening rarity.
    {1704718496u, POOL_UPLAND, 3, {
        {SPECIES_JANGMO_O, 17167409, -52339},
        {SPECIES_HAKAMO_O, 17167329, -52335},
        {SPECIES_KOMMO_O, 17167378, -52171},
    }},
    {1704718496u, POOL_UPLAND, 3, {
        {SPECIES_NACLI, 4331237, 4323311},
        {SPECIES_NACLSTACK, 4331171, 4323332},
        {SPECIES_GARGANACL, 4331132, 4323424},
    }},
    {3833228140u, POOL_UPLAND, 3, {
        {SPECIES_JANGMO_O, 24472740, 676937},
        {SPECIES_HAKAMO_O, 24472917, 676932},
        {SPECIES_KOMMO_O, 24472697, 676977},
    }},
    {3833228140u, POOL_GRASSLAND, 2, {
        {SPECIES_PATRAT, 19359132, 6823884},
        {SPECIES_WATCHOG, 19359076, 6823849},
    }},
    {3833228140u, POOL_GRASSLAND, 3, {
        {SPECIES_PICHU, 20924719, 5261133},
        {SPECIES_PIKACHU, 20924660, 5261141},
        {SPECIES_RAICHU, 20924546, 5261220},
    }},
    {3833228140u, POOL_FOREST, 2, {
        {SPECIES_PINECO, 23951058, -156213},
        {SPECIES_FORRETRESS, 23951091, -156359},
    }},
    {3833228140u, POOL_GRASSLAND, 2, {
        {SPECIES_POOCHYENA, 24368502, 3698516},
        {SPECIES_MIGHTYENA, 24368539, 3698430},
    }},
    {3833228140u, POOL_GRASSLAND, 2, {
        {SPECIES_RATTATA, 36892007, 5886314},
        {SPECIES_RATICATE, 36891904, 5886295},
    }},
    {3833228140u, POOL_GRASSLAND, 2, {
        {SPECIES_SENTRET, 32404414, -4844518},
        {SPECIES_FURRET, 32404415, -4844501},
    }},
    {3833228140u, POOL_GRASSLAND, 2, {
        {SPECIES_SKWOVET, 1513281, 6198847},
        {SPECIES_GREEDENT, 1513199, 6198893},
    }},
};

static u32 Mix(u32 x)
{
    x^=x>>16; x*=0x7FEB352Du; x^=x>>15; x*=0x846CA68Bu; return x^(x>>16);
}

static enum LandPool ExpectedPool(const struct AtlasCell *cell, s32 x, s32 y, u32 seed)
{
    u32 draw=Mix(Mix(seed ^ (u32)x*0x9E3779B1u ^ (u32)y*0x85EBCA77u) ^ 0xDE97B31Du);
    if(cell->temperature<45 || cell->biome==ATLAS_TUNDRA)return POOL_TUNDRA;
    if(draw&3)
    {
        if(cell->elevation>195)return POOL_UPLAND;
        if(cell->landform==ATLAS_COAST || cell->landform==ATLAS_ROCK_COAST)return POOL_COAST;
    }
    switch(cell->biome)
    {
    case ATLAS_FOREST:return POOL_FOREST;
    case ATLAS_TAIGA:return POOL_TAIGA;
    case ATLAS_SAVANNA:return POOL_SAVANNA;
    case ATLAS_WETLAND:return POOL_WETLAND;
    case ATLAS_JUNGLE:return POOL_JUNGLE;
    case ATLAS_DESERT:return POOL_DESERT;
    default:return POOL_GRASSLAND;
    }
}

static bool8 IsMember(unsigned pool,u16 species,unsigned tier)
{
    for(unsigned i=sLandPoolStarts[pool][tier]; i<sLandPoolStarts[pool][tier+1]; i++)
        if(sLandPools[i]==species)return TRUE;
    unsigned count;
    const u16 *span=AtlasHabitatSupplement_LandSpan(pool,tier,&count);
    for(unsigned i=0;i<count;i++)if(span[i]==species)return TRUE;
    span=AtlasHabitatCalibration_LandSpan(pool,tier,&count);
    for(unsigned i=0;i<count;i++)if(span[i]==species)return TRUE;
    return FALSE;
}

int main(void)
{
    assert(AtlasWorld_SetGeneration(34));
    u32 seed=0;
    unsigned total=0;
    for(unsigned i=0;i<sizeof(sWitnesses)/sizeof(sWitnesses[0]);i++)
    {
        const struct FamilyWitness *w=&sWitnesses[i];
        if(seed!=w->seed)
        {
            seed=w->seed;
            assert(AtlasPlan_Begin(seed));
            while(!AtlasPlan_Step(256)){}
        }
        assert(w->count>=2 && w->count<=3);
        for(unsigned j=0;j<w->count;j++)
        {
            u16 id=w->members[j].species;
            s32 x=w->members[j].x,y=w->members[j].y;
            struct AtlasCell cell;
            struct AtlasRangeContext range;
            struct AtlasPokemonSpawn spawn;
            assert(AtlasRange_Family(id)==AtlasRange_Family(w->members[0].species));
            assert((u32)x>>16 == (u32)w->members[0].x>>16);
            assert((u32)(y+ATLAS_WORLD_HALF_HEIGHT)>>16 == (u32)(w->members[0].y+ATLAS_WORLD_HALF_HEIGHT)>>16);
            assert(AtlasRange_Init(&range,x,y,seed) && AtlasRange_Allows(&range,id));
            assert(AtlasPokemon_IsCandidateLayer(x,y,seed,ATLAS_LAYER_SURFACE));
            AtlasTerrain_Sample(x,y,&cell);
            assert(cell.waterform==ATLAS_DRY);
            assert(ExpectedPool(&cell,x,y,seed)==w->pool);
            assert(AtlasLandSuitability_Allows(id,&cell));
            assert(AtlasHabitatCalibration_LandWeight(w->pool,id)>0);
            u16 tile=AtlasTerrain_Tile(x,y);
            assert(!(tile&0x0C00) && !AtlasSwim_Water(tile));
            assert(AtlasPokemon_BirthTileAllowed(id,tile));
            assert(AtlasPokemon_SelectWorldLayer(x,y,seed,&cell,ATLAS_LAYER_SURFACE,&spawn));
            if(spawn.species!=id)fprintf(stderr,"family witness mismatch seed=%u at (%d,%d): expected %u actual %u\n",seed,x,y,id,spawn.species);
            assert(spawn.species==id);
            assert(IsMember(w->pool,id,spawn.rarity));
            total++;
        }
        printf("PASS family overlap seed=%u family=%u pool=%u members=%u\n",seed,
               AtlasRange_Family(w->members[0].species),w->pool,w->count);
    }
    assert(total==54);
    printf("PASS %zu real family-habitat overlaps, %u passable host birth candidates (not simultaneous native sightings)\n",sizeof(sWitnesses)/sizeof(sWitnesses[0]),total);
    return 0;
}
