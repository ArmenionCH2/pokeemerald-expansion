#ifndef GUARD_ATLAS_FIELD_INTERNAL_H
#define GUARD_ATLAS_FIELD_INTERNAL_H
#include "atlas_behavior.h"
#include "atlas_duel.h"
#include "atlas_calls.h"
#include "atlas_intent.h"
#include "atlas_relations.h"

// Private boundary between field scheduling, native objects and combat.
struct Brain
{
    u32 generation;
    s32 heardX, heardY, seenX, seenY;
    u8 noise, sight, fear, temper, rest, turn;
    struct AtlasIntent intent;
};

static const s8 sX[] = {0,0,0,-1,1};
static const s8 sY[] = {0,1,-1,0,0};

static inline int Distance(int x, int y)
{
    return (x < 0 ? -x : x) + (y < 0 ? -y : y);
}

static inline u8 Toward(int dx, int dy)
{
    if (!dx && !dy) return DIR_NONE;
    return Distance(dx,0) > Distance(0,dy) ? (dx < 0 ? DIR_WEST : DIR_EAST)
                                           : (dy < 0 ? DIR_NORTH : DIR_SOUTH);
}

unsigned AtlasField_Visibility(unsigned layer);
void AtlasField_React(struct Brain *b, unsigned mood);
struct AtlasActorHandle AtlasField_Voice(unsigned i);
void AtlasField_CallPeers(unsigned i, enum AtlasCallKind kind, u8 duration);
// Consume the known voice once. Return only the direction heard at emission.
u8 AtlasField_ReceiveBearing(struct AtlasActorHandle speaker, struct AtlasActorHandle listener,
                             enum AtlasCallKind kind);
struct Brain *AtlasField_Brain(unsigned i);
unsigned AtlasField_Calm(unsigned i, unsigned j);
bool AtlasField_Wary(unsigned i, unsigned j);
struct AtlasCalls *AtlasField_Calls(void);
struct AtlasDuel *AtlasField_Encounter(unsigned slot);
void AtlasField_Claim(struct AtlasDuel *d, unsigned i);
void AtlasField_Withdraw(unsigned i, u8 dir, u8 duration, u8 avoid);
void AtlasField_InjuryCue(unsigned victim,unsigned opponent,unsigned helper,bool conscious);
void AtlasField_Signal(unsigned i, unsigned mood);
bool AtlasCombat_Contains(struct AtlasDuel *duel, unsigned i);
bool AtlasCombat_Supporting(struct AtlasDuel *duel, unsigned i);
bool AtlasCombat_CanWithdraw(struct ObjectEvent *a, int dx, int dy);
void AtlasCombat_Begin(struct AtlasDuel *duel, unsigned defender, unsigned challenger, int x, int y);
void AtlasCombat_BeginContext(struct AtlasDuel *duel, enum AtlasEncounterKind kind, unsigned defender, unsigned challenger, int x, int y);
void AtlasCombat_ReleaseSupport(struct AtlasDuel *duel);
void AtlasCombat_End(struct AtlasDuel *duel);
bool AtlasCombat_TickAt(struct AtlasDuel *duel, struct AtlasActorAdmissionRoster *r, int x, int y);
struct ObjectEvent *AtlasField_Bound(struct AtlasActorAdmissionSlot *slot);
struct ObjectEvent *AtlasField_BoundAnyLayer(struct AtlasActorAdmissionSlot *slot);
bool AtlasField_Blocked(int dx, int dy, void *context);
bool8 AtlasField_Legal(struct ObjectEvent *a, u8 dir);
bool8 AtlasBehavior_RivalryPermit(struct ObjectEvent *a,u8 dir,bool8 walk);
void AtlasBehavior_RivalryClear(unsigned slot);
bool8 AtlasBehavior_GroupPermit(struct ObjectEvent *a,u8 dir,bool8 walk);
void AtlasBehavior_GroupClear(unsigned slot);
bool AtlasField_Sees(struct ObjectEvent *a, int dx, int dy);
bool AtlasField_ClearLane(int x, int y, int dx, int dy, struct ObjectEvent *source, struct ObjectEvent *target);
bool AtlasField_Habitable(struct ObjectEvent *actor, int x, int y);
bool AtlasField_Dry(int x, int y);
void AtlasField_Offset(struct ObjectEvent *a, int dx, int dy);
#endif
