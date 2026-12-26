#ifndef GUARD_ATLAS_DUEL_H
#define GUARD_ATLAS_DUEL_H

#include "atlas_actor_identity.h"
#include "atlas_vitals.h"
#include "atlas_tactics.h"

enum { ATLAS_WARNING = 60, ATLAS_WINDUP = 48, ATLAS_RECOVERY = 36 };
enum AtlasDuelPhase { DUEL_IDLE, DUEL_WARNING, DUEL_WINDUP, DUEL_RECOVERY, DUEL_POSITION, DUEL_STAGGER, DUEL_GUARD, DUEL_BLOCK };

struct AtlasAction
{
    u8 phase, remaining, move, lead, steps, missed, committed;
    s8 aimX, aimY;
    u8 targetsSupport;
};

struct AtlasSupport
{
    struct AtlasActorHandle owner;
    struct AtlasAction action;
    s8 x, y;
    u8 active, side, lost, escort, learned; // last byte uses ARM padding
};

enum AtlasEncounterKind { ENCOUNTER_FOOD, ENCOUNTER_BOUNDARY };
enum AtlasNotice { NOTICE_NONE, NOTICE_OPEN, NOTICE_SPENT };

struct AtlasDuel
{
    struct AtlasActorHandle pair[2];
    s8 x[2], y[2]; // Locked tile offsets from the contested world patch.
    // These three bytes were ARM ABI padding; no new live/save allocation.
    u8 active, kind, notice, noticeTicks;
    struct AtlasAction action[2];
    u8 priority, learnedPair; // two 3-bit learned masks in one ARM padding byte
    u16 elapsed;
    u16 dodgeCooldown[2];
    u8 lastDodge[2];
    struct AtlasSupport support;
    s32 anchorX, anchorY;

};

struct AtlasVitals AtlasDuel_Health(const struct AtlasActorSpawnKey *key);
bool8 AtlasDuel_CanTrade(const struct AtlasActorSpawnKey *a, const struct AtlasActorSpawnKey *b);
bool8 AtlasDuel_Hit(const struct AtlasActorSpawnKey *key, unsigned damage);
void AtlasDuel_Busy(const struct AtlasActorSpawnKey *key);
void AtlasDuel_Second(void);
void AtlasDuel_Reset(void);
bool8 AtlasDuel_Care(const struct AtlasActorSpawnKey *key);
bool8 AtlasDuel_Intervene(s16 x, s16 y);
void AtlasDuel_ShowLanding(unsigned slot,u32 generation,const struct AtlasAction *action,unsigned kind);
void AtlasDuel_ShowShot(unsigned slot, u32 generation);
bool8 AtlasDuel_Shot(unsigned slot, u32 generation, int *x, int *y, unsigned *frame);
void AtlasDuel_ShowBar(unsigned slot, u32 generation);
void AtlasDuel_HideLayerOverlays(void);
bool8 AtlasDuel_Bar(unsigned slot, u32 generation, struct AtlasVitals *v, bool8 *charging);

#endif
