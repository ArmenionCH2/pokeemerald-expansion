/* Natural New Game starts and real ready tile words; no roster/carving fixture.
 * A 513x513 equal window is sampled in each of eight predeclared worlds. */
#include "global.h"
#include "atlas_world.h"
#include "atlas_plan.h"
#include "atlas_pokemon.h"
#include "atlas_pokemon_bank.h"
#include "atlas_range.h"
#include "atlas_tiles.h"
#include "atlas_water_suitability.h"
#include "constants/species.h"
#include <assert.h>
#include <stdio.h>
static unsigned oldCounts[NUM_SPECIES],newCounts[NUM_SPECIES],
                oldBanks[NUM_SPECIES],newBanks[NUM_SPECIES];
// Use current generated wetland membership as a negative control for
// already-appropriate ground ecologies, independent of the new selector.
#include "../../src/data/atlas_habitats.h"
#include "../../src/data/atlas_habitat_supplements.h"
#include "../../src/data/atlas_land_calibration.h"
static bool8 OldWetland(u16 species)
{
    for(unsigned i=sLandPoolStarts[POOL_WETLAND][0];i<sLandPoolStarts[POOL_WETLAND][1];i++)
        if(sLandPools[i]==species)return TRUE;
    unsigned count;
    const u16 *p=AtlasHabitatSupplement_LandSpan(POOL_WETLAND,0,&count);
    for(unsigned i=0;i<count;i++)if(p[i]==species)return TRUE;
    p=AtlasHabitatCalibration_LandSpan(POOL_WETLAND,0,&count);
    for(unsigned i=0;i<count;i++)if(p[i]==species)return TRUE;
    return FALSE;
}
static const u32 worlds[]={2928217779u,1571784640u,1548080719u,1736181888u,
                            42u,1704718496u,0u,4220706268u};
static u32 Mix(u32 x){x=(x^(x>>16))*0x7feb352du;x=(x^(x>>15))*0x846ca68bu;return x^(x>>16);}
static bool8 Common(u32 seed,s32 x,s32 y)
{
    return Mix(Mix(seed^(u32)x*0x9e3779b1u^(u32)y*0x85ebca77u)^0xc8013ea4u)%1000<700;
}
static void Start(u32 seed,unsigned gen)
{
    assert(AtlasWorld_SetGeneration(gen) && AtlasPlan_Begin(seed));
    while(!AtlasPlan_Step(256)){}
}
static enum AtlasBankEvidence Bank(s32 x,s32 y,u16 entries[4],u16 semantics[4])
{
    static const s8 dx[]={-1,1,0,0},dy[]={0,0,-1,1};
    for(unsigned i=0;i<4;i++){
        u16 floor;
        entries[i]=AtlasTerrain_Tile(x+dx[i],y+dy[i]);
        semantics[i]=AtlasTiles_Describe(x+dx[i],y+dy[i],&floor);
    }
    return AtlasPokemon_BankEvidence(entries,semantics,15);
}
int main(void)
{
    setbuf(stdout,NULL);
    unsigned bankSites=0,oldBank=0,nowBank=0,changes=0,slowCount=0,duckCount=0,outside=0,coast=0,tests=0;
    u16 knownWater=0; s32 firstX=0,firstY=0;u32 firstSeed=0;struct AtlasCell firstCell={0};
    for(unsigned w=0;w<sizeof(worlds)/sizeof(*worlds);w++)
    {
        u32 seed=worlds[w];s32 cx,cy;Start(seed,54);
        assert(AtlasTerrain_FindNewGameSpawn(&cx,&cy));
        unsigned wb=0,wold=0,wnew=0,wchange=0,totalOld=0,totalNew=0,wet=0;
        memset(oldCounts,0,sizeof oldCounts);memset(newCounts,0,sizeof newCounts);
        memset(oldBanks,0,sizeof oldBanks);memset(newBanks,0,sizeof newBanks);
        for(int dy=-256;dy<=256;dy++)for(int dx=-256;dx<=256;dx++){
            s32 x=cx+dx,y=cy+dy;struct AtlasCell c;struct AtlasPokemonSpawn old,actual;
            if(!AtlasPokemon_IsCandidate(x,y,seed))continue;
            AtlasTerrain_Sample(x,y,&c);
            if(c.waterform!=ATLAS_DRY || c.temperature<45 || c.biome==ATLAS_TUNDRA){
                assert(!AtlasPokemon_FreshwaterAffinity(x,y,seed,&c,ATLAS_LAYER_SURFACE));
                struct AtlasPokemonSpawn previous,unchanged;
                bool8 a=AtlasPokemon_SelectWorld(x,y,seed,&c,&previous);
                bool8 b=AtlasPokemon_SelectHabitatLayer(x,y,seed,&c,ATLAS_PLAN_SEA,ATLAS_LAYER_SURFACE,ATLAS_MICROHABITAT_FRESHWATER_BANK,&unchanged);
                // Sea selection needs its actual planner basin and may
                // therefore differ from an explicitly passed sea datum.
                if(c.waterform!=ATLAS_SEA){
                    assert(a==b && previous.species==unchanged.species);
                }
                if(a){oldCounts[previous.species]++;newCounts[previous.species]++;totalOld++;totalNew++;wet+=c.waterform!=ATLAS_DRY;}
                continue;
            }
            u16 e=AtlasTerrain_Tile(x,y);
            if((e&0xC00) || AtlasSwim_Water(e))continue;
            bool8 was=AtlasPokemon_SelectWorld(x,y,seed,&c,&old);
            u16 entries[4],semantics[4];enum AtlasBankEvidence bank=Bank(x,y,entries,semantics);
            u16 affinity=AtlasPokemon_FreshwaterAffinity(x,y,seed,&c,ATLAS_LAYER_SURFACE);
            assert(!affinity || Common(seed,x,y));
            bool8 got=affinity && bank==ATLAS_BIRTH_BANK_FRESHWATER
                ? AtlasPokemon_SelectHabitatLayer(x,y,seed,&c,ATLAS_PLAN_SEA,ATLAS_LAYER_SURFACE,ATLAS_MICROHABITAT_FRESHWATER_BANK,&actual)
                : AtlasPokemon_SelectWorld(x,y,seed,&c,&actual);
            assert(was==got);
            if(was){oldCounts[old.species]++;totalOld++;newCounts[actual.species]++;totalNew++;}
            bool8 expected=was && affinity && bank==ATLAS_BIRTH_BANK_FRESHWATER;
            if(was&&OldWetland(old.species)){
                assert(!affinity && actual.species==old.species);
            }
            if(expected){
                assert(!OldWetland(old.species));
                struct AtlasRangeContext range;
                assert(got && actual.species==affinity && actual.rarity==ATLAS_POKEMON_COMMON
                    && AtlasRange_Init(&range,x,y,seed) && AtlasRange_Allows(&range,actual.species));
                assert(c.landform!=ATLAS_COAST && c.landform!=ATLAS_ROCK_COAST && c.elevation<=195);
                struct AtlasPokemonSpawn wrap;
                assert(AtlasPokemon_SelectHabitatLayer(x-ATLAS_WORLD_WIDTH,y,seed,&c,ATLAS_PLAN_SEA,ATLAS_LAYER_SURFACE,ATLAS_MICROHABITAT_FRESHWATER_BANK,&wrap)
                    && wrap.species==actual.species);
                if(!changes){firstX=x;firstY=y;firstSeed=seed;firstCell=c;}
                for(unsigned i=0;i<4;i++)if(AtlasPokemon_BankEvidence(entries,semantics,1u<<i)==ATLAS_BIRTH_BANK_FRESHWATER){
                    knownWater=entries[i];break;
                }
                slowCount+=actual.species==SPECIES_SLOWPOKE;duckCount+=actual.species==SPECIES_QUAXLY;
                printf("NEW bank seed=%u at %d,%d old=%u new=%u\n",seed,x,y,old.species,actual.species);
            } else {
                assert(was==got && old.species==actual.species && old.rarity==actual.rarity && old.graphicsId==actual.graphicsId);
                if(bank!=ATLAS_BIRTH_BANK_FRESHWATER)outside++;
                else if(c.landform==ATLAS_COAST || c.landform==ATLAS_ROCK_COAST)coast++;
            }
            if(!Common(seed,x,y)){assert(!affinity);continue;}
            if(bank==ATLAS_BIRTH_BANK_FRESHWATER){
                wb++;if(was){oldBanks[old.species]++;newBanks[actual.species]++;}
                wold+=old.species==SPECIES_QUAXLY||old.species==SPECIES_SLOWPOKE;
                wnew+=actual.species==SPECIES_QUAXLY||actual.species==SPECIES_SLOWPOKE;
            }
            wchange+=expected && actual.species!=old.species;
        }
        unsigned distinctOld=0,distinctNew=0,bankOld=0,bankNew=0;
        for(unsigned i=1;i<NUM_SPECIES;i++){
            distinctOld+=!!oldCounts[i];distinctNew+=!!newCounts[i];bankOld+=!!oldBanks[i];bankNew+=!!newBanks[i];
            if(OldWetland(i))assert(oldBanks[i]<=newBanks[i]);
            if(oldBanks[i]!=newBanks[i]){
                printf("DIVERSITY changed bank species=%u totalBefore=%u totalAfter=%u bankBefore=%u bankAfter=%u\n",
                       i,oldCounts[i],newCounts[i],oldBanks[i],newBanks[i]);
                if(oldCounts[i])assert(newCounts[i]);
            }
        }
        assert(totalOld==totalNew && distinctNew>=distinctOld);
        printf("WORLD %u common bank sites=%u desired before=%u after=%u changes=%u realized=%u/%u distinct=%u/%u bankDistinct=%u/%u wetBirths=%u\n",
             seed,wb,wold,wnew,wchange,totalOld,totalNew,distinctOld,distinctNew,bankOld,bankNew,wet);
        bankSites+=wb;oldBank+=wold;nowBank+=wnew;changes+=wchange;
    }
    assert(bankSites==57 && oldBank==5 && nowBank>oldBank && changes && slowCount && !duckCount && knownWater);
    assert(outside && coast);
    /* Enumerate bounded neighborhood publication states and every numeric
     * river phase, nonriver medium and unknown. Water word from a real bank. */
    for(unsigned ready=0;ready<16;ready++)for(unsigned valid=0;valid<16;valid++){
        u16 entries[4],semantics[4];
        for(unsigned i=0;i<4;i++){
            entries[i]=(valid&(1u<<i))?knownWater:0;
            semantics[i]=(valid&(1u<<i))?ATLAS_RIVER:ATLAS_DRY;
        }
        enum AtlasBankEvidence expected=(ready&valid)?ATLAS_BIRTH_BANK_FRESHWATER:ready==15?ATLAS_BIRTH_BANK_NONE:ATLAS_BIRTH_BANK_UNKNOWN;
        assert(AtlasPokemon_BankEvidence(entries,semantics,ready)==expected);tests++;
    }
    for(unsigned role=0;role<16;role++){
        u16 entries[4]={knownWater,0,0,0},semantics[4]={ATLAS_RIVER|(role<<4),0,0,0};
        assert(AtlasPokemon_BankEvidence(entries,semantics,15)==
            ((role==0||role==7||role==8)?ATLAS_BIRTH_BANK_FRESHWATER:ATLAS_BIRTH_BANK_NONE));tests++;
    }
    u16 entries[4]={knownWater,0,0,0},semantics[4]={ATLAS_SEA,0,0,0};
    assert(AtlasPokemon_BankEvidence(entries,semantics,15)==ATLAS_BIRTH_BANK_NONE);
    semantics[0]=ATLAS_LAKE;assert(AtlasPokemon_BankEvidence(entries,semantics,15)==ATLAS_BIRTH_BANK_FRESHWATER);
    Start(firstSeed,54);
    assert(AtlasPokemon_FreshwaterAffinity(firstX,firstY,firstSeed,&firstCell,ATLAS_LAYER_SURFACE));
    assert(!AtlasPokemon_FreshwaterAffinity(firstX,firstY,firstSeed+1,&firstCell,ATLAS_LAYER_SURFACE));
    assert(!AtlasPokemon_FreshwaterAffinity(firstX,firstY,firstSeed,&firstCell,ATLAS_LAYER_UNDERWATER));
    struct AtlasCell cold=firstCell;cold.temperature=44;
    assert(!AtlasPokemon_FreshwaterAffinity(firstX,firstY,firstSeed,&cold,ATLAS_LAYER_SURFACE));
    cold=firstCell;cold.elevation=196;assert(!AtlasPokemon_FreshwaterAffinity(firstX,firstY,firstSeed,&cold,ATLAS_LAYER_SURFACE));
    Start(firstSeed,53);
    assert(!AtlasPokemon_FreshwaterAffinity(firstX,firstY,firstSeed,&firstCell,ATLAS_LAYER_SURFACE));
    /* The native world guard will supply NONE in an older world. A
     * pure explicit-context fixture may exercise its supplied zone
     * without linking world globals, just like the existing volcano. */
    struct AtlasPokemonSpawn old,now;
    assert(AtlasPokemon_SelectWorld(firstX,firstY,firstSeed,&firstCell,&old)==AtlasPokemon_SelectHabitatLayer(firstX,firstY,firstSeed,&firstCell,ATLAS_PLAN_SEA,ATLAS_LAYER_SURFACE,AtlasPokemon_FreshwaterAffinity(firstX,firstY,firstSeed,&firstCell,ATLAS_LAYER_SURFACE)?ATLAS_MICROHABITAT_FRESHWATER_BANK:ATLAS_MICROHABITAT_NONE,&now));
    assert(old.species==now.species && old.rarity==now.rarity);
    Start(42,54);
    unsigned equal=0,rejectedAffinity=0;
    for(unsigned seed=0;seed<64;seed++)
      for(unsigned n=0;n<32768;n++){
        s32 x=n*1217u%ATLAS_WORLD_WIDTH,y=0;
        struct AtlasCell cell={.waterform=ATLAS_DRY,.landform=ATLAS_PLAIN,
            .biome=n%8+1,.temperature=30+25*(n%8),.elevation=(n&8)?128:210,.moisture=140};
        struct AtlasPokemonSpawn prev,next;
        if(!AtlasPokemon_IsCandidate(x,y,seed))continue;
        bool8 a=AtlasPokemon_SelectBasinLayer(x,y,seed,&cell,ATLAS_PLAN_SEA,ATLAS_LAYER_SURFACE,&prev);
        bool8 b=AtlasPokemon_SelectHabitatLayer(x,y,seed,&cell,ATLAS_PLAN_SEA,ATLAS_LAYER_SURFACE,ATLAS_MICROHABITAT_FRESHWATER_BANK,&next);
        assert(a==b);
        if(a && OldWetland(prev.species))assert(prev.species==next.species);
        rejectedAffinity+=!a;equal++;
    }
    assert(equal>10000 && rejectedAffinity>0);
    printf("PASS %u explicit bank-context density comparisons including %u rejected ordinary draws\n",equal,rejectedAffinity);
    printf("PASS common banks %u, desired before %u after %u, changed %u, affinity Slowpoke %u Quaxly %u; %u outside, %u coastal and %u ready/hazard controls, legacy untouched\n",
        bankSites,oldBank,nowBank,changes,slowCount,duckCount,outside,coast,tests);
}
