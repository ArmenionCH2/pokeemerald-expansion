#include "global.h"
#include "atlas_field_notes.h"
#include "atlas_sightings.h"
#include "atlas_pokemon.h"
#include "atlas_water_suitability.h"
#include "atlas_land_suitability.h"
#include "atlas_diet.h"
#include "atlas_group.h"
#include "constants/species.h"
#include "../../src/data/atlas_habitats.h"
#include "../../src/data/atlas_water_habitats.h"
#ifndef ATLAS_HABITAT_LEGACY
#include "../../src/data/atlas_habitat_supplements.h"
#include "../../src/data/atlas_land_calibration.h"
#endif
#include <assert.h>
#include <stdio.h>
#define COUNT(a) (sizeof(a)/sizeof((a)[0]))
static u32 expected[NUM_SPECIES];
static void AddSpan(unsigned bit,const u16 *p,unsigned n)
{
    for (unsigned i=0;i<n;i++)
    {
        assert(p[i]>SPECIES_NONE&&p[i]<NUM_SPECIES);
        expected[p[i]]|=1u<<bit;
    }
}
static void BuildOracle(void)
{
    for (unsigned h=0;h<COUNT(sLandPoolStarts);h++)
    {
        unsigned b=sLandPoolStarts[h][0],e=sLandPoolStarts[h][4];
        AddSpan(h,sLandPools+b,e-b);
#ifndef ATLAS_HABITAT_LEGACY
        for (unsigned r=0;r<4;r++)
        {
            unsigned n;const u16 *p=AtlasHabitatSupplement_LandSpan(h,r,&n);
            AddSpan(h,p,n);
            p=AtlasHabitatCalibration_LandSpan(h,r,&n);
            AddSpan(h,p,n);
        }
        for (unsigned i=0;i<NUM_SPECIES;i++)
            if (!AtlasHabitatCalibration_LandWeight(h,i))expected[i]&=~(1u<<h);
#endif
    }
    for (unsigned h=ATLAS_SEA;h<COUNT(sWaterPoolStarts);h++)
    {
        unsigned bit=ATLAS_NOTE_SHORE_WATER+h-ATLAS_SEA;
        unsigned b=sWaterPoolStarts[h][0],e=sWaterPoolStarts[h][4];
        AddSpan(bit,sWaterPools+b,e-b);
#ifndef ATLAS_HABITAT_LEGACY
        for (unsigned r=0;r<4;r++)
        {
            unsigned n;const u16 *p=AtlasHabitatSupplement_WaterSpan(h,r,&n);
            AddSpan(bit,p,n);
        }
#endif
    }
}
static unsigned MoveOracle(unsigned n,unsigned cur,int dx,int dy)
{
    if (!n||n>10)return 0;
    if(cur>=n)cur=n-1;
    if (dx<-1||dx>1||dy<-1||dy>1||(dx&&dy)) return cur;
    int col=(cur%2)+dx,row=(cur/2)+dy;
    if(col<0||col>1||row<0||row>4) return cur;
    unsigned target=row*2+col;
    return target<n?target:cur;
}
static unsigned Bits(u32 b)
{
    unsigned n=0;for(;b;b>>=1)n+=b&1;return n;
}
int main(void)
{
    BuildOracle();
    unsigned known=0,unknown=0,max=0,grid=0;
    assert(!AtlasFieldNotes_Get(SPECIES_NONE,54).habitat.habitats);
    assert(!AtlasFieldNotes_Get(NUM_SPECIES,54).habitat.habitats);
    assert(!AtlasFieldNotes_Get(SPECIES_GOLDEEN,2).habitat.habitats);
    assert(!AtlasFieldNotes_Get(SPECIES_GOLDEEN,ATLAS_GENERATION_VERSION+1).habitat.habitats);
    for(unsigned n=0;n<=11;n++)for(unsigned i=0;i<=12;i++)
    for(int dx=-2;dx<=2;dx++)for(int dy=-2;dy<=2;dy++)
    {
        assert(AtlasSightings_MoveCell(n,i,dx,dy)==MoveOracle(n,i,dx,dy));
        grid++;
    }
    for(unsigned s=1;s<NUM_SPECIES;s++)
    {
        AtlasFieldNotes n=AtlasFieldNotes_Get(s,3);
        assert(n.habitat.habitats==expected[s]);
        unsigned b=Bits(expected[s]);if(b>max)max=b;
        if(!expected[s])
        {
            assert(!n.food&&!n.group&&!n.habitat.terrainRule);
            assert(!AtlasFieldNotes_Get(s,54).habitat.habitats);
            unknown++;
            continue;
        }
        known++;
#ifdef ATLAS_HABITAT_LEGACY
        assert(n.habitat.historical&&!n.food&&!n.group&&!n.habitat.terrainRule);
        assert(!AtlasFieldNotes_Get(s,54).habitat.terrainRule);
        assert(AtlasFieldNotes_Get(s,54).habitat.habitats==expected[s]);
#else
        assert(!n.habitat.historical);
        if(expected[s]&ATLAS_NOTE_LAND_MASK)
        {
            assert(!(expected[s]&ATLAS_NOTE_WATER_MASK));
            assert(n.habitat.terrainRule==AtlasLandSuitability_Rule(s));
            u8 fav=AtlasDiet_LandFavorites(s);
            assert(fav==1||fav==2||fav==4);
            assert(n.food==(fav==1?ATLAS_NOTE_BERRIES:fav==2?ATLAS_NOTE_LEAVES:ATLAS_NOTE_LAND_INVERTEBRATES));
        }
        else
        {
            assert(expected[s]&ATLAS_NOTE_WATER_MASK);
            assert(!n.habitat.terrainRule);
            struct AtlasDietProfile p=AtlasDiet_Profile(s);
            unsigned fav=(p.favorites>>ATLAS_FOOD_ALGAE)&7;
            assert(p.kind!=ATLAS_DIET_UNREVIEWED&&((fav==1)||(fav==2)||(fav==4)));
            assert(n.food==(fav==1?ATLAS_NOTE_ALGAE:fav==2?ATLAS_NOTE_PLANKTON:ATLAS_NOTE_BENTHIC));
        }
        unsigned group=ATLAS_GROUP_SOLITARY;
        switch(s) {
#define ATLAS_GROUP(name,style) case SPECIES_##name:group=ATLAS_GROUP_##style;break;
#include "atlas_group_species.def"
#undef ATLAS_GROUP
        }
        assert(n.group==group);
        u32 modern=expected[s];
        if(s==SPECIES_SLOWPOKE) modern|=ATLAS_NOTE_BIT(ATLAS_NOTE_BANK);
        if(s==SPECIES_NUMEL||s==SPECIES_TORKOAL||s==SPECIES_CAMERUPT||s==SPECIES_GOLEM||s==SPECIES_TURTONATOR)
        {
            assert(AtlasFieldNotes_Get(s,12).habitat.habitats==expected[s]);
            assert(AtlasFieldNotes_Get(s,13).habitat.habitats==(expected[s]|ATLAS_NOTE_BIT(ATLAS_NOTE_VOLCANIC)));
            modern|=ATLAS_NOTE_BIT(ATLAS_NOTE_VOLCANIC);
        }
        assert(AtlasFieldNotes_Get(s,54).habitat.habitats==modern);
#endif
    }
    AtlasFieldNotes goldeen=AtlasFieldNotes_Get(SPECIES_GOLDEEN,54);
    assert(goldeen.habitat.habitats==ATLAS_NOTE_BIT(ATLAS_NOTE_RIVER));
    AtlasFieldNotes passimian=AtlasFieldNotes_Get(SPECIES_PASSIMIAN,54);
    assert(passimian.habitat.habitats==ATLAS_NOTE_BIT(ATLAS_NOTE_JUNGLE));
#ifdef ATLAS_HABITAT_LEGACY
    assert(AtlasFieldNotes_Get(SPECIES_PACHIRISU,54).habitat.habitats&ATLAS_NOTE_BIT(ATLAS_NOTE_TUNDRA));
#else
    assert(goldeen.food==ATLAS_NOTE_BENTHIC&&goldeen.group==ATLAS_GROUP_SCHOOL);
    assert(passimian.food==ATLAS_NOTE_BERRIES&&!passimian.group);
    assert(AtlasFieldNotes_Get(SPECIES_PACHIRISU,54).habitat.habitats==
            (ATLAS_NOTE_BIT(ATLAS_NOTE_FOREST)|ATLAS_NOTE_BIT(ATLAS_NOTE_TAIGA)));
    assert(AtlasFieldNotes_Get(SPECIES_PACHIRISU,54).habitat.terrainRule==ATLAS_LAND_RULE_WOODLAND);
    assert(AtlasFieldNotes_Get(SPECIES_SLOWPOKE,53).habitat.habitats==ATLAS_NOTE_BIT(ATLAS_NOTE_COAST));
    assert(AtlasFieldNotes_Get(SPECIES_SLOWPOKE,54).habitat.habitats==
            (ATLAS_NOTE_BIT(ATLAS_NOTE_COAST)|ATLAS_NOTE_BIT(ATLAS_NOTE_BANK)));
    assert(AtlasFieldNotes_Get(SPECIES_CHINCHOU,54).habitat.habitats==ATLAS_NOTE_BIT(ATLAS_NOTE_DEEP));
    assert(AtlasFieldNotes_Get(SPECIES_SPHEAL,54).habitat.habitats==ATLAS_NOTE_BIT(ATLAS_NOTE_COLD_WATER));
#endif
    assert(!AtlasFieldNotes_Get(SPECIES_PECHARUNT,54).habitat.habitats);
    printf("PASS %u reviewed and %u unreviewed species, max %u positive broad pools; %u exact bounded grid cursor cases (%s policy)\n",
        known,unknown,max,grid,
#ifdef ATLAS_HABITAT_LEGACY
        "legacy"
#else
        "active"
#endif
    );
}
