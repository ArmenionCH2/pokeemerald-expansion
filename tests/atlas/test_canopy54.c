#include "global.h"
#include "atlas_world.h"
#include "atlas_canopy54.h"
#include "atlas_vegetation.h"
#include <assert.h>
#include <stdio.h>

static s32 Wrap54(s32 x){x%=ATLAS_WORLD_WIDTH;return x<0?x+ATLAS_WORLD_WIDTH:x;}
static u16 At(u32 seed,s32 x,s32 y,unsigned base)
{
    return AtlasCanopy54_At(seed,Wrap54(x),y,base);
}
/* Test actual nominations independently of the API's crown halo loop.
 * Traverse the complete boulder lattice, including negative latitude and
 * both sides of the wrapped longitudinal seam. */
static void CheckBoulders(u32 seed,unsigned base)
{
    for(s32 iy=-30;iy<30;iy++)for(s32 ix=-30;ix<30;ix++)
    {
        s32 bx=ix<0?ATLAS_WORLD_WIDTH/10+ix:ix;
        u32 h=(u32)bx*0x9E3779B1u ^ (u32)iy*0x85EBCA77u ^ seed ^ 0x424F554Cu;
        h=(h^(h>>16))*0x7FEB352Du;h^=h>>15;
        assert(h==AtlasCanopy54_BoulderHash(seed,bx,iy));
        if(((h>>24)&7)>=4)continue;
        s32 x=bx*10+2+(s32)(h%6),y=iy*10+2+(s32)((h>>8)%6);
        for(s32 dy=-1;dy<=1;dy++)for(s32 dx=-1;dx<=1;dx++)
            assert(!At(seed,x+dx,y+dy,base));
    }
}
static void CheckField(u32 seed,unsigned base)
{
    unsigned crown=0,pair=0,clear=0,blocks=0;
    for(s32 by=-24;by<24;by++)for(s32 bx=-24;bx<24;bx++)
    {
        unsigned mask=0;
        for(s32 y=0;y<8;y++)for(s32 x=0;x<8;x++)
        {
            s32 wx=bx*8+x,wy=by*8+y;
            u16 tile=At(seed,wx,wy,base);
            assert(tile==At(seed,wx+ATLAS_WORLD_WIDTH,wy,base));
            if(!x||x==7||!y||y==7) assert(!tile);
            if(!tile)continue;
            assert(AtlasVegetation_IsTree(tile));
            unsigned p=AtlasVegetation_Part(tile);
            s32 ax=wx-(s32)(p%3),ay=wy-(s32)(p/3);
            assert(AtlasCanopy54_BoulderClear(seed,Wrap54(ax),ay));
            unsigned first=AtlasVegetation_First(tile);
            for(s32 j=0;j<3;j++)for(s32 i=0;i<3;i++)
                assert((At(seed,ax+i,ay+j,base)&1023)==first+j*3+i);
            if(!p){mask|=1u<<((x>=4)+2*(y>=4));crown++;}
        }
        pair+=(mask&3)==3 || (mask&12)==12 || (mask&5)==5 || (mask&10)==10;
        clear+=!mask;blocks++;
    }
    assert(crown&&pair&&clear);
    CheckBoulders(seed,base);
    printf("seed%u base%u blocks%u complete crowns%u adjacent stands%u clear blocks%u\n",seed,base,blocks,crown,pair,clear);
}
int main(void)
{
    const u32 seeds[]={42,2928217779u,1571784640u};
    for(unsigned i=0;i<3;i++){CheckField(seeds[i],40);CheckField(seeds[i],55);CheckField(seeds[i],75);}
    puts("PASS Gen54 joined native crowns, clear corridors, longitudinal seam, signed latitude and protected boulder halo");
}
