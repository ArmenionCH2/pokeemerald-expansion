/* Pure Gen45 resident-art contract: physical ownership is separately
 * replayed over natural coordinates and real streamed entries. */
#include "global.h"
#include "atlas_cave_facade_art.h"
#include <assert.h>
#include <stdio.h>
#include <string.h>

static u16 general[4096],primary[4096],nature[4096];
static void Native(void)
{
    static const u16 ids[]={0x064,0x070,0x072,0x078,0x079,0x07A,0x07B,0x07C,0x07D,0x091,0x09F,0x0A7,0x0A9};
    for(unsigned i=0;i<sizeof(ids)/sizeof(*ids);i++)
        for(unsigned q=0;q<8;q++)general[ids[i]*8+q]=0x3000|(ids[i]*4+q);
    /* Exact source doorway words, no second plane. */
    const u16 arch[]={0x3097,0x3098,0x30A0,0x30A1,0,0,0,0};
    const u16 crest[]={0x3082,0x3083,0x30A0,0x30A1,0,0,0,0};
    const u16 toe[]={0x30B0,0x30B1,0x30C0,0x30C1,0,0,0,0};
    memcpy(general+0x09f*8,arch,sizeof(arch));
    memcpy(general+0x064*8,crest,sizeof(crest));
    memcpy(general+0x0a7*8,toe,sizeof(toe));
    general[0x0e0*8+4]=0x3058;general[0x0e0*8+5]=0x3059;
    for(unsigned q=0;q<4;q++)
    {
        primary[ATLAS_ROCK_FLOOR_FIRST*8+q]=0x8000+q+601;
        nature[(ATLAS_NATURE_GRASS_FIRST-512)*8+q]=0x2000+q+1;
        nature[(ATLAS_NATURE_SAND_FIRST-512)*8+q]=0x7000+q+27;
        nature[(ATLAS_NATURE_SNOW_FIRST-512)*8+q]=0x6000+q+18;
    }
}
static void Mouth(void)
{
    const unsigned palettes[]={3,3,8,8};
    struct AtlasCaveFacadeArt45 a;
    u16 words[8];
    for(unsigned m=0;m<4;m++)
    {
        struct AtlasCaveFacade45 f={0};
        f.material=m;
        assert(AtlasCaveFacade45_Select(&f,&a));
        assert(a.native==0x0a7 && a.compact && a.palette==palettes[m]);
        AtlasCaveFacade45_Words(&a,general,primary,nature,words);
        const unsigned compact[]={0x0a0,0x0a1,0x0c0,0x0c1};
        for(unsigned q=0;q<4;q++)
        {
            assert(words[q]==((palettes[m]<<12)|compact[q]));
            assert(!words[q+4]);
        }
        f.roof=TRUE;
        assert(AtlasCaveFacade45_Select(&f,&a));
        assert(!a.compact && a.native==0x0a7);
        AtlasCaveFacade45_Words(&a,general,primary,nature,words);
        assert((words[0]&1023)==0x0b0 && (words[1]&1023)==0x0b1);
        f.dy=-1;
        assert(AtlasCaveFacade45_Select(&f,&a) && a.native==0x064);
        for(unsigned round=0;round<4;round++)
        {
            f.dry=ATLAS_CAVE45_N|(round&1?ATLAS_CAVE45_W:0)|(round&2?ATLAS_CAVE45_E:0);
            f.floor[3]=m;f.floor[1]=(m+1)%4;
            assert(AtlasCaveFacade45_Select(&f,&a) && a.native==0x064 && a.rounded==round);
            AtlasCaveFacade45_Words(&a,general,primary,nature,words);
            for(unsigned q=0;q<2;q++)
            {
                if(round&(1u<<q))
                {
                    const u16 *floor=AtlasCaveFacade45_Floor(q?(m+1)%4:m,primary,nature);
                    assert(words[q]==floor[q]);
                    assert(words[4+q]==((palettes[m]<<12)|(0x58+q)));
                }
                else
                {
                    assert((words[q]&1023)==0x82+q);
                    assert(!words[4+q]);
                }
                assert(words[q+2]==((palettes[m]<<12)|(0xA0+q)));
                assert(!words[q+6]);
            }
        }
        f.solid=ATLAS_CAVE45_N;
        f.dry=ATLAS_CAVE45_E|ATLAS_CAVE45_W;
        assert(AtlasCaveFacade45_Select(&f,&a) && a.native==0x09f && !a.rounded);
        f.roof=FALSE;
        assert(!AtlasCaveFacade45_Select(&f,&a));
        f.dy=1;assert(!AtlasCaveFacade45_Select(&f,&a));
    }
}
static void Walls(void)
{
    unsigned seen=0;
    static const unsigned palette[]={3,3,8,8};
    static const u16 *floors[]={nature+(ATLAS_NATURE_GRASS_FIRST-512)*8,
        nature+(ATLAS_NATURE_SAND_FIRST-512)*8,primary+ATLAS_ROCK_FLOOR_FIRST*8,
        nature+(ATLAS_NATURE_SNOW_FIRST-512)*8};
    for(int dx=-ATLAS_CAVE45_SIDE_REACH;dx<=ATLAS_CAVE45_SIDE_REACH;dx++)if(dx)
      for(int dy=-1;dy<=0;dy++)if(dy==0||(dx>=-2&&dx<=2))
        for(unsigned solid=0;solid<16;solid++)for(unsigned dry=0;dry<16;dry++)
        if(!(solid&dry))for(unsigned m=0;m<4;m++)
    {
        struct AtlasCaveFacade45 f={0};
        f.dx=dx;f.dy=dy;f.material=m;f.solid=solid;f.dry=dry;
        for(unsigned i=0;i<4;i++)f.floor[i]=m;
        struct AtlasCaveFacadeArt45 a;
        assert(AtlasCaveFacade45_Select(&f,&a) && !a.compact && a.palette==palette[m]);
        u16 words[8];AtlasCaveFacade45_Words(&a,general,primary,nature,words);
        if(a.floor!=255)
        {
            assert((dry&(dx<0?ATLAS_CAVE45_W:ATLAS_CAVE45_E)) && dy==0);
            assert(a.floor==m);
            for(unsigned q=0;q<4;q++)assert(words[q]==floors[m][q]);
        }
        for(unsigned q=a.floor==255?0:4;q<8;q++)
            assert(words[q]==((general[a.native*8+q]&0x0fff)|(palette[m]<<12)));
        seen++;
    }
    struct AtlasCaveFacade45 bad={0};struct AtlasCaveFacadeArt45 a;
    bad.dx=ATLAS_CAVE45_SIDE_REACH+1;assert(!AtlasCaveFacade45_Select(&bad,&a));
    bad.dx=3;bad.dy=-1;assert(!AtlasCaveFacade45_Select(&bad,&a));bad.dy=0;
    bad.dx=0;bad.material=4;assert(!AtlasCaveFacade45_Select(&bad,&a));
    printf("PASS %u Gen45 physical-frame art combinations, all four material floors, exact resident compact/full brow and threshold words\n",seen);
}
int main(void){Native();Mouth();Walls();return 0;}
