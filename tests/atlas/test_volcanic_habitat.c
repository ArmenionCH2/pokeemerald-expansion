#include "global.h"
#include "atlas_pokemon.h"
#include "atlas_plan.h"
#include "atlas_volcano.h"
#include "atlas_range.h"
#include "atlas_land_suitability.h"
#include "constants/event_objects.h"
#include "constants/species.h"
#include <assert.h>
#include <limits.h>
#include <stdio.h>

/* Host mocks isolate coordinate policy from terrain generation. Actual
 * planner/terrain volcano witnesses use a separate real-world sampler.
 * Count calls to the expensive coordinate sampler; a whole-Dex scan or
 * multiple morphology queries per candidate is not an acceptable overlay. */
u32 gAtlasWorldSeed;
bool8 gAtlasPlanReady;
static u16 sGeneration;
static unsigned sVolcanoCalls, sPlanCalls;
static bool8 sHasVolcano;
static u16 sRadius, sDistance;
static s32 sLastX, sLastY;

u16 AtlasWorld_Generation(void) { return sGeneration; }
bool8 AtlasVolcano_Sample(s32 x,s32 y,struct AtlasVolcano *out)
{
    assert(x>=0 && x<ATLAS_WORLD_WIDTH && out);
    ++sVolcanoCalls;
    sLastX=x;sLastY=y;
    if(!sHasVolcano)return FALSE;
    *out=(struct AtlasVolcano){.x=x,.y=y,.radius=sRadius,.distance=sDistance,.uplift=40};
    return TRUE;
}
void AtlasPlan_SampleDetail(s32 x,s32 y,struct AtlasPlanSample *out)
{
    (void)x;(void)y;
    ++sPlanCalls;
    *out=(struct AtlasPlanSample){.height=ATLAS_PLAN_SEA};
}
static u32 Mix(u32 value)
{
    value ^= value>>16;value *= 0x7FEB352Du;
    value ^= value>>15;value *= 0x846CA68Bu;
    return value^(value>>16);
}
static s32 Canonical(s32 x)
{
    s64 r=(s64)x%ATLAS_WORLD_WIDTH;
    return r<0?r+ATLAS_WORLD_WIDTH:r;
}
static u32 Position(s32 x,s32 y,u32 seed)
{
    return Mix(seed ^ (u32)Canonical(x)*0x9E3779B1u ^ (u32)y*0x85EBCA77u);
}
static u8 Rarity(u32 h)
{
    unsigned roll=Mix(h^0xC8013EA4u)%1000;
    return roll<700?ATLAS_POKEMON_COMMON:roll<920?ATLAS_POKEMON_UNCOMMON:
           roll<990?ATLAS_POKEMON_RARE:ATLAS_POKEMON_VERY_RARE;
}
static void Same(bool8 a,struct AtlasPokemonSpawn *pa,bool8 b,struct AtlasPokemonSpawn *pb)
{
    assert(a==b);
    assert(pa->species==pb->species && pa->graphicsId==pb->graphicsId && pa->rarity==pb->rarity);
}

/* Independent expanded-ticket oracle. These constants pin the approved
 * ecological policy instead of importing the production profile array. */
struct OracleRow { u16 species;u8 rarity,slope,crater; };
static const struct OracleRow sRows[]={
    {SPECIES_NUMEL,ATLAS_POKEMON_UNCOMMON,4,2},
    {SPECIES_TORKOAL,ATLAS_POKEMON_UNCOMMON,2,1},
    {SPECIES_CAMERUPT,ATLAS_POKEMON_RARE,0,4},
    {SPECIES_GOLEM,ATLAS_POKEMON_RARE,0,2},
    {SPECIES_TURTONATOR,ATLAS_POKEMON_VERY_RARE,1,1},
};
#define ROWS (sizeof(sRows)/sizeof(sRows[0]))
static unsigned sSelected[2][ROWS],sMiss[2],sGate[2],sNoFamily[2];
static u16 Oracle(s32 x,s32 y,u32 seed,const struct AtlasCell *cell,unsigned zone)
{
    u32 hash=Position(x,y,seed);
    unsigned z=zone==ATLAS_MICROHABITAT_VOLCANIC_CRATER;
    u8 rarity=Rarity(hash);
    if((Mix(hash^0xB7493A21u)&3)>=(z?3:1)) {++sGate[z];return SPECIES_NONE;}
    struct AtlasRangeContext range;
    assert(AtlasRange_Init(&range,x,y,seed));
    u16 tickets[16];
    unsigned count=0;
    for(unsigned i=0;i<ROWS;i++)
    {
        const struct OracleRow *r=&sRows[i];
        unsigned weight=z?r->crater:r->slope;
        if(r->rarity!=rarity || !weight)continue;
        if(!AtlasRange_Allows(&range,r->species)){++sNoFamily[z];continue;}
        if(!AtlasLandSuitability_Allows(r->species,cell))continue;
        while(weight--){assert(count<sizeof(tickets)/sizeof(tickets[0]));tickets[count++]=r->species;}
    }
    if(!count){++sMiss[z];return SPECIES_NONE;}
    u16 species=tickets[Mix(hash^0x39B4D168u)%count];
    for(unsigned i=0;i<ROWS;i++)if(sRows[i].species==species){++sSelected[z][i];break;}
    return species;
}

static unsigned sCandidates,sPairs;
static void Selection(void)
{
    static const u32 seeds[]={0,42,3833228140u,1704718496u};
    struct AtlasCell c={.elevation=170,.temperature=170,.moisture=120,.biome=ATLAS_FOREST,.landform=ATLAS_HILL,.waterform=ATLAS_DRY,.valley=255};
    for(unsigned si=0;si<sizeof(seeds)/sizeof(seeds[0]);si++)
    for(unsigned band=0;band<ATLAS_RANGE_SECTORS;band++)
    {
        u32 seed=seeds[si];
        s32 origin=(u64)band*ATLAS_WORLD_WIDTH/ATLAS_RANGE_SECTORS;
        for(s32 n=0;n<32768;n++)
        {
            s32 x=origin+n,y=12345+(n%127)*17;
            bool8 candidate=Mix(Position(x,y,seed)^0xA341316Cu)%1000<10;
            assert(AtlasPokemon_IsCandidateLayer(x,y,seed,ATLAS_LAYER_SURFACE)==candidate);
            if(!candidate)continue;
            ++sCandidates;
            c.biome=1+(n%8);if(c.biome==ATLAS_TUNDRA)c.biome=ATLAS_FOREST;
            c.temperature=45+n%211;
            struct AtlasPokemonSpawn baseline,none;
            bool8 base=AtlasPokemon_SelectBasinLayer(x,y,seed,&c,ATLAS_PLAN_SEA,ATLAS_LAYER_SURFACE,&baseline);
            bool8 b=AtlasPokemon_SelectHabitatLayer(x,y,seed,&c,ATLAS_PLAN_SEA,ATLAS_LAYER_SURFACE,ATLAS_MICROHABITAT_NONE,&none);
            Same(base,&baseline,b,&none);
            for(unsigned zone=ATLAS_MICROHABITAT_VOLCANIC_SLOPE;zone<=ATLAS_MICROHABITAT_VOLCANIC_CRATER;zone++)
            {
                struct AtlasPokemonSpawn actual,wrapped;
                bool8 valid=AtlasPokemon_SelectHabitatLayer(x,y,seed,&c,ATLAS_PLAN_SEA,ATLAS_LAYER_SURFACE,zone,&actual);
                bool8 w=AtlasPokemon_SelectHabitatLayer(x-ATLAS_WORLD_WIDTH,y,seed,&c,ATLAS_PLAN_SEA,ATLAS_LAYER_SURFACE,zone,&wrapped);
                Same(valid,&actual,w,&wrapped);
                u16 expected=Oracle(x,y,seed,&c,zone);
                if(!expected)Same(base,&baseline,valid,&actual);
                else
                {
                    assert(valid && actual.species==expected);
                    assert(actual.graphicsId==(OBJ_EVENT_MON|expected));
                    assert(actual.rarity==Rarity(Position(x,y,seed)));
                    struct AtlasRangeContext ctx;
                    assert(AtlasRange_Init(&ctx,x,y,seed) && AtlasRange_Allows(&ctx,expected));
                }
                ++sPairs;
            }
        }
    }
    // Every legal zone/species pair actually observed; Camerupt/Golem only
    // crater, and no invented COMMON specialist or rarity re-roll.
    for(unsigned z=0;z<2;z++)
    for(unsigned i=0;i<ROWS;i++)
    {
        unsigned weight=z?sRows[i].crater:sRows[i].slope;
        assert(!!sSelected[z][i]==!!weight);
        printf("PASS %s species=%u rank selections=%u\n",z?"crater":"slope",sRows[i].species,sSelected[z][i]);
    }
    assert(sNoFamily[0] && sNoFamily[1] && sGate[0] && sGate[1] && sMiss[0] && sMiss[1]);
    assert(sCandidates>10000 && sPairs==sCandidates*2);
    printf("PASS independent expanded-ticket ordinal and seam: %u candidate coordinates, %u zone checks\n",sCandidates,sPairs);
}

static s32 Candidate(u32 seed,s32 y)
{
    for(s32 x=0;x<100000;x++)if(AtlasPokemon_IsCandidateLayer(x,y,seed,ATLAS_LAYER_SURFACE))return x;
    assert(FALSE);return 0;
}
static void Context(void)
{
    struct AtlasCell c={.elevation=170,.temperature=45,.moisture=50,.biome=ATLAS_GRASSLAND,.landform=ATLAS_HILL,.waterform=ATLAS_DRY,.valley=255};
    gAtlasWorldSeed=42;gAtlasPlanReady=TRUE;sGeneration=34;
    sHasVolcano=TRUE;sRadius=100;sDistance=24;
    const s32 y=12345,x=Candidate(gAtlasWorldSeed,y);
    unsigned n0=sVolcanoCalls;
    assert(AtlasPokemon_WorldMicrohabitat(x,y,42,&c,ATLAS_LAYER_SURFACE)==ATLAS_MICROHABITAT_VOLCANIC_CRATER);
    assert(sVolcanoCalls==++n0 && sLastX==x && sLastY==y);
    sDistance=25; // floor(radius / 4) boundary; rim begins here.
    assert(AtlasPokemon_WorldMicrohabitat(x-ATLAS_WORLD_WIDTH,y,42,&c,ATLAS_LAYER_SURFACE)==ATLAS_MICROHABITAT_VOLCANIC_SLOPE);
    assert(sVolcanoCalls==++n0 && sLastX==x && sLastY==y);
    sDistance=99;
    assert(AtlasPokemon_WorldMicrohabitat(x+ATLAS_WORLD_WIDTH,y,42,&c,ATLAS_LAYER_SURFACE)==ATLAS_MICROHABITAT_VOLCANIC_SLOPE);
    assert(sVolcanoCalls==++n0);
    sDistance=100;
    assert(AtlasPokemon_WorldMicrohabitat(x,y,42,&c,ATLAS_LAYER_SURFACE)==ATLAS_MICROHABITAT_NONE);
    assert(sVolcanoCalls==++n0);
    sRadius=0;sDistance=0;
    assert(AtlasPokemon_WorldMicrohabitat(x,y,42,&c,ATLAS_LAYER_SURFACE)==ATLAS_MICROHABITAT_NONE);
    assert(sVolcanoCalls==++n0);
    sRadius=100;sHasVolcano=FALSE;sDistance=0;
    assert(AtlasPokemon_WorldMicrohabitat(x,y,42,&c,ATLAS_LAYER_SURFACE)==ATLAS_MICROHABITAT_NONE);
    assert(sVolcanoCalls==++n0);
    sHasVolcano=TRUE;
    sGeneration=13;
    assert(AtlasPokemon_WorldMicrohabitat(x,y,42,&c,ATLAS_LAYER_SURFACE)==ATLAS_MICROHABITAT_VOLCANIC_CRATER);
    assert(sVolcanoCalls==++n0);
    sGeneration=12;
    assert(AtlasPokemon_WorldMicrohabitat(x,y,42,&c,ATLAS_LAYER_SURFACE)==ATLAS_MICROHABITAT_NONE);
    sGeneration=34;gAtlasPlanReady=FALSE;
    assert(AtlasPokemon_WorldMicrohabitat(x,y,42,&c,ATLAS_LAYER_SURFACE)==ATLAS_MICROHABITAT_NONE);
    gAtlasPlanReady=TRUE;
    assert(AtlasPokemon_WorldMicrohabitat(x,y,43,&c,ATLAS_LAYER_SURFACE)==ATLAS_MICROHABITAT_NONE);
    assert(AtlasPokemon_WorldMicrohabitat(x,-ATLAS_WORLD_HALF_HEIGHT-1,42,&c,ATLAS_LAYER_SURFACE)==ATLAS_MICROHABITAT_NONE);
    assert(AtlasPokemon_WorldMicrohabitat(x,ATLAS_WORLD_HALF_HEIGHT,42,&c,ATLAS_LAYER_SURFACE)==ATLAS_MICROHABITAT_NONE);
    assert(AtlasPokemon_WorldMicrohabitat(x,y,42,NULL,ATLAS_LAYER_SURFACE)==ATLAS_MICROHABITAT_NONE);
    assert(AtlasPokemon_WorldMicrohabitat(x,y,42,&c,ATLAS_LAYER_UNDERWATER)==ATLAS_MICROHABITAT_NONE);
    assert(AtlasPokemon_WorldMicrohabitat(x,y,42,&c,ATLAS_LAYER_COUNT)==ATLAS_MICROHABITAT_NONE);
    c.temperature=44;
    assert(AtlasPokemon_WorldMicrohabitat(x,y,42,&c,ATLAS_LAYER_SURFACE)==ATLAS_MICROHABITAT_NONE);
    c.temperature=45;c.biome=ATLAS_TUNDRA;
    assert(AtlasPokemon_WorldMicrohabitat(x,y,42,&c,ATLAS_LAYER_SURFACE)==ATLAS_MICROHABITAT_NONE);
    c.biome=ATLAS_OCEAN;
    assert(AtlasPokemon_WorldMicrohabitat(x,y,42,&c,ATLAS_LAYER_SURFACE)==ATLAS_MICROHABITAT_NONE);
    c.biome=255;
    assert(AtlasPokemon_WorldMicrohabitat(x,y,42,&c,ATLAS_LAYER_SURFACE)==ATLAS_MICROHABITAT_NONE);
    c.biome=ATLAS_GRASSLAND;c.landform=ATLAS_RAPID;
    assert(AtlasPokemon_WorldMicrohabitat(x,y,42,&c,ATLAS_LAYER_SURFACE)==ATLAS_MICROHABITAT_NONE);
    c.landform=ATLAS_HILL;
    for(unsigned water=ATLAS_SEA;water<=ATLAS_LAKE;water++)
    {
        c.waterform=water;
        assert(AtlasPokemon_WorldMicrohabitat(x,y,42,&c,ATLAS_LAYER_SURFACE)==ATLAS_MICROHABITAT_NONE);
    }
    c.waterform=ATLAS_DRY;
    s32 non=x+1;while(AtlasPokemon_IsCandidateLayer(non,y,42,ATLAS_LAYER_SURFACE))++non;
    assert(AtlasPokemon_WorldMicrohabitat(non,y,42,&c,ATLAS_LAYER_SURFACE)==ATLAS_MICROHABITAT_NONE);
    assert(sVolcanoCalls==n0 && !sPlanCalls);
    // The world entry chooses the derived coordinate context, never a
    // biome-only approximation; nonvolcanic and legacy worlds are exact.
    struct AtlasPokemonSpawn direct,world,base;
    bool8 d=AtlasPokemon_SelectHabitatLayer(x,y,42,&c,ATLAS_PLAN_SEA,ATLAS_LAYER_SURFACE,ATLAS_MICROHABITAT_VOLCANIC_CRATER,&direct);
    bool8 w=AtlasPokemon_SelectWorldLayer(x,y,42,&c,ATLAS_LAYER_SURFACE,&world);
    Same(d,&direct,w,&world);assert(sVolcanoCalls==++n0);
    bool8 old=AtlasPokemon_SelectBasinLayer(x,y,42,&c,ATLAS_PLAN_SEA,ATLAS_LAYER_SURFACE,&base);
    sHasVolcano=FALSE;
    w=AtlasPokemon_SelectWorldLayer(x,y,42,&c,ATLAS_LAYER_SURFACE,&world);
    Same(old,&base,w,&world);assert(sVolcanoCalls==++n0);
    sHasVolcano=TRUE;sGeneration=12;
    w=AtlasPokemon_SelectWorldLayer(x,y,42,&c,ATLAS_LAYER_SURFACE,&world);
    Same(old,&base,w,&world);assert(sVolcanoCalls==n0);
    sGeneration=34;gAtlasPlanReady=FALSE;
    w=AtlasPokemon_SelectWorldLayer(x,y,42,&c,ATLAS_LAYER_SURFACE,&world);
    Same(old,&base,w,&world);assert(sVolcanoCalls==n0);
    gAtlasPlanReady=TRUE;
    assert(!AtlasPokemon_SelectWorldLayer(x,y,42,&c,ATLAS_LAYER_SURFACE,NULL));
    assert(sVolcanoCalls==n0);
    gAtlasWorldSeed=43;
    w=AtlasPokemon_SelectWorldLayer(x,y,42,&c,ATLAS_LAYER_SURFACE,&world);
    Same(old,&base,w,&world);assert(sVolcanoCalls==n0);
    printf("PASS world context: exactly one canonical morphology query per valid candidate, zero for invalid medium/seed/generation/plan/climate/poles/noncandidate\n");
}

static void Refusals(void)
{
    const s32 y=222;
    struct AtlasCell c={.elevation=160,.temperature=180,.biome=ATLAS_FOREST,.landform=ATLAS_HILL,.waterform=ATLAS_DRY};
    // Context injection alone is insufficient: water/underwater/invalid
    // layer and cold climates must not become terrestrial specialists.
    for(unsigned i=0;i<8;i++)
    {
        c.temperature=i==0?44:180;c.biome=i==1?ATLAS_TUNDRA:ATLAS_FOREST;
        c.waterform=(i>=2 && i<=4)?i-1:ATLAS_DRY;
        unsigned layer=i==5?ATLAS_LAYER_UNDERWATER:i==6?ATLAS_LAYER_COUNT:ATLAS_LAYER_SURFACE;
        s32 x=Candidate(42,y);
        for(unsigned j=0;j<1000;j++,x++)
        {
            struct AtlasPokemonSpawn base,other;
            bool8 a=AtlasPokemon_SelectBasinLayer(x,y,42,&c,ATLAS_PLAN_SEA,layer,&base);
            unsigned zone=i==7?255:ATLAS_MICROHABITAT_VOLCANIC_CRATER;
            bool8 b=AtlasPokemon_SelectHabitatLayer(x,y,42,&c,ATLAS_PLAN_SEA,layer,zone,&other);
            Same(a,&base,b,&other);
        }
    }
    printf("PASS 8000 invalid context comparisons; no marine/underwater/cold/invalid layer/unknown zone overlay\n");
}
int main(void)
{
    Context();Refusals();Selection();
    return 0;
}
