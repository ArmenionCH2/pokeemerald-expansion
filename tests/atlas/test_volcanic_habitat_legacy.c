#include "global.h"
#include "atlas_pokemon.h"
#include "atlas_plan.h"
#include "atlas_volcano.h"
#include <assert.h>
#include <stdio.h>

#ifndef ATLAS_HABITAT_LEGACY
#error Historical volcano isolation contract requires compile-only legacy mode
#endif

u32 gAtlasWorldSeed=42;
bool8 gAtlasPlanReady=TRUE;
u16 AtlasWorld_Generation(void){return 34;}
bool8 AtlasVolcano_Sample(s32 x,s32 y,struct AtlasVolcano *out)
{
    (void)x;(void)y;(void)out;
    assert(FALSE); // Legacy fixtures must not even consult geography.
    return FALSE;
}
void AtlasPlan_SampleDetail(s32 x,s32 y,struct AtlasPlanSample *out)
{
    (void)x;(void)y;(void)out;
    assert(FALSE); // All cells below are dry.
}
int main(void)
{
    unsigned candidates=0;
    struct AtlasCell c={.elevation=170,.temperature=170,.moisture=120,.biome=ATLAS_FOREST,.landform=ATLAS_HILL,.waterform=ATLAS_DRY};
    for(s32 x=0;x<50000;x++)
    {
        const s32 y=567;
        if(!AtlasPokemon_IsCandidateLayer(x,y,gAtlasWorldSeed,ATLAS_LAYER_SURFACE))continue;
        ++candidates;
        struct AtlasPokemonSpawn base,world,other;
        assert(AtlasPokemon_SelectBasinLayer(x,y,gAtlasWorldSeed,&c,ATLAS_PLAN_SEA,ATLAS_LAYER_SURFACE,&base));
        assert(AtlasPokemon_WorldMicrohabitat(x,y,gAtlasWorldSeed,&c,ATLAS_LAYER_SURFACE)==ATLAS_MICROHABITAT_NONE);
        assert(AtlasPokemon_SelectWorldLayer(x,y,gAtlasWorldSeed,&c,ATLAS_LAYER_SURFACE,&world));
        assert(base.species==world.species && base.graphicsId==world.graphicsId && base.rarity==world.rarity);
        for(unsigned zone=ATLAS_MICROHABITAT_VOLCANIC_SLOPE;zone<=ATLAS_MICROHABITAT_VOLCANIC_CRATER;zone++)
        {
            assert(AtlasPokemon_SelectHabitatLayer(x,y,gAtlasWorldSeed,&c,ATLAS_PLAN_SEA,ATLAS_LAYER_SURFACE,zone,&other));
            assert(base.species==other.species && base.graphicsId==other.graphicsId && base.rarity==other.rarity);
        }
    }
    assert(candidates>400);
    printf("PASS %u legacy candidates retain the exact historical selector under explicit volcano contexts, zero coordinate sampler calls\n",candidates);
}
