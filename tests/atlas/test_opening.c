#include "global.h"
#include "atlas_world.h"
#include "atlas_plan.h"
#include <assert.h>
#include <stdio.h>
#include <string.h>

enum { DISTANCE = 2 * ATLAS_CHUNK_SIZE, SIDE = 2 * DISTANCE + 1, CENTER = SIDE * SIDE / 2 };
static u16 map[35 * 34];
static const int delta[] = {0, SIDE, -SIDE, -1, 1};

static void Generate(u32 seed, unsigned batch, s32 *x, s32 *y)
{
    assert(AtlasPlan_Begin(seed));
    while (!AtlasPlan_Step(batch)) {}
    assert(AtlasTerrain_FindNewGameSpawn(x, y));
}

static u16 Tile(s32 x, s32 y, int index)
{
    s32 wx = x + index % SIDE - DISTANCE;
    return AtlasTerrain_Tile((wx + ATLAS_WORLD_WIDTH) % ATLAS_WORLD_WIDTH, y + index / SIDE - DISTANCE);
}

// Independent host oracle for banks where a straight route did not fit.
// Stop at the first edge, so all neighbors of an expanded cell are in range.
static int FindExit(s32 x, s32 y, u8 *path)
{
    static int queue[SIDE * SIDE];
    static u8 parent[SIDE * SIDE];
    memset(parent, 0, sizeof(parent));
    queue[0] = CENTER;
    parent[CENTER] = 5;
    for (int head = 0, tail = 1; head < tail; head++)
    {
        int at = queue[head];
        if (at % SIDE == 0 || at % SIDE == SIDE - 1 || at / SIDE == 0 || at / SIDE == SIDE - 1)
        {
            int n = 0;
            while (at != CENTER)
            {
                path[n++] = parent[at];
                at -= delta[parent[at]];
            }
            return n;
        }
        for (int d = 1; d <= 4; d++)
        {
            int next = at + delta[d];
            if (parent[next]) continue;
            parent[next] = d;
            if (!(Tile(x, y, next) & 0xc00)) queue[tail++] = next;
        }
    }
    return 0;
}

static void Replay(s32 x, s32 y, bool8 straight)
{
    static u8 path[SIDE * SIDE];
    static u16 expected[SIDE * SIDE];
    int n = DISTANCE, at = CENTER;
    if (straight)
    {
        memset(path, 4, DISTANCE);
        for (int j = -1; j <= 1; j++)
            for (int i = -1; i <= 1; i++)
                assert(!(AtlasTerrain_Tile(x + DISTANCE + i, y + j) & 0xc00));
    }
    else n = FindExit(x, y, path);
    assert(n >= DISTANCE);
    expected[0] = Tile(x, y, at);
    for (int i = 1; i <= n; i++)
    {
        at += delta[path[n-i]];
        expected[i] = Tile(x, y, at);
        assert(!(expected[i] & 0xc00));
    }

    AtlasWater_Reset();
    AtlasStream_Reset();
    s32 cx = AtlasTerrain_FloorDiv(x, 20), cy = AtlasTerrain_FloorDiv(y, 20);
    assert(AtlasStream_Load(map, cx, cy));
    for (int f = 0; f < 80; f++) AtlasStream_Tick(cx, cy, x - cx*20, y - cy*20);
    at = CENTER;
    for (int i = 0; i < 2*n; i++)
    {
        static const u8 reverse[] = {0, 2, 1, 4, 3};
        u8 d = i < n ? path[n-1-i] : reverse[path[i-n]];
        assert(AtlasStream_CanStep(d));
        at += delta[d];
        s32 wx = x + at % SIDE - DISTANCE, wy = y + at / SIDE - DISTANCE;
        s32 nx = AtlasTerrain_FloorDiv(wx, 20), ny = AtlasTerrain_FloorDiv(wy, 20);
        if (nx != cx || ny != cy)
        {
            cx = nx;
            cy = ny;
            assert(AtlasStream_Load(map, cx, cy));
        }
        int mx = wx - cx*20, my = wy - cy*20;
        assert(map[(my+7)*35+mx+7] == expected[i < n ? i+1 : 2*n-i-1]);
        for (int f = 0; f < 8; f++) AtlasStream_Tick(cx, cy, mx, my);
    }
    assert(at == CENTER && gAtlasCacheHits >= 4 && gAtlasCacheMisses == 1 && !gAtlasStreamWaits);
    AtlasStream_Reset();
}

int main(void)
{
    // First four used to hit a blocker or lack a clear destination.
    const u32 improved[] = {3189639203u, 443779575u, 704711416u, 1091988333u, 4138067915u};
    // Preserve the first safe bank when the bounded search finds no upgrade.
    const struct { u32 seed; s32 x, y; } fallback[] = {
        {4112119562u, 24838150, -6184830},
        {1901463376u, 28372641, -1276803},
        {2971870260u, 9198310, -425610},
    };
    assert(AtlasWorld_SetGeneration(32));
    for (unsigned i = 0; i < 8; i++)
    {
        u32 seed = i < 5 ? improved[i] : fallback[i-5].seed;
        s32 x, y, rx, ry;
        Generate(seed, 256, &x, &y);
        Generate(seed, 17, &rx, &ry);
        assert(x == rx && y == ry);
        if (i >= 5) assert(x == fallback[i-5].x && y == fallback[i-5].y);
        for (int dx = -5; dx <= 25; dx++) assert(!(AtlasTerrain_Tile(x+dx,y) & 0xc00));
        Replay(x, y, i < 5);
        printf("PASS opening round trip seed %u at %d,%d\n", seed, x, y);
    }
    // Recheck the same seeds on the new planet. Do not assume the old
    // coordinates or straight path still describe a riverbank.
    assert(AtlasWorld_SetGeneration(33));
    for (unsigned i = 0; i < 8; i++)
    {
        u32 seed = i < 5 ? improved[i] : fallback[i-5].seed;
        s32 x, y;
        Generate(seed, 256, &x, &y);
        Replay(x, y, FALSE);
        printf("PASS generation 33 opening round trip seed %u at %d,%d\n",seed,x,y);
    }
}
