#include <assert.h>
#include <stdio.h>
#include "global.h"
#include "atlas_diet.h"
#include "atlas_aquatic.h"
#include "atlas_actor_admission.h"
#include "atlas_orchard.h"
#include "atlas_vitals.h"

static void Profiles(void)
{
    const u16 reviewed[]={
#define ATLAS_DIET(species, group) SPECIES_##species,
#include "atlas_diet_species.def"
#undef ATLAS_DIET
    };
    assert(sizeof reviewed/sizeof reviewed[0]==45);
    for (unsigned i=0;i<sizeof reviewed/sizeof reviewed[0];i++)
    {
        struct AtlasDietProfile p=AtlasDiet_Profile(reviewed[i]);
        assert(p.kind!=ATLAS_DIET_UNREVIEWED && p.edible && p.favorites);
        assert(!(p.favorites&~p.edible) && !(p.hunt&~p.edible));
        assert(p.hunt ? p.huntAt>=BERRY_HUNGRY && p.huntAt<=BERRY_FULL_HUNGER : !p.huntAt);
        for (unsigned j=i+1;j<sizeof reviewed/sizeof reviewed[0];j++) assert(reviewed[i]!=reviewed[j]);
        for (unsigned food=0;food<ATLAS_FOOD_COUNT;food++)
            for (unsigned hunger=0;hunger<=BERRY_FULL_HUNGER+1;hunger++)
            {
                unsigned offer=ATLAS_FOOD_REFUSE;
                if (hunger>=BERRY_HUNGRY && hunger<=BERRY_FULL_HUNGER && (p.edible&(1u<<food)))
                    offer=p.favorites&(1u<<food) ? ATLAS_FOOD_PREFER : ATLAS_FOOD_ACCEPT;
                assert(AtlasDiet_Offer(reviewed[i],food,hunger)==offer);
            }
    }
    assert(AtlasDiet_Profile(SPECIES_PIKACHU).kind==ATLAS_DIET_UNREVIEWED);
    assert(AtlasDiet_Offer(SPECIES_PIKACHU,ATLAS_FOOD_BERRY,600)==ATLAS_FOOD_PREFER);
    assert(AtlasDiet_Offer(SPECIES_PIKACHU,ATLAS_FOOD_FISH_PREY,1200)==ATLAS_FOOD_REFUSE);
    assert(AtlasDiet_Offer(SPECIES_NONE,ATLAS_FOOD_BERRY,1200)==ATLAS_FOOD_REFUSE);
    assert(AtlasDiet_Offer(SPECIES_EGG,ATLAS_FOOD_BERRY,1200)==ATLAS_FOOD_REFUSE);
    assert(AtlasDiet_Offer(65535,ATLAS_FOOD_BERRY,1200)==ATLAS_FOOD_REFUSE);
    assert(AtlasDiet_Offer(SPECIES_PIKACHU,ATLAS_FOOD_COUNT,1200)==ATLAS_FOOD_REFUSE);
    assert(AtlasDiet_Offer(SPECIES_LITLEO,ATLAS_FOOD_BERRY,1200)==ATLAS_FOOD_REFUSE);
    assert(AtlasDiet_Offer(SPECIES_LITLEO,ATLAS_FOOD_SMALL_LAND_PREY,1200)==ATLAS_FOOD_PREFER);
    assert(AtlasDiet_AquaticResourceMask(SPECIES_CATERPIE)==0);
}

static void WaterMasks(void)
{
    const struct {u16 species;u8 mask;} expected[]={
        {SPECIES_FINNEON,3},{SPECIES_LAPRAS,3},{SPECIES_MAGIKARP,3},{SPECIES_POLIWAG,3},{SPECIES_LOTAD,3},
        {SPECIES_BARBOACH,5},{SPECIES_FEEBAS,5},{SPECIES_MARILL,5},
        {SPECIES_TENTACOOL,6},{SPECIES_HORSEA,6},{SPECIES_GOLDEEN,6},{SPECIES_DRATINI,6},{SPECIES_REMORAID,6},{SPECIES_CHINCHOU,6},
        {SPECIES_WAILMER,2},{SPECIES_MANTINE,2},{SPECIES_CLAMPERL,2},{SPECIES_CLOYSTER,2},
        {SPECIES_SHARPEDO,4},{SPECIES_LANTURN,4},{SPECIES_RELICANTH,4},{SPECIES_SPHEAL,4},{SPECIES_SEEL,4},{SPECIES_DEWGONG,4}
    };
    const u16 active[]={
#define ATLAS_FISH(form,a,b,c,d) SPECIES_##a,SPECIES_##b,SPECIES_##c,SPECIES_##d,
#include "atlas_water_species.def"
#undef ATLAS_FISH
    };
    assert(sizeof active/sizeof active[0]==sizeof expected/sizeof expected[0]);
    for (unsigned i=0;i<sizeof active/sizeof active[0];i++)
    {
        unsigned matches=0;
        for (unsigned j=0;j<sizeof expected/sizeof expected[0];j++)
            if (active[i]==expected[j].species)
            {
                matches++;
                assert(AtlasAquatic_Species(active[i]));
                assert(AtlasDiet_AquaticResourceMask(active[i])==expected[j].mask);
            }
        assert(matches==1);
    }
}
static struct AtlasPreyObservation Prey(unsigned slot,u16 species,unsigned distance)
{
    return (struct AtlasPreyObservation){.id={.slot=slot,.generation=7},.species=species,
        .distance=distance,.hp=ATLAS_FIELD_MAX_HP,.flags=ATLAS_PREY_VISIBLE|ATLAS_PREY_REACHABLE};
}
static void Choice(struct AtlasHuntView *h,struct AtlasPreyObservation *p,unsigned n,
                   enum AtlasPredationIntent intent,unsigned slot)
{
    struct AtlasPredationChoice c=AtlasPredation_Choose(h,p,n);
    assert(c.intent==intent);
    if (intent==ATLAS_PREDATION_NONE) assert(!c.target.generation);
    else assert(c.target.slot==slot && c.target.generation==7);
}
static void Decisions(void)
{
    struct AtlasHuntView h={.id={.slot=0,.generation=2},.species=SPECIES_LITLEO,.appetite=900,.hp=ATLAS_FIELD_MAX_HP};
    struct AtlasPreyObservation p[2]={Prey(1,SPECIES_CATERPIE,1),Prey(2,SPECIES_BUNEARY,3)};
    Choice(&h,p,2,ATLAS_PREDATION_STALK,2);
    h.appetite=899; Choice(&h,p,2,ATLAS_PREDATION_NONE,0); h.appetite=900;
    h.hp=ATLAS_FIELD_INJURY; Choice(&h,p,2,ATLAS_PREDATION_NONE,0); h.hp=ATLAS_FIELD_MAX_HP;
    for (unsigned flag=1;flag<=ATLAS_HUNT_HAS_FOOD;flag<<=1)
    { h.flags=flag; Choice(&h,p,2,ATLAS_PREDATION_NONE,0); }
    h.flags=0;
    p[1].flags=ATLAS_PREY_VISIBLE; Choice(&h,p,2,ATLAS_PREDATION_STALK,1);
    p[1]=Prey(2,SPECIES_BUNEARY,3); p[1].flags|=ATLAS_PREY_FAMILIAR; Choice(&h,p,2,ATLAS_PREDATION_STALK,1);
    p[1]=Prey(2,SPECIES_BUNEARY,3); p[1].flags|=ATLAS_PREY_GUARDED; Choice(&h,p,2,ATLAS_PREDATION_STALK,1);
    p[1]=Prey(2,SPECIES_BUNEARY,3); p[1].hp=ATLAS_FIELD_INJURY; Choice(&h,p,2,ATLAS_PREDATION_STALK,1);
    p[1].hp=0; Choice(&h,p,2,ATLAS_PREDATION_STALK,1);
    p[1]=Prey(2,SPECIES_BUNEARY,3); p[1].flags=ATLAS_PREY_REACHABLE; Choice(&h,p,2,ATLAS_PREDATION_STALK,1);
    p[1]=Prey(1,SPECIES_BUNEARY,3); p[1].id.generation=8; Choice(&h,p,2,ATLAS_PREDATION_NONE,0);
    p[1]=Prey(2,SPECIES_CATERPIE,1); Choice(&h,p,2,ATLAS_PREDATION_STALK,1);
    struct AtlasPreyObservation tmp=p[0];p[0]=p[1];p[1]=tmp; Choice(&h,p,2,ATLAS_PREDATION_STALK,1);
    p[0]=Prey(0,SPECIES_BUNEARY,1); p[1]=Prey(2,SPECIES_BUNEARY,1);p[1].id.generation=0;
    Choice(&h,p,2,ATLAS_PREDATION_NONE,0);
    p[0]=Prey(ATLAS_ACTOR_ROSTER_CAPACITY,SPECIES_BUNEARY,1); p[1]=Prey(1,SPECIES_BUNEARY,0);
    Choice(&h,p,2,ATLAS_PREDATION_NONE,0);
    p[0]=Prey(1,SPECIES_CATERPIE,2);p[1]=Prey(2,SPECIES_TAUROS,6);p[1].flags|=ATLAS_PREY_THREATENING;
    Choice(&h,p,2,ATLAS_PREDATION_FLEE,2);
    h.species=SPECIES_BUNEARY; h.appetite=0; h.hp=3;
    p[0]=Prey(1,SPECIES_LITLEO,3);Choice(&h,p,1,ATLAS_PREDATION_FLEE,1);
    p[0].distance=4;Choice(&h,p,1,ATLAS_PREDATION_NONE,0);
    p[0].distance=2;p[0].flags|=ATLAS_PREY_FAMILIAR;Choice(&h,p,1,ATLAS_PREDATION_NONE,0);
    p[0].flags|=ATLAS_PREY_THREATENING;Choice(&h,p,1,ATLAS_PREDATION_FLEE,1);
    p[0].flags=ATLAS_PREY_THREATENING;Choice(&h,p,1,ATLAS_PREDATION_NONE,0);
    h.species=SPECIES_SHARPEDO;h.hp=ATLAS_FIELD_MAX_HP;h.appetite=900;h.layer=ATLAS_LAYER_UNDERWATER;
    p[0]=Prey(1,SPECIES_MAGIKARP,2);p[1]=Prey(2,SPECIES_FINNEON,1);
    p[0].layer=ATLAS_LAYER_UNDERWATER;Choice(&h,p,2,ATLAS_PREDATION_STALK,1);
    p[1].layer=ATLAS_LAYER_UNDERWATER;Choice(&h,p,2,ATLAS_PREDATION_STALK,2);
    p[0]=Prey(1,SPECIES_BUNEARY,1);p[0].layer=ATLAS_LAYER_UNDERWATER;Choice(&h,p,1,ATLAS_PREDATION_NONE,0);
    h.species=SPECIES_LITLEO;Choice(&h,p,1,ATLAS_PREDATION_NONE,0);
    h.layer=ATLAS_LAYER_SURFACE;h.appetite=1201;Choice(&h,p,1,ATLAS_PREDATION_NONE,0);
    h.appetite=1200;Choice(&h,NULL,1,ATLAS_PREDATION_NONE,0);Choice(&h,p,ATLAS_HUNT_MAX_OBSERVATIONS+1,ATLAS_PREDATION_NONE,0);
    Choice(NULL,p,1,ATLAS_PREDATION_NONE,0);
}
int main(void)
{
    Profiles();WaterMasks();Decisions();
    puts("atlas diet: 45 reviewed profiles, 24 aquatic masks, bounded perception decisions passed");
    return 0;
}
