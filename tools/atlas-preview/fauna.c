#include "global.h"
#include "atlas_world.h"
#include "atlas_plan.h"
#include "atlas_pokemon.h"
#include "atlas_swim.h"
#include <stdio.h>
#include <stdlib.h>

// Sample sites per biome in each longitude third. A coprime stride avoids
// favoring polar sites while visiting each grid point at most once.
int main(int argc, char **argv)
{
    if (argc != 3 && argc != 4) return 1;
    bool8 strict=argc==4 && !strcmp(argv[3],"strict");
    if(argc==4 && !strict)return 1;
    unsigned sites = strtoul(argv[2], NULL, 10);
    if (!sites || sites>64) return 1;
    u32 seed = strtoul(argv[1], NULL, 10);
    if (!AtlasWorld_SetGeneration(34) || !AtlasPlan_Begin(seed)) return 1;
    while (!AtlasPlan_Step(256)) {}
    enum { RIVER_SITE=ATLAS_WETLAND+1, LAKE_SITE, COLD_LAKE_SITE, SITE_COUNT };
    unsigned seen[3][SITE_COUNT] = {0};
    unsigned count = 0;
    enum { W=384, H=192 };
    puts("sector,biome,center_x,center_y,x,y,temperature,moisture,elevation,landform,water,species_id,rarity,basin_height");
    for (unsigned i=0; i<W*H+ATLAS_PLAN_COUNT*(strict?2:1) && count<sites*3*(strict?SITE_COUNT:SITE_COUNT-1); i++)
    {
        unsigned k=(i*7919)%(W*H), sector=(k%W)/(W/3);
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
            sector=(unsigned)cx*3/ATLAS_WORLD_WIDTH;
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
            sector=(unsigned)cx*3/ATLAS_WORLD_WIDTH;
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
            if (!AtlasPokemon_IsCandidate(x,y,seed)) continue;
            AtlasTerrain_Sample(x,y,&cell);
            if (cell.biome!=biome || cell.waterform!=water) continue;
            if(strict || water!=ATLAS_DRY)
            {
                u16 tile=AtlasTerrain_Tile(x,y);
                if(water!=ATLAS_DRY && !AtlasSwim_Water(tile))continue;
                if(strict && water==ATLAS_DRY && ((tile&0x0c00)||AtlasSwim_Water(tile)))continue;
            }
            struct AtlasPokemonSpawn spawn;
            bool8 ok=AtlasPokemon_SelectWorld(x,y,seed,&cell,&spawn);
            if(strict)
            {
                struct AtlasPokemonSpawn alias;
                bool8 other=AtlasPokemon_SelectWorld(x-ATLAS_WORLD_WIDTH,y,seed,&cell,&alias);
                if(ok!=other || (ok && (spawn.species!=alias.species || spawn.rarity!=alias.rarity || spawn.graphicsId!=alias.graphicsId)))return 2;
            }
            u8 basinHeight = ATLAS_PLAN_SEA;
            if (water == ATLAS_SEA && gAtlasPlanReady)
            {
                struct AtlasPlanSample plan;
                AtlasPlan_SampleDetail(x, y, &plan);
                basinHeight = plan.height;
            }
            printf("%u,%u,%d,%d,%d,%d,%u,%u,%u,%u,%u,%u,%d,%u\n",sector,biome,cx,cy,x,y,
                   cell.temperature,cell.moisture,cell.elevation,cell.landform,cell.waterform,
                   spawn.species,ok ? (int)spawn.rarity : -1,basinHeight);
        }
    }
    return fflush(stdout)!=0;
}
