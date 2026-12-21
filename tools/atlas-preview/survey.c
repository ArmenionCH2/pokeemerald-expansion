#include "global.h"
#include "atlas_world.h"
#include "atlas_plan.h"
#include <errno.h>
#include <stdint.h>
#include <stdio.h>
#include <string.h>
#include <stdlib.h>

static bool8 Parse(const char *arg, u32 min, u32 max, u32 *out)
{
    char *end;
    if (*arg < '0' || *arg > '9') return FALSE;
    errno = 0;
    unsigned long n = strtoul(arg, &end, 10);
    if (errno || *end || n < min || n > max) return FALSE;
    *out = (u32)n;
    return TRUE;
}

// Round the center of each equal-width bin down to a world tile.
static s32 Center(u32 i, u32 count, u32 span)
{
    return (s32)(((2ULL * i + 1) * span) / (2ULL * count));
}

int main(int argc, char **argv)
{
    u32 seed, width, height, generation = 34;
    bool8 plan = argc == 6 && !strcmp(argv[5], "--plan");
    if ((argc != 4 && argc != 5 && !plan) || (argc >= 5 && !Parse(argv[4], 32, 34, &generation))
        || !Parse(argv[1], 0, UINT32_MAX, &seed)
        || !Parse(argv[2], 1, ATLAS_WORLD_WIDTH, &width)
        || !Parse(argv[3], 1, 2 * ATLAS_WORLD_HALF_HEIGHT, &height))
    {
        fputs("Usage: survey seed width height [generation [--plan]] (decimal, within Atlas bounds)\n", stderr);
        return EXIT_FAILURE;
    }
    if (!AtlasWorld_SetGeneration(generation) || !AtlasPlan_Begin(seed))
    {
        fputs("Could not start Atlas planning\n", stderr);
        return EXIT_FAILURE;
    }
    while (!AtlasPlan_Step(256)) {}

    if (plan)
    {
        if (width != ATLAS_PLAN_WIDTH || height != ATLAS_PLAN_HEIGHT) return EXIT_FAILURE;
        puts("node,height,rain,humidity,runoff,parent,basin");
        for (unsigned i = 0; i < ATLAS_PLAN_COUNT; i++)
        {
            const struct AtlasPlanNode *n = &gAtlasPlan[i];
            if (printf("%u,%u,%u,%u,%u,%u,%u\n",i,n->height,n->rain,n->humidity,
                       n->runoff,n->parent,n->basin) < 0) return EXIT_FAILURE;
        }
        return fflush(stdout) == 0 ? EXIT_SUCCESS : EXIT_FAILURE;
    }

    puts("x,y,biome,water,elevation,temperature,moisture,landform");
    for (u32 row = 0; row < height; row++)
    {
        s32 y = Center(row, height, 2 * ATLAS_WORLD_HALF_HEIGHT) - ATLAS_WORLD_HALF_HEIGHT;
        for (u32 col = 0; col < width; col++)
        {
            s32 x = Center(col, width, ATLAS_WORLD_WIDTH);
            struct AtlasCell cell;
            AtlasTerrain_Sample(x, y, &cell);
            if (printf("%ld,%ld,%d,%d,%d,%d,%d,%d\n", (long)x, (long)y,
                       cell.biome, cell.waterform, cell.elevation, cell.temperature,
                       cell.moisture, cell.landform) < 0) return EXIT_FAILURE;
        }
    }
    return fflush(stdout) == 0 ? EXIT_SUCCESS : EXIT_FAILURE;
}
