/* Read stock General source words and the actual linked generated Atlas
 * terrain roles. Exhaustive crown blending keeps every partial material
 * contact/upper layer unchanged. No source hand-drawn test pictures. */
#include "global.h"
#include "atlas_world.h"
#include "atlas_mountain_art49.h"
#include <assert.h>
#include <stdio.h>
#include <string.h>
static u16 general[4096];
u16 AtlasWorld_Generation(void){return 49;}

static void ReadGeneral(void)
{
    FILE *f=fopen("data/tilesets/primary/general/metatiles.bin","rb");
    assert(f);
    for(unsigned i=0;i<4096;i++)
    {
        int lo=fgetc(f),hi=fgetc(f);
        assert(lo>=0&&hi>=0);
        general[i]=(unsigned)lo|((unsigned)hi<<8);
    }
    assert(fgetc(f)==EOF);
    fclose(f);
    assert(general[0x71*8]==0x3062 && general[0x71*8+1]==0x3063
        && general[0x71*8+2]==0x3072 && general[0x71*8+3]==0x3073);
}
static bool8 Range(unsigned id,unsigned first,unsigned n)
{return id>=first&&id<first+n;}
static bool8 ExactBorderOwner(unsigned id,unsigned material)
{
    bool8 yes=FALSE;
    if(material==2)
    {
        yes=Range(id,431,4)||Range(id,482,15)||Range(id,192,31)
            ||Range(id,352,15)||Range(id,337,15);
        for(unsigned i=0;i<62;i++)yes|=id==gAtlasPairNotch[i];
    }
    else if(material==3)
    {
        yes=Range(id,896,4)||Range(id,497,15)||Range(id,224,31)||Range(id,322,15);
        for(unsigned i=62;i<93;i++)yes|=id==gAtlasPairNotch[i];
    }
    return yes;
}
static struct AtlasMountainNeighbor48 Floor(unsigned id,unsigned material)
{
    return (struct AtlasMountainNeighbor48){PACK_ELEVATION(3)|id,(218<<8)|(3<<4)|(material<<2),TRUE};
}
static unsigned Roles(void)
{
    unsigned pure=0,owned=0,masks=0,retained=0,replaced=0,allMixed=0,gradePairs=0;
    static const unsigned baseIds[]={ATLAS_NATURE_GRASS_FIRST,ATLAS_NATURE_SAND_FIRST,
                                    ATLAS_ROCK_FLOOR_FIRST,ATLAS_NATURE_SNOW_FIRST};
    for(unsigned id=0;id<1024;id++)
    {
        bool8 globalCandidate=ExactBorderOwner(id,2)||ExactBorderOwner(id,3);
        assert(AtlasMountainArt49_CrownId(id)==globalCandidate);
        for(unsigned m=2;m<=3;m++)
        {
            bool8 expectedOwner=ExactBorderOwner(id,m);
            const u16 *base=id<512?gAtlasPrimaryMetatiles+id*8:gAtlasNatureMetatiles+(id-512)*8;
            const u16 *full=m==2?gAtlasPrimaryMetatiles+431*8:gAtlasNatureMetatiles+(896-512)*8;
            unsigned expectedMask=0;
            if(expectedOwner)
            {
                owned++;
                if(Range(id,baseIds[m],4)){expectedMask=15;pure++;}
                else
                    for(unsigned q=0;q<4;q++)
                        if(base[q]==full[q])expectedMask|=1u<<q;
            }
            unsigned mask=AtlasMountainArt49_InteriorMask(id,m,gAtlasPrimaryMetatiles,gAtlasNatureMetatiles);
            assert(mask==expectedMask);
            struct AtlasMountainNeighbor48 center=Floor(id,m),near[4];
            for(unsigned q=0;q<4;q++)near[q]=Floor(baseIds[m],m);
            struct AtlasMountainArt48 art={ATLAS_MOUNTAIN_TOP48,m,255};
            bool8 selected=AtlasMountainArt49_Crown(center,near,&art);
            assert(selected==!!mask);
            u16 out[8];
            for(unsigned q=0;q<8;q++)out[q]=0xCAFE;
            bool8 written=AtlasMountainArt49_GroundWords(&art,id,base,general,gAtlasPrimaryMetatiles,gAtlasNatureMetatiles,out);
            assert(written==selected);
            if(!mask)
            {
                if(expectedOwner)allMixed++;
                for(unsigned q=0;q<8;q++)assert(out[q]==0xCAFE);
            }
            else
            {
                masks++;
                assert(art.native==0x71&&art.faceMaterial==m&&art.floorMaterial==255);
                for(unsigned q=0;q<8;q++)
                {
                    if(q<4&&(mask&(1u<<q)))
                    {
                        assert(out[q]==((general[0x71*8+q]&0x0FFF)|((m==2?8:9)<<12)));
                        replaced++;
                    }
                    else
                    {
                        assert(out[q]==base[q]);
                        retained++;
                    }
                }
                // No crown on an unowned, collision-bearing, low platform
                // or unsupported (one neighbor) lookalike metatile.
                struct AtlasMountainNeighbor48 wrong=center;wrong.ordinary=FALSE;
                assert(!AtlasMountainArt49_Crown(wrong,near,&art));
                wrong=center;wrong.entry|=0x400;
                assert(!AtlasMountainArt49_Crown(wrong,near,&art));
                wrong=center;wrong.semantic=(wrong.semantic&~0x70)|0x10;
                assert(!AtlasMountainArt49_Crown(wrong,near,&art));
                near[0].ordinary=near[1].ordinary=near[2].ordinary=FALSE;
                assert(!AtlasMountainArt49_Crown(center,near,&art));
            }
            if(expectedOwner)
            {
                // Exact existing movement grade eligibility for all these
                // real border IDs, across mixed-material ordinary steps.
                // Same tier quantized height and real cross-tier pass
                // remain reciprocal; camera-only words cannot change it.
                for(unsigned target=0;target<4;target++)
                {
                    if(target==m)continue;
                    u16 from=PACK_ELEVATION(3)|id,to=PACK_ELEVATION(3)|baseIds[target];
                    u16 a=(200<<8)|(2<<4)|(m<<2),b=(204<<8)|(2<<4)|(target<<2);
                    s8 up=AtlasClimb_Grade(from,to,a,b,0),down=AtlasClimb_Grade(to,from,b,a,0);
                    assert(up==1&&down==-1&&AtlasClimb_GradeKnown(from,to,a,b,up)
                        &&AtlasClimb_GradeKnown(to,from,b,a,down));
                    a=(200<<8)|0x80|(1<<4)|(m<<2);b=(201<<8)|(2<<4)|(target<<2);
                    up=AtlasClimb_Grade(from,to,a,b,1);down=AtlasClimb_Grade(to,from,b,a,-1);
                    assert(up==1&&down==-1&&AtlasClimb_GradeKnown(from,to,a,b,up)
                        &&AtlasClimb_GradeKnown(to,from,b,a,down));
                    gradePairs+=2;
                }
            }
        }
    }
    assert(pure==8&&owned>100&&allMixed>0&&masks>40&&retained>replaced);
    printf("PASS Gen49 1024 exact material IDs x2, %u genuine owner roles, %u crown-eligible and %u fully mixed untouched roles, %u source lower crown words / %u retained original edge+overlay words, %u mixed reciprocal grade pairs\n",
        owned,masks,allMixed,replaced,retained,gradePairs);
    return masks;
}
static void CliffWords(void)
{
    static const u16 roles[]={0x68,0x69,0x6A,0x70,0x72,0x78,0x79,0x7A,0x7C,0x91,0xA9};
    unsigned cases=0;
    for(unsigned i=0;i<sizeof(roles)/sizeof(*roles);i++)
        for(unsigned face=0;face<4;face++)
            for(unsigned floor=0;floor<5;floor++)
            {
                struct AtlasMountainArt48 a={roles[i],face,floor==4?255:floor};
                u16 original[8],gen49[8];
                AtlasMountainArt48_Words(&a,general,gAtlasPrimaryMetatiles,gAtlasNatureMetatiles,original);
                AtlasMountainArt49_CliffWords(&a,general,gAtlasPrimaryMetatiles,gAtlasNatureMetatiles,gen49);
                assert(!memcmp(original,gen49,sizeof(original)));
                if((floor==2||floor==3)&&AtlasMountainArt49_LowerDirection(a.native)<4)
                {
                    a.floorMaterial|=ATLAS_MOUNTAIN_CROWN_FLOOR49;
                    AtlasMountainArt49_CliffWords(&a,general,gAtlasPrimaryMetatiles,gAtlasNatureMetatiles,gen49);
                    for(unsigned q=0;q<4;q++)
                    {
                        assert(gen49[q]==((general[0x71*8+q]&0x0FFF)|((floor==2?8:9)<<12)));
                        assert(gen49[q+4]==original[q+4]);
                    }
                    cases++;
                }
            }
    assert(cases==56);
    puts("PASS Gen49 56 actual-source transparent rock/snow underlays; every legacy native face and upper word unchanged");
}
int main(void)
{
    ReadGeneral();
    Roles();CliffWords();
    return 0;
}
