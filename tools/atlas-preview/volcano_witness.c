#include "global.h"
#include "atlas_world.h"
#include "atlas_plan.h"
#include "atlas_geo.h"
#include "atlas_pokemon.h"
#include "atlas_swim.h"
#include "atlas_volcano.h"
#include <stdio.h>
#include <stdlib.h>

/* Bounded host geographic samples, not native actor sightings.
 * Survey mode visits each real plan volcano once, sampling disjoint 65x65
 * cardinal windows at four radii, the crater center, and outside controls.
 * Query replays exact candidate coordinates; GEO mode searches ordinary
 * teleporter destinations and nearby terrain for a reproducible native tour. */
static bool8 valid(s32 x,s32 y)
{
    return x>=0 && x<ATLAS_WORLD_WIDTH && y>=-ATLAS_WORLD_HALF_HEIGHT+2 && y<ATLAS_WORLD_HALF_HEIGHT-2;
}
static s32 wrap(s32 x)
{
    x%=ATLAS_WORLD_WIDTH;return x<0?x+ATLAS_WORLD_WIDTH:x;
}
static bool8 row(u32 seed,unsigned generation,int group,s32 cx,s32 cy,s32 x,s32 y,unsigned layer)
{
    x=wrap(x);
    if(!valid(x,y)||!AtlasPokemon_IsCandidateLayer(x,y,seed,layer))return FALSE;
    struct AtlasCell c;struct AtlasVolcano v={0};
    AtlasTerrain_Sample(x,y,&c);
    unsigned zone=0;
    if(AtlasVolcano_Sample(x,y,&v))zone=v.distance<v.radius/4?2:1;
    u8 basin=ATLAS_PLAN_SEA;
    if(c.waterform==ATLAS_SEA){struct AtlasPlanSample p;AtlasPlan_SampleDetail(x,y,&p);basin=p.height;}
    struct AtlasPokemonSpawn current={0},old={0},other={0};
    bool8 ok=AtlasPokemon_SelectWorldLayer(x,y,seed,&c,layer,&current);
    bool8 previous=AtlasPokemon_SelectBasinLayer(x,y,seed,&c,basin,layer,&old);
    bool8 wrapped=AtlasPokemon_SelectWorldLayer(x-ATLAS_WORLD_WIDTH,y,seed,&c,layer,&other);
    if(ok!=wrapped || (ok&&(current.species!=other.species||current.rarity!=other.rarity||current.graphicsId!=other.graphicsId)))
    {fprintf(stderr,"wrap mismatch at %d,%d\n",x,y);exit(2);}
    u16 tile=AtlasTerrain_Tile(x,y);
    bool8 dryPass=!c.waterform && !(tile&0x0c00) && !AtlasSwim_Water(tile);
    bool8 accepted=ok && AtlasPokemon_BirthTileAllowed(current.species,tile) && dryPass && layer==0;
    printf("%u,%u,%d,%d,%d,%d,%d,%u,%u,%d,%d,%u,%u,%u,%u,%u,%u,%u,%u,%u,%u,%u,%u,%u,%u,%u,%u,%u\n",
        seed,generation,group,cx,cy,x,y,layer,zone,v.x,v.y,v.radius,v.distance,v.uplift,c.waterform,c.biome,c.landform,c.temperature,c.moisture,c.elevation,c.valley,tile,dryPass,accepted,
        previous?old.species:0,ok?current.species:0,previous?old.rarity:255,ok?current.rarity:255);
    return TRUE;
}
static void window(u32 seed,unsigned generation,int group,s32 cx,s32 cy,unsigned rad)
{
    for(s32 y=cy-(s32)rad;y<=cy+(s32)rad;y++)
        for(s32 x=cx-(s32)rad;x<=cx+(s32)rad;x++)
            row(seed,generation,group,cx,cy,x,y,ATLAS_LAYER_SURFACE);
}
int main(int argc,char **argv)
{
    if(argc<4||argc>6){fputs("usage: volcano_witness seed generation survey|query|geo [count radius]\n",stderr);return 1;}
    u32 seed=strtoul(argv[1],NULL,10);unsigned generation=strtoul(argv[2],NULL,10);
    if(generation<ATLAS_GENERATION_LEGACY||generation>ATLAS_GENERATION_VERSION||
        !AtlasWorld_SetGeneration(generation)||!AtlasPlan_Begin(seed))return 1;
    while(!AtlasPlan_Step(256)){}
    puts("seed,generation,group,center_x,center_y,x,y,layer,zone,volcano_x,volcano_y,radius,distance,uplift,water,biome,landform,temperature,moisture,elevation,valley,tile_entry,dry_pass,accepted,baseline_species_id,species_id,baseline_rarity,rarity");
    if(argc==4&&!strcmp(argv[3],"survey"))
    {
        unsigned sites=0;
        for(unsigned id=0;id<ATLAS_PLAN_COUNT;id++)
        {
            struct AtlasVolcano v;
            if(!AtlasVolcano_Site(id,&v))continue;
            sites++;
            window(seed,generation,id,v.x,v.y,32);
            for(unsigned d=0;d<4;d++)
            {
                static const s8 dx[]={0,1,0,-1},dy[]={1,0,-1,0};
                const unsigned offsets[]={v.radius/8,v.radius/4,v.radius/2,3*v.radius/4,v.radius+128};
                for(unsigned k=0;k<sizeof(offsets)/sizeof(*offsets);k++)
                    window(seed,generation,id,v.x+dx[d]*(s32)offsets[k],v.y+dy[d]*(s32)offsets[k],32);
            }
        }
        fprintf(stderr,"seed %u generation %u: %u real volcano sites; %u deterministic windows\n",seed,generation,sites,sites*21);
    }
    else if(argc==4&&!strcmp(argv[3],"query"))
    {
        int group,count;unsigned layer;s32 x,y;
        while((count=scanf("%d %d %d %u",&group,&x,&y,&layer))==4)
        {
            if(!valid(x,y)||layer>1||!row(seed,generation,group,x,y,x,y,layer))return 1;
        }
        if(count!=EOF)return 1;
    }
    else if(argc==6&&!strcmp(argv[3],"geo"))
    {
        unsigned n=strtoul(argv[4],NULL,10),rad=strtoul(argv[5],NULL,10);
        if(!n||n>64||rad>256)return 1;
        for(unsigned i=0;i<n;i++)
        {
            unsigned step=0;AtlasGeo_Begin(ATLAS_GEO_VOLCANO);
            while(step<ATLAS_GEO_SEARCH_STEPS&&!AtlasGeo_Step())step++;
            if(gAtlasGeoStatus!=1)break;
            fprintf(stderr,"geo #%u %d,%d\n",i+1,gAtlasGeoResult.x,gAtlasGeoResult.y);
            window(seed,generation,i+1,gAtlasGeoResult.x,gAtlasGeoResult.y,rad);
        }
    }
    else return 1;
    return fflush(stdout)!=0;
}
