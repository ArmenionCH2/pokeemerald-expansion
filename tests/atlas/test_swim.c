#include "global.h"
#include "atlas_plan.h"
#include "atlas_world.h"
#include "atlas_swim.h"
#include <assert.h>
#include <stdio.h>

static u16 map[35*34];

int main(void)
{
    for (unsigned water = ATLAS_SEA; water <= ATLAS_LAKE; water++)
        for (unsigned bank = 0; bank < 4; bank++)
            for (unsigned mask = 0; mask < 256; mask++)
                assert(AtlasSwim_Water(AtlasTiles_Water(mask, bank, water) | 0x3400));
    for (int id = ATLAS_FALL_FIRST; id < ATLAS_SNOW_SAND_EDGE_FIRST; id++)
        assert(!AtlasSwim_Water(id));
    assert(!AtlasSwim_Water(ATLAS_ICE_LAKE) && !AtlasSwim_Water(ATLAS_ICE_SEA));
    assert(!AtlasSwim_Water(0x3401) && !AtlasSwim_Water(ATLAS_NATURE_SAND_EDGE_NORTH));
    assert(AtlasWorld_SetGeneration(32));
    assert(AtlasPlan_Begin(4138067915u));
    while (!AtlasPlan_Step(256)) {}
    s32 x, y;
    assert(AtlasTerrain_FindNewGameSpawn(&x, &y));
    s32 cx = AtlasTerrain_FloorDiv(x,20), cy = AtlasTerrain_FloorDiv(y,20);
    assert(AtlasStream_Load(map, cx, cy));
    int mx = x - 20*cx + 7, my = y - 20*cy + 7;
    for (int dx = -7; dx <= 0; dx++)
    {
        u16 entry = map[my*35 + mx + dx];
        assert(entry == AtlasTerrain_Tile(x+dx, y));
        assert(AtlasStream_Swimmable(map, mx+dx, my) == (dx <= -6));
        assert(!!(entry & 0xc00) == (dx <= -6));
    }
    assert(!AtlasStream_Swimmable(map+1,mx-6,my));
    assert(!AtlasStream_Swimmable(map,-1,my));
    assert(!AtlasStream_Swimmable(map,mx,34));
    u16 *bank = &map[my*35 + mx-6], original = *bank;
    *bank = 0x3401;
    assert(!AtlasStream_Swimmable(map,mx-6,my));
    *bank = original;
    AtlasStream_Reset();
    assert(!AtlasStream_Swimmable(map,mx-6,my));
    puts("PASS swimming water masks, hazards, bank collision, stale and reset bindings");
}
