#include "global.h"
#include "atlas_world.h"
#include "atlas_plan.h"
#include "atlas_tiles.h"
#include "constants/metatile_labels.h"
#include <assert.h>
#include <stdio.h>

enum { SIDE = 258 };
static u8 grass[SIDE][SIDE];

struct Cover { unsigned total, isolated, horizontal, vertical, changes; };

static struct Cover Measure(unsigned generation)
{
    const struct AtlasCell cell = {.biome=ATLAS_GRASSLAND, .temperature=135,
        .moisture=110, .valley=255, .elevation=145};
    struct Cover stats = {0};
    assert(AtlasWorld_SetGeneration(generation));
    for (unsigned seed = 0; seed < 6; seed++)
    {
        AtlasTerrain_SetSeed(seed * 2654435761u);
        for (int i = 0; i < SIDE; i++)
            for (int j = 0; j < SIDE; j++)
            {
                int x = j - SIDE/2, y = i - SIDE/2;
                u16 tile = AtlasTerrain_BaseTile(x,y,&cell,FALSE);
                assert((tile & 0xfc00) == 0x3000);
                assert(AtlasTerrain_BaseTile(x+ATLAS_WORLD_WIDTH,y,&cell,FALSE) == tile);
                assert((AtlasTerrain_BaseTile(x,y,&cell,TRUE)&1023) != METATILE_General_TallGrass);
                grass[i][j] = (tile&1023) == METATILE_General_TallGrass;
            }
        for (int i = SIDE-2; i >= 1; i--)
            for (int j = SIDE-2; j >= 1; j--)
            {
                int x = j - SIDE/2, y = i - SIDE/2;
                assert(grass[i][j] == ((AtlasTerrain_BaseTile(x,y,&cell,FALSE)&1023) == METATILE_General_TallGrass));
                if (!grass[i][j]) continue;
                stats.total++;
                stats.horizontal += grass[i][j+1];
                stats.vertical += grass[i+1][j];
                if (!grass[i][j-1] && !grass[i][j+1] && !grass[i-1][j] && !grass[i+1][j])
                    stats.isolated++;
                if (x%4 && !grass[i][j-1]) stats.changes++;
            }
    }
    printf("generation %u: tall %u, isolated %u, horizontal %u, vertical %u, off-grid starts %u\n",
           generation,stats.total,stats.isolated,stats.horizontal,stats.vertical,stats.changes);
    return stats;
}

int main(void)
{
    struct Cover old = Measure(30), now = Measure(31);
    assert(old.total && now.total && now.changes);
    assert(now.total * 10 > old.total * 9 && now.total * 10 < old.total * 11);
    assert(now.isolated * 2 < old.isolated);
    assert(now.horizontal*10 > now.vertical*9 && now.vertical*10 > now.horizontal*9);
    // A dense field at the first camera position used to cover every
    // dry square. Keep the local openings even when regional noise peaks.
    assert(AtlasPlan_Begin(913709608u));
    while (!AtlasPlan_Step(256)) {}
    unsigned tall = 0, clear = 0;
    for (int y = -5; y < 5; y++)
        for (int x = -5; x <= 7; x++)
        {
            u16 tile = AtlasTerrain_Tile(4163161+x,2127958+y);
            if ((tile & 1023) == METATILE_General_TallGrass) tall++;
            else if (!(tile & 0xC00)) clear++;
        }
    assert(clear >= 20 && tall >= 20);
    puts("PASS tall grass longitude, reordering, protection and patch orientation");
}
