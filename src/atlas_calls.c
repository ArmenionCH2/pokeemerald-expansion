#include "global.h"
#include "atlas_calls.h"

static void Acknowledge(struct AtlasCall *call, unsigned slot)
{
    call->audience[slot / 8] &= ~(1u << (slot % 8));
}

// Generations are shared across voices. Before a reused slot can receive
// anything, remove the previous occupant from every pending audience and
// cancel its own broadcast. Only slot turnover needs the extra scan.
static void BindSlot(struct AtlasCalls *calls, unsigned slot, u32 generation)
{
    struct AtlasCall *voice = &calls->voice[slot];
    if (voice->generation == generation) return;
    if (voice->generation)
        for (unsigned i = 0; i < ATLAS_ACTOR_ROSTER_CAPACITY; i++)
            Acknowledge(&calls->voice[i], slot);
    *voice = (struct AtlasCall){.generation = generation};
}

void AtlasCalls_Cancel(struct AtlasCalls *calls, struct AtlasActorHandle speaker, enum AtlasCallKind kind)
{
    if (speaker.slot >= ATLAS_ACTOR_ROSTER_CAPACITY) return;
    struct AtlasCall *call = &calls->voice[speaker.slot];
    if (speaker.generation == call->generation && call->kind == kind)
    {
        // A speaker can still be a listener for another active voice.
        call->remaining = 0;
        call->kind = ATLAS_CALL_NONE;
    }
}

void AtlasCalls_Tick(struct AtlasCalls *calls)
{
    for (unsigned i = 0; i < ATLAS_ACTOR_ROSTER_CAPACITY; i++)
    {
        struct AtlasCall *call = &calls->voice[i];
        if (call->remaining && !--call->remaining) call->kind = ATLAS_CALL_NONE;
    }
}

bool8 AtlasCalls_Send(struct AtlasCalls *calls, struct AtlasActorHandle speaker,
                     enum AtlasCallKind kind, u8 duration, const u32 *audience)
{
    if (speaker.slot >= ATLAS_ACTOR_ROSTER_CAPACITY || !speaker.generation
     || !duration || kind <= ATLAS_CALL_NONE || kind > ATLAS_CALL_RALLY) return FALSE;
    BindSlot(calls, speaker.slot, speaker.generation);
    struct AtlasCall *call = &calls->voice[speaker.slot];
    // Rally is the lowest-priority advisory. It cannot displace an active
    // voice, refresh itself, or rearm an already acknowledged recipient.
    if (kind == ATLAS_CALL_RALLY && call->remaining) return FALSE;
    // Food cues cannot overwrite an urgent current broadcast, but may
    // replace a lower-priority rally.
    if (kind == ATLAS_CALL_FOOD && call->remaining
     && call->kind != ATLAS_CALL_FOOD && call->kind != ATLAS_CALL_RALLY) return FALSE;
    // Rival warnings share the existing voice and do not reset listeners
    // every time the same frightened actor takes another escape step.
    if (kind == ATLAS_CALL_RIVAL && call->remaining
     && call->kind != ATLAS_CALL_FOOD && call->kind != ATLAS_CALL_RALLY) return FALSE;
    call->kind = kind;
    call->remaining = duration;
    memset(call->audience, 0, sizeof(call->audience));
    for (unsigned i = 0; i < ATLAS_ACTOR_ROSTER_CAPACITY; i++)
    {
        if (i == speaker.slot || !audience[i]) continue;
        BindSlot(calls, i, audience[i]);
        call->audience[i / 8] |= 1u << (i % 8);
    }
    return TRUE;
}

unsigned AtlasCalls_Peek(const struct AtlasCalls *calls, struct AtlasActorHandle speaker,
                         struct AtlasActorHandle listener, enum AtlasCallKind kind)
{
    if (speaker.slot >= ATLAS_ACTOR_ROSTER_CAPACITY || listener.slot >= ATLAS_ACTOR_ROSTER_CAPACITY
     || !speaker.generation || !listener.generation || kind == ATLAS_CALL_NONE) return 0;
    const struct AtlasCall *call = &calls->voice[speaker.slot];
    if (call->generation != speaker.generation || call->kind != kind
     || calls->voice[listener.slot].generation != listener.generation
     || !(call->audience[listener.slot / 8] & (1u << (listener.slot % 8)))) return 0;
    return call->remaining;
}

unsigned AtlasCalls_Receive(struct AtlasCalls *calls, struct AtlasActorHandle speaker,
                            struct AtlasActorHandle listener, enum AtlasCallKind kind)
{
    unsigned remaining = AtlasCalls_Peek(calls, speaker, listener, kind);
    if (remaining) Acknowledge(&calls->voice[speaker.slot], listener.slot);
    return remaining;
}
