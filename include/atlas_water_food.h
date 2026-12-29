#ifndef GUARD_ATLAS_WATER_FOOD_H
#define GUARD_ATLAS_WATER_FOOD_H

#include "atlas_actor_identity.h"

enum
{
    ATLAS_WATER_FOOD_SITES = 8,
    ATLAS_WATER_FOOD_ALGAE = 1,
    ATLAS_WATER_FOOD_PLANKTON = 2,
    ATLAS_WATER_FOOD_INVERTEBRATES = 4,
};

struct AtlasWaterFoodSite
{
    s32 x, y;
    u16 remaining;
    u8 layer; // identify surface stock independently of underwater stock
};

struct AtlasWaterFood
{
    struct AtlasWaterFoodSite sites[ATLAS_WATER_FOOD_SITES];
    u32 seed;
    u16 version;
};

_Static_assert(sizeof(struct AtlasWaterFoodSite)==12, "Water food site budget");
_Static_assert(sizeof(struct AtlasWaterFood)==104, "Water food budget");

void AtlasWaterFood_SetWorld(struct AtlasWaterFood *pool, u32 seed, u16 version);
void AtlasWaterFood_Tick(struct AtlasWaterFood *pool, unsigned elapsed);
bool8 AtlasWaterFood_Candidate(const struct AtlasWaterFood *pool, s32 x, s32 y, unsigned layer);
// Surface depth must come from a verified, currently loaded swimmable
// cell; zero means unavailable. Underwater still requires diveable water.
// Surface offerings are floating algae or plankton, not assumed seabed.
u8 AtlasWaterFood_Kind(const struct AtlasWaterFood *pool, s32 x, s32 y, unsigned layer, unsigned depth);
// Diet is AtlasDiet_AquaticResourceMask(species); sites are not stored in saves.
bool8 AtlasWaterFood_Available(const struct AtlasWaterFood *pool, s32 x, s32 y,
                               unsigned layer, unsigned depth, u8 diet, bool8 remote);
bool8 AtlasWaterFood_Pick(struct AtlasWaterFood *pool, s32 x, s32 y,
                          unsigned layer, unsigned depth, u8 diet, bool8 remote);

#endif
