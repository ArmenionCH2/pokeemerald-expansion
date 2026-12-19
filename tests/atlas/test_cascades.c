#include "global.h"
#include "atlas_world.h"
#include "atlas_plan.h"
#include "atlas_geo.h"
#include "atlas_tiles.h"
#include <assert.h>
#include <stdio.h>
#include <string.h>

static struct AtlasPlanNode original[ATLAS_PLAN_COUNT];
static u16 map[1190];

static void Generate(u32 seed, u16 generation)
{
    assert(AtlasWorld_SetGeneration(generation));
    assert(AtlasPlan_Begin(seed));
    while (!AtlasPlan_Step(256)) {}
}

static void Inspect(u8 type, u8 status)
{
    AtlasGeo_Begin(type);
    while (!AtlasGeo_Step()) {}
    assert(gAtlasGeoStatus == status);
}

static void CheckView(bool8 falls)
{
    Inspect(falls ? ATLAS_GEO_WATERFALL : ATLAS_GEO_RAPIDS, 1);
    s32 x = gAtlasGeoResult.x, y = gAtlasGeoResult.y;
    s32 cx = AtlasTerrain_FloorDiv(x, 20), cy = AtlasTerrain_FloorDiv(y, 20);
    AtlasStream_Reset();
    assert(AtlasStream_Load(map, cx, cy));
    for (int dy = -2; dy <= 2; dy++)
    {
        for (int dx = -6; dx <= 6; dx++)
        {
            u16 tile = AtlasTerrain_Tile(x + dx, y + dy);
            assert(tile == map[(y - cy * 20 + dy + 7) * 35 + x - cx * 20 + dx + 7]);
            if (dx >= -1 && dx <= 1 && dy >= -1 && dy <= 1)
                assert(!(tile & 0xc00));
        }
    }
    u16 expected = falls ? ATLAS_FALL_FIRST + 1 : ATLAS_RAPID_TILE;
    x += (AtlasTerrain_Tile(x + 6, y) & 1023) == expected ? 6 : -6;
    struct AtlasCell cells[3];
    for (int i = 0; i < 3; i++)
    {
        AtlasTerrain_Sample(x, y + i - 1, &cells[i]);
        u16 tile = AtlasTerrain_Tile(x, y + i - 1);
        assert(cells[i].waterform == ATLAS_RIVER && (tile & 0xc00));
        if (falls || i == 1)
        {
            assert((tile & 1023) == expected + i - 1);
            assert(cells[i].landform == (falls ? ATLAS_FALL_LIP + i : ATLAS_RAPID));
        }
    }
    assert(cells[0].elevation == cells[1].elevation + 1);
    assert(cells[1].elevation == cells[2].elevation + falls);
}

static void CheckBanks(void)
{
    static const u8 neighbors[] = {1,5,7,3,2,8,6,0};
    static const u8 masks[] = {0x37,0xCD,0x77,0xED,0x3F,0xCF};
    for (unsigned material = 0; material < 4; material++)
    {
        for (unsigned side = 0; side < sizeof(masks); side++)
        {
            u16 cells[9] = {0};
            cells[4] = ATLAS_RIVER;
            for (unsigned i = 0; i < 8; i++)
                cells[neighbors[i]] = masks[side] & (1u << i) ? ATLAS_RIVER : material << 2;
            for (unsigned row = 0; row < 3; row++)
            {
                u16 tile = AtlasTiles_Render(ATLAS_FALL_FIRST + row, cells);
                assert(tile & 0xc00);
                if (side < 4 || !material)
                {
                    unsigned group = side < 4 ? material * 2 + side % 2 : 8 + side % 2;
                    assert((tile & 1023) == ATLAS_RAPID_TILE + 1 + group * 3 + row);
                }
                else
                    assert((tile & 1023) == AtlasTiles_Water(masks[side], material, ATLAS_RIVER));
            }
        }
    }
}

int main(void)
{
    Generate(0, 27);
    Inspect(ATLAS_GEO_WATERFALL, 3);
    Inspect(ATLAS_GEO_RAPIDS, 3);
    for (unsigned i = 0; i < ATLAS_PLAN_COUNT; i++)
        assert(!AtlasWater_Drop(i));
    memcpy(original, gAtlasPlan, sizeof(original));
    Generate(0, 28);
    assert(!memcmp(original, gAtlasPlan, sizeof(original)));
    CheckBanks();
    CheckView(TRUE);
    CheckView(FALSE);
    Generate(7, 28);
    Inspect(ATLAS_GEO_WATERFALL, 2);
    CheckView(FALSE);
    puts("PASS cascade profiles, dry landings, streamed tiles, absent falls and legacy generation");
}
