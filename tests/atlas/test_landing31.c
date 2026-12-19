#include "global.h"
#include "atlas_world.h"
#include "atlas_plan.h"
#include <assert.h>
#include <stdio.h>

static void Generate(unsigned generation, u32 seed, unsigned batch)
{
    assert(AtlasWorld_SetGeneration(generation));
    assert(AtlasPlan_Begin(seed));
    while (!AtlasPlan_Step(batch))
        ;
}

static bool8 IsRiver(s32 x, s32 y)
{
    struct AtlasCell cell;
    AtlasTerrain_Sample(x, y, &cell);
    if (cell.waterform != ATLAS_RIVER)
        return FALSE;
    u16 tile = AtlasTerrain_Tile(x, y);
    assert((tile & 0xfc00) == (PACK_ELEVATION(3) | PACK_COLLISION(1)));
    return TRUE;
}

static bool8 FullBank(s32 x, s32 y)
{
    for (s32 dy = -2; dy <= 2; dy++)
        if (!IsRiver(x - 7, y + dy))
            return FALSE;
    for (s32 dy = -1; dy <= 1; dy++)
        if (!IsRiver(x - 6, y + dy))
            return FALSE;
    return TRUE;
}

static void CheckSafety(s32 x, s32 y, bool8 riverLanding)
{
    assert(x >= 0 && x < ATLAS_WORLD_WIDTH);
    assert(y >= -ATLAS_WORLD_HALF_HEIGHT + 4 && y < ATLAS_WORLD_HALF_HEIGHT - 4);

    struct AtlasCell cell;
    AtlasTerrain_Sample(x, y, &cell);
    assert(cell.waterform == ATLAS_DRY);
    for (s32 dy = -4; dy <= 4; dy++)
        for (s32 dx = -4; dx <= 4; dx++)
            assert(!(AtlasTerrain_Tile(x + dx, y + dy) & 0x0c00));
    if (riverLanding)
    {
        assert(cell.temperature >= 85 && cell.elevation <= 185);
        for (s32 dx = -5; dx <= 25; dx++)
            assert(!(AtlasTerrain_Tile(x + dx, y) & 0x0c00));
    }

    s32 repairedX = x, repairedY = y;
    assert(AtlasTerrain_RepairLanding(&repairedX, &repairedY));
    assert(repairedX == x && repairedY == y);
}

static bool8 FindLanding(s32 *x, s32 *y)
{
    s32 fallbackX, fallbackY;
    assert(AtlasTerrain_FindSpawn(&fallbackX, &fallbackY));
    assert(AtlasTerrain_FindNewGameSpawn(x, y));
    // If the routines give distinct positions, New Game selected a river landing.
    bool8 riverLanding = *x != fallbackX || *y != fallbackY;
    CheckSafety(*x, *y, riverLanding);
    return riverLanding;
}

int main(void)
{
    static const u32 forestSeed = 3965794776u;
    s32 legacyX, legacyY;
    Generate(30, forestSeed, 256);
    bool8 legacyRiver = FindLanding(&legacyX, &legacyY);
    if (legacyRiver)
        assert(IsRiver(legacyX - 7, legacyY) && IsRiver(legacyX - 6, legacyY));
    bool8 legacyFullBank = FullBank(legacyX, legacyY);

    // This particular river once presented a one-cell projection.
    assert(legacyRiver && !legacyFullBank && legacyX == 31297693 && legacyY == 6809502);

    unsigned successes = 0, fallbacks = 0;
    for (unsigned i = 0; i < 17; i++)
    {
        u32 seed = i == 16 ? forestSeed : i * 2654435761u;
        s32 x, y, repeatX, repeatY;
        Generate(31, seed, 256);
        bool8 riverLanding = FindLanding(&x, &y);
        if (riverLanding)
        {
            assert(FullBank(x, y));
            successes++;
        }
        else
            fallbacks++;

        if (i % 8 == 0)
            Generate(31, seed, 17);
        assert(AtlasTerrain_FindNewGameSpawn(&repeatX, &repeatY));
        assert(x == repeatX && y == repeatY);
        if (seed == forestSeed)
            printf("Forest seed %u, generation 30 at %d,%d (full bank %u), generation 31 at %d,%d (river landing %u)\n",
                   seed, legacyX, legacyY, legacyFullBank, x, y, riverLanding);
    }
    assert(successes >= 15);
    printf("PASS generation 31 landing across 17 seeds. River landings %u, fallback matches %u.\n",
           successes, fallbacks);
    return 0;
}
