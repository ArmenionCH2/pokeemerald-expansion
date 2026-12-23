#ifndef GUARD_ATLAS_ACTOR_IDENTITY_H
#define GUARD_ATLAS_ACTOR_IDENTITY_H

#include "atlas_world.h"

enum AtlasLayer { ATLAS_LAYER_SURFACE, ATLAS_LAYER_UNDERWATER, ATLAS_LAYER_COUNT };
static inline bool8 AtlasActor_LayerValid(unsigned layer)
{
    return layer < ATLAS_LAYER_COUNT;
}

/* Immutable birthplace identity, independent of map-local event IDs, sprite
 * slots and the actor's current roaming position. This is a contract only:
 * no live actor table or persistent state is allocated by this module. */
struct AtlasActorSpawnKey
{
    u32 worldSeed;
    // Longitude is canonical before packing; the constructor validates full-width inputs.
    s32 worldX:27;
    u32 layer:2;
    s32 worldY;
    u16 species;
    u16 generationVersion;
};

_Static_assert(ATLAS_WORLD_WIDTH < (1 << 26), "Packed canonical X fits signed 27 bits");
_Static_assert(sizeof(struct AtlasActorSpawnKey)==16, "Birth key ABI");
_Static_assert(__builtin_offsetof(struct AtlasActorSpawnKey, worldY)==8, "Birth key Y offset");
_Static_assert(__builtin_offsetof(struct AtlasActorSpawnKey, species)==12, "Birth key species offset");
static inline bool8 AtlasActor_SpawnKeyValid(const struct AtlasActorSpawnKey *k)
{
    return k && k->species && k->generationVersion && AtlasActor_LayerValid(k->layer)
        && k->worldX >= 0 && k->worldX < ATLAS_WORLD_WIDTH
        && k->worldY >= -ATLAS_WORLD_HALF_HEIGHT && k->worldY < ATLAS_WORLD_HALF_HEIGHT;
}

/* A temporary pool reference. Increment the slot's generation whenever an
 * actor is removed/replaced, including streaming rebases. Never save handles. */
struct AtlasActorHandle
{
    u32 generation;
    u16 slot;
};

/* Birthplace latitude is bounded to the physical world. Invalid inputs
 * fail closed and clear any previously valid output; longitude wraps. */
bool8 AtlasActor_MakeSpawnKey(struct AtlasActorSpawnKey *out, u32 seed,
                             s32 worldX, s32 worldY, u16 species, u16 version);
bool8 AtlasActor_MakeSpawnKeyLayer(struct AtlasActorSpawnKey *out, u32 seed,
                                  s32 worldX, s32 worldY, u16 species, u16 version, unsigned layer);
/* Convert an existing 20x20 map object's local tile into its immutable
 * world birthplace. Normalize chunk longitude before multiplication, and
 * reject latitude outside the physical world without wrapping or truncation.
 * This is a cold-path helper, not a live actor allocation or field hook. */
bool8 AtlasActor_MakeChunkSpawnKey(struct AtlasActorSpawnKey *out, u32 seed,
                                  s32 chunkX, s32 chunkY, s32 localX, s32 localY,
                                  u16 species, u16 version);
bool8 AtlasActor_MakeChunkSpawnKeyLayer(struct AtlasActorSpawnKey *out, u32 seed,
                                       s32 chunkX, s32 chunkY, s32 localX, s32 localY,
                                       u16 species, u16 version, unsigned layer);
bool8 AtlasActor_SpawnKeyEquals(const struct AtlasActorSpawnKey *a,
                               const struct AtlasActorSpawnKey *b);
u32 AtlasActor_NextGeneration(u32 current);
bool8 AtlasActor_HandleMatches(struct AtlasActorHandle reference,
                               struct AtlasActorHandle current, u16 capacity);

/* Field object-event binding is intentionally not declared until a native
 * owner and lifecycle are integrated and verified. */

#endif
