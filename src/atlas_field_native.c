#include "global.h"
#include "atlas_aquatic.h"
#include "atlas_actor_runtime.h"
#include "atlas_behavior.h"
#include "atlas_duel.h"
#include "atlas_calls.h"
#include "atlas_plan.h"
#include "data.h"
#include "follower_helper.h"
#include "atlas_climb.h"
#include "atlas_sight.h"
#include "atlas_swim.h"
#include "atlas_transport_profile.h"
#include "event_object_movement.h"
#include "fieldmap.h"
#include "field_weather.h"
#include "constants/weather.h"
#include "script.h"
#include "sprite.h"
#include "constants/species.h"
#include "constants/event_object_movement.h"
#include "atlas_field_internal.h"
#include "../tools/atlas-rules/rules.h"

struct ObjectEvent *AtlasField_BoundAnyLayer(struct AtlasActorAdmissionSlot *slot)
{
    struct AtlasActorNativeBinding *b = &slot->binding;
    if (!AtlasActor_LayerValid(slot->key.layer) || slot->state != ATLAS_ACTOR_LIVE || !slot->bound
     || b->objectEventId >= OBJECT_EVENTS_COUNT || b->spriteId >= MAX_SPRITES)
        return NULL;
    struct ObjectEvent *actor = &gObjectEvents[b->objectEventId];
    if (!actor->active || actor->localId != slot->localId || actor->mapNum != b->mapNum
     || actor->mapGroup != b->mapGroup || actor->spriteId != b->spriteId
     || !gSprites[b->spriteId].inUse || gSprites[b->spriteId].data[0] != b->objectEventId
     || actor->movementType != MOVEMENT_TYPE_NONE)
        return NULL;
    return actor;
}

unsigned AtlasField_Visibility(unsigned layer)
{
    if (layer==ATLAS_LAYER_UNDERWATER) return ATLAS_EYE_RADIUS;
    switch (GetCurrentWeather())
    {
    case WEATHER_FOG_HORIZONTAL: case WEATHER_FOG_DIAGONAL: return 16;
    case WEATHER_SNOW: case WEATHER_DOWNPOUR: case WEATHER_RAIN_THUNDERSTORM: return 22;
    default: return ATLAS_EYE_RADIUS;
    }
}

static unsigned CurrentLayer(void)
{
    return AtlasSwim_Submerged()?ATLAS_LAYER_UNDERWATER:ATLAS_LAYER_SURFACE;
}

struct ObjectEvent *AtlasField_Bound(struct AtlasActorAdmissionSlot *slot)
{
    if(slot->key.layer!=CurrentLayer())return NULL;
    return AtlasField_BoundAnyLayer(slot);
}

bool8 AtlasBehavior_IsOtherLayer(struct ObjectEvent *actor)
{
    unsigned slot=actor->localId-100;
    if(slot>=ATLAS_ACTOR_ROSTER_CAPACITY || actor->isPlayer || !AtlasWorld_IsActive())return FALSE;
    struct AtlasActorAdmissionRoster *r=AtlasActorRuntime_PeekRoster();
    return r && r->slots[slot].key.layer!=CurrentLayer()
        && AtlasField_BoundAnyLayer(&r->slots[slot])==actor;
}

bool8 AtlasField_SurfaceLayer(u16 species, int x, int y, unsigned layer)
{
    if(!species || !AtlasActor_LayerValid(layer))return FALSE;
    if(layer==ATLAS_LAYER_UNDERWATER)
        return AtlasAquatic_Species(species) && AtlasStream_SubmergedPassable(gBackupMapLayout.map,x,y);
    if (AtlasAquatic_Species(species))
        return AtlasStream_Swimmable(gBackupMapLayout.map,x,y);
    return !MapGridGetCollisionAt(x,y) && AtlasField_Dry(x,y);
}

bool8 AtlasField_Surface(u16 species, int x, int y)
{
    return AtlasField_SurfaceLayer(species,x,y,ATLAS_LAYER_SURFACE);
}

static u16 ResidentSpecies(struct ObjectEvent *actor)
{
    unsigned i = actor->localId - 100;
    if (i >= ATLAS_ACTOR_ROSTER_CAPACITY) return SPECIES_NONE;
    struct AtlasActorAdmissionRoster *r = AtlasActorRuntime_PeekRoster();
    if (!r || AtlasField_Bound(&r->slots[i]) != actor) return SPECIES_NONE;
    return r->slots[i].key.species;
}

bool8 AtlasBehavior_WaterStep(struct ObjectEvent *actor, s16 x, s16 y)
{
    u16 species=ResidentSpecies(actor);
    return AtlasAquatic_Species(species) && AtlasField_SurfaceLayer(species,x,y,CurrentLayer());
}

bool AtlasField_Habitable(struct ObjectEvent *actor, int x, int y)
{
    return AtlasField_SurfaceLayer(ResidentSpecies(actor),x,y,CurrentLayer());
}

bool AtlasField_Blocked(int dx, int dy, void *context)
{
    struct ObjectEvent *a = context;
    int x=a->currentCoords.x+dx, y=a->currentCoords.y+dy;
    if(AtlasSwim_Submerged())return !AtlasBehavior_WaterStep(a,x,y);
    return MapGridGetCollisionAt(x,y) && !AtlasBehavior_WaterStep(a,x,y);
}

bool8 AtlasField_Legal(struct ObjectEvent *a, u8 dir)
{
    s16 x = a->currentCoords.x, y = a->currentCoords.y;
    s16 nx = x + sX[dir], ny = y + sY[dir];
    unsigned slot=a->localId-100;
    return (slot>=ATLAS_ACTOR_ROSTER_CAPACITY || AtlasWildlife_ExcursionStepAllowed(slot,nx,ny))
        && AtlasField_Habitable(a,nx,ny)
        && !AtlasStream_Grade(gBackupMapLayout.map, x, y, nx, ny)
        && GetCollisionInDirection(a, dir) == COLLISION_NONE;
}

// Called only after the ordinary intent has passed current owner, direction,
// legal destination, flat grade and collision checks. A frightened animal's
// accepted escape can use its reviewed ground mobility; no new step, decision
// clock, evasive immunity, passenger consent or terrain permission is created.
static bool8 BriskWithdrawal(struct ObjectEvent *a, const struct AtlasActorSpawnKey *key,
                              const struct Brain *b, u8 dir)
{
    if (!b->fear || !b->sight || a->isPlayer || a->frozen || a->heldMovementActive
     || a->inanimate || a->directionOverwrite || key->layer != ATLAS_LAYER_SURFACE
     || AtlasAquatic_Species(key->species) || AtlasField_Encounter(a->localId-100)
     || GetSpeciesBaseSpeed(key->species)<55 || AtlasDuel_Health(key).hp<10)
        return FALSE;
    struct AtlasTransportProfile body;
    if (!AtlasTransport_Profile(key->species,&body) || !(body.abilities&ATLAS_TRANSPORT_GROUND)
     || body.groundPace<ATLAS_TRANSPORT_PACE_BRISK)
        return FALSE;
    return AtlasField_Dry(a->currentCoords.x,a->currentCoords.y)
        && AtlasField_Dry(a->currentCoords.x+sX[dir],a->currentCoords.y+sY[dir]);
}

// Consume in the native movement callback, so the collision check and the
// first step happen together even when the player moves after our decision.
bool8 AtlasBehavior_ActionFacing(struct ObjectEvent *actor, u8 *action, u8 *face, u8 *evadeDir)
{
    *face=*evadeDir=DIR_NONE;
    unsigned i = actor->localId - 100;
    if (i >= ATLAS_ACTOR_ROSTER_CAPACITY)
        return FALSE;
    struct AtlasActorAdmissionRoster *r = AtlasActorRuntime_PeekRoster();
    if (!r || AtlasField_Bound(&r->slots[i]) != actor)
        return FALSE;
    struct Brain *b = AtlasField_Brain(i);
    if (b->generation != r->slots[i].generation)
        return FALSE;
    if (actor->singleMovementActive)
        return TRUE;
    u8 dir = b->intent.direction;
    unsigned priority=b->intent.priority;
    bool8 walk=b->intent.walk, evade=priority==INTENT_EVADE;
    unsigned source=b->intent.source;
    AtlasIntent_Cancel(&b->intent);
    if (!dir || ArePlayerFieldControlsLocked() || !AtlasWorld_IsActive() || AtlasWorld_InCave())
    {
        AtlasBehavior_RivalryClear(i);
        AtlasBehavior_GroupClear(i);
        return FALSE;
    }
    if (source==INTENT_SOURCE_RIVALRY)
    {
        AtlasBehavior_GroupClear(i);
        if (!AtlasBehavior_RivalryPermit(actor,dir,walk)) return FALSE;
        *action=walk?GetWalkNormalMovementAction(dir):GetFaceDirectionMovementAction(dir);
        return TRUE;
    }
    AtlasBehavior_RivalryClear(i);
    if (source==INTENT_SOURCE_GROUP)
    {
        if (!AtlasBehavior_GroupPermit(actor,dir,walk)) return FALSE;
        *action=GetWalkNormalMovementAction(dir);
        return TRUE;
    }
    AtlasBehavior_GroupClear(i);
    if (source==INTENT_SOURCE_EXCHANGE)
    {
        struct AtlasDuel *d=AtlasField_Encounter(i);
        if (!d || !AtlasCombat_Contains(d,i) || !walk || !AtlasField_Legal(actor,dir)) return FALSE;
        unsigned j=(d->pair[0].slot==i);
        struct ObjectEvent *other=AtlasBehavior_Owner(d->pair[j].slot,d->pair[j].generation);
        if (!other) return FALSE;
        if (evade) *evadeDir=dir;
        int dx=other->currentCoords.x-actor->currentCoords.x,dy=other->currentCoords.y-actor->currentCoords.y;
        if (AtlasField_Sees(actor,dx,dy)) *face=Toward(dx,dy);
    }
    else if (!walk || !AtlasField_Legal(actor,dir)) { *action=GetFaceDirectionMovementAction(dir); return TRUE; }
    if (((evade || source==INTENT_SOURCE_EXCHANGE) && GetSpeciesBaseSpeed(r->slots[i].key.species)>=55
          && AtlasDuel_Health(&r->slots[i].key).hp>=10)
        || (source==INTENT_SOURCE_ORDINARY && priority==INTENT_FLEE
            && BriskWithdrawal(actor,&r->slots[i].key,b,dir)))
        *action=GetWalkFastMovementAction(dir); // Native reservation, collision and 16px landing.
    else *action=GetWalkNormalMovementAction(dir);
    return TRUE;
}

bool8 AtlasBehavior_Action(struct ObjectEvent *actor, u8 *action)
{
    u8 face, evadeDir;
    return AtlasBehavior_ActionFacing(actor,action,&face,&evadeDir);
}

struct ObjectEvent *AtlasBehavior_Owner(unsigned slot, u32 generation)
{
    struct AtlasActorAdmissionRoster *r = AtlasActorRuntime_PeekRoster();
    if (!r || slot >= ATLAS_ACTOR_ROSTER_CAPACITY || r->slots[slot].generation != generation)
        return NULL;
    return AtlasField_Bound(&r->slots[slot]);
}

bool AtlasField_Sees(struct ObjectEvent *a, int dx, int dy)
{
    unsigned d = a->facingDirection;
    return d <= DIR_EAST && AtlasSight_Visible(dx,dy,sX[d],sY[d],AtlasField_Blocked,a);
}

// Trace only short cardinal lanes. Other objects and the player provide
// cover, never substitute targets. Recheck the lane through release.
bool AtlasField_ClearLane(int x, int y, int dx, int dy, struct ObjectEvent *source, struct ObjectEvent *target)
{
    int n = Distance(dx,dy);
    if ((dx && dy) || !n || n>3) return FALSE;
    int sx = (dx>0)-(dx<0), sy = (dy>0)-(dy<0);
    for (int step=0; step<n; step++)
    {
        int nx=x+sx, ny=y+sy;
        if ((AtlasSwim_Submerged() && !AtlasBehavior_WaterStep(source,nx,ny))
         || (MapGridGetCollisionAt(nx,ny) && !AtlasBehavior_WaterStep(source,nx,ny))
         || AtlasStream_Grade(gBackupMapLayout.map,x,y,nx,ny))
            return FALSE;
        for (unsigned j=0; j<OBJECT_EVENTS_COUNT; j++)
        {
            struct ObjectEvent *o = &gObjectEvents[j];
            if (o->active && o!=source && o!=target && !AtlasBehavior_IsOtherLayer(o) && o->currentCoords.x==nx && o->currentCoords.y==ny)
                return FALSE;
        }
        x=nx;
        y=ny;
    }
    return TRUE;
}


void AtlasField_Offset(struct ObjectEvent *a, int dx, int dy)
{
    gSprites[a->spriteId].x2=dx;
    gSprites[a->spriteId].y2=dy;
}

bool AtlasField_Dry(int x, int y)
{
    if (AtlasWorld_IsActive() && !AtlasWorld_InCave() && AtlasWorld_Generation() >= 37)
    {
        u16 entry,semantic;
        // A blocked river/ice surface is water, not dry land, and pending
        // placeholders cannot admit or inform a native resident.
        return AtlasStream_ReadLocalSemantics(gBackupMapLayout.map,x,y,&entry,&semantic)
            && (semantic&3)==ATLAS_DRY;
    }
    return !AtlasSwim_Water(MapGridGetMetatileIdAt(x,y));
}
