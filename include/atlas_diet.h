#ifndef GUARD_ATLAS_DIET_H
#define GUARD_ATLAS_DIET_H
#include "atlas_actor_identity.h"

enum AtlasFoodKind
{
    ATLAS_FOOD_BERRY, ATLAS_FOOD_LEAF, ATLAS_FOOD_ALGAE, ATLAS_FOOD_PLANKTON,
    ATLAS_FOOD_BENTHIC_INVERTEBRATE, ATLAS_FOOD_LAND_INVERTEBRATE,
    /* Reserved legacy IDs; never offered or consumed as resources. */
    ATLAS_FOOD_SMALL_LAND_PREY, ATLAS_FOOD_FISH_PREY, ATLAS_FOOD_COUNT
};
enum AtlasDietKind { ATLAS_DIET_UNREVIEWED, ATLAS_DIET_HERBIVORE, ATLAS_DIET_OMNIVORE, ATLAS_DIET_CARNIVORE };
enum AtlasFoodOffer { ATLAS_FOOD_REFUSE, ATLAS_FOOD_ACCEPT, ATLAS_FOOD_PREFER };
struct AtlasDietProfile
{
    u8 kind, edible, favorites;
};
/* Authored ecological design, not official species biology. Unreviewed species
 * keep the legacy berry-only policy. Masks contain 1<<AtlasFoodKind. */
struct AtlasDietProfile AtlasDiet_Profile(u16 species);
// Runtime land mask: berry=1, leaf/seed=2, ambient invertebrates=4.
u8 AtlasDiet_LandResourceMask(u16 species);
u8 AtlasDiet_LandFavorites(u16 species);
u8 AtlasDiet_AquaticResourceMask(u16 species); // algae=1, plankton=2, benthic=4
/* Environmental food preference only; consumption occurs in validated resource
 * site adapters. Reserved creature-food IDs are always refused. */
enum AtlasFoodOffer AtlasDiet_Offer(u16 species, unsigned food, unsigned appetite);

enum { ATLAS_RIVAL_MAX_OBSERVATIONS = 8 };
enum AtlasRivalFlag { ATLAS_RIVAL_BUSY=1, ATLAS_RIVAL_DANGER=2, ATLAS_RIVAL_HAS_FOOD=4 };
enum AtlasOpponentFlag { ATLAS_OPPONENT_VISIBLE=1, ATLAS_OPPONENT_REACHABLE=2, ATLAS_OPPONENT_FAMILIAR=4, ATLAS_OPPONENT_GUARDED=8, ATLAS_OPPONENT_THREATENING=16 };
enum AtlasRivalryIntent { ATLAS_RIVALRY_NONE, ATLAS_RIVALRY_FLEE, ATLAS_RIVALRY_APPROACH };
struct AtlasRivalView
{
    struct AtlasActorHandle id;
    u16 species;
    u8 layer, hp, flags;
};
struct AtlasOpponentObservation
{
    struct AtlasActorHandle id;
    u16 species;
    u8 layer, distance, hp, flags;
};
struct AtlasRivalryChoice
{
    struct AtlasActorHandle target;
    enum AtlasRivalryIntent intent;
};
/* Caller supplies only generation-verified native observations from the
 * observer's perception, never all worldwide residents. Choice is advice,
 * not movement, damage, feeding or proof of continued handle ownership.
 * Zero generation means no target; revalidate before acting. */
bool8 AtlasRivalry_Threatens(u16 challenger,u16 opponent);
struct AtlasRivalryChoice AtlasRivalry_Choose(const struct AtlasRivalView *observer,
    const struct AtlasOpponentObservation *observed, unsigned count);
#endif
