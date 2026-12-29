#ifndef GUARD_ATLAS_CALLS_H
#define GUARD_ATLAS_CALLS_H

#include "atlas_actor_admission.h"

enum AtlasCallKind
{
    ATLAS_CALL_NONE,
    ATLAS_CALL_ALARM,
    ATLAS_CALL_HELP,
    ATLAS_CALL_STRIKE,
    ATLAS_CALL_RETREAT,
    ATLAS_CALL_FOOD,
    ATLAS_CALL_RIVAL, // I directly observed a threatening rival.
    ATLAS_CALL_RALLY, // I am here; a familiar peer may acknowledge me.
};

// One current intent per actor. Keep a fixed listener bitset per voice,
// using the small layout for native and ten-actor rosters.
enum { ATLAS_RALLY_TICKS = 36, ATLAS_RALLY_DECISIONS = 8 };

enum { ATLAS_AUDIENCE_BYTES = ATLAS_ACTOR_ROSTER_CAPACITY <= 16 ? 2 : 8 };
_Static_assert(ATLAS_ACTOR_ROSTER_CAPACITY <= 8 * ATLAS_AUDIENCE_BYTES, "Voice mask capacity");

struct AtlasCall
{
    u32 generation; // This slot's identity for sending AND receiving.
    u8 audience[ATLAS_AUDIENCE_BYTES];
    u8 kind;
    u8 remaining;
};

struct AtlasCalls
{
    struct AtlasCall voice[ATLAS_ACTOR_ROSTER_CAPACITY];
};

void AtlasCalls_Cancel(struct AtlasCalls *calls, struct AtlasActorHandle speaker, enum AtlasCallKind kind);
void AtlasCalls_Tick(struct AtlasCalls *calls);
// Supply current live generations for listeners in range, zero elsewhere.
// Sending records slot ownership. A replaced actor loses all queued calls.
// False means rejected; the old pending voice and its payload remain intact.
bool8 AtlasCalls_Send(struct AtlasCalls *calls, struct AtlasActorHandle speaker,
                     enum AtlasCallKind kind, u8 duration, const u32 *audience);
// Both return remaining ticks. Only Receive consumes the listener's bit.
unsigned AtlasCalls_Peek(const struct AtlasCalls *calls, struct AtlasActorHandle speaker,
                         struct AtlasActorHandle listener, enum AtlasCallKind kind);
unsigned AtlasCalls_Receive(struct AtlasCalls *calls, struct AtlasActorHandle speaker,
                            struct AtlasActorHandle listener, enum AtlasCallKind kind);

#endif
