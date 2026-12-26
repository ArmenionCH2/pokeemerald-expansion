#include "global.h"
#include "atlas_gait_score.h"
#include "atlas_dodge_motion.h"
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
    for (unsigned speed=0;speed<12;speed++)
    {
        unsigned n=AtlasDodge_Duration(speed);
        if (speed!=7 && speed!=8) { assert(!n && !AtlasDodge_Pixels(speed,0) && !AtlasDodge_Body(speed,3,0));continue; }
        for (int sign=-1;sign<=1;sign+=2)
        {
            int x=0,previous=0,peak=0;
            for (unsigned t=0;t<n;t++)
            {
                int step=AtlasDodge_Pixels(speed,t); x+=sign*step;
                assert(step>=0 && step<=4 && sign*(x-previous)>=0);
                previous=x;if(step>peak)peak=step;
                if(t+1==n/2)assert(x==sign*8);
                int lift=AtlasDodge_Body(speed,t+1,0),bank=AtlasDodge_Body(speed,t+1,1);
                assert(lift>=-3 && lift<=1 && bank>=-1 && bank<=1);
            }
            assert(!AtlasDodge_Pixels(speed,0) && x==16*sign && peak==(n==8?4:2));
            assert(AtlasDodge_Body(speed,1,0)>0 && AtlasDodge_Body(speed,n/2,0)<0);
            assert(!AtlasDodge_Body(speed,n,0) && !AtlasDodge_Body(speed,n+1,0));
            assert(!AtlasDodge_Pixels(speed,n));
        }
    }
    printf("%u native gait cases: blocked/settled, normal/injured cadence, forward, side/back, and landing\n",cases);
}
