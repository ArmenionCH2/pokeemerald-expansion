#include "global.h"
#include "atlas_world.h"
#include "atlas_plan.h"
#include "atlas_tiles.h"
#include <assert.h>
#include <stdio.h>

static void CheckLanding(s32 x, s32 y)
{
    struct AtlasCell cell;
    assert(x >= 0 && x < ATLAS_WORLD_WIDTH);
    assert(y >= -ATLAS_WORLD_HALF_HEIGHT + 5 && y < ATLAS_WORLD_HALF_HEIGHT - 5);
    AtlasTerrain_Sample(x, y, &cell);
    assert(cell.waterform == ATLAS_DRY && cell.temperature >= 85 && cell.elevation <= 185);
    for (s32 dx = -7; dx <= -6; dx++)
    {
        AtlasTerrain_Sample(x + dx, y, &cell);
        assert(cell.waterform == ATLAS_RIVER);
        u16 tile = AtlasTerrain_Tile(x + dx, y);
        assert(tile & 0x0C00);
        assert((tile & 1023) >= ATLAS_NATURE_WATER_FIRST && (tile & 1023) < ATLAS_NATURE_WATER_FIRST + 188);
    }
    for (s32 dy = -4; dy <= 4; dy++)
        for (s32 dx = dy ? -4 : -5; dx <= (dy ? 4 : 25); dx++)
            assert(!(AtlasTerrain_Tile(x + dx, y + dy) & 0x0C00));
}

static void Generate(u32 seed, u16 work)
{
    assert(AtlasPlan_Begin(seed));
    while (!AtlasPlan_Step(work))
        ;
}

int main(void)
{
    s32 x, y, previousX, previousY;
    unsigned oldViews = 0;
    assert(!AtlasTerrain_FindNewGameSpawn(NULL, &y));
    assert(!AtlasTerrain_FindNewGameSpawn(&x, NULL));
    assert(AtlasWorld_SetGeneration(27));
    for (u32 i = 0; i < 64; i++)
    {
        u32 seed = i * 2654435761u;
        bool8 visible = FALSE;
        Generate(seed, 256);
        assert(AtlasTerrain_FindSpawn(&previousX, &previousY));
        for (s32 dy = -4; dy <= 4; dy++)
            for (s32 dx = -7; dx <= 7; dx++)
            {
                struct AtlasCell cell;
                AtlasTerrain_Sample(previousX + dx, previousY + dy, &cell);
                if (cell.waterform == ATLAS_RIVER)
                    visible = TRUE;
            }
        oldViews += visible;
        assert(AtlasTerrain_FindNewGameSpawn(&x, &y));
        CheckLanding(x, y);
        // Warm caches and a different construction batch must give the same start.
        if (i % 8 == 0)
            Generate(seed, 17);
        assert(AtlasTerrain_FindNewGameSpawn(&previousX, &previousY));
        assert(x == previousX && y == previousY);
        assert(AtlasTerrain_RepairLanding(&x, &y));
        assert(x == previousX && y == previousY);
    }
    printf("Opening river views: legacy %u/64, new 64/64\n", oldViews);
    assert(AtlasWorld_SetGeneration(26));
    Generate(123, 256);
    assert(AtlasTerrain_FindSpawn(&previousX, &previousY));
    assert(AtlasTerrain_FindNewGameSpawn(&x, &y));
    assert(x == previousX && y == previousY);
    // A real seed with no suitable bank in the first 24 candidate reaches.
    assert(AtlasWorld_SetGeneration(27));
    Generate(230u * 2654435761u, 256);
    assert(AtlasTerrain_FindSpawn(&previousX, &previousY));
    assert(AtlasTerrain_FindNewGameSpawn(&x, &y));
    assert(x == previousX && y == previousY);
}
