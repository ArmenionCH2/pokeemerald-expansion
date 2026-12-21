#include "../rules.h"
#include <assert.h>
#include <stdio.h>

static uint32_t expected(unsigned trust, unsigned temper, unsigned threat, unsigned distance)
{
    const unsigned thresholds[] = {160, 112, 64};
    const unsigned calmRadius[] = {3, 2, 1};
    const unsigned warningRadius[] = {5, 4, 3};

    switch (threat)
    {
    case 0:
        if (trust < thresholds[temper])
            return distance > calmRadius[temper] ? AR_HOLD : AR_FLEE;
        return (distance >= 2 && distance <= 6) ? AR_APPROACH : AR_HOLD;
    case 1:
        return distance > warningRadius[temper] ? AR_HOLD : AR_FLEE;
    default:
        return AR_FLEE;
    }
}

int main(void)
{
    unsigned trust, temper, threat, distance;
    unsigned valid = 0, invalid = 0;

    for (temper = 0; temper < 3; ++temper)
    for (threat = 0; threat < 3; ++threat)
    for (trust = 0; trust <= UINT8_MAX; ++trust)
    for (distance = 0; distance <= UINT8_MAX; ++distance)
    {
        uint32_t response = ar_response(trust, temper, threat, distance);
        assert(response == expected(trust, temper, threat, distance));
        assert(response == ar_response(trust, temper, threat, distance));
        assert(threat != 1 || response != AR_APPROACH);
        ++valid;
    }

    // Invalid inputs must override both distant hold and immediate danger.
    for (temper = 0; temper <= UINT8_MAX; ++temper)
    for (threat = 0; threat <= UINT8_MAX; ++threat)
    {
        if (temper < 3 && threat < 3)
            continue;
        assert(ar_response(0, temper, threat, 255) == AR_INVALID);
        assert(ar_response(255, temper, threat, 2) == AR_INVALID);
        invalid += 2;
    }
    printf("response: %u valid cases, %u invalid cases passed\n", valid, invalid);
    return 0;
}
