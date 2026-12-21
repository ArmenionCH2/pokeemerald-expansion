#ifndef GUARD_ATLAS_VITALS_H
#define GUARD_ATLAS_VITALS_H

#include <stdint.h>

// Field prototype only. The party and battle engine remain authoritative
// for their own HP until an explicit adapter exists.
enum
{
    ATLAS_FIELD_MAX_HP = 12,
    ATLAS_FIELD_INJURY = 6,
    ATLAS_GRAY_CAPACITY = 24,
    ATLAS_GRAY_SECONDS = 10,
    ATLAS_HP_SECONDS = 5,
};
enum AtlasCondition { ATLAS_FAINTED, ATLAS_INJURED, ATLAS_ACTIVE };
struct AtlasVitals
{
    uint8_t hp;
    uint8_t progress; // Seconds toward next HP when conscious, seconds left to wake otherwise.
    uint8_t aided;    // One successful care action per episode, reset at full HP.
};

enum AtlasCondition AtlasVitals_Condition(struct AtlasVitals v);
unsigned AtlasVitals_Gray(struct AtlasVitals v);
void AtlasVitals_Hit(struct AtlasVitals *v, unsigned damage);
void AtlasVitals_Second(struct AtlasVitals *v, int resting);
int AtlasVitals_Care(struct AtlasVitals *v);

#endif
