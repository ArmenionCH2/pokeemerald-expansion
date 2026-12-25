#ifndef GUARD_ATLAS_TRANSPORT_PROFILE_H
#define GUARD_ATLAS_TRANSPORT_PROFILE_H

/* Self mobility and passenger carrying are different capabilities.
 * These bits describe reviewed physical profiles, not unlocks, bond,
 * native movement capabilities, actor admission or actual ride ownership. */
enum AtlasTransportAbility
{
    ATLAS_TRANSPORT_GROUND = 1,
    ATLAS_TRANSPORT_WATER = 2, // surface-water mobility
    ATLAS_TRANSPORT_SKY = 4,
    ATLAS_TRANSPORT_SPATIAL = 8 // reserved for reviewed destination-aware transport
};

/* Pace is an ordinal with smaller numbers slower. Values represent
 * proposed local updates per tile, not a guarantee of native support.
 * Existing native collisions, streaming and terrain transitions remain
 * authoritative. No class skips intermediate tiles. */
enum AtlasTransportPace
{
    ATLAS_TRANSPORT_PACE_NONE = 0,
    ATLAS_TRANSPORT_PACE_WALK = 1,   // 16 updates
    ATLAS_TRANSPORT_PACE_BRISK = 2,  // 8 updates
    ATLAS_TRANSPORT_PACE_QUICK = 3,  // 6 updates
    ATLAS_TRANSPORT_PACE_FAST = 4,   // 4 updates
    ATLAS_TRANSPORT_PACE_MAX = 5     // 2 updates, not yet used by reviewed profiles
};

struct AtlasTransportProfile
{
    /* Canonical source height and mass use dm and hg. Width and length
     * are authored body-envelope estimates, not measured sprite bounds.
     * Carry is a reviewed passenger load limit, not muscle strength.
     * A zero capacity means no reviewed passenger-carrying eligibility. */
    u16 heightDm, widthDm, lengthDm, massHg, carryHg;
    u8 abilities;
    u8 carryModes; // positive carrying modes, a subset of self abilities
    u8 traction; // signed terrain grade magnitude supported (ordinal)
    u8 groundPace, waterPace, skyPace;
    u8 minWaterDepthM; // positive for surface-water profiles; 0 otherwise
    u8 maxDiveDepthM; // authored submerged passenger depth limit; 0 = not reviewed
} __attribute__((packed, aligned(2)));

_Static_assert(sizeof(struct AtlasTransportProfile) == 18, "Transport profile ROM ABI");

/* A missing reviewed profile fails closed and zeroes non-NULL output.
 * A present noncarrier can move itself but cannot carry a passenger.
 * Active roster membership alone does not imply a transport profile. */
bool8 AtlasTransport_Profile(u16 species, struct AtlasTransportProfile *out);

#endif
