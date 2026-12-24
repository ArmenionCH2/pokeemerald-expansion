/* The pure dry cross-section contract, independent of generation/sampling.
 * The natural site test separately qualifies accepted water geometry,
 * actual terrain, ownership, final collision and streaming. */
#include "global.h"
#include "atlas_waterfall_profile.h"
#include <assert.h>
#include <stdio.h>

static unsigned Check(const struct AtlasSmallFall *fall)
{
    unsigned count = 0;
    int left = -fall->width / 2, right = left + fall->width - 1;
    for (int row = -4; row <= fall->rows + 3; row++)
    {
        unsigned west = 0, east = 0;
        for (int dx = -12; dx <= 12; dx++)
        {
            s32 x = fall->x + dx, y = fall->y + row;
            u8 height = 0x5a, copied = 0x5a;
            u8 role = AtlasSmallFall_Bank(fall, x, y, &height);
            assert(role == AtlasSmallFall_Bank(fall, x + ATLAS_WORLD_WIDTH, y, &copied));
            assert(copied == height);
            assert(role == AtlasSmallFall_Bank(fall, x - ATLAS_WORLD_WIDTH, y, &copied));
            assert(copied == height);
            if (dx >= left && dx <= right)
                assert(!role); // Never occupies the continuous wet throat.
            if (row < -3 || row >= fall->rows + 3 || dx < left - 8 || dx > right + 8)
                assert(!role); // Bounded, no hidden landscape-scale wall.
            if (!role)
                assert(height == 0x5a);
            else if (role == ATLAS_HYDRAULIC_WALL)
            {
                assert(row >= 0 && row < fall->rows);
                assert(height == (fall->top == 255 ? 255 : fall->top + 1));
                if (dx < left) west++;
                else east++;
                if (row > 0)
                    assert(AtlasSmallFall_Bank(fall, x, y - 1, &copied) == ATLAS_HYDRAULIC_WALL);
                // Every wall cell has an unbroken cardinal run to water.
                if (dx < left - 1)
                    assert(AtlasSmallFall_Bank(fall, x + 1, y, &copied) == ATLAS_HYDRAULIC_WALL);
                if (dx > right + 1)
                    assert(AtlasSmallFall_Bank(fall, x - 1, y, &copied) == ATLAS_HYDRAULIC_WALL);
            }
            else
            {
                assert(role == ATLAS_HYDRAULIC_SHOULDER);
                unsigned expected = row < 0 ? fall->top + 1
                    : row >= fall->rows ? fall->bottom + 1 : fall->top + 1 - row;
                assert(height == (expected > 255 ? 255 : expected));
            }
            count++;
        }
        if (row >= 0 && row < fall->rows)
        {
            assert(west >= 2 && west <= 5 && east >= 2 && east <= 5);
            assert(west + east == (unsigned)(row < 2 ? 2 * (4 - row) + 1 : 5));
        }
        else assert(!west && !east);
    }
    /* On each bank, three level dry cells stand beside the first three
     * receiving-pool rows. The natural terrain tests must check actual
     * absence of competing wet owners and vegetation/art obstructions. */
    for (int dy = 0; dy < 3; dy++)
        for (int dist = 1; dist <= 3; dist++)
        {
            u8 height;
            s32 y = fall->y + fall->rows + dy;
            assert(AtlasSmallFall_Bank(fall, fall->x + left - dist, y, &height) == ATLAS_HYDRAULIC_SHOULDER);
            assert(height == fall->bottom + 1);
            assert(AtlasSmallFall_Bank(fall, fall->x + right + dist, y, &height) == ATLAS_HYDRAULIC_SHOULDER);
            assert(height == fall->bottom + 1);
            count += 2;
        }
    /* The last falling row has a reachable side shoulder beyond just
     * two solid wall cells on the narrow side. */
    u8 height;
    s32 y = fall->y + fall->rows - 1;
    assert(AtlasSmallFall_Bank(fall, fall->x + left - 3, y, &height) == ATLAS_HYDRAULIC_SHOULDER
        || AtlasSmallFall_Bank(fall, fall->x + right + 3, y, &height) == ATLAS_HYDRAULIC_SHOULDER);
    return count;
}

int main(void)
{
    static const s32 places[] = {0, 1, 4095, 4096, ATLAS_WORLD_WIDTH - 2, ATLAS_WORLD_WIDTH - 1};
    unsigned checked = 0;
    for (unsigned i = 0; i < sizeof(places)/sizeof(places[0]); i++)
        for (int width = 2; width <= 5; width++)
            for (int rows = 3; rows <= 4; rows++)
                for (int top = 128; top <= 255; top++)
                {
                    struct AtlasSmallFall f = {places[i], -12345, width, rows, top, top - rows + 1};
                    checked += Check(&f);
                }
    struct AtlasSmallFall malformed = {0, 0, 0, 3, 140, 138};
    u8 height = 0x5a;
    assert(!AtlasSmallFall_Bank(&malformed, -4, 0, &height));
    malformed.width = 3; malformed.bottom = 139;
    assert(!AtlasSmallFall_Bank(&malformed, -4, 0, &height));
    assert(height == 0x5a);
    printf("PASS %u bounded dry cross-section cells, seam copies, attached narrowing cliffs and two flat lower shelves\n", checked);
    return 0;
}
