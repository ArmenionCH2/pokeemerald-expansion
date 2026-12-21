#include "global.h"
#include "atlas_world.h"
#include "atlas_geo.h"
#include "atlas_plan.h"
#include "atlas_ford.h"
#include "atlas_swim.h"
#include <assert.h>
#include <stdio.h>

static u16 map[35*34];

static void Landing(s32 x, s32 y)
{
    for (int dy = -1; dy <= 1; dy++)
        for (int dx = -1; dx <= 1; dx++)
            assert(!(AtlasTerrain_Tile(x+dx, y+dy) & 0xc00));
}

int main(void)
{
    setbuf(stdout, NULL);
    assert(AtlasWorld_SetGeneration(31));
    AtlasGeo_Begin(ATLAS_GEO_FORD);
    assert(AtlasGeo_Step() == 3);
    unsigned found = 0;
    for (unsigned i = 0; i < 16; i++)
    {
        assert(AtlasWorld_SetGeneration(32));
        assert(AtlasPlan_Begin(i*2654435761u));
        while (!AtlasPlan_Step(256)) {}
        AtlasGeo_Begin(ATLAS_GEO_FORD);
        unsigned steps = 0;
        while (!AtlasGeo_Step()) assert(++steps < ATLAS_GEO_SEARCH_STEPS);
        if (gAtlasGeoStatus == 2) continue;
        assert(gAtlasGeoStatus == 1);
        int d = gAtlasGeoResult.distance;
        s32 x = gAtlasGeoResult.x, y = gAtlasGeoResult.y;
        assert(d >= 4 && d <= 10 && AtlasFord_Row(y) == y);
        Landing(x,y);
        Landing(x-d,y);
        printf("Seed %u: %d stones at %d,%d after %u steps\n",i,d-3,x,y,steps);
        for (int j = 0; j <= d; j++)
        {
            s32 wx = x-j;
            bool8 stone = j >= 2 && j <= d-2;
            assert(AtlasFord_At(wx,y) == stone);
            assert(AtlasFord_At(wx-ATLAS_WORLD_WIDTH,y) == stone);
            assert(!AtlasFord_At(wx,y+1));
            s32 cx = AtlasTerrain_FloorDiv(wx,20), cy = AtlasTerrain_FloorDiv(y,20);
            int mx = wx - cx*20 + 7, my = y - cy*20 + 7;
            AtlasStream_Reset();
            assert(AtlasStream_Load(map,cx,cy));
            u16 words[4];
            assert(AtlasStream_Ford(map,mx,my,words) == stone);
            if (stone) assert(!AtlasStream_Depth(map,mx,my) && !AtlasStream_Diveable(map,mx,my));
            assert(!AtlasStream_Ford(map+1,mx,my,words));
            if (!stone) continue;
            assert(map[my*35+mx] & 0xc00);
            assert(words[0] == gAtlasFordWords[0] || words[0] == gAtlasFordWords[4]);
            map[my*35+mx] = 0x3401;
            assert(!AtlasStream_Ford(map,mx,my,words));
        }
        assert(AtlasWorld_SetGeneration(31));
        assert(!AtlasFord_At(x-2,y));
        found++;
    }
    printf("Ford searches %u/16\n",found);
    assert(found >= 14);
}
