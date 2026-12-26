#include "global.h"
#include "atlas_gait_score.h"
#include <assert.h>
#include <stdio.h>
int main(void)
{
    unsigned cases=0;
    const unsigned forward[]={NEUTRAL,GATHER,GATHER,EXTEND,EXTEND,EXTEND,PLANT,PLANT,NEUTRAL};
    const unsigned lateral[]={NEUTRAL,GATHER,GATHER,BANK,BANK,BANK,PLANT,PLANT,NEUTRAL};
    for(unsigned accepted=0;accepted<=1;accepted++)
        for(unsigned fast=0;fast<=1;fast++)
            for(unsigned facing=1;facing<=4;facing++)
                for(unsigned travel=1;travel<=4;travel++)
                    for(unsigned tick=0;tick<64;tick++){
                        unsigned observed=AtlasGait_Stride(accepted,fast,facing==travel,tick);
                        unsigned expected=NEUTRAL;
                        if(accepted && fast && tick<=8)
                            expected=(facing==travel?forward:lateral)[tick];
                        else if(accepted && !fast && tick>=9 && tick<=12)expected=PLANT;
                        assert(observed==expected);cases++;
                    }
    printf("%u native gait cases: blocked/settled, normal/injured cadence, forward, side/back, and landing\n",cases);
}
