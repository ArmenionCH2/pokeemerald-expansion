#ifndef GUARD_ATLAS_SCHEDULE_H
#define GUARD_ATLAS_SCHEDULE_H

// One decision per stable roster slot per 12 unlocked field ticks. Always
// pass the pool capacity, even for a sparse roster. Filling an empty slot
// must not change when its neighbors think. Timers still advance every tick.
enum { ATLAS_SCHEDULE_TICKS = 12 };

static inline unsigned AtlasSchedule_Next(unsigned phase)
{
    return phase < ATLAS_SCHEDULE_TICKS - 1 ? phase + 1 : 0;
}

// Equal-width phase bins. The three native slots stay at 0, 4 and 8.
// Out-of-range slots (including an empty pool) have no valid phase.
static inline unsigned AtlasSchedule_Phase(unsigned slot, unsigned count)
{
    return slot < count ? slot * ATLAS_SCHEDULE_TICKS / count : ATLAS_SCHEDULE_TICKS;
}

// Equivalent to floor(slot * 12 / count) == phase. Use unsigned subtraction
// so the per-actor hot path needs no division on ARM7TDMI. Slot and count
// are bounded by the wildlife roster's byte-sized indices.
static inline unsigned AtlasSchedule_Due(unsigned phase, unsigned slot, unsigned count)
{
    return phase < ATLAS_SCHEDULE_TICKS && slot < count
        && slot * ATLAS_SCHEDULE_TICKS - phase * count < count;
}

static inline unsigned AtlasSchedule_Active(unsigned phase, unsigned count)
{
    if (phase >= ATLAS_SCHEDULE_TICKS) return 0;
    if (count >= ATLAS_SCHEDULE_TICKS) return 1;
    if (count == 3) return (phase & 3) == 0;

    // The first slot at or after this phase is ceil(phase * count / 12).
    unsigned first = (phase * count + ATLAS_SCHEDULE_TICKS - 1) / ATLAS_SCHEDULE_TICKS;
    return AtlasSchedule_Due(phase, first, count);
}

#endif
