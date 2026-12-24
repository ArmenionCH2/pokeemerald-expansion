/* Frozen historical-policy assertions. Active ecological behavior is
 * qualified separately; do not change these baseline fingerprints. */
#ifndef ATLAS_HABITAT_LEGACY
#error "Historical habitat tests require ATLAS_HABITAT_LEGACY"
#endif
/* Selector fingerprint: fixed seeds, all land habitats, coast/upland overrides. */
#include "global.h"
#include "atlas_pokemon.h"
#include "atlas_plan.h"
#include <assert.h>
#include <stdio.h>
#ifndef ATLAS_EXPECTED_LAND_FINGERPRINT
#define ATLAS_EXPECTED_LAND_FINGERPRINT 0x5421074eu
#endif
#ifndef ATLAS_EXPECTED_FULL_FINGERPRINT
#define ATLAS_EXPECTED_FULL_FINGERPRINT 0xedb79960u
#endif
int main(void)
{
    const u8 biomes[]={ATLAS_GRASSLAND,ATLAS_JUNGLE,ATLAS_FOREST,ATLAS_SAVANNA,ATLAS_DESERT,ATLAS_TAIGA,ATLAS_TUNDRA,ATLAS_WETLAND,ATLAS_GRASSLAND,ATLAS_GRASSLAND};
    u32 fingerprint=2166136261u, count=0;
    for (unsigned h=0;h<10;h++)
    {
        struct AtlasCell c={.biome=biomes[h],.temperature=h==6?40:140,.moisture=140,.waterform=ATLAS_DRY,.landform=h==8?ATLAS_COAST:ATLAS_PLAIN,.elevation=h==9?210:130};
        for(s32 i=0;i<300000;i++)
        {
            struct AtlasPokemonSpawn result;
            if(AtlasPokemon_Select(i*107,-(i%10000),42,&c,&result))
            {
                fingerprint=(fingerprint^result.species)*16777619u;
                fingerprint=(fingerprint^result.rarity)*16777619u;
                count++;
            }
        }
    }
    assert(count==30190 && fingerprint==ATLAS_EXPECTED_LAND_FINGERPRINT);
    printf("land count=%u fingerprint=%08x\n",count,fingerprint);
    const u8 water[]={ATLAS_SEA,ATLAS_SEA,ATLAS_SEA,ATLAS_RIVER,ATLAS_LAKE,ATLAS_LAKE};
    const u8 basin[]={121,111,89,121,121,121};
    for(unsigned h=0;h<6;h++)
    {
        struct AtlasCell c={.biome=h<3?ATLAS_OCEAN:ATLAS_WETLAND,.temperature=h==5?134:135,
            .moisture=140,.waterform=water[h],.landform=ATLAS_PLAIN,.elevation=121};
        for(s32 i=0;i<300000;i++)
        {
            struct AtlasPokemonSpawn result;
            if(AtlasPokemon_SelectBasin(i*107,-(i%10000),42,&c,basin[h],&result))
            {
                fingerprint=(fingerprint^result.species)*16777619u;
                fingerprint=(fingerprint^result.rarity)*16777619u;
                count++;
            }
        }
    }
    printf("full count=%u fingerprint=%08x\n",count,fingerprint);
    assert(count==48304 && fingerprint==ATLAS_EXPECTED_FULL_FINGERPRINT);
}
