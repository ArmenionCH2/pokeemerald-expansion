#ifndef GUARD_ATLAS_SPATIAL_H
#define GUARD_ATLAS_SPATIAL_H

#include "atlas_actor_identity.h"

/* Only an exact, live, willing individual can begin this in-field menu.
 * It never searches geography or reveals an arbitrary destination. */
bool8 AtlasSpatial_Begin(struct AtlasActorHandle handle,const struct AtlasActorSpawnKey *key);
bool8 AtlasSpatial_Active(void);
/* Resolve the queued exact confirmation at the next native input/CB1
 * boundary, never during the old scene's RunTasks/AnimateSprites tick. */
bool8 AtlasSpatial_CommitPending(void);
/* New world/cold Continue after native windows and tasks were cleared. */
void AtlasSpatial_Reset(void);

#endif
