#ifndef GUARD_ATLAS_MAP_NAV_H
#define GUARD_ATLAS_MAP_NAV_H

#include "atlas_state.h"

enum AtlasMapBearing
{
    ATLAS_MAP_BEARING_N, ATLAS_MAP_BEARING_NE, ATLAS_MAP_BEARING_E,
    ATLAS_MAP_BEARING_SE, ATLAS_MAP_BEARING_S, ATLAS_MAP_BEARING_SW,
    ATLAS_MAP_BEARING_W, ATLAS_MAP_BEARING_NW,
    ATLAS_MAP_BEARING_HERE, ATLAS_MAP_BEARING_NONE
};

enum AtlasMapGuideStatus
{
    // Bearing and straight-line distance to a pin in the current layer/cave.
    ATLAS_MAP_GUIDE_DIRECT,
    // From the surface, bearing to the selected cave's entrance anchor only.
    ATLAS_MAP_GUIDE_ENTRANCE,
    // No usable bearing until the player changes layer or leaves this cave.
    ATLAS_MAP_GUIDE_OTHER_LAYER, ATLAS_MAP_GUIDE_OTHER_CAVE,
    // First leg only: the occupied cave's exactly remembered exit approach.
    ATLAS_MAP_GUIDE_RETURN
};

struct AtlasMapGuide
{
    s32 dx, dy; // east and south, respectively, in logical map tiles
    u32 distance; // floored Euclidean distance, NOT a walkable route length
    u8 bearing, status;
};

// x/y are world tiles except in a cave (0..19 local); caveX/caveY identify
// the cave's world anchor. Longitude wraps; latitude must be in bounds.
// Add returns an existing identical pin, a new free slot, or -1 on refusal.
// It never evicts another pin or silently changes the selected destination.
s8 AtlasMapNav_Find(const struct AtlasSaveState *state, const struct AtlasMapPin *point);
s8 AtlasMapNav_Add(struct AtlasSaveState *state, const struct AtlasMapPin *point);
bool8 AtlasMapNav_Get(const struct AtlasSaveState *state, u8 slot, struct AtlasMapPin *out);
bool8 AtlasMapNav_Delete(struct AtlasSaveState *state, u8 slot);
u8 AtlasMapNav_Selected(const struct AtlasSaveState *state);
bool8 AtlasMapNav_Select(struct AtlasSaveState *state, u8 slot);

// Floored Euclidean distance for canonical bounded logical-map deltas.
// Callers wrap longitude before passing a world delta. Not a route length.
u32 AtlasMapNav_LinearDistance(s32 dx, s32 dy);

// Bearings use pin coordinates or an exact, already-read cave journal record.
// No generated terrain reads, discovery writes,
// pathfinding, teleportation or promise of traversability.
bool8 AtlasMapNav_Guide(const struct AtlasSaveState *state, const struct AtlasMapPin *current,
                         struct AtlasMapGuide *out);

// Transient opt-in field guidance. A position is an already occupied tile,
// not a movement claim. The cache is never saved or used to reveal terrain.
enum AtlasMapCueEvent
{
    ATLAS_MAP_CUE_NONE, ATLAS_MAP_CUE_MOVED, ATLAS_MAP_CUE_CLEAR,
    ATLAS_MAP_CUE_SNAPSHOT, ATLAS_MAP_CUE_ARRIVAL
};
struct AtlasMapCueTracker
{
    struct AtlasMapPin position, target;
    u8 slot;
    bool8 valid, atPoint;
};
u8 AtlasMapNav_UpdateCue(const struct AtlasSaveState *state, const struct AtlasMapPin *current,
                        bool8 requested, struct AtlasMapCueTracker *tracker,
                        struct AtlasMapGuide *guide);

#endif
