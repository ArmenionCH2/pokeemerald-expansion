#include "global.h"
#include "atlas_world.h"
#include "atlas_tiles.h"
#include <assert.h>
#include <stdio.h>

#define BLOCKED (PACK_ELEVATION(3) | PACK_COLLISION(1))

static const unsigned maskBit[9] = {128, 1, 16, 8, 0, 2, 64, 4, 32};

static unsigned Material(u16 semantic)
{
    unsigned material = (semantic >> 2) & 3;
    if ((semantic & 0x70) == 0x60 && material != 3)
        return 2;
    return material;
}

static unsigned ExpectedMaterial(const u16 cells[9], unsigned generation)
{
    static const unsigned corners[][3] = {
        {0, 1, 3}, {2, 1, 5}, {6, 3, 7}, {8, 5, 7}
    };
    static const unsigned sides[] = {1, 3, 5, 7};
    unsigned scores[4] = {0};
    if (generation == 30)
    {
        for (unsigned i = 0; i < 9; i++)
            if (i != 4 && !(cells[i] & 3))
                scores[Material(cells[i])]++;
    }
    else
    {
        // Five points for a side dominate the four possible corner votes.
        for (unsigned i = 0; i < 4; i++)
            if (!(cells[sides[i]] & 3))
                scores[Material(cells[sides[i]])] += 5;
        for (unsigned i = 0; i < 4; i++)
        {
            unsigned corner = corners[i][0], sideA = corners[i][1], sideB = corners[i][2];
            if (!(cells[corner] & 3) && (cells[sideA] & 3) && (cells[sideB] & 3))
                scores[Material(cells[corner])]++;
        }
    }

    unsigned best = 0;
    for (unsigned i = 1; i < 4; i++)
        if (scores[i] > scores[best])
            best = i;
    return best;
}

static unsigned Audit(unsigned generation)
{
    static const unsigned patterns[][9] = {
        {3, 1, 3, 1, 0, 1, 3, 1, 3},
        {0, 3, 0, 3, 0, 3, 0, 3, 0},
        {2, 2, 1, 3, 0, 1, 0, 0, 2},
        {3, 2, 1, 0, 0, 2, 2, 3, 1},
        {0, 0, 0, 0, 0, 0, 0, 0, 0},
    };
    unsigned cardinalDisagreements = 0;
    assert(AtlasWorld_SetGeneration(generation));
    for (unsigned water = ATLAS_SEA; water <= ATLAS_LAKE; water++)
        for (unsigned mask = 0; mask < 256; mask++)
            for (unsigned p = 0; p < sizeof(patterns) / sizeof(patterns[0]); p++)
                for (unsigned rotate = 0; rotate < 4; rotate++)
                {
                    u16 cells[9];
                    for (unsigned i = 0; i < 9; i++)
                    {
                        unsigned material = (patterns[p][i] + rotate) % 4;
                        if (i == 4)
                            cells[i] = water;
                        else if (mask & maskBit[i])
                            cells[i] = ATLAS_SEA + (i + water) % 3;
                        else
                            cells[i] = (150 << 8) | (material << 2) | (p == 4 ? 0x60 : 0);
                    }
                    unsigned material = ExpectedMaterial(cells, generation);
                    u16 floor = BLOCKED | AtlasTiles_Water(255, 0, water);
                    u16 rendered = AtlasTiles_Render(floor, cells);
                    assert(rendered == (BLOCKED | AtlasTiles_Water(mask, material, water)));

                    // The first two patterns assign a single material to every dry side.
                    if (p < 2 && (mask & 15) != 15)
                    {
                        unsigned cardinal = (patterns[p][1] + rotate) % 4;
                        cardinalDisagreements += rendered != (BLOCKED | AtlasTiles_Water(mask, cardinal, water));
                    }
                }
    return cardinalDisagreements;
}

static void Cascade(void)
{
    // The west side is sand. Snow in the NW and SW corners is hidden behind it.
    const u16 cells[9] = {
        3 << 2, ATLAS_RIVER, ATLAS_RIVER,
        1 << 2, ATLAS_RIVER, ATLAS_RIVER,
        3 << 2, ATLAS_RIVER, ATLAS_RIVER,
    };
    const u16 floor = BLOCKED | (ATLAS_FALL_FIRST + 2);
    assert(AtlasWorld_SetGeneration(30));
    assert(AtlasTiles_Render(floor, cells) == (BLOCKED | 312));
    assert(AtlasWorld_SetGeneration(31));
    assert(AtlasTiles_Render(floor, cells) == (BLOCKED | 300));
}

int main(void)
{
    unsigned legacy = Audit(30);
    unsigned current = Audit(31);
    assert(legacy > 0 && current == 0);
    Cascade();
    printf("PASS visible banks across 30720 fixtures. Uniform dry-side material disagreements fell from %u to %u.\n",
           legacy, current);
    return 0;
}
