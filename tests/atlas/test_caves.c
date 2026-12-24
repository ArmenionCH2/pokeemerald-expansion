#include "global.h"
#include "atlas_world.h"
#include "atlas_cave.h"
#include "atlas_plan.h"
#include "atlas_geo.h"
#include "atlas_tile_rules.h"
#include <assert.h>
#include <stdio.h>

static u16 map[35 * 34], replay[35 * 34];

static void CheckRepairs(void)
{
    static const int bits[9] = {128,1,16,8,0,2,64,4,32};
    const u16 floor = 0x3000 | ATLAS_CAVE_FLOOR, solid = 0x3400 | ATLAS_CAVE_BOULDER;
    u16 cells[9], fixed;
    for (unsigned mask = 0; mask < 256; mask++)
    {
        for (unsigned i = 0; i < 9; i++) cells[i] = (mask & bits[i]) ? solid : floor;
        u16 expected = 0x3400 | (ATLAS_CAVE_WALL_FIRST + gAtlasNatureMaskIndex[mask]);
        for (unsigned variant = 0; variant < 47; variant++)
        {
            cells[4] = 0x3400 | (ATLAS_CAVE_WALL_FIRST + variant);
            unsigned issue = AtlasRules_CaveWindow(cells, 5, 5, &fixed);
            assert(issue == (cells[4] == expected ? ATLAS_TILE_OK : ATLAS_BAD_TRANSITION));
            assert(fixed == expected);
            cells[4] = fixed;
            assert(!AtlasRules_CaveWindow(cells, 5, 5, &fixed));
        }
        cells[4] = solid;
        assert(AtlasRules_CaveWindow(cells, 5, 5, &fixed) ==
               (mask == 255 ? ATLAS_TILE_OK : ATLAS_BAD_TRANSITION));
        assert(fixed == (mask == 255 ? solid : expected));
    }
    for (unsigned i = 0; i < 9; i++) cells[i] = solid;
    const int x = ATLAS_CAVE_ENTRY_X, y = ATLAS_CAVE_ENTRY_Y - 1;
    assert(AtlasRules_CaveWindow(cells, x, y, &fixed) == ATLAS_BAD_GROUP && fixed == solid);
    cells[4] = 0x3400 | ATLAS_CAVE_LADDER;
    assert(AtlasRules_CaveWindow(cells, x, y, &fixed) == ATLAS_BAD_GROUP && fixed == cells[4]);
    cells[7] = floor;
    assert(!AtlasRules_CaveWindow(cells, x, y, &fixed));
    assert(AtlasRules_CaveWindow(cells, x+1, y, &fixed) == ATLAS_BAD_GROUP);
    cells[7] |= PACK_COLLISION(1);
    assert(AtlasRules_CaveWindow(cells, x, y, &fixed) == ATLAS_BAD_FLAGS && fixed == cells[4]);
    cells[7] = 0x3000 | ATLAS_NATURE_GRASS_FIRST;
    assert(AtlasRules_CaveWindow(cells, x, y, &fixed) == ATLAS_WRONG_DOMAIN && fixed == cells[4]);
    cells[7] = 0x3400 | ATLAS_CAVE_FACE;
    assert(AtlasRules_CaveWindow(cells, x, y, &fixed) == ATLAS_WRONG_DOMAIN);
    puts("PASS all 256 cave masks x 47 orientations, detail preservation and unsafe repair rejection");
}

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
            if (px > -7 && px < 27 && py > -7 && py < 26)
            {
                u16 cells[9], fixed;
                for (int i = 0; i < 9; i++)
                    cells[i] = map[(py+6+i/3)*35 + px+6+i%3];
                assert(!AtlasRules_CaveWindow(cells, px, py, &fixed) && fixed == tile);
            }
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

static void CheckStepIntent(void)
{
    bool8 latch=FALSE;
    assert(!AtlasCave_StepIntent(&latch,FALSE,TRUE)); // idle/sideways
    assert(!AtlasCave_StepIntent(&latch,TRUE,FALSE)); // in-progress step/turn
    assert(AtlasCave_StepIntent(&latch,TRUE,TRUE));
    latch=TRUE; // successful native portal transition
    for(unsigned i=0;i<200;i++)
    {
        assert(!AtlasCave_StepIntent(&latch,TRUE,(i&1)!=0));
        assert(latch); // holding north through loading cannot rebound
    }
    assert(!AtlasCave_StepIntent(&latch,FALSE,FALSE) && !latch);
    assert(!AtlasCave_StepIntent(&latch,TRUE,FALSE));
    assert(AtlasCave_StepIntent(&latch,TRUE,TRUE));
    latch=TRUE; // Continue (a key held before field resumed)
    assert(!AtlasCave_StepIntent(&latch,TRUE,TRUE));
    assert(!AtlasCave_StepIntent(&latch,FALSE,TRUE));
    assert(AtlasCave_StepIntent(&latch,TRUE,TRUE));
    puts("PASS cave north-step gesture, held arrival lock, release/rearm and Continue lock");
}

int main(void)
{
    CheckStepIntent();
    CheckRepairs();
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
        u16 window[25];
        for (int i = 0; i < 25; i++)
            window[i] = map[(y-4+i/5-cy*20+7)*35 + x-2+i%5-cx*20+7];
        assert(!AtlasRules_CheckWorld(window, x, y-2));
        window[17] = 0x3400 | ATLAS_ROCK_CLIFF_FIRST;
        assert(AtlasRules_CheckWindow(window) == ATLAS_BAD_GROUP);
        CheckInterior(seed, x, y - 1);
        Generate(seed, 29);
        AtlasGeo_Begin(ATLAS_GEO_CAVE);
        assert(AtlasGeo_Step() == 3);
        u16 tile = AtlasTerrain_Tile(x, y - 2);
        assert(AtlasTiles_IsCliff(tile & 1023) && (tile & 0xC00));
    }
    puts("PASS 64 cliff mouths, dry landings, streamed equivalence and preserved generation 29 cliffs");
}
