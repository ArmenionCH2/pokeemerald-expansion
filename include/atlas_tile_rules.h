#ifndef GUARD_ATLAS_TILE_RULES_H
#define GUARD_ATLAS_TILE_RULES_H

#include "atlas_world.h"
#include "atlas_vegetation.h"
#include "atlas_cave.h"
#include "constants/metatile_labels.h"
#include "constants/metatile_behaviors.h"

/* Inputs are masks in N E S W NE SE SW NW order. A dry boundary has one
 * owner. The other side keeps its floor. Water is omitted here because its
 * own renderer owns the bank. Preserve cardinal priority at junctions. */
enum AtlasSurface { ATLAS_GREEN, ATLAS_SAND, ATLAS_ROCK, ATLAS_SNOW, ATLAS_NO_EDGE };

static inline unsigned AtlasRules_Border(unsigned center, u8 green, u8 sand, u8 rock, u8 snow)
{
    if (center == ATLAS_GREEN || center > ATLAS_SNOW) return ATLAS_NO_EDGE;
    if (!(green & 15))
    {
        if (center == ATLAS_ROCK)
        {
            if ((sand & 15) || (!(snow & 15) && !green && sand)) return ATLAS_SAND;
            if ((snow & 15) || (!green && snow)) return ATLAS_SNOW;
        }
        if (center == ATLAS_SNOW && !(rock & 15) && ((sand & 15) || (!green && sand)))
            return ATLAS_SAND;
    }
    return green ? ATLAS_GREEN : ATLAS_NO_EDGE;
}

/* Audit final Atlas entries, never raw Emerald IDs or ring proposals.
 * Metadata is read on demand. No RAM catalogue or per-frame scan. */
enum AtlasPlacement {
    ATLAS_UNASSIGNED, ATLAS_SINGLE, ATLAS_CROWN, ATLAS_REED, ATLAS_ROOT,
    ATLAS_CONTOUR, ATLAS_WATER_SURFACE, ATLAS_PORTAL, ATLAS_CAVE_ONLY
};
enum AtlasAnimation {
    ATLAS_ANIM_FLOWER = 1, ATLAS_ANIM_WATER = 2, ATLAS_ANIM_SAND_BANK = 4,
    ATLAS_ANIM_FALL = 8, ATLAS_ANIM_GREEN_BANK = 16, ATLAS_ANIM_FLOW = 32,
    ATLAS_ANIM_BLOOM = 64
};
struct AtlasTileRule {
    u8 placement, behavior, layer, animations;
    u8 foreground; // occupied upper BG quadrants, not opaque pixel count
    u8 maskPixels; // standing cover via BG priority after entry completes
};

static inline unsigned AtlasRules_Placement(u16 entry)
{
    unsigned id = entry & 1023;
    if (AtlasVegetation_IsTree(entry)) return ATLAS_CROWN;
    if (id == ATLAS_NATURE_MARSH_GRASS) return ATLAS_REED;
    if (id == ATLAS_MARSH_ROOT) return ATLAS_ROOT;
    if (id == ATLAS_CAVE_MOUTH) return ATLAS_PORTAL;
    if ((id >= ATLAS_CAVE_WALL_FIRST && id < ATLAS_CAVE_ROCK_VARIANT + 3)
        || (id >= ATLAS_CAVE_LADDER && id <= ATLAS_CAVE_GRAVEL)) return ATLAS_CAVE_ONLY;
    if ((id >= ATLAS_NATURE_WATER_FIRST && id < ATLAS_NATURE_WATER_FIRST + ATLAS_NATURE_WATER_COUNT)
        || (id >= ATLAS_FALL_FIRST && id < ATLAS_SNOW_SAND_EDGE_FIRST)
        || id == ATLAS_ICE_LAKE || id == ATLAS_ICE_SEA) return ATLAS_WATER_SURFACE;
    if (id == METATILE_General_TallGrass
        || (id >= ATLAS_NATURE_GRASS_FIRST && id < ATLAS_NATURE_MARSH_GRASS)
        || (id >= ATLAS_ROCK_FLOOR_FIRST && id < ATLAS_DUNE_EDGE_FIRST)
        || (id >= ATLAS_UNDERGROWTH_FIRST && id < ATLAS_ICE_LAKE)
        || id >= ATLAS_NATURE_PASS_FIRST) return ATLAS_SINGLE;
    // Remaining slots include scattered pair notches. Never admit spare art.
    if (id < 2 || id == 255 || id == 287) return ATLAS_UNASSIGNED;
    return ATLAS_CONTOUR;
}

static inline struct AtlasTileRule AtlasRules_Inspect(u16 entry)
{
    extern const u16 gAtlasFlowFirst;
    unsigned index = entry & 511;
    const u16 *words = (entry & 512 ? gAtlasNatureMetatiles : gAtlasPrimaryMetatiles) + index * 8;
    u16 attr = (entry & 512 ? gAtlasNatureAttributes : gAtlasPrimaryAttributes)[index];
    struct AtlasTileRule rule = {AtlasRules_Placement(entry), attr & 255, attr >> 12, 0, 0, 0};
    if (rule.behavior == MB_ATLAS_REEDS) rule.maskPixels = 8;
    // Match the graphics destinations of TilesetAnim_AtlasGeneral, including
    // overlays. Flip flags and palettes are not part of the graphic index.
    for (unsigned i = 0; i < 8; i++)
    {
        unsigned n = words[i] & 1023;
        if (i >= 4 && rule.layer != 1 && n) rule.foreground |= 1 << (i - 4);
        if (n >= 508 && n < 512) rule.animations |= ATLAS_ANIM_FLOWER;
        if (n >= 432 && n < 462) rule.animations |= ATLAS_ANIM_WATER;
        if (n >= 464 && n < 474) rule.animations |= ATLAS_ANIM_SAND_BANK;
        if (n >= 496 && n < 502) rule.animations |= ATLAS_ANIM_FALL;
        if (n >= 480 && n < 490) rule.animations |= ATLAS_ANIM_GREEN_BANK;
        if (n >= gAtlasFlowFirst && n < gAtlasFlowFirst + 16u) rule.animations |= ATLAS_ANIM_FLOW;
        if (n >= ATLAS_BLOOM_TILE_FIRST && n < ATLAS_BLOOM_TILE_FIRST + 8) rule.animations |= ATLAS_ANIM_BLOOM;
    }
    return rule;
}

enum AtlasTileIssue {
    ATLAS_TILE_OK, ATLAS_WRONG_DOMAIN, ATLAS_BAD_GROUP, ATLAS_BAD_BANK,
    ATLAS_BAD_FLAGS, ATLAS_BAD_TRANSITION
};

/* A 5x5 final window is sufficient even when the center is a corner of
 * a 3x3 object. Never interpret a clipped viewport edge as empty ground. */
static inline unsigned AtlasRules_CheckWindow(const u16 window[25])
{
    static const u8 around[8] = {7, 13, 17, 11, 8, 18, 16, 6};
    unsigned id = window[12] & 1023;
    unsigned kind = AtlasRules_Placement(id);
    if (kind == ATLAS_UNASSIGNED || kind == ATLAS_CAVE_ONLY) return ATLAS_WRONG_DOMAIN;
    bool8 blocked = kind == ATLAS_CROWN || kind == ATLAS_WATER_SURFACE
        || kind == ATLAS_PORTAL || AtlasTiles_IsCliff(id);
    if ((window[12] & 0xFC00) != (PACK_ELEVATION(3) | PACK_COLLISION(blocked)))
        return ATLAS_BAD_FLAGS;
    if (kind == ATLAS_CROWN)
    {
        unsigned part = AtlasVegetation_Part(id), first = AtlasVegetation_First(id);
        unsigned origin = 12 - part % 3 - 5 * (part / 3);
        for (unsigned i = 0; i < 9; i++)
            if (window[origin + i % 3 + 5 * (i / 3)] != (PACK_ELEVATION(3) | PACK_COLLISION(1) | (first + i)))
                return ATLAS_BAD_GROUP;
    }
    if (kind == ATLAS_REED && !AtlasVegetation_IsMarsh(window[17])) return ATLAS_BAD_GROUP;
    if (kind == ATLAS_ROOT && ((window[7] & 1023) != ATLAS_NATURE_MARSH_GRASS
        || AtlasVegetation_IsMarsh(window[17]))) return ATLAS_BAD_GROUP;
    if (kind == ATLAS_WATER_SURFACE)
    {
        unsigned mask = 0;
        for (unsigned i = 0; i < 8; i++)
            if (AtlasRules_Placement(window[around[i]]) == ATLAS_WATER_SURFACE) mask |= 1u << i;
        if (id >= ATLAS_NATURE_WATER_FIRST)
        {
            if ((id - ATLAS_NATURE_WATER_FIRST) % 47 != gAtlasNatureMaskIndex[mask])
                return ATLAS_BAD_BANK;
        }
        else if (id >= ATLAS_RAPID_TILE + 1 && id < ATLAS_SNOW_SAND_EDGE_FIRST)
        {
            // Four materials with two straight banks each, then two
            // green inner corners. Three cascade phases share each shape.
            unsigned bank = (id - ATLAS_RAPID_TILE - 1) / 3;
            if (bank >= 8)
            {
                if (mask != (bank == 8 ? 0x3F : 0xCF)) return ATLAS_BAD_BANK;
            }
            else if ((bank & 1) ? (mask & 0xCF) != 0xCD : (mask & 0x3F) != 0x37)
                return ATLAS_BAD_BANK;
        }
        else if (mask != 255) return ATLAS_BAD_BANK;
    }
    return ATLAS_TILE_OK;
}

/* Optional second pass for world-backed windows. Use the direct oracle for
 * relief, bank material, cascade overlays, portal approach and mixed corners.
 * This may resample terrain. Keep it off the camera/streaming hot path. */
static inline unsigned AtlasRules_CheckWorld(const u16 window[25], s32 x, s32 y)
{
    unsigned issue = AtlasRules_CheckWindow(window);
    if (issue) return issue;
    return window[12] == AtlasTerrain_Tile(x, y) ? ATLAS_TILE_OK : ATLAS_BAD_TRANSITION;
}
#endif
