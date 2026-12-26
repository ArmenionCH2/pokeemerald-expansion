#ifndef GUARD_ATLAS_INTENT_H
#define GUARD_ATLAS_INTENT_H

// A movement request is valid until consumed or cancelled. Keep the two
// bytes at the end of the brain so native actor memory stays unchanged.
enum AtlasPriority
{
    INTENT_IDLE = 1, INTENT_SOCIAL, INTENT_FORAGE, INTENT_ALERT,
    INTENT_FACE, INTENT_POSITION, INTENT_RESCUE, INTENT_EVADE, INTENT_FLEE
};

enum AtlasIntentSource { INTENT_SOURCE_ORDINARY, INTENT_SOURCE_RIVALRY, INTENT_SOURCE_GROUP, INTENT_SOURCE_EXCHANGE };

struct __attribute__((packed)) AtlasIntent
{
    u8 direction;
    u8 walk:1;
    u8 priority:4;
    u8 source:3;
};
_Static_assert(sizeof(struct AtlasIntent)==2, "Movement intent budget");

static inline bool8 AtlasIntent_Offer(struct AtlasIntent *intent, unsigned priority, u8 direction, bool8 walk)
{
    if (!direction || direction>4 || priority<INTENT_IDLE || priority>INTENT_FLEE)
        return FALSE;
    if (intent->direction && priority<intent->priority) return FALSE;
    *intent=(struct AtlasIntent){.direction=direction,.walk=walk,.priority=priority};
    return TRUE;
}

// Retain the walk bit while a native step is in progress for rest/healing.
static inline void AtlasIntent_Cancel(struct AtlasIntent *intent)
{
    intent->direction=0;
    intent->priority=0;
    intent->source=0;
}
#endif
