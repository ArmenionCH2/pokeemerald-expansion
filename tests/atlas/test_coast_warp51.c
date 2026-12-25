/* Independent integer shear bounds, inversion and periodicity contract. */
#include "global.h"
#include "atlas_coast_shape51.h"
#include <assert.h>
#include <stdio.h>
#include <stdlib.h>
static s32 Wrap(s32 x){x%=ATLAS_WORLD_WIDTH;if(x<0)x+=ATLAS_WORLD_WIDTH;return x;}
int main(void)
{
 u32 count=0;
 for(u32 seed=0;seed<16;seed++)
 for(int region=0;region<12;region++)
 {
  s32 vx=(region*3432107u+seed*17331u)%ATLAS_WORLD_WIDTH;
  s32 vy=-ATLAS_WORLD_HALF_HEIGHT+100+region*1600000;
  if(region==0)vx=ATLAS_WORLD_WIDTH-2048;
  for(int i=0;i<8192;i++)
  {
   s32 x=Wrap(vx+i),y=vy+i;
   s32 a=AtlasCoast51_Wave(seed,y,0x434F5645u,FALSE);
   s32 b=AtlasCoast51_Wave(seed,x,0x48454144u,TRUE);
   assert(abs(a)<=16&&abs(b)<=16);
   assert(abs(a-AtlasCoast51_Wave(seed,y+1,0x434F5645u,FALSE))<=1);
   assert(abs(b-AtlasCoast51_Wave(seed,Wrap(x+1),0x48454144u,TRUE))<=1);
   assert(b==AtlasCoast51_Wave(seed,x+ATLAS_WORLD_WIDTH,0x48454144u,TRUE));
   s32 wx,wy,xx,yy;
   AtlasCoast51_Warp(seed,x,y,&wx,&wy);
   AtlasCoast51_Warp(seed,x-ATLAS_WORLD_WIDTH,y,&xx,&yy);assert(wx==xx&&wy==yy);
   s32 undoY=wy-AtlasCoast51_Wave(seed,wx,0x48454144u,TRUE);
   s32 undoX=Wrap(wx-AtlasCoast51_Wave(seed,undoY,0x434F5645u,FALSE));
   assert(undoX==x&&undoY==y);
   AtlasCoast51_WarpWeighted(seed,x,y,0,&xx,&yy);assert(xx==x&&yy==y);
   for(unsigned w=1;w<=16;w++){
     AtlasCoast51_WarpWeighted(seed,x,y,w,&xx,&yy);
     s32 shift=xx-x;
     if(shift>ATLAS_WORLD_WIDTH/2)shift-=ATLAS_WORLD_WIDTH;
     if(shift<-ATLAS_WORLD_WIDTH/2)shift+=ATLAS_WORLD_WIDTH;
     assert(abs(shift)<=w && abs(yy-y)<=w);
     if(w==16)assert(xx==wx&&yy==wy);
   }
   count++;
  }
 }
 printf("PASS %u seeded periodic warp samples: exact inverse, adjacent offsets <=1, bounded +/-16, signed polar latitude and longitude seam\n",count);
 return 0;
}
