#include "global.h"
#include "atlas_species_pose.h"
#include <stdbool.h>
#include "atlas_aquatic.h"
#include "atlas_world.h"
#include "atlas_plan.h"
#include "atlas_geo.h"
#include "atlas_pokemon.h"
#include "atlas_pokemon_bank.h"
#include "atlas_actor_runtime.h"
#include "atlas_behavior.h"
#include "atlas_roam.h"
#include "atlas_relations.h"
#include "atlas_duel.h"
#include "atlas_swim.h"
#include "atlas_climb.h"
#include "atlas_actor_spawn.h"
#include "atlas_mount.h"
#include "atlas_spatial_wildlife.h"
#include "atlas_memory_map_colors.h"
#include "atlas_field_internal.h"
#include "atlas_transport_terrain.h"
#include "atlas_tile_rules.h"
#include "atlas_tiles.h"
#include "follower_npc.h"
#include "atlas_discovery.h"

#include "event_object_movement.h"
#include "fieldmap.h"
#include "script.h"
#include "sprite.h"
#include "decompress.h"
#include "constants/event_object_movement.h"
#include "constants/event_objects.h"

// Position memory survives native culling, never written to flash.
static EWRAM_DATA struct AtlasRoam sRoam = {0};
static EWRAM_DATA struct AtlasSpatialMemory sSpatialMemory={0};
static EWRAM_DATA struct AtlasSpatialFootprint sSpatialFootprint={0};
// One explicit native relocation is awaiting admission. Its retained
// anchor protects it from eviction; this is not a new permanent companion.
static EWRAM_DATA u8 sSpatialArrivalResident=0,sSpatialArrivalWait=0;

const struct AtlasSpatialMemory *AtlasWildlife_SpatialMemory(void){return &sSpatialMemory;}
const struct AtlasSpatialFootprint *AtlasWildlife_SpatialFootprint(void){return &sSpatialFootprint;}
void AtlasWildlife_ResetSpatial(void)
{
    memset(&sSpatialMemory,0,sizeof(sSpatialMemory));
    memset(&sSpatialFootprint,0,sizeof(sSpatialFootprint));
    sSpatialArrivalResident=sSpatialArrivalWait=0;
}
bool8 AtlasWildlife_SpatialSpecies(u16 species)
{
    struct AtlasTransportProfile p;
    return AtlasTransport_Profile(species,&p) && AtlasTransport_ProfileValid(&p)
        && (p.carryModes&ATLAS_TRANSPORT_SPATIAL);
}
_Static_assert(sizeof(sRoam) == 1260, "Roaming + bounded excursion memory budget");
static EWRAM_DATA struct AtlasBonds sBonds = {0};
_Static_assert(sizeof(sBonds)<=100, "Detached relationship budget");
static u16 sScan;
static bool8 sRetryFresh;

static u8 sAttached[ATLAS_ACTOR_ROSTER_CAPACITY];
// A mounted resident is still live in the tracked pool, but owns no native
// object. Its presentation is a separately owned carrier sprite. The pin
// prevents admission, offscreen movement and eviction while carrying.
static u8 sMountedResident;
static u16 sSurvey;
static bool8 sLayerCooldown, sLayerFault;
// Explicit transaction boundary for field diagnostics; video-frame probes
// can interrupt the reconcile/commit sequence before the logical tick ends.
static EWRAM_DATA volatile bool8 sWildlifeUpdating = FALSE;

void AtlasWildlife_OnNativeRetired(unsigned slot)
{
    if (slot>=ATLAS_ACTOR_ROSTER_CAPACITY) return;
    unsigned id=sAttached[slot];
    if (id && id<=sRoam.count) sRoam.tracks[id-1].live=FALSE;
    sAttached[slot]=0;
}

void AtlasWildlife_OnNativeClear(void)
{
    // Native clear means genuine field teardown, not ordinary chunk
    // streaming (which rebases objects in place). Preserve the final known
    // excursion position for this session; never reconstruct a new birth.
    if (sMountedResident && sMountedResident<=sRoam.count)
    {
        struct AtlasTrack *t=&sRoam.tracks[sMountedResident-1];
        (void)AtlasRoam_ExcursionRelease(&sRoam,t,t->x,t->y);
        t->live=FALSE;
    }
    sMountedResident=0;
    AtlasMount_OnNativeClear();
    for(unsigned i=0;i<ATLAS_ACTOR_ROSTER_CAPACITY;i++)
        AtlasWildlife_OnNativeRetired(i);
}

struct RoamView
{
    s32 px, py;
    int x, y;
    unsigned layer;
};

static bool8 Loaded(int x, int y)
{
    return (unsigned)x<35 && (unsigned)y<34;
}

static bool8 Vacant(int x, int y)
{
    for (unsigned i=0; i<OBJECT_EVENTS_COUNT; i++)
    {
        const struct ObjectEvent *a=&gObjectEvents[i];
        if (a->active && ((a->currentCoords.x==x && a->currentCoords.y==y)
                       || (a->previousCoords.x==x && a->previousCoords.y==y))) return FALSE;
    }
    return TRUE;
}

static bool8 PermitStep(const struct AtlasTrack *t, s32 x, s32 y, bool8 trail, void *context)
{
    const struct RoamView *view=context;
    int nx=view->x+AtlasRoam_Delta(x,view->px), ny=view->y+y-view->py;
    int ox=view->x+AtlasRoam_Delta(t->x,view->px), oy=view->y+t->y-view->py;
    if (!Loaded(nx,ny)) return trail;
    if (!AtlasField_SurfaceLayer(t->species,nx,ny,t->layer)
     || (view->layer==t->layer && !Vacant(nx,ny))) return FALSE;
    if (!Loaded(ox,oy)) return trail;
    return !AtlasStream_Grade(gBackupMapLayout.map,ox,oy,nx,ny);
}

/* A candidate can acquire the special bank context only through current
 * native map/ready stream agreement. Keep both survey and visible
 * admission on the same selector. An unknown bank is deferred, not
 * materialized as a different resident, when the affinity could apply. */
static bool8 SelectReadyBirth(s32 wx,s32 wy,int lx,int ly,const struct AtlasCell *cell,
                                unsigned layer,struct AtlasPokemonSpawn *spawn)
{
    if (AtlasPokemon_FreshwaterAffinity(wx,wy,gAtlasWorldSeed,cell,layer))
    {
        static const s8 dx[]={-1,1,0,0},dy[]={0,0,-1,1};
        u16 entry,sem;
        if (!AtlasStream_ReadLocalSemantics(gBackupMapLayout.map,lx,ly,&entry,&sem)
         || (entry&0xc00) || (sem&3)!=ATLAS_DRY) return FALSE;
        u16 entries[4]={0},semantics[4]={0};unsigned ready=0;
        for (unsigned i=0;i<4;i++)
            if (AtlasStream_ReadLocalSemantics(gBackupMapLayout.map,lx+dx[i],ly+dy[i],
                                               &entries[i],&semantics[i])) ready|=1u<<i;
        enum AtlasBankEvidence bank=AtlasPokemon_BankEvidence(entries,semantics,ready);
        if (bank==ATLAS_BIRTH_BANK_UNKNOWN) return FALSE;
        if (bank==ATLAS_BIRTH_BANK_FRESHWATER)
            return AtlasPokemon_SelectHabitatLayer(wx,wy,gAtlasWorldSeed,cell,ATLAS_PLAN_SEA,
                layer,ATLAS_MICROHABITAT_FRESHWATER_BANK,spawn);
    }
    return AtlasPokemon_SelectWorldLayer(wx,wy,gAtlasWorldSeed,cell,layer,spawn);
}

// Sample one already loaded tile outside the admission window when no
// fresh admission needs a terrain sample. Never evict a known individual for a survey.
static void Survey(const struct RoamView *view, u16 version)
{
    if (sRoam.count==ATLAS_TRACKS) return;
    unsigned tile=sSurvey;
    sSurvey+=137;
    if (sSurvey>=35*34) sSurvey-=35*34;
    int x=tile%35, y=tile/35;
    int dx=x-view->x, dy=y-view->y;
    if (dx>=-7 && dx<=7 && dy>=-5 && dy<=5) return;
    s32 wx=AtlasRoam_X(view->px+dx), wy=view->py+dy;
    if (!AtlasPokemon_IsCandidateLayer(wx,wy,gAtlasWorldSeed,view->layer) || !Vacant(x,y)
     || AtlasRoam_OccupiedLayer(&sRoam,wx,wy,view->layer)) return;
    struct AtlasCell cell;
    struct AtlasPokemonSpawn spawn;
    struct AtlasActorSpawnKey key;
    AtlasTerrain_Sample(wx,wy,&cell);
    if (!SelectReadyBirth(wx,wy,x,y,&cell,view->layer,&spawn)
     || !AtlasPokemon_BirthTileAllowed(spawn.species, MapGridGetMetatileIdAt(x,y))
     || !AtlasField_SurfaceLayer(spawn.species,x,y,view->layer)
     || !AtlasActor_MakeSpawnKeyLayer(&key,gAtlasWorldSeed,wx,wy,spawn.species,version,view->layer)
     || AtlasRoam_Find(&sRoam,&key)) return;
    struct AtlasTrack *t=AtlasRoam_Attach(&sRoam,&key,wx,wy);
    if (t) t->live=FALSE;
}

static void UpdateTracks(struct AtlasActorAdmissionRoster *r, struct RoamView *view, u16 version)
{
    if (sRoam.count && (sRoam.seed!=gAtlasWorldSeed
                     || sRoam.version!=version))
    {
        sMountedResident=0;
        AtlasWildlife_ResetSpatial();
        memset(&sRoam,0,sizeof(sRoam));
        AtlasBehavior_ResetFarm();
        memset(&sBonds,0,sizeof(sBonds));
        memset(sAttached,0,sizeof(sAttached));
        sScan=sSurvey=sRetryFresh=0;
        sLayerFault=FALSE;
    }
    // Reconcile only the native slots. Index zero means no cached binding.
    for (unsigned i=0; i<ATLAS_ACTOR_ROSTER_CAPACITY; i++)
        if (sAttached[i]) sRoam.tracks[sAttached[i]-1].live=FALSE;
    for (unsigned i=0; i<ATLAS_ACTOR_ROSTER_CAPACITY; i++)
    {
        struct AtlasActorAdmissionSlot *slot=&r->slots[i];
        struct AtlasTrack *t=sAttached[i] ? &sRoam.tracks[sAttached[i]-1] : NULL;
        sAttached[i]=0;
        if (slot->state==ATLAS_ACTOR_EMPTY) continue;
        if (t)
        {
            struct AtlasActorSpawnKey cached=AtlasRoam_Key(&sRoam,t);
            if (!AtlasActor_SpawnKeyEquals(&cached,&slot->key)) t=NULL;
        }
        if (!t)
            t=AtlasRoam_Find(&sRoam,&slot->key);
        if (!t) continue;
        sAttached[i]=1+(t-sRoam.tracks);
        t->live=TRUE;
        struct ObjectEvent *a=AtlasField_BoundAnyLayer(slot);
        if (!a) continue;
        AtlasBehavior_RecordFacing(sAttached[i],a->facingDirection);
        if (a->singleMovementActive) continue;
        int dx=a->currentCoords.x-view->x, dy=a->currentCoords.y-view->y;
        if (view->py+dy>=-ATLAS_WORLD_HALF_HEIGHT && view->py+dy<ATLAS_WORLD_HALF_HEIGHT)
            AtlasRoam_Record(t,view->px+dx,view->py+dy);
    }

}

static bool8 SpatialDryPad(s16 x,s16 y,u16 *semantic)
{
    u16 entry,sem;
    if(!Loaded(x,y) || !AtlasStream_ReadLocalSemantics(gBackupMapLayout.map,x,y,&entry,&sem)
       || (entry&0xC00) || (sem&3)!=ATLAS_DRY
       || (entry&0xF000)!=PACK_ELEVATION(3) || MapGridGetCollisionAt(x,y)
       || MapGridGetElevationAt(x,y)!=3 || AtlasSwim_RequiresStroke(x,y))return FALSE;
    unsigned role=AtlasRules_Placement(entry);
    if ((role!=ATLAS_SINGLE && role!=ATLAS_CONTOUR) || AtlasTiles_IsCliff(entry&1023))return FALSE;
    if(semantic)*semantic=sem;
    return TRUE;
}

static void SpatialObserve(struct AtlasActorAdmissionRoster *r,const struct RoamView *v,u16 version)
{
    if (sSpatialMemory.seed!=gAtlasWorldSeed || sSpatialMemory.version!=version
        || sSpatialFootprint.seed!=gAtlasWorldSeed || sSpatialFootprint.version!=version)
    {
        AtlasSpatialMemory_Reset(&sSpatialMemory,gAtlasWorldSeed,version);
        AtlasSpatialFootprint_Reset(&sSpatialFootprint,gAtlasWorldSeed,version);
    }
    AtlasSpatialMemory_Advance(&sSpatialMemory,1);
    AtlasSpatialFootprint_Advance(&sSpatialFootprint,1);
    if (v->layer!=ATLAS_LAYER_SURFACE)return;
    for (unsigned i=0;i<ATLAS_ACTOR_ROSTER_CAPACITY;i++)
    {
        struct AtlasActorAdmissionSlot *a=&r->slots[i];
        if (a->state!=ATLAS_ACTOR_LIVE || !sAttached[i]
            || !AtlasWildlife_SpatialSpecies(a->key.species))continue;
        struct ObjectEvent *mon=AtlasField_Bound(a);
        if (!mon || mon->singleMovementActive || mon->heldMovementActive || mon->frozen
            || mon->currentCoords.x!=mon->previousCoords.x || mon->currentCoords.y!=mon->previousCoords.y)continue;
        s16 gx=mon->currentCoords.x,gy=mon->currentCoords.y;
        u16 entry,sem;
        if (!Loaded(gx,gy) || !AtlasStream_ReadLocalSemantics(gBackupMapLayout.map,gx,gy,&entry,&sem)
            || (entry&0xC00) || (sem&3)!=ATLAS_DRY || MapGridGetCollisionAt(gx,gy)
            || !AtlasField_SurfaceLayer(a->key.species,gx,gy,ATLAS_LAYER_SURFACE))continue;
        s32 x=AtlasRoam_X(v->px+gx-v->x);
        s32 y=v->py+gy-v->y;
        // Store terrain only at the actual settled native actor tile; no
        // map sampler, predicted route, player's sight radius or adjacent
        // geography is consulted for this personal footprint.
        u8 terrain=AtlasMemoryMap_Classify(entry,sem);
        if (!terrain)continue;
        AtlasSpatialFootprint_Observe(&sSpatialFootprint,&a->key,x,y,terrain);
        if (SpatialDryPad(gx,gy,NULL))
            AtlasSpatialMemory_Observe(&sSpatialMemory,&a->key,x,y);
    }
}

static unsigned CurrentLayer(void);

static struct AtlasTrack *MountedTrack(const struct AtlasActorSpawnKey *key)
{
    if (!key || !sMountedResident || sMountedResident>sRoam.count)
        return NULL;
    struct AtlasTrack *t=&sRoam.tracks[sMountedResident-1];
    struct AtlasActorSpawnKey cached=AtlasRoam_Key(&sRoam,t);
    return t->live && AtlasRoam_ExcursionActive(&sRoam,t)
        && AtlasActor_SpawnKeyEquals(key,&cached) ? t : NULL;
}

// CameraUpdate completes chunk rebasing before this adapter runs.
// A save-local/player-coordinate disagreement is never treated as travel.
static bool8 SettledMountPlayer(s32 *x,s32 *y)
{
    if (gPlayerAvatar.objectEventId>=OBJECT_EVENTS_COUNT || !gSaveBlock1Ptr)return FALSE;
    const struct ObjectEvent *p=&gObjectEvents[gPlayerAvatar.objectEventId];
    if (!p->active || !p->isPlayer || p->singleMovementActive
        || p->currentCoords.x!=p->previousCoords.x || p->currentCoords.y!=p->previousCoords.y
        || p->currentCoords.x!=gSaveBlock1Ptr->pos.x+MAP_OFFSET
        || p->currentCoords.y!=gSaveBlock1Ptr->pos.y+MAP_OFFSET)return FALSE;
    AtlasWorld_GetPosition(x,y);
    return (u32)*x<ATLAS_WORLD_WIDTH && *y>=-ATLAS_WORLD_HALF_HEIGHT && *y<ATLAS_WORLD_HALF_HEIGHT;
}

bool8 AtlasWildlife_MountPosition(const struct AtlasActorSpawnKey *key)
{
    struct AtlasTrack *t=MountedTrack(key);
    if (!t || !AtlasWorld_IsActive() || AtlasWorld_InCave()
        || key->layer!=CurrentLayer() || key->worldSeed!=gAtlasWorldSeed
        || key->generationVersion!=AtlasWorld_Generation()
        || gPlayerAvatar.objectEventId>=OBJECT_EVENTS_COUNT) return FALSE;
    const struct ObjectEvent *p=&gObjectEvents[gPlayerAvatar.objectEventId];
    if (!p->active || !p->isPlayer) return FALSE;
    // Share the discovery system's native completed-tile receipt. Holding
    // a direction may already claim the next destination while the prior
    // step is complete, so use previousCoords for that verified cardinal
    // stride. Camera rebases both coordinates; save-local must match one.
    if (!gSaveBlock1Ptr || (u16)gSaveBlock1Ptr->pos.x>=ATLAS_CHUNK_SIZE
        || (u16)gSaveBlock1Ptr->pos.y>=ATLAS_CHUNK_SIZE)return TRUE;
    s16 sx=gSaveBlock1Ptr->pos.x+MAP_OFFSET,sy=gSaveBlock1Ptr->pos.y+MAP_OFFSET;
    unsigned action=p->movementActionId;
    bool8 cardinal=(action>=MOVEMENT_ACTION_WALK_NORMAL_DOWN && action<=MOVEMENT_ACTION_WALK_NORMAL_RIGHT)
        || (action>=MOVEMENT_ACTION_WALK_FAST_DOWN && action<=MOVEMENT_ACTION_WALK_FAST_RIGHT)
        || (action>=MOVEMENT_ACTION_WALK_FASTER_DOWN && action<=MOVEMENT_ACTION_WALK_FASTER_RIGHT)
        || (action>=MOVEMENT_ACTION_RIDE_WATER_CURRENT_DOWN && action<=MOVEMENT_ACTION_RIDE_WATER_CURRENT_RIGHT)
        || (action>=MOVEMENT_ACTION_WALK_SLOW_STAIRS_DOWN && action<=MOVEMENT_ACTION_WALK_SLOW_STAIRS_RIGHT);
    s32 gx,gy;
    if (!AtlasDiscovery_OccupiedTile(p->previousCoords.x,p->previousCoords.y,
        p->currentCoords.x,p->currentCoords.y,sx,sy,cardinal,
        !p->singleMovementActive && gPlayerAvatar.tileTransitionState!=T_TILE_TRANSITION,
        &gx,&gy) || !Loaded(gx,gy))return TRUE;
    s32 x,y;
    AtlasWorld_GetPosition(&x,&y);
    if ((u32)x>=ATLAS_WORLD_WIDTH || y< -ATLAS_WORLD_HALF_HEIGHT || y>=ATLAS_WORLD_HALF_HEIGHT)
        return FALSE;
    return AtlasRoam_ExcursionMove(&sRoam,t,AtlasRoam_X(x+gx-sx),y+gy-sy);
}

void AtlasWildlife_AbandonMount(const struct AtlasActorSpawnKey *key)
{
    struct AtlasTrack *t=MountedTrack(key);
    if (t)
    {
        (void)AtlasRoam_ExcursionRelease(&sRoam,t,t->x,t->y);
        t->live=FALSE;
        sMountedResident=0;
        // Emergency ascent retires presentation at the last committed
        // point. Keep the detached resident in its original exact layer.
        // Defer the next admission until queued sprite copies drain.
        sLayerCooldown=TRUE;
    }
}

bool8 AtlasWildlife_CanBeginMount(struct AtlasActorHandle handle,const struct AtlasActorSpawnKey *key)
{
    struct AtlasActorAdmissionRoster *r=AtlasActorRuntime_PeekRoster();
    if (!r || !key || sWildlifeUpdating || sMountedResident || sSpatialArrivalResident
        || handle.slot>=ATLAS_ACTOR_ROSTER_CAPACITY || !AtlasWorld_IsActive()
        || AtlasWorld_InCave() || key->layer!=CurrentLayer()
        || key->worldSeed!=gAtlasWorldSeed || key->generationVersion!=AtlasWorld_Generation())
        return FALSE;
    const struct AtlasActorAdmissionSlot *slot=&r->slots[handle.slot];
    unsigned resident=sAttached[handle.slot];
    if (slot->generation!=handle.generation || slot->state!=ATLAS_ACTOR_LIVE
        || !slot->bound || !AtlasActor_SpawnKeyEquals(&slot->key,key)
        || !resident || resident>sRoam.count)return FALSE;
    const struct AtlasTrack *t=&sRoam.tracks[resident-1];
    struct AtlasActorSpawnKey cached=AtlasRoam_Key(&sRoam,t);
    if (!t->live || !AtlasActor_SpawnKeyEquals(&cached,key)
        || !AtlasRoam_ExcursionAvailable(&sRoam,t))return FALSE;
    const struct ObjectEvent *mon=AtlasBehavior_Owner(handle.slot,handle.generation);
    s32 px,py;
    if (!mon || mon->singleMovementActive || mon->currentCoords.x!=mon->previousCoords.x
        || mon->currentCoords.y!=mon->previousCoords.y || !SettledMountPlayer(&px,&py))return FALSE;
    const struct ObjectEvent *p=&gObjectEvents[gPlayerAvatar.objectEventId];
    int dx=mon->currentCoords.x-p->currentCoords.x,dy=mon->currentCoords.y-p->currentCoords.y;
    s32 wx=AtlasRoam_X(px+dx),wy=py+dy;
    // Synchronize only a stationary verified native carrier; its completed
    // world location must already be known by ordinary track reconciliation.
    return (dx<0?-dx:dx)+(dy<0?-dy:dy)==1 && t->x==wx && t->y==wy;
}

bool8 AtlasWildlife_BeginMount(struct AtlasActorHandle handle, const struct AtlasActorSpawnKey *key)
{
    if (!AtlasWildlife_CanBeginMount(handle,key))return FALSE;
    struct AtlasActorAdmissionRoster *r=AtlasActorRuntime_PeekRoster();
    struct AtlasActorAdmissionSlot *slot=&r->slots[handle.slot];
    unsigned resident=sAttached[handle.slot];
    struct AtlasTrack *t=&sRoam.tracks[resident-1];
    s32 px,py;
    if (!SettledMountPlayer(&px,&py))return FALSE;
    struct AtlasActorNativeBinding old=slot->binding;
    if (old.objectEventId>=OBJECT_EVENTS_COUNT || old.spriteId>=MAX_SPRITES
        || !AtlasRoam_ExcursionBegin(&sRoam,t))return FALSE;
    sWildlifeUpdating=TRUE;
    bool8 ok=AtlasActorSpawn_TryRetireBound(r,handle)==ATLAS_ACTOR_RETIRE_COMPLETED
        && !gObjectEvents[old.objectEventId].active && !gSprites[old.spriteId].inUse;
    if (ok)
    {
        AtlasWildlife_OnNativeRetired(handle.slot);
        sMountedResident=resident;
        t->live=TRUE;
        // Boarding is one preverified adjacent relocation. No player
        // teleport, and the anchor allocation preceded native retirement.
        ok=AtlasRoam_ExcursionMove(&sRoam,t,px,py);
        if (!ok)AtlasWildlife_AbandonMount(key);
        sLayerCooldown=TRUE;
    }
    else
        (void)AtlasRoam_ExcursionCancel(&sRoam,t);
    sWildlifeUpdating=FALSE;
    return ok;
}

// Ordinary wildlife movement remains unchanged. A previously relocated
// carrier observes its retained local territory in both native and
// detached simulation, never the original distant birth as a new home.
bool8 AtlasWildlife_ExcursionStepAllowed(unsigned slot,s16 x,s16 y)
{
    if (slot>=ATLAS_ACTOR_ROSTER_CAPACITY)return FALSE;
    unsigned id=sAttached[slot];
    if (!id || id>sRoam.count)return TRUE;
    const struct AtlasTrack *t=&sRoam.tracks[id-1];
    if (!AtlasRoam_ExcursionTracked(&sRoam,t))return TRUE;
    if (!gSaveBlock1Ptr || !Loaded(x,y))return FALSE;
    struct AtlasActorAdmissionRoster *r=AtlasActorRuntime_PeekRoster();
    if (!r || !AtlasField_BoundAnyLayer(&r->slots[slot]))return FALSE;
    struct AtlasActorSpawnKey cached=AtlasRoam_Key(&sRoam,t);
    if (!AtlasActor_SpawnKeyEquals(&cached,&r->slots[slot].key))return FALSE;
    s32 px,py;
    AtlasWorld_GetPosition(&px,&py);
    s32 wx=AtlasRoam_X(px+x-(gSaveBlock1Ptr->pos.x+MAP_OFFSET));
    s32 wy=py+y-(gSaveBlock1Ptr->pos.y+MAP_OFFSET);
    return AtlasRoam_InRange(&sRoam,t,wx,wy);
}

static unsigned CurrentLayer(void)
{
    return AtlasSwim_Submerged()?ATLAS_LAYER_UNDERWATER:ATLAS_LAYER_SURFACE;
}

static bool8 HasOtherLayer(const struct AtlasActorAdmissionRoster *r,unsigned layer)
{
    if(!r)return FALSE;
    for(unsigned i=0;i<ATLAS_ACTOR_ROSTER_CAPACITY;i++)
        if(r->slots[i].state!=ATLAS_ACTOR_EMPTY && r->slots[i].key.layer!=layer)return TRUE;
    return FALSE;
}

// Preflight every outgoing generation before changing breath. The actual
// retirement repeats native identity validation and uses flag-free removal.
// An unfinished pending reservation is not evidence of a removable actor.
static bool8 ChangeLayer(unsigned target)
{
    if(sMountedResident || !AtlasActor_LayerValid(target) || !AtlasWorld_IsActive() || AtlasWorld_InCave()
     || !gAtlasPlanReady || !gSaveBlock1Ptr || gPlayerAvatar.objectEventId>=OBJECT_EVENTS_COUNT
     || !gObjectEvents[gPlayerAvatar.objectEventId].active)return FALSE;
    struct AtlasActorAdmissionRoster *r=AtlasActorRuntime_PeekRoster();
    if(!r)
    {
        sLayerCooldown=TRUE;sScan=sSurvey=sRetryFresh=0;return TRUE;
    }
    for(unsigned i=0;i<ATLAS_ACTOR_ROSTER_CAPACITY;i++)
    {
        struct AtlasActorAdmissionSlot *slot=&r->slots[i];
        if(slot->state==ATLAS_ACTOR_EMPTY || slot->key.layer==target)continue;
        if(sLayerFault || slot->state!=ATLAS_ACTOR_LIVE || !slot->bound
         || !AtlasField_BoundAnyLayer(slot))return FALSE;
        struct AtlasActorRemovalReceipt receipt;
        u8 sprite;
        if(slot->binding.mapNum!=gSaveBlock1Ptr->location.mapNum
         || slot->binding.mapGroup!=gSaveBlock1Ptr->location.mapGroup
         || !AtlasActorRuntime_CaptureBound(slot->binding.objectEventId,slot->binding.spriteId,slot->localId,
                                                 slot->binding.mapNum,slot->binding.mapGroup,&receipt)
         || receipt.handle.slot!=i || receipt.handle.generation!=slot->generation
         || !AtlasTryCaptureTransientSpawnReceipt(slot->binding.objectEventId,slot->localId,
                                     slot->binding.mapNum,slot->binding.mapGroup,&sprite)
         || sprite!=slot->binding.spriteId)return FALSE;
    }
    s32 x,y;
    AtlasWorld_GetPosition(&x,&y);
    struct RoamView view={AtlasRoam_X(x),y,gSaveBlock1Ptr->pos.x+MAP_OFFSET,gSaveBlock1Ptr->pos.y+MAP_OFFSET,CurrentLayer()};
    UpdateTracks(r,&view,AtlasWorld_Generation());
    AtlasBehavior_LeaveLayer(&sBonds);
    AtlasDuel_HideLayerOverlays();
    AtlasBehavior_HideEmotes();
    // Wait for VBlank to drain any queued copy into the retired tile range
    // before allocating a replacement actor, even when the layer is empty.
    sLayerCooldown=TRUE;
    sScan=sSurvey=sRetryFresh=0;
    for(unsigned i=0;i<ATLAS_ACTOR_ROSTER_CAPACITY;i++)
    {
        struct AtlasActorAdmissionSlot *slot=&r->slots[i];
        if(slot->state==ATLAS_ACTOR_EMPTY || slot->key.layer==target)continue;
        struct AtlasActorNativeBinding old=slot->binding;
        struct AtlasActorHandle handle={.generation=slot->generation,.slot=i};
        if(AtlasActorSpawn_TryRetireBound(r,handle)!=ATLAS_ACTOR_RETIRE_COMPLETED
         || gObjectEvents[old.objectEventId].active || gSprites[old.spriteId].inUse)
        {
            sLayerFault=TRUE;
            return FALSE;
        }
        AtlasWildlife_OnNativeRetired(i);
    }
    sLayerFault=FALSE;
    return TRUE;
}

bool8 AtlasWildlife_ChangeLayer(unsigned target)
{
    if(sWildlifeUpdating)return FALSE;
    sWildlifeUpdating=TRUE;
    bool8 result=ChangeLayer(target);
    sWildlifeUpdating=FALSE;
    return result;
}

// A forced ascent must not leave the player underwater if native ownership
// unexpectedly fails. Do not retry a stale handle. Hide only exact owners,
// gate their movement/collision/interaction, and wait for normal native cull.
static void GuardOtherLayer(struct AtlasActorAdmissionRoster *r,unsigned layer)
{
    if(!sLayerFault)
    {
        AtlasBehavior_LeaveLayer(&sBonds);
        sLayerFault=TRUE;
    }
    for(unsigned i=0;i<ATLAS_ACTOR_ROSTER_CAPACITY;i++)
        if(r->slots[i].key.layer!=layer)
        {
            struct ObjectEvent *a=AtlasField_BoundAnyLayer(&r->slots[i]);
            if(a)gSprites[a->spriteId].invisible=TRUE;
        }
    AtlasDuel_HideLayerOverlays();
    AtlasBehavior_HideEmotes();
}

// SpawnSpecialObjectEvent may return a live object even if its sheet
// could not be loaded. Mirror LoadSheetGraphicsInfo's prefix allocation
// before reserving an actor. Existing sheets and palettes can be shared.
static bool8 HasGraphicsSpace(u16 graphicsId)
{
    const struct ObjectEventGraphicsInfo *info = GetObjectEventGraphicsInfo(graphicsId);
    if (IndexOfSpritePaletteTag(graphicsId) == 0xFF && IndexOfSpritePaletteTag(TAG_NONE) == 0xFF)
        return FALSE;

    if (AtlasSpeciesPose_Neutral(graphicsId))
        return CanAllocSpriteTiles(info->size / TILE_SIZE_4BPP);
    if (info->compressed)
    {
        u16 tag = info->tileTag == TAG_NONE ? COMP_OW_TILE_TAG_BASE + graphicsId : info->tileTag;
        if (IndexOfSpriteTileTag(tag) != 0xFF)
            return TRUE;
        if (IndexOfSpriteTileTag(TAG_NONE) == 0xFF)
            return FALSE;
        if (IsCompressedData(info->images->data))
        {
            u32 bytes = GetDecompressedDataSize(info->images->data);
            u32 prefix = 1u << GetSpanPerImage(info->oam->shape, info->oam->size);
            return CanAllocSpriteTiles(bytes / TILE_SIZE_4BPP + prefix);
        }
    }
    return CanAllocSpriteTiles(info->size / TILE_SIZE_4BPP);
}

/* Source and both independently ready arrival cells are checked again at
 * confirmation, not merely when the choice was displayed. Venue is local
 * surface, exact individual, real observed memory, and strictly dry.
 * No map pin, offscreen habitat, GEO search or speculative generated tile
 * can act as a destination. */
bool8 AtlasWildlife_SpatialCanRelocate(struct AtlasActorHandle handle,const struct AtlasActorSpawnKey *key,
                                      s32 x,s32 y,s32 companionX,s32 companionY)
{
    struct AtlasActorAdmissionRoster *r=AtlasActorRuntime_PeekRoster();
    if (!r || !key || sWildlifeUpdating || sMountedResident || sSpatialArrivalResident
        || AtlasMount_Active() || AtlasSwim_Submerged() || AtlasWorld_InCave() || PlayerHasFollowerNPC()
        || !AtlasWorld_IsActive() || !gAtlasPlanReady || handle.slot>=ATLAS_ACTOR_ROSTER_CAPACITY
        || key->worldSeed!=gAtlasWorldSeed || key->generationVersion!=AtlasWorld_Generation()
        || key->layer!=ATLAS_LAYER_SURFACE || !AtlasWildlife_SpatialSpecies(key->species)
        || !AtlasBehavior_SpatialWilling(handle,key))return FALSE;
    const struct AtlasActorAdmissionSlot *slot=&r->slots[handle.slot];
    unsigned resident=sAttached[handle.slot];
    if (!resident || resident>sRoam.count || slot->state!=ATLAS_ACTOR_LIVE
        || slot->generation!=handle.generation || !AtlasActor_SpawnKeyEquals(&slot->key,key))return FALSE;
    struct AtlasTrack *t=&sRoam.tracks[resident-1];
    struct AtlasActorSpawnKey tracked=AtlasRoam_Key(&sRoam,t);
    if (!t->live || !AtlasActor_SpawnKeyEquals(&tracked,key)
        || !AtlasRoam_ExcursionAvailable(&sRoam,t))return FALSE;
    bool8 remembered=FALSE;
    for (unsigned i=0;i<ATLAS_SPATIAL_PLACES;i++)
    {
        struct AtlasSpatialPlace place;
        if (AtlasSpatialMemory_Get(&sSpatialMemory,key,i,&place)
            && place.strength>=ATLAS_SPATIAL_MIN_DESTINATION_STRENGTH
            && place.x==companionX && place.y==companionY)remembered=TRUE;
    }
    struct AtlasSpatialFootprintCell footprint;
    if (!remembered || !AtlasSpatialFootprint_Find(&sSpatialFootprint,key,companionX,companionY,&footprint)
        || footprint.strength<ATLAS_SPATIAL_MIN_DESTINATION_STRENGTH
        || (u32)x>=ATLAS_WORLD_WIDTH || (u32)companionX>=ATLAS_WORLD_WIDTH
        || y< -ATLAS_WORLD_HALF_HEIGHT || y>=ATLAS_WORLD_HALF_HEIGHT
        || companionY< -ATLAS_WORLD_HALF_HEIGHT || companionY>=ATLAS_WORLD_HALF_HEIGHT
        || Distance(AtlasRoam_Delta(x,companionX),y-companionY)!=1
        || Distance(AtlasRoam_Delta(t->x,companionX),t->y-companionY)<3
        || !AtlasRoam_ExcursionWithin(t->x,t->y,companionX,companionY,ATLAS_SPATIAL_LOCAL_RADIUS))return FALSE;
    s32 px,py;
    if (!SettledMountPlayer(&px,&py) || Distance(AtlasRoam_Delta(x,px),y-py)<3)return FALSE;
    struct ObjectEvent *mon=AtlasBehavior_Owner(handle.slot,handle.generation);
    if (!mon || mon->singleMovementActive || mon->heldMovementActive
        || mon->currentCoords.x!=mon->previousCoords.x || mon->currentCoords.y!=mon->previousCoords.y
        || t->x!=AtlasRoam_X(px+mon->currentCoords.x-gSaveBlock1Ptr->pos.x-MAP_OFFSET)
        || t->y!=py+mon->currentCoords.y-gSaveBlock1Ptr->pos.y-MAP_OFFSET)return FALSE;
    s32 ax=gSaveBlock1Ptr->pos.x+MAP_OFFSET+AtlasRoam_Delta(x,px);
    s32 ay=gSaveBlock1Ptr->pos.y+MAP_OFFSET+y-py;
    s32 bx=gSaveBlock1Ptr->pos.x+MAP_OFFSET+AtlasRoam_Delta(companionX,px);
    s32 by=gSaveBlock1Ptr->pos.y+MAP_OFFSET+companionY-py;
    if (!Loaded(ax,ay)||!Loaded(bx,by))return FALSE;
    u16 as,bs;
    if (!SpatialDryPad(ax,ay,&as) || !SpatialDryPad(bx,by,&bs) || ((as^bs)&0xFF70)
        || !AtlasField_SurfaceLayer(key->species,bx,by,key->layer)
        || !Vacant(ax,ay) || !Vacant(bx,by)
        || AtlasRoam_OccupiedLayer(&sRoam,x,y,key->layer)
        || AtlasRoam_OccupiedLayer(&sRoam,companionX,companionY,key->layer))return FALSE;
    struct AtlasTransportProfile profile;
    struct AtlasTransportReadout read;
    if (!AtlasTransport_Profile(key->species,&profile)
        || !AtlasTransportTerrain_Sample(gBackupMapLayout.map,FALSE,bx,by,ax,ay,&read)
        || !(read.flags&ATLAS_TRANSPORT_READ_CORRIDOR_KNOWN) || !read.corridorWidth
        || read.grade)return FALSE;
    const struct AtlasTransportBody rider={14,4,3,450};
    const struct AtlasTransportTerrain terrain={.flags=ATLAS_TRANSPORT_VERIFIED|ATLAS_TRANSPORT_DRY|ATLAS_TRANSPORT_KNOWN_DESTINATION,
        .clearanceWidthDm=read.corridorWidth*10,.clearanceLengthDm=ATLAS_TRANSPORT_CLEARANCE_OPEN,
        .clearanceHeightDm=ATLAS_TRANSPORT_CLEARANCE_OPEN,.supportHg=ATLAS_TRANSPORT_SUPPORT_UNLIMITED};
    return AtlasTransport_Evaluate(&rider,&profile,&terrain,ATLAS_TRANSPORT_SPATIAL).state!=ATLAS_TRANSPORT_BLOCKED;
}

bool8 AtlasWildlife_SpatialRelocate(struct AtlasActorHandle handle,const struct AtlasActorSpawnKey *key,
                                   s32 x,s32 y,s32 companionX,s32 companionY)
{
    if (!AtlasWildlife_SpatialCanRelocate(handle,key,x,y,companionX,companionY))return FALSE;
    struct AtlasActorAdmissionRoster *r=AtlasActorRuntime_PeekRoster();
    unsigned resident=sAttached[handle.slot];
    struct AtlasTrack *t=&sRoam.tracks[resident-1];
    struct AtlasActorNativeBinding old=r->slots[handle.slot].binding;
    if (old.objectEventId>=OBJECT_EVENTS_COUNT || old.spriteId>=MAX_SPRITES
        || !AtlasRoam_ExcursionBegin(&sRoam,t))return FALSE;
    sWildlifeUpdating=TRUE;
    // Native retirement is authoritative; do not abandon the player on a
    // failed or partially rejected source teardown.
    bool8 ok=AtlasActorSpawn_TryRetireBound(r,handle)==ATLAS_ACTOR_RETIRE_COMPLETED
        && !gObjectEvents[old.objectEventId].active && !gSprites[old.spriteId].inUse;
    if (ok)
    {
        // Retire callback may mark the track detached; the reserved anchor
        // protects its exact otherwise unchanged position until commit.
        AtlasWildlife_OnNativeRetired(handle.slot);
        sLayerCooldown=TRUE; // retire queued native sprite copies before re-admission
        t->live=TRUE;
        ok=AtlasRoam_SpatialCommit(&sRoam,t,companionX,companionY);
        if (ok){sSpatialArrivalResident=resident;sSpatialArrivalWait=120;sLayerCooldown=TRUE;}
        else {t->live=FALSE;(void)AtlasRoam_ExcursionCancel(&sRoam,t);}
    }
    else (void)AtlasRoam_ExcursionCancel(&sRoam,t);
    sWildlifeUpdating=FALSE;
    return ok;
}

/* Restore the same tracked identity at a genuinely adjacent vacant
 * tile in the approved riding medium. Keep the pin and carrier presentation
 * on any failed transaction;
 * never manufacture a new birthplace or release a stale handle. */
bool8 AtlasWildlife_EndMount(const struct AtlasActorSpawnKey *key)
{
    struct AtlasTrack *t=MountedTrack(key);
    if (!t || sWildlifeUpdating || !AtlasWildlife_MountPosition(key)
        || gPlayerAvatar.objectEventId>=OBJECT_EVENTS_COUNT)return FALSE;
    const struct ObjectEvent *p=&gObjectEvents[gPlayerAvatar.objectEventId];
    if (p->currentCoords.x!=p->previousCoords.x || p->currentCoords.y!=p->previousCoords.y)return FALSE;
    struct AtlasActorAdmissionRoster *r=AtlasActorRuntime_PeekRoster();
    if (!r)return FALSE;
    unsigned slot=0;
    while (slot<ATLAS_ACTOR_ROSTER_CAPACITY && r->slots[slot].state!=ATLAS_ACTOR_EMPTY)slot++;
    if (slot==ATLAS_ACTOR_ROSTER_CAPACITY)return FALSE;
    u16 graphicsId=OBJ_EVENT_MON|key->species;
    if (!HasGraphicsSpace(graphicsId))return FALSE;
    unsigned freeObjects=0,freeSprites=0;
    for (unsigned i=0;i<OBJECT_EVENTS_COUNT;i++)freeObjects+=!gObjectEvents[i].active;
    for (unsigned i=0;i<MAX_SPRITES;i++)freeSprites+=!gSprites[i].inUse;
    if (freeObjects<=2 || freeSprites<=4)return FALSE;
    s32 px,py;
    if (!SettledMountPlayer(&px,&py) || t->x!=px || t->y!=py)return FALSE;
    static const s8 dx[]={0,0,-1,1},dy[]={1,-1,0,0};
    for (unsigned i=0;i<4;i++)
    {
        s16 x=p->currentCoords.x+dx[i],y=p->currentCoords.y+dy[i];
        s32 wx=AtlasRoam_X(px+dx[i]),wy=py+dy[i];
        if (!Loaded(x,y) || wy< -ATLAS_WORLD_HALF_HEIGHT || wy>=ATLAS_WORLD_HALF_HEIGHT
            || !Vacant(x,y) || AtlasRoam_OccupiedLayer(&sRoam,wx,wy,key->layer)
            || !AtlasField_SurfaceLayer(key->species,x,y,key->layer))continue;
        if (!AtlasMount_ReleasePolicy(key->species,p->currentCoords.x,p->currentCoords.y,x,y))continue;
        struct ObjectEventTemplate object={0};
        object.x=x-MAP_OFFSET;object.y=y-MAP_OFFSET;
        object.localId=100+slot;object.graphicsId=graphicsId;
        object.kind=OBJ_KIND_NORMAL;object.elevation=MapGridGetElevationAt(x,y);
        object.movementType=MOVEMENT_TYPE_NONE;
        object.movementRangeX=object.movementRangeY=5;
        struct AtlasActorHandle handle;
        struct AtlasActorNativeBinding binding;
        sWildlifeUpdating=TRUE;
        if (!AtlasActorAdmission_Reserve(r,key,object.localId,freeObjects,freeSprites,2,4,&handle))
        {sWildlifeUpdating=FALSE;return FALSE;}
        enum AtlasActorSpawnResult result=AtlasActorSpawn_TryCommitPending(r,handle,&object,&binding);
        if (result==ATLAS_ACTOR_SPAWN_COMMITTED)
        {
            sAttached[slot]=sMountedResident;
            // The native commit is already proven. The token and adjacent
            // position were preflighted, so this cannot allocate or evict.
            (void)AtlasRoam_ExcursionRelease(&sRoam,t,wx,wy);
            sMountedResident=0;
            t->live=TRUE;
            sLayerCooldown=TRUE;
            sWildlifeUpdating=FALSE;
            return TRUE;
        }
        if (result==ATLAS_ACTOR_SPAWN_REJECTED)AtlasActorAdmission_Abort(r,handle);
        sWildlifeUpdating=FALSE;
        return FALSE;
    }
    return FALSE;
}

static void WildlifeTick(void)
{
    struct AtlasActorAdmissionRoster *roster;
    struct AtlasPokemonSpawn spawn;
    struct AtlasActorSpawnKey key;
    struct AtlasActorHandle handle;
    struct AtlasActorNativeBinding binding;
    struct ObjectEventTemplate object = {0};
    struct AtlasCell cell;
    s32 x,y,dx,dy;
    u16 freeObjects=0,freeSprites=0;
    u32 i, slot;
    if (!AtlasWorld_IsActive() || AtlasWorld_InCave() || !gAtlasPlanReady
     || gPlayerAvatar.objectEventId >= OBJECT_EVENTS_COUNT
     || !gObjectEvents[gPlayerAvatar.objectEventId].active) return;
    roster=AtlasActorRuntime_GetRoster();
    unsigned layer=CurrentLayer();
    if(HasOtherLayer(roster,layer)){GuardOtherLayer(roster,layer);return;}
    if(sLayerFault){sLayerFault=FALSE;sLayerCooldown=TRUE;}
    AtlasWorld_GetPosition(&x,&y);
    if (y < -ATLAS_WORLD_HALF_HEIGHT || y >= ATLAS_WORLD_HALF_HEIGHT) return;
    s32 px = AtlasRoam_X(x), py = y;
    u16 version = AtlasWorld_Generation();
    struct RoamView view={px,py,gSaveBlock1Ptr->pos.x+MAP_OFFSET,gSaveBlock1Ptr->pos.y+MAP_OFFSET,layer};
    UpdateTracks(roster,&view,version);
    if(sLayerCooldown){sLayerCooldown=FALSE;return;}
    if(ArePlayerFieldControlsLocked())return;
    SpatialObserve(roster,&view,version);
    // Give explicit arrived companion a reserved first admission before
    // any remote move or anonymous candidate. Bound retries in case a
    // native resource becomes unavailable after reload.
    if (sSpatialArrivalResident)
    {
        if (sSpatialArrivalResident>sRoam.count || !sSpatialArrivalWait
            || sRoam.tracks[sSpatialArrivalResident-1].live
            || layer!=ATLAS_LAYER_SURFACE
            || Distance(AtlasRoam_Delta(sRoam.tracks[sSpatialArrivalResident-1].x,px),
                        sRoam.tracks[sSpatialArrivalResident-1].y-py)>7)
            sSpatialArrivalResident=sSpatialArrivalWait=0;
        else sSpatialArrivalWait--;
    }
    AtlasBehavior_WorldTick(roster,x,y,&sBonds,sAttached,&sRoam);
    struct AtlasTrack *remote=AtlasRoam_Next(&sRoam);
    if (remote && !remote->live && (!sSpatialArrivalResident || remote!=&sRoam.tracks[sSpatialArrivalResident-1]))
        AtlasBehavior_Offscreen(&sRoam,remote,&sBonds,view.x+AtlasRoam_Delta(remote->x,px),
                                view.y+remote->y-py,PermitStep,&view);
    AtlasCrop_Update(x,y);
    for (slot=0;slot<ATLAS_ACTOR_ROSTER_CAPACITY;slot++)
        if (roster->slots[slot].state==ATLAS_ACTOR_EMPTY) break;
    if (sMountedResident)
    {
        // Preserve the three-presentations budget, including the carrier.
        unsigned native=0;
        for (i=0;i<ATLAS_ACTOR_ROSTER_CAPACITY;i++)
            native+=roster->slots[i].state!=ATLAS_ACTOR_EMPTY;
        if (native>=ATLAS_ACTOR_ROSTER_CAPACITY-1)
        {Survey(&view,version);return;}
    }
    if (slot==ATLAS_ACTOR_ROSTER_CAPACITY)
    {
        Survey(&view,version);
        return;
    }
    // A blocked return must never starve fresh habitat candidates.
    struct AtlasTrack *returning = sSpatialArrivalResident ? &sRoam.tracks[sSpatialArrivalResident-1]
        : sRetryFresh ? NULL : AtlasRoam_NearLayer(&sRoam,px,py,layer);
    sRetryFresh = returning != NULL;
    if (returning)
    {
        key = AtlasRoam_Key(&sRoam,returning);
        spawn.graphicsId = OBJ_EVENT_MON | key.species;
        x = returning->x;
        y = returning->y;
        dx = AtlasRoam_Delta(x,px);
        dy = y-py;
    }
    else
    {
        dx=(sScan%15)-7; dy=(sScan/15)-5;
        if (++sScan==165) sScan=0;
        if (dx>=-1 && dx<=1 && dy>=-1 && dy<=1) return;
        if ((s64)x+dx > 2147483647LL || (s64)x+dx < -2147483648LL) return;
        x+=dx; y+=dy;
        if (!AtlasPokemon_IsCandidateLayer(x,y,gAtlasWorldSeed,layer))
        {
            Survey(&view,version);
            return;
        }
        AtlasTerrain_Sample(x,y,&cell);
        if (!SelectReadyBirth(x,y,view.x+dx,view.y+dy,&cell,layer,&spawn)) return;
        if (!AtlasActor_MakeSpawnKeyLayer(&key,gAtlasWorldSeed,x,y,spawn.species,version,layer)) return;
        if (AtlasRoam_Find(&sRoam,&key)) return;
        if (AtlasRoam_OccupiedLayer(&sRoam,key.worldX,y,layer)) return;
    }
    object.x=gSaveBlock1Ptr->pos.x+dx;
    object.y=gSaveBlock1Ptr->pos.y+dy;
    if(sSpatialArrivalResident && !SpatialDryPad(object.x+MAP_OFFSET,object.y+MAP_OFFSET,NULL))return;
    if ((!returning && (!Loaded(object.x+MAP_OFFSET,object.y+MAP_OFFSET)
        || !AtlasPokemon_BirthTileAllowed(key.species, MapGridGetMetatileIdAt(object.x+MAP_OFFSET,object.y+MAP_OFFSET))))
     || !AtlasField_SurfaceLayer(key.species,object.x+MAP_OFFSET,object.y+MAP_OFFSET,layer)
     || !Vacant(object.x+MAP_OFFSET,object.y+MAP_OFFSET)) return;
    for (i=0;i<OBJECT_EVENTS_COUNT;i++)
    {
        if (!gObjectEvents[i].active) freeObjects++;
    }
    for (i=0;i<MAX_SPRITES;i++) if (!gSprites[i].inUse) freeSprites++;
    if (!AtlasRoam_CanAttach(&sRoam,&key,x,y) || !HasGraphicsSpace(spawn.graphicsId)) return;
    object.localId=100+slot;
    object.graphicsId=spawn.graphicsId;
    object.kind=OBJ_KIND_NORMAL;
    object.elevation=MapGridGetElevationAt(object.x+MAP_OFFSET,object.y+MAP_OFFSET);
    object.movementType=MOVEMENT_TYPE_NONE;
    object.movementRangeX=object.movementRangeY=5;
    if (!AtlasActorAdmission_Reserve(roster,&key,object.localId,freeObjects,freeSprites,2,4,&handle)) return;
    enum AtlasActorSpawnResult result = AtlasActorSpawn_TryCommitPending(roster,handle,&object,&binding);
    if (result == ATLAS_ACTOR_SPAWN_COMMITTED)
    {
        struct AtlasTrack *t=AtlasRoam_Attach(&sRoam,&key,x,y);
        if (t)
        {
            sAttached[slot]=1+(t-sRoam.tracks);
            if (sSpatialArrivalResident==sAttached[slot])
            {
                AtlasRoam_SpatialArrived(&sRoam,t);
                sSpatialArrivalResident=sSpatialArrivalWait=0;
            }
            if (!returning)
            {
                AtlasBonds_Evict(&sBonds,sAttached[slot]);
                AtlasBehavior_NewResident(sAttached[slot]);
            }
        }
    }
    else if (result == ATLAS_ACTOR_SPAWN_REJECTED)
        AtlasActorAdmission_Abort(roster,handle);
    // Other failures retain the transaction's conservative ownership policy.
}

void AtlasWildlife_Tick(void)
{
    if(sWildlifeUpdating)return;
    AtlasMount_Update();
    sWildlifeUpdating=TRUE;
    WildlifeTick();
    sWildlifeUpdating=FALSE;
}
