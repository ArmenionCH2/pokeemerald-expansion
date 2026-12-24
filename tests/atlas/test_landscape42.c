#include "global.h"
#include "atlas_world.h"
#include "atlas_plan.h"
#include "atlas_landscape.h"
#include "atlas_tiles.h"
#include <assert.h>
#include <stdio.h>
#include <string.h>

/* Real seed locations selected before Gen42 gorge integration: lowland,
 * ordinary foothills, established mountains and a low river. The actual
 * shared fields must exist independently of a selected watery landmark. */
enum { SIDE=20, AREA=SIDE*SIDE, SITES=4 };
static const struct
{
    u32 seed;
    struct {s32 x,y;bool8 unchanged;} site[SITES];
} worlds[]={
    {2928217779u,{{9183988,-3191846,TRUE},{9601436,-3191846,FALSE},
                  {28386592,-3191846,TRUE},{23585807,-2775760,TRUE}}},
    {1571784640u,{{21289977,-3191846,TRUE},{26716800,-2340656,FALSE},
                  {134,638509,TRUE},{25870272,-2979183,TRUE}}},
    {42u,        {{6679300,-3191846,TRUE},{5009509,-3191846,FALSE},
                  {4174613,-3191846,TRUE},{5635546,-3180295,TRUE}}},
};
static struct AtlasPlanNode historical[ATLAS_PLAN_COUNT];
static struct
{
    struct AtlasCell cell;
    u16 tile,semantic;
    u8 ground;
} old[SITES][AREA];

static void Begin(u32 seed,u16 generation)
{
    assert(AtlasWorld_SetGeneration(generation));
    assert(AtlasPlan_Begin(seed));
    while(!AtlasPlan_Step(256)){}
}
static bool8 Same(const struct AtlasGroundProfile *a,const struct AtlasGroundProfile *b)
{
    return a->height==b->height && a->base==b->base && a->relief==b->relief
        && a->highland==b->highland && a->localRelief==b->localRelief && a->potential==b->potential;
}
int main(void)
{
    unsigned raised=0,terraces=0,ordinary=0,preserved=0,changedCollision=0;
    setbuf(stdout,NULL);
    for(unsigned w=0;w<sizeof worlds/sizeof *worlds;w++)
    {
        Begin(worlds[w].seed,41);
        memcpy(historical,gAtlasPlan,sizeof historical);
        u32 checksum=gAtlasPlanStats.checksum,habitat=gAtlasPlanStats.habitatChecksum;
        for(unsigned s=0;s<SITES;s++)for(unsigned i=0;i<AREA;i++)
        {
            s32 x=worlds[w].site[s].x+(s32)(i%SIDE)-SIDE/2;
            s32 y=worlds[w].site[s].y+(s32)(i/SIDE)-SIDE/2;
            struct AtlasGroundProfile g;
            struct AtlasPlanSample p;
            u16 floor;
            assert(AtlasTerrain_PreWaterProfile(x,y,&g));
            assert(!g.highland && !g.localRelief && !g.relief && !g.potential);
            assert(g.height==g.base && g.height==AtlasTerrain_GroundHeight(x,y,&p));
            old[s][i].ground=g.height;
            AtlasTerrain_Sample(x,y,&old[s][i].cell);
            old[s][i].tile=AtlasTerrain_Tile(x,y);
            old[s][i].semantic=AtlasTiles_Describe(x,y,&floor);
        }

        Begin(worlds[w].seed,42);
        assert(!memcmp(historical,gAtlasPlan,sizeof historical));
        assert(checksum==gAtlasPlanStats.checksum && habitat==gAtlasPlanStats.habitatChecksum);
        unsigned sr=0,st=0,sp=0;
        for(unsigned s=0;s<SITES;s++)for(unsigned i=0;i<AREA;i++)
        {
            s32 x=worlds[w].site[s].x+(s32)(i%SIDE)-SIDE/2;
            s32 y=worlds[w].site[s].y+(s32)(i/SIDE)-SIDE/2;
            struct AtlasGroundProfile g,again;
            struct AtlasPlanSample p;
            struct AtlasCell c;
            u16 floor;
            assert(AtlasTerrain_PreWaterProfile(x,y,&g));
            assert(g.height==AtlasTerrain_GroundHeight(x,y,&p));
            assert(g.base==old[s][i].ground && g.height>=g.base && g.height-g.base<=10);
            assert(AtlasTerrain_PreWaterProfile(x+ATLAS_WORLD_WIDTH,y,&again) && Same(&g,&again));
            assert(AtlasTerrain_PreWaterProfile(x-ATLAS_WORLD_WIDTH,y,&again) && Same(&g,&again));
            if(g.localRelief)
            {
                assert(g.highland && g.base>155 && g.base<179);
                assert(((g.relief>>4)&3)==(g.height-g.base>=6?1:0));
                sr+=g.height>g.base;
                st+=(g.relief&0x30)!=0;
            }
            else assert(g.height==g.base && !g.relief);
            AtlasTerrain_Sample(x,y,&c);
            u16 tile=AtlasTerrain_Tile(x,y),semantic=AtlasTiles_Describe(x,y,&floor);
            // Sampling/rendering a wet owner must not change the pure field.
            assert(AtlasTerrain_PreWaterProfile(x,y,&again) && Same(&g,&again));
            assert(c.waterform==old[s][i].cell.waterform);
            assert(c.biome==old[s][i].cell.biome && c.landform==old[s][i].cell.landform);
            if(worlds[w].site[s].unchanged)
            {
                assert(!g.localRelief);
                assert(!memcmp(&c,&old[s][i].cell,sizeof c));
                assert(tile==old[s][i].tile && semantic==old[s][i].semantic);
                sp++;
            }
            if(g.localRelief && !c.waterform && (c.landform==ATLAS_HILL || c.landform==ATLAS_MOUNTAIN))
            {
                unsigned rise=c.elevation>g.base?c.elevation-g.base:0;
                u8 height,tier=AtlasMountain_Profile(x,y,&c,&height);
                assert(height==c.elevation && (semantic>>8)==height);
                assert(((tier>>4)&3)==(rise>=22?3:rise>=14?2:rise>=6?1:0));
                ordinary++;
            }
            changedCollision+=(tile&0xc00)!=(old[s][i].tile&0xc00);
        }
        struct AtlasGroundProfile invalid;
        assert(!AtlasTerrain_PreWaterProfile(0,ATLAS_WORLD_HALF_HEIGHT,&invalid));
        assert(!AtlasTerrain_PreWaterProfile(0,-ATLAS_WORLD_HALF_HEIGHT-1,&invalid));
        assert(!AtlasTerrain_PreWaterProfile(0,0,NULL));
        raised+=sr;terraces+=st;preserved+=sp;
        printf("seed %u: %u physically raised foothill samples, %u terrace-tier samples, %u exact preserved lowland/mountain/river samples, macro %08x\n",
            worlds[w].seed,sr,st,sp,checksum);
    }
    assert(raised && terraces && ordinary && preserved==3*3*AREA);
    printf("PASS independent bounded pre-water landscape: %u raised, %u tier cells, %u actual grade cells, %u exact unaffected cells, %u changed local collision entries\n",
        raised,terraces,ordinary,preserved,changedCollision);
    return 0;
}
