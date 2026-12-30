#include "global.h"
#include "main.h"
#include <stdbool.h>
#include "atlas_mount.h"
#include "atlas_actor_runtime.h"
#include "atlas_aquatic.h"
#include "atlas_behavior.h"
#include "atlas_mount_motion.h"
#include "atlas_duel.h"
#include "atlas_geo.h"
#include "follower_npc.h"
#include "atlas_field_internal.h"
#include "atlas_plan.h"
#include "atlas_roam.h"
#include "atlas_transport_terrain.h"
#include "atlas_swim.h"
#include "event_object_movement.h"
#include "fieldmap.h"
#include "field_effect.h"
#include "script.h"
#include "sound.h"
#include "constants/songs.h"
#include "sprite.h"
#include "constants/event_objects.h"

/* A small transient session; nothing is serialized. The carrier uses its
 * already-loaded 32x32 native sheet/palette under the elevated original
 * trainer sprite, not a second wildlife object, or a replaced player. */
static EWRAM_DATA struct AtlasMountSession
{
    struct AtlasActorSpawnKey key;
    u8 spriteId;
    bool8 active;
    u8 boundaryRefused; // suppress repeated held-direction boundary feedback
    u8 mode; // ground, surface-water, dive or sky; uses existing alignment pad
    // Boarding location is independent of the resident's immutable birthplace.
    // Keep canonical longitude so a ride can safely cross the date line.
    s32 originX,originY;
} sMount={0};
_Static_assert(sizeof(sMount)==28,"Local carrier session budget");
_Static_assert(__builtin_offsetof(struct AtlasMountSession,spriteId)==16
    && __builtin_offsetof(struct AtlasMountSession,active)==17
    && __builtin_offsetof(struct AtlasMountSession,mode)==19
    && __builtin_offsetof(struct AtlasMountSession,originX)==20
    && __builtin_offsetof(struct AtlasMountSession,originY)==24,"Mount session observer ABI");

/* Authored young rider+equipment estimate, not a canon measurement. */
static const struct AtlasTransportBody sRider={14,4,3,450};
enum { SKY_RECOVERY_PENDING=255, SKY_CARRIER_OFFSET=-16 };

static struct ObjectEvent *Player(void)
{
    if (gPlayerAvatar.objectEventId>=OBJECT_EVENTS_COUNT)return NULL;
    struct ObjectEvent *p=&gObjectEvents[gPlayerAvatar.objectEventId];
    return p->active && p->isPlayer && p->spriteId<MAX_SPRITES
        && gSprites[p->spriteId].inUse ? p : NULL;
}

static bool8 Settled(const struct ObjectEvent *p)
{
    return p && p->currentCoords.x==p->previousCoords.x && p->currentCoords.y==p->previousCoords.y
        && !p->singleMovementActive && gPlayerAvatar.tileTransitionState!=T_TILE_TRANSITION;
}

bool8 AtlasMount_Active(void) {return sMount.active;}
bool8 AtlasMount_Water(void) {return sMount.active && (sMount.mode==ATLAS_TRANSPORT_WATER || sMount.mode==ATLAS_MOUNT_MODE_DIVE);}
bool8 AtlasMount_Diving(void) {return sMount.active && sMount.mode==ATLAS_MOUNT_MODE_DIVE;}
bool8 AtlasMount_Sky(void) {return sMount.active && sMount.mode==ATLAS_TRANSPORT_SKY;}

bool8 AtlasMount_CanRideSpecies(u16 species)
{
    struct AtlasTransportProfile profile;
    return AtlasTransport_Profile(species,&profile)
        && AtlasTransport_ProfileValid(&profile)
        && (profile.carryModes&(ATLAS_TRANSPORT_GROUND|ATLAS_TRANSPORT_WATER|ATLAS_TRANSPORT_SKY));
}

bool8 AtlasMount_CanRideSpeciesInMode(u16 species,bool8 water)
{
    struct AtlasTransportProfile profile;
    return AtlasTransport_Profile(species,&profile)
        && AtlasTransport_ProfileValid(&profile)
        && (profile.carryModes&(water?ATLAS_TRANSPORT_WATER:(ATLAS_TRANSPORT_GROUND|ATLAS_TRANSPORT_SKY)));
}

bool8 AtlasMount_CanRideSpeciesSky(u16 species)
{
    struct AtlasTransportProfile profile;
    return AtlasTransport_Profile(species,&profile)
        && AtlasTransport_ProfileValid(&profile)
        && (profile.carryModes&ATLAS_TRANSPORT_SKY);
}

bool8 AtlasMount_CanRideSpeciesDiving(u16 species)
{
    struct AtlasTransportProfile profile;
    return AtlasTransport_Profile(species,&profile)
        && AtlasTransport_ProfileValid(&profile)
        && (profile.carryModes&ATLAS_TRANSPORT_WATER) && profile.maxDiveDepthM;
}

/* After native CameraUpdate the settled player occupies the save/map tile.
 * Require this invariant before recording origin or issuing a new stride.
 * AtlasWorld_GetPosition then composes the current streamed chunk coordinates. */
static bool8 BoardingPosition(const struct ObjectEvent *p,s32 *x,s32 *y)
{
    if (!p || !gSaveBlock1Ptr
        || p->currentCoords.x!=gSaveBlock1Ptr->pos.x+MAP_OFFSET
        || p->currentCoords.y!=gSaveBlock1Ptr->pos.y+MAP_OFFSET)return FALSE;
    AtlasWorld_GetPosition(x,y);
    if (*y< -ATLAS_WORLD_HALF_HEIGHT || *y>=ATLAS_WORLD_HALF_HEIGHT
        || *x<0 || *x>=ATLAS_WORLD_WIDTH)return FALSE;
    return TRUE;
}

static bool8 LocalField(void)
{
    return AtlasWorld_IsActive() && !AtlasWorld_InCave() && gAtlasPlanReady
        && (gPlayerAvatar.flags&PLAYER_AVATAR_FLAG_ON_FOOT);
}

static unsigned CurrentLayer(void)
{
    return AtlasSwim_Submerged()?ATLAS_LAYER_UNDERWATER:ATLAS_LAYER_SURFACE;
}

static bool8 SessionField(void)
{
    return LocalField() && sMount.key.layer==CurrentLayer()
        && sMount.key.worldSeed==gAtlasWorldSeed
        && sMount.key.generationVersion==AtlasWorld_Generation()
        && (!!AtlasMount_Diving()==!!AtlasSwim_Submerged());
}

static u8 BoardingMode(const struct ObjectEvent *p,u16 species)
{
    if(AtlasSwim_Submerged())return ATLAS_MOUNT_MODE_DIVE;
    if (AtlasSwim_RequiresStroke(p->currentCoords.x,p->currentCoords.y))
        return ATLAS_TRANSPORT_WATER;
    struct AtlasTransportProfile profile;
    if (AtlasTransport_Profile(species,&profile)
        && !(profile.carryModes&ATLAS_TRANSPORT_GROUND)
        && (profile.carryModes&ATLAS_TRANSPORT_SKY))
        return ATLAS_TRANSPORT_SKY;
    return ATLAS_TRANSPORT_GROUND;
}

/* The terrain adapter supplies measured loaded-grid structure, with
 * corridor width as an authored metre-per-tile scale. Open outdoor
 * vertical/length limits and solid footing are explicit approximations,
 * not invented cave ceiling or actual load measurements. The
 * native stair action supports only known grades; boarding deliberately
 * requires level ground. An accepted traversal returns the exact native
 * grade, rather than inferring an incline from the art or carrier pace. */
static struct AtlasTransportResult GroundResult(u16 species,s16 x,s16 y,s16 nx,s16 ny,s8 *grade)
{
    if (grade)*grade=0;
    struct AtlasTransportProfile profile;
    struct AtlasTransportReadout read;
    if (!AtlasTransport_Profile(species,&profile))return AtlasMount_Stop(ATLAS_TRANSPORT_REASON_CAPABILITY);
    if (!AtlasTransportTerrain_Sample(gBackupMapLayout.map,FALSE,x,y,nx,ny,&read))
        return AtlasMount_Stop(ATLAS_TRANSPORT_REASON_UNVERIFIED);
    return AtlasMount_GroundPolicy(&sRider,&profile,&read,grade);
}

/* Surface mount movement does not grant a new collision exception.
 * Both endpoint strokes must already be legal for the native swimmer.
 * The exact readout supplies draft and lateral-clearance receipts. */
static struct AtlasTransportResult WaterResult(u16 species,s16 x,s16 y,s16 nx,s16 ny)
{
    struct AtlasTransportProfile profile;
    struct AtlasTransportReadout read;
    if (!AtlasTransport_Profile(species,&profile))return AtlasMount_Stop(ATLAS_TRANSPORT_REASON_CAPABILITY);
    if (!AtlasSwim_CanEnter(x,y) || !AtlasSwim_CanEnter(nx,ny)
        || !AtlasSwim_RequiresStroke(x,y) || !AtlasSwim_RequiresStroke(nx,ny)
        || !AtlasField_SurfaceLayer(species,x,y,ATLAS_LAYER_SURFACE)
        || !AtlasField_SurfaceLayer(species,nx,ny,ATLAS_LAYER_SURFACE))
        return AtlasMount_Stop(ATLAS_TRANSPORT_REASON_DOMAIN);
    if (!AtlasTransportTerrain_Sample(gBackupMapLayout.map,FALSE,x,y,nx,ny,&read))
        return AtlasMount_Stop(ATLAS_TRANSPORT_REASON_UNVERIFIED);
    return AtlasMount_WaterPolicy(&sRider,&profile,&read);
}

/* Underwater traversal must use both the native player's bed-aware entry
 * gate and the exact current underwater resident habitat. Neither surface
 * draft nor an aquatic species classification authorizes a submerged ride. */
static struct AtlasTransportResult DiveResult(u16 species,s16 x,s16 y,s16 nx,s16 ny)
{
    struct AtlasTransportProfile profile;
    struct AtlasTransportReadout read;
    if (!AtlasTransport_Profile(species,&profile))return AtlasMount_Stop(ATLAS_TRANSPORT_REASON_CAPABILITY);
    if (!AtlasSwim_Submerged() || !AtlasSwim_CanEnter(x,y) || !AtlasSwim_CanEnter(nx,ny)
        || !AtlasField_SurfaceLayer(species,x,y,ATLAS_LAYER_UNDERWATER)
        || !AtlasField_SurfaceLayer(species,nx,ny,ATLAS_LAYER_UNDERWATER))
        return AtlasMount_Stop(ATLAS_TRANSPORT_REASON_DOMAIN);
    if (!AtlasTransportTerrain_SampleDive(gBackupMapLayout.map,x,y,nx,ny,&read))
        return AtlasMount_Stop(ATLAS_TRANSPORT_REASON_UNVERIFIED);
    return AtlasMount_DivePolicy(&sRider,&profile,&read);
}

/* Separate outdoor airspace and dry pad receipts. The native avatar
 * checks projected actors and camera; the exact ready terrain determines
 * whether the sky edge or landing pad is physically eligible. */
static struct AtlasTransportResult SkyResult(u16 species,s16 x,s16 y,s16 nx,s16 ny,bool8 pad)
{
    struct AtlasTransportProfile profile;
    struct AtlasTransportReadout read;
    if (AtlasSwim_Submerged() || AtlasWorld_InCave() || PlayerHasFollowerNPC())
        return AtlasMount_Stop(ATLAS_TRANSPORT_REASON_DOMAIN);
    if (!AtlasTransport_Profile(species,&profile))return AtlasMount_Stop(ATLAS_TRANSPORT_REASON_CAPABILITY);
    if (!AtlasTransportTerrain_SampleSky(gBackupMapLayout.map,x,y,nx,ny,&read))
        return AtlasMount_Stop(ATLAS_TRANSPORT_REASON_UNVERIFIED);
    return AtlasMount_SkyPolicy(&sRider,&profile,&read,pad);
}

/* A dry release keeps the historically proven native dismount checks;
 * a wet release repeats the same two-endpoint draft/width policy as
 * boarding. Neither path can move the trainer or change the mode. */
bool8 AtlasMount_ReleasePolicy(u16 species,s16 x,s16 y,s16 nx,s16 ny)
{
    if (!sMount.active || sMount.key.species!=species || !SessionField())return FALSE;
    if (AtlasMount_Sky())
    {
        struct AtlasTransportResult r=SkyResult(species,x,y,nx,ny,TRUE);
        return r.state!=ATLAS_TRANSPORT_BLOCKED && r.pace;
    }
    if (AtlasMount_Water())
    {
        struct AtlasTransportResult r=AtlasMount_Diving()
            ? DiveResult(species,x,y,nx,ny) : WaterResult(species,x,y,nx,ny);
        return r.state!=ATLAS_TRANSPORT_BLOCKED && r.pace;
    }
    struct AtlasTransportReadout read;
    struct AtlasTransportProfile profile;
    if (!AtlasTransportTerrain_Sample(gBackupMapLayout.map,FALSE,x,y,nx,ny,&read)
        || !AtlasTransport_Profile(species,&profile)
        || (read.flags&(ATLAS_TRANSPORT_READ_SWIM|ATLAS_TRANSPORT_READ_FORD|ATLAS_TRANSPORT_READ_ICE|ATLAS_TRANSPORT_READ_BLOCKED))
        || !(read.flags&ATLAS_TRANSPORT_READ_DRY)
        || !(read.flags&ATLAS_TRANSPORT_READ_FLOOR_KNOWN)
        || !(read.flags&ATLAS_TRANSPORT_READ_CORRIDOR_KNOWN)
        || !(read.flags&(ATLAS_TRANSPORT_READ_GRADE_KNOWN|ATLAS_TRANSPORT_READ_LEVEL_MODEL))
        || ((read.flags&ATLAS_TRANSPORT_READ_GRADE_KNOWN)&&read.grade)
        || read.corridorWidth*10<profile.widthDm)return FALSE;
    return TRUE;
}

/* The callback identity is the presentation ownership token. The real
 * position is synchronized after native player movement/camera updates. */
static void MountSpriteCallback(struct Sprite *sprite) {(void)sprite;}

static struct Sprite *Carrier(void)
{
    if (sMount.spriteId>=MAX_SPRITES)return NULL;
    struct Sprite *s=&gSprites[sMount.spriteId];
    return s->inUse && s->callback==MountSpriteCallback ? s : NULL;
}

/* Native UpdateWalkSlowStairs owns data[7] (signed grade), data[5]
 * (pixels travelled) and data[2] (action-function index). Derive absolute
 * presentation from that same stair action, never from raised y2. */
static s8 NativeClimbOffset(const struct ObjectEvent *p,const struct Sprite *rider)
{
    return AtlasMount_ClimbOffset(p->movementActionId,rider->data[2],rider->data[7],rider->data[5]);
}

static void ReleasePresentation(void)
{
    struct Sprite *c=Carrier();
    struct ObjectEvent *p=Player();
    if (p)
    {
        struct Sprite *rider=&gSprites[p->spriteId];
        // A valid settled dismount has zero native offset; on unexpected
        // mid-stride retirement retain only the stair action's displacement.
        rider->y2=NativeClimbOffset(p,rider);
        if (AtlasMount_Sky())
        {
            p->triggerGroundEffectsOnMove=TRUE;
            p->triggerGroundEffectsOnStop=TRUE;
            rider->subspriteMode=rider->subspriteTables?SUBSPRITES_IGNORE_PRIORITY:SUBSPRITES_OFF;
        }
    }
    if (c)FieldEffectFreeGraphicsResources(c);
    sMount.active=FALSE;
    sMount.mode=0;
    sMount.spriteId=MAX_SPRITES;
}

void AtlasMount_ForceSurface(void)
{
    if(!AtlasMount_Diving())return;
    // Breath can expire during native animation, before CameraUpdate has
    // published the next completed tile. Retire only at the existing pinned
    // receipt, never the player's claimed destination, and do not try to
    // create an underwater actor while its layer is about to be retired.
    AtlasWildlife_AbandonMount(&sMount.key);
    ReleasePresentation();
}

bool8 AtlasMount_RecoverSky(void)
{
    if (!AtlasMount_Sky() || sMount.boundaryRefused!=SKY_RECOVERY_PENDING
        || !SessionField() || !Settled(Player()) || ArePlayerFieldControlsLocked())return FALSE;
    // Failure-only reload to the original dry pad in the verified same world.
    s32 x=sMount.originX,y=sMount.originY;
    AtlasWildlife_AbandonMount(&sMount.key);
    ReleasePresentation();
    AtlasWorld_Teleport(x,y);
    return TRUE;
}

void AtlasMount_OnNativeClear(void)
{
    // Emerald already cleared object/sprite ownership, so never dereference
    // the old sprite ID here. Wildlife independently releases the pin.
    memset(&sMount,0,sizeof(sMount));
    sMount.spriteId=MAX_SPRITES;
}

/* The direction latch belongs to the already-cleared copied carrier
 * sprite. Raw held keys merely distinguish a new attempt from the same
 * sustained blocked key; they do not grant or suppress any movement. */
static bool8 BankRefusalHeld(s16 direction)
{
    switch(direction)
    {
    case DIR_SOUTH:return !!(gMain.heldKeys&DPAD_DOWN);
    case DIR_NORTH:return !!(gMain.heldKeys&DPAD_UP);
    case DIR_WEST:return !!(gMain.heldKeys&DPAD_LEFT);
    case DIR_EAST:return !!(gMain.heldKeys&DPAD_RIGHT);
    default:return FALSE;
    }
}

void AtlasMount_Update(void)
{
    if (!sMount.active)return;
    struct Sprite *carrier=Carrier();
    struct ObjectEvent *p=Player();
    if (!carrier || !p || !SessionField() || !AtlasWildlife_MountPosition(&sMount.key))
    {
        if (AtlasMount_Sky() && SessionField() && p)
        {
            sMount.boundaryRefused=SKY_RECOVERY_PENDING;
            return; // field input owns the safe reload transaction
        }
        AtlasWildlife_AbandonMount(&sMount.key);
        ReleasePresentation();
        return;
    }
    struct Sprite *rider=&gSprites[p->spriteId];
    carrier->x=rider->x;
    carrier->y=rider->y;
    carrier->x2=rider->x2;
    carrier->y2=AtlasMount_Sky()?SKY_CARRIER_OFFSET:
        AtlasMount_Water()?0:NativeClimbOffset(p,rider);
    carrier->coordOffsetEnabled=rider->coordOffsetEnabled;
    carrier->invisible=rider->invisible;
    carrier->oam.priority=rider->oam.priority;
    carrier->subpriority=rider->subpriority<255?rider->subpriority+1:255;
    if (AtlasMount_Sky())
    {
        // The copied carrier owns its cleared sprite data. This short
        // aborted-landing presentation never touches a native action,
        // coordinate or collision. A real movement cancels it immediately.
        if (carrier->data[0])
            carrier->y2+=AtlasMount_LandingOffset(&carrier->data[0],Settled(p));
        // Draw above terrain canopy without changing world elevation.
        rider->oam.priority=carrier->oam.priority=0;
        rider->subspriteMode=carrier->subspriteMode=SUBSPRITES_OFF;
        rider->subpriority=0;
        carrier->subpriority=1;
    }
    else if (!AtlasMount_Water() && (carrier->data[0] || carrier->data[1]))
        carrier->y2+=AtlasMount_BankRefusalOffset(&carrier->data[0],&carrier->data[1],
                                                 BankRefusalHeld(carrier->data[1]),Settled(p));
    // This prototype uses the recognizable carrier and raised trainer art;
    // it does not claim a species-specific seated/saddle animation.
    rider->y2=carrier->y2-12;
    if (p->facingDirection<=DIR_EAST)
    {
        bool8 moving=p->currentCoords.x!=p->previousCoords.x || p->currentCoords.y!=p->previousCoords.y;
        StartSpriteAnimIfDifferent(carrier,(moving||AtlasMount_Sky())?GetMoveDirectionAnimNum(p->facingDirection):GetFaceDirectionAnimNum(p->facingDirection));
        carrier->animPaused=FALSE;
    }
}

struct AtlasTransportResult AtlasMount_Assess(unsigned slot, u32 generation)
{
    struct ObjectEvent *p=Player();
    if (sMount.active || !LocalField() || !Settled(p) || ArePlayerFieldControlsLocked())
        return AtlasMount_Stop(ATLAS_TRANSPORT_REASON_UNVERIFIED);
    struct AtlasActorAdmissionRoster *r=AtlasActorRuntime_PeekRoster();
    if (!r || slot>=ATLAS_ACTOR_ROSTER_CAPACITY)return AtlasMount_Stop(ATLAS_TRANSPORT_REASON_UNVERIFIED);
    struct AtlasActorAdmissionSlot *a=&r->slots[slot];
    struct ObjectEvent *mon=AtlasBehavior_Owner(slot,generation);
    struct Brain *brain=AtlasField_Brain(slot);
    if (!mon || !brain || a->generation!=generation || a->key.layer!=CurrentLayer()
        || !Settled(mon) || mon->heldMovementActive || mon->frozen || brain->fear
        || AtlasField_Encounter(slot) || AtlasDuel_Health(&a->key).hp!=ATLAS_FIELD_MAX_HP
        || Distance(mon->currentCoords.x-p->currentCoords.x,mon->currentCoords.y-p->currentCoords.y)!=1)
        return AtlasMount_Stop(ATLAS_TRANSPORT_REASON_UNVERIFIED);
    s32 wx,wy;
    if (!BoardingPosition(p,&wx,&wy))return AtlasMount_Stop(ATLAS_TRANSPORT_REASON_UNVERIFIED);
    u16 species=a->key.species;
    u8 mode=BoardingMode(p,species);
    bool8 eligible=mode==ATLAS_MOUNT_MODE_DIVE
        ? AtlasMount_CanRideSpeciesDiving(species)
        : AtlasMount_CanRideSpeciesInMode(species,mode==ATLAS_TRANSPORT_WATER);
    if (!eligible)return AtlasMount_Stop(ATLAS_TRANSPORT_REASON_CAPABILITY);
    struct AtlasTransportResult result=mode==ATLAS_MOUNT_MODE_DIVE
        ? DiveResult(species,mon->currentCoords.x,mon->currentCoords.y,p->currentCoords.x,p->currentCoords.y)
        : mode==ATLAS_TRANSPORT_SKY
        ? SkyResult(species,mon->currentCoords.x,mon->currentCoords.y,p->currentCoords.x,p->currentCoords.y,TRUE)
        : mode==ATLAS_TRANSPORT_WATER
        ? WaterResult(species,mon->currentCoords.x,mon->currentCoords.y,p->currentCoords.x,p->currentCoords.y)
        : GroundResult(species,mon->currentCoords.x,mon->currentCoords.y,p->currentCoords.x,p->currentCoords.y,NULL);
    if (result.state!=ATLAS_TRANSPORT_BLOCKED && result.pace
        && !AtlasWildlife_CanBeginMount((struct AtlasActorHandle){.slot=slot,.generation=generation},&a->key))
        return AtlasMount_Stop(ATLAS_TRANSPORT_REASON_UNVERIFIED);
    return result;
}

struct AtlasTransportResult AtlasMount_Try(unsigned slot,u32 generation)
{
    struct AtlasTransportResult result=AtlasMount_Assess(slot,generation);
    if (result.state==ATLAS_TRANSPORT_BLOCKED || !result.pace)return result;
    struct AtlasActorAdmissionRoster *r=AtlasActorRuntime_PeekRoster();
    struct AtlasActorAdmissionSlot *a=&r->slots[slot];
    struct ObjectEvent *mon=AtlasBehavior_Owner(slot,generation);
    u16 species=a->key.species;
    s32 originX,originY;
    struct ObjectEvent *p=Player();
    if (!mon || !BoardingPosition(p,&originX,&originY))return AtlasMount_Stop(ATLAS_TRANSPORT_REASON_UNVERIFIED);
    u8 mode=BoardingMode(p,species);

    // Share ONLY a verified already-present compressed 32x32 native
    // image/palette. CopySprite allocates one sprite slot but does not
    // duplicate tiles; the sprite's object callback/data are replaced
    // before the next frame. Its duplicate is initially invisible.
    if (mon->spriteId>=MAX_SPRITES)return AtlasMount_Stop(ATLAS_TRANSPORT_REASON_UNVERIFIED);
    struct Sprite *old=&gSprites[mon->spriteId];
    u16 graphicsId=OBJ_EVENT_MON|species;
    const struct ObjectEventGraphicsInfo *info=GetObjectEventGraphicsInfo(graphicsId);
    if (!old->inUse || !old->usingSheet || old->oam.affineMode || old->oam.shape || old->oam.size!=2
        || info->width!=32 || info->height!=32 || old->images!=info->images
        || GetSpritePaletteTagByPaletteNum(old->oam.paletteNum)!=graphicsId
        || GetSpriteTileTagByTileStart(old->sheetTileStart)==TAG_NONE)
        return AtlasMount_Stop(ATLAS_TRANSPORT_REASON_UNVERIFIED);
    unsigned free=0;
    for (unsigned i=0;i<MAX_SPRITES;i++)free+=!gSprites[i].inUse;
    if (free<=4)return AtlasMount_Stop(ATLAS_TRANSPORT_REASON_UNVERIFIED);
    u8 id=CopySprite(old,old->x,old->y,old->subpriority);
    if (id>=MAX_SPRITES)return AtlasMount_Stop(ATLAS_TRANSPORT_REASON_UNVERIFIED);
    struct Sprite *c=&gSprites[id];
    c->callback=MountSpriteCallback;
    memset(c->data,0,sizeof(c->data));
    c->invisible=TRUE;
    struct AtlasActorSpawnKey key=a->key;
    if (!AtlasWildlife_BeginMount((struct AtlasActorHandle){.slot=slot,.generation=generation},&key))
    {
        FieldEffectFreeGraphicsResources(c);
        return AtlasMount_Stop(ATLAS_TRANSPORT_REASON_UNVERIFIED);
    }
    sMount.key=key;sMount.spriteId=id;sMount.mode=mode;
    sMount.active=TRUE;
    sMount.originX=originX;sMount.originY=originY;sMount.boundaryRefused=DIR_NONE;
    if (AtlasMount_Water() || AtlasMount_Sky())AtlasSwim_OnMount();
    AtlasMount_Update();
    return result;
}

/* Called only after the ordinary settled release transaction fails.
 * A known wet/solid current projection has no landing pad here.
 * A missing/stale measurement or an otherwise dry, non-solid failure
 * (for example occupancy or resource pressure) makes no terrain claim.
 * Running and recovery transactions never reach this helper. No extra
 * sprite, sound or input lock; repeated requests cannot restart a pulse. */
static void SkyLandingRefusal(const struct ObjectEvent *p)
{
    struct Sprite *carrier=Carrier();
    if (!AtlasMount_Sky() || !SessionField() || !carrier || carrier->data[0])return;
    u16 entry,semantics;
    if (AtlasStream_ReadLocalSemantics(gBackupMapLayout.map,p->currentCoords.x,p->currentCoords.y,&entry,&semantics))
        carrier->data[0]=AtlasMount_LandingStart(entry,semantics);
}

bool8 AtlasMount_Dismount(void)
{
    if (!sMount.active)return TRUE;
    struct ObjectEvent *p=Player();
    if ((AtlasMount_Sky() && sMount.boundaryRefused==SKY_RECOVERY_PENDING) || !Settled(p))
    {
        PlaySE(SE_FAILURE);
        return FALSE;
    }
    if (!AtlasWildlife_EndMount(&sMount.key))
    {
        if (AtlasMount_Sky())SkyLandingRefusal(p);
        PlaySE(SE_FAILURE);
        return FALSE; // Keep the exact same carrier and pin until safe.
    }
    ReleasePresentation();
    return TRUE;
}

u8 AtlasMount_Step(u8 direction,s8 *grade)
{
    if (!grade)return 0;
    *grade=0;
    struct ObjectEvent *p=Player();
    if (!sMount.active || !SessionField() || !p || direction==DIR_NONE || direction>DIR_EAST
        || sMount.boundaryRefused==SKY_RECOVERY_PENDING)return 0;
    s16 x=p->currentCoords.x,y=p->currentCoords.y,nx=x,ny=y;
    MoveCoords(direction,&nx,&ny);
    s32 wx,wy;
    // At the start of a native stride the previous camera move has settled.
    // Refuse if camera/world position is inconsistent. The next camera update
    // may recenter the chunk but keeps the actual carrier sprite and pin.
    if (!BoardingPosition(p,&wx,&wy))return 0;
    s32 nextX=AtlasRoam_X(wx+nx-x),nextY=wy+ny-y;
    // Bounded excursion from boarding, not a mutation of the birth key.
    // No fuel cutoff: retreat is always allowed inside this radius, so a
    // narrow passage with no safe release does not strand the rider.
    if (!AtlasRoam_ExcursionWithin(sMount.originX,sMount.originY,nextX,nextY,ATLAS_MOUNT_EXCURSION_RADIUS))
    {
        if (sMount.boundaryRefused!=direction)PlaySE(SE_FAILURE);
        sMount.boundaryRefused=direction;
        return 0;
    }
    sMount.boundaryRefused=DIR_NONE;
    struct AtlasTransportResult r=AtlasMount_Diving()
        ? DiveResult(sMount.key.species,x,y,nx,ny)
        : AtlasMount_Sky()
        ? SkyResult(sMount.key.species,x,y,nx,ny,FALSE)
        : AtlasMount_Water()
        ? WaterResult(sMount.key.species,x,y,nx,ny)
        : GroundResult(sMount.key.species,x,y,nx,ny,grade);
    if (r.state==ATLAS_TRANSPORT_BLOCKED || !r.pace)
    {
        // Only the real already-rejected ground policy and independently
        // ready swimming edge justify a physical bank hesitation. Unknown
        // terrain, fords, solid cliffs, actors and the other riding modes
        // retain their previous behavior. No collision exception or release.
        if (!AtlasMount_Sky() && !AtlasMount_Water()
            && (r.reasons&ATLAS_TRANSPORT_REASON_DOMAIN) && AtlasSwim_RequiresStroke(nx,ny))
        {
            struct Sprite *carrier=Carrier();
            if (carrier && Settled(p))
                AtlasMount_BankRefusalStart(&carrier->data[0],&carrier->data[1],direction);
        }
        // Preserve carrier and position on refusal. Holding a direction
        // cannot accidentally dismount and enter prohibited terrain.
        return 0;
    }
    return r.pace>4?4:r.pace;
}
