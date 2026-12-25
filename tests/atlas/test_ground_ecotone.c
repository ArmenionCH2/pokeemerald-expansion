#include "global.h"
#include "atlas_world.h"
#include "atlas_plan.h"
#include "atlas_tiles.h"
#include "atlas_slope.h"
#include "atlas_beach_cover51.h"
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

static void Beach51Policy(void)
{
    struct AtlasCell c={.elevation=121,.temperature=140,.moisture=80,
        .biome=ATLAS_GRASSLAND,.landform=ATLAS_COAST,.valley=255};
    unsigned checked=0,green=0,sand=0;
    for(unsigned n=0;n<256;n+=17)for(unsigned m=0;m<256;m+=17)
    {
        bool8 previous;
        for(unsigned moisture=80;moisture<256;moisture++)
        {
            c.moisture=moisture;
            previous=FALSE;
            for(unsigned e=121;e<=127;e++)
            {
                c.elevation=e;
                unsigned material=AtlasBeachCover51_Material(&c,n,m);
                assert(material<=1);
                if(e<=122)assert(material==1);
                if(previous)assert(material==0); // no inland reversal at fixed climate/cover
                if(moisture>80)
                {
                    c.moisture=moisture-1;
                    if(AtlasBeachCover51_Material(&c,n,m)==0)assert(material==0);
                    c.moisture=moisture;
                }
                previous=material==0;checked++;
                green+=material==0;sand+=material==1;
            }
        }
    }
    assert(green&&sand);
    printf("Gen51 beach policy: %u monotone elevation/moisture cases, green=%u sand=%u\n",checked,green,sand);
}

static void Beach51Synthetic(void)
{
    struct AtlasCell c={.elevation=125,.temperature=140,.moisture=94,
        .biome=ATLAS_GRASSLAND,.landform=ATLAS_COAST,.valley=255};
    unsigned sand=0,green=0,edge=0,isolated=0;
    for(unsigned seed=0;seed<4;seed++)
    {
        assert(AtlasWorld_SetGeneration(50));
        AtlasTerrain_SetSeed(seed*2654435761u);
        for(int y=0;y<SIDE;y++)for(int x=0;x<SIDE;x++)
            assert(AtlasSlope_Material(AtlasTerrain_BaseTile(x-SIDE/2,y-SIDE/2,&c,TRUE)&1023)==1);
        assert(AtlasWorld_SetGeneration(51));
        for(int y=0;y<SIDE;y++)for(int x=0;x<SIDE;x++)
        {
            u16 tile=AtlasTerrain_BaseTile(x-SIDE/2,y-SIDE/2,&c,TRUE);
            unsigned material=AtlasSlope_Material(tile&1023);
            assert(material<=1 && (tile&0xFC00)==0x3000);
            cover[y][x]=material;sand+=material==1;green+=material==0;
        }
        for(int y=SIDE-2;y>=1;y--)for(int x=SIDE-2;x>=1;x--)
        {
            unsigned material=AtlasSlope_Material(AtlasTerrain_BaseTile(x-SIDE/2+ATLAS_WORLD_WIDTH,y-SIDE/2,&c,TRUE)&1023);
            assert(material==cover[y][x]);
            edge+=material!=cover[y][x+1];edge+=material!=cover[y+1][x];
            isolated+=material!=cover[y][x-1]&&material!=cover[y][x+1]
                &&material!=cover[y-1][x]&&material!=cover[y+1][x];
        }
    }
    assert(sand>1000&&green>1000&&edge>100&&isolated*20<edge);
    printf("Gen51 moderately dry upper beach: sand=%u green=%u edges=%u isolated=%u\n",sand,green,edge,isolated);

    // New policy cannot recolor a protected landform or wet/frozen/arid area.
    // Compare actual raw floor IDs when generation changes on the same cell.
    const struct AtlasCell protected[]={
        {.landform=ATLAS_COAST,.elevation=121,.temperature=140,.moisture=150,.biome=ATLAS_GRASSLAND,.valley=255},
        {.landform=ATLAS_COAST,.elevation=122,.temperature=140,.moisture=150,.biome=ATLAS_GRASSLAND,.valley=255},
        {.landform=ATLAS_COAST,.elevation=126,.temperature=140,.moisture=75,.biome=ATLAS_GRASSLAND,.valley=255},
        {.landform=ATLAS_COAST,.elevation=126,.temperature=35,.moisture=150,.biome=ATLAS_TUNDRA,.valley=255},
        {.landform=ATLAS_COAST,.elevation=126,.temperature=180,.moisture=90,.biome=ATLAS_DESERT,.valley=255},
        {.landform=ATLAS_COAST,.elevation=126,.temperature=140,.moisture=180,.biome=ATLAS_WETLAND,.valley=255},
        {.landform=ATLAS_COAST,.elevation=126,.temperature=140,.moisture=150,.biome=ATLAS_GRASSLAND,.valley=0},
        {.landform=ATLAS_COAST,.elevation=120,.temperature=140,.moisture=150,.biome=ATLAS_OCEAN,.valley=255,.waterform=ATLAS_SEA},
        {.landform=ATLAS_ROCK_COAST,.elevation=135,.temperature=140,.moisture=94,.biome=ATLAS_GRASSLAND,.valley=255},
        {.landform=ATLAS_DUNE,.elevation=129,.temperature=180,.moisture=90,.biome=ATLAS_DESERT,.valley=255},
        {.landform=ATLAS_LEVEE,.elevation=127,.temperature=140,.moisture=150,.biome=ATLAS_WETLAND,.valley=0},
        {.landform=ATLAS_PLAIN,.elevation=127,.temperature=140,.moisture=150,.biome=ATLAS_GRASSLAND,.valley=255},
    };
    unsigned preserved=0;
    for(unsigned k=0;k<sizeof(protected)/sizeof(protected[0]);k++)
    {
        u16 old[SIDE];
        assert(AtlasWorld_SetGeneration(50));
        for(int x=0;x<SIDE;x++)old[x]=AtlasTerrain_BaseTile(x-SIDE/2,1000,&protected[k],TRUE);
        assert(AtlasWorld_SetGeneration(51));
        for(int x=0;x<SIDE;x++)
        {
            assert(old[x]==AtlasTerrain_BaseTile(x-SIDE/2,1000,&protected[k],TRUE));
            preserved++;
        }
    }
    printf("Gen51 preserved %u old wet/low/protected floor receipts\n",preserved);
}

static void Beach51Actual(void)
{
    assert(AtlasWorld_SetGeneration(51));
    assert(AtlasPlan_Begin(2928217779u));
    while(!AtlasPlan_Step(256)){}
    static const s32 sites[][2]={{21707291,1295947},{21524786,1915160},{11408747,2340755},{6432566,-4483206}};
    unsigned allSand=0,allGreen=0,allEdges=0;
    for(unsigned k=0;k<sizeof(sites)/sizeof(sites[0]);k++)
    {
        unsigned sand=0,green=0,edges=0,wet=0,tall=0;
        for(int dy=-24;dy<24;dy++)for(int dx=-24;dx<24;dx++)
        {
            s32 x=sites[k][0]+dx,y=sites[k][1]+dy;
            struct AtlasCell c;AtlasTerrain_Sample(x,y,&c);
            if(c.waterform){wet++;continue;}
            if(!AtlasBeachCover51_Eligible(&c))continue;
            u16 floor,sem=AtlasTiles_Describe(x,y,&floor),tile=AtlasTerrain_Tile(x,y);
            unsigned mat=(sem>>2)&3;
            assert(mat<=1&&(sem&3)==ATLAS_DRY);
            assert((tile&0xC00)==0);
            if(c.elevation<=122)assert(mat==1);
            if(mat==0&&((floor&1023)==METATILE_General_TallGrass))tall++;
            sand+=mat==1;green+=mat==0;edges+=AtlasTiles_IsSandBorder(tile&1023);
            assert(AtlasSlope_Material(AtlasTerrain_BaseTile(x,y,&c,TRUE)&1023)==mat);
            assert(tile==AtlasTerrain_Tile(x+ATLAS_WORLD_WIDTH,y));
        }
        printf("Gen51 actual coast %d,%d: sand=%u green=%u rounded edges=%u tall=%u wet=%u\n",
            sites[k][0],sites[k][1],sand,green,edges,tall,wet);
        allSand+=sand;allGreen+=green;allEdges+=edges;
    }
    assert(allSand&&allGreen&&allEdges);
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
    Beach51Policy();
    Beach51Synthetic();
    ActualCoast();
    Beach51Actual();
    puts("PASS: bounded local material ecotones, coherence, wrap and protected floors");
}
