#ifndef GUARD_ATLAS_UNDERSTORY53_H
#define GUARD_ATLAS_UNDERSTORY53_H
#include "atlas_world.h"
/* Interpolated eight-cell lattice. Its phase varies smoothly across the
 * clearing edge; neighboring tiles no longer jump between independent
 * four-tile density blocks. The world width is divisible by eight, so
 * interpolation also joins the wrapped meridian. No geography queries. */
static inline unsigned AtlasUnderstory_Clump53(u32 wx,s32 y,u32 seed)
{
    u32 gx=wx>>3,fx=wx&7,fy=(u32)y&7;
    s32 gy=y/8;
    if(y<0 && fy)--gy;
    unsigned v[4];
    for(unsigned i=0;i<4;i++)
    {
        u32 ax=gx+(i&1),ay=(u32)(gy+(s32)(i>>1));
        if(ax==ATLAS_WORLD_WIDTH/8)ax=0;
        u32 h=ax*0x85EBCA77u ^ ay*0x9E3779B1u ^ seed;
        h=(h^(h>>16))*0x7FEB352Du;
        v[i]=(h^(h>>15))>>24;
    }
    return ((v[0]*(8-fx)+v[1]*fx)*(8-fy)+(v[2]*(8-fx)+v[3]*fx)*fy)>>6;
}

#endif
