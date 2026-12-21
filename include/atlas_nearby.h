#ifndef GUARD_ATLAS_NEARBY_H
#define GUARD_ATLAS_NEARBY_H
#include "atlas_actor_admission.h"

// Eight-tile cells in a repeating 8x8 grid. Aliases add candidates, never
// hide them. Callers check exact distance and visibility after enumeration.
// Build once per immutable snapshot. Each live slot is inserted exactly once.
struct AtlasNearby
{
    u8 head[64];
    u8 next[ATLAS_ACTOR_ROSTER_CAPACITY];
};

_Static_assert(ATLAS_ACTOR_ROSTER_CAPACITY <= 64, "Nearby slot mask");

static inline unsigned AtlasNearby_Cell(int x, int y)
{
    return (((unsigned)y & 56u) | (((unsigned)x >> 3) & 7u));
}

static inline void AtlasNearby_Reset(struct AtlasNearby *index)
{
    memset(index->head, 0, sizeof(index->head));
}

static inline void AtlasNearby_Add(struct AtlasNearby *index, unsigned slot, s16 x, s16 y)
{
    unsigned cell = AtlasNearby_Cell(x,y);
    index->next[slot] = index->head[cell];
    index->head[cell] = slot + 1;
}

// At most three cells per axis for field sensing radii up to eight tiles.
// Round down with unsigned low bits so negative tiles and zero share a seam.
static inline u64 AtlasNearby_Query(const struct AtlasNearby *index, s16 x, s16 y, unsigned radius)
{
    if (radius > 8) return ~(u64)0 >> (64 - ATLAS_ACTOR_ROSTER_CAPACITY);
    int left = x - (int)radius, top = y - (int)radius;
    left -= (int)((unsigned)left & 7u);
    top -= (int)((unsigned)top & 7u);
    u64 slots = 0;
    for (int row = top; row <= y + (int)radius; row += 8)
        for (int col = left; col <= x + (int)radius; col += 8)
            for (unsigned link = index->head[AtlasNearby_Cell(col,row)]; link; link = index->next[link-1])
                slots |= (u64)1 << (link-1);
    return slots;
}

// Preserve ascending roster order even when several cells alias. This
// matters when multiple new memories compete for the same eviction slot.
static inline unsigned AtlasNearby_Pop(u64 *slots)
{
    unsigned slot = __builtin_ctzll(*slots);
    *slots &= *slots - 1;
    return slot;
}
#endif
