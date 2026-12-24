#ifndef GUARD_ATLAS_TRANSPORT_H
#define GUARD_ATLAS_TRANSPORT_H

#include "atlas_transport_profile.h"

/* Pure transport policy: no actor ownership, willingness, save writes,
 * map loading or movement side effects. Use measured/verified environment
 * inputs where available. Profile dimensions and capacities may be
 * explicitly authored estimates, not measurements of native sprites. */
struct AtlasTransportBody
{
    u16 heightDm, widthDm, lengthDm, massHg;
};

enum AtlasTransportTerrainFlags
{
    ATLAS_TRANSPORT_VERIFIED = 1,
    ATLAS_TRANSPORT_DRY = 2,
    ATLAS_TRANSPORT_WATER_MEDIUM = 4,
    ATLAS_TRANSPORT_AIR = 8,
    ATLAS_TRANSPORT_KNOWN_DESTINATION = 16,
    ATLAS_TRANSPORT_TERRAIN_BLOCKED = 32,
    ATLAS_TRANSPORT_GRADE_KNOWN = 64,
};

/* Explicitly unbounded surrogate for a verified open axis/solid support
 * with no authored finite limit. Zero is unavailable, not infinity.
 * The physical policy must not treat an unresolved map entry as open. */
#define ATLAS_TRANSPORT_CLEARANCE_OPEN 65535u
#define ATLAS_TRANSPORT_SUPPORT_UNLIMITED 0xFFFFFFFFu

struct AtlasTransportTerrain
{
    u16 clearanceWidthDm, clearanceLengthDm, clearanceHeightDm, depthMeters;
    u32 supportHg;
    s8 grade; // signed native-relative grade ordinal, not degrees
    u8 flags;
};

enum AtlasTransportState
{
    ATLAS_TRANSPORT_BLOCKED,
    ATLAS_TRANSPORT_IMPRACTICAL,
    ATLAS_TRANSPORT_COMFORTABLE,
};

enum AtlasTransportReaction
{
    ATLAS_TRANSPORT_REACTION_STOP,
    ATLAS_TRANSPORT_REACTION_STRAIN,
    ATLAS_TRANSPORT_REACTION_READY,
};

enum AtlasTransportReason
{
    ATLAS_TRANSPORT_REASON_INVALID         = 1u << 0,
    ATLAS_TRANSPORT_REASON_UNVERIFIED      = 1u << 1,
    ATLAS_TRANSPORT_REASON_CAPABILITY      = 1u << 2,
    ATLAS_TRANSPORT_REASON_OVERLOAD        = 1u << 3,
    ATLAS_TRANSPORT_REASON_CLEARANCE       = 1u << 4,
    ATLAS_TRANSPORT_REASON_INCLINE         = 1u << 5,
    ATLAS_TRANSPORT_REASON_SUPPORT         = 1u << 6,
    ATLAS_TRANSPORT_REASON_DEPTH           = 1u << 7,
    ATLAS_TRANSPORT_REASON_DOMAIN          = 1u << 8,
    ATLAS_TRANSPORT_REASON_DESTINATION     = 1u << 9,
    ATLAS_TRANSPORT_REASON_LOAD_MARGIN     = 1u << 10,
    ATLAS_TRANSPORT_REASON_SPACE_MARGIN    = 1u << 11,
    ATLAS_TRANSPORT_REASON_INCLINE_MARGIN  = 1u << 12,
    ATLAS_TRANSPORT_REASON_DEPTH_MARGIN    = 1u << 13,
    ATLAS_TRANSPORT_REASON_SUPPORT_MARGIN  = 1u << 14,
    ATLAS_TRANSPORT_REASON_BLOCKED_TERRAIN = 1u << 15,
};

struct AtlasTransportResult
{
    u16 reasons;
    u8 state, reaction;
    u8 pace; // 0 unavailable/spatial; 1..5 increasing local pace
};

/* Requires one nonzero, physically meaningful profile. Zero carry modes
 * and zero capacity are valid for self-moving noncarriers. */
bool8 AtlasTransport_ProfileValid(const struct AtlasTransportProfile *profile);

/* Rider-inclusive feasibility: requested modality must appear in
 * carryModes, rider and carrier envelope must fit, rider's load must
 * respect capacity, and all terrain requirements must hold. */
struct AtlasTransportResult AtlasTransport_Evaluate(
    const struct AtlasTransportBody *rider,
    const struct AtlasTransportProfile *carrier,
    const struct AtlasTransportTerrain *terrain,
    unsigned ability);

/* Same physics, without passenger load. Self locomotion does not imply
 * passenger carrying, relationship, permission or live native support. */
struct AtlasTransportResult AtlasTransport_EvaluateSelf(
    const struct AtlasTransportProfile *body,
    const struct AtlasTransportTerrain *terrain,
    unsigned ability);

#endif
