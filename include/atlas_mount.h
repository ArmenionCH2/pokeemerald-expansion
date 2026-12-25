#ifndef GUARD_ATLAS_MOUNT_H
#define GUARD_ATLAS_MOUNT_H

#include "atlas_actor_identity.h"
#include "atlas_transport.h"

#define ATLAS_MOUNT_EXCURSION_RADIUS 48

/* Local, voluntary surface ride. The caller has already established
 * consent for this exact living, generation-verified individual. */
bool8 AtlasMount_CanRideSpecies(u16 species);
bool8 AtlasMount_CanRideSpeciesInMode(u16 species,bool8 water);
struct AtlasTransportResult AtlasMount_Assess(unsigned slot, u32 generation);
struct AtlasTransportResult AtlasMount_Try(unsigned slot, u32 generation);
bool8 AtlasMount_Active(void);
/* Active-only modality: ordinary swimming and underwater are never mounts. */
bool8 AtlasMount_Water(void);
bool8 AtlasMount_Dismount(void);
/* Transactional resident release uses the same medium, ready terrain and
 * physical clearance as boarding. Ground release retains its prior gate. */
bool8 AtlasMount_ReleasePolicy(u16 species,s16 x,s16 y,s16 nx,s16 ny);
/* Returns 0 for a refused step; otherwise the validated native flat pace.
 * An accepted signed native grade (+1/-1) selects the normal stair action
 * instead of the flat pace. Zero on refusal and on accepted level ground.
 * Called before any move setup, after the ordinary stream/collision gate. */
u8 AtlasMount_Step(u8 direction,s8 *grade);
void AtlasMount_Update(void);
void AtlasMount_OnNativeClear(void);

/* Resident ownership remains with the wildlife pool. Only atlas_mount.c
 * calls these generation-checked transactional operations. */
bool8 AtlasWildlife_CanBeginMount(struct AtlasActorHandle handle, const struct AtlasActorSpawnKey *key);
bool8 AtlasWildlife_BeginMount(struct AtlasActorHandle handle, const struct AtlasActorSpawnKey *key);
bool8 AtlasWildlife_MountPosition(const struct AtlasActorSpawnKey *key);
bool8 AtlasWildlife_EndMount(const struct AtlasActorSpawnKey *key);
void AtlasWildlife_AbandonMount(const struct AtlasActorSpawnKey *key);

#endif
