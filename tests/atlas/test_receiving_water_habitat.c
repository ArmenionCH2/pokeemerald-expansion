/* Real generation-54 terrain around six independent, menu-discovered falls;
 * no substituted species or rarity. The comparison changes only a receiving
 * cell's decorative landform, not the coordinates, world, medium or climate. */
#include "global.h"
#include "atlas_world.h"
#include "atlas_pokemon.h"
#include "atlas_hydraulic.h"
#include "atlas_tiles.h"
#include "atlas_range.h"
#include <assert.h>
#include <stdio.h>

static const struct {u32 seed;s32 x,y;} falls[]={
    {2928217779u,27546586,-124463}, {1571784640u,4183147,1128335},
    {42u,22545739,-468048}, {4220706268u,27966772,-222576},
    {0u,12946039,-115917}, {1704718496u,36734548,23570}
};

static void Begin(u32 seed,u16 generation)
{
    assert(AtlasWorld_SetGeneration(generation) && AtlasPlan_Begin(seed));
    while(!AtlasPlan_Step(256)) {}
}

int main(void)
{
    unsigned wet=0, hazards=0, births=0, worlds=0, controls=0;
    setbuf(stdout,NULL);
    for(unsigned w=0;w<sizeof(falls)/sizeof(*falls);w++)
    {
        u32 seed=falls[w].seed;
        Begin(seed,54);
        unsigned hits=0, pools=0;
        for(int dy=-4;dy<=19;dy++)for(int dx=-12;dx<=12;dx++)
        {
            s32 x=falls[w].x+dx,y=falls[w].y+dy;
            struct AtlasCell c;struct AtlasPokemonSpawn actual,plain,dive;
            AtlasTerrain_Sample(x,y,&c);
            if(c.waterform!=ATLAS_RIVER)continue;
            bool8 safe=c.landform==ATLAS_PLUNGE_POOL || c.landform==ATLAS_SMALL_FALL_FOOT;
            bool8 got=AtlasPokemon_SelectWorldLayer(x,y,seed,&c,ATLAS_LAYER_SURFACE,&actual);
            if(!safe)
            {
                if(c.landform>ATLAS_KNOLL){assert(!got);hazards++;}
                continue;
            }
            wet++;pools++;
            u16 floor,sem=AtlasTiles_Describe(x,y,&floor);
            assert(AtlasHydraulic_Swimmable(AtlasTerrain_Tile(x,y),sem));
            assert(AtlasPokemon_WorldMicrohabitat(x,y,seed,&c,ATLAS_LAYER_SURFACE)==ATLAS_MICROHABITAT_RECEIVING_WATER);
            assert(AtlasPokemon_WorldMicrohabitat(x,y,seed^1,&c,ATLAS_LAYER_SURFACE)==ATLAS_MICROHABITAT_NONE);
            assert(!AtlasPokemon_SelectWorldLayer(x,y,seed,&c,ATLAS_LAYER_UNDERWATER,&dive));
            /* Generic fixtures retain the old exclusion. */
            assert(!AtlasPokemon_SelectBasinLayer(x,y,seed,&c,ATLAS_PLAN_SEA,ATLAS_LAYER_SURFACE,&plain));
            c.landform=ATLAS_PLAIN;
            assert(got==AtlasPokemon_SelectWorld(x,y,seed,&c,&plain));
            assert(actual.species==plain.species && actual.graphicsId==plain.graphicsId && actual.rarity==plain.rarity);
            if(got){
                struct AtlasRangeContext range;
                assert(AtlasRange_Init(&range,x,y,seed) && AtlasRange_Allows(&range,actual.species));
                hits++;
                printf("  freshwater birth seed=%u at %d,%d species=%u rarity=%u\n",seed,x,y,actual.species,actual.rarity);
            }
        }
        assert(pools);
        printf("  seed=%u receiving cells=%u eligible=%u\n",seed,pools,hits);
        births+=hits;worlds+=!!hits;
    }
    /* Use a known positive candidate: a negative cannot pass solely
     * because the generic 1% density roll happened to reject it. */
    const s32 x=27546587,y=-124454;const u32 seed=2928217779u;
    Begin(seed,54);
    struct AtlasCell c;struct AtlasPokemonSpawn proof;
    AtlasTerrain_Sample(x,y,&c);
    assert(c.landform==ATLAS_PLUNGE_POOL && AtlasPokemon_SelectWorld(x,y,seed,&c,&proof));
    for(unsigned form=ATLAS_FALL_LIP;form<=ATLAS_PLUNGE_POOL+1;form++)
    {
        c.landform=form;
        for(unsigned medium=ATLAS_DRY;medium<=ATLAS_LAKE;medium++)
        {
            c.waterform=medium;
            bool8 valid=medium==ATLAS_RIVER && (form==ATLAS_SMALL_FALL_FOOT || form==ATLAS_PLUNGE_POOL);
            assert((AtlasPokemon_WorldMicrohabitat(x,y,seed,&c,ATLAS_LAYER_SURFACE)==ATLAS_MICROHABITAT_RECEIVING_WATER)==valid);
            if(medium!=ATLAS_DRY || !AtlasLandform_IsOpenHydraulicShoulder(form))
                assert(AtlasPokemon_SelectHabitatLayer(x,y,seed,&c,ATLAS_PLAN_SEA,ATLAS_LAYER_SURFACE,ATLAS_MICROHABITAT_RECEIVING_WATER,&proof)==valid);
        }
    }
    gAtlasPlanReady=FALSE;c.waterform=ATLAS_RIVER;c.landform=ATLAS_PLUNGE_POOL;
    assert(!AtlasPokemon_SelectWorld(x,y,seed,&c,&proof));
    Begin(42,53);
    for(unsigned medium=ATLAS_DRY;medium<=ATLAS_LAKE;medium++)for(unsigned f=ATLAS_SMALL_FALL_LIP;f<=ATLAS_PLUNGE_POOL;f++){
        struct AtlasCell c={.landform=f,.waterform=medium};
        assert(AtlasPokemon_WorldMicrohabitat(22545739,-468048,42,&c,ATLAS_LAYER_SURFACE)==ATLAS_MICROHABITAT_NONE);
        controls++;
    }
    assert(births>0 && worlds>=2 && hazards>0);
    printf("PASS %u swimmable receiving tiles, %u hazards, %u natural candidate births in %u/6 worlds, %u legacy controls\n",wet,hazards,births,worlds,controls);
}
