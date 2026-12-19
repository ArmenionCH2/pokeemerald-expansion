#include "global.h"
#include "atlas_tile_rules.h"
#include <assert.h>
#include <stdio.h>

#define WALKABLE PACK_ELEVATION(3)
#define WET 4

static const unsigned positions[] = {1, 5, 7, 3, 2, 8, 6, 0};
static const unsigned floorIds[] = {
    ATLAS_NATURE_GRASS_FIRST, ATLAS_NATURE_SAND_FIRST,
    ATLAS_ROCK_FLOOR_FIRST, ATLAS_NATURE_SNOW_FIRST,
};

static u16 Semantic(unsigned material)
{
    if (material == WET)
        return (150 << 8) | ATLAS_RIVER;
    return (150 << 8) | (material << 2);
}

static u16 Expected(unsigned center, const unsigned around[8], unsigned variant)
{
    static const bool8 owned[4][4] = {
        {FALSE, FALSE, FALSE, FALSE},
        {TRUE, FALSE, FALSE, FALSE},
        {TRUE, TRUE, FALSE, TRUE},
        {TRUE, TRUE, FALSE, FALSE},
    };
    unsigned sideVotes[4] = {0}, cornerVotes[4] = {0}, masks[4] = {0};
    for (unsigned i = 0; i < 4; i++)
    {
        unsigned side = around[i], corner = around[4 + i];
        if (side != WET && owned[center][side])
        {
            sideVotes[side]++;
            masks[side] |= 1u << i;
        }
        if (corner != WET && owned[center][corner]
            && around[i] == center && around[(i + 1) % 4] == center)
        {
            cornerVotes[corner]++;
            masks[corner] |= 1u << (4 + i);
        }
    }

    // Compare side counts alone when either material has a side vote.
    unsigned winner = 0;
    for (unsigned i = 1; i < 4; i++)
        if (sideVotes[i] > sideVotes[winner]
            || (!sideVotes[i] && !sideVotes[winner] && cornerVotes[i] > cornerVotes[winner]))
            winner = i;

    if (!masks[winner])
        return WALKABLE | (floorIds[center] + variant);

    unsigned shape = 255 ^ masks[winner];
    unsigned notch = gAtlasGroundNotchIndex[shape];
    if (winner == ATLAS_GREEN)
    {
        static const unsigned notchFirst[] = {
            0, ATLAS_SAND_NOTCH_FIRST, ATLAS_ROCK_NOTCH_FIRST, ATLAS_SNOW_NOTCH_FIRST
        };
        if (notch != 255)
            return WALKABLE | (notchFirst[center] + notch);
        unsigned cardinal = shape & 15;
        if (center == ATLAS_SAND)
            return WALKABLE | (cardinal == 14 ? ATLAS_NATURE_SAND_EDGE_NORTH
                                             : ATLAS_NATURE_SAND_EDGE_FIRST + cardinal);
        return WALKABLE | ((center == ATLAS_ROCK ? ATLAS_ROCK_GROUND_EDGE_FIRST
                                                : ATLAS_SNOW_GROUND_EDGE_FIRST) + cardinal);
    }

    static const unsigned pairFirst[] = {
        ATLAS_ROCK_SAND_EDGE_FIRST, ATLAS_ROCK_SNOW_EDGE_FIRST, ATLAS_SNOW_SAND_EDGE_FIRST
    };
    unsigned pair = center == ATLAS_SNOW ? 2 : winner == ATLAS_SNOW;
    if (notch != 255)
        return WALKABLE | gAtlasPairNotch[pair * ATLAS_GROUND_NOTCH_COUNT + notch];
    return WALKABLE | (pairFirst[pair] + (shape & 15));
}

static u16 Render(unsigned center, const unsigned around[8], unsigned variant)
{
    u16 cells[9];
    cells[4] = Semantic(center);
    for (unsigned i = 0; i < 8; i++)
        cells[positions[i]] = Semantic(around[i]);
    return AtlasTiles_Render(WALKABLE | (floorIds[center] + variant), cells);
}

static void Fixtures(unsigned generation)
{
    static const struct
    {
        unsigned center;
        unsigned around[8];
        unsigned legacy, current;
    } cases[] = {
        // One green contact loses to two sand contacts.
        {ATLAS_ROCK, {0, 1, 1, 2, 2, 2, 2, 2}, 496, 361},
        // Rock does not own the contact on behalf of snow.
        {ATLAS_SNOW, {2, 1, 3, 3, 3, 3, 3, 3}, 896, 335},
        // Water and a foreign dry side both hide the northeast notch.
        {ATLAS_ROCK, {4, 2, 2, 2, 1, 2, 2, 2}, 28, 431},
        {ATLAS_ROCK, {3, 2, 2, 2, 1, 2, 2, 2}, 351, 351},
        // Both supporting sides match, so a diagonal cut is visible.
        {ATLAS_ROCK, {2, 2, 2, 2, 1, 2, 2, 2}, 28, 28},
        // South-east green behind east sand cannot notch the north green edge.
        {ATLAS_ROCK, {0, 1, 2, 2, 2, 0, 2, 2}, 209, 496},
    };
    assert(AtlasWorld_SetGeneration(generation));
    for (unsigned i = 0; i < sizeof(cases) / sizeof(cases[0]); i++)
    {
        unsigned id = generation == 30 ? cases[i].legacy : cases[i].current;
        assert(Render(cases[i].center, cases[i].around, 0) == (WALKABLE | id));
    }
}

int main(void)
{
    Fixtures(30);
    Fixtures(31);
    for (unsigned center = 0; center < 4; center++)
        for (unsigned sides = 0; sides < 625; sides++)
            for (unsigned corners = 0; corners < 625; corners++)
            {
                unsigned around[8], side = sides, corner = corners;
                for (unsigned i = 0; i < 4; i++)
                {
                    around[i] = side % 5;
                    around[4 + i] = corner % 5;
                    side /= 5;
                    corner /= 5;
                }
                unsigned variant = (sides + corners) % 4;
                assert(Render(center, around, variant) == Expected(center, around, variant));
            }
    puts("PASS ground junctions: legacy fixtures and 1562500 mixed neighborhoods");
    return 0;
}
