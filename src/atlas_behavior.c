#include "global.h"
#include "atlas_actor_runtime.h"
#include "atlas_behavior.h"
#include "atlas_duel.h"
#include "atlas_combat_motion.h"
#include "atlas_calls.h"
#include "atlas_plan.h"
#include "data.h"
#include "follower_helper.h"
#include "atlas_climb.h"
#include "atlas_sight.h"
#include "atlas_swim.h"
#include "event_object_movement.h"
#include "fieldmap.h"
#include "script.h"
#include "sprite.h"
#include "constants/species.h"
#include "constants/event_object_movement.h"
#include "atlas_field_internal.h"
#include "atlas_schedule.h"
#include "atlas_orchard.h"
#include "atlas_activity.h"
#include "atlas_diet.h"
#include "atlas_aquatic.h"
#include "atlas_water_food.h"
#include "atlas_land_food.h"
#include "atlas_world.h"
#include "atlas_social.h"
#include "atlas_group.h"
#include "atlas_relations.h"
#include "atlas_ride_trust.h"
#include "atlas_greeting_feedback.h"
#include "atlas_mount.h"
#include "atlas_spatial.h"
#include "atlas_spatial_wildlife.h"
// The renderer already refreshes this field in its native weather path.
// Read the cached value, never request RTC work for each resident.
extern u8 gTimeOfDay;
// Compile the very same isolated rule exercised by the host contract.
#include "../tools/atlas-rules/response/rule.c"
#include "../tools/atlas-rules/claim/rule.c"

static EWRAM_DATA struct
{
    struct Brain brains[ATLAS_ACTOR_ROSTER_CAPACITY];
    u8 phase;
    bool8 stepping, running;
    u8 rideSprintAlarm[ATLAS_ACTOR_ROSTER_CAPACITY];
} sWild = {0};
_Static_assert(sizeof(sWild) <= (ATLAS_ACTOR_ROSTER_CAPACITY==10 ? 300 : 256), "Wildlife state budget");

// Exact individual, session-only player consent. Native culling and layer
// transitions do not transfer this history to another creature or slot.
static EWRAM_DATA struct AtlasRideTrust sRideTrust = {0};

void AtlasBehavior_ResetRideTrust(void)
{
    memset(&sRideTrust,0,sizeof(sRideTrust));
    memset(sWild.rideSprintAlarm,0,sizeof(sWild.rideSprintAlarm));
    AtlasWildlife_ResetSpatial();
    AtlasSpatial_Reset();
}

static void RideTrustTick(struct AtlasActorAdmissionRoster *r,const struct ObjectEvent *p)
{
    AtlasRideTrust_SetWorld(&sRideTrust,gAtlasWorldSeed,AtlasWorld_Generation());
    const struct AtlasActorSpawnKey *near[ATLAS_ACTOR_ROSTER_CAPACITY];
    unsigned count=0;
    for(unsigned i=0;i<ATLAS_ACTOR_ROSTER_CAPACITY;i++)
    {
        struct AtlasActorAdmissionSlot *slot=&r->slots[i];
        struct ObjectEvent *a=AtlasField_Bound(slot);
        if(a && Distance(a->currentCoords.x-p->currentCoords.x,
                     a->currentCoords.y-p->currentCoords.y)<ATLAS_RIDE_TRUST_SPACE)
            near[count++]=&slot->key;
    }
    AtlasRideTrust_Tick(&sRideTrust,near,count);
}


static int LongitudeDelta(int x)
{
    if (x > ATLAS_WORLD_WIDTH / 2) return x - ATLAS_WORLD_WIDTH;
    if (x < -ATLAS_WORLD_WIDTH / 2) return x + ATLAS_WORLD_WIDTH;
    return x;
}

// One transient, generation-verified request per visible life. Walk 0/1
// denotes pending face/step; 2/3 denotes an accepted native action.
struct RivalryReceipt
{
    u32 ownerGeneration,targetGeneration;
    u8 targetSlot,mode,direction,walk;
};
static EWRAM_DATA struct RivalryReceipt sRivalry[ATLAS_ACTOR_ROSTER_CAPACITY] = {0};
_Static_assert(sizeof(struct RivalryReceipt)==12,"Rivalry request budget");

// Separate one-shot native group movement evidence. No persistent group ID,
// actor allocation, global shared target, or saved group state.
struct GroupReceipt
{
    u32 ownerGeneration,targetGeneration;
    u8 targetSlot,action,direction,state;
};
static EWRAM_DATA struct GroupReceipt sGroup[ATLAS_ACTOR_ROSTER_CAPACITY] = {0};
_Static_assert(sizeof(struct GroupReceipt)==12,"Group request budget");

static u8 GroupStyle(u16 species)
{
    switch (species)
    {
#define ATLAS_GROUP(name,style) case SPECIES_##name: return ATLAS_GROUP_##style;
#include "atlas_group_species.def"
#undef ATLAS_GROUP
    default: return ATLAS_GROUP_SOLITARY;
    }
}

// Keep the original Brain layout used by the fixed-clock mGBA probe.
struct Forager
{
    u16 appetite;
    u8 interest, avoid, quiet;
    /* Reuse the spare half of the old emotion byte. No per-life RAM
     * growth, including the ten-actor host meeting build. */
    u8 priority:4, evidence:4;
};
_Static_assert(FOLLOWER_EMOTION_LENGTH<=16 && sizeof(struct Forager)==sizeof(struct { u16 appetite; u8 oldFields[4]; }),"Perception budget");

enum PatchPhase { DISCOVERED, CONTESTED, FEEDING };
static EWRAM_DATA struct AtlasOrchard sOrchard = {0};
_Static_assert(sizeof(sOrchard)<=292, "Berry beds and resident hunger");
static EWRAM_DATA struct AtlasWaterFood sWaterFood = {0};
static EWRAM_DATA struct AtlasLandFood sLandFood = {0};

// Transient notice, not a target, bond, actor reference or saved identity.
// Native observers retain five bytes; detached residents keep only two.
enum PeerNotice { PEER_NONE, PEER_SEEN, PEER_HEARD_CLASH, PEER_SEEN_CLASH };
struct __attribute__((packed)) PeerMind { u8 cursor,ttl,kind,bearing,distance; };
struct __attribute__((packed)) DetachedMind { u8 cursor:6, danger:2; u8 flags; };
_Static_assert(ATLAS_TRACKS<64,"cursor shares a byte with transient danger evidence");
static EWRAM_DATA struct PeerMind sNearMind[ATLAS_ACTOR_ROSTER_CAPACITY] = {0};
static EWRAM_DATA struct DetachedMind sFieldMind[ATLAS_TRACKS] = {0};
static struct AtlasRoam *sSensingPool;
// An attached slot number is not identity. Carry only the explicit meal
// pause for the same live birth, layer, seed and generation's resident.
static struct AtlasTrack *MealTrack(const struct AtlasActorAdmissionSlot *slot,unsigned id)
{
    if (!sSensingPool || !id || sSensingPool->count>ATLAS_TRACKS || id>sSensingPool->count
        || slot->state!=ATLAS_ACTOR_LIVE) return NULL;
    struct AtlasTrack *t=&sSensingPool->tracks[id-1];
    if (!t->live) return NULL;
    struct AtlasActorSpawnKey key=AtlasRoam_Key(sSensingPool,t);
    return AtlasActor_SpawnKeyEquals(&key,&slot->key)?t:NULL;
}

// A real injury creates a transient event, not a target for every resident.
// A listener retains only evidence grade; bearings live in its ordinary mind.
enum DangerCue { DANGER_NONE, DANGER_RELAY, DANGER_CRY, DANGER_SIGHT };
enum DangerReaction { DANGER_WATCH=1, DANGER_GIVE_ROOM, DANGER_BRACE };
struct __attribute__((packed)) DangerMind { u8 cue:2, reaction:2; };
_Static_assert(sizeof(struct DangerMind)==1,"one byte per observer; no position or target");
struct LocalDanger {
    struct AtlasActorSpawnKey victim,opponent;
    s32 x,y,relayX,relayY;
    u32 generation;
    u8 slot,age,voiced,relayed,relayAge;
    struct AtlasActorSpawnKey helper; // optional third participant, not an uninvolved witness
};
_Static_assert(__builtin_offsetof(struct LocalDanger,age)==53,"native observer event ABI");
enum { DANGER_WINDOW=150, DANGER_CALL_WINDOW=60, DANGER_RELAY_WINDOW=52 };
// Preserve the nearly full EWRAM. One compact private episode in internal RAM;
// detached evidence occupies two previously unused cursor bits per resident.
static IWRAM_DATA struct LocalDanger sDanger;
static IWRAM_DATA struct DangerMind sDangerNative[ATLAS_ACTOR_ROSTER_CAPACITY];
_Static_assert(sizeof(struct LocalDanger)<=76 && sizeof(struct DangerMind)==1,"bounded crowd danger receipts");
static bool DangerDetached(struct AtlasRoam *,struct AtlasTrack *,int,int,const struct AtlasBonds *,AtlasRoamPermit,void *);
static void ClearDanger(void)
{
    sDanger=(struct LocalDanger){0};
    memset(sDangerNative,0,sizeof(sDangerNative));
    for (unsigned i=0;i<ATLAS_TRACKS;i++) sFieldMind[i].danger=0;
}
static void AgeDanger(void)
{
    if (!sDanger.age) return;
    if (--sDanger.age==0) ClearDanger();
    else if (sDanger.relayAge) --sDanger.relayAge;
}

static void ObserveDetached(struct AtlasRoam *,struct AtlasTrack *,int,int);
_Static_assert(sizeof(struct DetachedMind)==2 && sizeof(struct PeerMind)==5,"bounded session-only peer attention");

void AtlasBehavior_ResetFarm(void)
{
    ClearDanger();
    memset(sNearMind,0,sizeof(sNearMind));
    memset(sFieldMind,0,sizeof(sFieldMind));
    memset(&sOrchard,0,sizeof(sOrchard));
    memset(&sWaterFood,0,sizeof(sWaterFood));
    memset(&sLandFood,0,sizeof(sLandFood));
}

void AtlasBehavior_RecordFacing(unsigned id,u8 dir)
{
    if (id && id<=ATLAS_TRACKS && dir>=DIR_SOUTH && dir<=DIR_EAST)
        sFieldMind[id-1].flags=(sFieldMind[id-1].flags&~7)|dir;
}

void AtlasBehavior_NewResident(u8 id)
{
    if (id && id<=ATLAS_TRACKS)
    {
        sOrchard.hunger[id-1]=0;
        sFieldMind[id-1]=(struct DetachedMind){0};
    }
}

static EWRAM_DATA struct
{
    struct Forager actor[ATLAS_ACTOR_ROSTER_CAPACITY];
    s32 x, y;
    u32 seed;
    u16 idle;
    u8 active, wait, phase, tie;
    u8 regroup;
    // Bit per slot; set only by an actual food withdrawal, cleared on
    // rebind/end. Its one-shot scuff requires an accepted outward step.
    u16 yieldPending;
} sForage = {0};
_Static_assert(ATLAS_ACTOR_ROSTER_CAPACITY<=16,"yield bitset");

unsigned AtlasBehavior_Crop(unsigned bed,s32 px,s32 py,s16 *dx,s16 *dy)
{
    if (bed>ATLAS_BEDS || AtlasSwim_Submerged()) return 0;
    s32 x,y;unsigned stage;
    if (bed==ATLAS_BEDS)
    {
        // The only unharvested plant highlighted is the one actually
        // discovered by wildlife. This is not a radar for hidden food.
        if (!sForage.active || !sForage.idle || sForage.seed!=gAtlasWorldSeed
            || !AtlasOrchard_Stock(&sOrchard,sForage.x,sForage.y)) return 0;
        x=sForage.x; y=sForage.y;
        stage=sForage.phase==CONTESTED ? 5 : sForage.phase==FEEDING ? 4 : 3;
    }
    else
    {
        const struct AtlasBerryBed *b=&sOrchard.beds[bed];
        if (!b->remaining && !b->tended && !b->wildRipe) return 0;
        x=b->x; y=b->y;
        if (sForage.active && b->x==AtlasRoam_X(sForage.x) && b->y==sForage.y && !b->remaining) return 0;
        stage=!b->remaining ? 3 : b->tended || b->remaining<=300 ? 2 : 1;
    }
    x=AtlasRoam_Delta(AtlasRoam_X(x),AtlasRoam_X(px));
    if (x < -8 || x > 8 || py<y-6 || py>y+6) return 0;
    *dx=x;*dy=y-py;
    return stage;
}


void AtlasField_React(struct Brain *b, unsigned mood)
{
    unsigned i = b - sWild.brains;
    struct Forager *f = &sForage.actor[i];
    if (f->quiet && (mood != FOLLOWER_EMOTION_SURPRISE || f->priority == mood)) return;
    AtlasBehavior_Emote(i, b->generation, mood);
    f->quiet = 100;
    f->priority = mood;
}

static bool8 Flower(int x, int y)
{
    if (AtlasSwim_Submerged() || (unsigned)x >= 35 || (unsigned)y >= 34) return FALSE;
    unsigned id = MapGridGetMetatileIdAt(x,y);
    return (id - ATLAS_WARM_FLOWER_FIRST < ATLAS_WARM_FLOWER_COUNT
         || id - ATLAS_NATURE_FLOWER_FIRST < ATLAS_NATURE_FLOWER_COUNT)
         && !MapGridGetCollisionAt(x,y);
}

static bool8 FarmGround(int x, int y)
{
    return (unsigned)x<35 && (unsigned)y<34 && !MapGridGetCollisionAt(x,y) && AtlasField_Dry(x,y);
}

static bool8 DiveGround(int x, int y)
{
    return (unsigned)x<35 && (unsigned)y<34 && AtlasStream_SubmergedPassable(gBackupMapLayout.map,x,y);
}

static u16 WaterDepth(int x,int y)
{
    // The depth sampler itself validates a ready, matching, swimmable
    // surface tile and rejects fords. Underwater also requires the existing
    // dive-passable layer contract. Zero is not an edible water site.
    if (AtlasSwim_Submerged() && !DiveGround(x,y)) return 0;
    return AtlasStream_Depth(gBackupMapLayout.map,x,y);
}

// A traveler may help an actual harvested plant grow, but cannot create
// stock or take fruit. Keep all existing native, ride and greeting actions
// ahead of this optional field interaction. Historical worlds keep their
// prior controls; Gen54 keeps the existing orchard timer and bonus exactly.
enum AtlasCropCareResult AtlasBehavior_TendFlower(s16 x,s16 y)
{
    if (!AtlasWorld_IsActive() || AtlasWorld_Generation()<54 || AtlasWorld_InCave()
        || AtlasSwim_Submerged() || AtlasMount_Active() || ArePlayerFieldControlsLocked()
        || sForage.seed!=gAtlasWorldSeed || !(gPlayerAvatar.flags&PLAYER_AVATAR_FLAG_ON_FOOT)
        || (gPlayerAvatar.flags&PLAYER_AVATAR_FLAG_FORCED_MOVE)
        || gPlayerAvatar.objectEventId>=OBJECT_EVENTS_COUNT)
        return ATLAS_CROP_CARE_NONE;
    struct ObjectEvent *p=&gObjectEvents[gPlayerAvatar.objectEventId];
    int dx=x-p->currentCoords.x,dy=y-p->currentCoords.y;
    // A completed native facing animation remains marked held while idle,
    // as in the cave and spatial origin checks; unfinished movement is not idle.
    if (!p->active || !p->isPlayer || p->frozen || (p->heldMovementActive && !p->heldMovementFinished)
        || p->singleMovementActive || gPlayerAvatar.tileTransitionState==T_TILE_TRANSITION
        || p->currentCoords.x!=p->previousCoords.x || p->currentCoords.y!=p->previousCoords.y
        || Distance(dx,dy)!=1 || p->facingDirection<DIR_SOUTH || p->facingDirection>DIR_EAST
        || dx!=sX[p->facingDirection] || dy!=sY[p->facingDirection]
        || !FarmGround(p->currentCoords.x,p->currentCoords.y) || !FarmGround(x,y) || !Flower(x,y))
        return ATLAS_CROP_CARE_NONE;
    // Even a currently unresponsive object at the plant owns the action.
    for (unsigned i=0;i<OBJECT_EVENTS_COUNT;i++)
        if (gObjectEvents[i].active && gObjectEvents[i].currentCoords.x==x
            && gObjectEvents[i].currentCoords.y==y) return ATLAS_CROP_CARE_NONE;
    s32 wx,wy;
    AtlasWorld_GetPosition(&wx,&wy);
    unsigned bed;
    enum AtlasCropCareResult result=AtlasOrchard_TendResult(&sOrchard,AtlasRoam_X(wx+dx),wy+dy,&bed);
    // The real transaction does not depend on an optional graphic. A
    // refusal is only worth reporting for a currently visible growing OBJ.
    if (result!=ATLAS_CROP_CARE_NONE && result!=ATLAS_CROP_CARE_TENDED
        && !AtlasCrop_VisibleGrowing(bed,x,y)) return ATLAS_CROP_CARE_NONE;
    return result;
}


// An explicit Study can teach the general flower interaction without
// querying orchard stock, hidden beds or the player's menu-frozen motion.
// The caller has already validated player and facing, and found no resident.
bool8 AtlasBehavior_StudyFlower(s16 x,s16 y)
{
    if (!AtlasWorld_IsActive() || AtlasWorld_Generation()<54 || AtlasWorld_InCave()
        || AtlasSwim_Submerged() || AtlasMount_Active()
        || !(gPlayerAvatar.flags&PLAYER_AVATAR_FLAG_ON_FOOT)
        || (gPlayerAvatar.flags&PLAYER_AVATAR_FLAG_FORCED_MOVE)
        || gPlayerAvatar.objectEventId>=OBJECT_EVENTS_COUNT)
        return FALSE;
    struct ObjectEvent *p=&gObjectEvents[gPlayerAvatar.objectEventId];
    unsigned dir=p->facingDirection;
    if (!p->active || !p->isPlayer || dir<DIR_SOUTH || dir>DIR_EAST
        || x!=p->currentCoords.x+sX[dir] || y!=p->currentCoords.y+sY[dir]
        || !FarmGround(p->currentCoords.x,p->currentCoords.y) || !FarmGround(x,y) || !Flower(x,y))
        return FALSE;
    for (unsigned i=0;i<OBJECT_EVENTS_COUNT;i++)
        if (gObjectEvents[i].active && gObjectEvents[i].currentCoords.x==x
            && gObjectEvents[i].currentCoords.y==y) return FALSE;
    return TRUE;
}

static u8 LandHabitat(int x,int y)
{
    return !AtlasSwim_Submerged() && FarmGround(x,y)
        ? AtlasStream_LandFoodHabitat(gBackupMapLayout.map,x,y) : 0;
}

void AtlasBehavior_Offscreen(struct AtlasRoam *pool, struct AtlasTrack *t,
                             struct AtlasBonds *history, int x, int y,
                             AtlasRoamPermit permit, void *context)
{
    u8 layer=AtlasSwim_Submerged()?ATLAS_LAYER_UNDERWATER:ATLAS_LAYER_SURFACE;
    struct AtlasFarmView view={
        .x=x,.y=y,.layer=layer,.activityPhase=gTimeOfDay,.reserved=sForage.active,.patchX=sForage.x,.patchY=sForage.y,
        .clear=layer==ATLAS_LAYER_UNDERWATER ? DiveGround : FarmGround,.flower=Flower,
        .water=&sWaterFood,.depth=WaterDepth,.land=&sLandFood,.landHabitat=LandHabitat,.permit=permit,.context=context,
    };
    s32 oldX=t->x,oldY=t->y;
    bool reacted=t->species && !t->live && sDanger.age && DangerDetached(pool,t,x,y,history,permit,context);
    if (!reacted)
    {
        if (t->species && !t->live)
        {
            ObserveDetached(pool,t,x,y);
            // The optical survey may orient this actorless individual. Use
            // that recorded direction, not the player's view, the peer's
            // private location or a new field-memory allocation.
            if (pool->count<=ATLAS_TRACKS && t>=pool->tracks && t<pool->tracks+pool->count)
                view.facing=sFieldMind[t-pool->tracks].flags&7;
        }
        AtlasEcology_Poll(&sOrchard,pool,t,history,&view);
    }
    if ((oldX!=t->x || oldY!=t->y) && pool->count && t>=pool->tracks && t<pool->tracks+pool->count)
    {
        // A committed move costs rest whether a resident ate, roamed or fled.
        // Busy only touches an existing wound; it never allocates one.
        struct AtlasActorSpawnKey key=AtlasRoam_Key(pool,t);
        AtlasDuel_Busy(&key);
        AtlasBehavior_RecordFacing(1+(t-pool->tracks),Toward(AtlasRoam_Delta(t->x,oldX),t->y-oldY));
    }
}

// Directed memories belong to the current pair of live generations. Age in
// observer turns (one per 12 unlocked ticks), independent of step duration.
static EWRAM_DATA struct AtlasRelations sRelations = {0};
_Static_assert(sizeof(sForage) + sizeof(sWild) + sizeof(sRelations) <= (ATLAS_ACTOR_ROSTER_CAPACITY==10 ? 896 : 256), "Encounter state budget");

static EWRAM_DATA struct AtlasCalls sCalls = {0};
// One four-way bearing (or no direction) per listener of a current voice.
// Pack two in a byte. Native roster=3: six bytes, no world coordinates.
static EWRAM_DATA u8 sCallBearing[ATLAS_ACTOR_ROSTER_CAPACITY][(ATLAS_ACTOR_ROSTER_CAPACITY+1)/2] = {0};
_Static_assert(sizeof(struct AtlasCalls)+sizeof(sCallBearing)<=(ATLAS_ACTOR_ROSTER_CAPACITY==10 ? 480 : 60), "Wildlife voice budget");

struct AtlasActorHandle AtlasField_Voice(unsigned i)
{
    return (struct AtlasActorHandle){.slot=i,.generation=sWild.brains[i].generation};
}

// Positions stay fixed during a behavior tick. Attention may change after
// a call or a decision, so update those flags without rebuilding the grid.
static EWRAM_DATA struct AtlasSocialFrame sFrame = {0};
static bool8 sInTick, sPublished;

static bool BoundaryBusy(unsigned slot);
static bool CannotSocialize(unsigned i);
static bool SociallyBusy(unsigned i,const struct ObjectEvent *a)
{
    return a->frozen || sWild.brains[i].fear || sForage.actor[i].interest
        || (sRivalry[i].mode && sRivalry[i].ownerGeneration==sWild.brains[i].generation)
        || CannotSocialize(i);
}
static void Attention(unsigned i, const struct ObjectEvent *a)
{
    sFrame.actors[i].busy = SociallyBusy(i,a);
    sFrame.actors[i].distracted = sWild.brains[i].noise;
}

static const struct AtlasSocialFrame *SocialFrame(void)
{
    if (sPublished) return &sFrame;
    for (unsigned i = 0; i < ATLAS_ACTOR_ROSTER_CAPACITY; i++)
    {
        const struct Brain *b = &sWild.brains[i];
        const struct ObjectEvent *a = AtlasBehavior_Owner(i,b->generation);
        struct AtlasSocialActor *actor = &sFrame.actors[i];
        actor->generation = a ? b->generation : 0;
        if (!a) continue;
        unsigned d = a->facingDirection <= DIR_EAST ? a->facingDirection : 0;
        actor->x = a->currentCoords.x;
        actor->y = a->currentCoords.y;
        actor->facingX = sX[d];
        actor->facingY = sY[d];
        Attention(i,a);
    }
    AtlasSocial_Index(&sFrame);
    sPublished=sInTick;
    return &sFrame;
}

// Pair the bearing payload with acceptance by the existing call priority
// and generation machinery. Rejected advisories must not change a pending
// urgent cue's direction; a reused slot cannot receive its predecessor's.
static void SendFieldCall(unsigned i, enum AtlasCallKind kind, u8 duration,const u32 *audience)
{
    struct AtlasActorHandle voice=AtlasField_Voice(i);
    const struct ObjectEvent *speaker=AtlasBehavior_Owner(i,voice.generation);
    if (!speaker || !AtlasCalls_Send(&sCalls,voice,kind,duration,audience)) return;
    memset(sCallBearing[i],0,sizeof(sCallBearing[i]));
    for (unsigned j=0;j<ATLAS_ACTOR_ROSTER_CAPACITY;j++)
    {
        if (!audience[j] || j==i) continue;
        const struct ObjectEvent *listener=AtlasBehavior_Owner(j,audience[j]);
        if (!listener) continue;
        u8 bearing=Toward(speaker->currentCoords.x-listener->currentCoords.x,
                          speaker->currentCoords.y-listener->currentCoords.y);
        sCallBearing[i][j/2] |= bearing << (4*(j%2));
    }
}

u8 AtlasField_ReceiveBearing(struct AtlasActorHandle speaker,struct AtlasActorHandle listener,
                            enum AtlasCallKind kind)
{
    if (!AtlasCalls_Receive(&sCalls,speaker,listener,kind)) return DIR_NONE;
    return (sCallBearing[speaker.slot][listener.slot/2] >> (4*(listener.slot%2))) & 15;
}

static bool LocalSound(int x,int y,int dx,int dy,int reach);
static bool RivalryFishBlocked(int dx,int dy,void *context);
static bool RallyPeer(unsigned speaker,unsigned listener,struct ObjectEvent *from,
                      struct ObjectEvent *to,bool emitting);

// Rival warnings need mutual recognition and current local conditions. A
// listener can hear the caller, not the opponent's position or private intent.
static bool RivalWarningPeer(unsigned speaker,unsigned listener,struct ObjectEvent *from,struct ObjectEvent *to)
{
    struct AtlasActorAdmissionRoster *r=AtlasActorRuntime_PeekRoster();
    if (!r || speaker>=ATLAS_ACTOR_ROSTER_CAPACITY || listener>=ATLAS_ACTOR_ROSTER_CAPACITY
     || speaker==listener || !from || !to
     || AtlasField_Calm(listener,speaker)<FAMILIAR || AtlasField_Calm(speaker,listener)<FAMILIAR
     || AtlasField_Wary(listener,speaker) || AtlasField_Wary(speaker,listener)) return FALSE;
    const struct AtlasActorSpawnKey *a=&r->slots[speaker].key,*b=&r->slots[listener].key;
    int dx=to->currentCoords.x-from->currentCoords.x,dy=to->currentCoords.y-from->currentCoords.y;
    int distance=Distance(dx,dy);
    bool8 fish=AtlasAquatic_Species(a->species);
    if (!distance || distance>5 || a->layer!=b->layer || fish!=AtlasAquatic_Species(b->species)
     || !AtlasDuel_Health(a).hp || AtlasDuel_Health(b).hp<=ATLAS_FIELD_INJURY
     || !AtlasField_Habitable(from,from->currentCoords.x,from->currentCoords.y)
     || !AtlasField_Habitable(to,to->currentCoords.x,to->currentCoords.y)) return FALSE;
    // Aquatic voices also need a continuous water path: two separated
    // pools are not one medium. Neither recipient has to be looking.
    if (!LocalSound(from->currentCoords.x,from->currentCoords.y,dx,dy,5)) return FALSE;
    u8 dir=Toward(dx,dy);
    return !fish || AtlasSight_Visible(dx,dy,sX[dir],sY[dir],RivalryFishBlocked,from);
}

static void CallRivalWarning(unsigned speaker,struct ObjectEvent *from)
{
    u32 audience[ATLAS_ACTOR_ROSTER_CAPACITY]={0};
    bool any=FALSE;
    for (unsigned i=0;i<ATLAS_ACTOR_ROSTER_CAPACITY;i++)
    {
        struct ObjectEvent *to=AtlasBehavior_Owner(i,sWild.brains[i].generation);
        if (RivalWarningPeer(speaker,i,from,to))
        {
            audience[i]=sWild.brains[i].generation;
            any=TRUE;
        }
    }
    // Use actual live positions instead of a social frame cached before movement.
    if (any) SendFieldCall(speaker,ATLAS_CALL_RIVAL,36,audience);
}

void AtlasField_CallPeers(unsigned i, enum AtlasCallKind kind, u8 duration)
{
    const struct AtlasSocialFrame *frame=SocialFrame();
    if (i >= ATLAS_ACTOR_ROSTER_CAPACITY || !frame->actors[i].generation || kind==ATLAS_CALL_RIVAL || kind==ATLAS_CALL_RALLY) return;
    u32 audience[ATLAS_ACTOR_ROSTER_CAPACITY];
    AtlasSocial_Audience(frame,i,&sRelations,audience);
    // Familiarity says who could recognize a voice, not who heard it.
    // Freeze membership at emission: arriving after the call cannot reveal it.
    const struct AtlasSocialActor *speaker=&frame->actors[i];
    for (unsigned j=0;j<ATLAS_ACTOR_ROSTER_CAPACITY;j++)
    {
        if (audience[j] && !LocalSound(speaker->x,speaker->y,frame->actors[j].x-speaker->x,
                                      frame->actors[j].y-speaker->y,5)) audience[j]=0;
    }
    SendFieldCall(i,kind,duration,audience);
}

static bool HearSignal(unsigned i, struct ObjectEvent *a, enum AtlasCallKind kind)
{
    if (AtlasBehavior_Owner(i,sWild.brains[i].generation)!=a) return FALSE;
    for (unsigned j=0; j<ATLAS_ACTOR_ROSTER_CAPACITY; j++)
    {
        if (j==i || AtlasField_Calm(i,j)<FAMILIAR) continue;
        struct ObjectEvent *other=AtlasBehavior_Owner(j,sWild.brains[j].generation);
        if (!other) continue;
        // The least urgent advisory waits for current eligibility rather
        // than consuming a bit while one of the two is busy or out of range.
        if (kind==ATLAS_CALL_RALLY
         && (!AtlasCalls_Peek(&sCalls,AtlasField_Voice(j),AtlasField_Voice(i),kind)
          || !RallyPeer(j,i,other,a,FALSE))) continue;
        u8 direction=AtlasField_ReceiveBearing(AtlasField_Voice(j),AtlasField_Voice(i),kind);
        if (!direction || (kind==ATLAS_CALL_RIVAL && !RivalWarningPeer(j,i,other,a))) continue;
        // A listener already looking toward this familiar caller needs no
        // attention turn. Acknowledge once, then let its own decision continue.
        if (kind==ATLAS_CALL_RALLY && a->facingDirection==direction) continue;
        AtlasIntent_Offer(&AtlasField_Brain(i)->intent,INTENT_ALERT,direction,FALSE);
        AtlasField_React(&sWild.brains[i],FOLLOWER_EMOTION_CURIOUS);
        return TRUE;
    }
    return FALSE;
}

static bool HearAlarm(unsigned i, struct ObjectEvent *a)
{
    return HearSignal(i,a,ATLAS_CALL_ALARM);
}

static bool HearRival(unsigned i, struct ObjectEvent *a)
{
    return HearSignal(i,a,ATLAS_CALL_RIVAL);
}

static bool HearRally(unsigned i, struct ObjectEvent *a)
{
    struct AtlasActorAdmissionRoster *r=AtlasActorRuntime_PeekRoster();
    if (!r || i>=ATLAS_ACTOR_ROSTER_CAPACITY || r->slots[i].key.species!=SPECIES_POLIWHIRL) return FALSE;
    return HearSignal(i,a,ATLAS_CALL_RALLY);
}

static bool HearFood(unsigned i, struct ObjectEvent *a)
{
    const struct Forager *f=&sForage.actor[i];
    if (AtlasSwim_Submerged() || f->appetite < BERRY_HUNGRY || f->avoid || sForage.regroup
     || !AtlasField_Dry(a->currentCoords.x,a->currentCoords.y)) return FALSE;
    return HearSignal(i,a,ATLAS_CALL_FOOD);
}

static void ForgetActor(unsigned i)
{
    AtlasRelations_Forget(&sRelations,i);
}

static void Warned(unsigned rival, unsigned defender)
{
    *AtlasRelations_Write(&sRelations,rival,defender)=(struct Relation){.wary=MEMORY_TURNS};
    AtlasRelations_Clear(&sRelations,defender,rival);
}

// Short-range affiliation keeps the existing movement-aware optical rule.
// Unlike collision alone, unloaded terrain cannot prove a clear introduction.
static bool SocialTileReady(const struct ObjectEvent *a,int dx,int dy)
{
    return AtlasStream_SightTile(gBackupMapLayout.map,a->currentCoords.x+dx,
                    a->currentCoords.y+dy,AtlasSwim_Submerged())!=ATLAS_OPTIC_UNKNOWN;
}
static bool SocialBlocked(int dx,int dy,void *context)
{
    return !SocialTileReady(context,dx,dy) || AtlasField_Blocked(dx,dy,context);
}
static void ObservePeers(unsigned i, struct ObjectEvent *a)
{
    if (!SocialTileReady(a,0,0)) return;
    if (sPublished) Attention(i,a);
    AtlasSocial_Observe(SocialFrame(),i,&sRelations,SocialBlocked,a);
}

// Never navigate toward a peer from memory alone. Current line of sight
// and the native step check still apply, including after a camera rebase.
static bool PeerAction(struct Brain *b, struct ObjectEvent *a, bool avoidance)
{
    unsigned i = b - sWild.brains;
    for (unsigned j = 0; j < ATLAS_ACTOR_ROSTER_CAPACITY; j++)
    {
        struct Relation *rel=AtlasRelations_Find(&sRelations,i,j);
        if (!rel) continue;
        if (avoidance ? (!rel->wary || b->temper == AR_BOLD) : rel->calm < FAMILIAR)
            continue;
        struct ObjectEvent *other = AtlasBehavior_Owner(j, sWild.brains[j].generation);
        if (!other) continue;
        int dx = other->currentCoords.x - a->currentCoords.x;
        int dy = other->currentCoords.y - a->currentCoords.y;
        int d = Distance(dx,dy);
        unsigned face=a->facingDirection;
        if (d > (avoidance ? 2 : 4) || face>DIR_EAST || !SocialTileReady(a,0,0)
         || !AtlasSight_Visible(dx,dy,sX[face],sY[face],SocialBlocked,a)) continue;
        if (!avoidance)
        {
            if (rel->wary || SociallyBusy(i,a) || SociallyBusy(j,other)) continue;
            // Native group decisions own distance movement for this cohort;
            // preserve close greeting without making a leader chase followers.
            struct AtlasActorAdmissionRoster *r=AtlasActorRuntime_PeekRoster();
            if (d>2 && r)
            {
                u16 own=r->slots[i].key.species,peer=r->slots[j].key.species;
                if ((GroupStyle(own) && own==peer)
                 || AtlasGroup_InterSpeciesRole(own,peer)!=ATLAS_GROUP_ROLE_NONE) continue;
            }
            // Close friends pause to greet, then resume independent wandering.
            if (d <= 2 && !rel->greet) continue;
            if (rel->greet && !sForage.actor[i].quiet)
            {
                AtlasField_React(b, FOLLOWER_EMOTION_MUSIC);
                rel->greet = FALSE;
                if (d <= 2)
                {
                    b->rest = 48;
                    u8 dir = Toward(dx,dy);
                    if (dir != a->facingDirection) AtlasIntent_Offer(&b->intent,INTENT_SOCIAL,dir,FALSE);
                    return TRUE;
                }
            }
            if (d <= 2 || b->rest) return TRUE;
            b->rest = 48;
        }
        else if (!sForage.actor[i].avoid)
            AtlasField_React(b, FOLLOWER_EMOTION_UPSET);
        for (int n = 0; n < 4; n++)
        {
            u8 dir = 1 + ((b->turn+n)&3);
            int next = Distance(dx-sX[dir],dy-sY[dir]);
            if ((avoidance ? next > d : next < d) && AtlasField_Legal(a,dir))
            {
                AtlasIntent_Offer(&b->intent,INTENT_SOCIAL,dir,TRUE);
                return TRUE;
            }
        }
        if (avoidance) return TRUE;
    }
    return FALSE;
}

static bool Depleted(int x, int y)
{
    return !AtlasOrchard_Stock(&sOrchard,x,y);
}

static bool Tend(struct Brain *b, struct ObjectEvent *a, int dx, int dy, int px, int py)
{
    if (b->fear || sForage.regroup || sForage.actor[b-sWild.brains].avoid) return FALSE;
    for (unsigned dir=0; dir<=DIR_EAST; dir++)
    {
        int x=sX[dir], y=sY[dir];
        if (!Flower(a->currentCoords.x+x,a->currentCoords.y+y)
         || (dir && !AtlasField_Sees(a,x,y))
         || !AtlasOrchard_Tend(&sOrchard,px-dx+x,py-dy+y)) continue;
        if (dir) AtlasIntent_Offer(&b->intent,INTENT_FORAGE,dir,FALSE);
        b->rest=36;
        AtlasField_Signal(b-sWild.brains,FOLLOWER_EMOTION_LOVE);
        return TRUE;
    }
    return FALSE;
}

// One shared, transient patch. Search only a small visible diamond, one
// observer at a time. The anchor survives camera shifts and longitude wrap.
static bool Forage(struct Brain *b, struct ObjectEvent *a, int dx, int dy, int px, int py)
{
    unsigned i = b - sWild.brains;
    struct Forager *f = &sForage.actor[i];
    if (f->appetite < 600 || sForage.regroup) return FALSE;
    if (!sForage.active)
    {
        int best = 6;
        for (int y = -5; y <= 5; y++)
        for (int x = -5; x <= 5; x++)
        {
            int d = Distance(x,y);
            if (d && d < best && Flower(a->currentCoords.x+x, a->currentCoords.y+y) && AtlasField_Sees(a,x,y)
             && !Depleted(px-dx+x,py-dy+y))
            {
                sForage.x = px - dx + x;
                sForage.y = py - dy + y;
                best = d;
            }
        }
        if (best == 6) return FALSE;
        sForage.active = TRUE;
        sForage.idle = 240;
        // Disclose the discovery, never hidden resource coordinates.
        AtlasField_CallPeers(i,ATLAS_CALL_FOOD,48);
    }
    dx += LongitudeDelta(sForage.x - px);
    dy += sForage.y - py;
    int distance = Distance(dx,dy);
    if (distance > 6 || !Flower(a->currentCoords.x+dx,a->currentCoords.y+dy))
        return FALSE;
    if (!distance || AtlasField_Sees(a,dx,dy))
    {
        if (!f->interest && distance > 1) AtlasField_React(b, FOLLOWER_EMOTION_PENSIVE);
        f->interest = 72;
    }
    if (!f->interest && !f->avoid) return FALSE;
    if (!f->avoid)
    {
        if (distance <= 1)
        {
            u8 dir=Toward(dx,dy);
            if (dir!=a->facingDirection) AtlasIntent_Offer(&b->intent,INTENT_FORAGE,dir,FALSE);
            return TRUE;
        }
        if (sForage.phase == CONTESTED && sForage.wait && distance <= 2) return TRUE;
    }
    for (int j=0; j<4; j++)
    {
        u8 dir = 1 + ((b->turn+j)&3);
        int next = Distance(dx-sX[dir],dy-sY[dir]);
        if ((f->avoid ? next > distance : next < distance) && AtlasField_Legal(a,dir))
        {
            AtlasIntent_Offer(&b->intent,INTENT_FORAGE,dir,TRUE);
            return TRUE;
        }
    }
    return FALSE;
}

// Hungry aquatic residents check at most thirteen nearby cells in their
// actual layer. Food is environmental stock, not another creature. Surface
// sites require real water; approach only along connected swimmable tiles.
// Revalidate any planned approach on the actual native movement.
static bool WaterForage(struct Brain *b, struct ObjectEvent *a, int dx, int dy, int px, int py)
{
    unsigned i=b-sWild.brains;
    struct AtlasActorAdmissionRoster *r=AtlasActorRuntime_PeekRoster();
    if (!r || i>=ATLAS_ACTOR_ROSTER_CAPACITY
     || AtlasBehavior_Owner(i,b->generation)!=a || b->fear || b->noise
     || sForage.actor[i].avoid || sForage.actor[i].appetite<BERRY_HUNGRY
     || AtlasField_Encounter(i)) return FALSE;
    const struct AtlasActorSpawnKey *key=&r->slots[i].key;
    u8 diet=AtlasDiet_AquaticResourceMask(key->species);
    bool8 surface=!AtlasSwim_Submerged();
    if (!diet || !AtlasAquatic_Species(key->species)
     || key->layer!=(surface?ATLAS_LAYER_SURFACE:ATLAS_LAYER_UNDERWATER)
     || (surface && sWaterFood.version<54)) return FALSE;
    unsigned here=0;
    int x=a->currentCoords.x,y=a->currentCoords.y;
    if (surface)
    {
        here=WaterDepth(x,y);
        if (!here) return FALSE;
    }
    else if (!DiveGround(x,y)) return FALSE;
    // Orientations are the native cardinal movement directions.
    for (unsigned distance=0;distance<=3;distance++)
        for (unsigned dir=DIR_SOUTH;dir<=(distance ? DIR_EAST : DIR_SOUTH);dir++)
        {
            int ox=sX[dir]*distance,oy=sY[dir]*distance;
            s32 wx=AtlasRoam_X(px-dx+ox),wy=py-dy+oy;
            if (!AtlasWaterFood_Candidate(&sWaterFood,wx,wy,key->layer)
             || (distance && !AtlasField_Sees(a,ox,oy))) continue;
            unsigned depth=(!distance && surface)?here:WaterDepth(x+ox,y+oy);
            if (!AtlasWaterFood_Available(&sWaterFood,wx,wy,key->layer,depth,diet,FALSE)) continue;
            if (distance<=1)
            {
                if (!AtlasWaterFood_Pick(&sWaterFood,wx,wy,key->layer,depth,diet,FALSE)) continue;
                AtlasFood_Show(i,b->generation,wx,wy,surface?ATLAS_CUE_SURFACE_AQUATIC:ATLAS_CUE_AQUATIC);
                sForage.actor[i].appetite=0;
                sForage.actor[i].quiet=0;
                b->rest=ATLAS_NATIVE_MEAL_REST;
                AtlasField_React(b,FOLLOWER_EMOTION_HAPPY);
                return TRUE;
            }
            if (surface)
            {
                bool8 connected=TRUE;
                for (unsigned step=1;step<distance;step++)
                    if (!AtlasStream_Swimmable(gBackupMapLayout.map,x+sX[dir]*(int)step,y+sY[dir]*(int)step))
                    {connected=FALSE;break;}
                if (!connected) continue;
            }
            if (AtlasField_Legal(a,dir))
            {
                AtlasIntent_Offer(&b->intent,INTENT_FORAGE,dir,TRUE);
                return TRUE;
            }
        }
    return FALSE;
}

// A bounded alternative to the legacy flower/berry process. A creature
// never claims a second resource while interested in a contested berry.
// Prefer nearby food, then the species' preferred choice at equal distance.
static bool LandForage(struct Brain *b,struct ObjectEvent *a,int dx,int dy,int px,int py)
{
    unsigned i=b-sWild.brains;
    struct AtlasActorAdmissionRoster *r=AtlasActorRuntime_PeekRoster();
    struct Forager *f=&sForage.actor[i];
    if (AtlasSwim_Submerged() || !r || i>=ATLAS_ACTOR_ROSTER_CAPACITY
        || AtlasBehavior_Owner(i,b->generation)!=a || b->fear || b->noise
        || f->interest || f->avoid || sForage.regroup || f->appetite<BERRY_HUNGRY
        || AtlasField_Encounter(i)) return FALSE;
    const struct AtlasActorSpawnKey *key=&r->slots[i].key;
    if (key->layer!=ATLAS_LAYER_SURFACE || !(AtlasDiet_LandResourceMask(key->species)&ATLAS_LAND_FOOD_ALL))
        return FALSE;
    for (unsigned distance=0;distance<=3;distance++)
    {
        unsigned best=0,bestOffer=0,bestHabitat=0;
        s32 bestX=0,bestY=0;
        for (unsigned dir=DIR_SOUTH;dir<=(distance?DIR_EAST:DIR_SOUTH);dir++)
        {
            int ox=sX[dir]*distance,oy=sY[dir]*distance;
            s32 wx=AtlasRoam_X(px-dx+ox),wy=py-dy+oy;
            if (!AtlasLandFood_Candidate(&sLandFood,wx,wy,key->layer)
             || (distance && !AtlasField_Sees(a,ox,oy))
             || (distance>1 && !AtlasField_Legal(a,dir))) continue;
            unsigned habitat=LandHabitat(a->currentCoords.x+ox,a->currentCoords.y+oy);
            unsigned offer=AtlasLandFood_Offer(&sLandFood,wx,wy,key->layer,habitat,key->species,f->appetite,FALSE);
            if (offer>bestOffer)
            {
                best=dir;bestOffer=offer;bestHabitat=habitat;bestX=wx;bestY=wy;
            }
        }
        if (!best) continue;
        if (distance<=1)
        {
            if (!AtlasLandFood_Pick(&sLandFood,bestX,bestY,key->layer,bestHabitat,key->species,f->appetite,FALSE)) continue;
            unsigned kind=AtlasLandFood_Kind(&sLandFood,bestX,bestY,key->layer,bestHabitat);
            AtlasFood_Show(i,b->generation,bestX,bestY,kind==ATLAS_LAND_FOOD_LEAF ? ATLAS_CUE_LEAF : ATLAS_CUE_LITTER);
            f->appetite=0;f->quiet=0;b->rest=ATLAS_NATIVE_MEAL_REST;
            AtlasField_React(b,FOLLOWER_EMOTION_HAPPY);
            return TRUE;
        }
        AtlasIntent_Offer(&b->intent,INTENT_FORAGE,best,TRUE);
        return TRUE;
    }
    return FALSE;
}

// Context belongs to the encounter, not its array index. A pending boundary
// warning is not a reservation: actors remain free and a food claim can use it.
enum { ENCOUNTERS = ATLAS_ACTOR_ROSTER_CAPACITY / 2 };
static EWRAM_DATA struct AtlasDuel sDuel[ENCOUNTERS] = {0};

struct AtlasDuel *AtlasField_Encounter(unsigned slot)
{
    for (unsigned n=0; n<ENCOUNTERS; n++)
    {
        struct AtlasDuel *d=&sDuel[n];
        if (AtlasCombat_Contains(d,slot) || AtlasCombat_Supporting(d,slot)) return d;
    }
    return NULL;
}

// Looking at a visibly agitated opponent is not a peaceful greeting.
static bool BoundaryBusy(unsigned slot)
{
    for (unsigned n=0;n<ENCOUNTERS;n++)
    {
        const struct AtlasDuel *d=&sDuel[n];
        if (d->kind!=ENCOUNTER_BOUNDARY || (!d->active && d->notice!=NOTICE_OPEN)) continue;
        for (unsigned k=0;k<2;k++)
            if (d->pair[k].slot==slot && d->pair[k].generation==sWild.brains[slot].generation) return TRUE;
    }
    return FALSE;
}

static bool FoodCombat(void)
{
    for (unsigned n=0;n<ENCOUNTERS;n++)
        if (sDuel[n].active && sDuel[n].kind==ENCOUNTER_FOOD) return TRUE;
    return FALSE;
}

static unsigned FreeEncounter(bool food)
{
    for (unsigned n=0;n<ENCOUNTERS;n++)
        if (!sDuel[n].active && !sDuel[n].support.escort
         && (food || sDuel[n].notice!=NOTICE_OPEN)) return n;
    return ENCOUNTERS;
}

// A genuine warning is remembered in the existing directed social record,
// not just in the shared slot. Never transfer it to a replacement life.
static void SpendBoundary(struct AtlasDuel *d)
{
    if (d->kind!=ENCOUNTER_BOUNDARY) return;
    if (AtlasBehavior_Owner(d->pair[0].slot,d->pair[0].generation)
     && AtlasBehavior_Owner(d->pair[1].slot,d->pair[1].generation))
        AtlasRelations_Write(&sRelations,d->pair[0].slot,d->pair[1].slot)->wary=MEMORY_TURNS;
    d->notice=NOTICE_SPENT;
}

static bool StartEncounter(unsigned n, enum AtlasEncounterKind kind, unsigned left, unsigned right, int x, int y)
{
    if (n>=ENCOUNTERS || sDuel[n].active || left==right
     || left>=ATLAS_ACTOR_ROSTER_CAPACITY || right>=ATLAS_ACTOR_ROSTER_CAPACITY
     || AtlasField_Encounter(left) || AtlasField_Encounter(right)
     || !AtlasBehavior_Owner(left,sWild.brains[left].generation)
     || !AtlasBehavior_Owner(right,sWild.brains[right].generation)) return FALSE;
    if (kind==ENCOUNTER_FOOD && sDuel[n].notice==NOTICE_OPEN) SpendBoundary(&sDuel[n]);
    if (kind==ENCOUNTER_FOOD) AtlasCombat_Begin(&sDuel[n],left,right,x,y);
    else AtlasCombat_BeginContext(&sDuel[n],kind,left,right,x,y);
    if (!sDuel[n].active) return FALSE;
    if (kind==ENCOUNTER_BOUNDARY)
    {
        struct ObjectEvent *p=&gObjectEvents[gPlayerAvatar.objectEventId];
        AtlasWorld_GetPosition(&sDuel[n].anchorX,&sDuel[n].anchorY);
        sDuel[n].anchorX=AtlasRoam_X(sDuel[n].anchorX+x-p->currentCoords.x);
        sDuel[n].anchorY += y-p->currentCoords.y;
    }
    return TRUE;
}

static EWRAM_DATA struct
{
    u8 remaining, direction;
} sRetreat[ATLAS_ACTOR_ROSTER_CAPACITY] = {0};


// Only ordinary mutual affiliation requires two available participants.
// A hurt friend is still recognizable and remains eligible for care.
static bool CannotSocialize(unsigned i)
{
    struct AtlasActorAdmissionRoster *r=AtlasActorRuntime_PeekRoster();
    return !r || sRetreat[i].remaining || BoundaryBusy(i) || AtlasField_Encounter(i)
        || AtlasDuel_Health(&r->slots[i].key).hp<=ATLAS_FIELD_INJURY;
}

struct Brain *AtlasField_Brain(unsigned i)
{ return &sWild.brains[i]; }
unsigned AtlasField_Calm(unsigned i, unsigned j)
{
    return AtlasRelations_Read(&sRelations,i,j)->calm;
}
bool AtlasField_Wary(unsigned i, unsigned j)
{ return AtlasRelations_Read(&sRelations,i,j)->wary != 0; }
struct AtlasCalls *AtlasField_Calls(void)
{ return &sCalls; }
void AtlasField_Claim(struct AtlasDuel *d, unsigned i)
{
    if (d->kind==ENCOUNTER_FOOD && !AtlasSwim_Submerged()) sForage.actor[i].interest=72;
}
void AtlasField_Withdraw(unsigned i, u8 dir, u8 duration, u8 avoid)
{
    const struct AtlasDuel *duel=AtlasField_Encounter(i);
    if (duration && duel && duel->kind==ENCOUNTER_FOOD) sForage.yieldPending|=1u<<i;
    sRetreat[i].remaining=duration;
    sRetreat[i].direction=dir;
    sForage.actor[i].interest=0;
    if (avoid) sForage.actor[i].avoid=avoid;
}
// Only this particular home patch is defended. The atlas never leads a
// fighter to an unseen target or follows it out of the disputed ground.
static bool PairVisible(struct ObjectEvent *a,struct ObjectEvent *b,bool8 aquatic)
{
    int dx=b->currentCoords.x-a->currentCoords.x,dy=b->currentCoords.y-a->currentCoords.y;
    if (Distance(dx,dy)>3) return FALSE;
    if (!aquatic) return AtlasField_Sees(a,dx,dy) && AtlasField_Sees(b,-dx,-dy);
    unsigned da=a->facingDirection,db=b->facingDirection;
    return da<=DIR_EAST && db<=DIR_EAST
        && AtlasSight_Visible(dx,dy,sX[da],sY[da],RivalryFishBlocked,a)
        && AtlasSight_Visible(-dx,-dy,sX[db],sY[db],RivalryFishBlocked,b);
}

static bool BoundaryContact(const struct AtlasDuel *d, int x, int y, int radius)
{
    struct ObjectEvent *a=AtlasBehavior_Owner(d->pair[0].slot,d->pair[0].generation);
    struct ObjectEvent *b=AtlasBehavior_Owner(d->pair[1].slot,d->pair[1].generation);
    if (!a || !b || a->frozen || b->frozen || a->heldMovementActive || b->heldMovementActive
     || Distance(a->currentCoords.x-x,a->currentCoords.y-y)>2
     || Distance(b->currentCoords.x-x,b->currentCoords.y-y)>radius) return FALSE;
    return PairVisible(a,b,AtlasAquatic_Species(AtlasActorRuntime_PeekRoster()->slots[d->pair[0].slot].key.species));
}

static bool TickEncounter(struct AtlasDuel *d, struct AtlasActorAdmissionRoster *r, int px, int py)
{
    if (!d->active) return FALSE;
    struct ObjectEvent *p=&gObjectEvents[gPlayerAvatar.objectEventId];
    int x,y;
    if (d->kind==ENCOUNTER_FOOD)
    {
        x=p->currentCoords.x+LongitudeDelta(sForage.x-px);
        y=p->currentCoords.y+sForage.y-py;
        if (!sForage.active || !Flower(x,y)) return FALSE;
    }
    else
    {
        x=p->currentCoords.x+LongitudeDelta(d->anchorX-px);
        y=p->currentCoords.y+d->anchorY-py;
        if (!BoundaryContact(d,x,y,2) || d->elapsed>=180
         || AtlasField_Calm(d->pair[0].slot,d->pair[1].slot)>=FAMILIAR
         || AtlasField_Calm(d->pair[1].slot,d->pair[0].slot)>=FAMILIAR)
            return FALSE;
    }
    return AtlasCombat_TickAt(d,r,x,y);
}

static void EndEncounter(struct AtlasDuel *d)
{
    AtlasCombat_End(d);
    if (d->kind==ENCOUNTER_FOOD) sForage.wait=12;
    else SpendBoundary(d);
}

static void AdvanceEncounters(struct AtlasActorAdmissionRoster *r, int px, int py)
{
    for (unsigned n=0; n<ENCOUNTERS; n++)
    {
        struct AtlasDuel *d=&sDuel[n];
        if (d->active)
        {
            if (!TickEncounter(d,r,px,py)) EndEncounter(d);
            continue;
        }
        if (!d->notice) continue;
        struct ObjectEvent *a=AtlasBehavior_Owner(d->pair[0].slot,d->pair[0].generation);
        struct ObjectEvent *b=AtlasBehavior_Owner(d->pair[1].slot,d->pair[1].generation);
        if (!a || !b || Distance(a->currentCoords.x-b->currentCoords.x,
                                  a->currentCoords.y-b->currentCoords.y)>3)
        {
            if (a && b && d->notice==NOTICE_OPEN) SpendBoundary(d);
            d->notice=NOTICE_NONE;
            continue;
        }
        if (d->notice==NOTICE_OPEN)
        {
            struct ObjectEvent *p=&gObjectEvents[gPlayerAvatar.objectEventId];
            int x=p->currentCoords.x+LongitudeDelta(d->anchorX-px),y=p->currentCoords.y+d->anchorY-py;
            if (!--d->noticeTicks || !BoundaryContact(d,x,y,3)
             || sWild.brains[d->pair[0].slot].fear || sWild.brains[d->pair[1].slot].fear)
                SpendBoundary(d);
        }
    }
}

bool8 AtlasDuel_Bar(unsigned slot, u32 generation, struct AtlasVitals *v, bool8 *charging)
{
    if (!AtlasBehavior_Owner(slot,generation)) return FALSE;
    *v = AtlasDuel_Health(&AtlasActorRuntime_PeekRoster()->slots[slot].key);
    struct AtlasDuel *d=AtlasField_Encounter(slot);
    *charging=FALSE;
    if (!d) return v->hp < ATLAS_FIELD_MAX_HP;
    if (AtlasCombat_Supporting(d,slot)) *charging=d->support.action.phase==DUEL_WINDUP;
    else *charging=d->action[d->pair[1].slot==slot].phase==DUEL_WINDUP;
    return TRUE;
}

static void DropPatch(void);

void AtlasField_Signal(unsigned i, unsigned mood)
{
    sForage.actor[i].quiet = 0;
    AtlasField_React(&sWild.brains[i],mood);
}

bool8 AtlasDuel_Shot(unsigned slot, u32 generation, int *x, int *y, unsigned *frame)
{
    if (!AtlasBehavior_Owner(slot,generation)) return FALSE;
    struct AtlasDuel *d=AtlasField_Encounter(slot);
    if (!d) return FALSE;
    unsigned k=d->pair[1].slot==slot;
    struct AtlasActorHandle h=d->pair[k];
    struct AtlasAction *act=&d->action[k];
    if (AtlasCombat_Supporting(d, slot))
    {
        h=d->support.owner;
        act=&d->support.action;
    }
    if (act->phase!=DUEL_WINDUP || act->move==FIELD_TACKLE
     || slot!=h.slot || generation!=h.generation) return FALSE;
    AtlasMotion_Shot(act,x,y,frame);
    return TRUE;
}

// A conscious resident's pause between withdrawal steps isn't permission
// to interfere. Use the actual pending retreat/flight decision; don't infer
// motive or change the existing HP, gray, episode or trust transaction.
// Fainted emergency care remains available when the native body is still.
bool8 AtlasBehavior_CareReady(unsigned slot,u32 generation)
{
    struct AtlasActorAdmissionRoster *r=AtlasActorRuntime_PeekRoster();
    if (!r || slot>=ATLAS_ACTOR_ROSTER_CAPACITY || r->slots[slot].generation!=generation
        || sWild.brains[slot].generation!=generation) return FALSE;
    struct ObjectEvent *a=AtlasField_Bound(&r->slots[slot]);
    if (!a || a->singleMovementActive || AtlasField_Encounter(slot)) return FALSE;
    struct AtlasVitals v=AtlasDuel_Health(&r->slots[slot].key);
    if (v.hp==ATLAS_FIELD_MAX_HP || v.aided) return FALSE;
    const struct AtlasIntent *intent=&sWild.brains[slot].intent;
    return !v.hp || (!sRetreat[slot].remaining
        && !(intent->direction && intent->priority==INTENT_FLEE));
}

bool8 AtlasDuel_Intervene(s16 x, s16 y)
{
    struct AtlasActorAdmissionRoster *r = AtlasActorRuntime_PeekRoster();
    if (!r || !AtlasWorld_IsActive() || AtlasWorld_InCave() || ArePlayerFieldControlsLocked()) return FALSE;
    for (unsigned i=0; i<ATLAS_ACTOR_ROSTER_CAPACITY; i++)
    {
        struct ObjectEvent *a=AtlasField_Bound(&r->slots[i]);
        if (!a || a->currentCoords.x!=x || a->currentCoords.y!=y
         || r->slots[i].generation!=sWild.brains[i].generation) continue;
        struct AtlasDuel *d=AtlasField_Encounter(i);
        if (d)
        {
            for (unsigned k=0; k<2; k++)
                if (!AtlasBehavior_Owner(d->pair[k].slot,d->pair[k].generation)) return FALSE;
            EndEncounter(d);
            if (d->kind==ENCOUNTER_FOOD)
            {
                DropPatch();
                sForage.regroup=180;
            }
            AtlasField_Signal(i,FOLLOWER_EMOTION_CURIOUS);
            return TRUE;
        }
        if (!AtlasBehavior_CareReady(i,r->slots[i].generation)
            || !AtlasDuel_Care(&r->slots[i].key)) return FALSE;
        AtlasRideTrust_SetWorld(&sRideTrust,gAtlasWorldSeed,AtlasWorld_Generation());
        AtlasRideTrust_Care(&sRideTrust,&r->slots[i].key);
        AtlasField_Signal(i,FOLLOWER_EMOTION_LOVE);
        // The original heart/bar remain. An idle dry field banner may name
        // the successful action, never promise complete recovery or consent.
        bool8 dry=FALSE;
        if (gPlayerAvatar.objectEventId<OBJECT_EVENTS_COUNT && !AtlasSwim_Submerged())
        {
            const struct ObjectEvent *p=&gObjectEvents[gPlayerAvatar.objectEventId];
            dry=p->active && p->isPlayer && Distance(x-p->currentCoords.x,y-p->currentCoords.y)==1
                && AtlasField_Dry(p->currentCoords.x,p->currentCoords.y) && AtlasField_Dry(x,y);
        }
        AtlasLocation_FirstAidFeedback(dry);
        return TRUE;
    }
    return FALSE;
}

// The actor expresses generic physical and emotional outcomes through
// existing indicators. No species-specific refusal or new visual assets.
static u8 RideAttemptMood(struct AtlasTransportResult result,bool8 calm,u8 hp)
{
    const u16 environment=ATLAS_TRANSPORT_REASON_CLEARANCE
        | ATLAS_TRANSPORT_REASON_INCLINE | ATLAS_TRANSPORT_REASON_SUPPORT
        | ATLAS_TRANSPORT_REASON_DEPTH | ATLAS_TRANSPORT_REASON_DOMAIN
        | ATLAS_TRANSPORT_REASON_DESTINATION | ATLAS_TRANSPORT_REASON_BLOCKED_TERRAIN;
    if(hp<ATLAS_FIELD_MAX_HP)return FOLLOWER_EMOTION_SAD;
    if(!calm)return FOLLOWER_EMOTION_UPSET;
    if(result.reasons&(ATLAS_TRANSPORT_REASON_CAPABILITY|ATLAS_TRANSPORT_REASON_OVERLOAD))
        return FOLLOWER_EMOTION_CURIOUS;
    if(result.reasons&environment)return FOLLOWER_EMOTION_SURPRISE;
    if(result.reaction==ATLAS_TRANSPORT_REACTION_STRAIN)return FOLLOWER_EMOTION_UPSET;
    return FOLLOWER_EMOTION_PENSIVE;
}

/* Recheck the living individual when the player commits a remembered
 * destination. The active spatial selector owns the sole allowed input
 * lock. Trust consumes no additional point or request while browsing. */
bool8 AtlasBehavior_SpatialWilling(struct AtlasActorHandle h,const struct AtlasActorSpawnKey *key)
{
    struct AtlasActorAdmissionRoster *r=AtlasActorRuntime_PeekRoster();
    if (!r || !key || h.slot>=ATLAS_ACTOR_ROSTER_CAPACITY || !AtlasWorld_IsActive()
        || AtlasWorld_InCave() || AtlasSwim_Submerged() || AtlasMount_Active()
        || (ArePlayerFieldControlsLocked()&&!AtlasSpatial_Active())
        || gPlayerAvatar.objectEventId>=OBJECT_EVENTS_COUNT
        || !AtlasWildlife_SpatialSpecies(key->species))return FALSE;
    struct AtlasActorAdmissionSlot *slot=&r->slots[h.slot];
    struct Brain *b=&sWild.brains[h.slot];
    struct ObjectEvent *a=AtlasField_Bound(slot);
    struct ObjectEvent *p=&gObjectEvents[gPlayerAvatar.objectEventId];
    if (!p->active || !p->isPlayer || !a || slot->generation!=h.generation
        || b->generation!=h.generation || !AtlasActor_SpawnKeyEquals(&slot->key,key)
        || key->layer!=ATLAS_LAYER_SURFACE
        || p->singleMovementActive || p->currentCoords.x!=p->previousCoords.x
        || p->currentCoords.y!=p->previousCoords.y || gPlayerAvatar.tileTransitionState==T_TILE_TRANSITION
        || sWild.running || sWild.rideSprintAlarm[h.slot] || a->singleMovementActive
        || a->heldMovementActive || a->frozen || sRetreat[h.slot].remaining
        || sForage.actor[h.slot].avoid || sForage.actor[h.slot].interest
        || sRivalry[h.slot].mode || b->fear || b->noise || b->intent.priority>INTENT_ALERT
        || AtlasField_Encounter(h.slot) || AtlasDuel_Health(key).hp!=ATLAS_FIELD_MAX_HP
        || Distance(a->currentCoords.x-p->currentCoords.x,a->currentCoords.y-p->currentCoords.y)!=1
        || !AtlasField_Dry(p->currentCoords.x,p->currentCoords.y)
        || !AtlasField_Dry(a->currentCoords.x,a->currentCoords.y)
        || !AtlasField_ClearLane(a->currentCoords.x,a->currentCoords.y,
            p->currentCoords.x-a->currentCoords.x,p->currentCoords.y-a->currentCoords.y,a,p))return FALSE;
    return AtlasRideTrust_Points(&sRideTrust,key)>=ATLAS_RIDE_TRUST_REQUIRED;
}

// An explicit greet is not a capture or command. Action priority belongs to
// existing care/duel handling for ordinary A; the field passes A+R as a
// separate voluntary ride request. No target means ordinary field input.
bool8 AtlasBehavior_RideInteract(s16 x,s16 y,bool8 request)
{
    struct AtlasActorAdmissionRoster *r=AtlasActorRuntime_PeekRoster();
    if(!r || !AtlasWorld_IsActive() || AtlasWorld_InCave()
     || AtlasMount_Active() || ArePlayerFieldControlsLocked()
     || gPlayerAvatar.objectEventId>=OBJECT_EVENTS_COUNT)return FALSE;
    struct ObjectEvent *p=&gObjectEvents[gPlayerAvatar.objectEventId];
    if(!p->active || !p->isPlayer
     || Distance(x-p->currentCoords.x,y-p->currentCoords.y)!=1)return FALSE;
    bool8 diving=AtlasSwim_Submerged();
    bool8 water=AtlasSwim_RequiresStroke(p->currentCoords.x,p->currentCoords.y);
    if(diving && (!water || !AtlasStream_SubmergedPassable(gBackupMapLayout.map,p->currentCoords.x,p->currentCoords.y)))
        return FALSE;
    unsigned layer=diving?ATLAS_LAYER_UNDERWATER:ATLAS_LAYER_SURFACE;
    // Quiet greetings let a swimmer or eligible sky carrier acknowledge
    // the player along a short clear cardinal lane without close pursuit.
    // Other dry actors and all ride requests still require adjacency.
    bool8 skyGreeting=!diving && !water && AtlasField_Dry(p->currentCoords.x,p->currentCoords.y);
    int dx=x-p->currentCoords.x,dy=y-p->currentCoords.y;
    unsigned range=!request && (diving || skyGreeting) ? 3 : 1;
    for(unsigned distance=1;distance<=range;distance++)
    for(unsigned i=0;i<ATLAS_ACTOR_ROSTER_CAPACITY;i++)
    {
        struct AtlasActorAdmissionSlot *slot=&r->slots[i];
        struct ObjectEvent *a=AtlasField_Bound(slot);
        struct Brain *b=&sWild.brains[i];
        int tx=p->currentCoords.x+dx*(int)distance;
        int ty=p->currentCoords.y+dy*(int)distance;
        if(!a || slot->generation!=b->generation || slot->key.layer!=layer
         || a->currentCoords.x!=tx || a->currentCoords.y!=ty)continue;
        if (distance>1 && !diving && (!skyGreeting || !AtlasField_Dry(tx,ty)
            || (!AtlasMount_CanRideSpeciesSky(slot->key.species)
                && !AtlasWildlife_SpatialSpecies(slot->key.species))))continue;
        // Ordinary swimmer A remains dive/ascent input unless the
        // facing individual is a candidate carrier in the exact medium.
        // An explicit request can ask a nearby noncarrier for a refusal;
        // only the separate mount feasibility check may commit a ride.
        if(water && (!AtlasAquatic_Species(slot->key.species)
         || !AtlasSwim_RequiresStroke(tx,ty)
         || (diving && !AtlasStream_SubmergedPassable(gBackupMapLayout.map,tx,ty))
         || (!request && !(diving ? AtlasMount_CanRideSpeciesDiving(slot->key.species)
                                  : AtlasMount_CanRideSpeciesInMode(slot->key.species,TRUE)))))
            continue;
        u32 generation=slot->generation;
        struct AtlasActorSpawnKey key=slot->key;
        struct AtlasVitals v=AtlasDuel_Health(&key);
        // Ordinary close footsteps are curiosity, not a sprint threat.
        // A cautious stationary wild Pokémon may acknowledge a deliberate
        // greeting, but active escape/retreat, injury, sprint memory and
        // combat prevent it. Mount consent additionally needs zero fear
        // and noise; greeting never interrupts the actor's flight policy.
        bool8 settled=!p->singleMovementActive
            && p->currentCoords.x==p->previousCoords.x && p->currentCoords.y==p->previousCoords.y
            && gPlayerAvatar.tileTransitionState!=T_TILE_TRANSITION && !sWild.running;
        bool8 approachable=settled && !sWild.rideSprintAlarm[i]
            && !a->singleMovementActive && !a->heldMovementActive && !a->frozen
            && !sRetreat[i].remaining && !sForage.actor[i].avoid
            && !sForage.actor[i].interest && !sRivalry[i].mode
            && b->intent.priority<=INTENT_ALERT && !AtlasField_Encounter(i)
            && v.hp>ATLAS_FIELD_INJURY
            && AtlasField_ClearLane(tx,ty,p->currentCoords.x-tx,p->currentCoords.y-ty,a,p);
        // A distant moving, distressed or obscured individual is not a
        // valid greeting target. Adjacent contact retains native reactions.
        if(distance>1 && !approachable)continue;
        bool8 calm=approachable && !b->fear && !b->noise;
        AtlasRideTrust_SetWorld(&sRideTrust,gAtlasWorldSeed,AtlasWorld_Generation());
        enum AtlasRideTrustResult consent;
        if(request)
        {
            consent=AtlasRideTrust_Request(&sRideTrust,&key,calm && v.hp==ATLAS_FIELD_MAX_HP);
            if(AtlasRideTrust_SilentResult(consent))return TRUE;
            // Spatial consent is separate from mounted movement: zero
            // spatial pace is intentional, the selector supplies the
            // exact known safe destination before any relocation.
            if (!diving && !water && AtlasWildlife_SpatialSpecies(key.species))
            {
                struct AtlasActorHandle handle={.slot=i,.generation=generation};
                if(consent==ATLAS_RIDE_TRUST_READY && AtlasBehavior_SpatialWilling(handle,&key)
                    && AtlasSpatial_Begin(handle,&key))return TRUE;
                if(AtlasBehavior_Owner(i,generation)==a)AtlasField_Signal(i,FOLLOWER_EMOTION_PENSIVE);
                return TRUE;
            }
            // Read-only fit check may explain refusal even before trust is
            // earned. Only exact individual consent authorizes commitment.
            struct AtlasTransportResult result=AtlasMount_Assess(i,generation);
            if(consent==ATLAS_RIDE_TRUST_READY && result.state!=ATLAS_TRANSPORT_BLOCKED && result.pace)
            {
                result=AtlasMount_Try(i,generation);
                // The successful commit retires the native carrier; don't
                // touch its stale slot/object/sprite after ownership transfer.
                if(AtlasMount_Active())return TRUE;
            }
            if(AtlasBehavior_Owner(i,generation)==a)
                AtlasField_Signal(i,RideAttemptMood(result,calm,v.hp));
        }
        else
        {
            consent=AtlasRideTrust_Greet(&sRideTrust,&key,approachable);
            // Untracked refused offer: no receipt, emote, intent, quiet
            // reset or caption. An exact tracked cooldown is equally quiet.
            if(AtlasRideTrust_SilentResult(consent))return TRUE;
            if(consent==ATLAS_RIDE_TRUST_GREETING)
            {
                // No freeze: permit ordinary distress/feeding/escape to
                // take precedence. The individual chooses to face the player.
                if(calm)
                {
                    AtlasIntent_Offer(&b->intent,INTENT_ALERT,
                                      Toward(p->currentCoords.x-tx,p->currentCoords.y-ty),FALSE);
                    if(b->rest<72)b->rest=72;
                }
                AtlasField_Signal(i,AtlasRideTrust_Points(&sRideTrust,&key)>=ATLAS_RIDE_TRUST_REQUIRED
                    ? FOLLOWER_EMOTION_HAPPY : FOLLOWER_EMOTION_CURIOUS);
            }
            else
                AtlasField_Signal(i,FOLLOWER_EMOTION_PENSIVE);

            // The native decision above remains the sole authority. Teach
            // the next choice only for this deliberate dry adjacent offer;
            // never infer consent from motion, a prior menu, or an emote.
            if(!diving && !water && distance==1
                && AtlasField_Dry(p->currentCoords.x,p->currentCoords.y)
                && AtlasField_Dry(tx,ty))
                AtlasLocation_GreetingFeedback(consent,TRUE);
        }
        return TRUE;
    }
    return FALSE;
}

static void DropPatch(void)
{
    sForage.yieldPending=0;
    sForage.active = sForage.wait = sForage.phase = 0;
    for (unsigned i=0; i<ATLAS_ACTOR_ROSTER_CAPACITY; i++)
    {
        sForage.actor[i].interest = 0;
        sForage.actor[i].avoid = 0;
    }
}

// Resolve the whole roster together, never decrement stock per claimant.
// The outgoing native layer remains current while its encounters are ended.
// Preserve resident histories, not transient slot-dependent state.
void AtlasBehavior_LeaveLayer(struct AtlasBonds *history)
{
    for (unsigned n=0;n<ENCOUNTERS;n++)
        if (sDuel[n].active) AtlasCombat_End(&sDuel[n]);
    for (unsigned i=0;i<ATLAS_ACTOR_ROSTER_CAPACITY;i++)
    {
        struct ObjectEvent *a=AtlasBehavior_Owner(i,sWild.brains[i].generation);
        if (a) AtlasField_Offset(a,0,0);
    }
    if (history)
    {
        const u8 detached[ATLAS_ACTOR_ROSTER_CAPACITY]={0};
        AtlasBonds_Sync(history,&sRelations,detached,FALSE);
    }
    AtlasRelations_Reset(&sRelations);
    memset(sDuel,0,sizeof(sDuel));
    memset(sRetreat,0,sizeof(sRetreat));
    memset(&sWild,0,sizeof(sWild));
    ClearDanger();
    memset(sNearMind,0,sizeof(sNearMind));
    memset(sFieldMind,0,sizeof(sFieldMind));
    memset(sRivalry,0,sizeof(sRivalry));
    memset(sGroup,0,sizeof(sGroup));
    memset(&sCalls,0,sizeof(sCalls));
    memset(sCallBearing,0,sizeof(sCallBearing));
    sForage=(__typeof__(sForage)){.seed=gAtlasWorldSeed};
    sInTick=sPublished=FALSE;
}

static void ResolvePatch(struct AtlasActorAdmissionRoster *r, int px, int py)
{
    if (!sForage.active) return;
    struct ObjectEvent *p = &gObjectEvents[gPlayerAvatar.objectEventId];
    int x = p->currentCoords.x + LongitudeDelta(sForage.x-px);
    int y = p->currentCoords.y + sForage.y-py;
    if (!Flower(x,y) || !sForage.idle)
    {
        DropPatch();
        return;
    }
    unsigned count = 0, winner = 0, hunger = 0;
    unsigned near[ATLAS_ACTOR_ROSTER_CAPACITY];
    for (unsigned i=0; i<ATLAS_ACTOR_ROSTER_CAPACITY; i++)
    {
        struct Forager *f = &sForage.actor[i];
        struct ObjectEvent *a = AtlasField_Bound(&r->slots[i]);
        if (!a || AtlasField_Encounter(i) || a->frozen || a->heldMovementActive || !f->interest || f->avoid
         || AtlasDuel_Health(&r->slots[i].key).hp <= ATLAS_FIELD_INJURY
         || sWild.brains[i].fear || f->appetite < 600) continue;
        int d = Distance(x-a->currentCoords.x,y-a->currentCoords.y);
        if (d > 2) continue;
        near[count++] = i;
        if (d > 1 || (a->singleMovementActive && sWild.brains[i].intent.walk)) continue;
        unsigned h = f->appetite >= 1200 ? 2 : 1;
        const struct AtlasActorSpawnKey *k = &r->slots[i].key, *old = &r->slots[winner].key;
        bool first = k->worldX < old->worldX || (k->worldX == old->worldX && k->worldY < old->worldY);
        if (!hunger || ar_claim(3,hunger,h,first != sForage.tie ? 2 : 1) == 2)
        {
            winner = i;
            hunger = h;
        }
    }
    if (!hunger)
    {
        sForage.phase = DISCOVERED;
        sForage.wait = 0;
        return;
    }
    struct ObjectEvent *a = AtlasField_Bound(&r->slots[winner]);
    if (sForage.phase != CONTESTED && count > 1)
    {
        for (unsigned n=0; n<count; n++)
        {
            unsigned i = near[n];
            if (i == winner || AtlasField_Calm(winner,i) >= FAMILIAR) continue;
            struct ObjectEvent *other = AtlasField_Bound(&r->slots[i]);
            int dx = other->currentCoords.x-a->currentCoords.x;
            int dy = other->currentCoords.y-a->currentCoords.y;
            if (!AtlasField_Sees(a,dx,dy)) continue;
            Warned(i, winner);
            sForage.phase = CONTESTED;
            sForage.wait = 60;
            sForage.actor[winner].quiet = 0;
            AtlasField_React(&sWild.brains[winner], FOLLOWER_EMOTION_ANGRY);
            bool stands = sWild.brains[i].temper == AR_BOLD
                || (sWild.brains[i].temper == AR_STEADY && sForage.actor[i].appetite >= 900);
            if (stands && Distance(dx,dy)==1 && sWild.brains[winner].temper != AR_TIMID
             && AtlasCombat_CanWithdraw(a,dx,dy) && AtlasCombat_CanWithdraw(other,-dx,-dy))
            {
                unsigned n=FreeEncounter(TRUE);
                if (StartEncounter(n,ENCOUNTER_FOOD,winner,i,x,y)) return;
            }
            if (sWild.brains[i].temper != AR_BOLD)
            {
                sForage.yieldPending|=1u<<i;
                sForage.actor[i].avoid = 120;
                AtlasField_React(&sWild.brains[i], FOLLOWER_EMOTION_SURPRISE);
            }
            break;
        }
    }
    if (sForage.wait) return;
    if (sForage.phase == DISCOVERED)
    {
        sForage.wait = 48;
        sForage.phase = FEEDING;
        return;
    }
    if (!AtlasOrchard_Pick(&sOrchard,sForage.x,sForage.y,FALSE))
    {
        DropPatch();
        return;
    }
    AtlasFood_Show(winner,r->slots[winner].generation,sForage.x,sForage.y,ATLAS_CUE_BERRY);
    sForage.actor[winner].appetite = 0;
    sForage.actor[winner].quiet = 0;
    sWild.brains[winner].rest = ATLAS_NATIVE_MEAL_REST;
    AtlasField_React(&sWild.brains[winner], FOLLOWER_EMOTION_HAPPY);
    sForage.tie ^= 1;

    DropPatch();
}

// Notice at the defended birthplace. A bolder stranger may stand its ground;
// only a *subsequently observed inward move* may turn that warning into a duel.
enum { BOUNDARY_NOTICE_TICKS=72 };
static bool8 WildlifeFreeStep(struct ObjectEvent *a,u8 dir);
static bool ChallengeRival(unsigned i, struct ObjectEvent *a, int px, int py)
{
    struct AtlasActorAdmissionRoster *r=AtlasActorRuntime_PeekRoster();
    if (!r || i>=ATLAS_ACTOR_ROSTER_CAPACITY || AtlasBehavior_Owner(i,sWild.brains[i].generation)!=a
     || a->frozen || a->singleMovementActive || a->heldMovementActive
     || sWild.brains[i].fear || sWild.brains[i].noise || sRetreat[i].remaining
     || sForage.actor[i].avoid || sForage.actor[i].interest || sForage.regroup
     || AtlasField_Encounter(i)) return FALSE;
    const struct AtlasActorSpawnKey *own=&r->slots[i].key;
    if (AtlasDuel_Health(own).hp<=ATLAS_FIELD_INJURY) return FALSE;
    struct ObjectEvent *p=&gObjectEvents[gPlayerAvatar.objectEventId];
    // The player is only the engine's coordinate origin, never the stimulus.
    int x=p->currentCoords.x+LongitudeDelta(own->worldX-px),y=p->currentCoords.y+own->worldY-py;
    for (unsigned n=0;n<ENCOUNTERS;n++)
    {
        struct AtlasDuel *d=&sDuel[n];
        if (d->active || d->notice!=NOTICE_OPEN) continue;
        unsigned owner=d->pair[0].slot,j=d->pair[1].slot;
        if (i!=owner && i!=j) continue;
        struct ObjectEvent *other=AtlasBehavior_Owner(j,d->pair[1].generation);
        int hx=p->currentCoords.x+LongitudeDelta(d->anchorX-px),hy=p->currentCoords.y+d->anchorY-py;
        // A generation change must never inherit a warning; these checks also
        // run before the per-frame expiry pass on the recipient's decision.
        if (!other || !BoundaryContact(d,hx,hy,3)
         || sWild.brains[owner].fear || sWild.brains[j].fear
         || sForage.actor[owner].interest || sForage.actor[j].interest
         || AtlasField_Calm(owner,j)>=FAMILIAR || AtlasField_Calm(j,owner)>=FAMILIAR
         || AtlasDuel_Health(&r->slots[owner].key).hp<=ATLAS_FIELD_INJURY
         || AtlasDuel_Health(&r->slots[j].key).hp<=ATLAS_FIELD_INJURY)
        {
            SpendBoundary(d);
            return FALSE;
        }
        int ox=other->currentCoords.x-hx,oy=other->currentCoords.y-hy;
        if (i==j)
        {
            // A visitor knows its own home, not the defender's thoughts.
            // Even a timid visitor can finish the last step back to its own
            // doorstep; a steady one may do so from two. A bold visitor may
            // simply continue what it was doing. The defender reacts to a
            // real observed step, not to these private decisions.
            int towardHomeX=x-a->currentCoords.x,towardHomeY=y-a->currentCoords.y;
            unsigned homeDistance=Distance(towardHomeX,towardHomeY);
            if (!homeDistance && Distance(ox,oy)<d->x[1]) return FALSE;
            if (homeDistance && homeDistance<=(sWild.brains[i].temper==AR_TIMID ? 1u : 2u))
            {
                u8 dir=Toward(towardHomeX,towardHomeY);
                if (Distance(ox+sX[dir],oy+sY[dir])<Distance(ox,oy) && WildlifeFreeStep(a,dir))
                    return AtlasIntent_Offer(&sWild.brains[i].intent,INTENT_SOCIAL,dir,TRUE);
            }
            if (sWild.brains[i].temper==AR_BOLD) return FALSE;
            for (unsigned k=0;k<4;k++)
            {
                unsigned dir=1+((sWild.brains[i].turn+k)&3);
                if (Distance(ox+sX[dir],oy+sY[dir])>Distance(ox,oy) && WildlifeFreeStep(a,dir))
                {
                    AtlasIntent_Offer(&sWild.brains[i].intent,INTENT_FLEE,dir,TRUE);
                    SpendBoundary(d);
                    return TRUE;
                }
            }
            return FALSE; // never punish a cornered creature
        }
        int dx=other->currentCoords.x-a->currentCoords.x,dy=other->currentCoords.y-a->currentCoords.y;
        if (d->noticeTicks>BOUNDARY_NOTICE_TICKS-12
         || Distance(dx,dy)!=1 || Distance(ox,oy)>2 || Distance(ox,oy)>=d->x[1]
         || other->singleMovementActive || !AtlasCombat_CanWithdraw(a,dx,dy)
         || !AtlasCombat_CanWithdraw(other,-dx,-dy)
         || !AtlasField_ClearLane(a->currentCoords.x,a->currentCoords.y,dx,dy,a,other)
         || !AtlasDuel_CanTrade(own,&r->slots[j].key)) return FALSE;
        return StartEncounter(n,ENCOUNTER_BOUNDARY,i,j,hx,hy);
    }
    unsigned home=Distance(a->currentCoords.x-x,a->currentCoords.y-y);
    if (home>(sWild.brains[i].temper==AR_BOLD ? 2u : 0u)) return FALSE;
    unsigned n=FreeEncounter(FALSE);
    if (n>=ENCOUNTERS) return FALSE;
    for (unsigned j=0;j<ATLAS_ACTOR_ROSTER_CAPACITY;j++)
    {
        if (i==j || AtlasField_Encounter(j)) continue;
        struct ObjectEvent *other=AtlasBehavior_Owner(j,sWild.brains[j].generation);
        const struct AtlasActorSpawnKey *peer=&r->slots[j].key;
        if (!other || other->frozen || other->heldMovementActive || sWild.brains[j].fear
         || sRetreat[j].remaining || sForage.actor[j].interest || sForage.actor[j].avoid
         || own->layer!=peer->layer || AtlasAquatic_Species(own->species)!=AtlasAquatic_Species(peer->species)
         || AtlasField_Wary(i,j) || AtlasField_Wary(j,i)
         || own->species==peer->species || AtlasGroup_InterSpeciesRole(own->species,peer->species)
         || AtlasGroup_InterSpeciesRole(peer->species,own->species)
         || AtlasField_Calm(i,j)>=FAMILIAR || AtlasField_Calm(j,i)>=FAMILIAR
         || AtlasDuel_Health(peer).hp<=ATLAS_FIELD_INJURY) continue;
        int ox=other->currentCoords.x-x,oy=other->currentCoords.y-y;
        int dx=other->currentCoords.x-a->currentCoords.x,dy=other->currentCoords.y-a->currentCoords.y;
        unsigned distance=Distance(ox,oy);
        // Less assertive residents need a closer territorial stimulus.
        // A timid one warns at its own home only on recognizing a natural
        // rival; it still flees instead when there is an active threat.
        if (sWild.brains[i].temper!=AR_BOLD && (distance!=2 ||
             (sWild.brains[i].temper==AR_TIMID && !AtlasRivalry_Threatens(peer->species,own->species)))) continue;
        if (distance<2 || distance>3 || !PairVisible(a,other,AtlasAquatic_Species(own->species))
         || !AtlasField_ClearLane(a->currentCoords.x,a->currentCoords.y,dx,dy,a,other)
         || !AtlasField_Habitable(a,a->currentCoords.x,a->currentCoords.y)
         || !AtlasField_Habitable(other,other->currentCoords.x,other->currentCoords.y)) continue;
        bool duplicate=FALSE;
        for (unsigned k=0;k<ENCOUNTERS;k++)
        {
            const struct AtlasDuel *seen=&sDuel[k];
            bool hasSelf=seen->pair[0].slot==i || seen->pair[1].slot==i;
            bool hasPeer=seen->pair[0].slot==j || seen->pair[1].slot==j;
            // Pending warnings use disjoint lives; spent warnings bar only
            // this pair and do not monopolize the production slot.
            if ((seen->notice==NOTICE_OPEN && (hasSelf || hasPeer))
             || (seen->notice==NOTICE_SPENT && hasSelf && hasPeer)) duplicate=TRUE;
        }
        if (duplicate) continue;
        sDuel[n]=(struct AtlasDuel){.kind=ENCOUNTER_BOUNDARY,.notice=NOTICE_OPEN,.noticeTicks=BOUNDARY_NOTICE_TICKS,
            .pair={AtlasField_Voice(i),AtlasField_Voice(j)},.anchorX=own->worldX,.anchorY=own->worldY};
        sDuel[n].x[1]=distance; // baseline from the defender's actual observation, not the visitor's AI
        AtlasField_Signal(i,FOLLOWER_EMOTION_ANGRY);
        AtlasField_Signal(j,FOLLOWER_EMOTION_SURPRISE);
        return TRUE;
    }
    return FALSE;
}

// Aquatic perceptions must stay in one connected, actually loaded water
// medium. General surface sight alone can see across narrow dry banks.
static bool RivalryFishBlocked(int dx,int dy,void *context)
{
    struct ObjectEvent *a=context;
    return !AtlasBehavior_WaterStep(a,a->currentCoords.x+dx,a->currentCoords.y+dy);
}
static bool RivalrySees(struct ObjectEvent *a,struct ObjectEvent *other,bool8 aquatic)
{
    int dx=other->currentCoords.x-a->currentCoords.x,dy=other->currentCoords.y-a->currentCoords.y;
    if (!AtlasField_Habitable(a,a->currentCoords.x,a->currentCoords.y)
     || !AtlasField_Habitable(other,other->currentCoords.x,other->currentCoords.y)) return FALSE;
    unsigned face=a->facingDirection;
    return face<=DIR_EAST && AtlasSight_Visible(dx,dy,sX[face],sY[face],
        aquatic ? RivalryFishBlocked : AtlasField_Blocked,a);
}
static bool8 WildlifeFreeStep(struct ObjectEvent *a,u8 dir)
{
    if (dir<1 || dir>4) return FALSE;
    // Do not request a native collision probe on an occupied object cell.
    int x=a->currentCoords.x+sX[dir],y=a->currentCoords.y+sY[dir];
    for (unsigned n=0;n<OBJECT_EVENTS_COUNT;n++)
        if (&gObjectEvents[n]!=a && gObjectEvents[n].active && !AtlasBehavior_IsOtherLayer(&gObjectEvents[n])
         && ((gObjectEvents[n].currentCoords.x==x && gObjectEvents[n].currentCoords.y==y)
          || (gObjectEvents[n].previousCoords.x==x && gObjectEvents[n].previousCoords.y==y))) return FALSE;
    return AtlasField_Legal(a,dir);
}
static bool8 RivalryStep(struct ObjectEvent *a,int dx,int dy,u8 dir,bool8 flee)
{
    if (dir<1 || dir>4) return FALSE;
    int distance=Distance(dx,dy),next=Distance(dx-sX[dir],dy-sY[dir]);
    if (flee ? next<=distance : next>=distance || next<2) return FALSE;
    return WildlifeFreeStep(a,dir);
}
static bool8 RivalryGuarded(unsigned j,struct ObjectEvent *a)
{
    return a->frozen || a->heldMovementActive || sRetreat[j].remaining
        || sForage.actor[j].interest || AtlasField_Encounter(j);
}
static bool8 RivalryThreatening(unsigned challenger,unsigned opponent,struct ObjectEvent *a)
{
    const struct RivalryReceipt *p=&sRivalry[challenger];
    // An accepted native step toward this exact life, not private intent,
    // is observable as threatening only while the actor is moving.
    return a->singleMovementActive && p->mode==ATLAS_RIVALRY_APPROACH && p->walk==3
        && p->ownerGeneration==sWild.brains[challenger].generation
        && p->targetSlot==opponent && p->targetGeneration==sWild.brains[opponent].generation;
}
static bool RivalryAction(struct Brain *b,struct ObjectEvent *a,bool8 fleeOnly)
{
    unsigned i=b-sWild.brains;
    struct AtlasActorAdmissionRoster *r=AtlasActorRuntime_PeekRoster();
    if (!r || i>=ATLAS_ACTOR_ROSTER_CAPACITY || AtlasBehavior_Owner(i,b->generation)!=a
     || a->frozen || a->heldMovementActive || a->singleMovementActive || b->fear || b->noise
     || sRetreat[i].remaining || AtlasField_Encounter(i)) return FALSE;
    const struct AtlasActorSpawnKey *key=&r->slots[i].key;
    struct Forager *f=&sForage.actor[i];
    unsigned hp=AtlasDuel_Health(key).hp;
    if (hp<=ATLAS_FIELD_INJURY || (!fleeOnly && (f->interest || f->avoid || b->rest || sForage.regroup)))
        return FALSE;
    struct AtlasRivalView observer={.id={.generation=b->generation,.slot=i},.species=key->species,
        .layer=key->layer,.hp=hp,.flags=fleeOnly?ATLAS_RIVAL_BUSY:0};
    struct AtlasOpponentObservation candidates[ATLAS_RIVAL_MAX_OBSERVATIONS];
    unsigned count=0;
    bool8 aquatic=AtlasAquatic_Species(key->species);
    for (unsigned j=0;j<ATLAS_ACTOR_ROSTER_CAPACITY && count<ATLAS_RIVAL_MAX_OBSERVATIONS;j++)
    {
        if (j==i) continue;
        struct ObjectEvent *peer=AtlasBehavior_Owner(j,sWild.brains[j].generation);
        if (!peer) continue;
        const struct AtlasActorSpawnKey *p=&r->slots[j].key;
        if (p->layer!=key->layer || aquatic!=AtlasAquatic_Species(p->species)
         || !(AtlasRivalry_Threatens(key->species,p->species)||AtlasRivalry_Threatens(p->species,key->species))) continue;
        int dx=peer->currentCoords.x-a->currentCoords.x,dy=peer->currentCoords.y-a->currentCoords.y;
        unsigned distance=Distance(dx,dy);
        if (!distance || distance>6 || !RivalrySees(a,peer,aquatic)) continue;
        unsigned health=AtlasDuel_Health(p).hp;
        if (!health) continue;
        unsigned flags=ATLAS_OPPONENT_VISIBLE;
        if (AtlasField_Calm(i,j)>=FAMILIAR) flags|=ATLAS_OPPONENT_FAMILIAR;
        if (RivalryGuarded(j,peer)) flags|=ATLAS_OPPONENT_GUARDED;
        // A visible approach actually issued toward this exact life can be
        // alarming even when the opponent has recognized that challenger.
        if (RivalryThreatening(j,i,peer) && AtlasRivalry_Threatens(p->species,key->species))
            flags|=ATLAS_OPPONENT_THREATENING;
        if (AtlasRivalry_Threatens(key->species,p->species) && !fleeOnly)
        {
            if (distance<=2) flags|=ATLAS_OPPONENT_REACHABLE; // only observe, never contact
            else for (unsigned d=1;d<=4;d++)
                if (RivalryStep(a,dx,dy,d,FALSE)){flags|=ATLAS_OPPONENT_REACHABLE;break;}
        }
        candidates[count++]=(struct AtlasOpponentObservation){
            .id={.generation=sWild.brains[j].generation,.slot=j},.species=p->species,
            .layer=p->layer,.distance=distance,.hp=health,.flags=flags};
    }
    struct AtlasRivalryChoice choice=AtlasRivalry_Choose(&observer,candidates,count);
    if (choice.intent!=(fleeOnly?ATLAS_RIVALRY_FLEE:ATLAS_RIVALRY_APPROACH)) return FALSE;
    struct ObjectEvent *peer=AtlasBehavior_Owner(choice.target.slot,choice.target.generation);
    if (!peer || !RivalrySees(a,peer,aquatic)) return FALSE;
    int dx=peer->currentCoords.x-a->currentCoords.x,dy=peer->currentCoords.y-a->currentCoords.y;
    u8 direction=Toward(dx,dy);bool8 walk=FALSE;
    if (fleeOnly || Distance(dx,dy)>2)
        for (unsigned n=0;n<4;n++)
        {
            u8 dir=1+((b->turn+n)&3);
            if (RivalryStep(a,dx,dy,dir,fleeOnly)){direction=dir;walk=TRUE;break;}
        }
    // A cornered opponent can face danger. A challenger cannot pursue beyond a
    // currently legal step or initiate a duel.
    if (!direction || (!fleeOnly && Distance(dx,dy)>2 && !walk)) return FALSE;
    if (!AtlasIntent_Offer(&b->intent,fleeOnly?INTENT_FLEE:INTENT_POSITION,direction,walk)) return FALSE;
    b->intent.source=INTENT_SOURCE_RIVALRY;
    sRivalry[i]=(struct RivalryReceipt){b->generation,choice.target.generation,choice.target.slot,
                                         choice.intent,direction,walk};
    if (fleeOnly)
    {
        f->interest=0;
        if (f->avoid<36) f->avoid=36;
        AtlasField_React(b,FOLLOWER_EMOTION_SURPRISE);
    }
    if (b->rest<24) b->rest=24;
    return TRUE;
}

void AtlasBehavior_RivalryClear(unsigned slot)
{
    if (slot<ATLAS_ACTOR_ROSTER_CAPACITY) sRivalry[slot]=(struct RivalryReceipt){0};
}

bool8 AtlasBehavior_RivalryPermit(struct ObjectEvent *a,u8 dir,bool8 walk)
{
    unsigned i=a->localId-100;
    if (i>=ATLAS_ACTOR_ROSTER_CAPACITY) return FALSE;
    struct RivalryReceipt *p=&sRivalry[i],receipt=*p;
    *p=(struct RivalryReceipt){0};
    struct AtlasActorAdmissionRoster *r=AtlasActorRuntime_PeekRoster();
    if (!r || !receipt.mode || receipt.walk>1 || receipt.walk!=walk || receipt.direction!=dir
     || dir<1 || dir>4 || AtlasBehavior_Owner(i,receipt.ownerGeneration)!=a
     || sWild.brains[i].generation!=receipt.ownerGeneration || sWild.brains[i].fear
     || sWild.brains[i].noise || a->frozen || a->heldMovementActive || AtlasField_Encounter(i)
     || sRetreat[i].remaining || AtlasDuel_Health(&r->slots[i].key).hp<=ATLAS_FIELD_INJURY) return FALSE;
    unsigned j=receipt.targetSlot;
    struct ObjectEvent *peer=AtlasBehavior_Owner(j,receipt.targetGeneration);
    if (!peer || sWild.brains[j].generation!=receipt.targetGeneration
     || !AtlasDuel_Health(&r->slots[j].key).hp) return FALSE;
    u16 species=r->slots[i].key.species,other=r->slots[j].key.species;
    bool8 flee=receipt.mode==ATLAS_RIVALRY_FLEE;
    if (r->slots[i].key.layer!=r->slots[j].key.layer
     || AtlasAquatic_Species(species)!=AtlasAquatic_Species(other)
     || !RivalrySees(a,peer,AtlasAquatic_Species(species))) return FALSE;
    int dx=peer->currentCoords.x-a->currentCoords.x,dy=peer->currentCoords.y-a->currentCoords.y;
    unsigned distance=Distance(dx,dy);
    if (!distance || distance>6) return FALSE;
    if (flee)
    {
        if (!AtlasRivalry_Threatens(other,species)
         || (!RivalryThreatening(j,i,peer) && (distance>3 || AtlasField_Calm(i,j)>=FAMILIAR))) return FALSE;
    }
    else
    {
        if (gPlayerAvatar.objectEventId<OBJECT_EVENTS_COUNT)
        {
            const struct ObjectEvent *player=&gObjectEvents[gPlayerAvatar.objectEventId];
            if (player->active && Distance(player->currentCoords.x-a->currentCoords.x,
                                           player->currentCoords.y-a->currentCoords.y)<=2) return FALSE;
        }
        if (receipt.mode!=ATLAS_RIVALRY_APPROACH || (!walk && distance>2)
         || !AtlasRivalry_Threatens(species,other)
         || sForage.actor[i].interest || sForage.actor[i].avoid || sForage.regroup || RivalryGuarded(j,peer)
         || AtlasField_Calm(i,j)>=FAMILIAR || AtlasDuel_Health(&r->slots[j].key).hp<=ATLAS_FIELD_INJURY)
            return FALSE;
    }
    if (walk ? !RivalryStep(a,dx,dy,dir,flee) : Toward(dx,dy)!=dir) return FALSE;
    receipt.walk+=2;*p=receipt; // accepted action, no continued authorization
    // Emit only after the originally perceived rival and action are revalidated.
    // Receiving the warning never creates a rivalry receipt or another call.
    if (flee) CallRivalWarning(i,a);
    return TRUE;
}

static bool8 GroupBusy(unsigned i,struct ObjectEvent *a)
{
    return RivalryGuarded(i,a) || sWild.brains[i].fear || sWild.brains[i].noise
        || sForage.actor[i].avoid
        || (sRivalry[i].mode && sRivalry[i].ownerGeneration==sWild.brains[i].generation);
}

// A gathering call is species-eligible, not an automatic relationship.
// Existing caller/listener generations and both earned calm memories must
// still be valid at reception. The caller must personally see its audience;
// the recipient can hear around ordinary land cover without seeing a target.
static bool RallyPeer(unsigned speaker,unsigned listener,struct ObjectEvent *from,
                      struct ObjectEvent *to,bool emitting)
{
    if (!RivalWarningPeer(speaker,listener,from,to)
     || AtlasBehavior_Owner(speaker,sWild.brains[speaker].generation)!=from
     || AtlasBehavior_Owner(listener,sWild.brains[listener].generation)!=to
     || from->singleMovementActive || to->singleMovementActive
     || GroupBusy(speaker,from) || GroupBusy(listener,to) || sForage.regroup) return FALSE;
    struct AtlasActorAdmissionRoster *r=AtlasActorRuntime_PeekRoster();
    const struct AtlasActorSpawnKey *a=&r->slots[speaker].key,*b=&r->slots[listener].key;
    if (a->species!=SPECIES_POLITOED || b->species!=SPECIES_POLIWHIRL
     || a->layer!=ATLAS_LAYER_SURFACE || b->layer!=ATLAS_LAYER_SURFACE
     || AtlasDuel_Health(a).hp<=ATLAS_FIELD_INJURY) return FALSE;
    int dx=to->currentCoords.x-from->currentCoords.x,dy=to->currentCoords.y-from->currentCoords.y;
    if (Distance(dx,dy)<3 || (emitting && !AtlasField_Sees(from,dx,dy))) return FALSE;
    if (gPlayerAvatar.objectEventId<OBJECT_EVENTS_COUNT)
    {
        const struct ObjectEvent *p=&gObjectEvents[gPlayerAvatar.objectEventId];
        if (p->active && (Distance(p->currentCoords.x-from->currentCoords.x,
                                  p->currentCoords.y-from->currentCoords.y)<=2
                       || Distance(p->currentCoords.x-to->currentCoords.x,
                                  p->currentCoords.y-to->currentCoords.y)<=2)) return FALSE;
    }
    return TRUE;
}

static void CallRally(struct Brain *b,struct ObjectEvent *a)
{
    unsigned i=b-sWild.brains;
    struct AtlasActorAdmissionRoster *r=AtlasActorRuntime_PeekRoster();
    if (b->turn%ATLAS_RALLY_DECISIONS || !r || i>=ATLAS_ACTOR_ROSTER_CAPACITY
     || r->slots[i].key.species!=SPECIES_POLITOED
     || AtlasBehavior_Owner(i,b->generation)!=a) return;
    if (sCalls.voice[i].generation==b->generation && sCalls.voice[i].remaining) return;
    // Use the existing voice/audience table; no relationship, route, or
    // command queue is created. The caller is free to keep its own plans.
    u32 audience[ATLAS_ACTOR_ROSTER_CAPACITY]={0};
    bool any=FALSE;
    for (unsigned j=0;j<ATLAS_ACTOR_ROSTER_CAPACITY;j++)
    {
        struct ObjectEvent *other=AtlasBehavior_Owner(j,sWild.brains[j].generation);
        if (RallyPeer(i,j,a,other,TRUE))
        {
            audience[j]=sWild.brains[j].generation;
            any=TRUE;
        }
    }
    if (!any) return;
    SendFieldCall(i,ATLAS_CALL_RALLY,ATLAS_RALLY_TICKS,audience);
    AtlasField_React(b,FOLLOWER_EMOTION_MUSIC);
}

// Use only perceptions available to this native actor at this instant. The
// stable birth key influences rank, never the current destination or route.
static struct AtlasGroupDecision GroupDecision(struct Brain *b,struct ObjectEvent *a)
{
    struct AtlasGroupDecision none={0};
    unsigned i=b-sWild.brains;
    struct AtlasActorAdmissionRoster *r=AtlasActorRuntime_PeekRoster();
    if (!r || i>=ATLAS_ACTOR_ROSTER_CAPACITY || AtlasBehavior_Owner(i,b->generation)!=a
     || a->singleMovementActive || GroupBusy(i,a) || sForage.regroup
     || AtlasDuel_Health(&r->slots[i].key).hp<=ATLAS_FIELD_INJURY) return none;
    const struct AtlasActorSpawnKey *key=&r->slots[i].key;
    u8 nativeStyle=GroupStyle(key->species);
    u8 style=nativeStyle ? nativeStyle : AtlasGroup_CooperationType(key->species);
    if (!style) return none;
    if (gPlayerAvatar.objectEventId<OBJECT_EVENTS_COUNT)
    {
        const struct ObjectEvent *p=&gObjectEvents[gPlayerAvatar.objectEventId];
        if (p->active && Distance(p->currentCoords.x-a->currentCoords.x,
                                  p->currentCoords.y-a->currentCoords.y)<=2) return none;
    }
    struct AtlasGroupView observer={.id={.generation=b->generation,.slot=i},
        .rank=AtlasGroup_Rank(key),.layer=key->layer,.type=style,.turn=b->turn,.ready=TRUE};
    enum { GROUP_OBS_CAP = ATLAS_ACTOR_ROSTER_CAPACITY-1 < ATLAS_GROUP_MAX_PEERS ? ATLAS_ACTOR_ROSTER_CAPACITY-1 : ATLAS_GROUP_MAX_PEERS };
    struct AtlasGroupPeer peers[GROUP_OBS_CAP];
    unsigned count=0;
    for (unsigned j=0;j<ATLAS_ACTOR_ROSTER_CAPACITY && count<GROUP_OBS_CAP;j++)
    {
        if (j==i) continue;
        struct ObjectEvent *other=AtlasBehavior_Owner(j,sWild.brains[j].generation);
        if (!other) continue;
        const struct AtlasActorSpawnKey *k=&r->slots[j].key;
        enum AtlasGroupRole role=AtlasGroup_InterSpeciesRole(key->species,k->species);
        if (k->layer!=key->layer
         || AtlasAquatic_Species(k->species)!=AtlasAquatic_Species(key->species)
         || (role==ATLAS_GROUP_ROLE_NONE && (!nativeStyle || k->species!=key->species))) continue;
        int dx=other->currentCoords.x-a->currentCoords.x,dy=other->currentCoords.y-a->currentCoords.y;
        if (!Distance(dx,dy) || Distance(dx,dy)>ATLAS_GROUP_RANGE || !RivalrySees(a,other,AtlasAquatic_Species(key->species))) continue;
        unsigned flags=ATLAS_GROUP_VISIBLE|ATLAS_GROUP_COMPATIBLE;
        const struct Relation *rel=AtlasRelations_Read(&sRelations,i,j);
        if (role!=ATLAS_GROUP_ROLE_NONE)
        {
            // Intrinsic eligibility does not imply an individual relationship.
            // Both actors must have calmly observed this exact living peer.
            const struct Relation *reverse=AtlasRelations_Read(&sRelations,j,i);
            if (rel->calm>=FAMILIAR && reverse->calm>=FAMILIAR) flags|=ATLAS_GROUP_FAMILIAR;
            if (rel->wary || reverse->wary) flags|=ATLAS_GROUP_WARY;
            flags|=role==ATLAS_GROUP_ROLE_FOLLOWER ? ATLAS_GROUP_INNATE_GUIDE : ATLAS_GROUP_INNATE_FOLLOWER;
        }
        else
        {
            if (rel->calm>=FAMILIAR) flags|=ATLAS_GROUP_FAMILIAR;
            if (rel->wary) flags|=ATLAS_GROUP_WARY;
        }
        if (GroupBusy(j,other) || AtlasDuel_Health(k).hp<=ATLAS_FIELD_INJURY) flags|=ATLAS_GROUP_BUSY;
        int mx=other->currentCoords.x-other->previousCoords.x,my=other->currentCoords.y-other->previousCoords.y;
        u8 heading=0;
        if (other->singleMovementActive && Distance(mx,my)==1)
        {
            heading=Toward(mx,my);
            flags|=ATLAS_GROUP_MOVING;
        }
        peers[count++]=(struct AtlasGroupPeer){.id={.generation=sWild.brains[j].generation,.slot=j},
            .rank=AtlasGroup_Rank(k),.layer=k->layer,.dx=dx,.dy=dy,.heading=heading,.flags=flags};
    }
    if (!count) return none;
    for (unsigned d=1;d<=4;d++)
        if (WildlifeFreeStep(a,d)) observer.legal|=1u<<d;
    return AtlasGroup_Choose(&observer,peers,count);
}

static bool GroupAction(struct Brain *b,struct ObjectEvent *a)
{
    // No extra timer/Brain field and no group-induced rest that could block
    // a hunger or rivalry decision. Every other scheduled turn is enough.
    if (b->turn&1) return FALSE;
    // Gathering uses this same low-priority decision lane, after food and
    // rivalry; every eighth scheduled decision is enough for a local cue.
    CallRally(b,a);
    struct AtlasGroupDecision choice=GroupDecision(b,a);
    if (!choice.action || !AtlasIntent_Offer(&b->intent,INTENT_SOCIAL,choice.direction,TRUE)) return FALSE;
    b->intent.source=INTENT_SOURCE_GROUP;
    sGroup[b-sWild.brains]=(struct GroupReceipt){b->generation,choice.guide.generation,
        choice.guide.slot,choice.action,choice.direction,1};
    return TRUE;
}

void AtlasBehavior_GroupClear(unsigned slot)
{
    if (slot<ATLAS_ACTOR_ROSTER_CAPACITY) sGroup[slot]=(struct GroupReceipt){0};
}

bool8 AtlasBehavior_GroupPermit(struct ObjectEvent *a,u8 dir,bool8 walk)
{
    unsigned i=a->localId-100;
    if (i>=ATLAS_ACTOR_ROSTER_CAPACITY) return FALSE;
    struct GroupReceipt receipt=sGroup[i];
    AtlasBehavior_GroupClear(i);
    if (receipt.state!=1 || !walk || receipt.direction!=dir || dir<1 || dir>4
     || AtlasBehavior_Owner(i,receipt.ownerGeneration)!=a
     || sWild.brains[i].generation!=receipt.ownerGeneration) return FALSE;
    struct AtlasGroupDecision choice=GroupDecision(&sWild.brains[i],a);
    if (choice.action!=receipt.action || choice.direction!=dir
     || choice.guide.slot!=receipt.targetSlot || choice.guide.generation!=receipt.targetGeneration) return FALSE;
    receipt.state=3;
    sGroup[i]=receipt; // observed acceptance only, never ongoing authority
    return TRUE;
}

/* A water tile that blocks a land actor is not an opaque wall. Do not use
 * this distinction to change what an actor can legally walk on or shoot at. */
static bool OpaqueToObserver(int dx,int dy,void *context)
{
    const struct ObjectEvent *a=context;
    int x=a->currentCoords.x+dx,y=a->currentCoords.y+dy;
    return AtlasStream_SightTile(gBackupMapLayout.map,x,y,AtlasSwim_Submerged())<ATLAS_OPTIC_OPEN;
}

#include "atlas_peer_attention.inc"
static u32 ResidentHash(const struct AtlasActorSpawnKey *k)
{
    return k->worldSeed ^ (u32)k->worldX * 2654435761u ^ (u32)k->worldY * 2246822519u ^ k->species ^ (u32)k->layer*0x9E3779B1u;
}
static u8 ResidentTemper(const struct AtlasActorSpawnKey *k,u32 hash)
{
    u8 temper = (hash >> 16) % 3;
    if (hash & 1)
    {
        if (k->species == SPECIES_ZIGZAGOON) temper = AR_TIMID;
        if (k->species == SPECIES_POOCHYENA) temper = AR_BOLD;
    }
    return temper;
}
#include "atlas_danger.inc"

static u8 AttentionProfile(u16 species,u32 hash)
{
    /* Temper still controls social response; concentration varies separately.
     * Psyduck leans distractible, but individuals overlap with other species. */
    unsigned threshold=2+((hash>>27)&1);
    if (species==SPECIES_PSYDUCK && ((hash>>24)&3)!=0) threshold++;
    return (threshold-2)<<2;
}

static bool Recognized(struct Forager *f,unsigned strength)
{
    unsigned profile=f->evidence&12, threshold=2+(profile>>2);
    /* Store at most three prior units. The current observation can reach
     * the four-unit threshold without a fourth counter bit. */
    unsigned sum=strength ? (f->evidence&3)+strength : 0;
    f->evidence=profile|(sum>3 ? 3 : sum);
    return strength && sum>=threshold;
}

static void Think(struct Brain *b, struct ObjectEvent *a, int dx, int dy, int px, int py)
{
    u8 face = a->facingDirection;
    if (face > DIR_EAST || a->frozen || a->heldMovementActive || a->singleMovementActive)
        return;
    unsigned slot=b-sWild.brains, distance=Distance(dx,dy);
    unsigned strength=0;
    unsigned visibility=AtlasField_Visibility(AtlasSwim_Submerged()?ATLAS_LAYER_UNDERWATER:ATLAS_LAYER_SURFACE);
    if ((!AtlasSwim_Submerged() || !AtlasField_Dry(a->currentCoords.x,a->currentCoords.y)) && AtlasSight_InRange(dx,dy)
     && (unsigned)(dx*dx+dy*dy)<=visibility*visibility)
    {
        int x=a->currentCoords.x,y=a->currentCoords.y;
        unsigned target=AtlasStream_SightTile(gBackupMapLayout.map,x+dx,y+dy,AtlasSwim_Submerged());
        if (target!=ATLAS_OPTIC_UNKNOWN
         && AtlasStream_SightTile(gBackupMapLayout.map,x,y,AtlasSwim_Submerged())!=ATLAS_OPTIC_UNKNOWN)
            strength=AtlasSight_Evidence(dx,dy,sX[face],sY[face],sWild.stepping || sWild.running,
                         target==ATLAS_OPTIC_COVER,OpaqueToObserver,a);
    }
    bool seen=Recognized(&sForage.actor[slot],strength);
    bool discovered=seen && !b->sight;
    unsigned response=AR_HOLD;
    if (seen)
    {
        b->seenX = px;
        b->seenY = py;
        b->noise = 0;
        b->sight = 120;
        // The pre-existing response rule receives earned individual trust
        // only for an exact live generation. Zero trust preserves every
        // ordinary response; sprint/noise threats still override familiarity.
        unsigned trust=0;
        struct AtlasActorAdmissionRoster *r=AtlasActorRuntime_PeekRoster();
        if(r && slot<ATLAS_ACTOR_ROSTER_CAPACITY && r->slots[slot].generation==b->generation
         && AtlasField_Bound(&r->slots[slot])==a)
            trust=AtlasRideTrust_Points(&sRideTrust,&r->slots[slot].key)*64;
        response=ar_response(trust,b->temper,sWild.running,distance);
        if (response==AR_FLEE)
        {
            if (sWild.running) sWild.rideSprintAlarm[slot]=36;
            if (!b->fear)
            {
                AtlasField_CallPeers(b-sWild.brains,ATLAS_CALL_ALARM,36);
                AtlasField_React(b,FOLLOWER_EMOTION_SURPRISE);
            }
            b->fear = 36;
        }
    }
    sRivalry[b-sWild.brains]=(struct RivalryReceipt){0};
    sGroup[b-sWild.brains]=(struct GroupReceipt){0};
    b->intent=(struct AtlasIntent){0};
    b->turn++;
    unsigned noticed;
    if (b->fear && b->sight)
    {
        dx += LongitudeDelta(b->seenX - px);
        dy += b->seenY - py;
        for (int j = 0; j < 4; j++)
        {
            u8 dir = 1 + ((b->turn + j) & 3);
            if (Distance(dx - sX[dir], dy - sY[dir]) > Distance(dx, dy) && AtlasField_Legal(a, dir))
            {
                AtlasIntent_Offer(&b->intent,INTENT_FLEE,dir,TRUE);
                return;
            }
        }
        // Cornered. Face the last known threat and retry next decision.
    }
    else if (AtlasField_Encounter(b-sWild.brains))
        return;
    else
    {
        if (sDanger.age && DangerNative(slot,a,px-dx,py-dy)) return;
        noticed=NativeNoticed(slot,a,px-dx,py-dy);
        /* Hearing isn't recognition. Consume the event once: the anchor is
         * one tile along the bearing at emission, never the unseen player. */
        bool heard=b->noise!=0;
        u8 soundDir=DIR_NONE;
        if (heard)
        {
            soundDir=Toward(dx+LongitudeDelta(b->heardX-px),dy+b->heardY-py);
            b->noise=0;
        }
        if (HearAlarm(slot,a) || RivalryAction(b,a,TRUE) || HearRival(slot,a)
         || PeerAction(b,a,TRUE)) return;
        // A fresh close visual clash already qualifies this timid resident
        // to give room. Honour that beat before a meal consumes the cue.
        // Distant/uncertain clashes and other temperaments keep food priority.
        if (CloseClashNeedsRoom(b,&sNearMind[slot],noticed) && NoticeAction(slot,a,noticed)) return;
        bool dry=AtlasField_Dry(a->currentCoords.x,a->currentCoords.y);
        if (WaterForage(b,a,dx,dy,px,py) || (dry && Forage(b,a,dx,dy,px,py))
         || (dry && LandForage(b,a,dx,dy,px,py)) || HearFood(slot,a)) return;
        if (noticed>=PEER_HEARD_CLASH && NoticeAction(slot,a,noticed)) return;
         // A real feeding opportunity wins. Hunger alone is not a lock: a
         // hungry animal with nothing to eat can still defend its own ground.
        if ((!heard && ChallengeRival(slot,a,px,py))
         || (dry && Tend(b,a,dx,dy,px,py)) || RivalryAction(b,a,FALSE)
         || (!heard && (HearRally(slot,a) || GroupAction(b,a) || PeerAction(b,a,FALSE)))) return;

        if (soundDir)
        {
            /* One orienting beat, or one legal investigation step for a
             * bold, rested listener already facing the cue. No pursuit. */
            bool investigate=b->temper==AR_BOLD && soundDir==face && !b->rest;
            AtlasIntent_Offer(&b->intent,INTENT_ALERT,soundDir,investigate && AtlasField_Legal(a,soundDir));
            b->rest=24;
            return;
        }
        if (discovered && Toward(dx,dy)!=face)
        {
            AtlasIntent_Offer(&b->intent,INTENT_ALERT,Toward(dx,dy),FALSE);
            return;
        }
        if (noticed==PEER_SEEN && NoticeAction(slot,a,noticed)) return;
        if (b->rest) return;
        b->rest=72;
        if (seen && response==AR_APPROACH && distance>2)
        {
            u8 toward=Toward(dx,dy);
            if (AtlasField_Legal(a,toward))
            {
                AtlasIntent_Offer(&b->intent,INTENT_SOCIAL,toward,TRUE);
                return;
            }
        }
        u8 dir=1+((b->turn^(b->turn>>2))&3);
        bool walk=AtlasField_Legal(a,dir);
        if (walk && dry && !b->fear && sForage.actor[slot].appetite<BERRY_HUNGRY)
        {
            struct AtlasActorAdmissionRoster *r=AtlasActorRuntime_PeekRoster();
            if (r && r->slots[slot].generation==b->generation
             && AtlasField_Bound(&r->slots[slot])==a
             && AtlasActivity_PauseOptional(&r->slots[slot].key,gTimeOfDay,
                                            sForage.actor[slot].appetite,b->turn))
                return;
        }
        AtlasIntent_Offer(&b->intent,INTENT_IDLE,dir,walk);
        return;
    }
    u8 dir=Toward(dx,dy);
    if (dir!=face) AtlasIntent_Offer(&b->intent,INTENT_ALERT,dir,FALSE);
}

// The previous encounter owns this short escort. A new Challenge replaces
// both handles and the timer together. Never lead the injured actor or
// occupy its next retreat tile.
static bool Escort(unsigned i, struct ObjectEvent *a)
{
    if (AtlasField_Encounter(i)) return FALSE;
    unsigned n=0;
    while (n<ENCOUNTERS && (sDuel[n].active || !sDuel[n].support.escort
        || sDuel[n].support.owner.slot!=i)) n++;
    if (n==ENCOUNTERS) return FALSE;
    struct AtlasSupport *s=&sDuel[n].support;
    struct AtlasActorHandle h=sDuel[n].pair[s->side];
    struct ObjectEvent *friend=AtlasBehavior_Owner(h.slot,h.generation);
    struct Brain *b=&sWild.brains[i];
    if (!friend || !sRetreat[h.slot].remaining || b->generation!=s->owner.generation
     || b->fear || b->noise || a->frozen || a->heldMovementActive)
    {
        s->escort=0;
        return FALSE;
    }
    if (a->singleMovementActive) return TRUE;
    int dx=friend->currentCoords.x-a->currentCoords.x;
    int dy=friend->currentCoords.y-a->currentCoords.y;
    int distance=Distance(dx,dy);
    if (distance>5)
    {
        s->escort=0;
        return FALSE;
    }
    AtlasIntent_Offer(&b->intent,INTENT_RESCUE,Toward(dx,dy),FALSE);
    unsigned away=sRetreat[h.slot].direction;
    if (dx==-sX[away] && dy==-sY[away])
    {
        // Already in the exit. Move sideways instead of backing farther
        // down the same path.
        for (unsigned dir=1;dir<=4;dir++)
        {
            if (sX[dir]*dx+sY[dir]*dy || !AtlasField_Legal(a,dir)) continue;
            AtlasIntent_Offer(&b->intent,INTENT_RESCUE,dir,TRUE);
            break;
        }
        return TRUE;
    }
    if (distance<=1 || !AtlasField_Sees(a,dx,dy)) return TRUE;
    for (unsigned dir=1;dir<=4;dir++)
    {
        int x=dx-sX[dir], y=dy-sY[dir];
        if (Distance(x,y)>=distance || (x==-sX[away] && y==-sY[away]) || !AtlasField_Legal(a,dir))
            continue;
        AtlasIntent_Offer(&b->intent,INTENT_RESCUE,dir,TRUE);
        break;
    }
    return TRUE;
}

void AtlasBehavior_Tick(struct AtlasActorAdmissionRoster *r, s32 px, s32 py,
                        struct AtlasBonds *history, const u8 *residents)
{
    sInTick=TRUE;
    sPublished=FALSE;
    struct ObjectEvent *p = &gObjectEvents[gPlayerAvatar.objectEventId];
    RideTrustTick(r,p);
    bool8 step = sWild.stepping && gPlayerAvatar.tileTransitionState == T_TILE_CENTER;
    sWild.stepping = gPlayerAvatar.tileTransitionState == T_TILE_TRANSITION;
    if (sWild.stepping)
        sWild.running = (gPlayerAvatar.flags & PLAYER_AVATAR_FLAG_DASH) != 0;
    else if (!step)
        sWild.running = FALSE;
    if (sForage.seed != gAtlasWorldSeed)
    {
        for (unsigned n=0;n<ENCOUNTERS;n++)
            if (sDuel[n].active) AtlasCombat_End(&sDuel[n]);
        memset(sDuel,0,sizeof(sDuel));
        sForage = (__typeof__(sForage)){.seed = gAtlasWorldSeed};
        AtlasBehavior_ResetFarm();
        memset(sRivalry,0,sizeof(sRivalry));
        memset(sGroup,0,sizeof(sGroup));
        AtlasRelations_Reset(&sRelations);
        memset(&sCalls,0,sizeof(sCalls));
        memset(sCallBearing,0,sizeof(sCallBearing));
    }
    AgeDanger();
    AtlasCalls_Tick(&sCalls);
    if (sForage.idle && !FoodCombat()) sForage.idle--;
    AtlasOrchard_Tick(&sOrchard);
    AtlasWaterFood_SetWorld(&sWaterFood,gAtlasWorldSeed,AtlasWorld_Generation());
    AtlasWaterFood_Tick(&sWaterFood,1);
    AtlasLandFood_SetWorld(&sLandFood,gAtlasWorldSeed,AtlasWorld_Generation());
    AtlasLandFood_Tick(&sLandFood,1);
    if (sForage.wait) sForage.wait--;
    if (sForage.regroup) sForage.regroup--;
    for (unsigned n=0; n<ENCOUNTERS; n++)
    {
        if (sDuel[n].support.escort) sDuel[n].support.escort--;
    }
    unsigned phase=sWild.phase;
    sWild.phase=AtlasSchedule_Next(phase);
    if (history) AtlasBonds_Sync(history,&sRelations,residents,phase==0);
    for (unsigned i = 0; i < ATLAS_ACTOR_ROSTER_CAPACITY; i++)
    {
        struct AtlasActorAdmissionSlot *slot = &r->slots[i];
        struct ObjectEvent *a = AtlasField_Bound(slot);
        struct Brain *b = &sWild.brains[i];
        if (!a) continue;
        if (b->generation != slot->generation)
        {
            sPublished=FALSE;
            if (!history || !residents[i]) ForgetActor(i);
            sForage.yieldPending&=~(1u<<i);
            sRetreat[i].remaining = 0;
            sWild.rideSprintAlarm[i]=0;
            sNearMind[i]=(struct PeerMind){0};
            sDangerNative[i]=(struct DangerMind){0};
            sRivalry[i]=(struct RivalryReceipt){0};
            sGroup[i]=(struct GroupReceipt){0};
            const struct AtlasActorSpawnKey *k = &slot->key;
            u32 hash=ResidentHash(k);
            u8 temper=ResidentTemper(k,hash);
            sForage.actor[i] = (struct Forager){.appetite = AtlasOrchard_Appetite(&sOrchard,residents ? residents[i] : 0,k,0),
                .evidence=AttentionProfile(k->species,hash)};
            struct AtlasTrack *meal=MealTrack(slot,residents?residents[i]:0);
            unsigned remaining=meal?AtlasRoam_MealRemaining(sSensingPool,meal):0;
            *b = (struct Brain){.generation = slot->generation, .temper = temper, .turn = hash >> 8,
                               .rest = remaining?remaining:24};
        }
        struct Forager *f = &sForage.actor[i];
        if (f->appetite < 1200) f->appetite++;
        if (f->interest) f->interest--;
        if (f->avoid) f->avoid--;
        if (f->quiet) f->quiet--;
        if (sNearMind[i].ttl && !--sNearMind[i].ttl) sNearMind[i].kind=PEER_NONE;
        if (b->rest) b->rest--;
        if (b->noise) b->noise--;
        if (sWild.rideSprintAlarm[i]) sWild.rideSprintAlarm[i]--;
        if (b->fear) b->fear--;
        if (b->sight) b->sight--;
        if (sPublished) Attention(i,a);
        struct AtlasVitals v = AtlasDuel_Health(&slot->key);
        if ((AtlasField_Encounter(i) || v.hp < ATLAS_FIELD_MAX_HP) && AtlasSchedule_Due(phase,i,ATLAS_ACTOR_ROSTER_CAPACITY))
            AtlasDuel_ShowBar(i,slot->generation);
        if (!v.hp) continue;
        if (sRetreat[i].remaining) sRetreat[i].remaining--;
        if (v.hp < ATLAS_FIELD_MAX_HP && (b->fear || (b->intent.walk && a->singleMovementActive)))
            AtlasDuel_Busy(&slot->key);
        int dx = p->currentCoords.x - a->currentCoords.x;
        int dy = p->currentCoords.y - a->currentCoords.y;
        if ((sForage.yieldPending&(1u<<i)) && sForage.active && !AtlasSwim_Submerged())
        {
            int sx=a->currentCoords.x-a->previousCoords.x,sy=a->currentCoords.y-a->previousCoords.y;
            int rx=LongitudeDelta(sForage.x-px)+dx,ry=sForage.y-py+dy;
            if (!f->avoid && !sRetreat[i].remaining) sForage.yieldPending&=~(1u<<i);
            else if (a->singleMovementActive && Distance(sx,sy)==1 && Distance(rx,ry)>Distance(rx+sx,ry+sy))
            {
                AtlasFood_Show(i,slot->generation,AtlasRoam_X(px-dx-sx),py-dy-sy,ATLAS_CUE_YIELD);
                sForage.yieldPending&=~(1u<<i);
            }
        }
        if (step && (!AtlasSwim_Submerged() || !AtlasField_Dry(a->currentCoords.x,a->currentCoords.y)) && HearNativeStep(a,dx,dy,sWild.running))
        {
            u8 bearing=Toward(dx,dy);
            b->heardX = px-dx+sX[bearing];
            b->heardY = py-dy+sY[bearing];
            b->noise = 36;
            if (sWild.running) sWild.rideSprintAlarm[i]=36;
        }
        if (AtlasSchedule_Due(phase,i,ATLAS_ACTOR_ROSTER_CAPACITY))
        {
            // A boundary surrender is not a food reservation: both route through
            // the same legal escape without making a fabricated patch to avoid.
            if (v.hp <= ATLAS_FIELD_INJURY || (sRetreat[i].remaining && !AtlasField_Encounter(i)))
            {
                if (sRetreat[i].remaining && !a->singleMovementActive && !a->heldMovementActive
                 && !a->frozen && sRetreat[i].remaining % 48 < 12)
                {
                    unsigned away = sRetreat[i].direction;
                    for (unsigned n=0; n<4; n++)
                    {
                        unsigned dir = 1+((away-1+n)&3);
                        if (sX[dir]*sX[away]+sY[dir]*sY[away] < 0 || !AtlasField_Legal(a,dir)) continue;
                        AtlasIntent_Offer(&b->intent,INTENT_FLEE,dir,TRUE);
                        break;
                    }
                }
                continue;
            }
            if (Escort(i,a)) continue;
            u8 rid=residents?residents[i]:0;
            if (sDanger.age && rid && rid<=ATLAS_TRACKS && sFieldMind[rid-1].danger>sDangerNative[i].cue)
                sDangerNative[i]=(struct DangerMind){.cue=sFieldMind[rid-1].danger}; // a culled and readmitted resident heard the same event
            Think(b, a, dx, dy, px, py);
            if (sDanger.age && rid && rid<=ATLAS_TRACKS && sDangerNative[i].cue>sFieldMind[rid-1].danger)
                sFieldMind[rid-1].danger=sDangerNative[i].cue;
            ObservePeers(i, a);
        }
    }
    bool contested=FoodCombat();
    AdvanceEncounters(r,px,py);
    if (!contested && AtlasSchedule_Due(phase,(ATLAS_ACTOR_ROSTER_CAPACITY - 1),ATLAS_ACTOR_ROSTER_CAPACITY))
        ResolvePatch(r,px,py);
    if (residents)
        for (unsigned i=0; i<ATLAS_ACTOR_ROSTER_CAPACITY; i++)
            if (residents[i] && residents[i]<=ATLAS_TRACKS && sWild.brains[i].generation==r->slots[i].generation
             && r->slots[i].state==ATLAS_ACTOR_LIVE
             && r->slots[i].key.layer==(unsigned)AtlasSwim_Submerged())
            {
                sOrchard.hunger[residents[i]-1]=1+sForage.actor[i].appetite;
                if (!sSensingPool || residents[i]>sSensingPool->count) continue;
                struct AtlasTrack *t=&sSensingPool->tracks[residents[i]-1];
                struct Brain *b=&sWild.brains[i];
                bool fresh=b->rest==ATLAS_NATIVE_MEAL_REST && !sForage.actor[i].appetite;
                if (!fresh && !t->mealRest) continue;
                if (MealTrack(&r->slots[i],residents[i])!=t) continue;
                struct ObjectEvent *a=AtlasField_Bound(&r->slots[i]);
                unsigned remaining=AtlasRoam_MealRemaining(sSensingPool,t);
                if (a && !NativeStep(a) && b->rest && !b->fear && !AtlasField_Encounter(i)
                    && AtlasDuel_Health(&r->slots[i].key).hp>ATLAS_FIELD_INJURY
                    && (fresh || (remaining && b->rest==remaining-1)))
                    AtlasRoam_NativeMealRest(sSensingPool,t,b->rest);
                else AtlasRoam_EndMealRest(t);
            }
    sInTick=FALSE;
    sPublished=FALSE;
}

// Bind the existing resident pool only for this synchronous native pass.
void AtlasBehavior_WorldTick(struct AtlasActorAdmissionRoster *r,s32 x,s32 y,struct AtlasBonds *h,
                             const u8 *ids,struct AtlasRoam *pool)
{
    sSensingPool=pool;
    AtlasBehavior_Tick(r,x,y,h,ids);
    sSensingPool=NULL;
}
