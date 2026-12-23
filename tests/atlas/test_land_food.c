#include <assert.h>
#include <stdio.h>
#include "global.h"
#include "atlas_land_food.h"
#include "atlas_orchard.h"
#include "constants/species.h"

int main(void)
{
    const struct {u16 species;u8 mask,fav;} profiles[]={
#define ATLAS_LAND_DIET(name,mask,fav) {SPECIES_##name,mask,fav},
#include "atlas_land_diet.def"
#undef ATLAS_LAND_DIET
    };
    const unsigned profileCount=sizeof profiles/sizeof profiles[0];
    assert(profileCount>=126);
    unsigned counts[8]={0};
    for(unsigned i=0;i<profileCount;i++)
    {
        assert(profiles[i].mask&1);
        assert(profiles[i].fav && !(profiles[i].fav&(profiles[i].fav-1)));
        assert(profiles[i].mask&profiles[i].fav);
        assert(AtlasDiet_LandResourceMask(profiles[i].species)==profiles[i].mask);
        assert(AtlasDiet_LandFavorites(profiles[i].species)==profiles[i].fav);
        if(i<126)counts[profiles[i].mask]++; // original 150 roster distribution stays intact
        for(unsigned j=0;j<i;j++)assert(profiles[j].species!=profiles[i].species);
    }
    assert(counts[1]==27 && counts[3]==39 && counts[5]==42 && counts[7]==18);
    assert(AtlasDiet_LandResourceMask(SPECIES_MAGIKARP)==0 && !AtlasDiet_LandResourceMask(SPECIES_NONE));
    assert(AtlasDiet_LandResourceMask(SPECIES_ARCEUS)==1);
    struct AtlasLandFood p={0},other={0};
    AtlasLandFood_SetWorld(&p,0x12345678,34);AtlasLandFood_SetWorld(&other,p.seed,33);
    s32 sites[7];unsigned found=0,kinds=0,diff=0;
    for(s32 x=0;x<4096;x++)
    {
        bool8 c=AtlasLandFood_Candidate(&p,x,0,0);
        assert(c==AtlasLandFood_Candidate(&p,x+ATLAS_WORLD_WIDTH,0,0));
        assert(c==AtlasLandFood_Candidate(&p,x-ATLAS_WORLD_WIDTH,0,0));
        assert(!AtlasLandFood_Candidate(&p,x,0,1) && !AtlasLandFood_Candidate(&p,x,0,2));
        diff+=c!=AtlasLandFood_Candidate(&other,x,0,0);
        unsigned kind=AtlasLandFood_Kind(&p,x,0,0,6);
        assert(!AtlasLandFood_Kind(&p,x,0,0,0) && !AtlasLandFood_Kind(&p,x,0,0,255));
        if(!c){assert(!kind);continue;}
        assert(kind==2 || kind==4);kinds|=kind;
        if(found<7)sites[found++]=x;
    }
    assert(found==7 && kinds==6 && diff);
    assert(!AtlasLandFood_Candidate(&p,0,ATLAS_WORLD_HALF_HEIGHT,0));
    s32 x=sites[0];
    assert(AtlasLandFood_Offer(&p,x,0,0,2,SPECIES_CATERPIE,600,FALSE)==ATLAS_FOOD_PREFER);
    assert(AtlasLandFood_Offer(&p,x,0,0,4,SPECIES_ZIGZAGOON,600,FALSE)==ATLAS_FOOD_ACCEPT);
    assert(!AtlasLandFood_Offer(&p,x,0,0,2,SPECIES_CATERPIE,599,FALSE));
    assert(!AtlasLandFood_Pick(&p,x,0,0,4,SPECIES_CATERPIE,1200,FALSE));
    assert(!AtlasLandFood_Pick(&p,x,0,0,2,SPECIES_LITLEO,1200,FALSE));
    assert(!AtlasLandFood_Pick(&p,x,0,1,4,SPECIES_LITLEO,1200,FALSE));
    assert(!AtlasLandFood_Pick(&p,x,0,0,4,SPECIES_MAGIKARP,1200,FALSE));
    for(unsigned kind=2;kind<=4;kind*=2)
    {
        u16 species=kind==2?SPECIES_CATERPIE:SPECIES_LITLEO;
        unsigned ticks=kind==2?600:900;
        assert(AtlasLandFood_Pick(&p,x,0,0,kind,species,600,FALSE));
        assert(!AtlasLandFood_Pick(&p,x+ATLAS_WORLD_WIDTH,0,0,kind,species,1200,TRUE));
        AtlasLandFood_Tick(&p,ticks-1);
        assert(!AtlasLandFood_Pick(&p,x,0,0,kind,species,600,FALSE));
        AtlasLandFood_Tick(&p,1);
        assert(AtlasLandFood_Offer(&p,x,0,0,kind,species,600,FALSE));
    }
    for(unsigned i=0;i<4;i++)assert(AtlasLandFood_Pick(&p,sites[i],0,0,2,SPECIES_CATERPIE,600,TRUE));
    assert(!AtlasLandFood_Pick(&p,sites[4],0,0,2,SPECIES_CATERPIE,600,TRUE));
    for(unsigned i=4;i<6;i++)assert(AtlasLandFood_Pick(&p,sites[i],0,0,4,SPECIES_LITLEO,600,FALSE));
    assert(!AtlasLandFood_Pick(&p,sites[6],0,0,2,SPECIES_CATERPIE,600,FALSE));
    AtlasLandFood_SetWorld(&p,p.seed,p.version);
    assert(!AtlasLandFood_Pick(&p,x,0,0,4,SPECIES_LITLEO,600,FALSE));
    AtlasLandFood_Tick(&p,0xffffffffu);
    assert(AtlasLandFood_Pick(&p,sites[6],0,0,2,SPECIES_CATERPIE,600,TRUE));
    AtlasLandFood_SetWorld(&p,p.seed+1,34);
    for(unsigned i=0;i<6;i++)assert(!p.sites[i].remaining);
    printf("PASS %u land profiles, deterministic food, diet refusal, shared depletion, 4+2 reserves and exact renewal\n",profileCount);
}
