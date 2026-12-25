#ifndef GUARD_ATLAS_ACTOR_SAVE_H
#define GUARD_ATLAS_ACTOR_SAVE_H

#include "atlas_actor_admission.h"
#include "constants/event_objects.h"
#include "constants/event_object_movement.h"
#include "constants/maps.h"
#include "constants/species.h"

/* Atlas wildlife has a session-only roster, not flash identity. In a
 * validated Atlas save its dedicated, authored-empty map and exact native
 * actor fingerprint distinguish it from Emerald's persistent events.
 * Call with decoded graphicsId; the vanilla-compatible byte swapped
 * serialized field is not a runtime object graphics ID. */
static inline bool8 AtlasActor_IsTransientSaveObject(bool8 validAtlasSave,
                                                    const struct ObjectEvent *event)
{
    if(!validAtlasSave || !event->active || event->isPlayer
       || event->mapGroup!=MAP_GROUP(MAP_ATLAS_WORLD)
       || event->mapNum!=MAP_NUM(MAP_ATLAS_WORLD)
       || event->localId<100 || event->localId>=100+ATLAS_ACTOR_ROSTER_CAPACITY
       || event->movementType!=MOVEMENT_TYPE_NONE
       || !(event->graphicsId&OBJ_EVENT_MON))
        return FALSE;

    /* Both ordinary and returning Atlas wildlife use exactly
     * OBJ_EVENT_MON | species, without unrelated graphics flags. */
    unsigned species=event->graphicsId^OBJ_EVENT_MON;
    return species>SPECIES_NONE && species<NUM_SPECIES;
}
#endif
