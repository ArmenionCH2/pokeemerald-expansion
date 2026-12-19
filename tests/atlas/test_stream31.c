#include "global.h"
#include "atlas_geo.h"
#include "atlas_plan.h"
#include "atlas_world.h"
#include "atlas_vegetation.h"
#include "constants/metatile_labels.h"
#include <assert.h>
#include <stdio.h>

enum
{
    MAP_WIDTH = 35,
    MAP_HEIGHT = 34,
    MAP_APRON = 7,
    VIEW_LEFT = 7,
    VIEW_TOP = 5,
    VIEW_WIDTH = 16,
    VIEW_HEIGHT = 12,
    APPROACH = 2 * ATLAS_CHUNK_SIZE,
    REBASES = APPROACH / ATLAS_CHUNK_SIZE,
};

static u16 map[MAP_WIDTH * MAP_HEIGHT];

struct View
{
    s32 x, y;
    u16 tiles[VIEW_HEIGHT][VIEW_WIDTH];
};

struct FeatureCounts
{
    unsigned crowns, tallGrass, banks;
};

static u16 MapTile(s32 x, s32 y, s32 cx, s32 cy)
{
    s32 column = x - cx * ATLAS_CHUNK_SIZE + MAP_APRON;
    s32 row = y - cy * ATLAS_CHUNK_SIZE + MAP_APRON;
    assert(column >= 0 && column < MAP_WIDTH && row >= 0 && row < MAP_HEIGHT);
    return map[row * MAP_WIDTH + column];
}

static void Capture(struct View *view, s32 x, s32 y, s32 cx, s32 cy)
{
    view->x = x - VIEW_LEFT;
    view->y = y - VIEW_TOP;
    for (s32 row = 0; row < VIEW_HEIGHT; row++)
        for (s32 column = 0; column < VIEW_WIDTH; column++)
            view->tiles[row][column] = MapTile(view->x + column, view->y + row, cx, cy);
}

static void Approach(s32 x, s32 y, struct View views[REBASES + 1])
{
    s32 start = x - APPROACH;
    s32 cx = AtlasTerrain_FloorDiv(start, ATLAS_CHUNK_SIZE);
    s32 cy = AtlasTerrain_FloorDiv(y, ATLAS_CHUNK_SIZE);
    s32 localY = y - cy * ATLAS_CHUNK_SIZE;
    unsigned rebases = 0;

    AtlasWater_Reset();
    AtlasStream_Reset();
    assert(AtlasStream_Load(map, cx, cy));
    for (unsigned frame = 0; frame < 80; frame++)
        AtlasStream_Tick(cx, cy, start - cx * ATLAS_CHUNK_SIZE, localY);

    // Only the stream may prepare geography during this approach.
    for (s32 wx = start + 1; wx <= x; wx++)
    {
        assert(AtlasStream_CanStep(4));
        s32 next = AtlasTerrain_FloorDiv(wx, ATLAS_CHUNK_SIZE);
        if (next != cx)
        {
            cx = next;
            assert(AtlasStream_Load(map, cx, cy));
            Capture(&views[rebases++], wx, y, cx, cy);
        }
        for (unsigned frame = 0; frame < 8; frame++)
            AtlasStream_Tick(cx, cy, wx - cx * ATLAS_CHUNK_SIZE, localY);
    }

    assert(rebases == REBASES);
    assert(gAtlasCacheMisses == 1 && gAtlasCacheHits == REBASES && !gAtlasStreamWaits);
    Capture(&views[REBASES], x, y, cx, cy);
}

static bool8 IsFreshwaterBank(s32 x, s32 y, u16 tile)
{
    static const s8 cardinal[4][2] = {{0, -1}, {1, 0}, {0, 1}, {-1, 0}};
    u16 floor, ignored;
    unsigned water = AtlasTiles_Describe(x, y, &floor) & 3;

    if ((water != ATLAS_RIVER && water != ATLAS_LAKE) || tile == floor)
        return FALSE;

    for (unsigned i = 0; i < 4; i++)
        if (!(AtlasTiles_Describe(x + cardinal[i][0], y + cardinal[i][1], &ignored) & 3))
            return TRUE;
    return FALSE;
}

static struct FeatureCounts CheckView(const struct View *view)
{
    struct FeatureCounts features = {0};
    s32 cx = AtlasTerrain_FloorDiv(view->x + VIEW_LEFT, ATLAS_CHUNK_SIZE);
    s32 cy = AtlasTerrain_FloorDiv(view->y + VIEW_TOP, ATLAS_CHUNK_SIZE);
    u16 tiles[VIEW_WIDTH];

    AtlasWater_Reset();
    AtlasStream_Reset();
    assert(AtlasStream_Load(map, cx, cy));
    assert(gAtlasCacheMisses == 1 && !gAtlasCacheHits);

    for (s32 row = 0; row < VIEW_HEIGHT; row++)
    {
        s32 y = view->y + row;
        AtlasTiles_FillRow(tiles, view->x, y, VIEW_WIDTH);
        for (s32 column = 0; column < VIEW_WIDTH; column++)
        {
            s32 x = view->x + column;
            u16 tile = view->tiles[row][column];
            assert(tile == MapTile(x, y, cx, cy));
            assert(tile == tiles[column]);
            assert(tile == AtlasTerrain_Tile(x, y));

            if (AtlasVegetation_IsTree(tile))
            {
                assert((tile & 0x0C00) == 0x0400);
                if (AtlasVegetation_Part(tile) == 0 && column + 2 < VIEW_WIDTH && row + 2 < VIEW_HEIGHT)
                {
                    for (unsigned part = 0; part < 9; part++)
                    {
                        u16 piece = view->tiles[row + part / 3][column + part % 3];
                        assert((piece & 0x0FFF) == (0x0400 | (AtlasVegetation_First(tile) + part)));
                    }
                    features.crowns++;
                }
            }
            if ((tile & 1023) == METATILE_General_TallGrass)
            {
                assert(!(tile & 0x0C00));
                features.tallGrass++;
            }
            if (IsFreshwaterBank(x, y, tile))
            {
                assert((tile & 0x0C00) == 0x0400);
                features.banks++;
            }
        }
    }
    return features;
}

static struct FeatureCounts CheckDestination(u8 type)
{
    struct View views[REBASES + 1];
    unsigned status = 2;

    for (unsigned retry = 0; retry < 3 && status == 2; retry++)
    {
        AtlasGeo_Begin(type);
        for (unsigned step = 0; step < ATLAS_GEO_SEARCH_STEPS && !AtlasGeo_Step(); step++) {}
        status = gAtlasGeoStatus;
    }
    assert(status == 1);

    Approach(gAtlasGeoResult.x, gAtlasGeoResult.y, views);
    for (unsigned i = 0; i < REBASES; i++)
        CheckView(&views[i]);
    return CheckView(&views[REBASES]);
}

int main(void)
{
    assert(AtlasWorld_SetGeneration(31));
    assert(AtlasPlan_Begin(0));
    while (!AtlasPlan_Step(256)) {}

    struct FeatureCounts grove = CheckDestination(ATLAS_GEO_GROVE);
    assert(grove.crowns > 0);
    struct FeatureCounts shore = CheckDestination(ATLAS_GEO_RIVER);
    assert(shore.banks > 0);

    printf("PASS generation 31 seed 0 point, row, cold ring and warm ring after %u rebases per scene: "
           "%u complete crowns, %u tall-grass tiles at the grove and %u freshwater bank tiles\n",
           REBASES, grove.crowns, grove.tallGrass, shore.banks);
}
