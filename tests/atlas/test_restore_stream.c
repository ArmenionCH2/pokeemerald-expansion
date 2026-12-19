// Inspect the real ring to inject unpublished and torn stamps without
// exposing mutable cache internals to the game.
#include "../../src/atlas_stream.c"
#include "atlas_plan.h"
#include "atlas_geo.h"
#include <assert.h>
#include <stdio.h>

static u16 map[35 * 34], before[35 * 34], other[35 * 34];
static u16 cache[SIDE * SIDE];

static void CheckCrown(void)
{
    AtlasGeo_Begin(ATLAS_GEO_GROVE);
    while (!AtlasGeo_Step()) {}
    assert(gAtlasGeoStatus == 1);
    s32 cx = AtlasTerrain_FloorDiv(gAtlasGeoResult.x, 20);
    s32 cy = AtlasTerrain_FloorDiv(gAtlasGeoResult.y, 20);
    AtlasStream_Reset();
    assert(AtlasStream_Load(map, cx, cy));
    int anchor;
    for (anchor = 0; anchor < 35 * 32; anchor++)
        if (anchor % 35 <= 32 && AtlasVegetation_IsTree(map[anchor])
            && AtlasVegetation_Part(map[anchor]) == 0) break;
    assert(anchor < 35 * 32);
    int x = anchor % 35, y = anchor / 35;
    int last = anchor + 72;
    int index = Index(sMapX + x + 2, sMapY + y + 2);
    memcpy(before, map, sizeof(map));
    memcpy(cache, sEntries, sizeof(cache));
    for (int i = 0; i < 9; i++)
        map[anchor + i % 3 + i / 3 * 35] = before[anchor] + (i + 1) % 9;

    // Last part is not published. No earlier part may have changed.
    memcpy(other, map, sizeof(map));
    sEntries[index] &= ~READY;
    assert(!AtlasStream_RestoreArt(map, x, y));
    assert(!memcmp(map, other, sizeof(map)));
    sEntries[index] = cache[index];
    map[last] = 0x3000 | ATLAS_NATURE_GRASS_FIRST;
    other[last] = map[last];
    assert(!AtlasStream_RestoreArt(map, x, y));
    assert(!memcmp(map, other, sizeof(map)));
    map[last] = before[anchor];
    assert(AtlasStream_RestoreArt(map, x+1, y+1));
    assert(!memcmp(before, map, sizeof(map)));
    assert(!memcmp(cache, sEntries, sizeof(cache)));
    assert(!AtlasStream_RestoreArt(map, x, y));
}

static void CheckSeam(void)
{
    AtlasStream_Reset();
    s32 cx = ATLAS_WORLD_WIDTH / 20 - 1;
    assert(AtlasStream_Load(map, cx, 0));
    for (int local = 10; local <= 20; local++)
        for (int i = 0; i < 10; i++) AtlasStream_Tick(cx, 0, local, 10);
    assert(AtlasStream_Load(map, 0, 0));
    assert(gAtlasCacheHits == 1 && gAtlasCacheMisses == 1);
    assert(!AtlasStream_RestoreArt(map, -1, 0));
    assert(!AtlasStream_RestoreArt(map, 35, 0));
    assert(!AtlasStream_RestoreArt(map, 0, 34));
    assert(!AtlasStream_RestoreArt(map, 0, -1));
    assert(!AtlasStream_RestoreArt(NULL, 0, 0));

    // Model isolated stale art in the backup grid at the longitude seam.
    const u16 pairs[][2] = {{0x3000|431,0x3000|482}, {0x3400|558,0x3400|512},
                            {0x3400|384,0x3400|390}};
    int at = 17*35 + 7, ring = Index(0, 10);
    assert(ring >= 0);
    for (unsigned i = 0; i < 3; i++)
    {
        u16 ready = pairs[i][0], stale = pairs[i][1];
        map[at] = other[at] = stale;
        sEntries[ring] = ready | SAMPLED;
        assert(!AtlasStream_RestoreArt(map, 7, 17) && map[at] == stale);
        sEntries[ring] |= READY;
        assert(!AtlasStream_RestoreArt(other, 7, 17) && other[at] == stale);
        memcpy(before, map, sizeof(map));
        before[at] = ready;
        assert(AtlasStream_RestoreArt(map, 7, 17));
        assert(!memcmp(before, map, sizeof(map)));
        assert(!AtlasStream_RestoreArt(map, 7, 17));
        map[at] = stale ^ PACK_COLLISION(1);
        assert(!AtlasStream_RestoreArt(map, 7, 17) && map[at] == (stale ^ PACK_COLLISION(1)));
    }
    AtlasStream_Reset();
    map[at] = pairs[2][1];
    assert(!AtlasStream_RestoreArt(map, 7, 17));
}

int main(void)
{
    assert(AtlasWorld_SetGeneration(30));
    assert(AtlasPlan_Begin(0));
    while (!AtlasPlan_Step(256)) {}
    CheckCrown();
    CheckSeam();
    puts("PASS ready-only surface restoration, atomic crown, seam, map binding and reset");
}
