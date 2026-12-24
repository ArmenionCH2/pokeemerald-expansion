#include "global.h"
#include "atlas_world.h"
#include "atlas_plan.h"
#include "atlas_tiles.h"
#include "atlas_vegetation.h"
#include "atlas_tile_rules.h"
#include "atlas_swim.h"
#include "atlas_climb.h"
#include "atlas_slope.h"
#include <assert.h>
#include <stdio.h>

/* Natural terrain fingerprint witnesses from the generation36 geographic
 * survey; not injected actors, synthetic map stamps or edited native saves. */
static const struct { s32 x,y; u16 role; } sites[]={
    {16697795,1489312,ATLAS_SOLID_ROCK_BOULDER},
    {38405137,4043085,ATLAS_SOLID_ROCK_BOULDER},
    {3548302,-7292784,ATLAS_SOLID_GRASS_BOULDER},
};
static u16 map[35*34];
static void Begin(u32 seed,unsigned generation)
{
    assert(AtlasWorld_SetGeneration(generation));
    assert(AtlasPlan_Begin(seed));
    while(!AtlasPlan_Step(256)){}
    AtlasStream_Reset();
}
static void HaloPolicy(void)
{
    unsigned n=0;
    for(unsigned role=0;role<2;role++)
        for(unsigned tier=0;tier<4;tier++)
        {
            u16 proposal=PACK_ELEVATION(3)|(role?ATLAS_SOLID_GRASS_BOULDER:ATLAS_SOLID_ROCK_BOULDER);
            unsigned material=role?0:2;
            u16 center=(190<<8)|(tier<<4)|(material<<2),halo[25];
            for(unsigned i=0;i<25;i++)halo[i]=center+(i&1?256:0);
            assert(AtlasVegetation_BoulderHalo(proposal,halo));
            assert(!AtlasVegetation_BoulderHalo(proposal|PACK_COLLISION(1),halo));
            // Each of water, pass reservation, other relief tier, material,
            // excessive altitude variance must disqualify any halo member.
            for(unsigned i=0;i<25;i++)
            {
                u16 old=halo[i];
                static const u16 changes[]={1,2,4,8,16,32,64,128,3<<8};
                for(unsigned j=0;j<sizeof(changes)/sizeof(*changes);j++)
                {
                    if(j==8)halo[i]=center+(3<<8);
                    else halo[i]=old^changes[j];
                    assert(!AtlasVegetation_BoulderHalo(proposal,halo));
                    n++;
                }
                halo[i]=old;
            }
        }
    printf("PASS %u rejected wet/pass/tier/material/height boulder halo faults\n",n);
}
static bool8 IsSolid(u16 entry)
{
    return AtlasVegetation_IsBoulder(entry)
        && (entry&0xFC00)==(PACK_ELEVATION(3)|PACK_COLLISION(1));
}
static void CheckSite(unsigned n)
{
    s32 wx=sites[n].x,wy=sites[n].y,cx=AtlasTerrain_FloorDiv(wx,20),cy=AtlasTerrain_FloorDiv(wy,20);
    u16 expected=PACK_ELEVATION(3)|PACK_COLLISION(1)|sites[n].role;
    u16 cells[25],halo[25],row[5];
    assert(AtlasTerrain_Tile(wx,wy)==expected);
    assert(AtlasTerrain_Tile(wx-ATLAS_WORLD_WIDTH,wy)==expected);
    assert(AtlasTerrain_Tile(wx+ATLAS_WORLD_WIDTH,wy)==expected);
    assert(AtlasRules_Placement(expected)==ATLAS_BOULDER);
    assert(AtlasRules_Inspect(expected).behavior==MB_NORMAL);
    assert(AtlasRules_Inspect(expected).layer==1);
    assert(gAtlasPrimaryMetatiles[sites[n].role*8+4] & 1023);
    assert(!AtlasSwim_Water(expected) && AtlasSlope_Material(sites[n].role)>=4);
    u16 ignored;halo[12]=AtlasTiles_Describe(wx,wy,&ignored);
    for(s32 y=-2;y<=2;y++)
    {
        AtlasTiles_FillRow(row,wx-2,wy+y,5);
        for(s32 x=-2;x<=2;x++)
        {
            unsigned i=(y+2)*5+x+2;
            u16 floor; halo[i]=AtlasTiles_Describe(wx+x,wy+y,&floor);
            cells[i]=AtlasTerrain_Tile(wx+x,wy+y);assert(cells[i]==row[x+2]);
            if(i==12)assert(floor==(PACK_ELEVATION(3)|sites[n].role));
            // Full ring of ordinary walking cells provides a local bypass;
            // distant terrain need not be universally traversable.
            if(x>=-1 && x<=1 && y>=-1 && y<=1 && (x||y))
                assert(!(cells[i]&0xC00));
            if((x==0 && (y==1 || y==-1)) || (y==0 && (x==1 || x==-1)))
            {
                assert(!AtlasClimb_Grade(expected,cells[i],halo[12],halo[i],y));
                assert(!AtlasClimb_Grade(cells[i],expected,halo[i],halo[12],-y));
            }
        }
    }
    assert(AtlasRules_CheckWorld(cells,wx,wy)==ATLAS_TILE_OK);
    cells[12]&=~PACK_COLLISION(1);
    assert(AtlasRules_CheckWindow(cells)==ATLAS_BAD_FLAGS);
    AtlasStream_Reset();
    assert(AtlasStream_Load(map,cx,cy));
    s32 x=wx-cx*20+7,y=wy-cy*20+7;
    u16 actual,sem;
    assert(AtlasStream_ReadLocalSemantics(map,x,y,&actual,&sem));
    assert(actual==expected && IsSolid(actual) && (sem&3)==ATLAS_DRY);
    assert(!AtlasStream_Swimmable(map,x,y));
    for(s32 dy=-1;dy<=1;dy++)for(s32 dx=-1;dx<=1;dx++)
        if(dx || dy)assert(!(map[(y+dy)*35+x+dx]&0xC00));
    // Move the stream ring away and back, without replacing map contents.
    for(unsigned pass=0;pass<2;pass++)
    {
        s32 next=pass?cx:cx+1;
        for(unsigned tick=0;tick<300;tick++)AtlasStream_Tick(next,cy,10,10);
        assert(AtlasStream_Load(map,next,cy));
    }
    assert(AtlasStream_ReadLocalSemantics(map,x,y,&actual,&sem) && actual==expected);
    printf("PASS native packed solid role%u at (%d,%d), dry detour, direct/row/cold/rebased stream\n",
           sites[n].role,wx,wy);
}
int main(void)
{
    setbuf(stdout,NULL);
    Begin(2928217779u,35);
    for(unsigned i=0;i<sizeof(sites)/sizeof(*sites);i++)
    {
        s32 wx=sites[i].x,wy=sites[i].y;
        for(s32 y=-8;y<=8;y++)for(s32 x=-8;x<=8;x++)
            assert(!AtlasVegetation_IsBoulder(AtlasTerrain_Tile(wx+x,wy+y)));
        assert(AtlasRules_Placement(sites[i].role)==ATLAS_UNASSIGNED);
    }
    puts("PASS historical generation35 witnesses never emit former unused roles");
    Begin(2928217779u,36);
    HaloPolicy();
    for(unsigned i=0;i<sizeof(sites)/sizeof(*sites);i++)CheckSite(i);
    // Small pass rocks, grasses and flowers stay distinct walkable details.
    const u16 passive[]={ATLAS_NATURE_PASS_FIRST,ATLAS_UNDERGROWTH_FIRST,ATLAS_NATURE_FLOWER_FIRST,
                         ATLAS_NATURE_GRASS_FIRST,ATLAS_ROCK_FLOOR_FIRST};
    for(unsigned i=0;i<sizeof(passive)/sizeof(*passive);i++)
    {
        assert(AtlasRules_Placement(passive[i])==ATLAS_SINGLE);
        assert(!AtlasVegetation_IsBoulder(passive[i]));
    }
    // This exact grass/taiga boundary produced a semantic-only clearance
    // false positive: a dry taiga crown occupies two adjacent cells. Reject
    // the *potential* whole grove before observing any rendered entry, so
    // an invalid/suppressed crown cannot cause ring order disagreement.
    Begin(0,36);
    s32 x=6679152,y=-7501135;
    assert(!AtlasTerrain_GroveClearance(x,y));
    assert(!AtlasTerrain_GroveClearance(x-ATLAS_WORLD_WIDTH,y));
    assert(!AtlasTerrain_GroveClearance(x+ATLAS_WORLD_WIDTH,y));
    assert(!AtlasVegetation_IsBoulder(AtlasTerrain_Tile(x,y)));
    assert(AtlasVegetation_IsTree(AtlasTerrain_Tile(x-1,y))
           && (AtlasTerrain_Tile(x-1,y)&0xC00));
    s32 cx=AtlasTerrain_FloorDiv(x,20),cy=AtlasTerrain_FloorDiv(y,20);
    assert(AtlasStream_Load(map,cx,cy));
    u16 actual,semantic;
    assert(AtlasStream_ReadLocalSemantics(map,x-cx*20+7,y-cy*20+7,&actual,&semantic));
    assert(actual==AtlasTerrain_Tile(x,y) && !(actual&0xC00));
    puts("PASS actual dry taiga boundary preserves crown and clear meadow bypass");
    return 0;
}
