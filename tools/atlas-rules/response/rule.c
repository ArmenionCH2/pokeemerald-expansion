#include "../rules.h"

uint32_t ar_response(uint8_t trust, uint8_t temper, uint8_t threat, uint8_t distance)
{
    uint32_t radius;

    if (temper > AR_BOLD || threat > 2)
        return AR_INVALID;
    if (threat == 2)
        return AR_FLEE;
    if (distance > 6)
        return AR_HOLD;

    // Each bolder temperament lowers the trust threshold by 48 and radius by one.
    if (threat == 0 && trust >= 160u - 48u * temper)
        return distance < 2 ? AR_HOLD : AR_APPROACH;

    radius = 3u - temper + 2u * threat;
    return distance <= radius ? AR_FLEE : AR_HOLD;
}
