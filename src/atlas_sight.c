#include "atlas_sight.h"

static bool Ray(int dx, int dy, bool (*blocked)(int,int,void *),void *context)
{
    int width = dx < 0 ? -dx : dx;
    int height = dy < 0 ? -dy : dy;

    int stepX = dx < 0 ? -1 : 1;
    int stepY = dy < 0 ? -1 : 1;
    int x = 0, y = 0;
    // Compare distances to the next vertical and horizontal grid lines.
    // Cross multiplication keeps the ray integer-only, even on the axes.
    int error = height - width;
    while (x != dx || y != dy)
    {
        if (error == 0 && (blocked(x + stepX, y, context) || blocked(x, y + stepY, context)))
            return false;
        int previous = error;
        if (previous <= 0)
        {
            x += stepX;
            error += 2 * height;
        }
        if (previous >= 0)
        {
            y += stepY;
            error -= 2 * width;
        }
        if (blocked(x, y, context))
            return false;
    }
    return true;
}

static bool Cardinal(int x,int y)
{
    return (x==0 && (y==1 || y==-1)) || (y==0 && (x==1 || x==-1));
}

bool AtlasSight_Visible(int dx,int dy,int fx,int fy,bool (*blocked)(int,int,void *),void *context)
{
    if (!blocked || !Cardinal(fx,fy) || dx < -6 || dx > 6 || dy < -6 || dy > 6) return false;
    int d=(dx<0?-dx:dx)+(dy<0?-dy:dy);
    return d && d<=6 && dx*fx+dy*fy>=0 && Ray(dx,dy,blocked,context);
}

bool AtlasSight_InRange(int dx,int dy)
{
    return (dx || dy) && dx>=-ATLAS_EYE_RADIUS && dx<=ATLAS_EYE_RADIUS
        && dy>=-ATLAS_EYE_RADIUS && dy<=ATLAS_EYE_RADIUS
        && dx*dx+dy*dy<=ATLAS_EYE_RADIUS*ATLAS_EYE_RADIUS;
}

unsigned AtlasSight_Evidence(int dx,int dy,int fx,int fy,bool moving,bool concealed,
                             bool (*opaque)(int,int,void *),void *context)
{
    if (!opaque || !Cardinal(fx,fy) || !AtlasSight_InRange(dx,dy)) return 0;
    /* Off-axis movement is easier to notice than a stationary silhouette.
     * Diagonal cover and every intervening tile were checked by the ray. */
    int forward=dx*fx+dy*fy, side=dx*fy-dy*fx;
    if (forward<0) return 0;
    if (side<0) side=-side;
    int distance=forward+side;
    if (side>forward && distance>(moving ? 12 : 2)) return 0;
    unsigned strength=side>forward || distance>4 ? 1 : 2;
    if (distance<=2 && side<=forward) strength=3;
    if (moving && strength<3) strength++;
    if (concealed && distance>1)
    {
        if (!moving && (side>forward || distance>3)) return 0;
        if (strength>1) strength--;
    }
    return Ray(dx,dy,opaque,context) ? strength : 0;
}

struct Muffle
{
    bool (*opaque)(int,int,void *);
    void *context;
    int spare;
};

static bool TooQuiet(int x,int y,void *state)
{
    struct Muffle *m=state;
    return m->opaque(x,y,m->context) && --m->spare<0;
}

bool AtlasSight_LocalSound(int dx,int dy,int reach,bool (*opaque)(int,int,void *),void *context)
{
    if (!opaque || reach<1 || reach>5 || dx < -reach || dx > reach || dy < -reach || dy > reach) return false;
    int x=dx<0?-dx:dx,y=dy<0?-dy:dy;
    if (!(x|y) || x+y>reach) return false;
    struct Muffle m={opaque,context,reach-x-y};
    /* Sound has no facing cone. Reuse the bounded supercover traversal,
     * each crossing of solid cover consuming one tile of audible range. */
    return Ray(dx,dy,TooQuiet,&m);
}

bool AtlasSight_Footstep(int dx,int dy,bool running,bool (*opaque)(int,int,void *),void *context)
{
    return AtlasSight_LocalSound(dx,dy,running?5:2,opaque,context);
}

bool AtlasSight_Clash(int dx,int dy,bool (*opaque)(int,int,void *),void *context)
{
    enum { range=16 };
    if (!opaque || dx < -range || dx > range || dy < -range || dy > range) return false;
    int d=(dx<0?-dx:dx)+(dy<0?-dy:dy);
    if (!d || d>range) return false;
    struct Muffle m={opaque,context,(range-d)/4};
    return Ray(dx,dy,TooQuiet,&m);
}
