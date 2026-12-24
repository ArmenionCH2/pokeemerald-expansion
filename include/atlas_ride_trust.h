#ifndef GUARD_ATLAS_RIDE_TRUST_H
#define GUARD_ATLAS_RIDE_TRUST_H

#include "atlas_actor_identity.h"

/* Temporary, bounded individual consent history, not party friendship or
 * capture. A greeting needs a separate calm visit as well as elapsed time;
 * passive proximity, failed transport requests and slot reuse earn nothing.
 * Keys are immutable birth identities rather than sprite/object handles. */
enum
{
    ATLAS_RIDE_TRUST_SLOTS = 4,
    ATLAS_RIDE_TRUST_REQUIRED = 3,
    ATLAS_RIDE_TRUST_COOLDOWN = 90,
    ATLAS_RIDE_TRUST_SPACE = 4,
};
enum AtlasRideTrustResult
{
    ATLAS_RIDE_TRUST_REFUSED,
    ATLAS_RIDE_TRUST_WAIT,
    ATLAS_RIDE_TRUST_SAME_VISIT,
    ATLAS_RIDE_TRUST_GREETING,
    ATLAS_RIDE_TRUST_READY,
};

struct AtlasRideTrustEntry
{
    struct AtlasActorSpawnKey key;
    u8 points, cooldown, apart, age;
};

struct AtlasRideTrust
{
    struct AtlasRideTrustEntry entries[ATLAS_RIDE_TRUST_SLOTS];
    u32 seed;
    u16 version;
};

_Static_assert(sizeof(struct AtlasRideTrustEntry)==20, "Bounded individual trust receipt");
_Static_assert(sizeof(struct AtlasRideTrust)==88, "Transient ride consent budget");

void AtlasRideTrust_SetWorld(struct AtlasRideTrust *memory,u32 seed,u16 version);
/* Advance once per ordinary unlocked wildlife tick. near lists verified
 * live keys strictly closer than ATLAS_RIDE_TRUST_SPACE, never speculative
 * actor observations. Absence grants permission for another deliberate
 * greeting; it does not increase points. */
void AtlasRideTrust_Tick(struct AtlasRideTrust *memory,
                         const struct AtlasActorSpawnKey *const *near,unsigned count);
unsigned AtlasRideTrust_Points(const struct AtlasRideTrust *memory,const struct AtlasActorSpawnKey *key);
enum AtlasRideTrustResult AtlasRideTrust_Greet(struct AtlasRideTrust *memory,
                                                const struct AtlasActorSpawnKey *key,bool8 calm);
/* Only after existing injury-care actually succeeded. A single episode
 * cannot establish consent by itself; no point reward for a failed care. */
void AtlasRideTrust_Care(struct AtlasRideTrust *memory,const struct AtlasActorSpawnKey *key);
/* Caller proves native identity and peace; physical fit is a separate gate. A request
 * consumes cooldown even if the subsequent physical/ownership mount refuses.
 * It never changes trust points or asserts companionship. */
enum AtlasRideTrustResult AtlasRideTrust_Request(struct AtlasRideTrust *memory,
                                                  const struct AtlasActorSpawnKey *key,bool8 willing);
#endif
