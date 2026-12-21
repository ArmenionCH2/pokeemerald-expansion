#include "global.h"
#include "atlas_swim.h"
#include "atlas_world.h"
#include "atlas_plan.h"
#include "atlas_lily.h"
#include "atlas_ford.h"
#include <assert.h>
#include <stdio.h>

static u16 map[35*34];

static void CheckReef(void)
{
    assert(AtlasPlan_Begin(1));
    while (!AtlasPlan_Step(256)) {}
    unsigned kinds = 0;
    for (int cy = 31918; cy <= 31919; cy++)
    {
        AtlasStream_Reset();
        assert(AtlasStream_Load(map,1053997,cy));
        for (int j = 0; j < 20; j++)
            for (int i = 0; i < 20; i++)
            {
                int x = 21079940+i, y = cy*20+j;
                u16 a[4], b[4];
                bool8 reef = AtlasReef_At(x-ATLAS_WORLD_WIDTH,y,a);
                assert(AtlasStream_Reef(map,i+7,j+7,b) == reef);
                if (!reef) continue;
                assert(AtlasStream_Swimmable(map,i+7,j+7));
                assert(!AtlasStream_Reef(map+1,i+7,j+7,b));
                assert(!AtlasLily_At(x,y,b));
                unsigned first = a[0] >> 12 == 1 ? 0 : 4;
                unsigned flip = (a[0] >> 10) & 1;
                for (unsigned q = 0; q < 4; q++)
                {
                    assert(a[q] == b[q]);
                    assert(a[q] == (gAtlasReefWords[first + (q ^ flip)] ^ (flip << 10)));
                }
                kinds |= 1 << (first/4);
            }
    }
    assert(kinds == 3);
    puts("PASS swimmable coral and kelp, wrap and stream parity");
}

int main(void)
{
    assert(AtlasWorld_SetGeneration(32));
    CheckReef();
    assert(AtlasPlan_Begin(0));
    while (!AtlasPlan_Step(256)) {}
    unsigned count = 0, variants = 0;
    for (int cx = 1105844; cx <= 1105846; cx++)
    {
        AtlasStream_Reset();
        assert(AtlasStream_Load(map,cx,202248));
        for (int j = 0; j < 20; j++)
            for (int i = 0; i < 20; i++)
            {
                int x = cx*20+i, y = 4044960+j;
                u16 a[4], b[4];
                bool8 pad = AtlasLily_At(x,y,a);
                assert(AtlasStream_Lily(map,i+7,j+7,b) == pad);
                if (!pad) continue;
                assert(!AtlasStream_Lily(map+1,i+7,j+7,b));
                assert(!AtlasFord_At(x,y));
                assert(AtlasStream_Swimmable(map,i+7,j+7));
                assert(AtlasTerrain_Tile(x,y) & 0xc00);
                for (int q = 0; q < 4; q++) assert(a[q] == b[q]);
                assert(AtlasLily_At(x-ATLAS_WORLD_WIDTH,y,b));
                for (int q = 0; q < 4; q++) assert(a[q] == b[q]);
                for (int v = 0; v < 3; v++)
                    if (a[0] == gAtlasLilyWords[v*4]) variants |= 1 << v;
                count++;
            }
    }
    assert(variants == 7);
    assert(AtlasWorld_SetGeneration(31));
    u16 out[4];
    for (int j = 0; j < 20; j++)
        for (int i = 0; i < 20; i++)
            assert(!AtlasLily_At(22116900+i,4044960+j,out));
    printf("PASS %u swimmable pads, all three variants, stream and wrap parity\n", count);
}
