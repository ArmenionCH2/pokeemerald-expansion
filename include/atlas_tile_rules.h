#ifndef GUARD_ATLAS_TILE_RULES_H
#define GUARD_ATLAS_TILE_RULES_H

#include "atlas_world.h"
#include "atlas_vegetation.h"
#include "atlas_cave.h"
#include "atlas_hydraulic_banks.h"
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
    ATLAS_CONTOUR, ATLAS_WATER_SURFACE, ATLAS_PORTAL, ATLAS_CAVE_ONLY, ATLAS_BOULDER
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
    if (AtlasVegetation_IsBoulder(entry) && AtlasWorld_Generation() >= 36) return ATLAS_BOULDER;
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

static inline u16 AtlasRules_Attributes(u16 entry)
{
    return (entry & 512 ? gAtlasNatureAttributes : gAtlasPrimaryAttributes)[entry & 511];
}

static inline struct AtlasTileRule AtlasRules_Inspect(u16 entry)
{
    extern const u16 gAtlasFlowFirst;
    unsigned index = entry & 511;
    const u16 *words = (entry & 512 ? gAtlasNatureMetatiles : gAtlasPrimaryMetatiles) + index * 8;
    u16 attr = AtlasRules_Attributes(entry);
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

/* Interior stamps use a different domain from outdoor terrain. Four legacy
 * pieces remain in the art bank but have no placement in the cave renderer. */
enum AtlasCaveRole {
    ATLAS_INTERIOR_INVALID, ATLAS_INTERIOR_FLOOR, ATLAS_INTERIOR_WALL,
    ATLAS_INTERIOR_FILL, ATLAS_INTERIOR_LADDER, ATLAS_INTERIOR_UNUSED
};

static inline unsigned AtlasRules_CaveRole(u16 entry)
{
    unsigned id = entry & 1023;
    if (id == ATLAS_CAVE_LADDER) return ATLAS_INTERIOR_LADDER;
    if (id >= ATLAS_CAVE_WALL_FIRST && id < ATLAS_CAVE_FLOOR_VARIANT) return ATLAS_INTERIOR_WALL;
    if ((id >= ATLAS_CAVE_FLOOR_VARIANT && id < ATLAS_CAVE_ROCK_VARIANT)
        || (id >= ATLAS_CAVE_FLOOR && id <= ATLAS_CAVE_GRAVEL)) return ATLAS_INTERIOR_FLOOR;
    if ((id >= ATLAS_CAVE_ROCK_VARIANT && id < ATLAS_CAVE_ROCK_VARIANT + 3)
        || id == ATLAS_CAVE_BOULDER || id == ATLAS_CAVE_RUBBLE) return ATLAS_INTERIOR_FILL;
    if (id >= ATLAS_CAVE_ROCK && id <= ATLAS_CAVE_RIM) return ATLAS_INTERIOR_UNUSED;
    return ATLAS_INTERIOR_INVALID;
}

/* Only fully enclosed rock may carry loose detail. The same selector
 * normalizes stale wall art after a neighbor changes. */
static inline u16 AtlasRules_CaveWall(u8 mask, u16 detail)
{
    if (mask == 255 && AtlasRules_CaveRole(detail) == ATLAS_INTERIOR_FILL)
        return detail & 1023;
    return ATLAS_CAVE_WALL_FIRST + gAtlasNatureMaskIndex[mask];
}

/* Nine packed final entries, row major. Local coordinates refer to the
 * center, excluding the camera apron. Refuse ambiguous repairs. */
static inline unsigned AtlasRules_CaveWindow(const u16 cells[9], s32 x, s32 y, u16 *replacement)
{
    static const u8 bits[9] = {128,1,16,8,0,2,64,4,32};
    unsigned center = AtlasRules_CaveRole(cells[4]);
    u8 mask = 0;
    *replacement = cells[4];
    for (unsigned i = 0; i < 9; i++)
    {
        unsigned role = AtlasRules_CaveRole(cells[i]);
        if (role == ATLAS_INTERIOR_INVALID || role == ATLAS_INTERIOR_UNUSED)
            return ATLAS_WRONG_DOMAIN;
        bool8 blocked = role != ATLAS_INTERIOR_FLOOR;
        if ((cells[i] & 0xFC00) != (PACK_ELEVATION(3) | PACK_COLLISION(blocked)))
            return ATLAS_BAD_FLAGS;
        bool8 exit = x == ATLAS_CAVE_ENTRY_X + 1 - (s32)(i % 3)
            && y == ATLAS_CAVE_ENTRY_Y - (s32)(i / 3);
        if (exit != (role == ATLAS_INTERIOR_LADDER)) return ATLAS_BAD_GROUP;
        if (blocked) mask |= bits[i];
    }
    if (center == ATLAS_INTERIOR_LADDER && (mask & 4)) return ATLAS_BAD_GROUP;
    if (center == ATLAS_INTERIOR_WALL || center == ATLAS_INTERIOR_FILL)
    {
        *replacement = (cells[4] & 0xFC00) | AtlasRules_CaveWall(mask, cells[4]);
        if (*replacement != cells[4]) return ATLAS_BAD_TRANSITION;
    }
    return ATLAS_TILE_OK;
}

/* A 5x5 final window is sufficient even when the center is a corner of
 * a 3x3 object. Never interpret a clipped viewport edge as empty ground. */
static inline unsigned AtlasRules_CheckWindow(const u16 window[25])
{
    static const u8 around[8] = {7, 13, 17, 11, 8, 18, 16, 6};
    unsigned id = window[12] & 1023;
    unsigned kind = AtlasRules_Placement(id);
    if (kind == ATLAS_UNASSIGNED || kind == ATLAS_CAVE_ONLY) return ATLAS_WRONG_DOMAIN;
    bool8 blocked = kind == ATLAS_CROWN || kind == ATLAS_WATER_SURFACE
        || kind == ATLAS_PORTAL || kind == ATLAS_BOULDER || AtlasTiles_IsCliff(id);
    if ((window[12] & 0xFC00) != (PACK_ELEVATION(3) | PACK_COLLISION(blocked)))
        return ATLAS_BAD_FLAGS;
    if (kind == ATLAS_PORTAL)
    {
        // AtlasWorld_TryCaveStep enters the portal directly north.
        unsigned south = AtlasRules_Placement(window[17]);
        if ((window[17] & 0xFC00) != PACK_ELEVATION(3)
            || south == ATLAS_UNASSIGNED || south == ATLAS_CAVE_ONLY
            || south == ATLAS_WATER_SURFACE || south == ATLAS_CROWN
            || south == ATLAS_PORTAL || AtlasTiles_IsCliff(window[17] & 1023))
            return ATLAS_BAD_GROUP;
    }
    if (kind == ATLAS_BOULDER)
    {
        // Physical role is one complete object, never a walkable stamp.
        for (unsigned i = 0; i < 8; i++)
            if (AtlasVegetation_IsBoulder(window[around[i]])) return ATLAS_BAD_GROUP;
    }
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

/* Reconstruct from original, relief-filtered proposals. A resolved root
 * cannot be substituted for an original proposal, even in the next row. */
static inline unsigned AtlasRules_Reed(u16 entry, const u16 column[3], u16 *replacement)
{
    *replacement = entry;
    if ((column[1] & 1023) != ATLAS_NATURE_MARSH_GRASS
        || (!AtlasVegetation_IsMarsh(entry) && (entry & 1023) != ATLAS_NATURE_GRASS_FIRST))
        return ATLAS_WRONG_DOMAIN;
    if ((entry & 0xFC00) != PACK_ELEVATION(3)) return ATLAS_BAD_FLAGS;
    for (unsigned i = 0; i < 3; i++)
    {
        if ((column[i] & 1023) == ATLAS_MARSH_ROOT) return ATLAS_WRONG_DOMAIN;
        if (AtlasVegetation_IsMarsh(column[i]) && (column[i] & 0xFC00) != PACK_ELEVATION(3))
            return ATLAS_BAD_FLAGS;
    }
    *replacement = AtlasVegetation_Marsh(column[1], column[0], column[2]);
    return *replacement == entry ? ATLAS_TILE_OK : ATLAS_BAD_GROUP;
}

/* Validate the whole stamp before suggesting any edits. Never create a
 * blocking tree in a walkable gap or replace another object's collision. */
static inline unsigned AtlasRules_Crown(const u16 entries[9], const u16 floors[9],
                                        const u16 halo[25], u16 replacement[9])
{
    u16 cells[9];
    for (unsigned i = 0; i < 9; i++) replacement[i] = entries[i];
    for (unsigned i = 0; i < 9; i++)
    {
        if (!AtlasVegetation_IsTree(entries[i]) || !AtlasVegetation_IsTree(floors[i]))
            return ATLAS_WRONG_DOMAIN;
        if ((entries[i] & 0xFC00) != (PACK_ELEVATION(3) | PACK_COLLISION(1))
            || (floors[i] & 0xFC00) != PACK_ELEVATION(3)) return ATLAS_BAD_FLAGS;
        cells[i] = halo[6 + (i / 3) * 5 + i % 3];
    }
    if (AtlasVegetation_CoastalFootprint53(cells)
        ? !(AtlasVegetation_Valid(floors,cells) && AtlasVegetation_CoastalHalo53(halo))
        : !AtlasVegetation_Valid(floors,cells)
            && !(AtlasVegetation_HillFootprint(floors,cells) && AtlasVegetation_HillHalo(halo)))
        return ATLAS_WRONG_DOMAIN;
    unsigned issue = ATLAS_TILE_OK;
    for (unsigned i = 0; i < 9; i++)
    {
        u16 expected = AtlasVegetation_Result(floors[i], TRUE);
        if (entries[i] != expected) issue = ATLAS_BAD_GROUP;
        replacement[i] = expected;
    }
    return issue;
}

/* Only base textures have an unambiguous material in the dry stencil.
 * Exclude stamps, protected pass details and temporary cave-mouth tags. */
static inline bool8 AtlasRules_BaseFloor(u16 id)
{
    return (id >= ATLAS_NATURE_GRASS_FIRST && id < ATLAS_NATURE_SNOW_FIRST + 4)
        || (id >= ATLAS_ROCK_FLOOR_FIRST && id < ATLAS_ROCK_FLOOR_FIRST + 4);
}

static inline unsigned AtlasRules_Dry(u16 entry, u16 floor, const u16 cells[9], u16 *replacement)
{
    u16 id = entry & 1023, base = floor & 1023;
    *replacement = entry;
    if (AtlasHydraulicBank_IsWall(floor,cells[4]))
    {
        // Hydraulic walls deliberately carry native collision in the raw
        // proposal. Never repair them into floor, boulder or water.
        if (id<ATLAS_ROCK_CLIFF_FIRST || id>=ATLAS_ROCK_CLIFF_FIRST+47)
            return ATLAS_WRONG_DOMAIN;
        if ((entry & 0xFC00)!=(floor & 0xFC00))
            return ATLAS_BAD_FLAGS;
        u16 expected=AtlasHydraulicBank_Render(floor,cells);
        if (entry==expected) return ATLAS_TILE_OK;
        *replacement=expected;
        return ATLAS_BAD_TRANSITION;
    }
    if ((cells[4] & 3) || !AtlasRules_BaseFloor(base)
        || (!AtlasRules_BaseFloor(id) && AtlasRules_Placement(id) != ATLAS_CONTOUR))
        return ATLAS_WRONG_DOMAIN;
    if ((floor & 0xFC00) != PACK_ELEVATION(3)) return ATLAS_BAD_FLAGS;
    if (!AtlasTiles_GroundEdge(base, cells[4])
        && !(((cells[4] >> 2) & 3) == ATLAS_GREEN
            && base >= ATLAS_NATURE_GRASS_FIRST && base < ATLAS_NATURE_GRASS_FIRST + 4))
        return ATLAS_WRONG_DOMAIN;

    u16 expected = AtlasTiles_Render(floor, cells);
    u16 target = expected & 1023;
    if (!AtlasRules_BaseFloor(target) && AtlasRules_Placement(target) != ATLAS_CONTOUR)
        return ATLAS_WRONG_DOMAIN;
    if ((entry & 0xFC00) != (expected & 0xFC00)
        || AtlasTiles_IsCliff(id) != AtlasTiles_IsCliff(target)) return ATLAS_BAD_FLAGS;
    if (entry == expected) return ATLAS_TILE_OK;
    if (AtlasRules_Inspect(entry).behavior != AtlasRules_Inspect(expected).behavior)
        return ATLAS_WRONG_DOMAIN;
    *replacement = expected;
    return ATLAS_BAD_TRANSITION;
}

/* A final water mask alone loses the bank material, waterform and any
 * suppressed ice/flow proposal. Use the original 3x3 Describe stencil and
 * center floor from the same generation. Do not infer these from artwork.
 * Only a stale graphic within the same native water behavior is repairable. */
static inline unsigned AtlasRules_Shore(u16 entry, u16 floor, const u16 cells[9], u16 *replacement)
{
    unsigned water = cells[4] & 3;
    unsigned id = floor & 1023;
    *replacement = entry;
    if (!water || AtlasRules_Placement(entry) != ATLAS_WATER_SURFACE)
        return ATLAS_WRONG_DOMAIN;
    if ((entry & 0xFC00) != (PACK_ELEVATION(3) | PACK_COLLISION(1))
        || (floor & 0xFC00) != (entry & 0xFC00)) return ATLAS_BAD_FLAGS;
    if (id != AtlasTiles_Water(255, 0, water)
        && !(water == ATLAS_RIVER && id >= ATLAS_FALL_FIRST && id <= ATLAS_RAPID_TILE)
        && !(water == ATLAS_LAKE && id == ATLAS_ICE_LAKE)
        && !(water == ATLAS_SEA && id == ATLAS_ICE_SEA)) return ATLAS_WRONG_DOMAIN;
    u16 expected = AtlasTiles_Render(floor, cells);
    if (entry == expected) return ATLAS_TILE_OK;
    if (AtlasRules_Inspect(entry).behavior != AtlasRules_Inspect(expected).behavior)
        return ATLAS_WRONG_DOMAIN;
    *replacement = expected;
    return ATLAS_BAD_BANK;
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

/* The caller supplies the final entry from a ready ring slot and validates
 * the footprint for a crown. Only replace art within the same surface role. */
static inline bool8 AtlasRules_CanRestore(u16 current, u16 ready)
{
    u16 flags = current & 0xFC00;
    if (current == ready || flags != (ready & 0xFC00))
        return FALSE;

    unsigned currentId = current & 1023, readyId = ready & 1023;
    unsigned currentRole = AtlasRules_Placement(current), readyRole = AtlasRules_Placement(ready);
    bool8 currentCliff = AtlasTiles_IsCliff(currentId), readyCliff = AtlasTiles_IsCliff(readyId);

    if (flags == (PACK_ELEVATION(3) | PACK_COLLISION(1)))
    {
        bool8 water = currentRole == ATLAS_WATER_SURFACE && readyRole == ATLAS_WATER_SURFACE
            && currentId >= ATLAS_NATURE_WATER_FIRST && readyId >= ATLAS_NATURE_WATER_FIRST;
        bool8 cliff = currentRole == ATLAS_CONTOUR && readyRole == ATLAS_CONTOUR
            && currentCliff && readyCliff;
        bool8 crown = currentRole == ATLAS_CROWN && readyRole == ATLAS_CROWN
            && AtlasVegetation_First(current) == AtlasVegetation_First(ready);
        if (!water && !cliff && !crown)
            return FALSE;
    }
    else if (flags == PACK_ELEVATION(3))
    {
        if ((!AtlasRules_BaseFloor(currentId) && !(currentRole == ATLAS_CONTOUR && !currentCliff))
            || (!AtlasRules_BaseFloor(readyId) && !(readyRole == ATLAS_CONTOUR && !readyCliff)))
            return FALSE;
    }
    else
    {
        return FALSE;
    }

    return AtlasRules_Attributes(current) == AtlasRules_Attributes(ready);
}
#endif
