#ifndef GUARD_ATLAS_GORGE_RAMP_ART_H
#define GUARD_ATLAS_GORGE_RAMP_ART_H
#include "atlas_climb.h"
#include "atlas_hydraulic.h"
#include "atlas_hydraulic_banks.h"

/* Only soften a passable floor beside proven native gorge rock, and only
 * if another passable neighbor yields a reciprocal nonzero movement grade.
 * A dry palette or a river nearby is not evidence of a ramp. */
static inline bool8 AtlasGorgeRamp_Art(const u16 *map,s32 x,s32 y,unsigned id,unsigned mat,
                                      const u16 cells[9],u16 out[4])
{
    static const s8 dx[]={0,1,0,-1},dy[]={-1,0,1,0};
    static const u8 centerSide[]={1,5,7,3};
    if (mat==1 || mat>=4 || (cells[4]&3) || ((cells[4]>>2)&3)!=mat
        || AtlasWorld_Generation()<43 || !AtlasStream_HasHydraulics()) return FALSE;
    bool8 wall=FALSE;
    for (int i=0;i<9 && !wall;i++)
        if (AtlasHydraulicBank_IsGorgeWall(cells[i]))
        {
            u16 t,s;
            if (AtlasStream_ReadLocalSemantics(map,x+i%3-1,y+i/3-1,&t,&s)
                && (t&0xFC00)==0x3400 && s==cells[i] && (t&1023)>=ATLAS_ROCK_CLIFF_FIRST
                && (t&1023)<ATLAS_ROCK_CLIFF_FIRST+47) wall=TRUE;
        }
    u16 center,sem;
    if (!wall || !AtlasStream_ReadLocalSemantics(map,x,y,&center,&sem) || sem!=cells[4]
        || center!=(0x3000|id)) return FALSE;
    for (int i=0;i<4;i++)
    {
        u16 entry,other;
        if (cells[centerSide[i]]==sem
            || !AtlasStream_ReadLocalSemantics(map,x+dx[i],y+dy[i],&entry,&other)
            || other!=cells[centerSide[i]]) continue;
        s8 grade=AtlasClimb_Grade(center,entry,sem,other,dy[i]);
        if (grade && grade==-AtlasClimb_Grade(entry,center,other,sem,-dy[i]))
        {
            for (unsigned q=0;q<4;q++)
                out[q]=AtlasSlope_QuarterStyled(mat,q,cells+q+(q>>1),TRUE);
            return (out[0]|out[1]|out[2]|out[3])!=0;
        }
    }
    return FALSE;
}
#endif
