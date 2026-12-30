#ifndef GUARD_ATLAS_MOUNT_MOTION_H
#define GUARD_ATLAS_MOUNT_MOTION_H

#include "atlas_transport.h"
#include "atlas_transport_terrain.h"
#include "atlas_climb.h"
#include "atlas_swim.h"
#include "constants/event_object_movement.h"

static inline struct AtlasTransportResult AtlasMount_Stop(u16 reason)
{
    return (struct AtlasTransportResult){reason,ATLAS_TRANSPORT_BLOCKED,ATLAS_TRANSPORT_REACTION_STOP,0};
}

/* Pure adapter for the exact ready native readout, after the caller's
 * ordinary native collision check. A null grade receipt means boarding,
 * never a graded approach. Equal verified ordinal model cells can remain
 * flat even where the native ramp domain does not support their artwork. */
static inline struct AtlasTransportResult AtlasMount_GroundPolicy(
    const struct AtlasTransportBody *rider,const struct AtlasTransportProfile *profile,
    const struct AtlasTransportReadout *read,s8 *grade)
{
    if (grade)*grade=0;
    if (!read || !(read->flags&ATLAS_TRANSPORT_READ_VALID))
        return AtlasMount_Stop(ATLAS_TRANSPORT_REASON_UNVERIFIED);
    unsigned flags=read->flags;
    if (!(flags&ATLAS_TRANSPORT_READ_DRY)
        || (flags&(ATLAS_TRANSPORT_READ_FORD|ATLAS_TRANSPORT_READ_SWIM|ATLAS_TRANSPORT_READ_ICE|ATLAS_TRANSPORT_READ_CAVE)))
        return AtlasMount_Stop(ATLAS_TRANSPORT_REASON_DOMAIN);
    if (flags&ATLAS_TRANSPORT_READ_BLOCKED)
        return AtlasMount_Stop(ATLAS_TRANSPORT_REASON_BLOCKED_TERRAIN);
    if (!(flags&ATLAS_TRANSPORT_READ_FLOOR_KNOWN) || !(flags&ATLAS_TRANSPORT_READ_CORRIDOR_KNOWN)
        || !(flags&(ATLAS_TRANSPORT_READ_GRADE_KNOWN|ATLAS_TRANSPORT_READ_LEVEL_MODEL)))
        return AtlasMount_Stop(ATLAS_TRANSPORT_REASON_UNVERIFIED);
    if ((read->grade && !(flags&ATLAS_TRANSPORT_READ_GRADE_KNOWN))
        || read->grade < -1 || read->grade > 1 || read->corridorWidth>3)
        return AtlasMount_Stop(ATLAS_TRANSPORT_REASON_UNVERIFIED);
    if (read->grade && !grade)
        return AtlasMount_Stop(ATLAS_TRANSPORT_REASON_INCLINE);
    if (!read->corridorWidth)
        return AtlasMount_Stop(ATLAS_TRANSPORT_REASON_CLEARANCE);
    struct AtlasTransportTerrain t={
        .clearanceWidthDm=read->corridorWidth*10,
        .clearanceLengthDm=ATLAS_TRANSPORT_CLEARANCE_OPEN,
        .clearanceHeightDm=ATLAS_TRANSPORT_CLEARANCE_OPEN,
        .supportHg=ATLAS_TRANSPORT_SUPPORT_UNLIMITED,
        .grade=read->grade,
        .flags=ATLAS_TRANSPORT_VERIFIED|ATLAS_TRANSPORT_DRY|ATLAS_TRANSPORT_GRADE_KNOWN,
    };
    struct AtlasTransportResult r=AtlasTransport_Evaluate(rider,profile,&t,ATLAS_TRANSPORT_GROUND);
    if (grade && r.state!=ATLAS_TRANSPORT_BLOCKED && r.pace)*grade=read->grade;
    return r;
}

/* Surface traversal uses the exact ordinary swim exception, never
 * globally drops native collision. READ_BLOCKED is the raw walk bit,
 * intentionally present on native water. Caller still checks native
 * avatar collision, state, actor occupancy and layer ownership.
 * The side lanes run across both endpoints: a narrow neck cannot be
 * widened by measuring only its wider destination. */
static inline struct AtlasTransportResult AtlasMount_WaterPolicy(
    const struct AtlasTransportBody *rider,const struct AtlasTransportProfile *profile,
    const struct AtlasTransportReadout *read)
{
    if (!read || !(read->flags&ATLAS_TRANSPORT_READ_VALID))
        return AtlasMount_Stop(ATLAS_TRANSPORT_REASON_UNVERIFIED);
    unsigned flags=read->flags;
    if (!(flags&ATLAS_TRANSPORT_READ_SWIM)
        || (flags&(ATLAS_TRANSPORT_READ_DRY|ATLAS_TRANSPORT_READ_FORD
                   |ATLAS_TRANSPORT_READ_ICE|ATLAS_TRANSPORT_READ_CAVE)))
        return AtlasMount_Stop(ATLAS_TRANSPORT_REASON_DOMAIN);
    if (!(flags&ATLAS_TRANSPORT_READ_DEPTH_KNOWN)
        || !(flags&ATLAS_TRANSPORT_READ_WATER_EDGE_KNOWN)
        || !read->sourceDepthMeters || !read->depthMeters)
        return AtlasMount_Stop(ATLAS_TRANSPORT_REASON_UNVERIFIED);
    if (!AtlasTransport_ProfileValid(profile))
        return AtlasMount_Stop(ATLAS_TRANSPORT_REASON_INVALID);
    unsigned draft=profile->minWaterDepthM;
    u16 depth=read->sourceDepthMeters<read->depthMeters ? read->sourceDepthMeters : read->depthMeters;
    unsigned width=1+(read->leftDepthMeters && read->leftDepthMeters>=draft)
                    +(read->rightDepthMeters && read->rightDepthMeters>=draft);
    struct AtlasTransportTerrain t={
        .clearanceWidthDm=width*10,
        .clearanceLengthDm=ATLAS_TRANSPORT_CLEARANCE_OPEN,
        .clearanceHeightDm=ATLAS_TRANSPORT_CLEARANCE_OPEN,
        .depthMeters=depth,
        .flags=ATLAS_TRANSPORT_VERIFIED|ATLAS_TRANSPORT_WATER_MEDIUM,
    };
    return AtlasTransport_Evaluate(rider,profile,&t,ATLAS_TRANSPORT_WATER);
}

/* Submerged traversal is not surface riding. Both centers and each
 * usable side lane must fit the authored depth envelope. Native player
 * oxygen and layer transitions are deliberately outside this pure policy. */
static inline struct AtlasTransportResult AtlasMount_DivePolicy(
    const struct AtlasTransportBody *rider,const struct AtlasTransportProfile *profile,
    const struct AtlasTransportReadout *read)
{
    if (!read || !(read->flags&ATLAS_TRANSPORT_READ_VALID))
        return AtlasMount_Stop(ATLAS_TRANSPORT_REASON_UNVERIFIED);
    unsigned flags=read->flags;
    if (!(flags&ATLAS_TRANSPORT_READ_SWIM) ||
        (flags&(ATLAS_TRANSPORT_READ_DRY|ATLAS_TRANSPORT_READ_FORD|
                ATLAS_TRANSPORT_READ_ICE|ATLAS_TRANSPORT_READ_CAVE)))
        return AtlasMount_Stop(ATLAS_TRANSPORT_REASON_DOMAIN);
    if (!(flags&ATLAS_TRANSPORT_READ_DEPTH_KNOWN) ||
        !(flags&ATLAS_TRANSPORT_READ_DIVE_EDGE_KNOWN) ||
        !read->sourceDepthMeters || !read->depthMeters ||
        read->leftMaxDepthMeters<read->leftDepthMeters ||
        read->rightMaxDepthMeters<read->rightDepthMeters ||
        (!!read->leftMaxDepthMeters != !!read->leftDepthMeters) ||
        (!!read->rightMaxDepthMeters != !!read->rightDepthMeters))
        return AtlasMount_Stop(ATLAS_TRANSPORT_REASON_UNVERIFIED);
    if (!AtlasTransport_ProfileValid(profile))
        return AtlasMount_Stop(ATLAS_TRANSPORT_REASON_INVALID);
    if (!profile->maxDiveDepthM || !(profile->carryModes&ATLAS_TRANSPORT_WATER))
        return AtlasMount_Stop(ATLAS_TRANSPORT_REASON_CAPABILITY);
    unsigned maxDepth=profile->maxDiveDepthM,draft=profile->minWaterDepthM;
    if (draft<ATLAS_DIVE_MIN_METERS) draft=ATLAS_DIVE_MIN_METERS;
    if (read->sourceDepthMeters<draft || read->depthMeters<draft ||
        read->sourceDepthMeters>maxDepth || read->depthMeters>maxDepth)
        return AtlasMount_Stop(ATLAS_TRANSPORT_REASON_DEPTH);
    u16 depth=read->sourceDepthMeters<read->depthMeters ? read->sourceDepthMeters : read->depthMeters;
    unsigned width=1+(read->leftDepthMeters && read->leftDepthMeters>=draft &&
                      read->leftMaxDepthMeters<=maxDepth)
                    +(read->rightDepthMeters && read->rightDepthMeters>=draft &&
                      read->rightMaxDepthMeters<=maxDepth);
    struct AtlasTransportTerrain t={
        .clearanceWidthDm=width*10,
        .clearanceLengthDm=ATLAS_TRANSPORT_CLEARANCE_OPEN,
        .clearanceHeightDm=ATLAS_TRANSPORT_CLEARANCE_OPEN,
        .depthMeters=depth,
        .flags=ATLAS_TRANSPORT_VERIFIED|ATLAS_TRANSPORT_WATER_MEDIUM,
    };
    return AtlasTransport_Evaluate(rider,profile,&t,ATLAS_TRANSPORT_WATER);
}

/* Flight uses outdoor airspace rather than the native on-foot collision
 * bit. Boarding/landing instead require the independently measured level
 * dry pad and its own width. Neither policy claims metric ceiling or
 * longitudinal clearance; surface sky is a deliberately open-axis model. */
static inline struct AtlasTransportResult AtlasMount_SkyPolicy(
    const struct AtlasTransportBody *rider,const struct AtlasTransportProfile *profile,
    const struct AtlasTransportReadout *read,bool8 pad)
{
    if (!read || !(read->flags&ATLAS_TRANSPORT_READ_VALID)
        || !(read->flags&ATLAS_TRANSPORT_READ_AIR_EDGE_KNOWN)
        || !read->corridorWidth || read->corridorWidth>3
        || read->skyPadWidth>read->corridorWidth
        || (!!(read->flags&ATLAS_TRANSPORT_READ_SKY_PAD_KNOWN)!=!!read->skyPadWidth))
        return AtlasMount_Stop(ATLAS_TRANSPORT_REASON_UNVERIFIED);
    const unsigned known=ATLAS_TRANSPORT_READ_VALID|ATLAS_TRANSPORT_READ_AIR_EDGE_KNOWN
        |ATLAS_TRANSPORT_READ_SKY_PAD_KNOWN|ATLAS_TRANSPORT_READ_DRY|ATLAS_TRANSPORT_READ_BLOCKED;
    if (read->flags&~known)
        return AtlasMount_Stop(ATLAS_TRANSPORT_REASON_DOMAIN);
    if ((read->flags&ATLAS_TRANSPORT_READ_DRY) && (read->flags&ATLAS_TRANSPORT_READ_BLOCKED))
        return AtlasMount_Stop(ATLAS_TRANSPORT_REASON_UNVERIFIED);
    if ((read->flags&ATLAS_TRANSPORT_READ_SKY_PAD_KNOWN) && !(read->flags&ATLAS_TRANSPORT_READ_DRY))
        return AtlasMount_Stop(ATLAS_TRANSPORT_REASON_UNVERIFIED);
    if (pad && !(read->flags&ATLAS_TRANSPORT_READ_SKY_PAD_KNOWN))
        return AtlasMount_Stop(ATLAS_TRANSPORT_REASON_BLOCKED_TERRAIN);
    struct AtlasTransportTerrain t={
        .clearanceWidthDm=(pad?read->skyPadWidth:read->corridorWidth)*10,
        .clearanceLengthDm=ATLAS_TRANSPORT_CLEARANCE_OPEN,
        .clearanceHeightDm=ATLAS_TRANSPORT_CLEARANCE_OPEN,
        .flags=ATLAS_TRANSPORT_VERIFIED|ATLAS_TRANSPORT_AIR,
    };
    return AtlasTransport_Evaluate(rider,profile,&t,ATLAS_TRANSPORT_SKY);
}

/* Presentation only: a failed landing above a verified water tile dips
 * a little, while an actual solid tile calls for a clearing lift. Neither
 * changes native altitude, ownership, position or collision. The signed
 * countdown belongs to the copied carrier sprite, not a map/save field.
 * A dry non-solid landing failure (e.g. occupancy) has no terrain claim. */
#define ATLAS_MOUNT_LANDING_TICKS 12
static inline s16 AtlasMount_LandingStart(u16 entry,u16 semantics)
{
    return (semantics&3)?ATLAS_MOUNT_LANDING_TICKS:
        (entry&0xC00)?-ATLAS_MOUNT_LANDING_TICKS:0;
}

static inline s8 AtlasMount_LandingOffset(s16 *phase,bool8 settled)
{
    const s8 shape[]={0,1,2,3,4,4,4,3,2,1,0,0};
    int p=*phase;
    if (!settled || p>ATLAS_MOUNT_LANDING_TICKS || p< -ATLAS_MOUNT_LANDING_TICKS)
    {
        *phase=0;
        return 0;
    }
    if (!p)return 0;
    unsigned age=ATLAS_MOUNT_LANDING_TICKS-(p>0?p:-p);
    *phase=p+(p>0?-1:1);
    return p>0?shape[age]:-shape[age];
}

/* Ground bank refusal uses the same copied presentation countdown,
 * but a separate direction latch prevents continuous held input from
 * repeatedly making the willing carrier rear. Release/repress creates
 * another genuine attempt; it cannot restart an active gesture. */
static inline void AtlasMount_BankRefusalStart(s16 *phase,s16 *latch,u8 direction)
{
    if (direction<1 || direction>4 || *latch==direction)return;
    *latch=direction;
    if (!*phase)*phase=-ATLAS_MOUNT_LANDING_TICKS;
}

static inline s8 AtlasMount_BankRefusalOffset(s16 *phase,s16 *latch,bool8 held,bool8 settled)
{
    if (!settled)
    {
        *phase=*latch=0;
        return 0;
    }
    if (!held || *latch<1 || *latch>4)*latch=0;
    if (*phase>0){*phase=0;return 0;}
    s8 offset=AtlasMount_LandingOffset(phase,TRUE);
    // Ground footing stays at its existing native world position. A
    // subtle lift away from the bank never projects below the dry floor.
    return offset< -3 ? -3:offset;
}

/* Read-only projection of UpdateWalkSlowStairs native sprite data. The
 * exact action guard is shared with its ClearClimbOffset cancellation;
 * no unrelated action may retain a stale offset despite reusing fields. */
static inline s8 AtlasMount_ClimbOffset(unsigned action,s16 actionStep,s16 grade,s16 pixels)
{
    if (actionStep!=1 || action<MOVEMENT_ACTION_WALK_SLOW_STAIRS_DOWN
        || action>MOVEMENT_ACTION_WALK_SLOW_STAIRS_RIGHT
        || (grade!=-1 && grade!=1) || pixels<0 || pixels>=16)return 0;
    return AtlasClimb_Offset(grade,pixels);
}
#endif
