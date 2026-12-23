#ifndef GUARD_ATLAS_LAND_FOOD_H
#define GUARD_ATLAS_LAND_FOOD_H
#include "atlas_diet.h"
enum {
    ATLAS_LAND_FOOD_SITES=6,
    ATLAS_LAND_FOOD_LEAF=2,
    ATLAS_LAND_FOOD_INVERTEBRATES=4,
    ATLAS_LAND_FOOD_ALL=6,
    ATLAS_LAND_LEAF_GROWTH=600, ATLAS_LAND_INVERTEBRATE_GROWTH=900
};
struct AtlasLandFoodSite { s32 x,y; u16 remaining; };
struct AtlasLandFood {
    struct AtlasLandFoodSite sites[ATLAS_LAND_FOOD_SITES];
    u32 seed;
    u16 version;
};
_Static_assert(sizeof(struct AtlasLandFood)==80,"Land food budget");
void AtlasLandFood_SetWorld(struct AtlasLandFood *pool,u32 seed,u16 version);
void AtlasLandFood_Tick(struct AtlasLandFood *pool,unsigned elapsed);
bool8 AtlasLandFood_Candidate(const struct AtlasLandFood *pool,s32 x,s32 y,unsigned layer);
/* Caller verifies loaded, dry, passable vegetation. Ambient food is not a
 * native actor. A coordinate owns at most one renewable depletion record. */
u8 AtlasLandFood_Kind(const struct AtlasLandFood *pool,s32 x,s32 y,unsigned layer,unsigned habitat);
enum AtlasFoodOffer AtlasLandFood_Offer(const struct AtlasLandFood *pool,s32 x,s32 y,unsigned layer,
    unsigned habitat,u16 species,unsigned appetite,bool8 remote);
bool8 AtlasLandFood_Pick(struct AtlasLandFood *pool,s32 x,s32 y,unsigned layer,
    unsigned habitat,u16 species,unsigned appetite,bool8 remote);
#endif
