#include "global.h"
#include "atlas_world.h"
#include "atlas_range.h"
#include "constants/species.h"

static u32 RangeMix(u32 value)
{
    value ^= value >> 16;
    value *= 0x7FEB352Du;
    value ^= value >> 15;
    value *= 0x846CA68Bu;
    return value ^ (value >> 16);
}

bool8 AtlasRange_Init(struct AtlasRangeContext *ctx, s32 x, s32 y, u32 seed)
{
    if (!ctx)
        return FALSE;
    ctx->seed = seed;
    /* Invalid context cannot accidentally admit any species. */
    ctx->sector = ATLAS_RANGE_SECTORS;
    if (y < -ATLAS_WORLD_HALF_HEIGHT || y >= ATLAS_WORLD_HALF_HEIGHT)
        return FALSE;
    if ((u32)x >= ATLAS_WORLD_WIDTH)
    {
        x %= ATLAS_WORLD_WIDTH;
        if (x < 0)
            x += ATLAS_WORLD_WIDTH;
    }
    /* World circumference × sector count fits u32; no wide multiply. */
    ctx->sector = ((u32)x * ATLAS_RANGE_SECTORS) / ATLAS_WORLD_WIDTH;
    return TRUE;
}

u16 AtlasRange_Family(u16 species)
{
    if (species == SPECIES_NONE || species >= NUM_SPECIES)
        return SPECIES_NONE;
    switch (species)
    {
#define ATLAS_RANGE_FAMILY(member, root) case SPECIES_##member: return SPECIES_##root;
#include "atlas_range_families.def"
#undef ATLAS_RANGE_FAMILY
    default:
        return species;
    }
}

u16 AtlasRange_Mask(u16 species, u32 seed)
{
    u16 family = AtlasRange_Family(species);
    if (family == SPECIES_NONE)
        return 0;

    /* Rotate a contiguous arc with a world-and-family-dependent origin.
     * Width uses separate hash bits and is independent of spawn rarity,
     * tile, layer, clock, player visits, and family member. */
    u32 hash = RangeMix(seed ^ (u32)family * 0x9E3779B1u ^ 0x7A264829u);
    unsigned start = ((hash & 0xFFFFu) * ATLAS_RANGE_SECTORS) >> 16;
    unsigned width = ATLAS_RANGE_MIN_SPAN + ((hash >> 16) & 3u);
    u32 arc = ((1u << width) - 1u) << start;
    return (arc | (arc >> ATLAS_RANGE_SECTORS)) & ATLAS_RANGE_MASK;
}

bool8 AtlasRange_Allows(const struct AtlasRangeContext *ctx, u16 species)
{
    return ctx && ctx->sector < ATLAS_RANGE_SECTORS
        && !!(AtlasRange_Mask(species, ctx->seed) & (1u << ctx->sector));
}
