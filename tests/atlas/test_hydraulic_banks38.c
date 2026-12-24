#include "global.h"
#include "atlas_world.h"
#include "atlas_plan.h"
#include "atlas_hydraulic_banks.h"
#include "atlas_tile_rules.h"
#include <assert.h>
#include <stdio.h>

/* Ordinary dry coast shares the relief tier; its unblocked floor must not
 * resolve through the hydraulic-wall branch. All solid masks retain the
 * collision flags and no wetter/equal/higher neighbor can erase the face. */
static void Masks(void)
{
    const u8 neighbors[8]={1,5,7,3,2,8,6,0};
    u16 floor=ATLAS_HYDRAULIC_WALL_FLOOR;
    u16 center=(180<<8)|ATLAS_HYDRAULIC_WALL_RELIEF|(2<<2);
    assert(AtlasHydraulicBank_IsWall(floor,center));
    assert(!AtlasHydraulicBank_IsWall(floor&~PACK_COLLISION(1),center));
    assert(!AtlasHydraulicBank_IsWall(floor,center|ATLAS_RIVER));
    assert(!AtlasHydraulicBank_IsWall(floor,center&~0x70));
    for (unsigned mask=0;mask<256;mask++)
    {
        u16 cells[9];
        cells[4]=center;
        for(unsigned i=0;i<8;i++)
            cells[neighbors[i]]=mask&(1<<i) ? center-0x300 : (210<<8)|ATLAS_RIVER;
        u16 id=ATLAS_ROCK_CLIFF_FIRST+gAtlasNatureMaskIndex[mask==255?0:mask];
        u16 entry=AtlasHydraulicBank_Render(floor,cells);
        assert(entry==(PACK_ELEVATION(3)|PACK_COLLISION(1)|id));
        assert(AtlasTiles_Render(floor,cells)==entry);
        u16 fixed,wrong=PACK_ELEVATION(3)|PACK_COLLISION(1)|(ATLAS_ROCK_CLIFF_FIRST+(id-ATLAS_ROCK_CLIFF_FIRST+1)%47);
        assert(AtlasRules_Dry(entry,floor,cells,&fixed)==ATLAS_TILE_OK && fixed==entry);
        assert(AtlasRules_Dry(wrong,floor,cells,&fixed)==ATLAS_BAD_TRANSITION && fixed==entry);
        assert(AtlasRules_Dry(entry&~PACK_COLLISION(1),floor,cells,&fixed)==ATLAS_BAD_FLAGS);
        assert(AtlasRules_Dry(floor,floor,cells,&fixed)==ATLAS_WRONG_DOMAIN);
    }
}
static u16 map[1190];
static unsigned observed[2][2];
static void Site(unsigned gen,u32 seed,s32 x,s32 y,unsigned site)
{
    assert(AtlasWorld_SetGeneration(gen));
    assert(AtlasPlan_Begin(seed));
    while(!AtlasPlan_Step(256)){}
    s32 cx=AtlasTerrain_FloorDiv(x,20),cy=AtlasTerrain_FloorDiv(y,20);
    AtlasStream_Reset();
    assert(AtlasStream_Load(map,cx,cy));
    unsigned walls=0,shoulders=0;
    for(int dy=1;dy<33;dy++)
    {
        u16 row[33];AtlasTiles_FillRow(row,cx*20-6,cy*20+dy-7,33);
        for(int dx=1;dx<34;dx++)
        {
            s32 wx=cx*20+dx-7, wy=cy*20+dy-7;
            u16 floor,semantic=AtlasTiles_Describe(wx,wy,&floor),tile,sem;
            assert(AtlasStream_ReadLocalSemantics(map,dx,dy,&tile,&sem));
            assert(sem==semantic && tile==row[dx-1] && tile==AtlasTerrain_Tile(wx,wy));
            struct AtlasCell cell;AtlasTerrain_Sample(wx,wy,&cell);
            if(cell.landform==ATLAS_HYDRAULIC_WALL)
            {
                assert(gen==38 && cell.waterform==ATLAS_DRY);
                assert(AtlasHydraulicBank_IsWall(floor,semantic));
                assert(tile&PACK_COLLISION(1));assert(!(tile&PACK_COLLISION(2)));
                assert(AtlasTiles_IsCliff(tile&1023));
                if(dx>=2 && dx<33 && dy>=2 && dy<32)
                {
                    u16 window[25];
                    for(int iy=-2;iy<=2;iy++)for(int ix=-2;ix<=2;ix++)
                        window[(iy+2)*5+ix+2]=map[(dy+iy)*35+dx+ix];
                    assert(AtlasRules_CheckWorld(window,wx,wy)==ATLAS_TILE_OK);
                }
                walls++;
            }
            if(cell.landform==ATLAS_HYDRAULIC_SHOULDER)
            {
                assert(gen==38 && cell.waterform==ATLAS_DRY);
                assert(!(tile&PACK_COLLISION(3)) && (semantic&0xff)==(2<<2));
                shoulders++;
            }
        }
    }
    printf("gen%u site%u: %u actual rock wall and %u shoulder tiles; exact row/point/stream\n",gen,site,walls,shoulders);
    if(gen==37) assert(!walls && !shoulders);
    else {observed[site][0]+=walls;observed[site][1]+=shoulders;}
}
int main(void)
{
    assert(AtlasWorld_SetGeneration(38));
    Masks();
    for(unsigned gen=37;gen<=38;gen++)
    {
        Site(gen,2928217779u,33412339,-4255968,0);
        Site(gen,2928217779u,15042141,3404742,1);
        Site(gen,0,2500279,3404742,0); // Two adjacent enclosed wall caps.
    }
    for(unsigned site=0;site<2;site++)assert(observed[site][0] && observed[site][1]);
    puts("PASS 256 native wall mask combinations, historical walls absent, real blocked dry banks and traversable shoulders");
}
