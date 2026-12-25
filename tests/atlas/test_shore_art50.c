/* Exact stock animated sand fringe + neighbor-local bank composition.
 * All 5^8 possible wet/four-material shoreline assignments on each
 * water body use linked native/Atlas word tables, not generated fixtures. */
#include "global.h"
#include "atlas_shore_art50.h"
#include <assert.h>
#include <stdio.h>
#include <string.h>
static u16 general[4096],mockMap[9],mockSem[9];
static unsigned generation=50,ready=511,reads;
u16 AtlasWorld_Generation(void){return generation;}
bool8 AtlasStream_ReadLocalSemantics(const u16 *map,s32 x,s32 y,u16 *entry,u16 *sem)
{
    reads++;
    if(map!=mockMap || x<0 || x>2 || y<0 || y>2 || !(ready&(1u<<(y*3+x))))return FALSE;
    *entry=map[y*3+x];*sem=mockSem[y*3+x];return TRUE;
}
static unsigned Role(unsigned canonical)
{
    // Exact known stock IDs, checked independently against the table.
    static const unsigned masks[]={0x6e,0xcd,0x9b,0x37,0xef,0x7f,0xdf,0xbf};
    static const unsigned roles[]={0x12c,0x123,0x196,0x125,0x12b,0x12d,0x195,0x197};
    for(unsigned i=0;i<8;i++)if(gAtlasNatureMaskIndex[canonical]==gAtlasNatureMaskIndex[masks[i]])return roles[i];
    return 0;
}
static unsigned Bank(u16 sem)
{
    unsigned material=(sem>>2)&3;
    return (sem&0x70)==0x60 && material!=3?2:material;
}
static u8 Local(const u16 s[9],unsigned q,unsigned fallback)
{
    unsigned a=q<2?1:7,b=q%2?5:3,d=q<2?(q?2:0):(q==2?6:8);
    unsigned ma=Bank(s[a]),mb=Bank(s[b]),md=Bank(s[d]);
    if(!(s[a]&3))
    {
        if(!(s[b]&3) && ma!=mb && !(s[d]&3) && md==mb)return md;
        return ma;
    }
    if(!(s[b]&3))return mb;
    if(!(s[d]&3))return md;
    return fallback;
}
static unsigned Alpha(u16 word,unsigned x,unsigned y)
{
    unsigned slot=word&1023;
    assert(slot>=512);
    if(word&1024)x=7-x;
    if(word&2048)y=7-y;
    // u32 per native 8-pixel row, packed little-endian nibbles.
    return !!((gAtlasNatureTiles[(slot-512)*8+y]>>(4*x))&15);
}
static void ReadGeneral(void)
{
    FILE *f=fopen("data/tilesets/primary/general/metatiles.bin","rb");
    assert(f);
    for(unsigned i=0;i<4096;i++)
    {
        int a=fgetc(f),b=fgetc(f);
        assert(a>=0&&b>=0);general[i]=(u16)(a|b<<8);
    }
    assert(fgetc(f)==EOF);fclose(f);
    f=fopen("data/tilesets/primary/general/palettes/05.pal","r");
    assert(f);char line[100];
    for(unsigned i=0;i<3;i++)assert(fgets(line,sizeof(line),f));
    for(unsigned i=0;i<16;i++)
    {
        unsigned r,g,b;assert(fscanf(f,"%u %u %u",&r,&g,&b)==3);
        assert(gAtlasNaturePalettes[5][i]==((r/8)|((g/8)<<5)|((b/8)<<10)));
    }
    fclose(f);
}
static void Exhaust(void)
{
    unsigned total=0,mixed=0,native=0,untouched=0,quarters=0;
    unsigned nativeRoles=0;
    for(unsigned packed=0;packed<390625;packed++)
    {
        unsigned code=packed;u16 s[9]={0};
        for(unsigned i=0;i<9;i++)if(i!=4)
        {
            unsigned type=code%5;code/=5;
            s[i]=type==4?ATLAS_SEA:type*4;
            if(i%3==1 && type!=4 && packed%7==0)s[i]|=0x60;
        }
        for(unsigned water=ATLAS_SEA;water<=ATLAS_LAKE;water++)
        {
            s[4]=water;
            u8 mask,m=AtlasShore_Material(s,50,&mask);
            unsigned shape=gAtlasNatureMaskIndex[mask],start=512+(water==ATLAS_SEA?188:0);
            unsigned id=mask==255?(water==ATLAS_SEA?746:558):start+m*47+shape;
            const u16 *base=gAtlasNatureMetatiles+(id-512)*8;
            unsigned role=water==ATLAS_SEA?Role(mask):0;
            if(role)
                for(unsigned q=0;q<4;q++)if(base[4+q] && Local(s,q,m)!=1){role=0;break;}
            u16 expected[8],out[8];
            memcpy(expected,base,16);
            for(unsigned q=0;q<4;q++)if(base[q+4])
            {
                unsigned local=Local(s,q,m);
                if(role)
                {
                    u16 w=general[role*8+4+q];
                    assert(w && (w>>12)==5 && (w&1023)>=464 && (w&1023)<474);
                    expected[q+4]=w;
                }
                else
                {
                    assert(local<=3);
                    expected[q+4]=gAtlasNatureMetatiles[(start+local*47+shape-512)*8+4+q];
                    if(expected[q+4]!=base[q+4])
                        for(unsigned yy=0;yy<8;yy++)for(unsigned xx=0;xx<8;xx++)
                            assert(Alpha(expected[q+4],xx,yy)==Alpha(base[q+4],xx,yy));
                }
            }
            bool8 changed=!!memcmp(base,expected,sizeof(expected));
            for(unsigned q=0;q<8;q++)out[q]=0xcafe;
            assert(!AtlasShoreArt50_Words(49,id,s,base,gAtlasNatureMetatiles,general,out));
            for(unsigned q=0;q<8;q++)assert(out[q]==0xcafe);
            assert(AtlasShoreArt50_Words(50,id,s,base,gAtlasNatureMetatiles,general,out)==changed);
            if(changed)
            {
                assert(!memcmp(out,expected,sizeof(out)));
                for(unsigned q=0;q<4;q++)
                {
                    assert(out[q]==base[q] && !!out[4+q]==!!base[4+q]);
                    quarters+=out[q+4]!=base[q+4];
                }
                if(role)
                {
                    static const unsigned roles[]={0x12c,0x123,0x196,0x125,0x12b,0x12d,0x195,0x197};
                    native++;
                    for(unsigned r=0;r<8;r++)if(role==roles[r])nativeRoles|=1u<<r;
                }
                else mixed++;
            }
            else
            {
                for(unsigned q=0;q<8;q++)assert(out[q]==0xcafe);
                untouched++;
            }
            total++;
        }
    }
    assert(native>0 && mixed>0 && untouched>0 && quarters>mixed+native && nativeRoles==255);
    printf("PASS %u wet/four-material neighborhoods, %u native animated sand banks, %u mixed banks and %u unchanged; %u exact upper word replacements, lower words and foreground topology intact\n",
        total,native,mixed,untouched,quarters);
}
static void Ready(void)
{
    // Entire north bank is sandy land, the remaining ring is sea.
    for(unsigned i=0;i<9;i++)mockSem[i]=i<3?4:ATLAS_SEA;
    unsigned id=512+188+47+gAtlasNatureMaskIndex[0x6e];
    mockMap[4]=0x3400|id;
    const u16 *base=gAtlasNatureMetatiles+(id-512)*8;
    u16 out[8],old[8];memset(old,0xae,sizeof(old));
    for(generation=3;generation<50;generation++)
    {
        reads=0;memcpy(out,old,sizeof(out));
        assert(!AtlasShoreArt50_Read(mockMap,1,1,id,base,general,out) && !reads && !memcmp(out,old,sizeof(out)));
    }
    assert(AtlasShoreArt50_Read(mockMap,1,1,id,base,general,out));
    assert(!memcmp(out+4,general+0x12c*8+4,8));
    for(unsigned i=0;i<9;i++)
    {
        ready=511^(1u<<i);memcpy(out,old,sizeof(out));
        assert(!AtlasShoreArt50_Read(mockMap,1,1,id,base,general,out)&&!memcmp(out,old,sizeof(out)));
    }
    ready=511;mockMap[4]^=1;
    assert(!AtlasShoreArt50_Read(mockMap,1,1,id,base,general,out));
    mockMap[4]^=1;mockSem[4]=ATLAS_RIVER|0x40;
    assert(!AtlasShoreArt50_Read(mockMap,1,1,id,base,general,out));
    mockSem[4]=ATLAS_SEA;mockSem[1]=ATLAS_SEA;
    assert(!AtlasShoreArt50_Read(mockMap,1,1,id,base,general,out)); // stale geometry
    reads=0;assert(!AtlasShoreArt50_Read(mockMap,1,1,558,base,general,out)&&!reads);
    printf("PASS 47 historical generations, nine unready positions, stale center/mask, hydraulic center and full water rejection\n");
}
int main(void)
{
    ReadGeneral();Exhaust();Ready();return 0;
}
