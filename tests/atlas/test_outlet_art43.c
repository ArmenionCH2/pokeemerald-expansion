#include "global.h"
#include "atlas_world.h"
#include "atlas_native_fall_art.h"
#include "atlas_gorge_ramp_art.h"
#include <assert.h>
#include <stdio.h>

static struct Cell { u16 entry,semantic; bool8 ready; } a[19][9];
static u16 map[19*9],generation;
static bool8 hydro, ford;
static unsigned reads, maxOutlet, maxRamp;
u16 AtlasWorld_Generation(void){return generation;}
bool8 AtlasStream_HasHydraulics(void){return hydro;}
bool8 AtlasStream_Ford(const u16 *p,s32 x,s32 y,u16 out[4]){return ford;}
bool8 AtlasStream_ReadLocalSemantics(const u16 *p,s32 x,s32 y,u16 *entry,u16 *sem)
{
    reads++;
    if(p!=map || (unsigned)x>=9 || (unsigned)y>=19 || !a[y][x].ready
        || map[y*9+x]!=a[y][x].entry)return FALSE;
    *entry=a[y][x].entry;*sem=a[y][x].semantic;return TRUE;
}
static void Set(int x,int y,int tile,int meaning)
{
    a[y][x]=(struct Cell){tile,meaning,TRUE};map[y*9+x]=tile;
}
static void Channel(void)
{
    generation=43;hydro=TRUE;ford=FALSE;
    for(int y=0;y<19;y++)for(int x=0;x<9;x++)
    {
        int c=y==7?5:(y==8||y==9)?6:y==10?7:0;
        if(x>=3&&x<=5)
            Set(x,y,0x3400|(c==5||c==6?ATLAS_FALL_FIRST:ATLAS_NATURE_WATER_FIRST),
                0xA000|(c<<4)|ATLAS_RIVER);
        else if(x==2||x==6)
            Set(x,y,0x3400|ATLAS_ROCK_CLIFF_FIRST,0xA0D8);
        else Set(x,y,0x3000|ATLAS_NATURE_GRASS_FIRST,0x9900);
    }
}
static bool8 Outlet(int x,int y,struct AtlasOutletArt *o)
{
    reads=0;
    bool8 result=AtlasRouteFall_Outlet(map,x,y,map[y*9+x]&1023,o);
    if(maxOutlet<reads) maxOutlet=reads;
    assert(reads<=18);return result;
}
static void Wet(void)
{
    struct AtlasOutletArt o;
    Channel();
    for(int x=3;x<=5;x++)for(int d=1;d<=5;d++)for(int up=0;up<2;up++)
    {
        int y=up?7-d:10+d;
        assert(Outlet(x,y,&o));
        assert(o.keepBank==(d==5));
        assert(o.feather==(d==5?(up?ATLAS_DEPTH_N:ATLAS_DEPTH_S):0));
        assert(o.native==(d==5||x==4?0x170:x==3?0x190:0x192));
    }
    for(int x=3;x<=5;x++)
    {
        assert(AtlasRouteFall_Art(map,x,7,map[7*9+x]&1023)==(x==3?0xBB:x==5?0xBC:0xB3));
        assert(AtlasRouteFall_Art(map,x,8,map[8*9+x]&1023)==0xB9);
        assert(AtlasRouteFall_Art(map,x,10,map[10*9+x]&1023)==(x==3?0x2C:x==5?0x3C:0x34));
    }
    assert(!Outlet(4,1,&o)&&!Outlet(4,16,&o));
    assert(!Outlet(4,7,&o)&&!Outlet(4,9,&o)&&!Outlet(4,10,&o));
    // A real corner: blue lower words but preserve the actual bank.
    Set(2,4,0x3400|ATLAS_NATURE_WATER_FIRST,0xA000|ATLAS_RIVER);
    assert(Outlet(3,5,&o)&&o.native==0x170&&o.keepBank&&!o.feather);
    // No jump across dry, unrelated pool, hazard, stale slot or incomplete fall.
    for(int variant=0;variant<5;variant++)
    {
        Channel();
        if(variant==0)Set(4,6,0x3000|ATLAS_NATURE_GRASS_FIRST,0x9900);
        if(variant==1)a[6][4].semantic=ATLAS_LAKE;
        if(variant==2)a[6][4].semantic=ATLAS_RIVER|0x40;
        if(variant==3)map[6*9+4]^=1;
        if(variant==4)a[8][4].ready=FALSE;
        assert(!Outlet(4,4,&o));
    }
    Channel();ford=TRUE;assert(!Outlet(3,5,&o));
    Channel();hydro=FALSE;assert(!Outlet(3,5,&o)&&!reads);
    Channel();generation=42;assert(!Outlet(3,5,&o)&&!reads);
}
static void Ramps(void)
{
    u16 cells[9],out[4];
    for(int m=0;m<=3;m++)
    {
        unsigned id=m==0?ATLAS_NATURE_GRASS_FIRST:m==1?ATLAS_NATURE_SAND_FIRST:
            m==2?ATLAS_ROCK_FLOOR_FIRST:ATLAS_NATURE_SNOW_FIRST;
        for(int variant=0;variant<6;variant++)
        {
            Channel();
            for(int i=0;i<9;i++)
            {
                int h=variant==3?152:152+4*(i%3);
                cells[i]=(h<<8)|(m<<2);
                Set(2+i%3,4+i/3,0x3000|id,cells[i]);
            }
            Set(2,4,0x3400|ATLAS_ROCK_CLIFF_FIRST,cells[0]=(160<<8)|0xD8);
            if(variant==1)map[4*9+2]^=1;
            if(variant==2)generation=42;
            if(variant==4)map[5*9+3]^=1;
            if(variant==5)Set(2,4,0x3400|ATLAS_ROCK_CLIFF_FIRST,cells[0]=0xA0E8);
            reads=0;
            bool8 ok=AtlasGorgeRamp_Art(map,3,5,id,m,cells,out);
            assert(ok==(!variant && m!=1));if(maxRamp<reads)maxRamp=reads;
            assert(reads<=13);
            if(ok)for(int q=0;q<4;q++)
                assert(out[q]==AtlasSlope_QuarterStyled(m,q,cells+q+(q>>1),TRUE));
        }
    }
}
int main(void)
{
    Wet();Ramps();
    printf("outlet43: straight/curved banks, feather, native grammar, rejected seams, graded D8 ramps passed; max observed reads %u/%u\n",maxOutlet,maxRamp);
    return 0;
}
