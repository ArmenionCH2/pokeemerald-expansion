#include "global.h"
#include <stdbool.h>
#include "atlas_mount.h"
#include "atlas_actor_runtime.h"
#include "atlas_behavior.h"
#include "atlas_duel.h"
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
static EWRAM_DATA struct
{
    struct AtlasActorSpawnKey key;
    u8 spriteId;
    bool8 active;
    u8 boundaryRefused; // suppress repeated held-direction boundary feedback
    // Boarding location is independent of the resident's immutable birthplace.
    // Keep canonical longitude so a ride can safely cross the date line.
    s32 originX,originY;
} sMount={0};
_Static_assert(sizeof(sMount)<=28,"Local carrier session budget");

/* Authored young rider+equipment estimate, not a canon measurement. */
static const struct AtlasTransportBody sRider={14,4,3,450};

static struct AtlasTransportResult Stop(u16 reason)
{
    return (struct AtlasTransportResult){reason,ATLAS_TRANSPORT_BLOCKED,ATLAS_TRANSPORT_REACTION_STOP,0};
}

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

bool8 AtlasMount_CanRideSpecies(u16 species)
{
    struct AtlasTransportProfile profile;
    return AtlasTransport_Profile(species,&profile)
        && AtlasTransport_ProfileValid(&profile) && (profile.carryModes&ATLAS_TRANSPORT_GROUND);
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
        && !AtlasSwim_Submerged()
        && (gPlayerAvatar.flags&PLAYER_AVATAR_FLAG_ON_FOOT);
}

/* The terrain adapter supplies measured loaded-grid structure, with
 * corridor width as an authored metre-per-tile scale. Open outdoor
 * vertical/length limits and solid footing are explicit approximations,
 * not invented cave ceiling or actual load measurements. The first
 * playable pilot never traverses a graded or aquatic tile while mounted. */
static struct AtlasTransportResult GroundResult(u16 species,s16 x,s16 y,s16 nx,s16 ny)
{
    struct AtlasTransportProfile profile;
    struct AtlasTransportReadout read;
    if (!AtlasTransport_Profile(species,&profile))return Stop(ATLAS_TRANSPORT_REASON_CAPABILITY);
    if (!AtlasTransportTerrain_Sample(gBackupMapLayout.map,FALSE,x,y,nx,ny,&read))
        return Stop(ATLAS_TRANSPORT_REASON_UNVERIFIED);
    unsigned flags=read.flags;
    if (!(flags&ATLAS_TRANSPORT_READ_DRY) || (flags&(ATLAS_TRANSPORT_READ_FORD|ATLAS_TRANSPORT_READ_SWIM|ATLAS_TRANSPORT_READ_ICE|ATLAS_TRANSPORT_READ_CAVE)))return Stop(ATLAS_TRANSPORT_REASON_DOMAIN);
    if (flags&ATLAS_TRANSPORT_READ_BLOCKED)return Stop(ATLAS_TRANSPORT_REASON_BLOCKED_TERRAIN);
    if (!(flags&ATLAS_TRANSPORT_READ_FLOOR_KNOWN) || !(flags&ATLAS_TRANSPORT_READ_CORRIDOR_KNOWN)
        || !(flags&(ATLAS_TRANSPORT_READ_GRADE_KNOWN|ATLAS_TRANSPORT_READ_LEVEL_MODEL)))
        return Stop(ATLAS_TRANSPORT_REASON_UNVERIFIED);
    if ((flags&ATLAS_TRANSPORT_READ_GRADE_KNOWN) && read.grade)
        return Stop(ATLAS_TRANSPORT_REASON_INCLINE);
    if (!read.corridorWidth)return Stop(ATLAS_TRANSPORT_REASON_CLEARANCE);
    struct AtlasTransportTerrain t={
        .clearanceWidthDm=read.corridorWidth*10,
        .clearanceLengthDm=ATLAS_TRANSPORT_CLEARANCE_OPEN,
        .clearanceHeightDm=ATLAS_TRANSPORT_CLEARANCE_OPEN,
        .supportHg=ATLAS_TRANSPORT_SUPPORT_UNLIMITED,
        .grade=0,
        .flags=ATLAS_TRANSPORT_VERIFIED|ATLAS_TRANSPORT_DRY|ATLAS_TRANSPORT_GRADE_KNOWN,
    };
    return AtlasTransport_Evaluate(&sRider,&profile,&t,ATLAS_TRANSPORT_GROUND);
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

static void ReleasePresentation(void)
{
    struct Sprite *c=Carrier();
    struct ObjectEvent *p=Player();
    if (p)gSprites[p->spriteId].y2=0;
    if (c)FieldEffectFreeGraphicsResources(c);
    sMount.active=FALSE;
    sMount.spriteId=MAX_SPRITES;
}

void AtlasMount_OnNativeClear(void)
{
    // Emerald already cleared object/sprite ownership, so never dereference
    // the old sprite ID here. Wildlife independently releases the pin.
    memset(&sMount,0,sizeof(sMount));
    sMount.spriteId=MAX_SPRITES;
}

void AtlasMount_Update(void)
{
    if (!sMount.active)return;
    struct Sprite *carrier=Carrier();
    struct ObjectEvent *p=Player();
    if (!carrier || !p || !LocalField() || !AtlasWildlife_MountPosition(&sMount.key))
    {
        AtlasWildlife_AbandonMount(&sMount.key);
        ReleasePresentation();
        return;
    }
    struct Sprite *rider=&gSprites[p->spriteId];
    carrier->x=rider->x;
    carrier->y=rider->y;
    carrier->x2=rider->x2;
    carrier->y2=0;
    carrier->coordOffsetEnabled=rider->coordOffsetEnabled;
    carrier->invisible=rider->invisible;
    carrier->oam.priority=rider->oam.priority;
    carrier->subpriority=rider->subpriority<255?rider->subpriority+1:255;
    // This prototype uses the recognizable carrier and raised trainer art;
    // it does not claim a species-specific seated/saddle animation.
    rider->y2=-12;
    if (p->facingDirection<=DIR_EAST)
    {
        bool8 moving=p->currentCoords.x!=p->previousCoords.x || p->currentCoords.y!=p->previousCoords.y;
        StartSpriteAnimIfDifferent(carrier,moving?GetMoveDirectionAnimNum(p->facingDirection):GetFaceDirectionAnimNum(p->facingDirection));
        carrier->animPaused=FALSE;
    }
}

struct AtlasTransportResult AtlasMount_Assess(unsigned slot, u32 generation)
{
    struct ObjectEvent *p=Player();
    if (sMount.active || !LocalField() || !Settled(p) || ArePlayerFieldControlsLocked())
        return Stop(ATLAS_TRANSPORT_REASON_UNVERIFIED);
    struct AtlasActorAdmissionRoster *r=AtlasActorRuntime_PeekRoster();
    if (!r || slot>=ATLAS_ACTOR_ROSTER_CAPACITY)return Stop(ATLAS_TRANSPORT_REASON_UNVERIFIED);
    struct AtlasActorAdmissionSlot *a=&r->slots[slot];
    struct ObjectEvent *mon=AtlasBehavior_Owner(slot,generation);
    struct Brain *brain=AtlasField_Brain(slot);
    if (!mon || !brain || a->generation!=generation || a->key.layer!=ATLAS_LAYER_SURFACE
        || !Settled(mon) || mon->heldMovementActive || mon->frozen || brain->fear
        || AtlasField_Encounter(slot) || AtlasDuel_Health(&a->key).hp!=ATLAS_FIELD_MAX_HP
        || Distance(mon->currentCoords.x-p->currentCoords.x,mon->currentCoords.y-p->currentCoords.y)!=1)
        return Stop(ATLAS_TRANSPORT_REASON_UNVERIFIED);
    s32 wx,wy;
    if (!BoardingPosition(p,&wx,&wy))return Stop(ATLAS_TRANSPORT_REASON_UNVERIFIED);
    u16 species=a->key.species;
    if (!AtlasMount_CanRideSpecies(species))return Stop(ATLAS_TRANSPORT_REASON_CAPABILITY);
    struct AtlasTransportResult result=GroundResult(species,mon->currentCoords.x,mon->currentCoords.y,
                                                    p->currentCoords.x,p->currentCoords.y);
    if (result.state!=ATLAS_TRANSPORT_BLOCKED && result.pace
        && !AtlasWildlife_CanBeginMount((struct AtlasActorHandle){.slot=slot,.generation=generation},&a->key))
        return Stop(ATLAS_TRANSPORT_REASON_UNVERIFIED);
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
    if (!mon || !BoardingPosition(Player(),&originX,&originY))return Stop(ATLAS_TRANSPORT_REASON_UNVERIFIED);

    // Share ONLY a verified already-present compressed 32x32 native
    // image/palette. CopySprite allocates one sprite slot but does not
    // duplicate tiles; the sprite's object callback/data are replaced
    // before the next frame. Its duplicate is initially invisible.
    if (mon->spriteId>=MAX_SPRITES)return Stop(ATLAS_TRANSPORT_REASON_UNVERIFIED);
    struct Sprite *old=&gSprites[mon->spriteId];
    u16 graphicsId=OBJ_EVENT_MON|species;
    const struct ObjectEventGraphicsInfo *info=GetObjectEventGraphicsInfo(graphicsId);
    if (!old->inUse || !old->usingSheet || old->oam.affineMode || old->oam.shape || old->oam.size!=2
        || info->width!=32 || info->height!=32 || old->images!=info->images
        || GetSpritePaletteTagByPaletteNum(old->oam.paletteNum)!=graphicsId
        || GetSpriteTileTagByTileStart(old->sheetTileStart)==TAG_NONE)
        return Stop(ATLAS_TRANSPORT_REASON_UNVERIFIED);
    unsigned free=0;
    for (unsigned i=0;i<MAX_SPRITES;i++)free+=!gSprites[i].inUse;
    if (free<=4)return Stop(ATLAS_TRANSPORT_REASON_UNVERIFIED);
    u8 id=CopySprite(old,old->x,old->y,old->subpriority);
    if (id>=MAX_SPRITES)return Stop(ATLAS_TRANSPORT_REASON_UNVERIFIED);
    struct Sprite *c=&gSprites[id];
    c->callback=MountSpriteCallback;
    memset(c->data,0,sizeof(c->data));
    c->invisible=TRUE;
    struct AtlasActorSpawnKey key=a->key;
    if (!AtlasWildlife_BeginMount((struct AtlasActorHandle){.slot=slot,.generation=generation},&key))
    {
        FieldEffectFreeGraphicsResources(c);
        return Stop(ATLAS_TRANSPORT_REASON_UNVERIFIED);
    }
    sMount.key=key;sMount.spriteId=id;sMount.active=TRUE;
    sMount.originX=originX;sMount.originY=originY;sMount.boundaryRefused=DIR_NONE;
    AtlasMount_Update();
    return result;
}

bool8 AtlasMount_Dismount(void)
{
    if (!sMount.active)return TRUE;
    if (!Settled(Player()) || !AtlasWildlife_EndMount(&sMount.key))
    {
        PlaySE(SE_FAILURE);
        return FALSE; // Keep the exact same carrier and pin until safe.
    }
    ReleasePresentation();
    return TRUE;
}

u8 AtlasMount_Step(u8 direction)
{
    struct ObjectEvent *p=Player();
    if (!sMount.active || !LocalField() || !p || direction==DIR_NONE || direction>DIR_EAST)return 0;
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
    struct AtlasTransportResult r=GroundResult(sMount.key.species,x,y,nx,ny);
    if (r.state==ATLAS_TRANSPORT_BLOCKED || !r.pace)
    {
        // Preserve carrier and position on refusal. Holding a direction
        // cannot accidentally dismount and enter prohibited terrain.
        return 0;
    }
    return r.pace>4?4:r.pace;
}
