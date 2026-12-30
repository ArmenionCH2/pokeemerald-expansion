#ifndef GUARD_ATLAS_RELATIONS_H
#define GUARD_ATLAS_RELATIONS_H

#include "atlas_actor_admission.h"

// Larger host populations can exercise memory independently of the native
// actor and sprite pools. All translation units must use the same capacity.
#ifndef ATLAS_RELATIONS_CAPACITY
#define ATLAS_RELATIONS_CAPACITY ATLAS_ACTOR_ROSTER_CAPACITY
#endif
#define ATLAS_RELATIONS_DENSE_LIMIT 10
#define ATLAS_RELATIONS_PEERS 6

// Directed memories age in observer turns. The roster owner must forget a
// slot before its next generation can participate in social decisions.
enum { FAMILIAR = 10, MEMORY_TURNS = 75, REUNION_TURNS = 10 };
struct Relation
{
    u8 calm;
    // Sight loss still ages memory. The high bit distinguishes an actual
    // range departure or elapsed detached interval from looking away.
    u8 away:7, separated:1;
    u8 wary, greet;
};

struct AtlasRelations
{
#if ATLAS_RELATIONS_CAPACITY <= ATLAS_RELATIONS_DENSE_LIMIT
    // Preserve the row-major 3x3 ARM layout and all ten-actor replay pairs.
    struct Relation dense[ATLAS_RELATIONS_CAPACITY][ATLAS_RELATIONS_CAPACITY];
#else
    struct Relation memory[ATLAS_RELATIONS_CAPACITY][ATLAS_RELATIONS_PEERS];
    u8 peer[ATLAS_RELATIONS_CAPACITY][ATLAS_RELATIONS_PEERS]; // slot + 1, zero is vacant
#endif
};

// Zero initialization suffices. Read never allocates and returns an immutable
// zero record on a miss. Find returns NULL on a miss. Write admits one valid
// directed pair and may replace an older memory in the same observer's row.
// Do not hold pointers across another write, clear, forget or reset.
const struct Relation *AtlasRelations_Read(const struct AtlasRelations *table, unsigned observer, unsigned peer);
struct Relation *AtlasRelations_Find(struct AtlasRelations *table, unsigned observer, unsigned peer);
struct Relation *AtlasRelations_Write(struct AtlasRelations *table, unsigned observer, unsigned peer);
void AtlasRelations_Clear(struct AtlasRelations *table, unsigned observer, unsigned peer);
void AtlasRelations_Forget(struct AtlasRelations *table, unsigned slot);
void AtlasRelations_Reset(struct AtlasRelations *table);

enum { ATLAS_BOND_LIMIT = 16 };
struct __attribute__((packed)) AtlasBond
{
    u8 observer, peer;
    struct Relation memory;
};

struct AtlasBonds
{
    struct AtlasBond entries[ATLAS_BOND_LIMIT];
    u8 bound[ATLAS_ACTOR_ROSTER_CAPACITY];
    u8 cursor;
};

// IDs are one-based and unique per live resident. Zero means no resident.
// Evict a detached ID before reusing it. Reset the cache on world changes.
void AtlasBonds_Observe(struct AtlasBonds *history, u8 observer, u8 peer);
void AtlasBonds_Evict(struct AtlasBonds *history, u8 resident);
void AtlasBonds_Sync(struct AtlasBonds *history, struct AtlasRelations *table,
                     const u8 *ids, bool8 age);
#endif
