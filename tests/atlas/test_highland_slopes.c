#include "global.h"
#include "atlas_world.h"
#include "atlas_plan.h"
#include "atlas_tiles.h"
#include "atlas_climb.h"
#include <assert.h>
#include <stdio.h>

static u16 map[35*34],backup[35*34];
static unsigned oldQuarters,newQuarters,noneQuarters,materialNew[4];

static bool8 NewWord(u16 word)
{
    unsigned graphic=word&1023;
    for(unsigned i=0;i<128;i++)
        if(gAtlasHighlandSlopeWords[i] && (gAtlasHighlandSlopeWords[i]&1023)==graphic)return TRUE;
    return FALSE;
}

/* Independent original level mask: a prepared 2x2 stencil spans four
 * floor centers; old terrain grades use either elevation/4 or relief tier.
 * The choice of new artwork is intentionally a separate condition. */
static u16 Expected(unsigned version,unsigned material,unsigned q,const u16 *cells)
{
    const unsigned position[]={0,1,3,4};
    unsigned tier[4],height[4],level[4],min=255,mask=0;
    bool8 sameTier=TRUE,allHigh=TRUE,pass=FALSE;
    for(unsigned i=0;i<4;i++)
    {
        unsigned v=cells[position[i]];
        if((v&3) || ((v>>2)&3)!=material)return 0;
        tier[i]=(v>>4)&7;height[i]=v>>8;
        if(tier[i]!=tier[0])sameTier=FALSE;
        if(height[i]<=164)allHigh=FALSE;
        if(v&0x80)pass=TRUE;
    }
    if(!sameTier && !pass
     && !((tier[0]==1 && tier[2]==0 && height[0]<=164)
         || (tier[1]==1 && tier[3]==0 && height[1]<=164)))return 0;
    for(unsigned i=0;i<4;i++)
    {
        level[i]=sameTier?height[i]/4:tier[i];
        if(level[i]<min)min=level[i];
    }
    for(unsigned i=0;i<4;i++)if(level[i]>min)mask|=1u<<i;
    if(version>=34 && sameTier && tier[0]<=3 && allHigh && material!=1)
    {
        u16 w=gAtlasHighlandSlopeWords[(material?64:0)+mask*4+3-q];
        return w && material==3 ? (w&4095)|0x9000 : w;
    }
    return gAtlasSlopeWords[material*64+mask*4+3-q];
}
static void Check(unsigned gen,unsigned mat,unsigned q,const u16 cells[9])
{
    u16 actual=AtlasSlope_Quarter(mat,q,cells),expected=Expected(gen,mat,q,cells);
    assert(actual==expected);
    if(!actual)noneQuarters++;
    else if(NewWord(actual))
    {
        unsigned palette=mat==0?2:mat==2?8:9;
        assert(gen>=34 && mat!=1 && actual>>12==palette);
        materialNew[mat]++;newQuarters++;
    }
    else oldQuarters++;
}

static void Synthetic(void)
{
    for(unsigned gen=3;gen<=34;gen++)
    {
        assert(AtlasWorld_SetGeneration(gen));
        for(unsigned mat=0;mat<4;mat++)for(unsigned tier=0;tier<8;tier++)
        for(unsigned mask=0;mask<16;mask++)for(unsigned q=0;q<4;q++)
        {
            u16 cells[9]={0};
            const int p[]={0,1,3,4};
            const unsigned heightSets[][2]={{160,164},{164,168},{165,168},{172,176},{248,252}};
            for(unsigned h=0;h<sizeof(heightSets)/sizeof(*heightSets);h++)
            {
                for(unsigned i=0;i<4;i++)
                    cells[p[i]]=(heightSets[h][(mask>>i)&1]<<8)|(tier<<4)|(mat<<2);
                Check(gen,mat,q,cells);
            }
        }
    }
    u32 random=0xE9D0B727u;
    for(unsigned n=0;n<200000;n++)
    {
        u16 cells[9]={0};unsigned mat=n%4,q=(n>>2)%4;
        const unsigned p[]={0,1,3,4};
        for(unsigned i=0;i<4;i++)
        {
            random^=random<<13;random^=random>>17;random^=random<<5;
            unsigned tier=(random>>4)&7,material=mat,water=0;
            if(n&16)tier=(n>>5)&7;
            if(i!=3-q && (random&0x10000) && !(n&256))material=random&3;
            if((random&0x20000) && !(n&512))water=random&3;
            cells[p[i]]=((random>>24)<<8)|(tier<<4)|(material<<2)|water|(random&128);
        }
        Check(34,mat,q,cells);
    }
    assert(newQuarters && oldQuarters && noneQuarters && materialNew[0] && !materialNew[1] && materialNew[2] && materialNew[3]);
    printf("PASS highland scope, quantized masks, 32 generation gates, wet/mixed-material/steep/pass/lowland fallback: old=%u new=%u none=%u\n",oldQuarters,newQuarters,noneQuarters);
}

static void Actual(void)
{
    const struct {u32 seed;s32 x,y;} sites[]={
        {0,32978489,3617412},{0,32978497,3617308},{0,32978477,3617332},{0,25046869,3617438},
        {2928217779u,16697876,1489429},{1704718496u,23377083,3191957},
        {0,0,212940},{0,ATLAS_WORLD_WIDTH-1,212940},
    };
    unsigned painted=0,actualNew=0,actualMaterials[4]={0};
    for(unsigned s=0;s<sizeof(sites)/sizeof(*sites);s++)
    {
        assert(AtlasPlan_Begin(sites[s].seed));while(!AtlasPlan_Step(256)){}
        AtlasStream_Reset();
        s32 cx=AtlasTerrain_FloorDiv(sites[s].x,20),cy=AtlasTerrain_FloorDiv(sites[s].y,20);
        assert(AtlasStream_Load(map,cx,cy));
        memcpy(backup,map,sizeof(map));
        for(s32 y=7;y<27;y++)for(s32 x=7;x<27;x++)
        {
            u16 nativeTile=map[y*35+x],id=nativeTile&1023;
            unsigned material=AtlasSlope_Material(id);
            u16 words[4],semantic[9],expected[4],unused;
            for(unsigned i=0;i<9;i++)
            {
                s32 wx=cx*20+x-7+(s32)(i%3)-1,wy=cy*20+y-7+(s32)(i/3)-1;
                semantic[i]=AtlasTiles_Describe(wx,wy,&unused);
                assert(semantic[i]==AtlasTiles_Describe(wx-ATLAS_WORLD_WIDTH,wy,&unused));
            }
            bool8 show=AtlasStream_Slope(map,x,y,id,words),out=FALSE;
            if(material<4 && ((semantic[4]>>2)&3)==material)
                for(unsigned q=0;q<4;q++)
                {
                    expected[q]=Expected(34,material,q,semantic+q+(q>>1));
                    out|=expected[q]!=0;
                }
            assert(show==out);
            if(!show)continue;
            assert(!(nativeTile&0xC00));
            assert(!memcmp(words,expected,sizeof(words)));
            painted++;
            for(unsigned q=0;q<4;q++)if(NewWord(words[q]))
            {
                actualNew++;actualMaterials[material]++;
                assert(!(semantic[4]&3));
                assert(!AtlasStream_Slope(map+1,x,y,id,words));
            }
        }
        assert(!memcmp(map,backup,sizeof(map)));
    }
    assert(painted && actualNew && actualMaterials[0] && actualMaterials[2] && actualMaterials[3] && !actualMaterials[1]);
    printf("PASS actual ready stream vs independent selector, seam and collision: %u painted tiles, %u new grass/rock/snow quarters (%u/%u/%u)\n",
           painted,actualNew,actualMaterials[0],actualMaterials[2],actualMaterials[3]);
}

int main(void)
{
    Synthetic();Actual();
}
