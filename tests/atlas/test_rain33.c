#include "global.h"
#include "atlas_plan.h"
#include "atlas_climate.h"
#include <assert.h>
#include <stdio.h>

static void Coast(u16 row, bool8 wet)
{
    u8 a,b,c,d;
    AtlasClimate_TransportVersion(32,row,100,150,55,FALSE,&a,&b);
    AtlasClimate_TransportVersion(33,row,100,150,55,FALSE,&c,&d);
    assert(a==c && b==d);
    for (int step=0;step<5;step++)
    {
        AtlasClimate_TransportVersion(32,row,130,130,a,FALSE,&a,&b);
        AtlasClimate_TransportVersion(33,row,130,130,c,FALSE,&c,&d);
        assert(wet ? c>a && d>b : c==a && d==b);
    }
    u8 peak,wind,lee,shadow;
    AtlasClimate_TransportVersion(33,row,210,130,c,FALSE,&peak,&wind);
    AtlasClimate_TransportVersion(33,row,130,210,peak,FALSE,&lee,&shadow);
    assert(lee<peak && peak<c && wind>shadow && shadow<d);
}

int main(void)
{
    for (unsigned row=0;row<ATLAS_PLAN_HEIGHT;row++)
    {
        u8 v=230;
        for (unsigned i=0;i<120;i++)
        {
            u8 next,rain,mirror,other;
            AtlasClimate_TransportVersion(33,row,140,140,v,FALSE,&next,&rain);
            AtlasClimate_TransportVersion(33,ATLAS_PLAN_HEIGHT-1-row,140,140,v,FALSE,&mirror,&other);
            assert(mirror==next && other==rain);
            assert(next>=12 && (v==12 ? next==12 : next<v));
            v=next;
        }
        assert(v==12);
        u8 rain;
        AtlasClimate_TransportVersion(33,row,130,130,230,TRUE,&v,&rain);
        assert(v==12 && rain<60);
    }
    Coast(20,TRUE); // 13 degrees
    Coast(11,TRUE); // 47 degrees
    Coast(16,FALSE); // 28 degrees
    Coast(0,FALSE);
    puts("PASS wet-belt recycling, dry belts, ocean reset, inland loss and mountain rain shadows");
}
