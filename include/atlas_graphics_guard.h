#ifndef GUARD_ATLAS_GRAPHICS_GUARD_H
#define GUARD_ATLAS_GRAPHICS_GUARD_H

/* Pure checks for the native OBJ admission adapter. No heap, sprite,
 * palette, object or save state is allocated or changed here. */
enum { ATLAS_OBJ_TILES = 1024, ATLAS_OBJ_PALETTES = 16,
       ATLAS_GRAPHICS_TAG_NONE = 0xFFFF };

enum AtlasGraphicsStatus
{
    ATLAS_GRAPHICS_MISSING,
    ATLAS_GRAPHICS_READY,
    ATLAS_GRAPHICS_INVALID,
};

struct AtlasGraphicsPlan
{
    u16 tiles;
    u16 outputBytes;
    u16 scratchBytes;
};

/* The stock compressed sheet loader allocates a full frame prefix, then
 * the complete sheet. SMOL's second allocation holds aligned symbols and
 * instructions; its base-only and the LZ77 paths do not allocate scratch.
 * Input header fields are obtained from the native validated decoder. */
static inline bool8 AtlasGraphics_Plan(unsigned mode, unsigned outputBytes,
                                     unsigned frameBytes, unsigned symbols,
                                     unsigned instructions,
                                     struct AtlasGraphicsPlan *out)
{
    if (!out) return FALSE;
    *out = (struct AtlasGraphicsPlan){0};
    if (mode > 6 || !frameBytes || frameBytes > 2048 ||
        (frameBytes & (frameBytes - 1)) || frameBytes % 32 ||
        !outputBytes || outputBytes > 16384 || outputBytes % frameBytes ||
        outputBytes + frameBytes > ATLAS_OBJ_TILES * 32)
        return FALSE;
    if (mode != 0 && (!symbols || symbols > 16383 || !instructions || instructions > 8191))
        return FALSE;
    out->tiles = (outputBytes + frameBytes) / 32;
    out->outputBytes = outputBytes;
    out->scratchBytes = mode >= 2 ? 2 * ((symbols + 1) & ~1u) + ((instructions + 1) & ~1u) : 0;
    return TRUE;
}

/* Exact first-fit two-allocation preflight, using the same 4-byte alignment
 * and split threshold as AllocInternal. Feed free blocks in heap order.
 * Do not invoke an intervening allocator before the real decode. */
struct AtlasGraphicsHeapProbe
{
    u32 first, second, header;
    bool8 firstFits, secondFits;
};

static inline bool8 AtlasGraphics_HeapBegin(struct AtlasGraphicsHeapProbe *p,
                                          u32 first, u32 second, u32 header)
{
    if (!p) return FALSE;
    *p = (struct AtlasGraphicsHeapProbe){0};
    if (!first || !header || first > 0xFFFFFFFCu || second > 0xFFFFFFFCu || header > 0x7FFFFFFFu)
        return FALSE;
    p->first = (first + 3) & ~3u;
    p->second = (second + 3) & ~3u;
    p->header = header;
    return TRUE;
}

static inline void AtlasGraphics_HeapFreeBlock(struct AtlasGraphicsHeapProbe *p, u32 size)
{
    if (!p || !p->first) return;
    if (!p->firstFits && size >= p->first)
    {
        p->firstFits = TRUE;
        u32 remainder = size - p->first;
        if (remainder >= 2 * p->header && remainder - p->header >= p->second)
            p->secondFits = TRUE;
    }
    else if (size >= p->second)
        p->secondFits = TRUE;
}

static inline bool8 AtlasGraphics_HeapFits(const struct AtlasGraphicsHeapProbe *p)
{
    return p && p->firstFits && (!p->second || p->secondFits);
}

/* Tags and ranges are native allocator data, not an independent ledger.
 * A hit must be uniquely tagged, correctly sized, in bounds, backed by
 * allocated bitmap bits and disjoint from every other tagged sheet. */
static inline enum AtlasGraphicsStatus AtlasGraphics_Sheet(
    const u16 *tags, const u16 (*ranges)[2], unsigned count,
    const u8 *bitmap, unsigned reserved, u16 tag, unsigned expectedTiles,
    u16 *outStart)
{
    unsigned found = count;
    if (outStart) *outStart = ATLAS_GRAPHICS_TAG_NONE;
    if (!tags || !ranges || !bitmap || !outStart || !count ||
        tag == ATLAS_GRAPHICS_TAG_NONE || !expectedTiles ||
        expectedTiles > ATLAS_OBJ_TILES || reserved > ATLAS_OBJ_TILES)
        return ATLAS_GRAPHICS_INVALID;
    for (unsigned i = 0; i < count; i++)
    {
        if (tags[i] != tag) continue;
        if (found != count) return ATLAS_GRAPHICS_INVALID;
        found = i;
    }
    if (found == count) return ATLAS_GRAPHICS_MISSING;
    unsigned start = ranges[found][0], size = ranges[found][1];
    if (size != expectedTiles || start < reserved || start > ATLAS_OBJ_TILES - size)
        return ATLAS_GRAPHICS_INVALID;
    for (unsigned i = 0; i < count; i++)
    {
        if (i == found || tags[i] == ATLAS_GRAPHICS_TAG_NONE) continue;
        unsigned other = ranges[i][0], length = ranges[i][1];
        if (!length || length > ATLAS_OBJ_TILES || other > ATLAS_OBJ_TILES - length ||
            (other < start + size && start < other + length))
            return ATLAS_GRAPHICS_INVALID;
    }
    for (unsigned i = start; i < start + size; i++)
        if (!(bitmap[i / 8] & (1u << (i % 8)))) return ATLAS_GRAPHICS_INVALID;
    *outStart = start;
    return ATLAS_GRAPHICS_READY;
}

static inline enum AtlasGraphicsStatus AtlasGraphics_Palette(
    const u16 *tags, unsigned reserved, u16 tag, u8 *outPalette)
{
    unsigned found = ATLAS_OBJ_PALETTES;
    if (outPalette) *outPalette = 0xFF;
    if (!tags || !outPalette || reserved > ATLAS_OBJ_PALETTES || tag == ATLAS_GRAPHICS_TAG_NONE)
        return ATLAS_GRAPHICS_INVALID;
    for (unsigned i = reserved; i < ATLAS_OBJ_PALETTES; i++)
    {
        if (tags[i] != tag) continue;
        if (found != ATLAS_OBJ_PALETTES) return ATLAS_GRAPHICS_INVALID;
        found = i;
    }
    if (found == ATLAS_OBJ_PALETTES) return ATLAS_GRAPHICS_MISSING;
    *outPalette = found;
    return ATLAS_GRAPHICS_READY;
}

/* A receipt records which resources this transaction introduced. A cache
 * hit was borrowed; a failed spawn is not allowed to evict it. Native code
 * must still recheck the exact tag/range and all live sprite references. */
struct AtlasGraphicsReceipt
{
    u16 sheetTag, sheetStart, sheetTiles, paletteTag;
    u8 palette;
    bool8 newSheet, newPalette;
};

static inline bool8 AtlasGraphics_ReleaseSheet(const struct AtlasGraphicsReceipt *p,
                                              u16 tag, u16 start, u16 count)
{
    return p && p->newSheet && p->sheetTag != ATLAS_GRAPHICS_TAG_NONE &&
        p->sheetTag == tag && p->sheetStart == start && p->sheetTiles == count &&
        count != 0 && count <= ATLAS_OBJ_TILES && start <= ATLAS_OBJ_TILES - count;
}

static inline bool8 AtlasGraphics_ReleasePalette(const struct AtlasGraphicsReceipt *p,
                                                u16 tag, u8 index)
{
    return p && p->newPalette && p->paletteTag != ATLAS_GRAPHICS_TAG_NONE &&
        p->paletteTag == tag && p->palette == index && index < ATLAS_OBJ_PALETTES;
}

#endif
