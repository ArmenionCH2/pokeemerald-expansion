#include "atlas_vitals.h"

enum AtlasCondition AtlasVitals_Condition(struct AtlasVitals v)
{
    if (!v.hp) return ATLAS_FAINTED;
    return v.hp <= ATLAS_FIELD_INJURY ? ATLAS_INJURED : ATLAS_ACTIVE;
}

_Static_assert(ATLAS_GRAY_CAPACITY * ATLAS_GRAY_SECONDS + ATLAS_HP_SECONDS <= UINT8_MAX,
               "Wake time must fit in one byte");

// The countdown encodes both missing reserve and partial regeneration.
// The final five seconds build the first yellow HP after gray is full.
unsigned AtlasVitals_Gray(struct AtlasVitals v)
{
    if (v.hp || v.progress <= ATLAS_HP_SECONDS) return ATLAS_GRAY_CAPACITY;
    unsigned missing = (v.progress - ATLAS_HP_SECONDS + ATLAS_GRAY_SECONDS - 1) / ATLAS_GRAY_SECONDS;
    return missing >= ATLAS_GRAY_CAPACITY ? 0 : ATLAS_GRAY_CAPACITY - missing;
}

void AtlasVitals_Hit(struct AtlasVitals *v, unsigned damage)
{
    if (!v->hp || !damage) return;
    if (damage < v->hp)
    {
        v->hp -= damage;
        v->progress = 0;
        return;
    }
    unsigned overflow = damage - v->hp;
    if (overflow > ATLAS_GRAY_CAPACITY) overflow = ATLAS_GRAY_CAPACITY;
    v->hp = 0;
    v->progress = ATLAS_HP_SECONDS + overflow * ATLAS_GRAY_SECONDS;
}

static void Recover(struct AtlasVitals *v, unsigned amount)
{
    if (amount >= ATLAS_FIELD_MAX_HP - (unsigned)v->hp)
        *v = (struct AtlasVitals){.hp = ATLAS_FIELD_MAX_HP};
    else
        v->hp += amount;
}

static void WakeProgress(struct AtlasVitals *v, unsigned seconds)
{
    if (seconds < v->progress)
        v->progress -= seconds;
    else
    {
        v->progress = 0;
        v->hp = 1;
    }
}

void AtlasVitals_Second(struct AtlasVitals *v, int resting)
{
    // Nearby threats must never strand a fainted actor at zero.
    if (!v->hp)
        WakeProgress(v, 1);
    else if (resting && v->hp < ATLAS_FIELD_MAX_HP && ++v->progress >= ATLAS_HP_SECONDS)
    {
        v->progress = 0;
        Recover(v, 1);
    }
}

int AtlasVitals_Care(struct AtlasVitals *v)
{
    if (v->aided || v->hp == ATLAS_FIELD_MAX_HP) return 0;
    v->aided = 1;
    if (!v->hp)
        WakeProgress(v, 15);
    else
        Recover(v, 3);
    return 1;
}
