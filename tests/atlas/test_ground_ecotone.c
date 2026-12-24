#include "global.h"
#include "atlas_world.h"
#include "atlas_plan.h"
#include "atlas_tiles.h"
#include "atlas_slope.h"
#include "constants/metatile_labels.h"
#include <assert.h>
#include <stdio.h>

enum { SIDE = 128 };
static u8 cover[SIDE][SIDE];

/* A uniform plausible boundary climate exercises only the local cover
 * field, not global biome change. Evaluate both native floor variants
 * and adjacency, then traverse in reverse order over the longitude seam. */
static void Measure(const struct AtlasCell *cell, unsigned oldMaterial, unsigned newMaterial)
{
    unsigned count[4] = {0}, edge = 0, isolated = 0, changed = 0;
    for (unsigned seed = 0; seed < 4; seed++)
    {
        assert(AtlasWorld_SetGeneration(35));
        AtlasTerrain_SetSeed(seed * 2654435761u);
        for (int y = 0; y < SIDE; y++)
            for (int x = 0; x < SIDE; x++)
            {
                u16 tile = AtlasTerrain_BaseTile(x-SIDE/2,y-SIDE/2,cell,TRUE);
                assert((tile & 0xFC00) == 0x3000);
                assert(AtlasSlope_Material(tile&1023) == oldMaterial);
            }
        assert(AtlasWorld_SetGeneration(36));
        for (int y = 0; y < SIDE; y++)
            for (int x = 0; x < SIDE; x++)
            {
                u16 tile = AtlasTerrain_BaseTile(x-SIDE/2,y-SIDE/2,cell,TRUE);
                unsigned material = AtlasSlope_Material(tile&1023);
                assert((tile&0xfc00) == 0x3000);
                assert(material == oldMaterial || material == newMaterial);
                count[material]++;
                changed += material != oldMaterial;
                cover[y][x] = material;
            }
        for (int y = SIDE-2; y >= 1; y--)
            for (int x = SIDE-2; x >= 1; x--)
            {
                u16 tile = AtlasTerrain_BaseTile(x-SIDE/2+ATLAS_WORLD_WIDTH,y-SIDE/2,cell,TRUE);
                unsigned material = AtlasSlope_Material(tile&1023);
                assert(cover[y][x] == material);
                edge += material != cover[y][x+1];
                edge += material != cover[y+1][x];
                isolated += material != cover[y][x-1] && material != cover[y][x+1]
                    && material != cover[y-1][x] && material != cover[y+1][x];
            }
    }
    // Real mixture, connected boundary runs and no per-tile scatter.
    printf("cover %u->%u: primary=%u secondary=%u edges=%u isolated=%u changed=%u\n",
           oldMaterial,newMaterial,count[oldMaterial],count[newMaterial],edge,isolated,changed);
    assert(count[oldMaterial] > 1000 && count[newMaterial] > 1000);
    assert(edge > 100 && isolated * 20 < edge);
}

static void Preserve(struct AtlasCell cell)
{
    u16 old[SIDE];
    assert(AtlasWorld_SetGeneration(35));
    for (int i = 0; i < SIDE; i++) old[i] = AtlasTerrain_BaseTile(i,1000,&cell,TRUE);
    assert(AtlasWorld_SetGeneration(36));
    for (int i = 0; i < SIDE; i++)
        assert(old[i] == AtlasTerrain_BaseTile(i,1000,&cell,TRUE));
}

static void ActualCoast(void)
{
    // A naturally surveyed coastal border, not a forced terrain fixture.
    assert(AtlasWorld_SetGeneration(36));
    assert(AtlasPlan_Begin(2928217779u));
    while (!AtlasPlan_Step(256)) {}
    unsigned sand=0,green=0,tall=0,edge=0,wet=0;
    for (int dy=-24;dy<24;dy++)for(int dx=-24;dx<24;dx++)
    {
        s32 x=21707291+dx,y=1295947+dy;
        struct AtlasCell c;
        AtlasTerrain_Sample(x,y,&c);
        u16 floor,sem=AtlasTiles_Describe(x,y,&floor),tile=AtlasTerrain_Tile(x,y);
        if (c.landform!=ATLAS_COAST)continue;
        if(c.waterform){wet++;continue;}
        unsigned material=(sem>>2)&3;
        sand+=material==1;
        green+=material==0;
        if((floor&1023)==METATILE_General_TallGrass)
        {
            assert(material==0 && !(tile&0xC00));
            assert(AtlasSlope_Material(AtlasTerrain_BaseTile(x,y,&c,TRUE)&1023)==0);
            tall++;
        }
        edge+=AtlasTiles_IsSandBorder(tile&1023);
    }
    printf("natural upper beach: sand=%u green=%u tall=%u edges=%u wet=%u\n",sand,green,tall,edge,wet);
    assert(sand && green && tall && edge);
}

int main(void)
{
    struct AtlasCell cell = {.elevation=140,.temperature=172,.moisture=97,.biome=ATLAS_DESERT,.valley=255};
    Measure(&cell,1,0);
    cell.temperature=44;cell.moisture=130;cell.biome=ATLAS_TUNDRA;
    Measure(&cell,3,0);
    cell.elevation=126;cell.temperature=140;cell.moisture=130;cell.biome=ATLAS_GRASSLAND;cell.landform=ATLAS_COAST;
    Measure(&cell,1,0);
    cell.elevation=121;Preserve(cell); // low beach
    cell.landform=ATLAS_PLAIN;cell.elevation=142;cell.temperature=30;cell.biome=ATLAS_TUNDRA;Preserve(cell);
    cell.temperature=200;cell.moisture=50;cell.biome=ATLAS_DESERT;Preserve(cell);
    cell.temperature=170;cell.moisture=96;cell.landform=ATLAS_DUNE;Preserve(cell);
    cell.landform=ATLAS_DUNE_CREST;Preserve(cell);
    cell.landform=ATLAS_MESA;Preserve(cell);
    cell.landform=ATLAS_PLAIN;cell.valley=0;Preserve(cell);
    cell.valley=255;cell.waterform=ATLAS_RIVER;Preserve(cell);
    ActualCoast();
    puts("PASS: bounded local material ecotones, coherence, wrap and protected floors");
}
