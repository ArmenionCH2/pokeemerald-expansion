/* Pure camera compositor contract. All four materials use actual generated
 * Atlas floor tables in production; exact corner transparency audited
 * against stock General 068/06A. No map, collision or height writes. */
#include "global.h"
#include "atlas_landform_polish54.h"
#include <assert.h>
#include <stdio.h>
#include <string.h>

static u16 general[4096],primary[4096],nature[4096];
static u16 gen=54, map[9], sem[9], known;
static unsigned crowns;
u16 AtlasWorld_Generation(void){return gen;}
bool8 AtlasStream_ReadLocalSemantics(const u16 *m,s32 x,s32 y,u16 *e,u16 *s)
{
    assert(m==map);
    if(x<0||x>2||y<0||y>2||!(known&(1u<<(y*3+x))))return FALSE;
    *e=m[y*3+x];*s=sem[y*3+x];return TRUE;
}
bool8 AtlasStream_MountainCrown48(const u16 *m,s32 x,s32 y,u16 id,struct AtlasMountainArt48 *art)
{
    assert(m==map&&id==(map[y*3+x]&1023));(void)art;
    return !!(crowns&(1u<<(y*3+x)));
}
static const u16 floors[]={ATLAS_NATURE_GRASS_FIRST,ATLAS_NATURE_SAND_FIRST,
    ATLAS_ROCK_FLOOR_FIRST,ATLAS_NATURE_SNOW_FIRST};
static const u16 *Floor(unsigned material)
{
    unsigned id=floors[material];return id<512?primary+id*8:nature+(id-512)*8;
}
static void Fill(unsigned p,unsigned material)
{
    map[p]=0x3000|floors[material];
    sem[p]=(190<<8)|0x10|(material<<2);
}
int main(void)
{
    for(unsigned m=0;m<4;m++)
        for(unsigned q=0;q<4;q++)
            ((u16 *)Floor(m))[q]=0x2000+16*m+q;
    for(unsigned q=0;q<4;q++)general[ATLAS_MOUNTAIN_TOP48*8+q]=0x3010+q;
    unsigned cases=0;
    for(unsigned w=0;w<2;w++)for(unsigned n=0;n<4;n++)
      for(unsigned s=0;s<4;s++)for(unsigned d=0;d<4;d++)
      for(unsigned bright=0;bright<4;bright++)
    {
        unsigned side=w?3:5,diag=w?0:2,sq=w?2:3,dq=w?0:1;
        memset(map,0,sizeof(map));memset(sem,0,sizeof(sem));
        map[4]=0x3400|ATLAS_ROCK_CLIFF_FIRST;
        sem[4]=(200<<8)|0x20|(2<<2);
        Fill(1,n);Fill(side,s);Fill(diag,d);
        known=(1<<4)|(1<<1)|(1<<side)|(1<<diag);
        crowns=(bright&1?1<<side:0)|(bright&2?1<<diag:0);
        struct AtlasMountainArt48 art={w?ATLAS_MOUNTAIN_NW48:ATLAS_MOUNTAIN_NE48,2,n};
        u16 out[8],before[8],oldMap[9],oldSem[9];
        for(unsigned q=0;q<8;q++)before[q]=0x4000+q;
        memcpy(oldMap,map,sizeof(map));memcpy(oldSem,sem,sizeof(sem));
        memcpy(out,before,sizeof(out));gen=53;
        assert(!AtlasLandformPolish54_Apply(map,1,1,&art,general,primary,nature,out));
        assert(!memcmp(out,before,sizeof(out)));gen=54;
        assert(AtlasLandformPolish54_Apply(map,1,1,&art,general,primary,nature,out));
        for(unsigned q=0;q<8;q++)
        {
            u16 want=before[q];
            if(q==sq)want=(bright&1)&&s>=2?AtlasMountainArt49_CrownWord(general,s,q):Floor(s)[q];
            if(q==dq)want=(bright&2)&&d>=2?AtlasMountainArt49_CrownWord(general,d,q):Floor(d)[q];
            assert(out[q]==want);
        }
        assert(!memcmp(map,oldMap,sizeof(map))&&!memcmp(sem,oldSem,sizeof(sem)));
        /* Blocked/wet/unavailable lower diagonal leaves that quarter exactly
         * historical; missing or physically invalid side rejects entirely. */
        for(unsigned invalid=0;invalid<3;invalid++)
        {
            known&=~(1<<diag);if(invalid){known|=1<<diag;map[diag]|=invalid==1?0x400:0;sem[diag]|=invalid==2?1:0;}
            memcpy(out,before,sizeof(out));
            assert(AtlasLandformPolish54_Apply(map,1,1,&art,general,primary,nature,out));
            assert(out[dq]==before[dq]);
            map[diag]=oldMap[diag];sem[diag]=oldSem[diag];
        }
        memcpy(out,before,sizeof(out));known&=~(1<<side);
        assert(!AtlasLandformPolish54_Apply(map,1,1,&art,general,primary,nature,out));
        assert(!memcmp(out,before,sizeof(out)));
        known|=1<<side;map[side]|=0x400;
        assert(!AtlasLandformPolish54_Apply(map,1,1,&art,general,primary,nature,out));
        assert(!memcmp(out,before,sizeof(out)));
        cases++;
    }
    printf("PASS %u Gen54 directional mixed-floor corner combinations; exact historical and protected words, physical fields unchanged\n",cases);
    return 0;
}
