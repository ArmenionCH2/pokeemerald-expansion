/* Aggregate generation-36 terrain contract. These are fixed source-derived
 * geographic witnesses, not searches that can move to a different site after
 * a regression. Frozen generation-35 packed-entry receipts were generated
 * from released, immutable master bb3536a9 before editing current terrain. */
#include "global.h"
#include "atlas_world.h"
#include "atlas_plan.h"
#include "atlas_tiles.h"
#include "atlas_swim.h"
#include "atlas_climb.h"
#include "atlas_ford.h"
#include "atlas_tile_rules.h"
#include <assert.h>
#include <stdio.h>
#include <stdlib.h>

#define CHUNKS 5
#define CELLS 400
static const struct
{
    u32 seed, fingerprint;
    s32 sites[CHUNKS][2];
} samples[] = {
    {0,0xdc25bf4au,{{32978464,3617288},{32978489,3617412},{0,0},{-20,212940},{ATLAS_WORLD_WIDTH-1,212940}}},
    {2928217779u,0x32540a8fu,{{16697852,1489405},{18784916,1063690},{8766086,-2341302},{38405163,4043116},{25763878,1063970}}},
    {1704718496u,0xc9aa66f6u,{{24510878,1063970},{34230729,641458},{23377083,3191957},{24510876,1063929},{ATLAS_WORLD_WIDTH-1,-1}}},
    {3833228140u,0x683fba63u,{{29217219,-4681557},{6731316,260424},{52143,-9949457},{20037471,-212844},{12106019,-1915194}}},
};

struct Witness
{
    struct AtlasCell cell;
    u16 tile, semantic, depth;
    bool8 wet, dive, ford;
    s8 east, south;
};
static struct Witness historical[CHUNKS][CELLS];
static u16 map[35*34], backup[35*34];
static u32 fingerprint;
static unsigned changedMaterial, changedArt, changedPhysical, newGrades, boulders;
static unsigned surface[4], material[4], cliffCount, duneCount, portalCount, crownCount;
static unsigned ordinaryWaters, changedWaterHazard;

static void Feed(u32 value)
{
    for(unsigned i=0;i<4;i++)
    {
        fingerprint ^= value&255;
        fingerprint *= 16777619u;
        value >>= 8;
    }
}

static void Begin(u32 seed, unsigned gen)
{
    assert(AtlasWorld_SetGeneration(gen));
    assert(AtlasPlan_Begin(seed));
    while(!AtlasPlan_Step(256)) {}
    AtlasStream_Reset();
}

static void CheckBoulder(u16 entry, u16 semantic, s32 wx, s32 wy)
{
    assert((entry & 0xFC00) == (PACK_ELEVATION(3)|PACK_COLLISION(1)));
    assert(!(semantic&0x83) && ((semantic>>4)&7)<=3); // no water or pass; dry terrace allowed
    assert(((semantic>>2)&3)==0 || ((semantic>>2)&3)==2);
    // Every neighboring cell in the five-by-five footprint must share
    // dry level terrain, with no steep rise, shoreline or pass.
    unsigned low=255, high=0;
    u16 window[25];
    for(s32 dy=-2;dy<=2;dy++)
        for(s32 dx=-2;dx<=2;dx++)
        {
            u16 ignored;
            u16 neighbor = AtlasTiles_Describe(wx+dx,wy+dy,&ignored);
            window[(dy+2)*5+dx+2]=AtlasTerrain_Tile(wx+dx,wy+dy);
            assert((neighbor&0xFF)==(semantic&0xFF));
            unsigned height=neighbor>>8;
            if(height<low)low=height;
            if(height>high)high=height;
            // Verify padded collision and grading from a real neighboring floor.
            if(abs(dx)+abs(dy)==1)
            {
                u16 next = window[(dy+2)*5+dx+2];
                assert(!AtlasClimb_Grade(next,entry,neighbor,semantic,-dy));
                assert(!AtlasClimb_Grade(entry,next,semantic,neighbor,dy));
            }
        }
    assert(high-low<=2);
    assert(AtlasRules_CheckWorld(window,wx,wy)==ATLAS_TILE_OK);
    // A complete dry bypass around the one-cell rock is present here.
    static const unsigned ring[]={6,7,8,11,13,16,17,18};
    for(unsigned i=0;i<sizeof(ring)/sizeof(*ring);i++)
        assert(!(window[ring[i]]&0xC00));
}

/* Same byte-order and exact field order used to generate the independent
 * immutable reference. Includes packed tile IDs as well as geometry flags. */
static void SampleChunk(unsigned generation,unsigned index,s32 wx,s32 wy)
{
    s32 cx=AtlasTerrain_FloorDiv(wx,20),cy=AtlasTerrain_FloorDiv(wy,20);
    AtlasStream_Reset();
    assert(AtlasStream_Load(map,cx,cy));
    memcpy(backup,map,sizeof(map));
    for(s32 y=7;y<27;y++)
    {
        u16 row[20];
        AtlasTiles_FillRow(row,cx*20,cy*20+y-7,20);
        for(s32 x=7;x<27;x++)
        {
            s32 worldX=cx*20+x-7,worldY=cy*20+y-7;
            struct Witness w={0}, *old=&historical[index][(y-7)*20+x-7];
            struct AtlasCell alternate;
            AtlasTerrain_Sample(worldX,worldY,&w.cell);
            AtlasTerrain_Sample(worldX+ATLAS_WORLD_WIDTH,worldY,&alternate);
            assert(!memcmp(&w.cell,&alternate,sizeof(w.cell)));
            assert(w.cell.waterform<4);
            Feed(w.cell.elevation); Feed(w.cell.temperature); Feed(w.cell.moisture);
            Feed(w.cell.biome); Feed(w.cell.landform); Feed(w.cell.humidity);
            Feed(w.cell.seasonalRange); Feed(w.cell.waterform); Feed(w.cell.valley);
            u16 floor;
            assert(AtlasStream_ReadLocalSemantics(map,x,y,&w.tile,&w.semantic));
            assert(w.tile==row[x-7]);
            assert(w.tile==AtlasTerrain_Tile(worldX,worldY));
            assert(w.tile==AtlasTerrain_Tile(worldX-ATLAS_WORLD_WIDTH,worldY));
            assert(w.semantic==AtlasTiles_Describe(worldX,worldY,&floor));
            assert((w.semantic&3)==w.cell.waterform);
            unsigned id=w.tile&1023u, role=AtlasRules_Placement(w.tile);
            bool8 cliff=AtlasTiles_IsCliff(id);
            Feed(w.semantic); Feed(w.tile); Feed(AtlasRules_Attributes(w.tile)&255);
            Feed(role); Feed(cliff);
            w.wet=AtlasStream_Swimmable(map,x,y);
            assert(w.wet==AtlasSwim_Water(w.tile));
            Feed(w.wet);
            w.ford=AtlasStream_Ford(map,x,y,NULL); Feed(w.ford);
            w.depth=AtlasStream_Depth(map,x,y); w.dive=AtlasStream_Diveable(map,x,y);
            assert(w.dive==(w.depth>=ATLAS_DIVE_MIN_METERS));
            Feed(w.depth); Feed(w.dive);
            w.east=AtlasStream_Grade(map,x,y,x+1,y);
            w.south=AtlasStream_Grade(map,x,y,x,y+1);
            assert(w.east==-AtlasStream_Grade(map,x+1,y,x,y));
            assert(w.south==-AtlasStream_Grade(map,x,y+1,x,y));
            Feed((u8)w.east); Feed((u8)w.south);
            if(generation==35)
            {
                *old=w;
                continue;
            }
            // Geographic/habitat sampling and local terrain relief remain
            // exactly as in the old version. Material alone occupies bits2-3.
            assert(!memcmp(&w.cell,&old->cell,sizeof(w.cell)));
            assert((w.semantic&0xFFF3)==(old->semantic&0xFFF3));
            assert(w.depth==old->depth && w.dive==old->dive && w.ford==old->ford);
            changedWaterHazard += w.wet!=old->wet;
            changedMaterial += (w.semantic&12)!=(old->semantic&12);
            changedArt += w.tile!=old->tile;
            changedPhysical += (w.tile&0xFC00)!=(old->tile&0xFC00);
            newGrades += (w.east!=old->east)+(w.south!=old->south);
            surface[w.cell.waterform]++;
            material[(w.semantic>>2)&3]++;
            if(role==ATLAS_BOULDER)
            {
                ++boulders;
                CheckBoulder(w.tile,w.semantic,worldX,worldY);
            }
            if(cliff)
            {
                ++cliffCount;
                assert(w.tile&0xC00);
            }
            if(role==ATLAS_CROWN)
            {
                ++crownCount;
                assert((w.tile&0xFC00)==(PACK_ELEVATION(3)|PACK_COLLISION(1)));
            }
            assert((role==ATLAS_PORTAL)==((old->tile&1023)==ATLAS_CAVE_MOUTH));
            if(role==ATLAS_PORTAL)
            {
                ++portalCount;
                assert(id==(old->tile&1023u)); // no new cave identities
            }
            if(id>=ATLAS_DUNE_EDGE_FIRST && id<ATLAS_DUNE_EDGE_FIRST+ATLAS_DUNE_EDGE_COUNT)
            {
                ++duneCount;
                assert(!(w.tile&0xC00));
            }
            if(w.wet)ordinaryWaters++;
            bool8 bigBlock=role==ATLAS_CROWN||role==ATLAS_PORTAL||role==ATLAS_BOULDER||cliff||role==ATLAS_WATER_SURFACE;
            assert((w.tile&0xFC00)==(PACK_ELEVATION(3)|PACK_COLLISION(bigBlock)));
        }
    }
    assert(!memcmp(map,backup,sizeof(map)));
}

static void NaturalBoulderWitnesses(void)
{
    static const struct {s32 x,y;u32 fingerprint;} sites[]={
        {16697795,1489312,0x9f98dd2au},
        {38405137,4043085,0xcfca1328u},
    };
    for(unsigned i=0;i<sizeof(sites)/sizeof(*sites);i++)
    {
        Begin(2928217779u,35);
        u32 checksum=gAtlasPlanStats.checksum,habitat=gAtlasPlanStats.habitatChecksum;
        fingerprint=2166136261u;
        Feed(checksum);Feed(habitat);
        SampleChunk(35,0,sites[i].x,sites[i].y);
        assert(fingerprint==sites[i].fingerprint);
        assert(!AtlasVegetation_IsBoulder(AtlasTerrain_Tile(sites[i].x,sites[i].y)));
        Begin(2928217779u,36);
        assert(gAtlasPlanStats.checksum==checksum && gAtlasPlanStats.habitatChecksum==habitat);
        SampleChunk(36,0,sites[i].x,sites[i].y);
        u16 floor,sem=AtlasTiles_Describe(sites[i].x,sites[i].y,&floor);
        u16 tile=AtlasTerrain_Tile(sites[i].x,sites[i].y);
        assert(AtlasVegetation_IsBoulder(tile));
        CheckBoulder(tile,sem,sites[i].x,sites[i].y);
    }
}
int main(void)
{
    setbuf(stdout,NULL);
    for(unsigned i=0;i<sizeof(samples)/sizeof(*samples);i++)
    {
        Begin(samples[i].seed,35);
        u32 checksum=gAtlasPlanStats.checksum,habitat=gAtlasPlanStats.habitatChecksum;
        fingerprint=2166136261u;
        Feed(checksum); Feed(habitat);
        for(unsigned j=0;j<CHUNKS;j++)
            SampleChunk(35,j,samples[i].sites[j][0],samples[i].sites[j][1]);
        if(fingerprint!=samples[i].fingerprint)
            fprintf(stderr,"Released gen35 seed %u expected %08x but got %08x\n",
                samples[i].seed,samples[i].fingerprint,fingerprint);
        assert(fingerprint==samples[i].fingerprint);
        Begin(samples[i].seed,36);
        assert(gAtlasPlanStats.checksum==checksum && gAtlasPlanStats.habitatChecksum==habitat);
        for(unsigned j=0;j<CHUNKS;j++)
            SampleChunk(36,j,samples[i].sites[j][0],samples[i].sites[j][1]);
        printf("gen35 exact %u: %08x; gen36 geographic match\n",samples[i].seed,samples[i].fingerprint);
    }
    NaturalBoulderWitnesses();
    assert(surface[0]&&surface[1]&&surface[2]&&surface[3]);
    assert(material[0]&&material[1]&&material[2]&&material[3]);
    assert(changedArt&&changedMaterial && newGrades && cliffCount && duneCount && crownCount && ordinaryWaters);
    assert(boulders); // a genuine placed solid, not only synthetic tests
    printf("PASS terrain36 8,800 exact gen35 tiles + 8,800 gen36 physical/stream/row samples,"
           " materials=%u/%u/%u/%u changed materials=%u art=%u collision=%u grade=%u"
           " cliffs=%u dunes=%u crowns=%u portals=%u boulders=%u water=%u altered swim=%u\n",
           material[0],material[1],material[2],material[3],changedMaterial,changedArt,changedPhysical,newGrades,
           cliffCount,duneCount,crownCount,portalCount,boulders,ordinaryWaters,changedWaterHazard);
    assert(!changedWaterHazard);
    return 0;
}
