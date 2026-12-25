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

static u32 fingerprint;
static unsigned surface[4],cliffs,grades,depths,dives,fordCount;
static u16 map[35*34],backup[35*34];

static void Feed(u32 value)
{
    // Explicit byte order: no host struct padding or machine-endian input.
    for(unsigned i=0;i<4;i++) {fingerprint^=value&255;fingerprint*=16777619u;value>>=8;}
}

static void SampleChunk(s32 wx,s32 wy)
{
    s32 cx=AtlasTerrain_FloorDiv(wx,20),cy=AtlasTerrain_FloorDiv(wy,20);
    AtlasStream_Reset();
    assert(AtlasStream_Load(map,cx,cy));
    memcpy(backup,map,sizeof(map));
    for (s32 y=7;y<27;y++)for(s32 x=7;x<27;x++)
    {
        s32 worldX=cx*20+x-7,worldY=cy*20+y-7;
        struct AtlasCell c,alternate;
        AtlasTerrain_Sample(worldX,worldY,&c);
        AtlasTerrain_Sample(worldX+ATLAS_WORLD_WIDTH,worldY,&alternate);
        assert(!memcmp(&c,&alternate,sizeof(c)));
        assert(c.waterform<4);surface[c.waterform]++;
        Feed(c.elevation);Feed(c.temperature);Feed(c.moisture);Feed(c.biome);Feed(c.landform);
        Feed(c.humidity);Feed(c.seasonalRange);Feed(c.waterform);Feed(c.valley);
        u16 tile,semantic,floor;
        assert(AtlasStream_ReadLocalSemantics(map,x,y,&tile,&semantic));
        assert(tile==AtlasTerrain_Tile(worldX,worldY));
        assert(tile==AtlasTerrain_Tile(worldX-ATLAS_WORLD_WIDTH,worldY));
        assert(semantic==AtlasTiles_Describe(worldX,worldY,&floor));
        assert((semantic&3)==c.waterform);
        Feed(semantic);
        Feed(tile&0xFC00);
        // Preserve physical role, not art ID, palette or camera decoration.
        Feed(AtlasRules_Attributes(tile)&255);
        Feed(AtlasRules_Placement(tile));
        bool8 cliff=AtlasTiles_IsCliff(tile&1023);
        cliffs+=cliff;Feed(cliff);
        bool8 wet=AtlasStream_Swimmable(map,x,y);
        assert(wet==AtlasSwim_Water(tile));Feed(wet);
        bool8 ford=AtlasStream_Ford(map,x,y,NULL);
        fordCount+=ford;Feed(ford);
        u16 depth=AtlasStream_Depth(map,x,y);
        bool8 dive=AtlasStream_Diveable(map,x,y);
        assert(dive==(depth>=ATLAS_DIVE_MIN_METERS));
        depths+=!!depth;dives+=dive;Feed(depth);Feed(dive);
        s8 gx=AtlasStream_Grade(map,x,y,x+1,y),gy=AtlasStream_Grade(map,x,y,x,y+1);
        assert(gx==-AtlasStream_Grade(map,x+1,y,x,y));
        assert(gy==-AtlasStream_Grade(map,x,y+1,x,y));
        grades+=(gx!=0)+(gy!=0);Feed((u8)gx);Feed((u8)gy);
    }
    assert(!memcmp(map,backup,sizeof(map)));
}

int main(void)
{
    setbuf(stdout,NULL);
    // Fixed seed, fixed windows rather than search queries that could silently
    // select a different site following a geometry regression. All generations
    // are sampled under their actual planner. Generation 34's named river/lake/
    // sea, volcanic shoulder and land witnesses are sourced from existing native
    // and habitat test receipts. Earlier worlds may put different terrain there.
    static const s32 sites[][2]={
        {29217219,-4681557},{6731316,260424},{52143,-9949457},
        {20037471,-212844},{12106019,-1915194},{4122308,1823196},
        {0,212940},{ATLAS_WORLD_WIDTH-1,212940}
    };
    // Frozen physical-only witness from released master ebf62d48. Deliberate
    // geometry changes belong in a new generation, not a rewrite of old values.
    static const u32 baseline[]={
        0x334444e9u, 0xb5928152u, 0xe3fef149u, 0xff4ca248u,
        0xa34ecdf9u, 0xc1fa6c96u, 0x39df80abu, 0xe2555c6fu,
        0x722eb68fu, 0xf9a80f8au, 0xa562f93bu, 0xe3cc4574u,
        0xb16efcadu, 0xb3c8ae76u, 0x3f08dbbcu, 0x8425bd43u,
        0x504ef29eu, 0x16e20c2du, 0x3b45a218u, 0x85f0dbbfu,
        0xa01492eau, 0xad00eab9u, 0x99aeb314u, 0xe4d705dbu,
        0xd5b0be47u, 0xa8370954u, 0x67228e95u, 0x24ade632u,
        0x39c33f17u, 0x66af231eu, 0xc2362ba5u, 0x1b32f7b6u,
        // Gen35 physical witness from immutable master bb3536a9.
        0x7ed2fda5u,
        // Gen36 physical witness from immutable master 4dacddbb.
        0x247fcfdeu,
        // Gen37 physical witness from immutable master a518e210.
        0x3d5e5a33u,
        // Gen38 physical witness from immutable master 5f37bb8e.
        0x4160fa8cu,
        // Gen39 physical witness from immutable master e260c572.
        0x1226b1e9u,
        // Gen40 physical witness from immutable master de1bdfee.
        0x5d5454a2u,
        // Gen41 physical witness from immutable master c2e0e761.
        0x8815e857u,
        // Gen42 physical witness from immutable master 5404447d.
        0x4a27b376u,
        // Gen43 physical witness from immutable master 85acc984.
        0x487018d3u,
        // Gen44 physical witness from immutable master 2395d46e.
        0xa0cf7834u,
        // Gen45 physical witness from immutable master 181654ba.
        0xc4c53fe1u,
        // Gen46 physical witness from immutable master 0edb1f6e.
        0x449cbda2u,
        // Gen47 physical witness from immutable master c0c84d8e.
        0x77f9d26fu,
        // Gen48 physical witness from immutable master 196237c9.
        0x601092d0u,
        // Gen49 physical witness from immutable master 85862073.
        0x6bf7940du,
        // Gen50 physical witness from immutable master 1e42e1c4.
        0xf0cf8bfeu,
        // Gen51 physical witness from immutable master 164f1994.
        0x1b3deb3bu,
        // Gen52 physical witness from immutable master 94dc46c6.
        0xfd4edc5cu,
        // Gen53 physical witness from immutable master d8f7d679.
        0xc809af89u,
    };
    for(unsigned generation=3;generation<=53;generation++)
    {
        assert(AtlasWorld_SetGeneration(generation));
        assert(AtlasPlan_Begin(3833228140u));
        while(!AtlasPlan_Step(256)){}
        fingerprint=2166136261u;
        Feed(generation);Feed(gAtlasPlanStats.checksum);Feed(gAtlasPlanStats.habitatChecksum);
        for(unsigned i=0;i<sizeof(sites)/sizeof(*sites);i++)SampleChunk(sites[i][0],sites[i][1]);
        if(fingerprint!=baseline[generation-3])fprintf(stderr,"physical generation %u changed: %08x vs %08x\n",
            generation,fingerprint,baseline[generation-3]);
        assert(fingerprint==baseline[generation-3]);
    }
    assert(surface[ATLAS_DRY] && surface[ATLAS_RIVER] && surface[ATLAS_LAKE] && surface[ATLAS_SEA]);
    assert(cliffs && grades && depths && dives);
    printf("PASS 51 historical generations (163200 physical tiles), dry=%u sea=%u river=%u lake=%u cliff=%u graded edges=%u swim depth=%u dive=%u ford=%u\n",
        surface[0],surface[1],surface[2],surface[3],cliffs,grades,depths,dives,fordCount);
}
