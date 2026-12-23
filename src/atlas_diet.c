#include "global.h"
#include "atlas_diet.h"
#include "atlas_actor_admission.h"
#include "atlas_aquatic.h"
#include "atlas_orchard.h"
#include "atlas_vitals.h"

#define FOOD(name) (1u << ATLAS_FOOD_##name)
#define PLANTS (FOOD(BERRY)|FOOD(LEAF))
#define INSECTS FOOD(LAND_INVERTEBRATE)
#define SMALL FOOD(SMALL_LAND_PREY)
#define FISH FOOD(FISH_PREY)
#define A FOOD(ALGAE)
#define P FOOD(PLANKTON)
#define I FOOD(BENTHIC_INVERTEBRATE)
#define PROFILE(kind, edible, favorites, hunt, prey, at) { ATLAS_DIET_##kind, edible, favorites, hunt, prey, at }
#define ATLAS_DIET_GROUPS(X) \
    X(INSECT, HERBIVORE, PLANTS, FOOD(LEAF), 0, INSECTS, 0) \
    X(SMALL_PLANT, HERBIVORE, PLANTS, PLANTS, 0, SMALL, 0) \
    X(PLANT, HERBIVORE, PLANTS, PLANTS, 0, 0, 0) \
    X(SMALL_OMNI, OMNIVORE, PLANTS|INSECTS, FOOD(BERRY), INSECTS, SMALL, 1200) \
    X(OMNI, OMNIVORE, PLANTS|INSECTS, FOOD(BERRY), INSECTS, 0, 1200) \
    X(LAND_HUNTER, CARNIVORE, INSECTS|SMALL, SMALL, INSECTS|SMALL, 0, 900) \
    X(ALGAE_PLANKTON_FISH, OMNIVORE, A|P, A, 0, FISH, 0) \
    X(ALGAE_PLANKTON, OMNIVORE, A|P, A, 0, 0, 0) \
    X(ALGAE_BENTHIC_FISH, OMNIVORE, A|I, I, 0, FISH, 0) \
    X(ALGAE_BENTHIC, OMNIVORE, A|I, A, 0, 0, 0) \
    X(PLANKTON_BENTHIC, CARNIVORE, P|I, I, 0, 0, 0) \
    X(PLANKTON_BENTHIC_FISH, CARNIVORE, P|I, I, 0, FISH, 0) \
    X(PLANKTON, OMNIVORE, P, P, 0, 0, 0) \
    X(BENTHIC, CARNIVORE, I, I, 0, 0, 0) \
    X(FISH_HUNTER, CARNIVORE, I|FISH, FISH, FISH, 0, 900)

enum DietGroup {
#define GROUP(group, kind, edible, favorites, hunt, prey, at) DIET_##group,
    ATLAS_DIET_GROUPS(GROUP)
#undef GROUP
};
static const struct AtlasDietProfile sProfiles[] = {
#define GROUP(group, kind, edible, favorites, hunt, prey, at) [DIET_##group] = PROFILE(kind, edible, favorites, hunt, prey, at),
    ATLAS_DIET_GROUPS(GROUP)
#undef GROUP
};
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
    default:
        if (SpeciesValid(species))
            return (struct AtlasDietProfile)PROFILE(UNREVIEWED, FOOD(BERRY), FOOD(BERRY), 0, 0, 0);
        return (struct AtlasDietProfile){0};
    }
}

// Independent runtime land profile; experimental hunting decisions still use
// their authored pilot profile. Compact high nibble = preferred current food.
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
    if (food >= ATLAS_FOOD_COUNT || appetite < BERRY_HUNGRY || appetite > BERRY_FULL_HUNGER)
        return ATLAS_FOOD_REFUSE;
    struct AtlasDietProfile p=AtlasDiet_Profile(species);
    unsigned bit=1u<<food;
    if (!(p.edible&bit)) return ATLAS_FOOD_REFUSE;
    return (p.favorites&bit) ? ATLAS_FOOD_PREFER : ATLAS_FOOD_ACCEPT;
}

// The broad experimental diet roles do not imply every class combination
// is a plausible live predator/prey pairing.
bool8 AtlasDiet_PredatorPair(u16 predator,u16 prey)
{
#define ATLAS_PREDATION_PAIR(a,b) if (predator==SPECIES_##a && prey==SPECIES_##b) return TRUE;
#include "atlas_predation_pairs.def"
#undef ATLAS_PREDATION_PAIR
    return FALSE;
}

static bool8 ObservationValid(struct AtlasActorHandle id, u16 species, u8 layer, u8 hp)
{
    return id.generation && id.slot < ATLAS_ACTOR_ROSTER_CAPACITY
        && SpeciesValid(species) && AtlasActor_LayerValid(layer)
        && hp && hp <= ATLAS_FIELD_MAX_HP
        && (layer == ATLAS_LAYER_SURFACE || AtlasAquatic_Species(species));
}

struct AtlasPredationChoice AtlasPredation_Choose(const struct AtlasHuntView *observer,
    const struct AtlasPreyObservation *observed, unsigned count)
{
    struct AtlasPredationChoice choice={0};
    unsigned bestRank=0, bestDistance=7;
    if (!observer || (!observed && count) || count > ATLAS_HUNT_MAX_OBSERVATIONS
        || observer->appetite > BERRY_FULL_HUNGER
        || !ObservationValid(observer->id,observer->species,observer->layer,observer->hp)
        || (observer->flags&~(ATLAS_HUNT_BUSY|ATLAS_HUNT_DANGER|ATLAS_HUNT_HAS_FOOD)))
        return choice;
    struct AtlasDietProfile own=AtlasDiet_Profile(observer->species);
    bool8 canHunt=own.hunt && observer->appetite>=own.huntAt
        && observer->hp>ATLAS_FIELD_INJURY
        && !(observer->flags&(ATLAS_HUNT_BUSY|ATLAS_HUNT_DANGER|ATLAS_HUNT_HAS_FOOD));
    for (unsigned i=0;i<count;i++)
    {
        const struct AtlasPreyObservation *o=&observed[i];
        unsigned rank=0;
        enum AtlasPredationIntent intent=ATLAS_PREDATION_NONE;
        if (o->id.slot == observer->id.slot || o->layer != observer->layer
            || !o->distance || o->distance>6 || !(o->flags&ATLAS_PREY_VISIBLE)
            || (o->flags&~(ATLAS_PREY_VISIBLE|ATLAS_PREY_REACHABLE|ATLAS_PREY_FAMILIAR|ATLAS_PREY_GUARDED|ATLAS_PREY_THREATENING))
            || !ObservationValid(o->id,o->species,o->layer,o->hp)
            || AtlasAquatic_Species(o->species)!=AtlasAquatic_Species(observer->species))
            continue;
        bool8 ambiguous=FALSE;
        for (unsigned j=0;j<count;j++)
            if (i!=j && o->id.slot==observed[j].id.slot) ambiguous=TRUE;
        if (ambiguous) continue;
        struct AtlasDietProfile other=AtlasDiet_Profile(o->species);
        if (o->flags&ATLAS_PREY_THREATENING)
        {
            rank=4; intent=ATLAS_PREDATION_FLEE;
        }
        else if (o->distance<=3 && !(o->flags&ATLAS_PREY_FAMILIAR) && (own.prey&other.hunt))
        {
            rank=3; intent=ATLAS_PREDATION_FLEE;
        }
        else if (canHunt && o->species!=observer->species && o->hp>ATLAS_FIELD_INJURY
            && (o->flags&ATLAS_PREY_REACHABLE) && !(o->flags&(ATLAS_PREY_FAMILIAR|ATLAS_PREY_GUARDED))
            && (other.prey&own.hunt))
        {
            rank=(other.prey&own.favorites) ? 2 : 1;
            intent=ATLAS_PREDATION_STALK;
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
