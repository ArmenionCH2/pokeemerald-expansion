#ifndef GUARD_ATLAS_BEHAVIOR_H
#define GUARD_ATLAS_BEHAVIOR_H
#include "atlas_orchard.h"

struct AtlasActorAdmissionRoster;
struct AtlasActorAdmissionSlot;
struct ObjectEvent *AtlasField_BoundAnyLayer(struct AtlasActorAdmissionSlot *slot);
struct ObjectEvent;
bool8 AtlasBehavior_WaterStep(struct ObjectEvent *actor, s16 x, s16 y);
struct ObjectEvent *AtlasBehavior_Owner(unsigned slot, u32 generation);
bool8 AtlasBehavior_IsOtherLayer(struct ObjectEvent *actor);
void AtlasBehavior_HideEmotes(void);
/* Explicit ordinary greeting or hold-R+press-A voluntary ride request. */
bool8 AtlasBehavior_RideInteract(s16 x,s16 y,bool8 request);
/* Exact current target opportunity for Study and actual first aid. The
 * caller still owns its field input, contact geometry and layer routing. */
bool8 AtlasBehavior_CareReady(unsigned slot,u32 generation);
/* Ordinary adjacent care. Only TENDED consumes A; other nonzero results are
 * observations of a locally visible growing plant, not gameplay actions. */
enum AtlasCropCareResult AtlasBehavior_TendFlower(s16 x,s16 y);
bool8 AtlasBehavior_StudyFlower(s16 x,s16 y);
void AtlasBehavior_ResetRideTrust(void);
void AtlasBehavior_Emote(unsigned slot, u32 generation, unsigned mood);
#include "atlas_roam.h"
struct AtlasBonds;
void AtlasBehavior_LeaveLayer(struct AtlasBonds *history);
unsigned AtlasBehavior_Crop(unsigned bed, s32 px, s32 py, s16 *dx, s16 *dy);
// Graphics are consumers of committed ecology state, never authorities on it.
enum AtlasFoodCue { ATLAS_CUE_BERRY, ATLAS_CUE_LEAF, ATLAS_CUE_LITTER, ATLAS_CUE_AQUATIC, ATLAS_CUE_YIELD, ATLAS_CUE_SURFACE_AQUATIC, ATLAS_CUE_COUNT };
void AtlasFood_Show(unsigned slot,u32 generation,s32 worldX,s32 worldY,enum AtlasFoodCue cue);
void AtlasCrop_Update(s32 px, s32 py);
// Optional denial feedback only; no effect on real stock or care eligibility.
bool8 AtlasCrop_VisibleGrowing(unsigned bed,s16 x,s16 y);
void AtlasBehavior_ResetFarm(void);
void AtlasBehavior_RecordFacing(unsigned id,u8 dir);
void AtlasBehavior_NewResident(u8 id);
void AtlasBehavior_Offscreen(struct AtlasRoam *pool, struct AtlasTrack *t,
                             struct AtlasBonds *history, int x, int y,
                             AtlasRoamPermit permit, void *context);
void AtlasBehavior_Tick(struct AtlasActorAdmissionRoster *roster, s32 px, s32 py,
                        struct AtlasBonds *history, const u8 *residents);
void AtlasBehavior_WorldTick(struct AtlasActorAdmissionRoster *roster,s32 x,s32 y,struct AtlasBonds *h,
                             const u8 *ids,struct AtlasRoam *pool);
/* A single native stride may face a visible combat rival instead of its direction of travel. */
bool8 AtlasBehavior_ActionFacing(struct ObjectEvent *actor, u8 *action, u8 *face, u8 *evadeDir);
bool8 AtlasBehavior_Action(struct ObjectEvent *actor, u8 *action);

#endif
