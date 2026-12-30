#ifndef GUARD_ATLAS_ACTIVITY_H
#define GUARD_ATLAS_ACTIVITY_H
#include "atlas_orchard.h"
#include "constants/rtc.h"
#include "constants/species.h"

// Reviewed species only. A quiet period is a preference for less optional
// roaming, not a sleeping state, sensory impairment or spawning condition.
static inline unsigned AtlasActivity_QuietPhase(u16 species)
{
    switch (species)
    {
#define ATLAS_QUIET(name, phase) case SPECIES_##name: return TIME_##phase;
#include "atlas_activity_species.def"
#undef ATLAS_QUIET
    default: return TIMES_OF_DAY_COUNT;
    }
}

// Call only at a genuinely optional, otherwise legal routine step.
// Birth identity and existing local turn supply variation without RNG,
// persistent memory or new timers. Dawn/dusk stay neutral; urgent goals
// and hunger are resolved before this preference.
static inline bool8 AtlasActivity_PauseOptional(const struct AtlasActorSpawnKey *key,
                                               unsigned phase,unsigned appetite,u8 turn)
{
    if (!key || key->generationVersion<54 || key->layer!=ATLAS_LAYER_SURFACE
     || phase>=TIMES_OF_DAY_COUNT || appetite>=BERRY_HUNGRY
     || AtlasActivity_QuietPhase(key->species)!=phase || !AtlasActor_SpawnKeyValid(key))
        return FALSE;
    u32 hash=key->worldSeed ^ (u32)key->worldX*2654435761u
        ^ (u32)key->worldY*2246822519u ^ key->species ^ (u32)turn*3266489917u;
    // Approximately three quiet beats for every ordinary step opportunity.
    // The existing turn still advances; no persistent asleep state is written.
    return ((hash^(hash>>11)^(hash>>21))&3)!=0;
}
#endif
