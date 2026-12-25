#ifndef GUARD_ATLAS_CLIMB_H
#define GUARD_ATLAS_CLIMB_H
#include "atlas_slope.h"
#include "constants/metatile_labels.h"

// Signed grade for a single cardinal player step, after engine collision.
s8 AtlasStream_Grade(const u16 *map, s32 x, s32 y, s32 nextX, s32 nextY);

static inline bool8 AtlasClimb_DuneTier(u16 semantic)
{
    unsigned tier = (semantic >> 4) & 7;
    return tier == 4 || tier == 5;
}

static inline bool8 AtlasClimb_DuneStep(u16 a, u16 b)
{
    // Dunes have independent trough/crest roles, not cliff terrace numbers.
    return (AtlasClimb_DuneTier(a) || AtlasClimb_DuneTier(b))
        && AtlasWorld_Generation() >= 36;
}

static inline bool8 AtlasClimb_DuneCell(u16 entry, u16 semantic)
{
    unsigned id = entry & 1023;
    return AtlasClimb_DuneTier(semantic) && !(semantic & 3)
        && ((semantic >> 2) & 3) == 1
        && (entry & 0xFC00) == PACK_ELEVATION(3)
        && ((id >= ATLAS_NATURE_SAND_FIRST && id < ATLAS_NATURE_SAND_FIRST + 4)
         || (id >= ATLAS_DUNE_EDGE_FIRST && id < ATLAS_DUNE_EDGE_FIRST + ATLAS_DUNE_EDGE_COUNT));
}

// Mixed-material notch IDs are scattered across the primary catalogue.
// Consult the exact generated owner table, not a loose range of tile IDs.
static inline bool8 AtlasClimb_PairNotch(unsigned id, unsigned pair)
{
    const u8 *roles = gAtlasPairNotch + pair * ATLAS_GROUND_NOTCH_COUNT;
    // Compiler assigns ascending free slots to each pair. Aliases are
    // interior repetitions, so the first/last entries bound all roles.
    if (id < roles[0] || id > roles[ATLAS_GROUND_NOTCH_COUNT - 1]) return FALSE;
    for (unsigned i = 0; i < ATLAS_GROUND_NOTCH_COUNT; ++i)
        if (roles[i] == id)
            return TRUE;
    return FALSE;
}

static inline bool8 AtlasClimb_OrdinaryCell(u16 entry, u16 semantic)
{
    // Exact passable native base floors or their owning ground-border art.
    // No cliffs, portals, water, cover objects or special relief are added.
    if ((entry & 0xFC00) != PACK_ELEVATION(3) || (semantic & 3)
        || (semantic & 0x70) > 0x30) return FALSE;
    unsigned id = entry & 1023, material = (semantic >> 2) & 3;
    if (AtlasSlope_Material(id) == material) return TRUE;
    // Lowland vegetation is a passable floor covering, not a height
    // boundary. Gen54 makes ordinary green four-height grades independent
    // of these exact native cover IDs; older saved worlds retain their
    // historical decorative-floor behavior.
    if (AtlasWorld_Generation()>=54 && material==0 && !(semantic&0xF0)
        && (semantic>>8)>=121 && (semantic>>8)<156
        && (id==METATILE_General_TallGrass
            || (id>=ATLAS_UNDERGROWTH_FIRST && id<ATLAS_UNDERGROWTH_FIRST+ATLAS_UNDERGROWTH_COUNT)
            || (id>=ATLAS_NATURE_FLOWER_FIRST && id<ATLAS_NATURE_FLOWER_FIRST+ATLAS_NATURE_FLOWER_COUNT)
            || (id>=ATLAS_WARM_FLOWER_FIRST && id<ATLAS_WARM_FLOWER_FIRST+ATLAS_WARM_FLOWER_COUNT)))
        return TRUE;
    // New raised grass shoulders support their existing low cover without
    // losing the real reciprocal walking grade. Exact native floor roles
    // only; actors, trees, cliffs and mixed material keep the old domain.
    if (AtlasWorld_Generation()>=49 && material==0 && (semantic>>8)>164
        && ((semantic&0xF0)==0x10 || (semantic&0xF0)==0x20)
        && (id==METATILE_General_TallGrass
            || (id>=ATLAS_UNDERGROWTH_FIRST && id<ATLAS_UNDERGROWTH_FIRST+ATLAS_UNDERGROWTH_COUNT)))
        return TRUE;
    switch (material)
    {
    case 1: return AtlasTiles_IsSandBorder(id);
    case 2:
        return AtlasTiles_IsMaterialBorder(id, FALSE)
            || (id >= ATLAS_ROCK_SAND_EDGE_FIRST && id < ATLAS_ROCK_SAND_EDGE_FIRST + 15)
            || (id >= ATLAS_ROCK_SNOW_EDGE_FIRST && id < ATLAS_ROCK_SNOW_EDGE_FIRST + 15)
            || AtlasClimb_PairNotch(id, 0) || AtlasClimb_PairNotch(id, 1);
    case 3:
        return AtlasTiles_IsMaterialBorder(id, TRUE)
            || (id >= ATLAS_SNOW_SAND_EDGE_FIRST && id < ATLAS_SNOW_SAND_EDGE_FIRST + 15)
            || AtlasClimb_PairNotch(id, 2);
    default: return FALSE;
    }
}

static inline bool8 AtlasClimb_FloorPair(u16 from, u16 to, u16 a, u16 b)
{
    if (((from | to) & 0xC00) || ((a | b) & 3)) return FALSE;
    unsigned material = AtlasSlope_Material(from & 1023);
    if (material < 4 && AtlasSlope_Material(to & 1023) == material
        && ((a >> 2) & 3) == material && ((b >> 2) & 3) == material)
        return TRUE;
    // Generation36: material edges no longer erase an otherwise valid
    // ordinary slope, but keep the old terrace/pass and grade arithmetic.
    return AtlasWorld_Generation() >= 36
        && AtlasClimb_OrdinaryCell(from, a) && AtlasClimb_OrdinaryCell(to, b);
}

static inline s8 AtlasClimb_Grade(u16 from, u16 to, u16 a, u16 b, int dy)
{
    if (AtlasClimb_DuneStep(a, b))
    {
        if (!AtlasClimb_DuneCell(from, a) || !AtlasClimb_DuneCell(to, b))
            return 0;
        // Read the actual full 8-bit sampled ground height. The crest tier
        // only selects the ridge artwork; it is not a numeric elevation.
        return (b >> 8) > (a >> 8) ? 1 : (b >> 8) < (a >> 8) ? -1 : 0;
    }
    if (!AtlasClimb_FloorPair(from, to, a, b)) return 0;

    int low = (a >> 4) & 7, high = (b >> 4) & 7;
    if (low == high)
        return (b >> 10) > (a >> 10) ? 1 : (b >> 10) < (a >> 10) ? -1 : 0;
    // Match the southern lowland ramps and pass openings used by the art.
    if ((a | b) & 0x80) return high > low ? 1 : -1;
    if (dy == -1 && low == 0 && high == 1 && (b >> 8) <= 164) return 1;
    if (dy == 1 && low == 1 && high == 0 && (a >> 8) <= 164) return -1;
    return 0;
}

// Distinguish a verified level dune step from unsupported native artwork.
// Share the player grade's domain with the read-only transport classifier.
static inline bool8 AtlasClimb_GradeKnown(u16 from, u16 to, u16 a, u16 b, s8 grade)
{
    if (AtlasClimb_DuneStep(a, b))
        return AtlasClimb_DuneCell(from, a) && AtlasClimb_DuneCell(to, b);
    return AtlasClimb_FloorPair(from, to, a, b) && (grade || !((a ^ b) & 0x70));
}

// Move 16 pixels over 27 motion ticks. Start and finish on a moving
// tick and spread the pauses across both halves of the stride.
static inline bool8 AtlasClimb_Advance(unsigned tick)
{
    static const u8 advance[] = {
        1,0,1,0,1,1,0,1,0,
        1,1,0,1,0,1,0,1,1,
        0,1,0,1,1,0,1,0,1,
    };
    return tick < sizeof(advance) && advance[tick];
}

// Pixel displacement relative to the walking sprite, indexed by distance
// travelled. Plant the foot before lifting and settle on the last pixel.
static inline s8 AtlasClimb_Offset(int grade, unsigned distance)
{
    static const s8 rise[17] = {0,0,1,1,0,-1,-2,-3,-4,-4,-4,-3,-2,-1,-1,0,0};
    static const s8 fall[17] = {0,0,-1,-1,-1,0,0,1,2,3,3,2,1,0,-1,0,0};
    if (!grade || distance >= 16) return 0;
    return grade > 0 ? rise[distance] : fall[distance];
}
#endif
