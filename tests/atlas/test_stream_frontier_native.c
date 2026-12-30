/* Direct-native host regression for stream frontier recovery after prewarm
 * failure. Compiles the actual atlas_stream.c, not a copied Job/Advance body.
 * This proves only the bounded host/mock contract, not ROM or GBA behavior. */
#include "global.h"
#include "atlas_world.h"
#include <assert.h>
#include <stdio.h>
#include <string.h>
#include "../../src/atlas_stream.c"

static u16 testGeneration=ATLAS_GENERATION_VERSION;
u16 AtlasWorld_Generation(void){return testGeneration;}
// Flat-world frontier fixtures have a deterministic seed for the bounded
// Gen45 column probe. Grove clearance must never be reached on flat cells.
u32 gAtlasWorldSeed=0;
s32 AtlasTerrain_FloorDiv(s32 n,s32 d){return n/d-(n%d<0);}
bool8 AtlasTerrain_GroveClearance(s32 x,s32 y){(void)x;(void)y;assert(FALSE);return FALSE;}

static u16 map[35 * 34];
static unsigned char described[SIDE * SIDE];
static unsigned long long total_new, total_failures;
static unsigned attempts, failures, successful, descriptions;
static bool8 tracking;

u16 AtlasTiles_DescribeBiome(s32 x, s32 y, u16 *floor, u8 *biome)
{
    *biome = ATLAS_GRASSLAND;
    assert(floor != NULL);
    descriptions++;
    if (tracking)
    {
        s32 dx = x - sX, dy = y - sY;
        assert(dx >= 0 && dx < SIDE && dy >= 0 && dy < SIDE);
        assert(described[dy * SIDE + dx] == 0);
        described[dy * SIDE + dx]++;
        successful++;
    }
    *floor = 0x0101;
    return 0; /* Flat floor avoids semantic-neighbor render dependency. */
}
u16 AtlasTiles_DescribeStream(s32 x,s32 y,u16 *floor,u8 *accent)
{
    u8 biome;
    u16 semantic=AtlasTiles_DescribeBiome(x,y,floor,&biome);
    *accent=AtlasMountainArt48_Accent(semantic,biome,FALSE);
    return semantic;
}
u16 AtlasTiles_Render(u16 floor, const u16 *cells)
{
    (void)cells;
    return floor;
}
bool8 AtlasWater_Prewarm(s32 x, s32 y)
{
    assert(Index(x, y) >= 0);
    attempts++;
    if (attempts <= 8)
    {
        failures++;
        return FALSE;
    }
    return TRUE;
}

static unsigned rng = 0x4eeb3719u;
static unsigned Next(void)
{
    rng ^= rng << 13;
    rng ^= rng >> 17;
    rng ^= rng << 5;
    return rng;
}

static void Check(s32 dx, s32 dy)
{
    s32 oldX, oldY, targetX, targetY, chunkX, chunkY;
    s32 left, right, top, bottom, x, y;
    unsigned expected, frames = 0, initial_descriptions;
    assert(dx >= -40 && dx <= 40 && dy >= -40 && dy <= 40);
    memset(described, 0, sizeof(described));
    tracking = FALSE;
    attempts = failures = successful = descriptions = 0;
    AtlasStream_Reset();
    assert(AtlasStream_Load(map, 50, 50));
    assert(descriptions == SIDE * SIDE);
    assert(gAtlasCacheMisses == 1);
    oldX = sX;
    oldY = sY;
    targetX = sCenterX + dx;
    targetY = sCenterY + dy;
    chunkX = targetX / 20;
    chunkY = targetY / 20;
    tracking = TRUE;
    AtlasStream_Tick(chunkX, chunkY, targetX % 20, targetY % 20);
    assert(sCenterX == targetX && sCenterY == targetY);
    assert(sX == targetX - HALF && sY == targetY - HALF);
    left = sX > oldX ? sX : oldX;
    right = sX + SIDE < oldX + SIDE ? sX + SIDE : oldX + SIDE;
    top = sY > oldY ? sY : oldY;
    bottom = sY + SIDE < oldY + SIDE ? sY + SIDE : oldY + SIDE;
    assert(right > left && bottom > top);
    expected = SIDE * SIDE - (unsigned)((right - left) * (bottom - top));
    assert(sLeft == left && sRight == right && sTop == top && sBottom == bottom);
    if (expected)
    {
        /* First eight prewarm attempts must fail without consuming a job. */
        assert(attempts == 8 && failures == 8 && successful == 0);
        assert(sAt == 0 && sEdge != 4);
    }
    else
        assert(attempts == 0 && failures == 0 && successful == 0);
    initial_descriptions = descriptions;
    while (sLeft != sX || sRight != sX + SIDE ||
           sTop != sY || sBottom != sY + SIDE || sEdge != 4)
    {
        assert(frames++ < SIDE * SIDE);
        AtlasStream_Tick(chunkX, chunkY, targetX % 20, targetY % 20);
    }
    assert(successful == expected);
    assert(descriptions == initial_descriptions + expected);
    assert(attempts == expected + (expected ? 8u : 0u));
    assert(failures == (expected ? 8u : 0u));
    assert(gAtlasStreamWaits == 0);
    for (y = 0; y < SIDE; y++)
        for (x = 0; x < SIDE; x++)
        {
            s32 wx = sX + x, wy = sY + y;
            bool8 retained = wx >= oldX && wx < oldX + SIDE &&
                             wy >= oldY && wy < oldY + SIDE;
            assert(described[y * SIDE + x] == (retained ? 0 : 1));
            assert(sEntries[Index(wx, wy)] & SAMPLED);
            if (x > 0 && x < SIDE - 1 && y > 0 && y < SIDE - 1)
                assert(IsReady(wx, wy));
        }
    total_new += expected;
    total_failures += failures;
}

/* Exercise the actual Render tree-stencil path in physical ring layouts,
 * not an independent recreation of its row/column loop. Each missing
 * sample (including the selected part) must defer publication, each full
 * crown preserves the exact row-major part and solid collision. */
static void TreeStencils(void)
{
    static const u8 phase[][2]={{0,0},{48,48},{47,1},{1,47},{23,24},{0,48}};
    static const s8 anchors[][2]={{-1,1},{0,0},{1,1},{23,24},{46,46},{47,46},{46,47}};
    static const u16 generations[]={34,45,49,54};
    static u16 expected[SIDE*SIDE],beforeSemantics[SIDE*SIDE];
    unsigned tested=0,completed=0,deferred=0;
    for(unsigned gen=0;gen<sizeof(generations)/sizeof(*generations);gen++)
    for(unsigned ph=0;ph<sizeof(phase)/sizeof(*phase);ph++)
    for(unsigned a=0;a<sizeof(anchors)/sizeof(*anchors);a++)
    for(unsigned style=0;style<2;style++)
    for(unsigned part=0;part<9;part++)
    for(unsigned missing=0;missing<=9;missing++)
    {
        AtlasStream_Reset();testGeneration=generations[gen];
        sX=180;sY=-140;sPX=phase[ph][0];sPY=phase[ph][1];
        s32 ax=sX+anchors[a][0],ay=sY+anchors[a][1];
        s32 x=ax+(s32)(part%3),y=ay+(s32)(part/3);
        s32 selected=Index(x,y);
        if(selected<0||x<=sX||x>=sX+SIDE-1||y<=sY||y>=sY+SIDE-1)continue;
        u16 first=style?ATLAS_ALT_TREE_FIRST:ATLAS_NATURE_TREE_FIRST;
        bool8 full=TRUE;
        for(unsigned i=0;i<9;i++)
        {
            s32 at=Index(ax+(s32)(i%3),ay+(s32)(i/3));
            if(at<0||i==missing){full=FALSE;continue;}
            u16 v=PACK_ELEVATION(3)|(first+i)|SAMPLED;
            // A mixture of already-published neighboring parts and raw
            // proposals must still be interpreted in exact row-major order.
            if(i!=part&&((i+part+ph)&1))v|=READY|PACK_COLLISION(1);
            sEntries[at]=v;sSemantics[at]=140u<<8;
        }
        memcpy(expected,sEntries,sizeof(expected));memcpy(beforeSemantics,sSemantics,sizeof(beforeSemantics));
        if(full)expected[selected]|=READY|PACK_COLLISION(1),completed++;
        else deferred++;
        Render(x,y);
        assert(!memcmp(expected,sEntries,sizeof(expected)));
        assert(!memcmp(beforeSemantics,sSemantics,sizeof(beforeSemantics)));
        assert(!gAtlasCacheHits&&!gAtlasCacheMisses&&!gAtlasStreamWaits);
        tested++;
    }
    testGeneration=ATLAS_GENERATION_VERSION;
    printf("PASS: %u real Render tree stencil cases, %u full crowns, %u missing/outside deferred; both tree styles, four generations and six wrap phases\n",tested,completed,deferred);
}

int main(void)
{
    unsigned i;
    TreeStencils();
    Check(0, 0);
    Check(40, 40);
    Check(-40, -40);
    Check(40, -40);
    Check(-40, 40);
    for (i = 0; i < 400; i++)
        Check((s32)(Next() % 81) - 40, (s32)(Next() % 81) - 40);
    printf("PASS: 405 direct-native frontier cases, %llu uniquely sampled new cells, "
           "%llu bounded prewarm retries; all rings complete\n",
           total_new, total_failures);
    return 0;
}
