#include "global.h"
#include "atlas_world.h"
#include "atlas_tiles.h"
#include <assert.h>
#include <stdio.h>

int main(void)
{
    const unsigned neighbors[] = {1,5,7,3,2,8,6,0};
    const unsigned edges[] = {ATLAS_ROCK_SAND_EDGE_FIRST, ATLAS_ROCK_SNOW_EDGE_FIRST, ATLAS_SNOW_SAND_EDGE_FIRST};
    assert(AtlasWorld_SetGeneration(22));
    for (unsigned pair = 0; pair < 3; pair++)
    {
        unsigned inside = pair == 2 ? 12 : 8, outside = pair == 1 ? 12 : 4;
        for (unsigned mask = 0; mask < 256; mask++)
        {
            u16 cells[9];
            cells[4] = (150 << 8) | inside;
            for (unsigned i = 0; i < 8; i++)
                cells[neighbors[i]] = (150 << 8) | ((mask & (1 << i)) ? inside : outside);
            for (unsigned variant = 0; variant < 4; variant++)
            {
                u16 floor = 0x3000 | ((pair == 2 ? ATLAS_NATURE_SNOW_FIRST : ATLAS_ROCK_FLOOR_FIRST) + variant);
                unsigned notch = gAtlasGroundNotchIndex[mask];
                unsigned id = (mask & 15) == 15 ? floor & 1023 : edges[pair] + (mask & 15);
                if (notch != 255) id = gAtlasPairNotch[pair * ATLAS_GROUND_NOTCH_COUNT + notch];
                assert(AtlasTiles_Render(floor, cells) == (0x3000 | id));
            }
            for (unsigned i = 0; i < 8; i++)
                if (!(mask & (1 << i))) cells[neighbors[i]] = ATLAS_SEA;
            u16 floor = 0x3000 | (pair == 2 ? ATLAS_NATURE_SNOW_FIRST : ATLAS_ROCK_FLOOR_FIRST);
            assert(AtlasTiles_Render(floor, cells) == floor);
        }
    }
    puts("PASS all dry material pairs, 256 neighborhoods, four floor variants and water exclusions");
}
