/* Revisit two independently discovered production outlets. No inserted river
 * or test-only terrain. Probe and classification must survive cache eviction,
 * a longitude wrap and an unrelated generation switching through the cache. */
#include "../../src/atlas_water.c"
#include "atlas_hydraulic.h"
#include "atlas_swim.h"
#include <assert.h>
#include <stdio.h>

enum { RADIUS=14 };
struct Receipt {u32 hash; unsigned aligned,wet,walls,passable,grade,steps;};
static void Begin(u32 seed,unsigned gen)
{
    assert(AtlasWorld_SetGeneration(gen) && AtlasPlan_Begin(seed));
    while(!AtlasPlan_Step(256)){}
}
static struct Receipt Record(s32 queryX,s32 queryY)
{
    struct Receipt result={.hash=2166136261u};
    while(!AtlasWater_Prewarm(queryX,queryY))assert(++result.steps<30000);
    unsigned match=0;
    for(unsigned i=0;i<AtlasWater_SmallFallCandidates(queryX,queryY);i++)
    {
        struct AtlasSmallFall f;struct AtlasGorge g;
        if(!AtlasWater_SmallFallProbe(queryX,queryY,i,&f))continue;
        if(queryX!=f.x || queryY!=f.y)continue;
        assert(AtlasWater_GorgeProbe(queryX,queryY,i,&g));match++;
        assert(f.rows==1+f.top-f.bottom && f.top>f.bottom);
        const struct RiverPiece *p=&sPieces[i];const struct RockOutlet *outlet=Outlet(sActive,i);
        assert(outlet && g.y==f.y+f.rows+OUTLET_RAMP_OFFSET);
        int prevLo=0,prevHi=0;
        for(int row=-15;row<=f.rows+14;row++)
        {
            int y=f.y+row,bx=sBucketX*WATER_BUCKET,by=sBucketY*WATER_BUCKET;
            int nx=AxisAt(p,y-by)+bx; // Before local alignment.
            int lo=999,hi=-999;bool8 seen=FALSE,finished=FALSE;
            for(int xx=-RADIUS;xx<=RADIUS;xx++)
            {
                int x=nx+xx;struct AtlasCell c;
                AtlasTerrain_Sample(x,y,&c);
                u16 tile=AtlasTerrain_Tile(x,y);
                u32 sig=((u32)c.waterform<<24)|((u32)c.landform<<16)|tile;
                result.hash=(result.hash^sig)*16777619u;
                result.hash=(result.hash^c.elevation)*16777619u;
                assert(AtlasWater_HeadwaterNear(x,y,0)==(c.waterform==ATLAS_RIVER));
                unsigned wet=c.waterform==ATLAS_RIVER;
                if(wet)
                {
                    assert(!finished);if(!seen)lo=x;seen=TRUE;hi=x;result.wet++;
                    struct AtlasGroundProfile ground;
                    assert(AtlasTerrain_PreWaterProfile(x,y,&ground) && ground.height>=c.elevation);
                    if(row>=0 && row<f.rows)
                        assert(c.landform==(row?ATLAS_SMALL_FALL_FACE:ATLAS_SMALL_FALL_LIP)
                            && c.elevation==f.top-row && (tile&0xc00));
                    if(row==f.rows)assert(c.landform==ATLAS_SMALL_FALL_FOOT && AtlasSwim_Water(tile));
                }
                else
                {
                    if(seen)finished=TRUE;
                    if(c.landform==ATLAS_GORGE_WALL){assert(tile&0xc00);result.walls++;}
                    if(c.landform==ATLAS_GORGE_BENCH){assert(!(tile&0xc00));result.passable++;}
                    if(c.landform==ATLAS_GORGE_RAMP)result.grade++;
                }
                bool8 original=PieceNear(p,x-bx,y-by,p->width);
                if(wet!=original)
                {
                    /* No width change outside the bounded approach+exit,
                     * nor a distant strip of unrelated new water. */
                    assert(row> -12 && row<f.rows+11 && xx>=-6 && xx<=6);
                    result.aligned++;
                }
            }
            assert(seen);
            if(row> -15)assert(lo<=prevHi && hi>=prevLo);
            prevLo=lo;prevHi=hi;
            if(row>=-3 && row<=f.rows+2)
                assert(lo==f.x-f.width/2 && hi==lo+f.width-1);
            if(row>=0 && row<f.rows)
                for(int d=-1;d<=1;d+=2)
                {
                    int edge=d<0?lo-1:hi+1;struct AtlasCell c;struct AtlasGroundProfile ground;
                    AtlasTerrain_Sample(edge,y,&c);
                    assert(c.landform==ATLAS_GORGE_WALL && !c.waterform && (AtlasTerrain_Tile(edge,y)&0xc00));
                    assert(AtlasTerrain_PreWaterProfile(edge,y,&ground) && c.elevation==ground.height);
                }
        }
        assert(result.wet && result.walls && result.passable && result.grade);
        printf("seed %u lip (%d,%d), %ux%u %u->%u : %u local rerouted tiles, %u D8, %u benches, %u ramp, max GBA scratch %zu/%zu\n",
            gAtlasWorldSeed,f.x,f.y,f.width,f.rows,f.top,f.bottom,result.aligned,result.walls,result.passable,result.grade,
            sizeof(struct OutletPreparation),sizeof(struct CreekLine));
    }
    assert(match==1);return result;
}
/* Measure the bedrock independently, not the fitted bank. The evidence
 * includes ordinary DRY hills tens of cells outside the river's waterline.
 * Reconstructing the same seed in gen42 isolates this specific new uplift. */
enum { TERRAIN_W=97, TERRAIN_H=73 };
static struct AtlasGroundProfile oldTerrain[TERRAIN_H][TERRAIN_W];
static unsigned CompareBedrock(s32 x,s32 y,bool8 historical)
{
    unsigned raised=0,outer=0;
    for(unsigned j=0;j<TERRAIN_H;j++)for(unsigned i=0;i<TERRAIN_W;i++)
    {
        s32 wx=x+(int)i-TERRAIN_W/2,wy=y+(int)j-TERRAIN_H/2;
        struct AtlasGroundProfile g;
        assert(AtlasTerrain_PreWaterProfile(wx,wy,&g));
        if(historical){oldTerrain[j][i]=g;assert(!g.bedrockDrop);continue;}
        struct AtlasGroundProfile old=oldTerrain[j][i];
        assert(old.base==g.base && old.localRelief==g.localRelief && old.highland==g.highland);
        assert(g.height>=old.height && g.height<=old.height+6);
        if(g.height==old.height)continue;
        assert(old.localRelief && old.base>=156 && old.base<179);
        raised++;
        if(i<17 || i>TERRAIN_W-18)
        {
            struct AtlasCell c; AtlasTerrain_Sample(wx,wy,&c);
            if(!c.waterform)outer++;
        }
    }
    if(!historical){assert(raised && outer);printf("pre-water sill: %u uplifted cells, %u independent dry outliers\n",raised,outer);}
    return raised;
}
static void Check(u32 seed,s32 x,s32 y)
{
    Begin(seed,43);struct Receipt a=Record(x,y);
    /* Evict every cache including carrier descriptors, then sample by
     * wrapped longitude before any ordinary visit. */
    for(int k=1;k<=5;k++){int wx=x+4096*k;while(!AtlasWater_Prewarm(wx,y)){}}
    assert(!AtlasWater_SmallFallCandidates(x,y));
    struct AtlasCell c;AtlasTerrain_Sample(x+ATLAS_WORLD_WIDTH,y,&c);
    assert(c.landform==ATLAS_SMALL_FALL_LIP);struct Receipt b=Record(x,y);
    assert(a.hash==b.hash && a.aligned==b.aligned);
    /* Old saves retain the naturally narrower headwater -- not the new art. */
    Begin(seed,42);CompareBedrock(x,y,TRUE);while(!AtlasWater_Prewarm(x,y)){}
    for(unsigned i=0;i<AtlasWater_SmallFallCandidates(x,y);i++)
    {struct AtlasSmallFall f;assert(!AtlasWater_SmallFallProbe(x,y,i,&f));}
    AtlasTerrain_Sample(x,y,&c);assert(c.landform!=ATLAS_SMALL_FALL_LIP);
    Begin(seed,43);CompareBedrock(x,y,FALSE);struct Receipt again=Record(x,y);assert(a.hash==again.hash);
}
int main(void)
{
    Check(2928217779u,27546586,-124463);
    Check(1571784640u,5850949,-753170);
    puts("PASS generation43 natural alignment, raw walls, cardinal full-width connections, cold cache and frozen gen42");
}
