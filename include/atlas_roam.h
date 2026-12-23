#ifndef GUARD_ATLAS_ROAM_H
#define GUARD_ATLAS_ROAM_H
#include "atlas_actor_identity.h"

enum { ATLAS_TRACKS = 50, ATLAS_RETRACE_TICKS = 180 };
struct AtlasTrack
{
    s32 homeX, homeY;
    s32 x, y;
    u16 species;
    u8 trail;
    u8 steps:3;
    u8 layer:2;
    u8 wait, age;
    bool8 live;
    u8 turn;
};

struct AtlasRoam
{
    struct AtlasTrack tracks[ATLAS_TRACKS];
    u8 cursor, count, phase;
    u32 seed;
    u16 version;
};

_Static_assert(sizeof(struct AtlasTrack)==24, "Resident layout used by emulator");
_Static_assert(__builtin_offsetof(struct AtlasTrack, wait)==20, "Trail/layer ABI");
_Static_assert(sizeof(struct AtlasRoam)==1212, "Shared population budget");
struct AtlasActorSpawnKey AtlasRoam_Key(const struct AtlasRoam *pool, const struct AtlasTrack *t);
s32 AtlasRoam_X(s32 x);
s32 AtlasRoam_Delta(s32 x, s32 origin);
struct AtlasTrack *AtlasRoam_Find(struct AtlasRoam *pool, const struct AtlasActorSpawnKey *key);
struct AtlasTrack *AtlasRoam_Attach(struct AtlasRoam *pool, const struct AtlasActorSpawnKey *key, s32 x, s32 y);
void AtlasRoam_Record(struct AtlasTrack *track, s32 x, s32 y);
// Called for each proposed step. Only a verified trail can cross unloaded tiles.
typedef bool8 (*AtlasRoamPermit)(const struct AtlasTrack *, s32 x, s32 y, bool8 trail, void *context);
bool8 AtlasRoam_InRange(const struct AtlasTrack *t, s32 x, s32 y);
void AtlasRoam_Step(struct AtlasRoam *pool, struct AtlasTrack *track, bool8 awake,
                    unsigned elapsed, AtlasRoamPermit permit, void *context);
struct AtlasTrack *AtlasRoam_Next(struct AtlasRoam *pool);
bool8 AtlasRoam_Occupied(const struct AtlasRoam *pool, s32 x, s32 y);
struct AtlasTrack *AtlasRoam_Near(struct AtlasRoam *pool, s32 x, s32 y);
// Invalid layer is conservatively occupied; a return scan refuses it.
bool8 AtlasRoam_OccupiedLayer(const struct AtlasRoam *pool, s32 x, s32 y, unsigned layer);
struct AtlasTrack *AtlasRoam_NearLayer(struct AtlasRoam *pool, s32 x, s32 y, unsigned layer);
#endif
