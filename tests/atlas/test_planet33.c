#include "global.h"
#include "atlas_world.h"
#include "atlas_plan.h"
#include <assert.h>
#include <stdio.h>
#include <string.h>

static struct AtlasPlanNode snapshot[ATLAS_PLAN_COUNT];

static unsigned LargestRange(void)
{
    unsigned best = 0;
    bool8 seen[ATLAS_PLAN_COUNT] = {0};
    u16 queue[ATLAS_PLAN_COUNT];
    for (int i = 0; i < ATLAS_PLAN_COUNT; i++)
    {
        if (seen[i] || gAtlasPlan[i].height < 195) continue;
        unsigned end = 1;
        queue[0] = i;
        seen[i] = TRUE;
        for (unsigned at = 0; at < end; at++)
        {
            int n = queue[at], w = ATLAS_PLAN_WIDTH, x = n % w;
            int neighbors[] = {n-w,n+w,n-x+(x+w-1)%w,n-x+(x+1)%w};
            for (int k = 0; k < 4; k++)
            {
                int next = neighbors[k];
                if ((unsigned)next >= ATLAS_PLAN_COUNT || seen[next] || gAtlasPlan[next].height < 195)
                    continue;
                seen[next] = TRUE;
                queue[end++] = next;
            }
        }
        if (end > best) best = end;
    }
    return best;
}

static void Generate(u32 seed, unsigned version, unsigned work)
{
    assert(AtlasWorld_SetGeneration(version));
    assert(AtlasPlan_Begin(seed));
    while (!AtlasPlan_Step(work)) {}
    assert(gAtlasPlanStats.land == 1345);
}

int main(void)
{
    unsigned total[2] = {0}, improved = 0;
    assert(AtlasWorld_SetGeneration(35));
    assert(!AtlasWorld_SetGeneration(ATLAS_GENERATION_VERSION+1));
    for (unsigned i = 0; i < 64; i++)
    {
        u32 seed = i * 2654435761u;
        Generate(seed,32,256);
        unsigned old = LargestRange();
        Generate(seed,33,256);
        unsigned range = LargestRange();
        assert(range);
        total[0] += old;
        total[1] += range;
        improved += range > old;
        if (i >= 8) continue;
        memcpy(snapshot,gAtlasPlan,sizeof(snapshot));
        s32 x,y;
        assert(AtlasTerrain_FindNewGameSpawn(&x,&y));
        assert(!(AtlasTerrain_Tile(x,y) & 0xc00));
        assert(AtlasTerrain_Tile(x,y) == AtlasTerrain_Tile(x-ATLAS_WORLD_WIDTH,y));
        Generate(seed,32,7);
        assert(LargestRange() == old);
        Generate(seed,33,13);
        assert(!memcmp(snapshot,gAtlasPlan,sizeof(snapshot)));
        s32 rx,ry;
        assert(AtlasTerrain_FindNewGameSpawn(&rx,&ry));
        assert(rx == x && ry == y);
    }
    assert(total[1] > total[0] && improved > 32);
    printf("PASS 64 planets, largest cardinal highland totals %u -> %u, improved %u/64, eight spawn and replay checks\n",total[0],total[1],improved);
}
