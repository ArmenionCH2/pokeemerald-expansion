#include "global.h"
#include "atlas_tile_rules.h"
#include <assert.h>
#include <stdio.h>

#define REED_FLAGS 0x3000
#define BLADE (REED_FLAGS | ATLAS_NATURE_MARSH_GRASS)
#define ROOT (REED_FLAGS | ATLAS_MARSH_ROOT)
#define GRASS (REED_FLAGS | ATLAS_NATURE_GRASS_FIRST)

static void Check(u16 entry, const u16 column[3], u16 expected)
{
    u16 replacement = 0xffff;
    assert(AtlasRules_Reed(entry, column, &replacement)
           == (entry == expected ? ATLAS_TILE_OK : ATLAS_BAD_GROUP));
    assert(replacement == expected);
}

static void Reject(u16 entry, const u16 column[3])
{
    u16 replacement = 0xffff;
    unsigned issue = AtlasRules_Reed(entry, column, &replacement);
    assert(issue != ATLAS_TILE_OK && issue != ATLAS_BAD_GROUP);
    assert(replacement == entry);
}

int main(void)
{
    enum { LENGTH = 12 };
    const u16 entries[] = {BLADE, ROOT, GRASS};
    const u16 water = REED_FLAGS | PACK_COLLISION(1) | 558;
    const u16 cliff = REED_FLAGS | PACK_COLLISION(1) | ATLAS_ROCK_CLIFF_FIRST;
    for (unsigned mask = 0; mask < (1u << LENGTH); mask++)
    {
        u16 column[LENGTH + 2];
        column[0] = water;
        column[LENGTH + 1] = cliff;
        for (unsigned i = 1; i <= LENGTH; i++)
            column[i] = (mask & (1u << (i - 1))) ? BLADE : GRASS;

        for (unsigned i = 1; i <= LENGTH; i++)
        {
            if (column[i] != BLADE)
                continue;
            unsigned bit = 1u << (i - 1);
            u16 expected = (mask & (bit << 1)) ? BLADE : (mask & (bit >> 1)) ? ROOT : GRASS;
            for (unsigned j = 0; j < 3; j++)
                Check(entries[j], &column[i - 1], expected);
        }
    }

    const u16 invalidColumns[][3] = {
        {GRASS, ROOT, BLADE},
        {BLADE, GRASS, BLADE},
        {BLADE, water, BLADE},
        {BLADE, ATLAS_NATURE_MARSH_GRASS, GRASS},
        {ROOT, BLADE, BLADE},
        {BLADE, BLADE, ROOT},
        {ATLAS_NATURE_MARSH_GRASS, BLADE, BLADE},
        {BLADE, BLADE, BLADE | PACK_COLLISION(1)},
    };
    for (unsigned i = 0; i < sizeof(invalidColumns) / sizeof(invalidColumns[0]); i++)
        Reject(BLADE, invalidColumns[i]);

    const u16 validColumn[] = {GRASS, BLADE, GRASS};
    for (unsigned i = 0; i < 3; i++)
    {
        Reject(entries[i] | PACK_COLLISION(1), validColumn);
        Reject(entries[i] & ~REED_FLAGS, validColumn);
    }
    Reject(GRASS + 1, validColumn);
    Reject(water, validColumn);
    Reject(cliff, validColumn);
    puts("PASS isolated reeds, mixed columns, long runs and invalid repair inputs");
}
