#ifndef GUARD_ATLAS_MOUNT_H
#define GUARD_ATLAS_MOUNT_H

#include "atlas_actor_identity.h"
#include "atlas_transport.h"

#define ATLAS_MOUNT_EXCURSION_RADIUS 48
/* Runtime mode only: not a transport-ability bit or persistent profile. */
#define ATLAS_MOUNT_MODE_DIVE 16

/* Local, voluntary ride in the actual current layer. The caller has already established
 * consent for this exact living, generation-verified individual. */
bool8 AtlasMount_CanRideSpecies(u16 species);
/* Dry requests may choose a ground or reviewed sky carrier. */
bool8 AtlasMount_CanRideSpeciesInMode(u16 species,bool8 water);
bool8 AtlasMount_CanRideSpeciesDiving(u16 species);
bool8 AtlasMount_CanRideSpeciesSky(u16 species);
struct AtlasTransportResult AtlasMount_Assess(unsigned slot, u32 generation);
struct AtlasTransportResult AtlasMount_Try(unsigned slot, u32 generation);
bool8 AtlasMount_Active(void);
/* Active-only wet riding modes share native mounted stride cadence.
 * Diving is the distinct current underwater resident, never a layer change
 * of a surface carrier. */
bool8 AtlasMount_Water(void);
bool8 AtlasMount_Diving(void);
/* Sky is an outdoor surface excursion, not a map/layer transition. */
bool8 AtlasMount_Sky(void);
/* Failure-only recovery at settled field input; refused landing is not recovery. */
bool8 AtlasMount_RecoverSky(void);
/* Before a manual/forced ascent: detach the exact resident at its previous
 * proven position and retire carrier presentation, not a new native spawn.
 * Does not change player breath, layer or tile. */
void AtlasMount_ForceSurface(void);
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
