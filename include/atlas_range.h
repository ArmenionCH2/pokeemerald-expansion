#ifndef GUARD_ATLAS_RANGE_H
#define GUARD_ATLAS_RANGE_H

/* A potential geographic range, not a guaranteed encounter or habitat.
 * Twelve overlapping longitude bands wrap at the date line. Actual
 * climate, water type, terrain and other ecology remain separate gates. */
#define ATLAS_RANGE_SECTORS 12
#define ATLAS_RANGE_MIN_SPAN 5
#define ATLAS_RANGE_MAX_SPAN 8
#define ATLAS_RANGE_MASK ((1u << ATLAS_RANGE_SECTORS) - 1u)

struct AtlasRangeContext
{
    u32 seed;
    u8 sector;
};

/* Coordinates normalize cyclic longitude and reject latitude beyond poles.
 * Context is calculated once per candidate selection, not once per member.
 * No mutable global state; callers may use the same query on any layer. */
bool8 AtlasRange_Init(struct AtlasRangeContext *ctx, s32 x, s32 y, u32 seed);
/* Real source evolutionary-family metadata; absent profile falls back to
 * the species itself. Invalid or sentinel species return SPECIES_NONE. */
u16 AtlasRange_Family(u16 species);
/* Each family gets the same contiguous 5..8-band potential range in a
 * world. Geographic range is Atlas-authored, not a canonical Pokedex fact. */
u16 AtlasRange_Mask(u16 species, u32 seed);
bool8 AtlasRange_Allows(const struct AtlasRangeContext *ctx, u16 species);

#endif
