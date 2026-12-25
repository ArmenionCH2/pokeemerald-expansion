/* Source-exact native convex sandy coast corners. Actual Route109/118
 * source words, all 256 wet stencils, per-neighbor vetoes, and paired
 * natural ready-ring scenes prove this is an art-only change. */
#include "global.h"
#include "atlas_world.h"
#include "atlas_plan.h"
#include "atlas_shore_art50.h"
#include "atlas_hydraulic.h"
#include "atlas_ford.h"
#include "atlas_surface_depth.h"
#include <assert.h>
#include <stdio.h>
#include <string.h>
static u16 general[4096],map[1190];
static const u8 indexOf[8]={1,5,7,3,2,8,6,0};
static const u16 native145[4]={0x51d7,0x51d9,0,0x51d4},
                 native146[4]={0x55d8,0x59d1,0x5dd2,0};
static void Render(u16 gen,const u16 cells[9],u16 id,const u16 *base,u16 out[8])
{
    memcpy(out,base,16);
    AtlasShoreArt50_Words(gen,id,cells,base,gAtlasNatureMetatiles,general,out);
}
static unsigned Id(const u16 cells[9])
{
    u8 mask,mat=AtlasShore_Material(cells,53,&mask);
    return AtlasTiles_Water(mask,mat,cells[4]&3);
}
static void SourceCount(const char *path,unsigned expected145,unsigned expected146)
{
    FILE *f=fopen(path,"rb");assert(f);
    unsigned left=0,right=0;
    for(;;)
    {
        int lo=fgetc(f);if(lo==EOF)break;
        int hi=fgetc(f);assert(hi!=EOF);
        unsigned id=(lo|hi<<8)&1023;
        left+=id==0x145;right+=id==0x146;
    }
    fclose(f);assert(left==expected145&&right==expected146);
}
static void Exhaust(void)
{
    unsigned count=0,veto=0;
    assert(!memcmp(general+0x145*8+4,native145,8));
    assert(!memcmp(general+0x146*8+4,native146,8));
    for(unsigned form=ATLAS_SEA;form<=ATLAS_LAKE;form++)
    for(unsigned mask=0;mask<256;mask++)
    {
        u16 cells[9]={0};cells[4]=form;
        for(unsigned i=0;i<8;i++)cells[indexOf[i]]=mask&(1u<<i)?form:4;
        unsigned target=0;
        if(form==ATLAS_SEA)
        {
            if(gAtlasNatureMaskIndex[mask]==gAtlasNatureMaskIndex[0x4c])target=0x145;
            if(gAtlasNatureMaskIndex[mask]==gAtlasNatureMaskIndex[0x26])target=0x146;
        }
        unsigned id=Id(cells);
        const u16 *base=gAtlasNatureMetatiles+(id-512)*8;
        u16 old[8],now[8];Render(53,cells,id,base,old);Render(54,cells,id,base,now);
        if(target)
        {
            assert(memcmp(old,now,16) && !memcmp(now+4,general+target*8+4,8));
            assert(!memcmp(old,now,8));
            for(unsigned q=0;q<4;q++)assert(!!old[q+4]==!!now[q+4]);
            count++;
        }
        else assert(!memcmp(old,now,16));
        for(unsigned i=0;i<8;i++)
        {
            unsigned j=indexOf[i];if(cells[j]&3)continue;
            static const u16 blocked[]={0,8,12,0x64};
            for(unsigned n=0;n<4;n++)
            {
                cells[j]=blocked[n];
                unsigned id2=Id(cells);
                const u16 *b2=gAtlasNatureMetatiles+(id2-512)*8;
                Render(53,cells,id2,b2,old);Render(54,cells,id2,b2,now);
                assert(!memcmp(old,now,16));
                veto++;
            }
            cells[j]=4;
        }
    }
    assert(count==16);
    printf("PASS %u stock convex sandy masks, %u material/escarpment vetoes; all 768 form/mask combinations\n",count,veto);
}
struct Site54 {u32 seed;s32 x,y;u16 role;};
static const struct Site54 sites[]={
    {2928217779u,21524784,1915120,0x145},
    {2928217779u,11408707,2340729,0x145},
    {1571784640u,32714663,1915160,0x146},
    {3833228140u,18330545,638336,0x145},
    {1571784640u,11107481,2340739,0x146}
};
struct Receipt54{u16 entry,semantic,depth,water[4],words[8];u8 swim,ford,dive,role;};
static struct Receipt54 Read54(const struct Site54 *site,u16 gen)
{
    assert(AtlasWorld_SetGeneration(gen));assert(AtlasPlan_Begin(site->seed));while(!AtlasPlan_Step(256)){}
    s32 cx=AtlasTerrain_FloorDiv(site->x,20),cy=AtlasTerrain_FloorDiv(site->y,20),
        x=site->x-cx*20+7,y=site->y-cy*20+7;
    AtlasStream_Reset();assert(AtlasStream_Load(map,cx,cy));
    struct Receipt54 r={0};assert(AtlasStream_ReadLocalSemantics(map,x,y,&r.entry,&r.semantic));
    assert((r.semantic&3)==ATLAS_SEA && !(r.semantic&0xf0));
    assert(r.entry==AtlasTerrain_Tile(site->x,site->y));
    r.swim=AtlasStream_Swimmable(map,x,y);r.dive=AtlasStream_Diveable(map,x,y);
    r.ford=AtlasStream_Ford(map,x,y,NULL);r.role=AtlasStream_HydraulicRole(map,x,y);
    r.depth=AtlasStream_Depth(map,x,y);
    assert(AtlasStream_SurfaceWater(map,x,y,r.water));
    unsigned id=r.entry&1023;const u16 *base=gAtlasNatureMetatiles+(id-512)*8;
    memcpy(r.words,base,16);
    assert(AtlasShoreArt50_Read(map,x,y,id,base,general,r.words)==(gen>=54));
    assert(r.swim && !r.ford && !r.dive && !r.role && r.depth==1);
    // Stale owner/pending map may never publish a native replacement.
    u16 rejected[8];memset(rejected,0xa5,sizeof(rejected));
    assert(!AtlasShoreArt50_Read(map+1,x,y,id,base,general,rejected));
    for(unsigned q=0;q<8;q++)assert(rejected[q]==0xa5a5);
    return r;
}
int main(void)
{
    FILE *f=fopen("data/tilesets/primary/general/metatiles.bin","rb");assert(f);
    for(unsigned i=0;i<4096;i++){int lo=fgetc(f),hi=fgetc(f);assert(lo>=0&&hi>=0);general[i]=(u16)(lo|hi<<8);}
    assert(fgetc(f)==EOF);fclose(f);
    SourceCount("data/layouts/Route109/map.bin",10,15);
    SourceCount("data/layouts/Route118/map.bin",7,4);
    Exhaust();
    for(unsigned i=0;i<sizeof(sites)/sizeof(*sites);i++)
    {
        const struct Site54 *site=&sites[i];
        struct Receipt54 before=Read54(site,53),after=Read54(site,54);
        assert(before.entry==after.entry && before.semantic==after.semantic && before.depth==after.depth);
        assert(before.swim==after.swim && before.ford==after.ford && before.dive==after.dive && before.role==after.role);
        assert(!memcmp(before.water,after.water,8) && !memcmp(before.words,after.words,8));
        assert(memcmp(before.words+4,after.words+4,8));
        assert(!memcmp(after.words+4,general+site->role*8+4,8));
        printf("PASS natural seed%u (%d,%d) packed%04x stock%03x depth%u unchanged geometry/swim/foreground footprint\n",site->seed,site->x,site->y,after.entry,site->role,after.depth);
    }
    return 0;
}
