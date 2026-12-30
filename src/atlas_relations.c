#include "global.h"
#include "atlas_relations.h"

_Static_assert(ATLAS_RELATIONS_CAPACITY > 0 && ATLAS_RELATIONS_CAPACITY <= 255, "Peer index fits in a byte");
_Static_assert(sizeof(struct Relation) == 4, "Four-byte wildlife memory");
_Static_assert(MEMORY_TURNS <= 127, "Sight-memory time fits beside separation bit");

static bool8 ValidPair(unsigned observer, unsigned peer)
{
    return observer < ATLAS_RELATIONS_CAPACITY && peer < ATLAS_RELATIONS_CAPACITY && observer != peer;
}

#if ATLAS_RELATIONS_CAPACITY > ATLAS_RELATIONS_DENSE_LIMIT
// Prefer unused or expired records. Then replace weak observations before
// familiar peers, and preserve active territorial warnings longest. Ties use
// row order so replays do not depend on a global random-number generator.
static unsigned Retention(const struct Relation *memory)
{
    if (memory->wary) return (FAMILIAR + 1) * MEMORY_TURNS + memory->wary;
    if (!memory->calm || memory->away >= MEMORY_TURNS) return 0;
    return (memory->calm + 1) * MEMORY_TURNS - memory->away;
}

static unsigned Index(const struct AtlasRelations *table, unsigned observer, unsigned peer)
{
    for (unsigned i = 0; i < ATLAS_RELATIONS_PEERS; i++)
        if (table->peer[observer][i] == peer + 1) return i;
    return ATLAS_RELATIONS_PEERS;
}
#endif

const struct Relation *AtlasRelations_Read(const struct AtlasRelations *table, unsigned observer, unsigned peer)
{
    static const struct Relation empty = {0};
    if (!ValidPair(observer, peer)) return &empty;
#if ATLAS_RELATIONS_CAPACITY <= ATLAS_RELATIONS_DENSE_LIMIT
    return &table->dense[observer][peer];
#else
    unsigned i = Index(table, observer, peer);
    return i == ATLAS_RELATIONS_PEERS ? &empty : &table->memory[observer][i];
#endif
}

struct Relation *AtlasRelations_Find(struct AtlasRelations *table, unsigned observer, unsigned peer)
{
    if (!ValidPair(observer, peer)) return NULL;
#if ATLAS_RELATIONS_CAPACITY <= ATLAS_RELATIONS_DENSE_LIMIT
    return &table->dense[observer][peer];
#else
    unsigned i = Index(table, observer, peer);
    return i == ATLAS_RELATIONS_PEERS ? NULL : &table->memory[observer][i];
#endif
}

struct Relation *AtlasRelations_Write(struct AtlasRelations *table, unsigned observer, unsigned peer)
{
    if (!ValidPair(observer, peer)) return NULL;
#if ATLAS_RELATIONS_CAPACITY <= ATLAS_RELATIONS_DENSE_LIMIT
    return &table->dense[observer][peer];
#else
    struct Relation *current = AtlasRelations_Find(table, observer, peer);
    if (current) return current;
    unsigned victim = 0;
    unsigned lowest = ~0u;
    for (unsigned i = 0; i < ATLAS_RELATIONS_PEERS; i++)
    {
        unsigned score = Retention(&table->memory[observer][i]);
        if (score < lowest)
        {
            victim = i;
            lowest = score;
            if (!score) break;
        }
    }
    table->peer[observer][victim] = peer + 1;
    table->memory[observer][victim] = (struct Relation){0};
    return &table->memory[observer][victim];
#endif
}

void AtlasRelations_Clear(struct AtlasRelations *table, unsigned observer, unsigned peer)
{
    if (!ValidPair(observer, peer)) return;
#if ATLAS_RELATIONS_CAPACITY <= ATLAS_RELATIONS_DENSE_LIMIT
    table->dense[observer][peer] = (struct Relation){0};
#else
    unsigned i = Index(table, observer, peer);
    if (i == ATLAS_RELATIONS_PEERS) return;
    table->peer[observer][i] = 0;
    table->memory[observer][i] = (struct Relation){0};
#endif
}

void AtlasRelations_Forget(struct AtlasRelations *table, unsigned slot)
{
    if (slot >= ATLAS_RELATIONS_CAPACITY) return;
#if ATLAS_RELATIONS_CAPACITY <= ATLAS_RELATIONS_DENSE_LIMIT
    memset(table->dense[slot], 0, sizeof(table->dense[slot]));
#else
    memset(table->peer[slot], 0, sizeof(table->peer[slot]));
    memset(table->memory[slot], 0, sizeof(table->memory[slot]));
#endif
    for (unsigned i = 0; i < ATLAS_RELATIONS_CAPACITY; i++)
        AtlasRelations_Clear(table, i, slot);
}

void AtlasRelations_Reset(struct AtlasRelations *table)
{
    memset(table, 0, sizeof(*table));
}

// Only detached relationships occupy this cache. Native slot numbers can
// change on every return, so both endpoints use one-based resident IDs.
void AtlasBonds_Evict(struct AtlasBonds *history, u8 resident)
{
    for (unsigned i=0; i<ATLAS_BOND_LIMIT; i++)
    {
        struct AtlasBond *b=&history->entries[i];
        if (b->observer==resident || b->peer==resident)
            *b=(struct AtlasBond){0};
    }
}

static void Remember(struct AtlasBonds *history, u8 observer, u8 peer, struct Relation memory)
{
    if (!observer || !peer || observer==peer || (!memory.calm && !memory.wary)) return;
    // A greeting is a pending action, never replay it on a new binding.
    memory.greet=FALSE;
    unsigned victim=history->cursor;
    for (unsigned i=0; i<ATLAS_BOND_LIMIT; i++)
    {
        if (!history->entries[i].observer)
        {
            victim=i;
            break;
        }
    }
    history->entries[victim]=(struct AtlasBond){observer,peer,memory};
    history->cursor=(victim+1)%ATLAS_BOND_LIMIT;
}

void AtlasBonds_Sync(struct AtlasBonds *history, struct AtlasRelations *table,
                     const u8 *ids, bool8 age)
{
    if (age)
    {
        for (unsigned i=0; i<ATLAS_BOND_LIMIT; i++)
        {
            struct AtlasBond *b=&history->entries[i];
            if (!b->observer) continue;
            if (b->memory.wary)
            {
                if (!--b->memory.wary) *b=(struct AtlasBond){0};
            }
            else
            {
                // An aged, detached relationship is a real absence. Merely
                // swapping occupied slots does not mark one.
                b->memory.separated=TRUE;
                if (++b->memory.away>=MEMORY_TURNS) *b=(struct AtlasBond){0};
            }
        }
    }
    const unsigned count=ATLAS_ACTOR_ROSTER_CAPACITY;
    if (!memcmp(history->bound,ids,count)) return;
    // Capture both directions before clearing either slot, including swaps.
    for (unsigned i=0; i<count; i++)
        for (unsigned j=0; j<count; j++)
            if (i!=j && (history->bound[i]!=ids[i] || history->bound[j]!=ids[j]))
                Remember(history,history->bound[i],history->bound[j],*AtlasRelations_Read(table,i,j));
    for (unsigned i=0; i<count; i++)
        if (history->bound[i]!=ids[i]) AtlasRelations_Forget(table,i);
    memcpy(history->bound,ids,count);
    for (unsigned k=0; k<ATLAS_BOND_LIMIT; k++)
    {
        struct AtlasBond *b=&history->entries[k];
        if (!b->observer) continue;
        unsigned left=count,right=count;
        for (unsigned i=0; i<count; i++)
        {
            if (ids[i]==b->observer) left=i;
            if (ids[i]==b->peer) right=i;
        }
        if (left==count || right==count || left==right) continue;
        *AtlasRelations_Write(table,left,right)=b->memory;
        *b=(struct AtlasBond){0};
    }
}

// A calm meeting outside native range is one directed observation. Do not
// evict an established memory merely to record a passing stranger.
void AtlasBonds_Observe(struct AtlasBonds *history, u8 observer, u8 peer)
{
    if (!observer || !peer || observer==peer) return;
    struct AtlasBond *freeEntry=NULL;
    for (unsigned i=0; i<ATLAS_BOND_LIMIT; i++)
    {
        struct AtlasBond *b=&history->entries[i];
        if (!b->observer && !freeEntry) freeEntry=b;
        if (b->observer!=observer || b->peer!=peer) continue;
        if (b->memory.wary) return;
        if (b->memory.calm<FAMILIAR) b->memory.calm++;
        b->memory.away=0;
        b->memory.separated=FALSE;
        return;
    }
    if (freeEntry) *freeEntry=(struct AtlasBond){observer,peer,{.calm=1}};
}
