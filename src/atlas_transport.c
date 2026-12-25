#include "global.h"
#include "atlas_transport.h"
#include "atlas_swim.h"

#define ABILITIES (ATLAS_TRANSPORT_GROUND | ATLAS_TRANSPORT_WATER | ATLAS_TRANSPORT_SKY | ATLAS_TRANSPORT_SPATIAL)
#define TERRAIN_FLAGS (ATLAS_TRANSPORT_VERIFIED | ATLAS_TRANSPORT_DRY | ATLAS_TRANSPORT_WATER_MEDIUM | ATLAS_TRANSPORT_AIR | ATLAS_TRANSPORT_KNOWN_DESTINATION | ATLAS_TRANSPORT_TERRAIN_BLOCKED | ATLAS_TRANSPORT_GRADE_KNOWN)
#define MARGIN_REASONS (ATLAS_TRANSPORT_REASON_LOAD_MARGIN | ATLAS_TRANSPORT_REASON_SPACE_MARGIN | ATLAS_TRANSPORT_REASON_INCLINE_MARGIN | ATLAS_TRANSPORT_REASON_DEPTH_MARGIN | ATLAS_TRANSPORT_REASON_SUPPORT_MARGIN)
#define MAX_PACE 5
#define MAX_GRADE 8

static struct AtlasTransportResult Result(u16 reasons, unsigned pace)
{
    // Blocked reasons always override margins. A failed physical check
    // cannot accidentally leave a movement pace or "ready" reaction.
    if (reasons & ~MARGIN_REASONS)
        return (struct AtlasTransportResult){reasons, ATLAS_TRANSPORT_BLOCKED, ATLAS_TRANSPORT_REACTION_STOP, 0};
    if (reasons)
        return (struct AtlasTransportResult){reasons, ATLAS_TRANSPORT_IMPRACTICAL, ATLAS_TRANSPORT_REACTION_STRAIN, pace > 1 ? pace-1 : pace};
    return (struct AtlasTransportResult){0, ATLAS_TRANSPORT_COMFORTABLE, ATLAS_TRANSPORT_REACTION_READY, pace};
}

static bool8 BodyValid(const struct AtlasTransportBody *body)
{
    return body && body->heightDm && body->widthDm && body->lengthDm && body->massHg;
}

bool8 AtlasTransport_ProfileValid(const struct AtlasTransportProfile *p)
{
    if (!p || !p->heightDm || !p->widthDm || !p->lengthDm || !p->massHg
     || (p->abilities & ~ABILITIES) || (p->carryModes & ~p->abilities)
     || (!!p->carryModes != !!p->carryHg) || p->traction > MAX_GRADE
     || p->groundPace > MAX_PACE || p->waterPace > MAX_PACE || p->skyPace > MAX_PACE
     || (!!(p->abilities & ATLAS_TRANSPORT_GROUND) != !!p->groundPace)
     || (!!(p->abilities & ATLAS_TRANSPORT_WATER) != !!p->waterPace)
     || (!!(p->abilities & ATLAS_TRANSPORT_SKY) != !!p->skyPace)
     || (!!(p->abilities & ATLAS_TRANSPORT_WATER) != !!p->minWaterDepthM)
     || (p->maxDiveDepthM && (!(p->carryModes & ATLAS_TRANSPORT_WATER)
                          || p->maxDiveDepthM < ATLAS_DIVE_MIN_METERS
                          || p->maxDiveDepthM < p->minWaterDepthM))
     || (!(p->abilities & ATLAS_TRANSPORT_GROUND) && p->traction))
        return FALSE;
    return TRUE;
}

// Inputs are at most 131070 hg/dm combined. Use division instead of
// multiplying an unrestricted u32 capacity by 3. floor(3*available/4)
// is exactly available - ceil(available/4), with no overflow.
static bool8 NearLimit(u32 load, u32 available)
{
    u32 quarter = available / 4 + !!(available % 4);
    return load > available - quarter;
}

static u16 Clearance(u16 available, u32 needed)
{
    if (available == ATLAS_TRANSPORT_CLEARANCE_OPEN) return 0;
    if (needed > available) return ATLAS_TRANSPORT_REASON_CLEARANCE;
    return NearLimit(needed, available) ? ATLAS_TRANSPORT_REASON_SPACE_MARGIN : 0;
}

static u16 Support(u32 available, u32 mass)
{
    if (available == ATLAS_TRANSPORT_SUPPORT_UNLIMITED) return 0;
    if (mass > available) return ATLAS_TRANSPORT_REASON_SUPPORT;
    return NearLimit(mass, available) ? ATLAS_TRANSPORT_REASON_SUPPORT_MARGIN : 0;
}

static struct AtlasTransportResult Evaluate(
    const struct AtlasTransportBody *rider,
    const struct AtlasTransportProfile *p,
    const struct AtlasTransportTerrain *t,
    unsigned ability, bool8 passenger)
{
    if ((passenger && !BodyValid(rider)) || !AtlasTransport_ProfileValid(p) || !t
     || (ability != ATLAS_TRANSPORT_GROUND && ability != ATLAS_TRANSPORT_WATER
      && ability != ATLAS_TRANSPORT_SKY && ability != ATLAS_TRANSPORT_SPATIAL)
     || (t->flags & ~TERRAIN_FLAGS)
     || ((t->flags & ATLAS_TRANSPORT_GRADE_KNOWN) && (t->grade < -MAX_GRADE || t->grade > MAX_GRADE)))
        return Result(ATLAS_TRANSPORT_REASON_INVALID, 0);
    if (!(t->flags & ATLAS_TRANSPORT_VERIFIED))
        return Result(ATLAS_TRANSPORT_REASON_UNVERIFIED, 0);

    u16 reasons = 0;
    unsigned pace = 0;
    if (t->flags & ATLAS_TRANSPORT_TERRAIN_BLOCKED)
        reasons |= ATLAS_TRANSPORT_REASON_BLOCKED_TERRAIN;
    if (!(p->abilities & ability) || (passenger && !(p->carryModes & ability)))
        reasons |= ATLAS_TRANSPORT_REASON_CAPABILITY;

    u32 width = p->widthDm, length = p->lengthDm, height = p->heightDm, mass = p->massHg;
    if (passenger)
    {
        if (rider->widthDm > width) width = rider->widthDm;
        if (rider->lengthDm > length) length = rider->lengthDm;
        // Conservative stacked height; no invented rider/carry animation
        // or posture can make a closed destination passable.
        height += rider->heightDm;
        mass += rider->massHg;
        if (rider->massHg > p->carryHg) reasons |= ATLAS_TRANSPORT_REASON_OVERLOAD;
        else if (NearLimit(rider->massHg, p->carryHg)) reasons |= ATLAS_TRANSPORT_REASON_LOAD_MARGIN;
    }
    reasons |= Clearance(t->clearanceWidthDm, width);
    reasons |= Clearance(t->clearanceLengthDm, length);
    reasons |= Clearance(t->clearanceHeightDm, height);

    switch (ability)
    {
    case ATLAS_TRANSPORT_GROUND:
        pace = p->groundPace;
        if (!(t->flags & ATLAS_TRANSPORT_DRY)) reasons |= ATLAS_TRANSPORT_REASON_DOMAIN;
        reasons |= Support(t->supportHg, mass);
        if (!(t->flags & ATLAS_TRANSPORT_GRADE_KNOWN)) reasons |= ATLAS_TRANSPORT_REASON_UNVERIFIED;
        else
        {
            unsigned magnitude = t->grade < 0 ? -(int)t->grade : t->grade;
            if (magnitude > p->traction) reasons |= ATLAS_TRANSPORT_REASON_INCLINE;
            else if (magnitude && magnitude == p->traction) reasons |= ATLAS_TRANSPORT_REASON_INCLINE_MARGIN;
        }
        break;
    case ATLAS_TRANSPORT_WATER:
        pace = p->waterPace;
        if (!(t->flags & ATLAS_TRANSPORT_WATER_MEDIUM)) reasons |= ATLAS_TRANSPORT_REASON_DOMAIN;
        if (t->depthMeters < p->minWaterDepthM) reasons |= ATLAS_TRANSPORT_REASON_DEPTH;
        else if (p->minWaterDepthM && (u32)t->depthMeters <= (u32)p->minWaterDepthM + 1)
            reasons |= ATLAS_TRANSPORT_REASON_DEPTH_MARGIN;
        break;
    case ATLAS_TRANSPORT_SKY:
        pace = p->skyPace;
        if (!(t->flags & ATLAS_TRANSPORT_AIR)) reasons |= ATLAS_TRANSPORT_REASON_DOMAIN;
        break;
    case ATLAS_TRANSPORT_SPATIAL:
        // A design-only spatial query is not a path or teleport grant.
        // Require a previously known, verified dry landing with floor
        // support. The caller must establish destination memory/identity.
        if (!(t->flags & ATLAS_TRANSPORT_KNOWN_DESTINATION)) reasons |= ATLAS_TRANSPORT_REASON_DESTINATION;
        if (!(t->flags & ATLAS_TRANSPORT_DRY)) reasons |= ATLAS_TRANSPORT_REASON_DOMAIN;
        reasons |= Support(t->supportHg, mass);
        break;
    }
    return Result(reasons, pace);
}

struct AtlasTransportResult AtlasTransport_Evaluate(
    const struct AtlasTransportBody *rider,
    const struct AtlasTransportProfile *carrier,
    const struct AtlasTransportTerrain *terrain,
    unsigned ability)
{
    return Evaluate(rider, carrier, terrain, ability, TRUE);
}

struct AtlasTransportResult AtlasTransport_EvaluateSelf(
    const struct AtlasTransportProfile *body,
    const struct AtlasTransportTerrain *terrain,
    unsigned ability)
{
    return Evaluate(NULL, body, terrain, ability, FALSE);
}
