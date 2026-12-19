#include "global.h"
#include "atlas_tile_rules.h"
#include <assert.h>
#include <stdio.h>

#define WALKABLE PACK_ELEVATION(3)
#define BLOCKED (WALKABLE | PACK_COLLISION(1))

static const unsigned footprint[] = {6, 7, 8, 11, 12, 13, 16, 17, 18};

static void Fill(u16 entries[9], u16 floors[9], u16 halo[25], unsigned first, u16 semantic)
{
    for (unsigned i = 0; i < 25; i++) halo[i] = semantic;
    for (unsigned i = 0; i < 9; i++)
    {
        floors[i] = WALKABLE | (first + i);
        entries[i] = BLOCKED | (first + i);
    }
}

static void Check(const u16 entries[9], const u16 floors[9], const u16 halo[25],
                  unsigned expectedIssue)
{
    u16 replacement[9] = {0};
    assert(AtlasRules_Crown(entries, floors, halo, replacement) == expectedIssue);
    for (unsigned i = 0; i < 9; i++)
        assert(replacement[i] == (floors[i] | PACK_COLLISION(1)));
}

static void Reject(const u16 entries[9], const u16 floors[9], const u16 halo[25])
{
    u16 replacement[9] = {0};
    unsigned issue = AtlasRules_Crown(entries, floors, halo, replacement);
    assert(issue != ATLAS_TILE_OK && issue != ATLAS_BAD_GROUP);
    for (unsigned i = 0; i < 9; i++)
        assert(replacement[i] == entries[i]);
}

static void Repairs(unsigned first, unsigned other, u16 semantic)
{
    u16 entries[9], floors[9], halo[25];
    Fill(entries, floors, halo, first, semantic);
    halo[footprint[0]] -= 1 << 8;
    halo[footprint[8]] += 1 << 8;
    Check(entries, floors, halo, ATLAS_TILE_OK);
    for (unsigned i = 0; i < 9; i++)
    {
        // Misorient each location while keeping its original family.
        u16 correct = entries[i];
        entries[i] = BLOCKED | (first + (i + 1) % 9);
        Check(entries, floors, halo, ATLAS_BAD_GROUP);
        entries[i] = correct;
    }
    for (unsigned i = 0; i < 9; i++)
    {
        entries[i] = BLOCKED | (other + 8 - i);
        Check(entries, floors, halo, ATLAS_BAD_GROUP);
    }
}

static void UnsafeEntriesAndProposals(void)
{
    u16 entries[9], floors[9], halo[25];
    Fill(entries, floors, halo, ATLAS_NATURE_TREE_FIRST, 140 << 8);
    entries[0] = BLOCKED | ATLAS_ALT_TREE_FIRST;
    for (unsigned i = 1; i < 9; i++)
    {
        u16 correct = entries[i];
        entries[i] = BLOCKED | ATLAS_NATURE_GRASS_FIRST;
        Reject(entries, floors, halo);
        entries[i] = correct & ~PACK_COLLISION(1);
        Reject(entries, floors, halo);
        entries[i] = correct | PACK_COLLISION(2);
        Reject(entries, floors, halo);
        entries[i] = correct;

        u16 proposal = floors[i];
        floors[i] = WALKABLE | (ATLAS_ALT_TREE_FIRST + i);
        Reject(entries, floors, halo);
        floors[i] = proposal | PACK_COLLISION(1);
        Reject(entries, floors, halo);
        floors[i] = proposal;
    }
}

static void UnsafeGeometry(void)
{
    u16 entries[9], floors[9], halo[25];
    const u16 hill = (150 << 8) | 0x10;
    Fill(entries, floors, halo, ATLAS_ALT_TREE_FIRST, hill);
    entries[0] = BLOCKED | ATLAS_NATURE_TREE_FIRST;
    for (unsigned i = 0; i < 25; i++)
    {
        halo[i] = hill & ~0x10;
        Reject(entries, floors, halo);
        halo[i] = hill | ATLAS_RIVER;
        Reject(entries, floors, halo);
        halo[i] = (165 << 8) | 0x10;
        Reject(entries, floors, halo);
        halo[i] = hill;
    }

    const u16 flat = 140 << 8;
    Fill(entries, floors, halo, ATLAS_ALT_TREE_FIRST, flat);
    entries[0] = BLOCKED | ATLAS_NATURE_TREE_FIRST;
    for (unsigned i = 0; i < 9; i++)
    {
        unsigned position = footprint[i];
        halo[position] = flat | ATLAS_LAKE;
        Reject(entries, floors, halo);
        halo[position] = flat + (3 << 8);
        Reject(entries, floors, halo);
        halo[position] = flat;
    }
}

int main(void)
{
    assert(AtlasWorld_SetGeneration(30));
    Repairs(ATLAS_NATURE_TREE_FIRST, ATLAS_ALT_TREE_FIRST, 140 << 8);
    Repairs(ATLAS_ALT_TREE_FIRST, ATLAS_NATURE_TREE_FIRST, (150 << 8) | 0x10);
    UnsafeEntriesAndProposals();
    UnsafeGeometry();
    puts("PASS crown repair: both families, flat and hill geometry, atomic refusal");
    return 0;
}
