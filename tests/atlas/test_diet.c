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
#define ATLAS_WATER_DIET(species, mask, favorite) SPECIES_##species,
#include "atlas_water_diet_expansion.def"
#undef ATLAS_WATER_DIET
    };
    for (unsigned i=0;i<sizeof reviewed/sizeof reviewed[0];i++)
    {
        struct AtlasDietProfile p=AtlasDiet_Profile(reviewed[i]);
        assert(p.kind!=ATLAS_DIET_UNREVIEWED && p.edible && p.favorites);
        assert(!(p.favorites&~p.edible));
        assert(!(p.edible&((1u<<ATLAS_FOOD_SMALL_LAND_PREY)|(1u<<ATLAS_FOOD_FISH_PREY))));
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
    assert(AtlasDiet_Offer(SPECIES_LITLEO,ATLAS_FOOD_LAND_INVERTEBRATE,1200)==ATLAS_FOOD_PREFER);
    assert(AtlasDiet_Offer(SPECIES_SHARPEDO,ATLAS_FOOD_BENTHIC_INVERTEBRATE,1200)==ATLAS_FOOD_PREFER);
    // The former creature-food IDs are reserved, never edible for any species,
    // including unreviewed or invalid species and any appetite range.
    for (unsigned species=0;species<=NUM_SPECIES;species++)
    {
        struct AtlasDietProfile p=AtlasDiet_Profile(species);
        assert(!(p.edible&((1u<<ATLAS_FOOD_SMALL_LAND_PREY)|(1u<<ATLAS_FOOD_FISH_PREY))));
        for (unsigned hunger=0;hunger<=BERRY_FULL_HUNGER+1;hunger++)
        {
            assert(AtlasDiet_Offer(species,ATLAS_FOOD_SMALL_LAND_PREY,hunger)==ATLAS_FOOD_REFUSE);
            assert(AtlasDiet_Offer(species,ATLAS_FOOD_FISH_PREY,hunger)==ATLAS_FOOD_REFUSE);
        }
    }
    assert(AtlasDiet_AquaticResourceMask(SPECIES_CATERPIE)==0);
}

static void WaterMasks(void)
{
    const struct {u16 species;u8 mask,favorite;} expected[]={
        {SPECIES_FINNEON,3,1},{SPECIES_LAPRAS,3,1},{SPECIES_MAGIKARP,3,1},{SPECIES_POLIWAG,3,1},{SPECIES_LOTAD,3,1},
        {SPECIES_BARBOACH,5,4},{SPECIES_FEEBAS,5,4},{SPECIES_MARILL,5,1},
        {SPECIES_TENTACOOL,6,4},{SPECIES_HORSEA,6,4},{SPECIES_GOLDEEN,6,4},{SPECIES_DRATINI,6,4},{SPECIES_REMORAID,6,4},{SPECIES_CHINCHOU,6,4},
        {SPECIES_WAILMER,2,2},{SPECIES_MANTINE,2,2},{SPECIES_CLAMPERL,2,2},{SPECIES_CLOYSTER,2,2},
        {SPECIES_SHARPEDO,4,4},{SPECIES_LANTURN,4,4},{SPECIES_RELICANTH,4,4},{SPECIES_SPHEAL,4,4},{SPECIES_SEEL,4,4},{SPECIES_DEWGONG,4,4},
#define ATLAS_WATER_DIET(species, mask, favorite) { SPECIES_##species, mask, favorite },
#include "atlas_water_diet_expansion.def"
#undef ATLAS_WATER_DIET
    };
    const u16 active[]={
#define ATLAS_AQUATIC_SPECIES(species) SPECIES_##species,
#include "atlas_water_species_active.def"
#undef ATLAS_AQUATIC_SPECIES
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
                struct AtlasDietProfile profile=AtlasDiet_Profile(active[i]);
                assert(profile.edible==(expected[j].mask<<ATLAS_FOOD_ALGAE));
                assert(profile.favorites==(expected[j].favorite<<ATLAS_FOOD_ALGAE));
                assert(AtlasDiet_LandResourceMask(active[i])==0);
                assert(AtlasDiet_LandFavorites(active[i])==0);
            }
        assert(matches==1);
        for (unsigned j=i+1;j<sizeof active/sizeof active[0];j++)
            assert(active[i]!=active[j]);
    }
    // Membership must not accidentally switch any land/amphibious species.
    for (unsigned species=0;species<=NUM_SPECIES;species++)
    {
        bool8 member=FALSE;
        for (unsigned i=0;i<sizeof active/sizeof active[0];i++)
            if (species==active[i]) member=TRUE;
        assert(AtlasAquatic_Species(species)==member);
        if (!member) assert(AtlasDiet_AquaticResourceMask(species)==0);
    }
}
static void DirectedPairs(void)
{
    const struct {u16 challenger,opponent;} expected[]={
        {SPECIES_POOCHYENA,SPECIES_BUNEARY},{SPECIES_POOCHYENA,SPECIES_SENTRET},
        {SPECIES_POOCHYENA,SPECIES_RATTATA},{SPECIES_POOCHYENA,SPECIES_PIDGEY},
        {SPECIES_SHARPEDO,SPECIES_REMORAID},
        {SPECIES_CRAWDAUNT,SPECIES_KRABBY},{SPECIES_CRAWDAUNT,SPECIES_DWEBBLE}
    };
    unsigned matched=0;
    for (unsigned a=0;a<=NUM_SPECIES;a++)
        for (unsigned b=0;b<=NUM_SPECIES;b++)
        {
            bool8 permitted=FALSE;
            for (unsigned i=0;i<sizeof expected/sizeof expected[0];i++)
                if (a==expected[i].challenger && b==expected[i].opponent) permitted=TRUE;
            assert(AtlasRivalry_Threatens(a,b)==permitted);
            matched+=permitted;
        }
    assert(matched==sizeof expected/sizeof expected[0]);
}
static struct AtlasOpponentObservation Opponent(unsigned slot,u16 species,unsigned distance)
{
    return (struct AtlasOpponentObservation){.id={.slot=slot,.generation=7},.species=species,
        .distance=distance,.hp=ATLAS_FIELD_MAX_HP,.flags=ATLAS_OPPONENT_VISIBLE|ATLAS_OPPONENT_REACHABLE};
}
static void Choice(struct AtlasRivalView *h,struct AtlasOpponentObservation *p,unsigned n,
                   enum AtlasRivalryIntent intent,unsigned slot)
{
    struct AtlasRivalryChoice c=AtlasRivalry_Choose(h,p,n);
    assert(c.intent==intent);
    if (intent==ATLAS_RIVALRY_NONE) assert(!c.target.generation);
    else assert(c.target.slot==slot && c.target.generation==7);
}
static void Decisions(void)
{
    // Appetite is not part of the rivalry decision interface. Only explicit
    // species relationships qualify; a dietary category is never a threat.
    struct AtlasRivalView h={.id={.slot=0,.generation=2},.species=SPECIES_POOCHYENA,.hp=ATLAS_FIELD_MAX_HP};
    struct AtlasOpponentObservation p[2]={Opponent(1,SPECIES_CATERPIE,1),Opponent(2,SPECIES_BUNEARY,3)};
    Choice(&h,p,2,ATLAS_RIVALRY_APPROACH,2);
    h.hp=ATLAS_FIELD_INJURY; Choice(&h,p,2,ATLAS_RIVALRY_NONE,0); h.hp=ATLAS_FIELD_MAX_HP;
    for (unsigned flag=1;flag<=ATLAS_RIVAL_HAS_FOOD;flag<<=1)
    { h.flags=flag; Choice(&h,p,2,ATLAS_RIVALRY_NONE,0); }
    h.flags=0;
    p[1].flags=ATLAS_OPPONENT_VISIBLE; Choice(&h,p,2,ATLAS_RIVALRY_NONE,0);
    p[1]=Opponent(2,SPECIES_BUNEARY,3); p[1].flags|=ATLAS_OPPONENT_FAMILIAR; Choice(&h,p,2,ATLAS_RIVALRY_NONE,0);
    p[1]=Opponent(2,SPECIES_BUNEARY,3); p[1].flags|=ATLAS_OPPONENT_GUARDED; Choice(&h,p,2,ATLAS_RIVALRY_NONE,0);
    p[1]=Opponent(2,SPECIES_BUNEARY,3); p[1].hp=ATLAS_FIELD_INJURY; Choice(&h,p,2,ATLAS_RIVALRY_NONE,0);
    p[1].hp=0; Choice(&h,p,2,ATLAS_RIVALRY_NONE,0);
    p[1]=Opponent(2,SPECIES_BUNEARY,3); p[1].flags=ATLAS_OPPONENT_REACHABLE; Choice(&h,p,2,ATLAS_RIVALRY_NONE,0);
    p[1]=Opponent(1,SPECIES_BUNEARY,3); p[1].id.generation=8; Choice(&h,p,2,ATLAS_RIVALRY_NONE,0);
    p[0]=Opponent(1,SPECIES_RATTATA,3);p[1]=Opponent(2,SPECIES_PIDGEY,3);
    Choice(&h,p,2,ATLAS_RIVALRY_APPROACH,1);
    struct AtlasOpponentObservation tmp=p[0];p[0]=p[1];p[1]=tmp; Choice(&h,p,2,ATLAS_RIVALRY_APPROACH,1);
    p[0]=Opponent(0,SPECIES_BUNEARY,1);p[1]=Opponent(2,SPECIES_BUNEARY,1);p[1].id.generation=0;
    Choice(&h,p,2,ATLAS_RIVALRY_NONE,0);
    p[0]=Opponent(ATLAS_ACTOR_ROSTER_CAPACITY,SPECIES_BUNEARY,1);p[1]=Opponent(1,SPECIES_BUNEARY,0);
    Choice(&h,p,2,ATLAS_RIVALRY_NONE,0);
    p[0]=Opponent(1,SPECIES_BUNEARY,2);p[1]=Opponent(2,SPECIES_TAUROS,6);p[1].flags|=ATLAS_OPPONENT_THREATENING;
    Choice(&h,p,2,ATLAS_RIVALRY_APPROACH,1);
    h.species=SPECIES_BUNEARY;h.hp=3;
    p[0]=Opponent(1,SPECIES_POOCHYENA,3);Choice(&h,p,1,ATLAS_RIVALRY_FLEE,1);
    p[0].distance=4;Choice(&h,p,1,ATLAS_RIVALRY_NONE,0);
    p[0].distance=2;p[0].flags|=ATLAS_OPPONENT_FAMILIAR;Choice(&h,p,1,ATLAS_RIVALRY_NONE,0);
    p[0].flags|=ATLAS_OPPONENT_THREATENING;Choice(&h,p,1,ATLAS_RIVALRY_FLEE,1);
    p[0].species=SPECIES_TAUROS;Choice(&h,p,1,ATLAS_RIVALRY_NONE,0);
    p[0].species=SPECIES_POOCHYENA;p[0].flags=ATLAS_OPPONENT_THREATENING;Choice(&h,p,1,ATLAS_RIVALRY_NONE,0);
    h.species=SPECIES_SHARPEDO;h.hp=ATLAS_FIELD_MAX_HP;h.layer=ATLAS_LAYER_UNDERWATER;
    p[0]=Opponent(1,SPECIES_REMORAID,2);p[1]=Opponent(2,SPECIES_FINNEON,1);
    Choice(&h,p,2,ATLAS_RIVALRY_NONE,0);
    p[0].layer=ATLAS_LAYER_UNDERWATER;Choice(&h,p,2,ATLAS_RIVALRY_APPROACH,1);
    p[1].layer=ATLAS_LAYER_UNDERWATER;Choice(&h,p,2,ATLAS_RIVALRY_APPROACH,1);
    p[0]=Opponent(1,SPECIES_BUNEARY,1);p[0].layer=ATLAS_LAYER_UNDERWATER;Choice(&h,p,1,ATLAS_RIVALRY_NONE,0);
    h.species=SPECIES_POOCHYENA;Choice(&h,p,1,ATLAS_RIVALRY_NONE,0);
    h.layer=ATLAS_LAYER_SURFACE;Choice(&h,NULL,1,ATLAS_RIVALRY_NONE,0);Choice(&h,p,ATLAS_RIVAL_MAX_OBSERVATIONS+1,ATLAS_RIVALRY_NONE,0);
    Choice(NULL,p,1,ATLAS_RIVALRY_NONE,0);
    h.species=SPECIES_CRAWDAUNT;h.layer=ATLAS_LAYER_SURFACE;
    p[0]=Opponent(1,SPECIES_KRABBY,3);p[1]=Opponent(2,SPECIES_DWEBBLE,4);
    Choice(&h,p,2,ATLAS_RIVALRY_APPROACH,1);
    p[0].flags=ATLAS_OPPONENT_VISIBLE;Choice(&h,p,2,ATLAS_RIVALRY_APPROACH,2);
    h.species=SPECIES_KRABBY;p[0]=Opponent(1,SPECIES_CRAWDAUNT,3);
    Choice(&h,p,1,ATLAS_RIVALRY_FLEE,1);
    assert(!AtlasRivalry_Threatens(SPECIES_KRABBY,SPECIES_CRAWDAUNT));
}
int main(void)
{
    Profiles();WaterMasks();DirectedPairs();Decisions();
    puts("atlas diet: reviewed profiles, all aquatic masks/favorites, universal creature-food refusal and explicit rivalry decisions passed");
    return 0;
}
