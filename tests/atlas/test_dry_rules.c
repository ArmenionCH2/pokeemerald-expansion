#include "global.h"
#include "atlas_tile_rules.h"
#include <assert.h>
#include <stdio.h>

#define WALKABLE PACK_ELEVATION(3)
#define BLOCKED (WALKABLE | PACK_COLLISION(1))

static const unsigned neighbors[] = {1, 5, 7, 3, 2, 8, 6, 0};

static void Check(u16 entry, u16 floor, const u16 cells[9], u16 expected)
{
    u16 replacement = 0xffff;
    assert(AtlasRules_Dry(entry, floor, cells, &replacement)
           == (entry == expected ? ATLAS_TILE_OK : ATLAS_BAD_TRANSITION));
    assert(replacement == expected);
}

static void Reject(u16 entry, u16 floor, const u16 cells[9])
{
    u16 replacement = 0xffff;
    unsigned issue = AtlasRules_Dry(entry, floor, cells, &replacement);
    assert(issue != ATLAS_TILE_OK && issue != ATLAS_BAD_TRANSITION);
    assert(replacement == entry);
}

static void Orientations(void)
{
    static const unsigned cliffIndex[] = {31, 42, 38, 24};
    const u16 floor = WALKABLE | (ATLAS_ROCK_FLOOR_FIRST + 3);
    for (unsigned i = 0; i < 4; i++)
    {
        u16 cells[9];
        for (unsigned j = 0; j < 9; j++) cells[j] = (150 << 8) | (ATLAS_ROCK << 2);
        cells[neighbors[i]] = 150 << 8;
        u16 border = WALKABLE | (ATLAS_ROCK_GROUND_EDGE_FIRST + (15 ^ (1u << i)));
        Check(floor, floor, cells, border);
        Check(border, floor, cells, border);

        for (unsigned j = 0; j < 9; j++) cells[j] = (180 << 8) | (ATLAS_ROCK << 2) | 0x10;
        cells[neighbors[i]] &= ~0x70;
        u16 cliff = BLOCKED | (ATLAS_ROCK_CLIFF_FIRST + cliffIndex[i]);
        Check(BLOCKED | ATLAS_ROCK_CLIFF_FIRST, floor, cells, cliff);
        Check(cliff, floor, cells, cliff);
        Reject(floor, floor, cells);
    }
}

static void PairNotches(void)
{
    const u16 rock = (150 << 8) | (ATLAS_ROCK << 2);
    const u16 sand = (150 << 8) | (ATLAS_SAND << 2);
    const u16 floor = WALKABLE | ATLAS_ROCK_FLOOR_FIRST;
    const u16 northEdge = WALKABLE | (ATLAS_ROCK_SAND_EDGE_FIRST + 14);
    u16 cells[9];
    for (unsigned i = 0; i < 9; i++) cells[i] = rock;
    cells[2] = sand;
    // Sand to the northeast selects the scattered rock/sand notch at slot 28.
    Check(northEdge, floor, cells, WALKABLE | 28);
    cells[2] = sand | ATLAS_RIVER;
    Check(WALKABLE | 28, floor, cells, floor);
}

static void MaskedNeighborhoods(void)
{
    static const unsigned floors[] = {
        ATLAS_NATURE_GRASS_FIRST, ATLAS_NATURE_SAND_FIRST,
        ATLAS_ROCK_FLOOR_FIRST, ATLAS_NATURE_SNOW_FIRST
    };
    for (unsigned center = 0; center < 4; center++)
        for (unsigned other = 0; other < 4; other++)
            for (unsigned mask = 0; mask < 256; mask++)
            {
                u16 cells[9];
                cells[4] = (150 << 8) | (center << 2);
                for (unsigned i = 0; i < 8; i++)
                    cells[neighbors[i]] = (150 << 8) | (((mask & (1u << i)) ? center : other) << 2);
                for (unsigned variant = 0; variant < 4; variant++)
                {
                    u16 floor = WALKABLE | (floors[center] + variant);
                    u16 rendered = AtlasTiles_Render(floor, cells);
                    Check(floor, floor, cells, rendered);
                    Check(rendered, floor, cells, rendered);
                }
            }
}

static void Rejections(void)
{
    static const u16 entries[] = {
        BLOCKED | ATLAS_NATURE_WATER_FIRST,
        BLOCKED | ATLAS_NATURE_TREE_FIRST,
        BLOCKED | ATLAS_CAVE_MOUTH,
        BLOCKED | ATLAS_ROCK_CLIFF_FIRST,
        WALKABLE | ATLAS_NATURE_MARSH_GRASS,
        WALKABLE | METATILE_General_TallGrass,
        WALKABLE | ATLAS_NATURE_PASS_FIRST,
        PACK_ELEVATION(2) | ATLAS_ROCK_FLOOR_FIRST,
    };
    const u16 floor = WALKABLE | ATLAS_ROCK_FLOOR_FIRST;
    u16 cells[9];
    for (unsigned i = 0; i < 9; i++) cells[i] = (150 << 8) | (ATLAS_ROCK << 2);
    for (unsigned i = 0; i < sizeof(entries) / sizeof(entries[0]); i++)
    {
        Reject(entries[i], floor, cells);
        Reject(floor, entries[i], cells);
    }
    Reject(floor, floor | PACK_COLLISION(2), cells);
    // Same walkability, different engine behavior. Never repaint sand as rock.
    Reject(WALKABLE | ATLAS_NATURE_SAND_FIRST, floor, cells);
    Reject(WALKABLE | ATLAS_NATURE_SAND_EDGE_NORTH, floor, cells);
    Reject(floor, WALKABLE | ATLAS_NATURE_GRASS_FIRST, cells);
    Reject(WALKABLE | ATLAS_ROCK_CLIFF_FIRST, floor, cells);
    cells[4] |= ATLAS_LAKE;
    Reject(floor, floor, cells);
}

int main(void)
{
    assert(AtlasWorld_SetGeneration(30));
    Orientations();
    PairNotches();
    MaskedNeighborhoods();
    Rejections();
    puts("PASS dry tile rules: orientations, pair notches, floor variants and unsafe repair rejection");
    return 0;
}
