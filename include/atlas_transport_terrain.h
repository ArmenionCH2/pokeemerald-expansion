#ifndef GUARD_ATLAS_TRANSPORT_TERRAIN_H
#define GUARD_ATLAS_TRANSPORT_TERRAIN_H

/* Read-only native map evidence; not a traversal permission or 3D geometry.
 * Coordinates are backup-grid tiles including the apron (35 x 34).
 * Positive grade = native ascent, negative = native descent.
 * floorIndex and reliefTier are ordinal terrain renderer values, NOT metres.
 * Depth is the existing gameplay depth model, not independent physical Z.
 * corridorWidth counts contiguous open tiles sideways, capped at three.
 * No ceiling height, load capacity, flight volume or object overlap is proven. */
enum AtlasTransportReadoutFlags
{
    ATLAS_TRANSPORT_READ_VALID = 1,
    ATLAS_TRANSPORT_READ_DRY = 2,
    ATLAS_TRANSPORT_READ_SWIM = 4,
    ATLAS_TRANSPORT_READ_FORD = 8,
    ATLAS_TRANSPORT_READ_BLOCKED = 16,
    ATLAS_TRANSPORT_READ_FLOOR_KNOWN = 32,
    ATLAS_TRANSPORT_READ_GRADE_KNOWN = 64,
    ATLAS_TRANSPORT_READ_CAVE = 128,
    ATLAS_TRANSPORT_READ_DEPTH_KNOWN = 256,
    ATLAS_TRANSPORT_READ_CORRIDOR_KNOWN = 512,
    ATLAS_TRANSPORT_READ_ICE = 1024,
    ATLAS_TRANSPORT_READ_LEVEL_MODEL = 2048, /* equal ordinal floor/tier; no native ramp proof */
    ATLAS_TRANSPORT_READ_WATER_EDGE_KNOWN = 4096, /* exact ready ordinary wet endpoints and side stencil */
    ATLAS_TRANSPORT_READ_DIVE_EDGE_KNOWN = 8192, /* exact submerged-passable wet centers and side stencil */
    ATLAS_TRANSPORT_READ_AIR_EDGE_KNOWN = 16384, /* exact recognized outdoor centers and side stencil */
    ATLAS_TRANSPORT_READ_SKY_PAD_KNOWN = 32768 /* both centers on a level dry landing/boarding pad */
};

struct AtlasTransportReadout
{
    u16 entry, depthMeters, flags;
    u8 floorIndex, reliefTier;
    s8 grade;
    u8 corridorWidth;
    /* On a verified water edge, both endpoints have positive gameplay
     * depth. Each side is the minimum depth on that side along both
     * endpoints, zero for known dry/ford/ice/hazard. Width is not inferred
     * until a caller compares the side depths with carrier draft. */
    u16 sourceDepthMeters, leftDepthMeters, rightDepthMeters;
    /* Dive lanes additionally need a maximum depth at both ends. */
    u16 leftMaxDepthMeters, rightMaxDepthMeters;
    /* Sky pad width is measured independently of airborne corridor width.
     * A one-tile dry strip does not become wider because we can fly over
     * neighboring water, rock faces or tree crowns. */
    u8 skyPadWidth;
};

/* Caller supplies active backup map, cave flag only when actual cave is
 * loaded, and optional preceding cardinal step. Returns FALSE for stale,
 * mismatched, missing or unrecognized native destination. No generation. */
bool8 AtlasTransportTerrain_Sample(const u16 *map, bool8 cave,
                                   s32 x, s32 y, s32 nextX, s32 nextY,
                                   struct AtlasTransportReadout *out);
/* Separate submerged receipt. Both centers and the whole side stencil
 * must be exact ready; unusable side lanes have zero min/max depth. */
bool8 AtlasTransportTerrain_SampleDive(const u16 *map,s32 x,s32 y,s32 nx,s32 ny,
                                       struct AtlasTransportReadout *out);
/* Outdoor airspace abstraction, not a measurement of ceiling height.
 * Requires six exact ready cells, recognized surface centers and cardinal
 * edge. Raw walk-collision remains evidence; caller guards the active
 * outdoor surface, actor occupancy and native transitions. */
bool8 AtlasTransportTerrain_SampleSky(const u16 *map,s32 x,s32 y,s32 nx,s32 ny,
                                     struct AtlasTransportReadout *out);
#endif
