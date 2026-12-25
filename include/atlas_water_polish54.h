#ifndef GUARD_ATLAS_WATER_POLISH54_H
#define GUARD_ATLAS_WATER_POLISH54_H
#include "atlas_shore.h"

/* Stock Route109/118 have two native animated convex sand corners,
 * 0x145 (N+E land) and 0x146 (N+W land). Both keep an exactly
 * three-quadrant fringe and the opposite open-water corner. Do not
 * extend by rotation to unsupported native topology. Ignore only the
 * diagonals hidden behind a closed cardinal, as the stock renderer
 * does. Every genuinely dry neighbor must be sand; a grass, cliff or
 * snow corner uses the existing per-quarter bank compositor. */
static inline unsigned AtlasWaterPolish54_ConvexSandRole(u8 mask,const u16 cells[9])
{
    unsigned role=0;
    if((mask&0x4F)==0x4C)role=0x145;
    else if((mask&0x2F)==0x26)role=0x146;
    if(!role)return 0;
    for(unsigned i=0;i<9;i++)
    {
        u16 s=cells[i];
        if(i!=4 && !(s&3)
            && (((s>>2)&3)!=1 || ((s>>4)&7)==6))return 0;
    }
    return role;
}
#endif
