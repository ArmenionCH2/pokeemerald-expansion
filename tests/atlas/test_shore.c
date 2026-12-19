#include "global.h"
#include "atlas_shore.h"
#include "atlas_tile_rules.h"
#include <assert.h>
#include <stdio.h>

static void Fixtures(void)
{
    // Absolute catalogue slots. 887 is now a dry sand border.
    static const struct { u16 floor; u8 water, mask, material; u16 id; } cases[] = {
        {746, ATLAS_SEA, 255, 3, 746},
        {558, ATLAS_RIVER, 255, 3, 558},
        {558, ATLAS_LAKE, 0, 2, 606},
        {746, ATLAS_SEA, 0, 3, 841},
        {288, ATLAS_RIVER, 0x37, 1, 298},
        {289, ATLAS_RIVER, 0xCD, 2, 308},
        {290, ATLAS_RIVER, 0xF7, 3, 312},
        {288, ATLAS_RIVER, 0x3F, 0, 316},
        {290, ATLAS_RIVER, 0xCF, 0, 321},
        {290, ATLAS_RIVER, 0, 1, 559},
        {291, ATLAS_RIVER, 0, 0, 512},
        {291, ATLAS_RIVER, 255, 0, 291},
        {382, ATLAS_LAKE, 255, 0, 382},
        {383, ATLAS_SEA, 255, 0, 383},
        {383, ATLAS_LAKE, 255, 0, 558},
        {382, ATLAS_LAKE, 0, 0, 512},
    };
    for (unsigned i = 0; i < sizeof(cases)/sizeof(cases[0]); i++)
        for (unsigned packed = 0; packed <= 1; packed++)
            assert(AtlasShore_Select(cases[i].floor | (packed ? 0x3400 : 0),
                cases[i].water, cases[i].mask, cases[i].material) == cases[i].id);
}

static void Repairs(void)
{
    static const unsigned bits[] = {128,1,16,8,0,2,64,4,32};
    static const struct { u8 water; u16 id; } proposals[] = {
        {ATLAS_SEA,746}, {ATLAS_SEA,383}, {ATLAS_LAKE,558}, {ATLAS_LAKE,382},
        {ATLAS_RIVER,558}, {ATLAS_RIVER,288}, {ATLAS_RIVER,289},
        {ATLAS_RIVER,290}, {ATLAS_RIVER,291}
    };
    for (unsigned p = 0; p < sizeof(proposals)/sizeof(proposals[0]); p++)
    for (unsigned mask = 0; mask < 256; mask++)
    for (unsigned material = 0; material < 4; material++)
    {
        u16 cells[9], fixed, floor = 0x3400 | proposals[p].id;
        u8 water = proposals[p].water;
        for (unsigned i = 0; i < 9; i++)
            cells[i] = (mask & bits[i]) ? water : material << 2;
        cells[4] = water;
        u16 wrong = 0x3400 | AtlasTiles_Water(mask ^ 1, material, water);
        assert(AtlasRules_Shore(wrong, floor, cells, &fixed) == ATLAS_BAD_BANK);
        u16 expected = 0x3400 | AtlasShore_Select(floor, water, mask, material);
        assert(fixed == expected && (fixed & 1023) != 887);
        assert(AtlasRules_Shore(expected, floor, cells, &fixed) == ATLAS_TILE_OK);
        assert(fixed == expected);
    }
}

int main(void)
{
    assert(AtlasWorld_SetGeneration(30));
    Fixtures();
    Repairs();
    u16 cells[9] = {0}, fixed;
    cells[4] = ATLAS_RIVER;
    u16 pond = 0x3400 | 558, sea = 0x3400 | 746;
    assert(AtlasRules_Shore(sea, pond, cells, &fixed) == ATLAS_WRONG_DOMAIN && fixed == sea);
    assert(AtlasRules_Shore(pond, sea, cells, &fixed) == ATLAS_WRONG_DOMAIN && fixed == pond);
    assert(AtlasRules_Shore(558, pond, cells, &fixed) == ATLAS_BAD_FLAGS && fixed == 558);
    assert(AtlasRules_Shore(pond, 558, cells, &fixed) == ATLAS_BAD_FLAGS && fixed == pond);
    assert(AtlasRules_Shore(887, pond, cells, &fixed) == ATLAS_WRONG_DOMAIN && fixed == 887);
    cells[4] = ATLAS_DRY;
    assert(AtlasRules_Shore(pond, pond, cells, &fixed) == ATLAS_WRONG_DOMAIN && fixed == pond);
    puts("PASS 32 shoreline fixtures, 9216 idempotent bank repairs and unsafe input rejection");
}
