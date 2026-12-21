#include "global.h"
#include "atlas_plan.h"
#include "atlas_world.h"
#include <assert.h>
#include <stdio.h>

static struct AtlasPlanNode saved[ATLAS_PLAN_COUNT];
static u8 heights[ATLAS_PLAN_COUNT];

static void Check(u32 seed, unsigned generation)
{
    u32 incoming[ATLAS_PLAN_COUNT] = {0};
    unsigned more = 0, less = 0;
    assert(AtlasWorld_SetGeneration(generation));
    assert(AtlasPlan_Begin(seed));
    while (!AtlasPlan_Step(256)) {}
    for (unsigned i = 0; i < ATLAS_PLAN_COUNT; i++)
    {
        const struct AtlasPlanNode *n = &gAtlasPlan[i];
        heights[i] = n->height;
        assert(n->parent < ATLAS_PLAN_COUNT);
        if (n->height < ATLAS_PLAN_SEA)
        {
            assert(n->parent == i);
            continue;
        }
        incoming[n->parent] += n->runoff;
        unsigned j = i;
        for (unsigned steps = 0; gAtlasPlan[j].height >= ATLAS_PLAN_SEA; steps++)
        {
            assert(steps < ATLAS_PLAN_COUNT);
            unsigned p = gAtlasPlan[j].parent;
            assert(p < ATLAS_PLAN_COUNT && gAtlasPlan[p].water <= gAtlasPlan[j].water);
            j = p;
        }
    }

    // Budget each junction independently, including the discharge into sea.
    for (unsigned i = 0; i < ATLAS_PLAN_COUNT; i++)
    {
        const struct AtlasPlanNode *n = &gAtlasPlan[i];
        int local = 0;
        if (n->height >= ATLAS_PLAN_SEA)
        {
            int row = i / ATLAS_PLAN_WIDTH;
            int warmth = row < 24 ? row : 47 - row;
            int loss = generation == 32 ? 60 :
                42 + warmth / 2 + (255 - n->humidity) / 8 - (n->height - ATLAS_PLAN_SEA) / 8;
            local = n->rain > loss ? n->rain - loss : 1;
            int old = n->rain > 60 ? n->rain - 60 : 1;
            more += local > old;
            less += local < old;
        }
        u32 total = incoming[i] + local;
        assert(n->runoff == (total > 65535 ? 65535 : total));
    }
    if (generation == 33) assert(more && less);
    memcpy(saved,gAtlasPlan,sizeof(saved));
    assert(AtlasPlan_Begin(seed));
    assert(AtlasPlan_ImportHeights(heights));
    while (!AtlasPlan_Step(7)) {}
    assert(!memcmp(saved,gAtlasPlan,sizeof(saved)));
    printf("PASS g%u seed %u watershed budgets and recipe replay, %u wetter and %u drier sources\n",
           generation,seed,more,less);
}

int main(void)
{
    Check(0,32);
    Check(0,33);
    Check(1,33);
    Check(0xFFFFFFFFu,33);
    return 0;
}
