#include "global.h"
#include "atlas_world.h"
#include "atlas_geo.h"
#include "atlas_crossing.h"
#include "atlas_plan.h"
#include "atlas_swim.h"
#include <assert.h>
#include <stdio.h>

static void Bank(s32 x, s32 y)
{
    assert(y > -ATLAS_WORLD_HALF_HEIGHT && y < ATLAS_WORLD_HALF_HEIGHT - 1);
    for (int dy = -1; dy <= 1; dy++)
        for (int dx = -1; dx <= 1; dx++)
        {
            struct AtlasCell c;
            AtlasTerrain_Sample(x+dx, y+dy, &c);
            assert(!c.waterform && !(AtlasTerrain_Tile(x+dx, y+dy) & 0xc00));
        }
}

static unsigned Search(u8 type)
{
    AtlasGeo_Begin(type);
    unsigned steps = 0;
    while (!AtlasGeo_Step()) assert(++steps < ATLAS_GEO_SEARCH_STEPS);
    assert(gAtlasGeoStatus == 1 || gAtlasGeoStatus == 2);
    if (gAtlasGeoStatus == 2) return 0;
    assert(gAtlasGeoResult.type == type);
    return steps + 1;
}

static unsigned Crossing(unsigned seed, u8 type)
{
    unsigned steps = Search(type);
    if (!steps) return 0;
    s32 x = gAtlasGeoResult.x, y = gAtlasGeoResult.y;
    assert(x >= 0 && x < ATLAS_WORLD_WIDTH);
    Bank(x, y);

    // From the east or south clearing, step over the near bank, then
    // independently find the far bank without using the reported distance.
    int dx = type == ATLAS_GEO_SWIM ? -1 : 0;
    int dy = type == ATLAS_GEO_SWIM_NS ? -1 : 0;
    int distance = 2;
    while (AtlasSwim_Water(AtlasTerrain_Tile(x + dx*distance, y + dy*distance)))
    {
        struct AtlasCell c;
        AtlasTerrain_Sample(x + dx*distance, y + dy*distance, &c);
        assert(c.waterform == ATLAS_RIVER);
        assert(++distance <= 193);
    }
    distance++; // one dry step from the edge to the far clearing
    assert(distance >= 2 * ATLAS_CHUNK_SIZE);
    assert(gAtlasGeoResult.distance == distance);
    for (int d = 0; d <= distance; d++)
    {
        int wx = (x + dx*d + ATLAS_WORLD_WIDTH) % ATLAS_WORLD_WIDTH;
        assert(AtlasCrossing_Progress(&gAtlasGeoResult, wx, y + dy*d) == d);
        assert(AtlasCrossing_Progress(&gAtlasGeoResult, wx + dy, y + dy*d + dx) == -1);
    }
    Bank(x + dx*distance, y + dy*distance);
    printf("PASS %s river %u: %d water tiles, %u search steps at %d,%d\n",
           dx ? "EW" : "NS", seed, distance - 3, steps, x, y);
    return 1;
}

int main(void)
{
    assert(AtlasWorld_SetGeneration(32));
    assert(ATLAS_GEO_SWIM == 50 && ATLAS_GEO_SWIM_NS == 51);
    struct AtlasGeoResult seam = {.type = ATLAS_GEO_SWIM, .x = 2, .y = -90, .distance = 42};
    assert(AtlasCrossing_Progress(&seam, ATLAS_WORLD_WIDTH - 40, -90) == 42);
    assert(AtlasCrossing_Progress(&seam, ATLAS_WORLD_WIDTH - 41, -90) == -1);
    assert(AtlasCrossing_Progress(&seam, 3, -90) == -1);
    unsigned vertical = 0;
    for (unsigned i = 0; i < 16; i++)
    {
        assert(AtlasPlan_Begin(i * 2654435761u));
        while (!AtlasPlan_Step(256)) {}
        assert(Crossing(i, ATLAS_GEO_SWIM));
        vertical += Crossing(i, ATLAS_GEO_SWIM_NS);
    }
    assert(vertical >= 13);
    printf("PASS crossing destinations: 16/16 EW, %u/16 NS\n", vertical);
    assert(Search(ATLAS_GEO_LAND));
    assert(!gAtlasGeoResult.distance);
}
