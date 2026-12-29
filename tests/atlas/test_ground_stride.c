#include <assert.h>
#include <stdio.h>
#include "../../include/atlas_ground_stride.h"

int main(void)
{
    unsigned distance=0,pulses=0,plants=0;
    for(unsigned t=0;t<ATLAS_GROUND_WEIGHTED_TICKS;t++){
        unsigned dx=AtlasGroundStride_Pixels(t);
        assert(dx<=2);distance+=dx;pulses+=dx==2;plants+=!dx;
        assert(distance<=16);
        if(t==7)assert(distance==8);
        if(t<7)assert(distance<8);
        if(t<15)assert(distance<16);
    }
    assert(distance==16 && plants==4 && pulses==4);
    assert(!AtlasGroundStride_Pixels(16) && !AtlasGroundStride_Pixels(99));
    assert(AtlasGroundStride_Reviewed(ATLAS_STANCE_COMPACT_SHELL,804,5,20,true));
    assert(!AtlasGroundStride_Reviewed(ATLAS_STANCE_UNREVIEWED,2600,17,25,true));
    assert(!AtlasGroundStride_Reviewed(ATLAS_STANCE_COMPACT_SHELL,799,5,20,true));
    assert(!AtlasGroundStride_Reviewed(ATLAS_STANCE_COMPACT_SHELL,804,9,20,true));
    assert(!AtlasGroundStride_Reviewed(ATLAS_STANCE_COMPACT_SHELL,804,5,51,true));
    assert(!AtlasGroundStride_Reviewed(ATLAS_STANCE_COMPACT_SHELL,804,5,20,false));
    assert(!AtlasGroundStride_Reviewed(ATLAS_STANCE_COMPACT_SHELL,804,0,20,true));
    puts("PASS reviewed grounded support profile; same tile start/mid/end, four plants and four pushes");
}
