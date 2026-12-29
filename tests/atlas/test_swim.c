#include "global.h"
#include "atlas_plan.h"
#include "atlas_world.h"
#include "atlas_swim.h"
#include <assert.h>
#include <stdio.h>
#include <string.h>

static u16 map[35*34];

int main(void)
{
    // Includes the last odd/even unit: an easy or hard kick must never wrap.
    for (unsigned air = 0; air <= ATLAS_DIVE_BREATH; ++air)
    {
        assert(AtlasSwim_BreathAfterKick(air, FALSE) == (air ? air - 1 : 0));
        assert(AtlasSwim_BreathAfterKick(air, TRUE) == (air > 1 ? air - 2 : 0));
    }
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
    assert(AtlasStream_Depth(map,mx-6,my)==1);
    assert(!AtlasStream_Diveable(map,mx-6,my));
    assert(!AtlasStream_Depth(map+1,mx-6,my));
    assert(!AtlasStream_Swimmable(map+1,mx-6,my));
    assert(!AtlasStream_Swimmable(map,-1,my));
    assert(!AtlasStream_Swimmable(map,mx,34));
    u16 *bank = &map[my*35 + mx-6], original = *bank;
    *bank = 0x3401;
    assert(!AtlasStream_Swimmable(map,mx-6,my));
    assert(!AtlasStream_Depth(map,mx-6,my));
    u16 bed[8], repeat[8];
    assert(!AtlasStream_Bed(map,mx-6,my,bed));
    *bank = original;
    AtlasStream_Reset();
    assert(!AtlasStream_Swimmable(map,mx-6,my));
    assert(!AtlasStream_Diveable(map,mx-6,my));
    assert(AtlasWorld_SetGeneration(34));
    assert(AtlasPlan_Begin(3833228140u));
    while (!AtlasPlan_Step(256)) {}
    const int sites[][3]={{29217219,-4681557,ATLAS_RIVER},{6731316,260424,ATLAS_LAKE},{52143,-9949457,ATLAS_SEA}};
    for (unsigned i=0;i<3;i++)
    {
        int bx=AtlasTerrain_FloorDiv(sites[i][0],20), by=AtlasTerrain_FloorDiv(sites[i][1],20);
        assert(AtlasStream_Load(map,bx,by));
        unsigned deepest=0;
        for (int j=7;j<27;j++)
        for (int k=7;k<27;k++)
        {
            u16 entry=map[j*35+k];
            assert(AtlasStream_Bed(map,k,j,bed));
            assert(AtlasStream_Bed(map,k,j,repeat));
            assert(!memcmp(bed,repeat,sizeof(bed)) && map[j*35+k]==entry);
            for (unsigned q=0;q<4;q++)
            {
                assert((bed[q]>>12)==4);
                if (!AtlasSwim_Water(entry)) assert(!bed[q+4]);
            }
            unsigned depth=AtlasStream_Depth(map,k,j);
            assert(AtlasStream_Diveable(map,k,j)==(depth>=3));
            if (!depth) continue;
            struct AtlasCell cell;
            AtlasTerrain_Sample(20*bx+k-7,20*by+j-7,&cell);
            assert(cell.waterform!=ATLAS_DRY);
            if (cell.waterform==sites[i][2] && depth>deepest) deepest=depth;
        }
        assert(deepest>=3);
        printf("Dive waterform %d, maximum %u m\n",sites[i][2],deepest);
    }
    puts("PASS swimming water masks, hazards, bank collision, stale and reset bindings");
}
