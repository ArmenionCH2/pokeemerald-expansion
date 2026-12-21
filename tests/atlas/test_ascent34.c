#include "global.h"
#include "atlas_world.h"
#include "atlas_plan.h"
#include "atlas_geo.h"
#include "atlas_climb.h"
#include <assert.h>
#include <stdio.h>

static u16 map[35*34];
static unsigned rock, snow, steps, cliffs, stamps;

static void Begin(unsigned version, u32 seed)
{
    assert(AtlasWorld_SetGeneration(version));
    assert(AtlasPlan_Begin(seed));
    while (!AtlasPlan_Step(256)) {}
    AtlasStream_Reset();
}

static void CheckChunk(s32 x, s32 y)
{
    s32 cx = AtlasTerrain_FloorDiv(x,20), cy = AtlasTerrain_FloorDiv(y,20);
    assert(AtlasStream_Load(map,cx,cy));
    for (int j = 7; j < 27; j++)
        for (int i = 7; i < 27; i++)
        {
            s32 wx = cx*20+i-7, wy = cy*20+j-7;
            u16 tile = map[j*35+i], id = tile&1023, ignored, words[4];
            assert(tile == AtlasTerrain_Tile(wx,wy));
            assert(tile == AtlasTerrain_Tile(wx-ATLAS_WORLD_WIDTH,wy));
            u16 cell = AtlasTiles_Describe(wx,wy,&ignored);
            if (AtlasTiles_IsCliff(id))
            {
                assert(tile&0xc00);
                cliffs++;
            }
            if (AtlasSlope_Material(id)==2) rock++;
            if (AtlasSlope_Material(id)==3) snow++;
            if (AtlasStream_Slope(map,i,j,id,words)) stamps++;
            for (int dy = 0; dy <= 1; dy++)
            {
                int dx = 1-dy;
                u16 next = AtlasTiles_Describe(wx+dx,wy+dy,&ignored);
                int grade = AtlasStream_Grade(map,i,j,i+dx,j+dy);
                assert(grade == -AtlasStream_Grade(map,i+dx,j+dy,i,j));
                if (!grade) continue;
                assert(!((tile|map[(j+dy)*35+i+dx])&0xc00));
                if ((cell&0x70) != (next&0x70)) continue;
                assert(grade == ((next>>10) > (cell>>10) ? 1 : -1));
                assert((next>>10) != (cell>>10));
                steps++;
            }
        }
}

int main(void)
{
    Begin(33,0);
    struct AtlasCell cell;
    u8 surface;
    AtlasTerrain_Sample(32978489,3617412,&cell);
    AtlasMountain_Profile(32978489,3617412,&cell,&surface);
    assert(!surface);
    Begin(34,0);
    CheckChunk(32978489,3617412);
    CheckChunk(32978497,3617308); // Snowline north of the rocky approach.
    CheckChunk(25046869,3617438);
    assert(rock && snow && steps && cliffs && stamps);
    printf("PASS %u rock, %u snow, %u cliffs, %u contours, %u reversible within-tier grades\n",
           rock,snow,cliffs,stamps,steps);
    for (unsigned seed = 0; seed < 8; seed++)
    {
        Begin(34,seed);
        AtlasGeo_Begin(ATLAS_GEO_PASS);
        while (!AtlasGeo_Step()) {}
        assert(gAtlasGeoStatus == 1);
        s32 x = gAtlasGeoResult.x, y = gAtlasGeoResult.y, ax, ay;
        int dx = AtlasMountain_PassAxis(x,y,&ax,&ay);
        for (int i = -4; i <= 4; i++)
            for (int j = -1; j <= 1; j++)
                assert(!(AtlasTerrain_Tile(x+i*dx+j*(1-dx),y+i*(1-dx)+j*dx)&0xc00));
    }
    puts("PASS eight mountain crossings with walkable approaches");
}
