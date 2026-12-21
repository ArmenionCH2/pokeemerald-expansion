#include "../rules.h"
#include <assert.h>
#include <stdio.h>

int main(void)
{
    const unsigned mirror[] = {0, 2, 1, 3};
    unsigned mask, first, second, tie, i;
    unsigned valid = 0, invalid = 0;

    assert(ar_claim(3, 2, 1, 2) == 1);
    assert(ar_claim(3, 2, 2, 2) == 2);
    assert(ar_claim(1, 0, 2, 1) == 0);
    assert(ar_claim(2, 2, 1, 1) == 2);

    for (mask = 0; mask <= 3; ++mask)
    for (first = 0; first <= 2; ++first)
    for (second = 0; second <= 2; ++second)
    for (tie = 1; tie <= 2; ++tie)
    {
        // Rows and columns are effective hunger after eligibility filtering.
        const unsigned winners[3][3] = {
            {0, 2, 2},
            {1, tie, 2},
            {1, 1, tie}
        };
        unsigned row = (mask & 1u) ? first : 0;
        unsigned col = (mask & 2u) ? second : 0;
        uint32_t winner = ar_claim(mask, first, second, tie);
        assert(winner == winners[row][col]);
        assert(winner == ar_claim(mask, first, second, tie));
        assert(mirror[winner] == ar_claim(mirror[mask], second, first, mirror[tie]));
        ++valid;
    }

    // Even a fed or ineligible actor must have valid inputs.
    for (i = 0; i <= UINT8_MAX; ++i)
    {
        if (i > 3)
        {
            assert(ar_claim(i, 0, 0, 1) == AR_INVALID);
            ++invalid;
        }
        if (i > 2)
        {
            assert(ar_claim(2, i, 1, 1) == AR_INVALID);
            assert(ar_claim(1, 2, i, 2) == AR_INVALID);
            invalid += 2;
        }
        if (i == 0 || i > 2)
        {
            assert(ar_claim(0, 0, 0, i) == AR_INVALID);
            assert(ar_claim(3, 2, 2, i) == AR_INVALID);
            invalid += 2;
        }
    }
    printf("claim: %u valid cases, %u invalid cases passed\n", valid, invalid);
    return 0;
}
