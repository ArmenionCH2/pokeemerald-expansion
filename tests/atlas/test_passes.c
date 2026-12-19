#include "global.h"
#include "atlas_world.h"
#include "atlas_plan.h"
#include "atlas_geo.h"
#include "atlas_tiles.h"
#include <assert.h>
#include <stdio.h>

static u16 map[1190];

static void Generate(u32 seed, u16 version)
{
    assert(AtlasWorld_SetGeneration(version));
    assert(AtlasPlan_Begin(seed));
    while (!AtlasPlan_Step(256)) {}
}

int main(void)
{
    unsigned directions = 0;
    for (u32 seed = 0; seed < 64; seed++)
    {
        Generate(seed, 29);
        s32 edgeX, edgeY;
        AtlasMountain_PassAxis(ATLAS_WORLD_WIDTH - 1, -1, &edgeX, &edgeY);
        assert(edgeX + 20 < ATLAS_WORLD_WIDTH && edgeY + 20 < 0);
        AtlasGeo_Begin(ATLAS_GEO_PASS);
        while (!AtlasGeo_Step()) {}
        assert(gAtlasGeoStatus == 1);
        s32 x = gAtlasGeoResult.x, y = gAtlasGeoResult.y, ax, ay;
        s32 dx = AtlasMountain_PassAxis(x, y, &ax, &ay), dy = 1 - dx;
        directions |= 1 << dx;
        s32 cx = AtlasTerrain_FloorDiv(x, 20), cy = AtlasTerrain_FloorDiv(y, 20);
        AtlasStream_Reset();
        assert(AtlasStream_Load(map, cx, cy));
        unsigned walls = 0;
        for (s32 i = -4; i <= 4; i++)
        {
            for (s32 j = -2; j <= 2; j++)
            {
                s32 px = x + i * dx + j * dy, py = y + i * dy + j * dx;
                u16 tile = AtlasTerrain_Tile(px, py);
                assert(tile == map[(py - cy * 20 + 7) * 35 + px - cx * 20 + 7]);
                if (j >= -1 && j <= 1)
                    assert(!(tile & 0xC00));
                else if ((tile & 0xC00) && AtlasTiles_IsCliff(tile & 1023))
                    walls |= j < 0 ? 1 : 2;
            }
        }
        assert(walls == 3);
        Generate(seed, 28);
        AtlasGeo_Begin(ATLAS_GEO_PASS);
        assert(AtlasGeo_Step() == 3);
        unsigned blocked = 0;
        for (s32 i = -4; i <= 4; i++)
        {
            u16 tile = AtlasTerrain_Tile(x + i * dx, y + i * dy);
            if ((tile & 0xC00) && AtlasTiles_IsCliff(tile & 1023)) blocked++;
        }
        printf("seed %u axis %d steps blocked before %u\n", seed, dx, blocked);
        fflush(stdout);
        assert(blocked);
    }
    assert(directions == 3);
    puts("PASS 64 open mountain crossings, cliff flanks, streamed collision and generation 28 barriers");
}
