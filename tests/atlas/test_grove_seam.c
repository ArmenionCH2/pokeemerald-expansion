#include "global.h"
#include "atlas_world.h"
#include "atlas_foliage.h"
#include "atlas_plan.h"
#include "atlas_vegetation.h"
#include <assert.h>
#include <stdio.h>

static u16 sMap[35 * 34];

static bool8 FindCrown(s32 *crownX, s32 *crownY, u16 *first)
{
    // Seed zero has woodland on both sides of the seam in this latitude range.
    for (s32 y = 4468960; y < 4469060; y++)
    {
        for (s32 x = -2; x < 0; x++)
        {
            u16 tile = AtlasTerrain_Tile(x, y);
            if (AtlasVegetation_IsTree(tile) && AtlasVegetation_Part(tile) == 0)
            {
                *crownX = x;
                *crownY = y;
                *first = AtlasVegetation_First(tile);
                return TRUE;
            }
        }
    }
    return FALSE;
}

static u16 CrownPart(u16 first, s32 dx, s32 dy)
{
    return PACK_METATILE(first + dy * 3 + dx) | PACK_COLLISION(1) | PACK_ELEVATION(3);
}

static void CheckCrown(s32 crownX, s32 crownY, u16 first, s32 cx, s32 cy)
{
    for (s32 dy = 0; dy < 3; dy++)
    {
        for (s32 dx = 0; dx < 3; dx++)
        {
            s32 mapX = crownX + dx - cx * ATLAS_CHUNK_SIZE + 7;
            s32 mapY = crownY + dy - cy * ATLAS_CHUNK_SIZE + 7;
            assert(mapX >= 0 && mapX < 35 && mapY >= 0 && mapY < 34);
            assert(AtlasStream_WarmFoliage(sMap, mapX, mapY, first + dy * 3 + dx)
                == AtlasTerrain_WarmFoliage(crownX, crownY, first));
            assert(sMap[mapY * 35 + mapX] == CrownPart(first, dx, dy));
        }
    }
}

static void CrossSeam(s32 crownX, s32 crownY, u16 first, s32 direction)
{
    s32 x = -5 * direction, y = crownY + 1;
    s32 cx = AtlasTerrain_FloorDiv(x, ATLAS_CHUNK_SIZE);
    s32 cy = AtlasTerrain_FloorDiv(y, ATLAS_CHUNK_SIZE);
    AtlasStream_Reset();
    assert(AtlasStream_Load(sMap, cx, cy));
    for (int row = 0; row < 34; row++)
        for (int col = 0; col < 35; col++)
        {
            assert(AtlasStream_WarmFoliage(sMap, col, row, ATLAS_NATURE_GRASS_FIRST)
                == AtlasTerrain_WarmFoliage(cx * 20 + col - 7, cy * 20 + row - 7, ATLAS_NATURE_GRASS_FIRST));
            assert(!AtlasStream_WarmFoliage(sMap + 1, col, row, ATLAS_NATURE_GRASS_FIRST));
        }
    CheckCrown(crownX, crownY, first, cx, cy);
    for (unsigned frame = 0; frame < 80; frame++)
        AtlasStream_Tick(cx, cy, x - cx * ATLAS_CHUNK_SIZE, y - cy * ATLAS_CHUNK_SIZE);

    for (unsigned crossing = 0; crossing < 4; crossing++)
    {
        for (unsigned step = 0; step < 10; step++)
        {
            assert(AtlasStream_CanStep(direction > 0 ? 4 : 3));
            x += direction;
            s32 nextChunk = AtlasTerrain_FloorDiv(x, ATLAS_CHUNK_SIZE);
            if (cx != nextChunk)
            {
                cx = nextChunk;
                assert(AtlasStream_Load(sMap, cx, cy));
            }
            CheckCrown(crownX, crownY, first, cx, cy);
            for (unsigned frame = 0; frame < 8; frame++)
                AtlasStream_Tick(cx, cy, x - cx * ATLAS_CHUNK_SIZE, y - cy * ATLAS_CHUNK_SIZE);
        }
        direction = -direction;
    }
    assert(gAtlasCacheMisses == 1 && gAtlasCacheHits == 4 && !gAtlasStreamWaits);
}

int main(void)
{
    s32 crownX, crownY;
    u16 first;
    assert(AtlasWorld_SetGeneration(31));
    assert(AtlasPlan_Begin(0));
    while (!AtlasPlan_Step(256))
        ;
    assert(FindCrown(&crownX, &crownY, &first));
    for (s32 dy = 0; dy < 3; dy++)
    {
        for (s32 dx = 0; dx < 3; dx++)
        {
            s32 x = crownX + dx, y = crownY + dy;
            u16 expected = CrownPart(first, dx, dy);
            assert(AtlasTerrain_Tile(x, y) == expected);
            assert(AtlasTerrain_Tile(x + ATLAS_WORLD_WIDTH, y) == expected);
            assert(AtlasTerrain_Tile(x - ATLAS_WORLD_WIDTH, y) == expected);
        }
    }
    CrossSeam(crownX, crownY, first, 1);
    CrossSeam(crownX, crownY, first, -1);
    printf("PASS generation 31 crown at (%d, %d) across cold loads and warm seam crossings\n",
           crownX, crownY);
    return 0;
}
