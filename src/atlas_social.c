#include "global.h"
#include "atlas_social.h"

static unsigned Range(int dx, int dy)
{
    return (dx < 0 ? -dx : dx) + (dy < 0 ? -dy : dy);
}

void AtlasSocial_Audience(const struct AtlasSocialFrame *frame, unsigned speaker,
                          const struct AtlasRelations *memory, u32 *audience)
{
#if ATLAS_INDEX_SOCIAL
    memset(audience,0,sizeof(*audience)*ATLAS_ACTOR_ROSTER_CAPACITY);
    if (speaker >= ATLAS_ACTOR_ROSTER_CAPACITY || !frame->actors[speaker].generation) return;
    const struct AtlasSocialActor *origin = &frame->actors[speaker];
    u64 slots = AtlasNearby_Query(&frame->nearby,origin->x,origin->y,5);
    while (slots)
    {
        unsigned i = AtlasNearby_Pop(&slots);
        if (i == speaker) continue;
#else
    for (unsigned i = 0; i < ATLAS_ACTOR_ROSTER_CAPACITY; i++)
    {
        audience[i] = 0;
        if (speaker >= ATLAS_ACTOR_ROSTER_CAPACITY || i == speaker) continue;
#endif
        const struct AtlasSocialActor *a = &frame->actors[speaker], *b = &frame->actors[i];
        if (a->generation && b->generation && Range(a->x-b->x, a->y-b->y) <= 5
         && AtlasRelations_Read(memory, i, speaker)->calm >= FAMILIAR)
            audience[i] = b->generation;
    }
}

void AtlasSocial_Observe(const struct AtlasSocialFrame *frame, unsigned i,
                         struct AtlasRelations *memory,
                         bool (*blocked)(int, int, void *), void *context)
{
    if (i >= ATLAS_ACTOR_ROSTER_CAPACITY || !frame->actors[i].generation) return;
    const struct AtlasSocialActor *a = &frame->actors[i];
#if ATLAS_INDEX_SOCIAL
    u64 slots = AtlasNearby_Query(&frame->nearby,a->x,a->y,4);
    // Out-of-range acquaintances still age. Merge them before processing
    // so sparse eviction and warning expiry follow the original slot order.
    for (unsigned k = 0; k < ATLAS_RELATIONS_PEERS; k++)
    {
        unsigned peer = memory->peer[i][k];
        if (peer) slots |= (u64)1 << (peer-1);
    }
    while (slots)
    {
        unsigned j = AtlasNearby_Pop(&slots);
#else
    for (unsigned j = 0; j < ATLAS_ACTOR_ROSTER_CAPACITY; j++)
    {
#endif
        const struct AtlasSocialActor *b = &frame->actors[j];
        if (i == j || !b->generation) continue;
        struct Relation *rel = AtlasRelations_Find(memory, i, j);
        if (rel && rel->wary)
        {
            rel->wary--;
            continue;
        }
        int dx = b->x - a->x, dy = b->y - a->y;
        bool separated = Range(dx,dy) > 4;
        if (separated || !AtlasSight_Visible(dx,dy,a->facingX,a->facingY,blocked,context))
        {
            if (rel)
            {
                // Physical separation only controls eligibility on a later
                // seen reunion. It does not provide a bearing, target, or
                // action toward the unseen peer.
                if (separated) rel->separated = TRUE;
                if (++rel->away >= MEMORY_TURNS) AtlasRelations_Clear(memory,i,j);
            }
            continue;
        }
        if (a->busy || b->busy || a->distracted) continue;
        if (!rel) rel = AtlasRelations_Write(memory,i,j);
        if (rel->calm < FAMILIAR)
        {
            if (++rel->calm == FAMILIAR) rel->greet = TRUE;
        }
        else if (rel->separated && rel->away >= REUNION_TURNS)
            rel->greet = TRUE;
        rel->away = 0;
        rel->separated = FALSE;
    }
}
