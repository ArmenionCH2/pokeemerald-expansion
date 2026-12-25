/* Pure interface, source-role selection and contextual tag contract.
 * Real sampled geometry and native BG/VRAM are independently tested. */
#include "global.h"
#include "atlas_world.h"
#include "atlas_mountain_art48.h"
#include "atlas_vegetation.h"
#include <assert.h>
#include <stdio.h>
#include <string.h>
static u16 generation=47;
u16 AtlasWorld_Generation(void){return generation;}
static struct AtlasMountainNeighbor48 N(unsigned height,unsigned tier,unsigned material,
                                        bool8 blocked,bool8 owner)
{
    u16 entry=0x3000|(blocked?(0x400|ATLAS_ROCK_CLIFF_FIRST):
       material==2?ATLAS_ROCK_FLOOR_FIRST:material==3?ATLAS_NATURE_SNOW_FIRST:
       material==1?ATLAS_NATURE_SAND_FIRST:ATLAS_NATURE_GRASS_FIRST);
    return (struct AtlasMountainNeighbor48){entry,(height<<8)|(tier<<4)|(material<<2),owner};
}
static void Fill(struct AtlasMountainNeighbor48 near[4],struct AtlasMountainNeighbor48 a)
{for(unsigned i=0;i<4;i++)near[i]=a;}
static void TagContract(void)
{
    unsigned checks=0,context=0;
    for(u32 s=0;s<=65535;s++)
    {
        unsigned low=s&255,tier=(low>>4)&7;
        bool8 valid=!(low&3)&&tier>=1&&tier<=3;
        assert(AtlasMountainArt48_TagContext(s)==valid);
        for(unsigned material=0;material<4;material++)
            assert(!(valid&&low==(material<<2)));
        context+=valid;
        for(unsigned gen=47;gen<=48;gen++)
        {
            generation=gen;
            for(unsigned b=0;b<=ATLAS_WETLAND;b++)
                for(unsigned owner=0;owner<=1;owner++)
                {
                    unsigned legacy=b==ATLAS_JUNGLE?1:b==ATLAS_SAVANNA?2:b==ATLAS_WETLAND?3:0;
                    unsigned expected=gen>=48&&valid?owner:legacy;
                    assert(AtlasMountainArt48_Accent(s,b,owner)==expected);
                    checks++;
                }
        }
    }
    assert(context==6144 && checks==2359296);
    printf("PASS 65,536 contextual semantic decisions, %u accent owner/biome/generation cases; no flat foliage overlap\n",checks);
}
static void Roles(void)
{
    struct AtlasMountainNeighbor48 center=N(210,2,2,TRUE,TRUE),same=center;
    struct AtlasMountainNeighbor48 northHigh=N(210,2,2,FALSE,TRUE);
    struct AtlasMountainNeighbor48 low=N(199,1,0,FALSE,TRUE);
    struct AtlasMountainArt48 art;struct AtlasMountainNeighbor48 near[4];
    Fill(near,same);near[2]=low;
    assert(AtlasMountainArt48_Select(center,near,TRUE,&art)&&art.native==ATLAS_MOUNTAIN_FOOT48);
    near[0]=northHigh;
    assert(AtlasMountainArt48_Select(center,near,TRUE,&art)&&art.native==ATLAS_MOUNTAIN_SINGLE48);
    near[2]=same;
    assert(AtlasMountainArt48_Select(center,near,TRUE,&art)&&art.native==ATLAS_MOUNTAIN_CREST48);
    near[0]=same;
    assert(AtlasMountainArt48_Select(center,near,TRUE,&art)&&art.native==ATLAS_MOUNTAIN_BODY48);
    assert(!AtlasMountainArt48_Select(center,near,FALSE,&art));
    near[3]=low;
    assert(AtlasMountainArt48_Select(center,near,FALSE,&art)&&art.native==ATLAS_MOUNTAIN_W48&&art.floorMaterial==0);
    near[2]=low;
    assert(AtlasMountainArt48_Select(center,near,TRUE,&art)&&art.native==ATLAS_MOUNTAIN_WHEEL48&&art.floorMaterial==0);
    near[3]=same;near[1]=low;
    assert(AtlasMountainArt48_Select(center,near,TRUE,&art)&&art.native==ATLAS_MOUNTAIN_EHEEL48&&art.floorMaterial==0);
    near[2]=same;
    assert(AtlasMountainArt48_Select(center,near,FALSE,&art)&&art.native==ATLAS_MOUNTAIN_E48);
    near[0]=low;
    assert(AtlasMountainArt48_Select(center,near,FALSE,&art)&&art.native==ATLAS_MOUNTAIN_NE48);
    near[1]=same;near[3]=low;
    assert(AtlasMountainArt48_Select(center,near,FALSE,&art)&&art.native==ATLAS_MOUNTAIN_NW48);
    near[3]=same;
    assert(AtlasMountainArt48_Select(center,near,FALSE,&art)&&art.native==ATLAS_MOUNTAIN_N48);
    // Exclude a protected lookalike, a pass, an unblocked cell, and
    // a collision-bearing noncliff even with identical height/tier.
    struct AtlasMountainNeighbor48 wrong=center;wrong.ordinary=FALSE;
    assert(!AtlasMountainArt48_Select(wrong,near,TRUE,&art));
    wrong=center;wrong.semantic|=128;
    assert(!AtlasMountainArt48_Select(wrong,near,TRUE,&art));
    assert(!AtlasMountainArt48_Select(northHigh,near,TRUE,&art));
    wrong=center;wrong.entry=0x3400|ATLAS_SOLID_ROCK_BOULDER;
    assert(!AtlasMountainArt48_Select(wrong,near,TRUE,&art));
    // Connected rays cannot jump across a pass, a protected cliff,
    // a large height change, or a tier gap.
    assert(AtlasMountainArt48_Connected(center,same));
    assert(!AtlasMountainArt48_Connected(center,northHigh));
    wrong=same;wrong.semantic=(222<<8)|(2<<4)|(2<<2);
    assert(!AtlasMountainArt48_Connected(center,wrong));
    wrong=same;wrong.ordinary=FALSE;
    assert(!AtlasMountainArt48_Connected(center,wrong));
}
static void Crown(void)
{
    struct AtlasMountainNeighbor48 center=N(218,3,2,FALSE,TRUE),near[4];
    struct AtlasMountainArt48 art;
    Fill(near,center);
    assert(AtlasMountainArt48_Crown(center,near,&art)&&art.native==ATLAS_MOUNTAIN_TOP48&&art.faceMaterial==2);
    near[0]=N(211,2,2,FALSE,TRUE);near[1]=near[0];
    assert(AtlasMountainArt48_Crown(center,near,&art));
    near[2]=near[0];assert(!AtlasMountainArt48_Crown(center,near,&art));
    Fill(near,center);
    struct AtlasMountainNeighbor48 wrong=center;wrong.ordinary=FALSE;
    assert(!AtlasMountainArt48_Crown(wrong,near,&art));
    // A real open reserved path on the high plateau may use the
    // bright floor too. Its independent signed grade art is unchanged.
    wrong=center;wrong.semantic|=128;
    assert(AtlasMountainArt48_Crown(wrong,near,&art));
    assert(!AtlasMountainArt48_Crown(N(218,3,0,FALSE,TRUE),near,&art));
    assert(!AtlasMountainArt48_Crown(N(218,3,2,TRUE,TRUE),near,&art));
    struct AtlasMountainNeighbor48 snow=N(223,3,3,FALSE,TRUE);
    Fill(near,snow);assert(AtlasMountainArt48_Crown(snow,near,&art)&&art.faceMaterial==3);
}
static void Words(void)
{
    static u16 general[512*8],primary[512*8],nature[512*8];
    struct AtlasMountainArt48 art={ATLAS_MOUNTAIN_W48,2,3};
    u16 out[8];
    // Distinctive source words including mirror flags. Test that only
    // source bank3 changes; native ground words retain the exact bank.
    for(unsigned q=0;q<4;q++)
    {
        general[art.native*8+q]=0x2002+q;
        general[art.native*8+q+4]=0x3460+q;
        nature[(ATLAS_NATURE_SNOW_FIRST-512)*8+q]=0x6800+q;
    }
    AtlasMountainArt48_Words(&art,general,primary,nature,out);
    for(unsigned q=0;q<4;q++)
    {
        assert(out[q]==nature[(ATLAS_NATURE_SNOW_FIRST-512)*8+q]);
        assert(out[q+4]==0x8460+q);
    }
    art.faceMaterial=3;art.floorMaterial=ATLAS_MOUNTAIN_NATIVE_FLOOR48;
    AtlasMountainArt48_Words(&art,general,primary,nature,out);
    for(unsigned q=0;q<4;q++)
    {assert(out[q]==0x2002+q);assert(out[q+4]==0x9460+q);}
}
int main(void)
{
    TagContract();Roles();Crown();Words();
    puts("PASS Gen48 source-native cliff returns/crest/body/foot, real open plateau crown, exact material floor/face word composition");
    return 0;
}
