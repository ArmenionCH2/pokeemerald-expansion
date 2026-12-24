/* Camera decisions on a ready local stencil, not a ROM screenshot. Stop
 * partial silhouettes at stale cells; use source Route119 families only on
 * actual terrain with the designated packed geometry. */
#include "global.h"
#include "atlas_world.h"
#include "atlas_native_fall_art.h"
#include "atlas_landscape_cliff_art.h"
#include <assert.h>
#include <stdio.h>

enum {SIDE=25, X=12, Y=12, W=0x3400|ATLAS_ROCK_CLIFF_FIRST,
      FLOOR=0x3000|ATLAS_NATURE_GRASS_FIRST, POOL=0x3400|ATLAS_NATURE_WATER_FIRST,
      FALL=0x3400|ATLAS_FALL_FIRST, WALL_SEM=0xAAD8, LAND=0xA000};
static u16 display[SIDE*SIDE];
static struct Cell {u16 entry,semantic;bool8 ready;} cells[SIDE][SIDE];
static unsigned generation=44,reads,peak;
static bool8 hydro=TRUE;
u16 AtlasWorld_Generation(void){return generation;}
bool8 AtlasStream_HasHydraulics(void){return hydro;}
bool8 AtlasStream_Ford(const u16 *map,s32 x,s32 y,u16 out[4]){return FALSE;}
bool8 AtlasStream_ReadLocalSemantics(const u16 *map,s32 x,s32 y,u16 *entry,u16 *sem)
{
    ++reads;
    if (map!=display || (unsigned)x>=SIDE || (unsigned)y>=SIDE) return FALSE;
    struct Cell c=cells[y][x];
    if (!c.ready || c.entry!=display[y*SIDE+x]) return FALSE;
    *entry=c.entry; *sem=c.semantic; return TRUE;
}
static void Set(int x,int y,u16 e,u16 s)
{
    display[y*SIDE+x]=e;
    cells[y][x]=(struct Cell){e,s,TRUE};
}
static void Fill(u16 e,u16 s)
{
    for(int y=0;y<SIDE;y++)for(int x=0;x<SIDE;x++) Set(x,y,e,s);
}
static u16 Select(int x,int y)
{
    u16 native=0xFFFF;u8 base=0;
    reads=0;
    if (AtlasLandscapeCliff_Art(display,x,y,cells[y][x].entry&1023,&native,&base))
        assert(native>=0x70 && native<=0xA9);
    assert(reads<=26);
    if (reads>peak) peak=reads;
    return native;
}
static void Cliffs(void)
{
    /* High shelf under the lip is NOT one fixed ordinal; the old classifier
     * leaves an untextured gray break when it loses contact across that row. */
    Fill(FLOOR,0xAE00);
    for(int y=Y;y<Y+4;y++)for(int off=-6;off<=6;off++)
    {
        if (off>=-1 && off<=1)
            Set(X+off,y,FALL,(0xA0-(y-Y))*256 + ((y==Y?5:6)<<4)+ATLAS_RIVER);
        else
            Set(X+off,y,W,(0xAA-(y-Y))*256 +0xD8);
    }
    for(int off=-1;off<=1;off++)
        Set(X+off,Y+4,POOL,0x9D70|ATLAS_RIVER);
    for(int d=2;d<=5;d++)for(int sign=-1;sign<=1;sign+=2)
    {
        assert(Select(X+sign*d,Y)==ATLAS_GORGE_CREST);
        assert(Select(X+sign*d,Y+1)==ATLAS_GORGE_BODY);
        assert(Select(X+sign*d,Y+3)==ATLAS_GORGE_FOOT);
    }
    /* Legacy selection on this deliberately regular fixture is not an oracle for the natural sites. */
    /* Unmarked solid/unblocked/ordinary floor and missing neighbors must
     * never acquire a new native wall. A detached square cannot borrow a
     * fall across the intervening open ground. */
    Set(X+4,Y,FLOOR,WALL_SEM);assert(Select(X+4,Y)==0xFFFF);
    Set(X+4,Y,W,0xAA08);assert(Select(X+4,Y)==0xFFFF);
    Set(X+4,Y,W,WALL_SEM);cells[Y-1][X+4].ready=FALSE;
    assert(Select(X+4,Y)==ATLAS_GORGE_BODY); // Prefetched valid solid center.
    generation=43;assert(Select(X+4,Y)==0xFFFF);generation=44;
    cells[Y][X+4].ready=FALSE;assert(Select(X+4,Y)==0xFFFF);
    Fill(FLOOR,LAND);Set(X,Y,W,WALL_SEM);
    Set(X+2,Y,FALL,0xA050|ATLAS_RIVER);
    assert(Select(X,Y)!=ATLAS_GORGE_CREST);
    /* Every coherent connected solid topology gets a native family at the
     * marked center. Include all cardinal and diagonal masks and heights
     * that differ along the same rock ledge. */
    static const s8 dx[]={0,1,0,-1,1,1,-1,-1},dy[]={-1,0,1,0,-1,1,1,-1};
    unsigned historicalGaps=0;
    for(unsigned mask=0;mask<256;mask++)for(unsigned level=0;level<3;level++)
    {
        for(unsigned i=0;i<8;i++)
            if (mask&(1u<<i)) Set(X+dx[i],Y+dy[i],W,WALL_SEM-(i&3)*256);
            else Set(X+dx[i],Y+dy[i],FLOOR,((160+5*level)<<8));
        assert(Select(X,Y)!=0xFFFF);
        generation=43;historicalGaps+=(Select(X,Y)==0xFFFF);generation=44;
    }
    assert(historicalGaps>0);
}
static void Pools(void)
{
    static const s8 dx[]={0,1,0,-1,1,1,-1,-1},dy[]={-1,0,1,0,-1,1,1,-1};
    struct AtlasOutletArt o;
    Fill(POOL,0xA080|ATLAS_RIVER);
    /* Most receiving tiles do not share any x coordinate with the falling
     * lip; the physical basin marker, not screen-space distance, owns them. */
    for(unsigned mask=0;mask<256;mask++)
    {
        for(unsigned i=0;i<8;i++)
            if (mask&(1u<<i)) Set(X+dx[i],Y+dy[i],FLOOR,LAND);
            else Set(X+dx[i],Y+dy[i],POOL,0xA080|ATLAS_RIVER);
        reads=0;
        assert(AtlasRouteFall_Outlet(display,X,Y,ATLAS_NATURE_WATER_FIRST,&o));
        assert(reads==9 && !o.feather);
        const unsigned masks[]={0,1,2,8,9,3,16,128};
        const u16 ids[]={0x170,0x189,0x192,0x190,0x188,0x18A,0x19A,0x198};
        for(unsigned i=0;i<8;i++)if(mask==masks[i])
            assert(!o.keepBank && o.native==ids[i]);
        if(mask&(1u<<2))assert(o.keepBank);
    }
    Fill(POOL,0xA080|ATLAS_RIVER);
    Set(X,Y+1,POOL,0xA000|ATLAS_RIVER);
    assert(AtlasRouteFall_Outlet(display,X,Y,ATLAS_NATURE_WATER_FIRST,&o)
        && o.feather==ATLAS_DEPTH_S && o.keepBank);
    Set(X-1,Y,FLOOR,0xA00C);Set(X,Y+1,POOL,0xA080|ATLAS_RIVER);
    assert(AtlasRouteFall_Outlet(display,X,Y,ATLAS_NATURE_WATER_FIRST,&o)
        && o.keepBank && !o.feather);
    hydro=FALSE;assert(AtlasRouteFall_Outlet(display,X,Y,ATLAS_NATURE_WATER_FIRST,&o));hydro=TRUE;
    // The valid center's own bank already incorporates its sampled
    // geometry. A later-ready corner must not leave pale fallback
    // water in a permanently drawn camera edge.
    for(unsigned i=0;i<8;i++)
    {
        Fill(POOL,0xA080|ATLAS_RIVER);
        cells[Y+dy[i]][X+dx[i]].ready=FALSE;
        assert(AtlasRouteFall_Outlet(display,X,Y,ATLAS_NATURE_WATER_FIRST,&o)
            && o.native==ATLAS_ROUTE_FALL_FEEDER && o.keepBank && !o.feather);
    }
    Fill(POOL,0xA080|ATLAS_RIVER);
    Set(X+1,Y,POOL,0xA080|ATLAS_LAKE);
    assert(AtlasRouteFall_Outlet(display,X,Y,ATLAS_NATURE_WATER_FIRST,&o)
        && o.native==ATLAS_ROUTE_FALL_FEEDER && o.keepBank && !o.feather);
    cells[Y][X].ready=FALSE;
    assert(!AtlasRouteFall_Outlet(display,X,Y,ATLAS_NATURE_WATER_FIRST,&o));
    Fill(POOL,0xA080|ATLAS_RIVER);
    generation=43;assert(!AtlasRouteFall_Outlet(display,X,Y,ATLAS_NATURE_WATER_FIRST,&o));generation=44;
    Set(X,Y,POOL,0xA090|ATLAS_RIVER);
    assert(!AtlasRouteFall_Outlet(display,X,Y,ATLAS_NATURE_WATER_FIRST,&o));
    Set(X,Y,POOL,0xA080|ATLAS_LAKE);
    assert(!AtlasRouteFall_Outlet(display,X,Y,ATLAS_NATURE_WATER_FIRST,&o));
    /* Actual toe code7 -> physical pool code8 still passes the original
     * shadow selection, avoiding a pale line just beneath the curtain. */
    Fill(POOL,0xA080|ATLAS_RIVER);
    for(int i=-1;i<=1;i++){Set(X+i,Y,POOL,0xA070|ATLAS_RIVER);Set(X+i,Y-1,FALL,0xA160|ATLAS_RIVER);}
    assert(AtlasRouteFall_Select(display,X,Y,ATLAS_NATURE_WATER_FIRST,FALSE)==0x034);
}
int main(void)
{
    Cliffs();Pools();
    printf("PASS Gen44 768 marked wall stencils, source crest/body/foot across both banks; 256 pool shoreline masks, source corners, tail, stale/historical isolation; reads <=%u wall and 9 pool\n",peak);
}
