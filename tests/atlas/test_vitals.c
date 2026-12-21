#include "atlas_vitals.h"
#include <assert.h>
#include <limits.h>
#include <stdio.h>

static void CheckHit(unsigned hp, unsigned hit, int care)
{
    struct AtlasVitals v = {.hp=hp, .progress=hp==12 ? 0 : 4};
    AtlasVitals_Hit(&v,hit);
    if (hit < hp)
    {
        assert(v.hp == hp-hit && AtlasVitals_Gray(v)==24);
        assert(v.progress == (hit || hp==12 ? 0 : 4));
        assert(AtlasVitals_Condition(v)==(v.hp>6 ? ATLAS_ACTIVE : ATLAS_INJURED));
        return;
    }
    unsigned loss = hit-hp > 24 ? 24 : hit-hp;
    unsigned duration = 5+10*loss;
    assert(AtlasVitals_Gray(v)==24-loss && v.progress==duration);
    for (unsigned t=0; t<duration;)
    {
        assert(AtlasVitals_Condition(v)==ATLAS_FAINTED);
        assert(AtlasVitals_Gray(v)==(t/10 >= loss ? 24 : 24-loss+t/10));
        AtlasVitals_Hit(&v,UINT_MAX);
        assert(v.progress==duration-t);
        if (care && t==3)
        {
            assert(AtlasVitals_Care(&v) && !AtlasVitals_Care(&v));
            t+=15;
        }
        else
        {
            AtlasVitals_Second(&v,0);
            t++;
        }
    }
    assert(v.hp==1 && !v.progress && AtlasVitals_Gray(v)==24);
    assert(AtlasVitals_Condition(v)==ATLAS_INJURED);
}

int main(void)
{
    for (unsigned hp=1; hp<=12; hp++)
    {
        for (unsigned damage=0; damage<=40; damage++)
            for (int care=0; care<=1; care++) CheckHit(hp,damage,care);
        CheckHit(hp,UINT_MAX,0);
    }
    struct AtlasVitals v = {.hp=12};
    assert(!AtlasVitals_Care(&v));
    AtlasVitals_Hit(&v,11);
    AtlasVitals_Hit(&v,9);
    assert(v.progress==85 && AtlasVitals_Gray(v)==16);
    for (int t=0;t<85;t++) AtlasVitals_Second(&v,0);
    assert(v.hp==1);
    for (int t=0;t<29;t++) AtlasVitals_Second(&v,1);
    for (int t=0;t<10;t++) AtlasVitals_Second(&v,0);
    assert(v.hp==6 && v.progress==4);
    AtlasVitals_Second(&v,1);
    assert(v.hp==7 && AtlasVitals_Care(&v) && v.hp==10 && !AtlasVitals_Care(&v));
    for (int t=0;t<10;t++) AtlasVitals_Second(&v,1);
    assert(v.hp==12 && !v.aided && !v.progress);
    puts("Gray overflow, partial recovery, wake boundary, care and safe rest passed");
}
