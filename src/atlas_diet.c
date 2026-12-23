#include "global.h"
#include "atlas_diet.h"
#include "atlas_actor_admission.h"
#include "atlas_aquatic.h"
#include "atlas_orchard.h"
#include "atlas_vitals.h"

#define FOOD(name) (1u << ATLAS_FOOD_##name)
#define PLANTS (FOOD(BERRY)|FOOD(LEAF))
#define INSECTS FOOD(LAND_INVERTEBRATE)
#define A FOOD(ALGAE)
#define P FOOD(PLANKTON)
#define I FOOD(BENTHIC_INVERTEBRATE)
#define PROFILE(kind, edible, favorites) { ATLAS_DIET_##kind, edible, favorites }
#define ATLAS_DIET_GROUPS(X) \
    X(INSECT, HERBIVORE, PLANTS, FOOD(LEAF)) \
    X(PLANT, HERBIVORE, PLANTS, PLANTS) \
    X(OMNI, OMNIVORE, PLANTS|INSECTS, FOOD(BERRY)) \
    X(LAND_INSECTIVORE, CARNIVORE, INSECTS, INSECTS) \
    X(ALGAE_PLANKTON, OMNIVORE, A|P, A) \
    X(ALGAE_BENTHIC_PREFERRED, OMNIVORE, A|I, I) \
    X(ALGAE_BENTHIC, OMNIVORE, A|I, A) \
    X(PLANKTON_BENTHIC, CARNIVORE, P|I, I) \
    X(PLANKTON, OMNIVORE, P, P) \
    X(BENTHIC, CARNIVORE, I, I)

enum DietGroup {
#define GROUP(group, kind, edible, favorites) DIET_##group,
    ATLAS_DIET_GROUPS(GROUP)
#undef GROUP
};
static const struct AtlasDietProfile sProfiles[] = {
#define GROUP(group, kind, edible, favorites) [DIET_##group] = PROFILE(kind, edible, favorites),
    ATLAS_DIET_GROUPS(GROUP)
#undef GROUP
};
// Expansion rows carry water-local resource bits, not Pokémon food IDs.
#define WATER_DIET_BITS(mask) ((mask) << ATLAS_FOOD_ALGAE)
#define ATLAS_WATER_DIET(species, mask, favorite) \
    _Static_assert((mask) > 0 && (mask) <= 7 && \
        ((favorite)==1 || (favorite)==2 || (favorite)==4) && \
        ((mask)&(favorite)), "Invalid aquatic diet: " #species);
#include "atlas_water_diet_expansion.def"
#undef ATLAS_WATER_DIET

static bool8 SpeciesValid(u16 species)
{
    return species > SPECIES_NONE && species < NUM_SPECIES;
}
struct AtlasDietProfile AtlasDiet_Profile(u16 species)
{
    switch (species)
    {
#define ATLAS_DIET(species, group) case SPECIES_##species: return sProfiles[DIET_##group];
#include "atlas_diet_species.def"
#undef ATLAS_DIET
#define ATLAS_WATER_DIET(species, mask, favorite) case SPECIES_##species: \
        return (struct AtlasDietProfile){ \
            .kind = (mask)==1 ? ATLAS_DIET_HERBIVORE : \
                    ((mask)&1 || (mask)==2) ? ATLAS_DIET_OMNIVORE : ATLAS_DIET_CARNIVORE, \
            .edible=WATER_DIET_BITS(mask), .favorites=WATER_DIET_BITS(favorite) };
#include "atlas_water_diet_expansion.def"
#undef ATLAS_WATER_DIET
    default:
        if (SpeciesValid(species))
            return (struct AtlasDietProfile)PROFILE(UNREVIEWED, FOOD(BERRY), FOOD(BERRY));
        return (struct AtlasDietProfile){0};
    }
}

// Independent runtime land profile. Compact high nibble = preferred current food.
static u8 LandDiet(u16 species)
{
    if (!SpeciesValid(species) || AtlasAquatic_Species(species)) return 0;
    switch (species)
    {
#define ATLAS_LAND_DIET(species, mask, favorite) case SPECIES_##species: return (mask)|((favorite)<<4);
#include "atlas_land_diet.def"
#undef ATLAS_LAND_DIET
    default: return 0x11; // compatibility until reviewed
    }
}
u8 AtlasDiet_LandResourceMask(u16 species) { return LandDiet(species)&7; }
u8 AtlasDiet_LandFavorites(u16 species) { return LandDiet(species)>>4; }

u8 AtlasDiet_AquaticResourceMask(u16 species)
{
    return AtlasAquatic_Species(species) ? (AtlasDiet_Profile(species).edible >> ATLAS_FOOD_ALGAE) & 7u : 0;
}

enum AtlasFoodOffer AtlasDiet_Offer(u16 species, unsigned food, unsigned appetite)
{
    if (food >= ATLAS_FOOD_SMALL_LAND_PREY || appetite < BERRY_HUNGRY || appetite > BERRY_FULL_HUNGER)
        return ATLAS_FOOD_REFUSE;
    struct AtlasDietProfile p=AtlasDiet_Profile(species);
    unsigned bit=1u<<food;
    if (!(p.edible&bit)) return ATLAS_FOOD_REFUSE;
    return (p.favorites&bit) ? ATLAS_FOOD_PREFER : ATLAS_FOOD_ACCEPT;
}

// Species hostility is an authored social relation, never a diet match.
bool8 AtlasRivalry_Threatens(u16 challenger,u16 opponent)
{
#define ATLAS_RIVALRY_PAIR(a,b) if (challenger==SPECIES_##a && opponent==SPECIES_##b) return TRUE;
#include "atlas_rivalry_pairs.def"
#undef ATLAS_RIVALRY_PAIR
    return FALSE;
}

static bool8 ObservationValid(struct AtlasActorHandle id, u16 species, u8 layer, u8 hp)
{
    return id.generation && id.slot < ATLAS_ACTOR_ROSTER_CAPACITY
        && SpeciesValid(species) && AtlasActor_LayerValid(layer)
        && hp && hp <= ATLAS_FIELD_MAX_HP
        && (layer == ATLAS_LAYER_SURFACE || AtlasAquatic_Species(species));
}

struct AtlasRivalryChoice AtlasRivalry_Choose(const struct AtlasRivalView *observer,
    const struct AtlasOpponentObservation *observed, unsigned count)
{
    struct AtlasRivalryChoice choice={0};
    unsigned bestRank=0, bestDistance=7;
    if (!observer || (!observed && count) || count > ATLAS_RIVAL_MAX_OBSERVATIONS
        || !ObservationValid(observer->id,observer->species,observer->layer,observer->hp)
        || (observer->flags&~(ATLAS_RIVAL_BUSY|ATLAS_RIVAL_DANGER|ATLAS_RIVAL_HAS_FOOD)))
        return choice;
    bool8 canApproach=observer->hp>ATLAS_FIELD_INJURY
        && !(observer->flags&(ATLAS_RIVAL_BUSY|ATLAS_RIVAL_DANGER|ATLAS_RIVAL_HAS_FOOD));
    for (unsigned i=0;i<count;i++)
    {
        const struct AtlasOpponentObservation *o=&observed[i];
        unsigned rank=0;
        enum AtlasRivalryIntent intent=ATLAS_RIVALRY_NONE;
        if (o->id.slot == observer->id.slot || o->layer != observer->layer
            || !o->distance || o->distance>6 || !(o->flags&ATLAS_OPPONENT_VISIBLE)
            || (o->flags&~(ATLAS_OPPONENT_VISIBLE|ATLAS_OPPONENT_REACHABLE|ATLAS_OPPONENT_FAMILIAR|ATLAS_OPPONENT_GUARDED|ATLAS_OPPONENT_THREATENING))
            || !ObservationValid(o->id,o->species,o->layer,o->hp)
            || AtlasAquatic_Species(o->species)!=AtlasAquatic_Species(observer->species))
            continue;
        bool8 ambiguous=FALSE;
        for (unsigned j=0;j<count;j++)
            if (i!=j && o->id.slot==observed[j].id.slot) ambiguous=TRUE;
        if (ambiguous) continue;
        bool8 fearOf=AtlasRivalry_Threatens(o->species,observer->species);
        if (fearOf && (o->flags&ATLAS_OPPONENT_THREATENING))
        {
            rank=3; intent=ATLAS_RIVALRY_FLEE;
        }
        else if (fearOf && o->distance<=3 && !(o->flags&ATLAS_OPPONENT_FAMILIAR))
        {
            rank=2; intent=ATLAS_RIVALRY_FLEE;
        }
        else if (canApproach && AtlasRivalry_Threatens(observer->species,o->species)
            && o->hp>ATLAS_FIELD_INJURY
            && (o->flags&ATLAS_OPPONENT_REACHABLE) && !(o->flags&(ATLAS_OPPONENT_FAMILIAR|ATLAS_OPPONENT_GUARDED)))
        {
            rank=1; intent=ATLAS_RIVALRY_APPROACH;
        }
        if (rank && (rank>bestRank || (rank==bestRank && (o->distance<bestDistance
            || (o->distance==bestDistance && o->id.slot<choice.target.slot)))))
        {
            bestRank=rank; bestDistance=o->distance;
            choice.target=o->id; choice.intent=intent;
        }
    }
    return choice;
}
