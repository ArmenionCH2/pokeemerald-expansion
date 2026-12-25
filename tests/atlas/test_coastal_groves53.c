/* Generation53 coastal canopy proposals are applied only to the existing
 * dry green low beach; the real 5x5 route bypass is proved against the
 * complete native terrain stencil, not a mocked coast or a scene stamp. */
#include "global.h"
#include "atlas_world.h"
#include "atlas_plan.h"
#include "atlas_vegetation.h"
#include "atlas_tile_rules.h"
#include <assert.h>
#include <stdio.h>
static u16 map[1190];
static unsigned anchors,treeTiles,oldTreeTiles,coastCells;
static s32 originalX[3600],originalY[3600];
static void Site(u32 seed,s32 x,s32 y)
{
    assert(AtlasWorld_SetGeneration(53));
    assert(AtlasPlan_Begin(seed));while(!AtlasPlan_Step(256)){}
    unsigned before=anchors, count=0, nearest=9999;
    s32 closestX=0,closestY=0;
    s32 cx=AtlasTerrain_FloorDiv(x,20),cy=AtlasTerrain_FloorDiv(y,20);
    for(s32 j=-1;j<=1;j++)for(s32 i=-1;i<=1;i++)
    {
        s32 bx=(cx+i)*20,by=(cy+j)*20;
        AtlasStream_Reset();assert(AtlasStream_Load(map,cx+i,cy+j));
        for(s32 dy=0;dy<20;dy++)
        {
          u16 row[20];AtlasTiles_FillRow(row,bx,by+dy,20);
          for(s32 dx=0;dx<20;dx++)
          {
            s32 wx=bx+dx,wy=by+dy;struct AtlasCell c;
            AtlasTerrain_Sample(wx,wy,&c);
            if(c.landform!=ATLAS_COAST||c.elevation>122||c.waterform)continue;
            coastCells++;
            u16 floor,tile=AtlasTerrain_Tile(wx,wy),sem=AtlasTiles_Describe(wx,wy,&floor);
            assert(tile==map[(dy+7)*35+dx+7] && tile==row[dx]);
            if(!AtlasVegetation_IsTree(tile))continue;
            treeTiles++;assert(count<3600);
            originalX[count]=wx;originalY[count++]=wy;
            assert((sem&255)==0 && c.elevation>=121 && tile&PACK_COLLISION(1));
            assert(AtlasTerrain_BeachClear52(wx,wy,&c,8));
            unsigned part=AtlasVegetation_Part(tile),first=AtlasVegetation_First(tile);
            if(part)continue;
            anchors++;
            unsigned distance=(wx>x?wx-x:x-wx)+(wy>y?wy-y:y-wy);
            if(distance<nearest){nearest=distance;closestX=wx;closestY=wy;}
            u16 halo[25],floors[9],entries[9],replacement[9];
            for(s32 hy=-1;hy<=3;hy++)for(s32 hx=-1;hx<=3;hx++)
            {
                u16 actual=AtlasTerrain_Tile(wx+hx,wy+hy),p;
                halo[(hy+1)*5+hx+1]=AtlasTiles_Describe(wx+hx,wy+hy,&p);
                if(hx>=0&&hx<3&&hy>=0&&hy<3)
                {
                    unsigned at=hy*3+hx;
                    assert((actual&1023)==first+at && actual&PACK_COLLISION(1));
                    floors[at]=p;entries[at]=actual;
                }
                else assert(!(actual&PACK_COLLISION(1)) && !(actual&PACK_COLLISION(2)));
            }
            assert(AtlasVegetation_CoastalHalo53(halo));
            assert(AtlasRules_Crown(entries,floors,halo,replacement)==ATLAS_TILE_OK);
          }
        }
    }
    if(anchors>before)printf("nearest low coastal complete crown seed=%u anchor=(%d,%d), %u tiles from site\n",seed,closestX,closestY,nearest);
    assert(AtlasWorld_SetGeneration(52));assert(AtlasPlan_Begin(seed));while(!AtlasPlan_Step(256)){}
    for(unsigned n=0;n<count;n++)
    {
        u16 floor,entry=AtlasTerrain_Tile(originalX[n],originalY[n]);
        u16 semantic=AtlasTiles_Describe(originalX[n],originalY[n],&floor);
        assert((semantic&255)==0 && !(entry&0xC00));
        oldTreeTiles+=AtlasVegetation_IsTree(entry);
    }
    printf("seed=%u natural coast %u anchors, cumulative crown tiles=%u\n",seed,anchors-before,treeTiles);
}
int main(void)
{
    assert(AtlasWorld_SetGeneration(53));
    u16 halo[25];for(unsigned i=0;i<25;i++)halo[i]=121<<8;
    assert(AtlasVegetation_CoastalHalo53(halo));
    for(unsigned i=0;i<25;i++)
    {
        for(unsigned low=1;low<256;low++)
        {
            halo[i]=(121<<8)|low;assert(!AtlasVegetation_CoastalHalo53(halo));
        }
        halo[i]=120<<8;assert(!AtlasVegetation_CoastalHalo53(halo));
        halo[i]=124<<8;assert(!AtlasVegetation_CoastalHalo53(halo));
        halo[i]=121<<8;
    }
    Site(2928217779u,11408747,2340755);
    Site(1571784640u,11107468,2340757);
    assert(coastCells>=500 && anchors>=2 && treeTiles>=18 && !oldTreeTiles);
    printf("PASS Gen53 actual coastal groves: %u dry coast tiles, %u complete crowns, %u crown parts, Gen52 historically tree-free\n",coastCells,anchors,treeTiles);
    return 0;
}
