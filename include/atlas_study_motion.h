#ifndef GUARD_ATLAS_STUDY_MOTION_H
#define GUARD_ATLAS_STUDY_MOTION_H

// A visible step relative to the trainer, not a judgment about fear,
// friendship, intent, temperament, or permission to interact.
enum AtlasStudyMotion
{
    ATLAS_STUDY_STILL,
    ATLAS_STUDY_MOVING,
    ATLAS_STUDY_AWAY
};

static inline int AtlasStudy_TileDistance(int x, int y)
{
    // The callers supply differences of local map coordinates.
    return (x < 0 ? -x : x) + (y < 0 ? -y : y);
}

static inline enum AtlasStudyMotion AtlasStudy_VisibleMotion(
    int stepping, int x, int y, int previousX, int previousY)
{
    if (!stepping || (x == previousX && y == previousY))
        return ATLAS_STUDY_STILL;
    // Do not infer a direction from an anomalous coordinate jump.
    if (AtlasStudy_TileDistance(x - previousX, y - previousY) == 1
     && AtlasStudy_TileDistance(x, y) > AtlasStudy_TileDistance(previousX, previousY))
        return ATLAS_STUDY_AWAY;
    return ATLAS_STUDY_MOVING;
}
/* These are presentation-only observations sufficient to offer a dry land
 * greeting input, not a projection of the hidden consent/cooldown state.
 * The actual A action must independently revalidate the current native
 * individual after Study closes, and may still decline. */
struct AtlasStudyGreetingView
{
    unsigned distance;
    enum AtlasStudyMotion motion;
    int nativeCurrent, drySurface, unmounted, settled,
        facingEachOther, untroubled;
};

// Teach the general gesture before adjacency/mutual facing, but only
// in the same currently quiet, valid dry-land context. This is advice for
// later, not a broadened native action range or immediate invitation.
static inline int AtlasStudy_TeachGreeting(struct AtlasStudyGreetingView view)
{
    return view.distance >= 1 && view.distance <= 3 && view.motion == ATLAS_STUDY_STILL
        && view.nativeCurrent && view.drySurface && view.unmounted
        && view.settled && view.untroubled;
}

static inline int AtlasStudy_OfferGreeting(struct AtlasStudyGreetingView view)
{
    return view.distance == 1 && view.facingEachOther && AtlasStudy_TeachGreeting(view);
}
#endif
