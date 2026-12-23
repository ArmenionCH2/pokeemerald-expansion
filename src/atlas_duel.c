#include "global.h"
#include "atlas_duel.h"

// Keep wounds across camera culls and map changes within a play session.
// A full cache rejects new damage instead of silently healing an old wound.
struct Wound
{
    struct AtlasActorSpawnKey key;
    struct AtlasVitals vitals;
    bool8 busy;
};

static EWRAM_DATA struct Wound sWounds[6] = {0};

static struct Wound *Find(const struct AtlasActorSpawnKey *key)
{
    for (unsigned i=0; i<sizeof(sWounds) / sizeof(sWounds[0]); i++)
        if (sWounds[i].key.species && AtlasActor_SpawnKeyEquals(&sWounds[i].key,key))
            return &sWounds[i];
    return NULL;
}

struct AtlasVitals AtlasDuel_Health(const struct AtlasActorSpawnKey *key)
{
    struct Wound *w = Find(key);
    return w ? w->vitals : (struct AtlasVitals){.hp=ATLAS_FIELD_MAX_HP};
}

// Reserve enough room for both sides before applying either simultaneous hit.
bool8 AtlasDuel_CanTrade(const struct AtlasActorSpawnKey *a, const struct AtlasActorSpawnKey *b)
{
    unsigned freeCount=0;
    for (unsigned i=0; i<sizeof(sWounds)/sizeof(sWounds[0]); i++)
        if (!sWounds[i].key.species) freeCount++;
    return AtlasActor_SpawnKeyEquals(a,a) && AtlasActor_SpawnKeyEquals(b,b)
        && a->layer==b->layer && !AtlasActor_SpawnKeyEquals(a,b)
        && freeCount >= (unsigned)(!Find(a) + !Find(b));
}

bool8 AtlasDuel_Hit(const struct AtlasActorSpawnKey *key, unsigned damage)
{
    if (!damage || !AtlasActor_SpawnKeyEquals(key,key)) return FALSE;
    struct Wound *w = Find(key);
    if (!w)
    {
        for (unsigned i=0; i<sizeof(sWounds) / sizeof(sWounds[0]); i++)
        {
            if (sWounds[i].key.species) continue;
            w = &sWounds[i];
            *w = (struct Wound){.key=*key, .vitals.hp=ATLAS_FIELD_MAX_HP};
            break;
        }
    }
    if (!w || !w->vitals.hp) return FALSE;
    AtlasVitals_Hit(&w->vitals,damage);
    w->busy = TRUE;
    return TRUE;
}

void AtlasDuel_Busy(const struct AtlasActorSpawnKey *key)
{
    struct Wound *w = Find(key);
    if (w) w->busy = TRUE;
}

void AtlasDuel_Second(void)
{
    for (unsigned i=0; i<sizeof(sWounds) / sizeof(sWounds[0]); i++)
    {
        struct Wound *w = &sWounds[i];
        if (!w->key.species) continue;
        AtlasVitals_Second(&w->vitals,!w->busy);
        w->busy = FALSE;
        if (w->vitals.hp == ATLAS_FIELD_MAX_HP) w->key.species = 0;
    }
}

void AtlasDuel_Reset(void)
{
    memset(sWounds,0,sizeof(sWounds));
}

bool8 AtlasDuel_Care(const struct AtlasActorSpawnKey *key)
{
    struct Wound *w = Find(key);
    if (!w || !AtlasVitals_Care(&w->vitals)) return FALSE;
    if (w->vitals.hp == ATLAS_FIELD_MAX_HP) w->key.species = 0;
    return TRUE;
}
