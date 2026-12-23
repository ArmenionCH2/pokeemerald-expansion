#ifndef GUARD_ATLAS_DIET_H
#define GUARD_ATLAS_DIET_H
#include "atlas_actor_identity.h"

enum AtlasFoodKind
{
    ATLAS_FOOD_BERRY, ATLAS_FOOD_LEAF, ATLAS_FOOD_ALGAE, ATLAS_FOOD_PLANKTON,
    ATLAS_FOOD_BENTHIC_INVERTEBRATE, ATLAS_FOOD_LAND_INVERTEBRATE,
    ATLAS_FOOD_SMALL_LAND_PREY, ATLAS_FOOD_FISH_PREY, ATLAS_FOOD_COUNT
};
enum AtlasDietKind { ATLAS_DIET_UNREVIEWED, ATLAS_DIET_HERBIVORE, ATLAS_DIET_OMNIVORE, ATLAS_DIET_CARNIVORE };
enum AtlasFoodOffer { ATLAS_FOOD_REFUSE, ATLAS_FOOD_ACCEPT, ATLAS_FOOD_PREFER };
struct AtlasDietProfile
{
    u8 kind, edible, favorites, hunt, prey;
    u16 huntAt;
};
/* Authored ecological design, not official species biology. Unreviewed species
 * keep the legacy berry-only policy. Masks contain 1<<AtlasFoodKind. */
struct AtlasDietProfile AtlasDiet_Profile(u16 species);
// Runtime land mask: berry=1, leaf/seed=2, ambient invertebrates=4.
u8 AtlasDiet_LandResourceMask(u16 species);
u8 AtlasDiet_LandFavorites(u16 species);
u8 AtlasDiet_AquaticResourceMask(u16 species); // algae=1, plankton=2, benthic=4
/* Isolated policy; existing berry-only simulation is not changed until actual
 * accessible alternative resources are connected. No food is consumed here. */
enum AtlasFoodOffer AtlasDiet_Offer(u16 species, unsigned food, unsigned appetite);

enum { ATLAS_HUNT_MAX_OBSERVATIONS = 8 };
enum AtlasHuntFlag { ATLAS_HUNT_BUSY=1, ATLAS_HUNT_DANGER=2, ATLAS_HUNT_HAS_FOOD=4 };
enum AtlasPreyFlag { ATLAS_PREY_VISIBLE=1, ATLAS_PREY_REACHABLE=2, ATLAS_PREY_FAMILIAR=4, ATLAS_PREY_GUARDED=8, ATLAS_PREY_THREATENING=16 };
enum AtlasPredationIntent { ATLAS_PREDATION_NONE, ATLAS_PREDATION_FLEE, ATLAS_PREDATION_STALK };
struct AtlasHuntView
{
    struct AtlasActorHandle id;
    u16 species, appetite;
    u8 layer, hp, flags;
};
struct AtlasPreyObservation
{
    struct AtlasActorHandle id;
    u16 species;
    u8 layer, distance, hp, flags;
};
struct AtlasPredationChoice
{
    struct AtlasActorHandle target;
    enum AtlasPredationIntent intent;
};
/* Caller supplies only generation-verified native observations from the
 * observer's perception, never all worldwide residents. Choice is advice,
 * not movement, damage, feeding or proof of continued handle ownership.
 * Zero generation means no target; revalidate before acting. */
bool8 AtlasDiet_PredatorPair(u16 predator,u16 prey);
struct AtlasPredationChoice AtlasPredation_Choose(const struct AtlasHuntView *observer,
    const struct AtlasPreyObservation *observed, unsigned count);
#endif
