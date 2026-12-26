#include "atlas_sight.h"

bool AtlasSight_Visible(int dx, int dy, int facingX, int facingY,
                        bool (*blocked)(int offsetX, int offsetY, void *context),
                        void *context)
{
    if (!blocked || dx < -6 || dx > 6 || dy < -6 || dy > 6)
        return false;
    if (!((facingX == 0 && (facingY == 1 || facingY == -1))
       || (facingY == 0 && (facingX == 1 || facingX == -1))))
        return false;

    int width = dx < 0 ? -dx : dx;
    int height = dy < 0 ? -dy : dy;
    if (width + height == 0 || width + height > 6 || dx * facingX + dy * facingY < 0)
        return false;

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

unsigned AtlasSight_Evidence(int dx,int dy,int fx,int fy,bool moving,bool concealed,
                             bool (*opaque)(int,int,void *),void *context)
{
    if (!AtlasSight_Visible(dx,dy,fx,fy,opaque,context)) return 0;
    /* Off-axis movement is easier to notice than a stationary silhouette.
     * Diagonal cover and every intervening tile were checked by the ray. */
    int forward=dx*fx+dy*fy, side=dx*fy-dy*fx;
    if (side<0) side=-side;
    int distance=forward+side;
    if (side>forward && distance>(moving ? 4 : 2)) return 0;
    unsigned strength=side>forward || distance>4 ? 1 : 2;
    if (distance<=2 && side<=forward) strength=3;
    if (moving && strength<3) strength++;
    if (concealed && distance>1)
    {
        if (!moving && (side>forward || distance>3)) return 0;
        if (strength>1) strength--;
    }
    return strength;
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

bool AtlasSight_Footstep(int dx,int dy,bool running,bool (*opaque)(int,int,void *),void *context)
{
    int reach=running?5:2;
    if (!opaque || dx < -reach || dx > reach || dy < -reach || dy > reach) return false;
    int x=dx<0?-dx:dx,y=dy<0?-dy:dy;
    if (!(x|y) || x+y>reach) return false;
    struct Muffle m={opaque,context,reach-x-y};
    /* Sound has no facing cone. Reuse the bounded supercover traversal,
     * each crossing of solid cover consuming one tile of audible range. */
    return AtlasSight_Visible(dx,dy,dx<0?-1:dx>0,dx?0:(dy<0?-1:1),TooQuiet,&m);
}
