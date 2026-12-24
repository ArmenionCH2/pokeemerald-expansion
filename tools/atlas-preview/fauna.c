#include "global.h"
#include "atlas_world.h"
#include "atlas_plan.h"
#include "atlas_pokemon.h"
#include "atlas_swim.h"
#include "atlas_volcano.h"
#include <stdio.h>
#include <stdlib.h>

// Sample sites per biome in each longitude third. A coprime stride avoids
// favoring polar sites while visiting each grid point at most once.
int main(int argc, char **argv)
{
    if (argc != 3 && argc != 4) return 1;
    bool8 bands=argc==4 && (!strcmp(argv[3],"range-bands") || !strcmp(argv[3],"range-bands-banks"));
    bool8 banks=argc==4 && (!strcmp(argv[3],"range-banks") || !strcmp(argv[3],"range-bands-banks"));
    bool8 ranges=bands || banks || (argc==4 && !strcmp(argv[3],"ranges"));
    bool8 active=argc==4 && (!strcmp(argv[3],"active") || !strcmp(argv[3],"strict-active"));
    bool8 strict=ranges || (argc==4 && (!strcmp(argv[3],"strict") || !strcmp(argv[3],"strict-active")));
    bool8 details=active || ranges;
    if(argc==4 && !strict && !active)return 1;
    unsigned sites = strtoul(argv[2], NULL, 10);
    if (!sites || sites>64) return 1;
    u32 seed = strtoul(argv[1], NULL, 10);
    if (!AtlasWorld_SetGeneration(34) || !AtlasPlan_Begin(seed)) return 1;
    while (!AtlasPlan_Step(256)) {}
    enum { RIVER_SITE=ATLAS_WETLAND+1, LAKE_SITE, COLD_LAKE_SITE, SITE_COUNT };
    const unsigned sectors=bands?12:3;
    unsigned seen[12][SITE_COUNT] = {0};
    unsigned count = 0;
    enum { W=384, H=192 };
    printf("sector,biome,center_x,center_y,x,y,temperature,moisture,elevation,landform,water,species_id,rarity,basin_height%s\n",details?",layer,material,tile_rejected,raw_species_id,tile_entry,valley,bank_stratum,volcano_radius,volcano_distance":"");
    for (unsigned i=0; i<W*H+ATLAS_PLAN_COUNT*(strict?2:1) && count<sites*sectors*(strict?SITE_COUNT:SITE_COUNT-1); i++)
    {
        unsigned k=(i*7919)%(W*H), sector=(k%W)/(W/sectors);
        s32 cx=(2LL*(k%W)+1)*ATLAS_WORLD_WIDTH/(2*W);
        s32 cy=(2LL*(k/W)+1)*ATLAS_WORLD_HALF_HEIGHT/H-ATLAS_WORLD_HALF_HEIGHT;
        // Narrow channels rarely intersect the global grid. Also visit
        // actual river centerlines, checking the sampled surface below.
        bool8 lakeNode=i>=W*H+ATLAS_PLAN_COUNT;
        if (lakeNode)
        {
            unsigned node=i-W*H-ATLAS_PLAN_COUNT;
            if(!(gAtlasPlan[node].basin&ATLAS_LAKE_FLAG))continue;
            cx=(u32)(node%ATLAS_PLAN_WIDTH)*ATLAS_WORLD_WIDTH/ATLAS_PLAN_WIDTH;
            cy=(node/ATLAS_PLAN_WIDTH)*(2*ATLAS_WORLD_HALF_HEIGHT/(ATLAS_PLAN_HEIGHT-1))-ATLAS_WORLD_HALF_HEIGHT;
            if(cx<48 || cx>=ATLAS_WORLD_WIDTH-48 || cy<48-ATLAS_WORLD_HALF_HEIGHT || cy>=ATLAS_WORLD_HALF_HEIGHT-48)continue;
            sector=(unsigned)cx*sectors/ATLAS_WORLD_WIDTH;
        }
        else if (i>=W*H)
        {
            unsigned node=i-W*H;
            const struct AtlasPlanNode *p=&gAtlasPlan[node];
            if (p->height<ATLAS_PLAN_SEA || p->runoff<600
             || p->parent>=ATLAS_PLAN_COUNT || p->parent==node) continue;
            u16 level;
            AtlasWater_Point(node,2,&cx,&cy,&level);
            if (cx<48 || cx>=ATLAS_WORLD_WIDTH-48 || cy<48-ATLAS_WORLD_HALF_HEIGHT
             || cy>=ATLAS_WORLD_HALF_HEIGHT-48) continue;
            sector=(unsigned)cx*sectors/ATLAS_WORLD_WIDTH;
            if (seen[sector][RIVER_SITE]>=sites) continue;
        }
        struct AtlasCell cell;
        AtlasTerrain_Sample(cx,cy,&cell);
        unsigned biome=cell.biome;
        unsigned water=cell.waterform;
        if(lakeNode && water!=ATLAS_LAKE)continue;
        if(!lakeNode && i>=W*H && water!=ATLAS_RIVER)continue;
        unsigned site=water==ATLAS_RIVER ? RIVER_SITE : water==ATLAS_LAKE ? (strict && cell.temperature<135 ? COLD_LAKE_SITE : LAKE_SITE) : biome;
        if (seen[sector][site]>=sites) continue;
        seen[sector][site]++;
        count++;
        for (s32 y=cy-48; y<cy+48; y++)
        for (s32 x=cx-48; x<cx+48; x++)
        {
            bool8 surface=AtlasPokemon_IsCandidateLayer(x,y,seed,ATLAS_LAYER_SURFACE);
            bool8 underwater=ranges && water!=ATLAS_DRY && AtlasPokemon_IsCandidateLayer(x,y,seed,ATLAS_LAYER_UNDERWATER);
            if (!surface && !underwater) continue;
            AtlasTerrain_Sample(x,y,&cell);
            // Additional dry river-margin stratum in the existing natural
            // river-center windows, not a widened or fabricated terrain gate.
            // Keep this optional so ordinary paired density remains comparable.
            bool8 bankSample=banks && water==ATLAS_RIVER && cell.waterform==ATLAS_DRY
                && cell.landform!=ATLAS_COAST && cell.landform!=ATLAS_ROCK_COAST
                && (cell.landform==ATLAS_BACKSWAMP || cell.landform==ATLAS_LEVEE
                    || (cell.valley!=255 && cell.moisture>160));
            if (bankSample) underwater=FALSE;
            else if (cell.biome!=biome || cell.waterform!=water) continue;
            if (!surface && !underwater) continue;
            unsigned actualWater=cell.waterform;
            u16 tile=0;
            if(strict || actualWater!=ATLAS_DRY)
            {
                tile=AtlasTerrain_Tile(x,y);
                if(actualWater!=ATLAS_DRY && !AtlasSwim_Water(tile))continue;
                if(strict && actualWater==ATLAS_DRY && ((tile&0x0c00)||AtlasSwim_Water(tile)))continue;
            }
            // Use the real planner basin (the terrain cell holds waterline height).
            u8 basinHeight = ATLAS_PLAN_SEA;
            if (actualWater == ATLAS_SEA && gAtlasPlanReady)
            {
                struct AtlasPlanSample plan;
                AtlasPlan_SampleDetail(x, y, &plan);
                basinHeight = plan.height;
            }
            if (underwater)
            {
                // Native dive admission requires ordinary water out to
                // radius two. This host geographic proxy ignores transient
                // occupancy, streaming readiness and local ford context.
                for (int dy=-2;dy<=2 && underwater;dy++)
                    for(int dx=-2;dx<=2;dx++)
                        if(!AtlasSwim_Water(AtlasTerrain_Tile(x+dx,y+dy)))
                        {underwater=FALSE;break;}
            }
            u16 floor;
            unsigned material=details ? (AtlasTiles_Describe(x,y,&floor)>>2)&3 : 0;
            struct AtlasVolcano volcano={0};
            if(details && actualWater==ATLAS_DRY)AtlasVolcano_Sample(x,y,&volcano);
            for (unsigned layer=0;layer<(ranges?2:1);layer++)
            {
                if ((layer==ATLAS_LAYER_SURFACE && !surface) || (layer==ATLAS_LAYER_UNDERWATER && !underwater))
                    continue;
                struct AtlasPokemonSpawn spawn;
                bool8 ok=AtlasPokemon_SelectWorldLayer(x,y,seed,&cell,layer,&spawn);
                if(strict)
                {
                    struct AtlasPokemonSpawn alias;
                    bool8 other=AtlasPokemon_SelectWorldLayer(x-ATLAS_WORLD_WIDTH,y,seed,&cell,layer,&alias);
                    if(ok!=other || (ok && (spawn.species!=alias.species || spawn.rarity!=alias.rarity || spawn.graphicsId!=alias.graphicsId)))return 2;
                }
                unsigned rawSpecies=ok?spawn.species:0;
                bool8 tileRejected=strict && ok && !AtlasPokemon_BirthTileAllowed(spawn.species,tile);
                if (tileRejected) { ok=FALSE;spawn.species=0; }
                printf("%u,%u,%d,%d,%d,%d,%u,%u,%u,%u,%u,%u,%d,%u",sector,cell.biome,cx,cy,x,y,
                       cell.temperature,cell.moisture,cell.elevation,cell.landform,cell.waterform,
                       spawn.species,ok ? (int)spawn.rarity : -1,basinHeight);
                if(details)printf(",%u,%u,%u,%u,%u,%u,%u,%u,%u",layer,material,tileRejected,rawSpecies,tile,cell.valley,bankSample,volcano.radius,volcano.distance);
                putchar('\n');
            }
        }
    }
    return fflush(stdout)!=0;
}
