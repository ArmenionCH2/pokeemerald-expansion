#include "global.h"
#include "atlas_world.h"
#include "atlas_plan.h"
#include "atlas_pokemon.h"
#include "atlas_range.h"
#include "atlas_swim.h"
#include "atlas_land_suitability.h"
#include "constants/species.h"
#include <assert.h>
#include <stdio.h>

/* Real procedural-World generation 34 witnesses discovered by targeting
 * previously unobserved species within their allowed family longitude
 * arcs. Rebuild the real planner and sample passable native tiles. This
 * proves reproducible birth candidates, not native actor admission or
 * that every world seed necessarily contains every species. */
struct HabitatWitness
{
    u32 seed;
    s32 x,y;
    u16 species;
    u8 layer,water,biome,landform,temperature,elevation;
};

static const struct HabitatWitness sWitnesses[] =
{
    // High terrain in the missing families' geographic arcs.
    {1704718496u,15497715,-781361,SPECIES_MACHOP,ATLAS_LAYER_SURFACE,ATLAS_DRY,ATLAS_GRASSLAND,ATLAS_MOUNTAIN,119,197},
    {1704718496u,15497785,-781406,SPECIES_MACHOKE,ATLAS_LAYER_SURFACE,ATLAS_DRY,ATLAS_GRASSLAND,ATLAS_MOUNTAIN,119,197},
    {1704718496u,16541410,-364605,SPECIES_MACHAMP,ATLAS_LAYER_SURFACE,ATLAS_DRY,ATLAS_FOREST,ATLAS_MOUNTAIN,107,207},
    {1704718496u,4331025,4323520,SPECIES_RIOLU,ATLAS_LAYER_SURFACE,ATLAS_DRY,ATLAS_TAIGA,ATLAS_MOUNTAIN,48,197},
    {1704718496u,4331013,4323595,SPECIES_LUCARIO,ATLAS_LAYER_SURFACE,ATLAS_DRY,ATLAS_TAIGA,ATLAS_MOUNTAIN,48,197},
    {1704718496u,15497766,-781412,SPECIES_CONKELDURR,ATLAS_LAYER_SURFACE,ATLAS_DRY,ATLAS_GRASSLAND,ATLAS_MOUNTAIN,119,197},
    // One real polar cold-shore window contains all three family stages.
    {1704718496u,16436995,-9949464,SPECIES_PIPLUP,ATLAS_LAYER_SURFACE,ATLAS_DRY,ATLAS_TUNDRA,ATLAS_COAST,40,121},
    {1704718496u,16437059,-9949470,SPECIES_PRINPLUP,ATLAS_LAYER_SURFACE,ATLAS_DRY,ATLAS_TUNDRA,ATLAS_COAST,40,121},
    {1704718496u,16437035,-9949450,SPECIES_EMPOLEON,ATLAS_LAYER_SURFACE,ATLAS_DRY,ATLAS_TUNDRA,ATLAS_COAST,40,121},
    // Secondary freshwater habitat: no need to change Marill's family arc.
    {3833228140u,29217187,-4681601,SPECIES_MARILL,ATLAS_LAYER_UNDERWATER,ATLAS_RIVER,ATLAS_WETLAND,ATLAS_COAST,145,122},
    {42u,36578865,-1406488,SPECIES_SKARMORY,ATLAS_LAYER_SURFACE,ATLAS_DRY,ATLAS_TAIGA,ATLAS_MOUNTAIN,72,214},
};

int main(void)
{
    u32 seed=0;
    assert(AtlasWorld_SetGeneration(34));
    for (unsigned i=0;i<sizeof(sWitnesses)/sizeof(sWitnesses[0]);i++)
    {
        const struct HabitatWitness *w=&sWitnesses[i];
        if (seed!=w->seed)
        {
            seed=w->seed;
            assert(AtlasPlan_Begin(seed));
            while (!AtlasPlan_Step(256)) {}
        }
        struct AtlasRangeContext range;
        struct AtlasCell cell;
        struct AtlasPokemonSpawn spawn,wrapped;
        assert(AtlasRange_Init(&range,w->x,w->y,seed));
        assert(AtlasRange_Allows(&range,w->species));
        assert(AtlasPokemon_IsCandidateLayer(w->x,w->y,seed,w->layer));
        AtlasTerrain_Sample(w->x,w->y,&cell);
        assert(cell.waterform==w->water && cell.biome==w->biome && cell.landform==w->landform);
        assert(cell.temperature==w->temperature && cell.elevation==w->elevation);
        u16 tile=AtlasTerrain_Tile(w->x,w->y);
        assert(AtlasPokemon_BirthTileAllowed(w->species,tile));
        if (w->water==ATLAS_DRY)
        {
            assert(!AtlasSwim_Water(tile) && !(tile&0x0C00));
            assert(AtlasLandSuitability_Allows(w->species,&cell));
        }
        else
        {
            assert(AtlasSwim_Water(tile));
            if (w->layer==ATLAS_LAYER_UNDERWATER)
                for (int dy=-2;dy<=2;dy++)
                    for (int dx=-2;dx<=2;dx++)
                        assert(AtlasSwim_Water(AtlasTerrain_Tile(w->x+dx,w->y+dy)));
        }
        assert(AtlasPokemon_SelectWorldLayer(w->x,w->y,seed,&cell,w->layer,&spawn));
        if (spawn.species!=w->species)
            fprintf(stderr,"Witness mismatch seed=%u (%d,%d) layer=%u expected=%u actual=%u\n",
                seed,w->x,w->y,w->layer,w->species,spawn.species);
        assert(spawn.species==w->species);
        assert(AtlasPokemon_SelectWorldLayer(w->x-ATLAS_WORLD_WIDTH,w->y,seed,&cell,w->layer,&wrapped));
        assert(wrapped.species==spawn.species && wrapped.graphicsId==spawn.graphicsId && wrapped.rarity==spawn.rarity);
        printf("PASS real terrain witness seed=%u (%d,%d) layer=%u species=%u tile=%u range=%03x\n",
            seed,w->x,w->y,w->layer,w->species,tile,AtlasRange_Mask(w->species,seed));
    }
    printf("PASS %zu targeted AtlasGBA birth witnesses, actual generation-34 planner/terrain, range and passable surface/underwater eligibility (host only)\n",
        sizeof(sWitnesses)/sizeof(sWitnesses[0]));
    return 0;
}
