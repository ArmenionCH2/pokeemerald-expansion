#include "global.h"
#include "atlas_world.h"
#include "atlas_cave.h"
#include "atlas_plan.h"
#include "atlas_geo.h"
#include "atlas_tiles.h"
#include <assert.h>
#include <stdio.h>

static u16 map[35 * 34], replay[35 * 34];

static void CheckInterior(u32 seed, s32 x, s32 y)
{
    struct AtlasCave cave;
    AtlasCave_Generate(&cave, seed, x, y);
    AtlasCave_Fill(map, seed, x, y);
    AtlasCave_Fill(replay, seed, x, y);
    assert(!memcmp(map, replay, sizeof(map)));

    // Flood from the ladder independently of chamber and tunnel construction.
    int queue[400], count = 1, open = 0, ladders = 0;
    bool8 seen[400] = {0};
    queue[0] = ATLAS_CAVE_ENTRY_Y * 20 + ATLAS_CAVE_ENTRY_X;
    seen[queue[0]] = TRUE;
    for (int i = 0; i < count; i++)
    {
        const int delta[] = {-20, 20, -1, 1};
        int at = queue[i];
        assert(at % 20 > 0 && at % 20 < 19 && at >= 20 && at < 380);
        for (int j = 0; j < 4; j++)
        {
            int next = at + delta[j];
            if (!seen[next] && AtlasCave_Open(&cave, next % 20, next / 20))
            {
                queue[count++] = next;
                seen[next] = TRUE;
            }
        }
    }
    for (int py = -7; py < 27; py++)
    {
        for (int px = -7; px < 28; px++)
        {
            u16 tile = map[(py + 7) * 35 + px + 7];
            bool8 walk = AtlasCave_Open(&cave, px, py);
            assert(walk == !(tile & 0xC00));
            if ((tile & 1023) == ATLAS_CAVE_LADDER)
            {
                assert(px == ATLAS_CAVE_ENTRY_X && py == ATLAS_CAVE_ENTRY_Y - 1 && !walk);
                ladders++;
            }
            else if (!walk)
            {
                // Verify the actual wall family and orientation, including
                // diagonal-only inner corners at tunnel junctions.
                unsigned mask = 0;
                const int bits[9] = {128,1,16,8,0,2,64,4,32};
                for (int n = 0; n < 9; n++)
                    if (!AtlasCave_Open(&cave, px + n % 3 - 1, py + n / 3 - 1))
                        mask |= bits[n];
                if (mask != 255)
                    assert((tile & 1023) == ATLAS_CAVE_WALL_FIRST + gAtlasNatureMaskIndex[mask]);
            }
            if (walk)
            {
                assert(seen[py * 20 + px]);
                open++;
            }
        }
    }
    assert(open == count && count > 50 && ladders == 1);
}

static void Generate(u32 seed, u16 version)
{
    assert(AtlasWorld_SetGeneration(version));
    assert(AtlasPlan_Begin(seed));
    while (!AtlasPlan_Step(256)) {}
}

int main(void)
{
    for (u32 seed = 0; seed < 1024; seed++)
        CheckInterior(seed, seed * 3571, (s32)seed * 17000 - 9000000);
    puts("PASS 1024 deterministic cave layouts with one ladder, blocked perimeter and complete walking paths");
    for (u32 seed = 0; seed < 64; seed++)
    {
        Generate(seed, 30);
        AtlasGeo_Begin(ATLAS_GEO_CAVE);
        while (!AtlasGeo_Step()) {}
        assert(gAtlasGeoStatus == 1);
        s32 x = gAtlasGeoResult.x, y = gAtlasGeoResult.y;
        s32 cx = AtlasTerrain_FloorDiv(x, 20), cy = AtlasTerrain_FloorDiv(y, 20);
        AtlasStream_Reset();
        assert(AtlasStream_Load(map, cx, cy));
        for (int dy = -2; dy <= 1; dy++)
        {
            for (int dx = -1; dx <= 1; dx++)
            {
                u16 tile = AtlasTerrain_Tile(x + dx, y + dy);
                assert(tile == map[(y + dy - cy * 20 + 7) * 35 + x + dx - cx * 20 + 7]);
                if (dy > -2) assert(!(tile & 0xC00));
                else if (!dx) assert((tile & 1023) == ATLAS_CAVE_MOUTH && (tile & 0xC00));
            }
        }
        CheckInterior(seed, x, y - 1);
        Generate(seed, 29);
        AtlasGeo_Begin(ATLAS_GEO_CAVE);
        assert(AtlasGeo_Step() == 3);
        u16 tile = AtlasTerrain_Tile(x, y - 2);
        assert(AtlasTiles_IsCliff(tile & 1023) && (tile & 0xC00));
    }
    puts("PASS 64 cliff mouths, dry landings, streamed equivalence and preserved generation 29 cliffs");
}
