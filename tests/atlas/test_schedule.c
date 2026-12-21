#include "atlas_schedule.h"
#include <assert.h>
#include <limits.h>
#include <stdio.h>
#include <string.h>
#include <time.h>

static const unsigned sizes[] = {3, 10, 20, 30, 50};

static void CheckPool(unsigned count)
{
    unsigned scheduled[UCHAR_MAX] = {0};
    unsigned minimum = count / ATLAS_SCHEDULE_TICKS;
    unsigned maximum = minimum + (count % ATLAS_SCHEDULE_TICKS != 0);
    for (unsigned phase = 0; phase < ATLAS_SCHEDULE_TICKS; phase++)
    {
        unsigned due = 0;
        for (unsigned slot = 0; slot < count; slot++)
        {
            unsigned active = AtlasSchedule_Due(phase, slot, count);
            assert(active == (AtlasSchedule_Phase(slot, count) == phase));
            scheduled[slot] += active;
            due += active;
        }
        assert(due >= minimum && due <= maximum);
        assert(AtlasSchedule_Active(phase, count) == (due != 0));
        assert(!AtlasSchedule_Due(phase, count, count));
    }
    assert(AtlasSchedule_Phase(count, count) == ATLAS_SCHEDULE_TICKS);
    for (unsigned slot = 0; slot < count; slot++)
        assert(scheduled[slot] == 1);
}

// Measure dispatch work across a fixed window. This is a scheduling budget,
// not a measurement of the cost of a decision, rendering or a GBA frame.
static void Window(unsigned count)
{
    unsigned last[50] = {0};
    unsigned total = 0, peak = 0, gap = 0, phase = 0;
    for (unsigned tick = 1; tick <= 600; tick++)
    {
        unsigned due = 0;
        if (AtlasSchedule_Active(phase, count))
        {
            for (unsigned slot = 0; slot < count; slot++)
            {
                if (!AtlasSchedule_Due(phase, slot, count)) continue;
                unsigned wait = tick - last[slot];
                assert(wait <= 12 && (!last[slot] || wait == 12));
                if (gap < wait) gap = wait;
                last[slot] = tick;
                due++;
            }
        }
        if (peak < due) peak = due;
        total += due;
        phase = AtlasSchedule_Next(phase);
    }
    assert(total == 50 * count && gap == 12 && phase == 0);
    printf("%2u slots | %4u decisions in 600 ticks | peak %u per tick | longest gap %u\n",
           count, total, peak, gap);
}

static void Benchmark(unsigned count)
{
    const unsigned ticks = 1200000;
    unsigned phase = 0, total = 0;
    clock_t start = clock();
    for (unsigned tick = 0; tick < ticks; tick++)
    {
        for (unsigned slot = 0; slot < count; slot++)
            total += AtlasSchedule_Due(phase, slot, count);
        phase = AtlasSchedule_Next(phase);
    }
    clock_t elapsed = clock() - start;
    assert(total == count * (ticks / ATLAS_SCHEDULE_TICKS));
    printf("  Host dispatch only: %.2f ns/tick (%u ticks, %u decisions)\n",
           1e9 * elapsed / CLOCKS_PER_SEC / ticks, ticks, total);
}

int main(int argc, char **argv)
{
    assert(AtlasSchedule_Phase(0, 3) == 0);
    assert(AtlasSchedule_Phase(1, 3) == 4);
    assert(AtlasSchedule_Phase(2, 3) == 8);
    assert(!AtlasSchedule_Due(12, 0, 3));
    assert(!AtlasSchedule_Active(12, 50));
    assert(AtlasSchedule_Next(UINT_MAX) == 0);
    for (unsigned count = 0; count <= UCHAR_MAX; count++) CheckPool(count);
    for (unsigned i = 0; i < sizeof(sizes) / sizeof(sizes[0]); i++)
    {
        Window(sizes[i]);
        if (argc == 2 && !strcmp(argv[1], "--bench")) Benchmark(sizes[i]);
    }
    return 0;
}
