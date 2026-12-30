#ifndef GUARD_ATLAS_GREETING_FEEDBACK_H
#define GUARD_ATLAS_GREETING_FEEDBACK_H

#include "atlas_ride_trust.h"

// Presentation of an actual ordinary A result. This is deliberately not
// another eligibility or trust policy. Never interpret a missing receipt,
// ride request or repeated cooldown wait as a successful greeting.
enum AtlasGreetingCue
{
    ATLAS_GREETING_CUE_NONE,
    ATLAS_GREETING_CUE_ACCEPTED,
    ATLAS_GREETING_CUE_SPACE,
    ATLAS_GREETING_CUE_LATER
};

// Shared admission for a one-off successful field interaction caption.
// The native action already decided its result. Presentation must not
// displace a location, cave/arrival notice, or requested navigation cue.
static inline bool8 AtlasFieldFeedback_CanShow(bool8 fieldReady, bool8 popupBusy, bool8 guideBusy)
{
    return fieldReady && !popupBusy && !guideBusy;
}

static inline enum AtlasGreetingCue AtlasGreetingFeedback_Select(
    enum AtlasRideTrustResult result, bool8 dryContact, bool8 fieldReady,
    bool8 popupBusy, bool8 guideBusy)
{
    if (!dryContact || !AtlasFieldFeedback_CanShow(fieldReady, popupBusy, guideBusy))
        return ATLAS_GREETING_CUE_NONE;

    switch (result)
    {
    case ATLAS_RIDE_TRUST_GREETING: return ATLAS_GREETING_CUE_ACCEPTED;
    case ATLAS_RIDE_TRUST_REFUSED: return ATLAS_GREETING_CUE_SPACE;
    case ATLAS_RIDE_TRUST_SAME_VISIT: return ATLAS_GREETING_CUE_LATER;
    default: return ATLAS_GREETING_CUE_NONE;
    }
}

// Offer only an immediate, nonblocking caption on a vacant field banner.
// No queue, persistence, extra window or change to an actor's response.
void AtlasLocation_GreetingFeedback(enum AtlasRideTrustResult result, bool8 dryContact);
// Called only after the actual first-aid transaction succeeds.
void AtlasLocation_FirstAidFeedback(bool8 dryContact);
#endif
