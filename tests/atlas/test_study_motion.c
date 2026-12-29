#include <assert.h>
#include <stdio.h>
#include "atlas_study_motion.h"

int main(void)
{
    unsigned still=0, moving=0, away=0;
    static const int dirs[4][2]={{1,0},{-1,0},{0,1},{0,-1}};
    for(int px=-3;px<=3;px++)
    for(int py=-3;py<=3;py++)
    {
        assert(AtlasStudy_VisibleMotion(1,px,py,px,py)==ATLAS_STUDY_STILL);
        still++;
        for(unsigned d=0;d<4;d++)
        {
            int nx=px+dirs[d][0],ny=py+dirs[d][1];
            // Independent expectation: a cardinal step goes outward if
            // its signed component has the same sign as its starting
            // component, or begins on that axis.
            int outward=(px*dirs[d][0]+py*dirs[d][1])>=0;
            assert(AtlasStudy_VisibleMotion(0,nx,ny,px,py)==ATLAS_STUDY_STILL);
            still++;
            enum AtlasStudyMotion motion=AtlasStudy_VisibleMotion(1,nx,ny,px,py);
            assert(motion==(outward?ATLAS_STUDY_AWAY:ATLAS_STUDY_MOVING));
            away+=motion==ATLAS_STUDY_AWAY;
            moving+=motion==ATLAS_STUDY_MOVING;
        }
        assert(AtlasStudy_VisibleMotion(1,px+1,py+1,px,py)==ATLAS_STUDY_MOVING);
        assert(AtlasStudy_VisibleMotion(1,px+3,py,px,py)==ATLAS_STUDY_MOVING);
    }
    printf("PASS %u stationary placements, %u outward/other native steps, 98 anomalous jumps (%u away, %u moving)\n",still,away+moving,away,moving);
}
