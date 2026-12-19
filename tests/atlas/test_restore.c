#include "global.h"
#include "atlas_tile_rules.h"
#include <assert.h>
#include <stdio.h>

#define WALKABLE PACK_ELEVATION(3)
#define BLOCKED (WALKABLE | PACK_COLLISION(1))

static void CheckPair(u16 first, u16 second, bool8 expected)
{
    assert(AtlasRules_CanRestore(first, second) == expected);
    assert(AtlasRules_CanRestore(second, first) == expected);
}

int main(void)
{
    const u16 floor = WALKABLE | ATLAS_ROCK_FLOOR_FIRST;
    const u16 border = WALKABLE | ATLAS_ROCK_GROUND_EDGE_FIRST;
    const u16 cliff = BLOCKED | ATLAS_ROCK_CLIFF_FIRST;
    const u16 pond = BLOCKED | ATLAS_NATURE_WATER_FIRST;
    const u16 sea = BLOCKED | (ATLAS_NATURE_WATER_FIRST + 188);
    const u16 tree = BLOCKED | ATLAS_NATURE_TREE_FIRST;

    CheckPair(floor, border, TRUE);
    CheckPair(border, WALKABLE | 28, TRUE);
    CheckPair(cliff, cliff + 1, TRUE);
    CheckPair(cliff, BLOCKED | ATLAS_NATURE_MOUNTAIN_FIRST, TRUE);
    CheckPair(pond, pond + 1, TRUE);
    CheckPair(sea, sea + 1, TRUE);

    static const unsigned families[] = {ATLAS_NATURE_TREE_FIRST, ATLAS_ALT_TREE_FIRST};
    for (unsigned family = 0; family < 2; family++)
        for (unsigned i = 0; i < 9; i++)
            for (unsigned j = 0; j < 9; j++)
            {
                CheckPair(BLOCKED | (families[family] + i),
                          BLOCKED | (families[family] + j), i != j);
                CheckPair(BLOCKED | (families[family] + i),
                          BLOCKED | (families[1 - family] + j), FALSE);
            }

    CheckPair(floor, floor, FALSE);
    CheckPair(pond, sea, FALSE);
    CheckPair(cliff, BLOCKED | ATLAS_LOW_SAND_CLIFF_FIRST, FALSE);
    CheckPair(cliff & ~PACK_COLLISION(1), cliff + 1 - PACK_COLLISION(1), FALSE);
    CheckPair(pond & ~PACK_COLLISION(1), pond + 1 - PACK_COLLISION(1), FALSE);
    CheckPair(tree & ~PACK_COLLISION(1), tree + 1 - PACK_COLLISION(1), FALSE);
    CheckPair(floor | PACK_COLLISION(1), border | PACK_COLLISION(1), FALSE);
    CheckPair(floor ^ PACK_ELEVATION(1), border ^ PACK_ELEVATION(1), FALSE);
    CheckPair(floor, border | PACK_COLLISION(1), FALSE);
    CheckPair(floor, border | 0x4000, FALSE);
    CheckPair(floor | 0x4000, border | 0x4000, FALSE);

    CheckPair(pond, BLOCKED | ATLAS_ICE_LAKE, FALSE);
    CheckPair(sea, BLOCKED | ATLAS_ICE_SEA, FALSE);
    CheckPair(pond, BLOCKED | ATLAS_FALL_FIRST, FALSE);
    CheckPair(pond, BLOCKED | ATLAS_RAPID_TILE, FALSE);
    CheckPair(cliff, BLOCKED | ATLAS_CAVE_MOUTH, FALSE);
    CheckPair(tree, BLOCKED | ATLAS_CAVE_MOUTH, FALSE);
    CheckPair(floor, WALKABLE | ATLAS_MARSH_ROOT, FALSE);
    CheckPair(floor, WALKABLE | ATLAS_NATURE_MARSH_GRASS, FALSE);
    CheckPair(floor, WALKABLE | ATLAS_UNDERGROWTH_FIRST, FALSE);
    CheckPair(floor, WALKABLE | ATLAS_NATURE_PASS_FIRST, FALSE);
    CheckPair(floor, WALKABLE | ATLAS_NATURE_FLOWER_FIRST, FALSE);
    CheckPair(floor, WALKABLE | ATLAS_WARM_FLOWER_FIRST, FALSE);
    CheckPair(floor, WALKABLE | METATILE_General_TallGrass, FALSE);
    CheckPair(floor, WALKABLE | ATLAS_CAVE_LADDER, FALSE);
    CheckPair(floor, WALKABLE | 255, FALSE);
    CheckPair(floor, 0, FALSE);

    puts("PASS Atlas restoration eligibility: water, cliffs, ground, crowns and unsafe pairs");
    return 0;
}
