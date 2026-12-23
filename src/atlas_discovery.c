#include "global.h"
#include "atlas_discovery.h"

u8 AtlasDiscovery_Radius(unsigned motion,u8 height)
{
    if (motion==ATLAS_DISCOVERY_DIVE || motion==ATLAS_DISCOVERY_INSIDE_CAVE) return 2;
    if (motion==ATLAS_DISCOVERY_SWIM) return 4;
    if (motion!=ATLAS_DISCOVERY_WALK) return 0;
    if (height>=200) return 6;
    if (height>=180) return 5;
    return 3;
}

bool8 AtlasDiscovery_OccupiedTile(s16 previousX,s16 previousY,s16 currentX,s16 currentY,
    s16 savedX,s16 savedY,bool8 cardinalStride,bool8 stationary,s32 *x,s32 *y)
{
    if(!x || !y) return FALSE;
    if((savedX!=previousX || savedY!=previousY) && (savedX!=currentX || savedY!=currentY))
        return FALSE;
    s32 dx=(s32)currentX-previousX,dy=(s32)currentY-previousY;
    if(!dx && !dy)
    {
        if(!stationary && !cardinalStride) return FALSE;
    }
    else if(!cardinalStride || !((dx==0 && (dy==1 || dy== -1)) || (dy==0 && (dx==1 || dx== -1))))
        return FALSE;
    *x=previousX;*y=previousY;
    return TRUE;
}

static enum AtlasDiscoverySight Step(s32 x,s32 y,bool8 solidTarget,
    enum AtlasDiscoveryTile (*probe)(s32,s32,void *),void *context)
{
    unsigned tile=probe(x,y,context);
    if (tile==ATLAS_DISCOVERY_TILE_PENDING) return ATLAS_DISCOVERY_PENDING;
    if (tile==ATLAS_DISCOVERY_TILE_OPEN || (solidTarget && tile==ATLAS_DISCOVERY_TILE_SOLID))
        return ATLAS_DISCOVERY_VISIBLE;
    return ATLAS_DISCOVERY_HIDDEN;
}

enum AtlasDiscoverySight AtlasDiscovery_CheckSight(s32 dx,s32 dy,bool8 solidTarget,
    enum AtlasDiscoveryTile (*probe)(s32,s32,void *),void *context)
{
    if (!probe || dx < -ATLAS_DISCOVERY_RADIUS_MAX || dx > ATLAS_DISCOVERY_RADIUS_MAX
        || dy < -ATLAS_DISCOVERY_RADIUS_MAX || dy > ATLAS_DISCOVERY_RADIUS_MAX)
        return ATLAS_DISCOVERY_HIDDEN;
    s32 width=dx<0?-dx:dx,height=dy<0?-dy:dy;
    if (width+height>ATLAS_DISCOVERY_RADIUS_MAX) return ATLAS_DISCOVERY_HIDDEN;
    if (!width && !height) return Step(0,0,solidTarget,probe,context);
    s32 x=0,y=0,stepX=dx<0?-1:1,stepY=dy<0?-1:1,error=height-width;
    while(x!=dx || y!=dy)
    {
        // Supercover: either side of a corner may obstruct the ray.
        if (!error)
        {
            enum AtlasDiscoverySight a=Step(x+stepX,y,FALSE,probe,context);
            enum AtlasDiscoverySight b=Step(x,y+stepY,FALSE,probe,context);
            if (a==ATLAS_DISCOVERY_HIDDEN || b==ATLAS_DISCOVERY_HIDDEN) return ATLAS_DISCOVERY_HIDDEN;
            if (a==ATLAS_DISCOVERY_PENDING || b==ATLAS_DISCOVERY_PENDING) return ATLAS_DISCOVERY_PENDING;
        }
        s32 previous=error;
        if (previous<=0) {x+=stepX;error+=2*height;}
        if (previous>=0) {y+=stepY;error-=2*width;}
        enum AtlasDiscoverySight sight=Step(x,y,solidTarget && x==dx && y==dy,probe,context);
        if(sight!=ATLAS_DISCOVERY_VISIBLE) return sight;
    }
    return ATLAS_DISCOVERY_VISIBLE;
}

static bool8 SameSite(const struct AtlasDiscoverySite *a,const struct AtlasDiscoverySite *b)
{
    return a->seed==b->seed && a->x==b->x && a->y==b->y && a->layer==b->layer
        && a->caveX==b->caveX && a->caveY==b->caveY && a->radius==b->radius;
}

static void Offset(unsigned index,s32 *x,s32 *y)
{
    *x=*y=0;
    if(!index) return;
    index--;
    unsigned r=1;
    while(index>=4*r) {index-=4*r;r++;}
    // Clockwise Manhattan ring, each corner represented once.
    s32 d=(s32)(index%r),n=(s32)r;
    switch(index/r)
    {
    case 0:*x=d;*y=-n+d;break;
    case 1:*x=n-d;*y=d;break;
    case 2:*x=-d;*y=n-d;break;
    default:*x=-n+d;*y=-d;break;
    }
}

unsigned AtlasDiscovery_Poll(struct AtlasDiscoveryCursor *cursor,
    const struct AtlasDiscoverySite *site,bool8 locked,
    enum AtlasDiscoverySight (*probe)(s32,s32,void *),
    void (*mark)(s32,s32,void *),void *context)
{
    if(!cursor || !site || !probe || !mark || site->radius>ATLAS_DISCOVERY_RADIUS_MAX) return 0;
    if(!cursor->valid || !SameSite(&cursor->site,site))
    {
        cursor->site=*site;
        cursor->valid=TRUE;
        cursor->next=0;
    }
    unsigned end=locked?1:1+2*site->radius*(site->radius+1),count=0;
    while(cursor->next<end && count<ATLAS_DISCOVERY_FRAME_BUDGET)
    {
        s32 dx,dy;
        Offset(cursor->next,&dx,&dy);
        enum AtlasDiscoverySight sight=probe(dx,dy,context);
        count++;
        if(sight==ATLAS_DISCOVERY_PENDING) break;
        if(sight==ATLAS_DISCOVERY_VISIBLE) mark(dx,dy,context);
        cursor->next++;
    }
    return count;
}
