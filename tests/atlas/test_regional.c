#include "global.h"
#include "atlas_plan.h"
#include "atlas_world.h"
#include "atlas_foliage.h"
#include "atlas_slope.h"
#include <assert.h>
#include <stdio.h>

static unsigned CheckGround(u16 id, bool8 coast)
{
    unsigned material = AtlasSlope_Material(id);
    u16 cells[9], actual[4], wrapped[4];
    for (int i = 0; i < 9; i++)
        cells[i] = (140 << 8) | (material << 2);
    if (coast) cells[1] = ATLAS_SEA;

    unsigned hits = 0;
    for (int y = -32; y < 32; y++)
        for (int x = 0; x < 64; x++)
        {
            bool8 hit = AtlasFoliage_Regional(x,y,id,cells,actual);
            assert(AtlasFoliage_Regional(x-ATLAS_WORLD_WIDTH,y,id,cells,wrapped) == hit);
            if (!hit) continue;
            for (int q = 0; q < 4; q++) assert(actual[q] == wrapped[q]);
            assert((actual[0] && actual[1] && !actual[2] && !actual[3])
                || (!actual[0] && !actual[1] && actual[2] && actual[3]));
            // Replace the eastern neighbor with plain grass at a known hit.
            cells[5] = 140 << 8;
            assert(!AtlasFoliage_Regional(x,y,id,cells,wrapped));
            cells[5] = cells[4];
            hits++;
        }
    assert(hits < 64*64);
    return hits;
}

static u16 map[35*34];

static unsigned CheckStream(u32 seed, s32 x, s32 y)
{
    assert(AtlasPlan_Begin(seed));
    while (!AtlasPlan_Step(256)) {}
    s32 cx = AtlasTerrain_FloorDiv(x,20), cy = AtlasTerrain_FloorDiv(y,20);
    AtlasStream_Reset();
    assert(AtlasStream_Load(map,cx,cy));
    unsigned kinds = 0;
    for (int j = 7; j < 27; j++)
        for (int i = 7; i < 27; i++)
        {
            u16 entry = map[j*35+i], id = entry & 1023;
            unsigned material = AtlasSlope_Material(id);
            if (!material || material >= 4) continue;
            s32 wx = cx*20+i-7, wy = cy*20+j-7;
            u16 actual[4], expected[4], cells[9], ignored;
            for (int k = 0; k < 9; k++)
                cells[k] = AtlasTiles_Describe(wx+k%3-1,wy+k/3-1,&ignored);
            bool8 slope = AtlasSlope_Select(material,cells,expected);
            bool8 hit = slope || AtlasFoliage_Regional(wx,wy,id,cells,expected);
            struct AtlasCell cell;
            AtlasTerrain_Sample(wx,wy,&cell);
            hit = hit || AtlasFoliage_Biome(wx,wy,id,cells,cell.biome,expected);
            assert(AtlasStream_GroundOverlay(map,i,j,id,actual) == hit);
            if (!hit) continue;
            for (int q = 0; q < 4; q++) assert(expected[q] == actual[q]);
            if (slope) continue;
            assert(entry == AtlasTerrain_Tile(wx,wy) && !(entry & 0xc00));
            assert(!AtlasStream_GroundOverlay(map+1,i,j,id,actual));
            for (int q = 0; q < 4; q++)
                for (int n = 0; n < 8; n++)
                    if ((actual[q] & 1023) == (gAtlasRegionalWords[n] & 1023))
                        kinds |= 1 << (n/2);
        }
    return kinds;
}

int main(void)
{
    const u16 ids[] = { ATLAS_NATURE_SAND_FIRST, ATLAS_ROCK_FLOOR_FIRST,
                        ATLAS_NATURE_SNOW_FIRST, ATLAS_NATURE_SAND_FIRST };
    assert(AtlasWorld_SetGeneration(32));
    for (int i = 0; i < 4; i++) assert(CheckGround(ids[i],i == 3));
    assert(!CheckGround(ATLAS_NATURE_GRASS_FIRST,FALSE));
    assert(CheckStream(0,32978395,2340774) & 2);
    assert((CheckStream(0,15173429,-1915195) & 12) == 12);
    assert(CheckStream(1,21079958,638375) & 1);
    assert(AtlasWorld_SetGeneration(31));
    for (int i = 0; i < 4; i++) assert(!CheckGround(ids[i],i == 3));
    puts("PASS regional foreground on sand, rock, snow and coast, wrap and legacy rules");
}
