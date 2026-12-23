#ifndef GUARD_ATLAS_DISCOVERY_H
#define GUARD_ATLAS_DISCOVERY_H


// Full Manhattan circles in increasing distance; at most eight probes per
// unlocked frame, or the current center alone while field controls are locked.
#define ATLAS_DISCOVERY_RADIUS_MAX 6
#define ATLAS_DISCOVERY_FRAME_BUDGET 8

enum AtlasDiscoveryMotion
{
    ATLAS_DISCOVERY_WALK,
    ATLAS_DISCOVERY_SWIM,
    ATLAS_DISCOVERY_DIVE,
    ATLAS_DISCOVERY_INSIDE_CAVE
};

enum AtlasDiscoveryTile
{
    ATLAS_DISCOVERY_TILE_PENDING, // actual local stream has not completed
    ATLAS_DISCOVERY_TILE_VOID,    // outside layer geometry; cannot be discovered
    ATLAS_DISCOVERY_TILE_OPEN,
    ATLAS_DISCOVERY_TILE_SOLID    // sight obstruction; its near face is visible
};

enum AtlasDiscoverySight
{
    ATLAS_DISCOVERY_HIDDEN,
    ATLAS_DISCOVERY_VISIBLE,
    ATLAS_DISCOVERY_PENDING
};

struct AtlasDiscoverySite
{
    u32 seed;
    s32 x, y;        // world position, or local cave position
    s32 caveX,caveY; // exact canonical surface entrance (0 outside cave)
    u8 layer, radius;
};

struct AtlasDiscoveryCursor
{
    struct AtlasDiscoverySite site;
    u8 next;
    bool8 valid;
};

u8 AtlasDiscovery_Radius(unsigned motion,u8 height);
/* Engine previous==current is established on completed steps. During a
 * recognized cardinal stride previous alone is an already occupied tile.
 * Validate camera/save binding against either endpoint; do not interpolate. */
bool8 AtlasDiscovery_OccupiedTile(s16 previousX,s16 previousY,s16 currentX,s16 currentY,
    s16 savedX,s16 savedY,bool8 cardinalStride,bool8 stationary,s32 *x,s32 *y);
enum AtlasDiscoverySight AtlasDiscovery_CheckSight(s32 dx,s32 dy,bool8 solidTarget,
    enum AtlasDiscoveryTile (*probe)(s32 dx,s32 dy,void *context),void *context);

/* A site change abandons old rays: we never interpolate across a teleport,
 * dive, cave transition, or movement. Center is always first. A pending
 * stream query yields and will be retried at the same position next frame. */
unsigned AtlasDiscovery_Poll(struct AtlasDiscoveryCursor *cursor,
    const struct AtlasDiscoverySite *site,bool8 locked,
    enum AtlasDiscoverySight (*probe)(s32 dx,s32 dy,void *context),
    void (*mark)(s32 dx,s32 dy,void *context),void *context);
#endif
