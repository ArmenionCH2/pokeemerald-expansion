/* Active policy acceptance. These are synthetic terrain cells passed through
 * the production selector, not natural sightings or real-world density. The
 * old broad-pool fingerprints run separately under ATLAS_HABITAT_LEGACY. */
#include <assert.h>
#include <limits.h>
#include <stdio.h>
#include "global.h"
#include "atlas_pokemon.h"
#include "atlas_range.h"
#include "atlas_land_suitability.h"
#include "atlas_water_suitability.h"
#include "atlas_aquatic.h"
#include "constants/species.h"
#include "constants/event_objects.h"
#include "../../src/data/atlas_habitats.h"
#include "../../src/data/atlas_water_habitats.h"
#include "../../src/data/atlas_habitat_supplements.h"
#include "../../src/data/atlas_land_calibration.h"
#ifdef ATLAS_HABITAT_LEGACY
#error "Active habitat contract must exercise ecological ranges"
#endif
#define COUNT(a) (sizeof(a)/sizeof((a)[0]))
static const u32 sSeeds[] = {3833228140u,42u};

static bool8 Registered(u16 species)
{
    for (unsigned i=0;i<COUNT(sLandPools);i++)
        if (sLandPools[i]==species) return TRUE;
    return AtlasAquatic_Species(species);
}

static unsigned Bits(u16 n)
{
    unsigned count=0;
    for (;n;n>>=1) count+=n&1u;
    return count;
}

static s32 SectorX(unsigned sector)
{
    return (s32)(((u32)sector*2+1)*ATLAS_WORLD_WIDTH/(ATLAS_RANGE_SECTORS*2));
}

static void CheckRoster(void)
{
    static bool8 roster[NUM_SPECIES];
    unsigned perSector[ATLAS_RANGE_SECTORS]={0};
    unsigned opposite[ATLAS_RANGE_SECTORS/2]={0};
    unsigned speciesCount=0,seedChanged=0;
    assert(COUNT(sLandPools)==428 && COUNT(sWaterPools)==72);
    assert(sLandPoolStarts[POOL_UPLAND][4]==428);
    assert(sWaterPoolStarts[ATLAS_COLD_SEA][4]==72);
    for (unsigned i=0;i<COUNT(sLandPools)+COUNT(sWaterPools);i++)
    {
        u16 id=i<COUNT(sLandPools)?sLandPools[i]:sWaterPools[i-COUNT(sLandPools)];
        assert(id>SPECIES_NONE && id<NUM_SPECIES && !roster[id]);
        assert(AtlasAquatic_Species(id)==(i>=COUNT(sLandPools)));
        roster[id]=TRUE;speciesCount++;
        u16 range=AtlasRange_Mask(id,sSeeds[0]),other=AtlasRange_Mask(id,sSeeds[1]);
        assert(!(range&~ATLAS_RANGE_MASK) && Bits(range)>=ATLAS_RANGE_MIN_SPAN && Bits(range)<=ATLAS_RANGE_MAX_SPAN);
        assert(!(other&~ATLAS_RANGE_MASK) && Bits(other)>=ATLAS_RANGE_MIN_SPAN && Bits(other)<=ATLAS_RANGE_MAX_SPAN);
        seedChanged+=range!=other;
        for (unsigned sector=0;sector<ATLAS_RANGE_SECTORS;sector++)
        {
            if (range&(1u<<sector)) perSector[sector]++;
            if (sector<ATLAS_RANGE_SECTORS/2 && (range&(1u<<sector))
                && (range&(1u<<(sector+ATLAS_RANGE_SECTORS/2)))) opposite[sector]++;
        }
        u16 family=AtlasRange_Family(id);
        assert(family>SPECIES_NONE && family<NUM_SPECIES);
        for (unsigned seed=0;seed<COUNT(sSeeds);seed++)
            assert(AtlasRange_Mask(id,sSeeds[seed])==AtlasRange_Mask(family,sSeeds[seed]));
    }
    assert(speciesCount==500 && seedChanged>375);
    for (unsigned sector=0;sector<ATLAS_RANGE_SECTORS;sector++)
    {
        // Every longitude band has a meaningful but distinctly incomplete
        // potential roster. Species with valid habitat still need to be found.
        assert(perSector[sector]>=125 && perSector[sector]<=437);
        printf("Potential range sector %u: %u/500 species\n",sector,perSector[sector]);
        if (sector<ATLAS_RANGE_SECTORS/2)
        {
            unsigned other=perSector[sector+ATLAS_RANGE_SECTORS/2],minimum=perSector[sector]<other?perSector[sector]:other;
            assert(opposite[sector]*4<minimum*3); // distant ranges differ materially
        }
    }
    assert(AtlasRange_Mask(SPECIES_NONE,sSeeds[0])==0);
    assert(AtlasRange_Mask(UINT16_MAX,sSeeds[0])==0);
}

/* Independent reproduction of the pinned candidate and rarity stream: a
 * rejection is allowed, but habitat policy cannot invent a candidate or
 * promote/demote its assigned rarity. */
static u32 Mix(u32 x)
{
    x^=x>>16;x*=0x7FEB352Du;x^=x>>15;x*=0x846CA68Bu;return x^(x>>16);
}
static u32 BirthHash(s32 x,s32 y,u32 seed,unsigned layer)
{
    u32 hash=Mix(seed^(u32)x*0x9E3779B1u^(u32)y*0x85EBCA77u);
    return layer==ATLAS_LAYER_UNDERWATER?Mix(hash^0xD1B54A35u):hash;
}
static unsigned ExpectedRarity(u32 hash)
{
    u32 roll=Mix(hash^0xC8013EA4u)%1000;
    return roll<700?0:roll<920?1:roll<990?2:3;
}
static enum LandPool ExpectedLandPool(const struct AtlasCell *cell,u32 hash)
{
    u32 draw=Mix(hash^0xDE97B31Du);
    if(cell->temperature<45 || cell->biome==ATLAS_TUNDRA)return POOL_TUNDRA;
    if(draw&3)
    {
        if(cell->elevation>195)return POOL_UPLAND;
        if(cell->landform==ATLAS_COAST || cell->landform==ATLAS_ROCK_COAST)return POOL_COAST;
    }
    switch(cell->biome)
    {
    case ATLAS_TAIGA:return POOL_TAIGA;
    case ATLAS_JUNGLE:return POOL_JUNGLE;
    case ATLAS_FOREST:return POOL_FOREST;
    case ATLAS_WETLAND:return POOL_WETLAND;
    case ATLAS_DESERT:return POOL_DESERT;
    case ATLAS_SAVANNA:return POOL_SAVANNA;
    default:return POOL_GRASSLAND;
    }
}
/* Independent table/selection oracle: linear lookup, explicit overlay
 * membership ordering, and an expanded ticket bag rather than the native
 * weighted masks. Preserves original rank selection for homogeneous pools. */
static u8 ExpectedWeight(unsigned pool,u16 species)
{
    for(unsigned i=sLandCalibrationStarts[pool];i<sLandCalibrationStarts[pool+1];i++)
        if(sLandCalibrationSpecies[i]==species)return sLandCalibrationWeights[i];
    return 2;
}
static u16 ExpectedLandSpecies(const struct AtlasRangeContext *range,
    const struct AtlasCell *cell,s32 x,s32 y,u32 seed,u32 hash,u8 rarity,
    bool8 *oldParity,bool8 *mixed,bool8 *removed,bool8 *additional)
{
    enum LandPool pool=ExpectedLandPool(cell,hash);
    u16 eligible[32], tickets[128], members[32], prior[32];
    unsigned count=0,n=0,total=0,oldCount=0,first=0,uniform=TRUE;
    u32 draw=Mix(hash^0xDE97B31Du),pick=draw>>4;
    if(rarity<ATLAS_POKEMON_RARE && (draw&12))
        pick=Mix(seed ^ ((u32)x>>16)*0x9E3779B1u
            ^ ((u32)(y+ATLAS_WORLD_HALF_HEIGHT)>>16)*0x85EBCA77u
            ^ (u32)pool*0xC2B2AE35u ^ rarity);
    for(unsigned i=sLandPoolStarts[pool][rarity];i<sLandPoolStarts[pool][rarity+1];i++)
    {assert(count<COUNT(members));members[count++]=sLandPools[i];}
    // Old supplemental order is unchanged and remains part of the old
    // selector's coordinate parity oracle.
    for(unsigned i=sLandSupplementStarts[pool][rarity];i<sLandSupplementStarts[pool][rarity+1];i++)
    {assert(count<COUNT(members));members[count++]=sLandSupplements[i];}
    unsigned originalCount=count;
    for(unsigned i=sLandCalibrationExtraStarts[pool][rarity];i<sLandCalibrationExtraStarts[pool][rarity+1];i++)
    {assert(count<COUNT(members));members[count++]=sLandCalibrationExtra[i];}
    *oldParity=TRUE;*mixed=FALSE;*removed=FALSE;*additional=FALSE;
    for(unsigned i=0;i<count;i++)
    {
        u16 id=members[i];u8 weight=ExpectedWeight(pool,id);
        assert(weight==0||weight==1||weight==2||weight==4);
        for(unsigned j=0;j<i;j++)assert(members[j]!=id);
        if(!AtlasRange_Allows(range,id))continue;
        if(!weight)*removed=TRUE; // actual geographic range includes removed membership
        if(!AtlasLandSuitability_Allows(id,cell))continue;
        if(i<originalCount)prior[oldCount++]=id;
        if(!weight){*oldParity=FALSE;continue;}
        if(i>=originalCount){*additional=TRUE;*oldParity=FALSE;}
        if(!n)first=weight;
        else uniform &= weight==first;
        eligible[n++]=id;
        for(unsigned t=0;t<weight;t++)tickets[total++]=id;
    }
    *mixed=!uniform;
    if(!uniform)*oldParity=FALSE;
    u16 expected=!n?SPECIES_NONE:uniform?eligible[pick%n]:tickets[pick%total];
    if(*oldParity)assert(expected==(oldCount?prior[pick%oldCount]:SPECIES_NONE));
    return expected;
}

static bool8 WaterMember(u16 id,unsigned pool,u8 rarity)
{
    if (!pool || pool>=COUNT(sWaterPoolStarts) || rarity>=4) return FALSE;
    for (u16 i=sWaterPoolStarts[pool][rarity];i<sWaterPoolStarts[pool][rarity+1];i++)
        if (id==sWaterPools[i]) return TRUE;
    for (unsigned i=sWaterSupplementStarts[pool][rarity];i<sWaterSupplementStarts[pool][rarity+1];i++)
        if (id==sWaterSupplements[i]) return TRUE;
    return FALSE;
}

static unsigned ExpectedWaterPool(const struct AtlasCell *c, u8 basin, unsigned layer)
{
    if(c->waterform!=ATLAS_SEA)return c->waterform;
    if(basin<=89 && layer==ATLAS_LAYER_UNDERWATER)return ATLAS_DEEP_SEA;
    if(c->temperature<135)return ATLAS_COLD_SEA;
    return basin<=111?ATLAS_OFFSHORE_SEA:ATLAS_SEA;
}

static u16 ExpectedWaterSpecies(const struct AtlasRangeContext *range,
    const struct AtlasCell *cell,u8 basin,u32 hash,u8 rarity,unsigned layer)
{
    unsigned pool=ExpectedWaterPool(cell,basin,layer);
    u16 eligible[32];
    unsigned count=0;
    for(unsigned i=sWaterPoolStarts[pool][rarity];i<sWaterPoolStarts[pool][rarity+1];i++)
    {
        u16 id=sWaterPools[i];
        if(AtlasRange_Allows(range,id))
        {assert(count<COUNT(eligible));eligible[count++]=id;}
    }
    for(unsigned i=sWaterSupplementStarts[pool][rarity];i<sWaterSupplementStarts[pool][rarity+1];i++)
    {
        u16 id=sWaterSupplements[i];
        if(AtlasRange_Allows(range,id))
        {assert(count<COUNT(eligible));eligible[count++]=id;}
    }
    return count?eligible[Mix(hash^0x6A09E667u)%count]:SPECIES_NONE;
}

static bool8 MarineCold(u16 id)
{
    return id==SPECIES_SPHEAL || id==SPECIES_SEALEO || id==SPECIES_WALREIN
        || id==SPECIES_SEEL || id==SPECIES_DEWGONG || id==SPECIES_SHELLDER
        || id==SPECIES_CLOYSTER;
}
static bool8 Deep(u16 id)
{
    return id==SPECIES_CHINCHOU || id==SPECIES_FRILLISH || id==SPECIES_CLAMPERL
        || id==SPECIES_LUMINEON || id==SPECIES_LANTURN || id==SPECIES_HUNTAIL
        || id==SPECIES_RELICANTH || id==SPECIES_JELLICENT;
}
static bool8 Sand(u16 id)
{
    return id==SPECIES_WIGLETT || id==SPECIES_SANDYGAST || id==SPECIES_PALOSSAND;
}
static bool8 Penguin(u16 id)
{
    return id==SPECIES_PIPLUP || id==SPECIES_PRINPLUP || id==SPECIES_EMPOLEON;
}

struct Case
{
    u8 biome,temperature,moisture,waterform,landform,elevation,basin,valley;
};
#define VDRY(b,t,m,f,e,v) {ATLAS_##b,t,m,ATLAS_DRY,ATLAS_##f,e,ATLAS_PLAN_SEA,v}
#define DRY(b,t,m,f,e) VDRY(b,t,m,f,e,255)
#define WET(w,t,h) {ATLAS_OCEAN,t,220,ATLAS_##w,ATLAS_PLAIN,ATLAS_PLAN_SEA,h,255}
static const struct Case sCases[]={
    DRY(GRASSLAND,140,120,PLAIN,130),DRY(JUNGLE,200,190,PLAIN,140),
    DRY(FOREST,160,190,PLAIN,140),DRY(SAVANNA,180,110,PLAIN,140),
    DRY(DESERT,200,28,DUNE,130),DRY(TAIGA,65,110,PLAIN,140),
    DRY(TUNDRA,40,130,PLAIN,130),DRY(WETLAND,170,210,BACKSWAMP,129),
    DRY(GRASSLAND,160,90,COAST,125),DRY(GRASSLAND,160,90,ROCK_COAST,125),
    DRY(TUNDRA,40,110,MOUNTAIN,210),DRY(GRASSLAND,100,110,MOUNTAIN,210),
    DRY(TUNDRA,40,170,ROCK_COAST,125),DRY(TUNDRA,40,170,COAST,125),
    DRY(WETLAND,160,210,COAST,125),DRY(TAIGA,65,100,MOUNTAIN,210),
    DRY(FOREST,65,180,PLAIN,140),
    DRY(TAIGA,65,110,COAST,125),DRY(TAIGA,65,110,ROCK_COAST,125),
    DRY(FOREST,65,180,COAST,125),
    DRY(FOREST,100,175,PLAIN,145),DRY(TAIGA,65,190,PLAIN,130),
    DRY(FOREST,110,190,BACKSWAMP,129),DRY(TAIGA,65,200,BACKSWAMP,129),
    DRY(SAVANNA,180,185,LEVEE,130),DRY(GRASSLAND,110,170,CANYON,188),
    VDRY(WETLAND,150,161,PLAIN,130,0),VDRY(WETLAND,150,160,PLAIN,130,0),
    DRY(WETLAND,150,161,PLAIN,130),DRY(WETLAND,150,150,LEVEE,130),
    VDRY(WETLAND,150,200,COAST,125,0),
    WET(SEA,134,112),WET(SEA,135,112),WET(SEA,134,111),WET(SEA,135,111),
    WET(SEA,134,89),WET(SEA,135,89),WET(SEA,150,40),
    WET(RIVER,100,ATLAS_PLAN_SEA),WET(RIVER,150,ATLAS_PLAN_SEA),
    WET(LAKE,100,ATLAS_PLAN_SEA),WET(LAKE,150,ATLAS_PLAN_SEA)
};
#undef DRY
#undef VDRY
#undef WET

static void CheckSelection(void)
{
    static bool8 seen[NUM_SPECIES];
    unsigned totalSelected=0,totalCandidates=0,waterSelected=0,surfaceUnderwaterDifferent=0;
    unsigned uniformParity=0,mixedDraws=0,removedDraws=0,extraDraws=0,extraSelected=0;
    unsigned secondaryPenguins=0,primaryPenguins=0,secondaryMarill=0,primaryMarill=0,secondaryMarillLayers=0;
    unsigned perSector[ATLAS_RANGE_SECTORS]={0};
    unsigned waterTierHits[7][4]={{0}};
    unsigned newMarineSecondary[3]={0};
    unsigned bankSpecies[2]={0};
    unsigned forestSectorSpecies[ATLAS_RANGE_SECTORS]={0};
    static bool8 forestSeen[ATLAS_RANGE_SECTORS][NUM_SPECIES];
    for (unsigned s=0;s<COUNT(sSeeds);s++)
    for (unsigned h=0;h<COUNT(sCases);h++)
    {
        const struct Case *c=&sCases[h];
        struct AtlasCell cell={.biome=c->waterform==ATLAS_RIVER||c->waterform==ATLAS_LAKE?ATLAS_WETLAND:c->biome,
            .temperature=c->temperature,.moisture=c->moisture,.waterform=c->waterform,
            .landform=c->landform,.elevation=c->elevation,.valley=c->valley};
        unsigned accepted=0,candidates=0;
        unsigned layers=cell.waterform==ATLAS_DRY?1:2;
        for (unsigned sector=0;sector<ATLAS_RANGE_SECTORS;sector++)
        for (unsigned layer=0;layer<layers;layer++)
        {
            struct AtlasRangeContext range;
            s32 base=SectorX(sector);
            /* Use a long local strip in each actual geographic band. 60,000
             * positions leave the whole strip within its ~3.34M tile band. */
            for (s32 i=0;i<60000;i++)
            {
                s32 x=base+i, y=(s32)((u32)i*29u%50001)-25000;
                bool8 candidate=AtlasPokemon_IsCandidateLayer(x,y,sSeeds[s],layer);
                if (layers==2 && layer==ATLAS_LAYER_SURFACE)
                    surfaceUnderwaterDifferent+=candidate!=AtlasPokemon_IsCandidateLayer(x,y,sSeeds[s],ATLAS_LAYER_UNDERWATER);
                if (!candidate)
                {
                    // Check sparse noncandidate points through the entry
                    // point, not solely the separately exposed prefilter.
                    if (!(i&1023))
                    {
                        struct AtlasPokemonSpawn skipped;
                        assert(!AtlasPokemon_SelectBasinLayer(x,y,sSeeds[s],&cell,c->basin,layer,&skipped));
                        assert(!skipped.species && !skipped.graphicsId);
                    }
                    continue;
                }
                u32 hash=BirthHash(x,y,sSeeds[s],layer);
                assert(Mix(hash^0xA341316Cu)%1000<10);
                candidates++;
                assert(AtlasRange_Init(&range,x,y,sSeeds[s]) && range.sector==sector);
                struct AtlasPokemonSpawn a,b;
                bool8 selected=AtlasPokemon_SelectBasinLayer(x,y,sSeeds[s],&cell,c->basin,layer,&a);
                bool8 wrap=AtlasPokemon_SelectBasinLayer(x-ATLAS_WORLD_WIDTH,y,sSeeds[s],&cell,c->basin,layer,&b);
                assert(selected==wrap && a.species==b.species && a.graphicsId==b.graphicsId && a.rarity==b.rarity);
                if(cell.waterform==ATLAS_DRY)
                {
                    bool8 parity,mixed,removed,extra;
                    u16 expected=ExpectedLandSpecies(&range,&cell,x,y,sSeeds[s],hash,ExpectedRarity(hash),
                        &parity,&mixed,&removed,&extra);
                    assert(selected==!!expected && a.species==expected);
                    uniformParity+=parity;mixedDraws+=mixed;removedDraws+=removed;extraDraws+=extra;
                }
                else
                {
                    u16 expected=ExpectedWaterSpecies(&range,&cell,c->basin,hash,ExpectedRarity(hash),layer);
                    assert(selected==!!expected && a.species==expected);
                }
                if (!selected)
                {
                    assert(!a.species && !a.graphicsId);
                    continue;
                }
                u16 id=a.species;
                assert(id>SPECIES_NONE && id<NUM_SPECIES && Registered(id));
                assert(a.graphicsId==(OBJ_EVENT_MON|id) && a.rarity==ExpectedRarity(hash));
                assert(AtlasRange_Allows(&range,id));
                assert(AtlasRange_Mask(id,sSeeds[s])&(1u<<sector));
                if (cell.waterform==ATLAS_DRY)
                {
                    assert(layer==ATLAS_LAYER_SURFACE && !AtlasAquatic_Species(id));
                    assert(AtlasLandSuitability_Allows(id,&cell));
                    enum LandPool pool=ExpectedLandPool(&cell,hash);
                    assert(ExpectedWeight(pool,id)>0);
                    for(unsigned i=sLandCalibrationExtraStarts[pool][a.rarity];i<sLandCalibrationExtraStarts[pool][a.rarity+1];i++)
                        extraSelected+=sLandCalibrationExtra[i]==id;
                    if(id==SPECIES_PACHIRISU)assert(cell.biome==ATLAS_FOREST || cell.biome==ATLAS_TAIGA);
                    if(id==SPECIES_BIBAREL || id==SPECIES_LOMBRE)
                    {
                        assert(cell.landform!=ATLAS_COAST && cell.landform!=ATLAS_ROCK_COAST);
                        bool8 floodplain=cell.landform==ATLAS_BACKSWAMP || cell.landform==ATLAS_LEVEE;
                        assert(floodplain || (cell.valley!=255 && cell.moisture>160));
                        bankSpecies[id==SPECIES_LOMBRE]|=floodplain?1:2;
                    }
                    if(id==SPECIES_URSALUNA)assert(cell.landform==ATLAS_BACKSWAMP || (cell.moisture>160 && (cell.biome==ATLAS_WETLAND || (cell.biome==ATLAS_TAIGA && cell.elevation<132))));
                    if (Penguin(id))
                    {
                        unsigned bit=id==SPECIES_PIPLUP?1:id==SPECIES_PRINPLUP?2:4;
                        if(pool==POOL_COAST)secondaryPenguins|=bit;
                        if(pool==POOL_TUNDRA)primaryPenguins|=bit;
                    }
                    // Independent explicit exclusion cases, not just a second
                    // invocation of the implementation's suitability predicate.
                    if (Sand(id)) assert(cell.landform==ATLAS_COAST && cell.biome!=ATLAS_WETLAND && cell.biome!=ATLAS_TUNDRA);
                    if(id==SPECIES_PACHIRISU)assert(cell.biome==ATLAS_FOREST || cell.biome==ATLAS_TAIGA);
                    if(id==SPECIES_BIBAREL || id==SPECIES_LOMBRE)
                    {
                        assert(cell.landform!=ATLAS_COAST && cell.landform!=ATLAS_ROCK_COAST);
                        bool8 floodplain=cell.landform==ATLAS_BACKSWAMP || cell.landform==ATLAS_LEVEE;
                        assert(floodplain || (cell.valley!=255 && cell.moisture>160));
                        bankSpecies[id==SPECIES_LOMBRE]|=floodplain?1:2;
                    }
                    if(id==SPECIES_URSALUNA)assert(cell.landform==ATLAS_BACKSWAMP || (cell.moisture>160 && (cell.biome==ATLAS_WETLAND || (cell.biome==ATLAS_TAIGA && cell.elevation<132))));
                    if (Penguin(id)) assert(cell.temperature<85 && (cell.landform==ATLAS_COAST || cell.landform==ATLAS_ROCK_COAST));
                    if (id==SPECIES_KLAWF) assert(cell.landform==ATLAS_ROCK_COAST || cell.landform==ATLAS_MESA
                            || cell.landform==ATLAS_CANYON || (cell.landform==ATLAS_MOUNTAIN && cell.elevation>185));
                    if (!s && h==2 && !forestSeen[sector][id])
                    {forestSeen[sector][id]=TRUE;forestSectorSpecies[sector]++;}
                }
                else
                {
                    unsigned pool=ExpectedWaterPool(&cell,c->basin,layer);
                    assert(pool==AtlasWaterSuitability_Pool(&cell,c->basin,layer));
                    if(pool==ATLAS_DEEP_SEA)assert(layer==ATLAS_LAYER_UNDERWATER);
                    if(pool==ATLAS_COLD_SEA)assert(cell.waterform==ATLAS_SEA && cell.temperature<135);
                    assert(AtlasAquatic_Species(id) && WaterMember(id,pool,a.rarity));
                    if (MarineCold(id)) assert(cell.waterform==ATLAS_SEA && cell.temperature<135);
                    if (Deep(id)) assert(cell.waterform==ATLAS_SEA && layer==ATLAS_LAYER_UNDERWATER && c->basin<=ATLAS_PLAN_SEA-32);
                    if (id==SPECIES_FLOATZEL) assert(cell.waterform==ATLAS_RIVER);
                    if (id==SPECIES_TENTACOOL && pool==ATLAS_COLD_SEA) newMarineSecondary[0]++;
                    if (id==SPECIES_TENTACRUEL && pool==ATLAS_SEA) newMarineSecondary[1]++;
                    if (id==SPECIES_STARYU && pool==ATLAS_SEA) newMarineSecondary[2]++;
                    if (id==SPECIES_MARILL)
                    {
                        assert((cell.waterform==ATLAS_RIVER || cell.waterform==ATLAS_LAKE)
                            && a.rarity==ATLAS_POKEMON_UNCOMMON);
                        if(pool==ATLAS_RIVER)
                        {
                            secondaryMarill++;
                            secondaryMarillLayers|=1u<<layer;
                        }
                        else if(pool==ATLAS_LAKE)primaryMarill++;
                    }
                    waterSelected++;waterTierHits[pool][a.rarity]++;
                }
                if (!s) perSector[sector]++;
                seen[id]=TRUE;accepted++;
            }
        }
        printf("Synthetic seed %u case %u: %u/%u accepted (%u%%)\n",sSeeds[s],h,accepted,candidates,candidates?accepted*100/candidates:0);
        assert(candidates>0);
        // Ordinary habitat coverage must not globally disappear. A strict
        // edge case may reject a larger share; report per-case density.
        assert(accepted>0);
        totalSelected+=accepted;totalCandidates+=candidates;
    }
    assert(totalSelected*2>totalCandidates && waterSelected>0 && surfaceUnderwaterDifferent>0);
    assert(uniformParity>0 && mixedDraws>0 && removedDraws>0 && extraDraws>0 && extraSelected>0);
    printf("Weighted oracle: %u old-uniform coordinate parity, %u mixed, %u removal-eligible, %u supplemental-eligible draws, %u supplemental births\n",uniformParity,mixedDraws,removedDraws,extraDraws,extraSelected);
    assert(secondaryPenguins==7 && primaryPenguins==7 && secondaryMarill>0
        && primaryMarill>0 && secondaryMarillLayers==3);
    assert(bankSpecies[0]==3 && bankSpecies[1]==3);
    assert(newMarineSecondary[0]>0 && newMarineSecondary[1]>0 && newMarineSecondary[2]>0);
    printf("PASS approved marine secondary births: %u cold Tentacool, %u shallow Tentacruel, %u shallow Staryu\n",
        newMarineSecondary[0],newMarineSecondary[1],newMarineSecondary[2]);
    puts("PASS Bibarel/Lombre freshwater-margin approximation across floodplain and humid-valley branches");
    printf("PASS supplementary memberships: all 3 penguins selected in cool coastal pools; %u river Marill across both layers\n",secondaryMarill);
    for (unsigned h=1;h<7;h++)
        for (unsigned t=0;t<4;t++) assert(waterTierHits[h][t]>0);
    // In one identical synthetic forest, geographically distant bands must
    // not expose the exact same locally selectable species community.
    for (unsigned sector=0;sector<ATLAS_RANGE_SECTORS/2;sector++)
    {
        unsigned overlap=0,other=forestSectorSpecies[sector+ATLAS_RANGE_SECTORS/2];
        for (unsigned id=1;id<NUM_SPECIES;id++)
            overlap+=forestSeen[sector][id] && forestSeen[sector+ATLAS_RANGE_SECTORS/2][id];
        assert(forestSectorSpecies[sector]>0 && other>0);
        assert(overlap<forestSectorSpecies[sector] || overlap<other);
    }
    for (unsigned sector=0;sector<ATLAS_RANGE_SECTORS;sector++) assert(perSector[sector]>0);
    unsigned missing=0;
    for (unsigned i=0;i<COUNT(sLandPools)+COUNT(sWaterPools);i++)
    {
        u16 id=i<COUNT(sLandPools)?sLandPools[i]:sWaterPools[i-COUNT(sLandPools)];
        if (!seen[id]) {fprintf(stderr,"Missing synthetic selection for species %u\n",id);missing++;}
    }
    assert(missing==0);
    printf("PASS complete synthetic roster 500/500; %u/%u candidate selections, %u aquatic\n",totalSelected,totalCandidates,waterSelected);
}

static void CheckRejected(void)
{
    struct AtlasCell dry={.biome=ATLAS_FOREST,.temperature=120,.moisture=150,
        .waterform=ATLAS_DRY,.landform=ATLAS_PLAIN,.elevation=140};
    struct AtlasPokemonSpawn a,b;
    static const s32 xs[]={INT_MIN,-ATLAS_WORLD_WIDTH,-1,0,1,ATLAS_WORLD_WIDTH-1,ATLAS_WORLD_WIDTH,INT_MAX};
    static const s32 ys[]={INT_MIN,-ATLAS_WORLD_HALF_HEIGHT-1,-ATLAS_WORLD_HALF_HEIGHT,0,
        ATLAS_WORLD_HALF_HEIGHT-1,ATLAS_WORLD_HALF_HEIGHT,INT_MAX};
    for (unsigned i=0;i<COUNT(xs);i++)
    for (unsigned j=0;j<COUNT(ys);j++)
    for (unsigned k=0;k<COUNT(sSeeds);k++)
    {
        s32 x=xs[i]%ATLAS_WORLD_WIDTH;
        if(x<0)x+=ATLAS_WORLD_WIDTH;
        bool8 ok=AtlasPokemon_Select(xs[i],ys[j],sSeeds[k],&dry,&a);
        bool8 wrap=AtlasPokemon_Select(x,ys[j],sSeeds[k],&dry,&b);
        assert(ok==wrap && a.species==b.species && a.graphicsId==b.graphicsId && a.rarity==b.rarity);
        if (ys[j]<-ATLAS_WORLD_HALF_HEIGHT || ys[j]>=ATLAS_WORLD_HALF_HEIGHT)
            assert(!ok && !a.species && !a.graphicsId);
        assert(!AtlasPokemon_SelectBasinLayer(xs[i],ys[j],sSeeds[k],&dry,ATLAS_PLAN_SEA,ATLAS_LAYER_UNDERWATER,&a));
        assert(!a.species && !a.graphicsId);
    }
    assert(!AtlasPokemon_SelectBasinLayer(0,0,123,&dry,ATLAS_PLAN_SEA,2,&a));
    assert(!a.species && !a.graphicsId);
    assert(!AtlasPokemon_Select(0,0,123,NULL,&a));
    assert(!a.species && !a.graphicsId);
    assert(!AtlasPokemon_Select(0,0,123,&dry,NULL));
    // This is the same real native substrate check used by fresh and surveyed
    // wildlife admission. A coarse shoreline alone cannot authorize Wiglett.
    assert(AtlasPokemon_BirthTileAllowed(SPECIES_WIGLETT,ATLAS_NATURE_SAND_FIRST));
    assert(!AtlasPokemon_BirthTileAllowed(SPECIES_WIGLETT,ATLAS_NATURE_GRASS_FIRST));
    assert(!AtlasPokemon_BirthTileAllowed(SPECIES_WIGLETT,ATLAS_ROCK_FLOOR_FIRST));
    assert(!AtlasPokemon_BirthTileAllowed(SPECIES_WIGLETT,ATLAS_NATURE_WATER_FIRST));
    assert(AtlasPokemon_BirthTileAllowed(SPECIES_PIKACHU,ATLAS_NATURE_GRASS_FIRST));
}
static void CheckGorgeShoulders(void)
{
    unsigned found=0;
    for(unsigned biome=ATLAS_FOREST;biome<=ATLAS_WETLAND;biome++)
    for(int x=0;x<4096;x++)
    {
        struct AtlasCell c={.elevation=170,.temperature=100,.moisture=180,.valley=255,.biome=biome,.waterform=ATLAS_DRY};
        struct AtlasPokemonSpawn a,b;
        c.landform=ATLAS_HYDRAULIC_SHOULDER;
        bool8 allowed=AtlasPokemon_Select(x,123,42,&c,&a);
        found+=allowed;
        c.landform=ATLAS_GORGE_BENCH;
        assert(AtlasPokemon_Select(x,123,42,&c,&b)==allowed);
        assert(a.species==b.species&&a.graphicsId==b.graphicsId&&a.rarity==b.rarity);
        c.landform=ATLAS_GORGE_RAMP;
        assert(AtlasPokemon_Select(x,123,42,&c,&b)==allowed);
        assert(a.species==b.species&&a.graphicsId==b.graphicsId&&a.rarity==b.rarity);
        c.landform=ATLAS_GORGE_WALL;
        assert(!AtlasPokemon_Select(x,123,42,&c,&b)&&b.species==SPECIES_NONE);
        c.landform=ATLAS_GORGE_FLANK;
        assert(!AtlasPokemon_Select(x,123,42,&c,&b)&&b.species==SPECIES_NONE);
    }
    assert(found); // Exercise actual positive ecological choices as well as rejection.
}

int main(void)
{
    CheckRoster();
    CheckRejected();
    CheckSelection();
    CheckGorgeShoulders();
    puts("PASS active ecology: regional ranges, synthetic habitat restrictions, layer isolation, deterministic seam and complete roster");
    return 0;
}
