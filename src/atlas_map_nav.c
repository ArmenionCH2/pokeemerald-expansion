#include "global.h"
#include "atlas_world.h"
#include "atlas_cave.h"
#include "atlas_map_nav.h"

static s32 WrapX(s32 x)
{
    if ((u32)x >= ATLAS_WORLD_WIDTH)
    {
        x %= ATLAS_WORLD_WIDTH;
        if (x < 0) x += ATLAS_WORLD_WIDTH;
    }
    return x;
}

static bool8 LatitudeValid(s32 y)
{
    return y >= -ATLAS_WORLD_HALF_HEIGHT && y < ATLAS_WORLD_HALF_HEIGHT;
}

static bool8 Normalize(const struct AtlasMapPin *point, struct AtlasMapPin *out)
{
    if (point == NULL || point->layer > ATLAS_DISCOVERY_CAVE) return FALSE;
    *out = *point;
    if (point->layer == ATLAS_DISCOVERY_CAVE)
    {
        if ((u32)point->x >= ATLAS_CHUNK_SIZE || (u32)point->y >= ATLAS_CHUNK_SIZE
         || !LatitudeValid(point->caveY)) return FALSE;
        out->caveX = WrapX(point->caveX);
    }
    else
    {
        if (!LatitudeValid(point->y)) return FALSE;
        out->x = WrapX(point->x);
        out->caveX = out->caveY = 0;
    }
    return TRUE;
}

static bool8 SamePoint(const struct AtlasMapPin *a, const struct AtlasMapPin *b)
{
    return a->layer == b->layer && a->x == b->x && a->y == b->y
        && a->caveX == b->caveX && a->caveY == b->caveY;
}

bool8 AtlasMapNav_Get(const struct AtlasSaveState *state, u8 slot, struct AtlasMapPin *out)
{
    return state != NULL && out != NULL && slot < ATLAS_MAP_PIN_COUNT
        && AtlasState_GetPin(state, slot, out);
}

s8 AtlasMapNav_Find(const struct AtlasSaveState *state, const struct AtlasMapPin *point)
{
    struct AtlasMapPin query, pin;
    if (state == NULL || !Normalize(point, &query)) return -1;
    for (u8 slot = 0; slot < ATLAS_MAP_PIN_COUNT; slot++)
        if (AtlasMapNav_Get(state, slot, &pin) && SamePoint(&query, &pin))
            return (s8)slot;
    return -1;
}

s8 AtlasMapNav_Add(struct AtlasSaveState *state, const struct AtlasMapPin *point)
{
    struct AtlasMapPin query, pin;
    if (state == NULL || !Normalize(point, &query)) return -1;
    s8 existing = AtlasMapNav_Find(state, &query);
    if (existing >= 0) return existing;
    for (u8 slot = 0; slot < ATLAS_MAP_PIN_COUNT; slot++)
        if (!AtlasMapNav_Get(state, slot, &pin))
            return AtlasState_SetPin(state, slot, &query) ? (s8)slot : -1;
    return -1;
}

bool8 AtlasMapNav_Delete(struct AtlasSaveState *state, u8 slot)
{
    struct AtlasMapPin pin;
    return AtlasMapNav_Get(state, slot, &pin) && AtlasState_ClearPin(state, slot);
}

u8 AtlasMapNav_Selected(const struct AtlasSaveState *state)
{
    if (state == NULL) return ATLAS_PIN_NONE;
    struct AtlasMapPin pin;
    u8 slot = AtlasState_GetDestination(state);
    return AtlasMapNav_Get(state, slot, &pin) ? slot : ATLAS_PIN_NONE;
}

bool8 AtlasMapNav_Select(struct AtlasSaveState *state, u8 slot)
{
    struct AtlasMapPin pin;
    return state != NULL
        && (slot == ATLAS_PIN_NONE || AtlasMapNav_Get(state, slot, &pin))
        && AtlasState_SetDestination(state, slot);
}

static s32 LongitudeDelta(s32 from, s32 to)
{
    // Both values are canonical, so the subtraction fits signed 32 bits.
    s32 dx = to - from;
    if (dx > ATLAS_WORLD_WIDTH / 2) dx -= ATLAS_WORLD_WIDTH;
    if (dx < -ATLAS_WORLD_WIDTH / 2) dx += ATLAS_WORLD_WIDTH;
    return dx;
}

static u32 Abs(s32 n)
{
    // Deltas are bounded by the world's extent, never INT_MIN.
    return n < 0 ? (u32)-n : (u32)n;
}

u32 AtlasMapNav_LinearDistance(s32 dx, s32 dy)
{
    // Maximum squared extent is ~8e14, beyond 32 bits. Integer restoring
    // square root is bounded, avoids floating point and cannot overflow.
    u64 x = Abs(dx), y = Abs(dy);
    u64 n = x*x + y*y, bit = (u64)1 << 50, result = 0;
    while (bit > n) bit >>= 2;
    while (bit != 0)
    {
        if (n >= result + bit)
        {
            n -= result + bit;
            result = (result >> 1) + bit;
        }
        else result >>= 1;
        bit >>= 2;
    }
    return (u32)result;
}

static u8 Bearing(s32 dx, s32 dy)
{
    u32 ax = Abs(dx), ay = Abs(dy);
    if (ax == 0 && ay == 0) return ATLAS_MAP_BEARING_HERE;
    // Approximate tan(22.5 degrees) by 53/128. Maximum wrapped
    // longitude or latitude delta * 128 fits u32 on this world.
    if (ax * 128 <= ay * 53)
        return dy < 0 ? ATLAS_MAP_BEARING_N : ATLAS_MAP_BEARING_S;
    if (ay * 128 <= ax * 53)
        return dx < 0 ? ATLAS_MAP_BEARING_W : ATLAS_MAP_BEARING_E;
    if (dx < 0) return dy < 0 ? ATLAS_MAP_BEARING_NW : ATLAS_MAP_BEARING_SW;
    return dy < 0 ? ATLAS_MAP_BEARING_NE : ATLAS_MAP_BEARING_SE;
}

// The exit on the map is an occupied approach, not the wall/ladder tile north of it.
static bool8 OutsideOccupiedCave(const struct AtlasMapPin *from, const struct AtlasMapPin *to)
{
    return from->layer == ATLAS_DISCOVERY_CAVE && (to->layer != ATLAS_DISCOVERY_CAVE
        || to->caveX != from->caveX || to->caveY != from->caveY);
}

static bool8 KnownExit(const struct AtlasSaveState *state, const struct AtlasMapPin *from)
{
    return AtlasState_Query(state, ATLAS_DISCOVERY_CAVE, ATLAS_CAVE_ENTRY_X,
        ATLAS_CAVE_ENTRY_Y, from->caveX, from->caveY) == ATLAS_DISCOVERY_EXACT;
}

bool8 AtlasMapNav_Guide(const struct AtlasSaveState *state, const struct AtlasMapPin *current,
                         struct AtlasMapGuide *out)
{
    struct AtlasMapPin from, to;
    if (out == NULL) return FALSE;
    *out = (struct AtlasMapGuide){ .bearing = ATLAS_MAP_BEARING_NONE };
    if (!Normalize(current, &from) || !AtlasMapNav_Get(state, AtlasMapNav_Selected(state), &to))
        return FALSE;
    if (OutsideOccupiedCave(&from, &to))
    {
        if (!KnownExit(state, &from))
        {
            out->status = to.layer == ATLAS_DISCOVERY_CAVE
                        ? ATLAS_MAP_GUIDE_OTHER_CAVE : ATLAS_MAP_GUIDE_OTHER_LAYER;
            return TRUE;
        }
        out->status = ATLAS_MAP_GUIDE_RETURN;
        out->dx = ATLAS_CAVE_ENTRY_X - from.x;
        out->dy = ATLAS_CAVE_ENTRY_Y - from.y;
    }
    else if (from.layer != to.layer)
    {
        if (from.layer == ATLAS_DISCOVERY_SURFACE && to.layer == ATLAS_DISCOVERY_CAVE)
        {
            out->status = ATLAS_MAP_GUIDE_ENTRANCE;
            out->dx = LongitudeDelta(from.x, to.caveX);
            out->dy = to.caveY - from.y;
        }
        else
        {
            out->status = ATLAS_MAP_GUIDE_OTHER_LAYER;
            return TRUE;
        }
    }
    else if (from.layer == ATLAS_DISCOVERY_CAVE)
    {
        out->dx = to.x - from.x;
        out->dy = to.y - from.y;
    }
    else
    {
        out->dx = LongitudeDelta(from.x, to.x);
        out->dy = to.y - from.y;
    }
    out->distance = AtlasMapNav_LinearDistance(out->dx, out->dy);
    out->bearing = Bearing(out->dx, out->dy);
    return TRUE;
}

// Only emit on selection, a requested glance, layer change or exact arrival.
// Moving invalidates a previously displayed distance snapshot. A stable
// position does not continually allocate or refresh a notification.
u8 AtlasMapNav_UpdateCue(const struct AtlasSaveState *state, const struct AtlasMapPin *current,
                        bool8 requested, struct AtlasMapCueTracker *tracker,
                        struct AtlasMapGuide *guide)
{
    struct AtlasMapPin from, to;
    if (!tracker || !guide) return ATLAS_MAP_CUE_NONE;
    u8 slot = state ? AtlasState_GetDestination(state) : ATLAS_PIN_NONE;
    if (slot == ATLAS_PIN_NONE || !Normalize(current, &from) || !AtlasMapNav_Get(state, slot, &to))
    {
        bool8 wasValid = tracker->valid;
        tracker->valid = FALSE;
        return wasValid ? ATLAS_MAP_CUE_CLEAR : ATLAS_MAP_CUE_NONE;
    }
    bool8 changed = !tracker->valid || slot != tracker->slot || !SamePoint(&to, &tracker->target);
    bool8 moved = changed || !SamePoint(&from, &tracker->position);
    bool8 layerChanged = tracker->valid && (from.layer != tracker->position.layer
        || from.caveX != tracker->position.caveX || from.caveY != tracker->position.caveY);
    if (!requested && !moved) return ATLAS_MAP_CUE_NONE;
    bool8 direct = SamePoint(&from, &to);
    bool8 entrance = from.layer == ATLAS_DISCOVERY_SURFACE && to.layer == ATLAS_DISCOVERY_CAVE
                  && from.x == to.caveX && from.y == to.caveY;
    // Only the exact approach needs a journal lookup on ordinary movement.
    bool8 atExit = from.x == ATLAS_CAVE_ENTRY_X && from.y == ATLAS_CAVE_ENTRY_Y
                && OutsideOccupiedCave(&from, &to) && KnownExit(state, &from);
    bool8 atPoint = direct || entrance || atExit;
    bool8 arrived = atPoint && (changed || !tracker->atPoint);
    tracker->position = from;
    tracker->target = to;
    tracker->slot = slot;
    tracker->valid = TRUE;
    tracker->atPoint = atPoint;
    if (changed || requested || arrived || layerChanged)
    {
        if (!AtlasMapNav_Guide(state, &from, guide)) return ATLAS_MAP_CUE_CLEAR;
        // An entrance or return approach is a leg, not the selected destination.
        return direct ? ATLAS_MAP_CUE_ARRIVAL : ATLAS_MAP_CUE_SNAPSHOT;
    }
    return moved ? ATLAS_MAP_CUE_MOVED : ATLAS_MAP_CUE_NONE;
}
