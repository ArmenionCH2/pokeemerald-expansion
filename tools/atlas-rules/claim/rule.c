#include "../rules.h"

uint32_t ar_claim(uint8_t eligible, uint8_t firstHunger, uint8_t secondHunger,
                  uint8_t tieWinner)
{
    if (eligible > 3 || firstHunger > 2 || secondHunger > 2
        || tieWinner < 1 || tieWinner > 2)
        return AR_INVALID;

    if (!(eligible & 1u) || firstHunger == 0)
        return (eligible & 2u) && secondHunger != 0 ? 2u : 0u;
    if (!(eligible & 2u) || secondHunger == 0)
        return 1u;

    if (firstHunger == secondHunger)
        return tieWinner;
    return firstHunger > secondHunger ? 1u : 2u;
}
