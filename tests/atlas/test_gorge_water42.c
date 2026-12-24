/* Independent engine ownership check. The actual carrier is discovered
 * through ordinary terrain preparation; only after natural admission is
 * its dry gorge marker toggled in this host test to isolate its effect.
 * No fixture is installed in an emulator or a gameplay world. */
#include "../../src/atlas_water.c"
#include "atlas_hydraulic.h"
#include <assert.h>
#include <stdio.h>

struct Observation {u8 water,surface,valley,height,wetness,role;};
static struct Observation Read(s32 x,s32 y)
{
    struct AtlasPlanSample plan;
    u8 ground=AtlasTerrain_GroundHeight(x,y,&plan);
    struct AtlasBankProfile bank;
    struct Observation result={0};
    result.water=AtlasWater_SampleBank(x,y,ground,&plan,&result.surface,&result.valley,&bank);
    result.height=bank.height;result.wetness=bank.wetness;result.role=bank.cascade;
    return result;
}
static struct Observation marked[101*49];

int main(void)
{
    assert(AtlasWorld_SetGeneration(42));
    assert(AtlasPlan_Begin(2928217779u));
    while(!AtlasPlan_Step(256)){}
    const s32 px=27554403,py=-165318;
    unsigned warm=0;
    while(!AtlasWater_Prewarm(px,py))assert(++warm<30000);
    unsigned found=0;
    for(unsigned i=0;i<sPieceCount;i++)
    {
        struct AtlasGorge gorge;
        if(!AtlasWater_GorgeProbe(px,py,i,&gorge))continue;
        struct AtlasSmallFall fall;
        assert(!AtlasWater_SmallFallProbe(px,py,i,&fall));
        struct RiverPiece *p=&sPieces[i];
        unsigned walls=0,benches=0,ramps=0,flanks=0,wet=0,changed=0,unchangedOutside=0;
        for(int dy=-50;dy<=50;dy++)for(int dx=-24;dx<=24;dx++)
        {
            struct Observation a=Read(gorge.x+dx,gorge.y+dy);
            marked[(dy+50)*49+dx+24]=a;
            walls+=a.role==ATLAS_GORGE_WALL;benches+=a.role==ATLAS_GORGE_BENCH;
            ramps+=a.role==ATLAS_GORGE_RAMP;flanks+=a.role==ATLAS_GORGE_FLANK;
            wet+=a.water!=ATLAS_DRY;
        }
        assert(walls&&benches&&ramps&&flanks&&wet);
        u16 flags=p->widthB;p->widthB&=~SMALL_FALL_MASK;
        s32 dx=gorge.bx-gorge.ax,dy=gorge.by-gorge.ay;
        s64 length=(s64)dx*dx+(s64)dy*dy;
        int scale=dx<0?-dx:dx;if((dy<0?-dy:dy)>scale)scale=dy<0?-dy:dy;
        for(int yy=-50;yy<=50;yy++)for(int xx=-24;xx<=24;xx++)
        {
            struct Observation a=marked[(yy+50)*49+xx+24],old=Read(gorge.x+xx,gorge.y+yy);
            assert(a.water==old.water && a.wetness==old.wetness);
            if(a.water)assert(a.surface==old.surface);
            else changed+=a.height!=old.height;
            /* Far from the accepted 80-tile longitudinal corridor, no
             * fitted height, domain or relief-cap label may change. One
             * tile tolerance accommodates integer projection rounding. */
            s64 projected=((s64)xx*dx+(s64)yy*dy)*scale;
            if(projected>41*length || projected< -41*length)
            {
                assert(!memcmp(&a,&old,sizeof(a)));unchangedOutside++;
            }
        }
        p->widthB=flags;
        assert(changed&&unchangedOutside);
        unsigned previous=255;
        for(unsigned j=0;j<=128;j++)
        {
            s32 x=gorge.ax+(s64)dx*j/128,y=gorge.ay+(s64)dy*j/128;
            struct AtlasCell a,b;
            AtlasTerrain_Sample(x,y,&a);AtlasTerrain_Sample(x+ATLAS_WORLD_WIDTH,y,&b);
            assert(!memcmp(&a,&b,sizeof a));
            assert(a.waterform==ATLAS_RIVER && a.elevation<=previous);
            assert(!AtlasHydraulic_LandformRole(&a));
            previous=a.elevation;
        }
        printf("natural gorge %d,%d: %u walls, %u benches, %u ramp cells, %u flanks; %u changed dry, %u exact outside corridor\n",
               gorge.x,gorge.y,walls,benches,ramps,flanks,changed,unchangedOutside);
        found++;
    }
    assert(found);
    printf("PASS gen42 natural gorge carrier: exact wet forms, surfaces and ecological moisture in %u comparisons; continuous 129-point ordinary river, longitude replay and unchanged outer fitting (%u preparation steps)\n",
           found*101*49,warm);
}
