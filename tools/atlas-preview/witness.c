#include "global.h"
#include "atlas_world.h"
#include "atlas_plan.h"
#include "atlas_geo.h"
#include "atlas_pokemon.h"
#include "atlas_swim.h"
#include <stdio.h>
#include <stdlib.h>

/* Bounded host-only geographic witness search. Stdin mode: group x y radius
 * layer (0 surface, 1 underwater). Radius 0 replays a certified coordinate.
 * Optional command-line GEO mode searches up to 64 ordinary destinations.
 * These are real planner/terrain/selector candidates, NOT native admissions. */

static void scan(u32 seed,s32 cx,s32 cy,unsigned rad,unsigned layer,int group)
{
    for(s32 y=cy-(s32)rad;y<=cy+(s32)rad;y++)
    for(s32 x=cx-(s32)rad;x<=cx+(s32)rad;x++){
        if(y<-ATLAS_WORLD_HALF_HEIGHT+2||y>=ATLAS_WORLD_HALF_HEIGHT-2)continue;
        s32 wx=x%ATLAS_WORLD_WIDTH;if(wx<0)wx+=ATLAS_WORLD_WIDTH;
        if(!AtlasPokemon_IsCandidateLayer(wx,y,seed,layer))continue;
        struct AtlasCell c;AtlasTerrain_Sample(wx,y,&c);
        if(layer && !c.waterform)continue;
        struct AtlasPokemonSpawn s;
        if(!AtlasPokemon_SelectWorldLayer(wx,y,seed,&c,layer,&s))continue;
        u16 tile=AtlasTerrain_Tile(wx,y);
        if(c.waterform){
            if(!AtlasSwim_Water(tile))continue;
            if(layer){
                bool8 pass=TRUE;
                for(s32 dy=-2;dy<=2&&pass;dy++)for(s32 dx=-2;dx<=2;dx++)
                    if(!AtlasSwim_Water(AtlasTerrain_Tile(wx+dx,y+dy))){pass=FALSE;break;}
                if(!pass)continue;
            }
        }else if((tile&0x0c00)||AtlasSwim_Water(tile))continue;
        if(!AtlasPokemon_BirthTileAllowed(s.species,tile))continue;
        u8 basin=ATLAS_PLAN_SEA;
        if(c.waterform==ATLAS_SEA){struct AtlasPlanSample p;AtlasPlan_SampleDetail(wx,y,&p);basin=p.height;}
        printf("%d,%d,%d,%d,%d,%u,%u,%u,%u,%u,%u,%u,%u,%u,%u,%u,%u\n",group,cx,cy,wx,y,layer,s.species,c.waterform,c.biome,c.landform,c.temperature,c.moisture,c.elevation,c.valley,tile,s.rarity,basin);
    }
}
int main(int argc,char **argv){
    if(argc!=2 && argc!=5){fputs("usage: witness seed [geo count radius]\n",stderr);return 1;}
    u32 seed=strtoul(argv[1],NULL,10);
    if(!AtlasWorld_SetGeneration(34)||!AtlasPlan_Begin(seed))return 1;
    while(!AtlasPlan_Step(256)){}
    puts("group,center_x,center_y,x,y,layer,species_id,water,biome,landform,temperature,moisture,elevation,valley,tile_entry,rarity,basin_height");
    if(argc==2){
        s32 x,y;unsigned rad,layer;int group;
        int count;
        while((count=scanf("%d %d %d %u %u",&group,&x,&y,&rad,&layer))==5){
            if(x<0||x>=ATLAS_WORLD_WIDTH||y<-ATLAS_WORLD_HALF_HEIGHT||y>=ATLAS_WORLD_HALF_HEIGHT||rad>256||layer>1)return 1;
            scan(seed,x,y,rad,layer,group);
        }
        if(count!=EOF)return 1;
    }else {
        unsigned geo=strtoul(argv[2],NULL,10),n=strtoul(argv[3],NULL,10),rad=strtoul(argv[4],NULL,10);
        if(geo>=ATLAS_GEO_COUNT||!n||n>64||rad>256)return 1;
        for(unsigned i=0;i<n;i++){unsigned steps=0;AtlasGeo_Begin(geo);while(steps<6000&&!AtlasGeo_Step())steps++;if(gAtlasGeoStatus!=1)break;
            fprintf(stderr,"geo %u #%u %d,%d\n",geo,i+1,gAtlasGeoResult.x,gAtlasGeoResult.y);
            scan(seed,gAtlasGeoResult.x,gAtlasGeoResult.y,rad,0,i+1);
        }
    }
    return fflush(stdout)!=0;
}
