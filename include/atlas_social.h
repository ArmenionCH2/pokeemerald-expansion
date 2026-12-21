#ifndef GUARD_ATLAS_SOCIAL_H
#define GUARD_ATLAS_SOCIAL_H
#include "atlas_relations.h"
#include "atlas_sight.h"

#define ATLAS_INDEX_SOCIAL (ATLAS_ACTOR_ROSTER_CAPACITY > ATLAS_RELATIONS_DENSE_LIMIT)
#if ATLAS_INDEX_SOCIAL
#include "atlas_nearby.h"
#endif

// All positions share one local coordinate frame. Generation zero is absent.
// The owner forgets relations on replacement before publishing the new frame.
struct AtlasSocialActor
{
    u32 generation;
    s16 x, y;
    s8 facingX, facingY;
    bool8 busy, distracted;
};

struct AtlasSocialFrame
{
    struct AtlasSocialActor actors[ATLAS_ACTOR_ROSTER_CAPACITY];
#if ATLAS_INDEX_SOCIAL
    struct AtlasNearby nearby;
#endif
};

// Publish after changing positions or occupancy. Reuse for all observers
// and speakers until the next move. Small native rosters use direct scans.
static inline void AtlasSocial_Index(struct AtlasSocialFrame *frame)
{
#if ATLAS_INDEX_SOCIAL
    AtlasNearby_Reset(&frame->nearby);
    for (unsigned i = 0; i < ATLAS_ACTOR_ROSTER_CAPACITY; i++)
    {
        const struct AtlasSocialActor *a = &frame->actors[i];
        if (a->generation) AtlasNearby_Add(&frame->nearby,i,a->x,a->y);
    }
#else
    (void)frame;
#endif
}

void AtlasSocial_Observe(const struct AtlasSocialFrame *frame, unsigned observer,
                         struct AtlasRelations *memory,
                         bool (*blocked)(int, int, void *), void *context);
void AtlasSocial_Audience(const struct AtlasSocialFrame *frame, unsigned speaker,
                          const struct AtlasRelations *memory, u32 *audience);
#endif
