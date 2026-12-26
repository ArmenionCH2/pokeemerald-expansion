#include "atlas_sight.h"
#include <assert.h>
#include <limits.h>
#include <stdio.h>
#include <stdlib.h>

struct Probe
{
    int wallX, wallY, calls;
};

static bool Blocked(int x, int y, void *context)
{
    struct Probe *probe = context;
    assert((x || y) && abs(x) + abs(y) <= 6);
    probe->calls++;
    assert(probe->calls <= 9);
    return x == probe->wallX && y == probe->wallY;
}

// Every crossing time is a multiple of 1/120 because 120 is divisible
// by 2*n for every possible nonzero axis length n from one to six.
static bool Touches(int dx, int dy, int wallX, int wallY)
{
    if (!wallX && !wallY)
        return false;
    for (int t = 0; t <= 120; t++)
        if (abs(t * dx - 120 * wallX) <= 60 && abs(t * dy - 120 * wallY) <= 60)
            return true;
    return false;
}

int main(void)
{
    static const int faces[][2] = {{1,0}, {-1,0}, {0,1}, {0,-1}};
    struct Probe p = {0};
    assert(!AtlasSight_Visible(1, 0, 1, 0, NULL, NULL));
    assert(!AtlasSight_Visible(1, 0, 0, 0, Blocked, &p));
    assert(!AtlasSight_Visible(1, 0, 1, 1, Blocked, &p));
    assert(!AtlasSight_Visible(1, 0, INT_MAX, 0, Blocked, &p));
    assert(!AtlasSight_Visible(INT_MIN, 0, -1, 0, Blocked, &p));
    assert(!AtlasSight_Visible(0, INT_MAX, 0, 1, Blocked, &p));
    assert(p.calls == 0);

    for (int dx = -7; dx <= 7; dx++)
    for (int dy = -7; dy <= 7; dy++)
    for (int i = 0; i < 4; i++)
    {
        int fx = faces[i][0], fy = faces[i][1];
        bool inView = (dx || dy) && abs(dx) + abs(dy) <= 6 && dx * fx + dy * fy >= 0;
        for (int x = -6; x <= 6; x++)
        for (int y = -6; y <= 6; y++)
        {
            p = (struct Probe){x, y, 0};
            bool expected = inView && !Touches(dx, dy, x, y);
            assert(AtlasSight_Visible(dx, dy, fx, fy, Blocked, &p) == expected);
            assert((p.calls > 0) == inView);
        }
    }
    p=(struct Probe){9,9,0};
    assert(AtlasSight_Evidence(4,0,1,0,false,false,Blocked,&p)==2);
    p.calls=0;
    assert(!AtlasSight_Evidence(1,3,1,0,false,false,Blocked,&p)); // still, peripheral
    p.calls=0;
    assert(AtlasSight_Evidence(1,3,1,0,true,false,Blocked,&p)>0);
    p.calls=0;
    assert(!AtlasSight_Evidence(4,0,1,0,false,true,Blocked,&p)); // sheltered, still
    p.calls=0;
    assert(AtlasSight_Evidence(4,0,1,0,true,true,Blocked,&p)==2);
    p=(struct Probe){2,0,0};
    assert(!AtlasSight_Evidence(4,0,1,0,true,false,Blocked,&p)); // never through wall
    p.calls=0;
    assert(!AtlasSight_Footstep(4,0,false,Blocked,&p));
    assert(AtlasSight_Footstep(4,0,true,Blocked,&p));
    p.calls=0;
    assert(!AtlasSight_Footstep(5,0,true,Blocked,&p)); // sound loses range in cover
    p.calls=0;
    assert(AtlasSight_Footstep(-2,0,false,Blocked,&p)); // no listener facing required
    assert(!AtlasSight_Footstep(INT_MIN,0,true,Blocked,&p));
    assert(!AtlasSight_Footstep(0,INT_MAX,true,Blocked,&p));
    puts("Atlas evidence: vision geometry, motion, soft cover and muffled footfalls passed");
    puts("Atlas sight: all facings, ranges, wall placements and corner crossings passed");
    return 0;
}
