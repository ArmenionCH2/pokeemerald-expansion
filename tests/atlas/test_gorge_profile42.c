#include "global.h"
#include "atlas_gorge_profile.h"
#include "atlas_hydraulic_banks.h"
#include "atlas_land_suitability.h"
#include <assert.h>
#include <stdio.h>

static u16 sGeneration;
u16 AtlasWorld_Generation(void){return sGeneration;}

int main(void)
{
    unsigned checked=0, ramps=0, walls=0, returns=0;
    for(unsigned bed=121;bed<255;bed++)for(unsigned raw=bed+1;raw<=255;raw++)
    for(unsigned ramp=0;ramp<2;ramp++)
    {
        unsigned previous=bed+1;
        bool8 reached=FALSE;
        u8 h=0;
        assert(!AtlasGorge_Bank(raw,bed,0,ramp,&h));
        assert(!AtlasGorge_Bank(raw,bed,ATLAS_GORGE_BANK_REACH+1,ramp,&h));
        bool8 borderEnded=FALSE;
        for(unsigned d=1;d<=ATLAS_GORGE_BANK_REACH;d++)
        {
            u8 role=AtlasGorge_Bank(raw,bed,d,ramp,&h);
            assert(h>=bed+1&&h<=raw); // Incision only; never invented uplift.
            if(d<=ATLAS_GORGE_BENCH_WIDTH)
                assert(role==ATLAS_GORGE_BENCH&&h==bed+1);
            else if(!ramp&&raw-bed>=ATLAS_GORGE_WALL_RISE)
            {
                assert(h==raw);
                if(d<=ATLAS_GORGE_BENCH_WIDTH+ATLAS_GORGE_WALL_WIDTH)
                {assert(role==ATLAS_GORGE_WALL);walls++;}
                else assert(role==ATLAS_GORGE_FLANK);
            }
            else
            {
                assert(role==ATLAS_GORGE_RAMP||role==ATLAS_GORGE_FLANK);
                assert(h>=previous&&h-previous<=ATLAS_GORGE_RAMP_GRADE);
                if(role==ATLAS_GORGE_RAMP)ramps++;
                if(role==ATLAS_GORGE_FLANK){assert(h==raw);reached=TRUE;}
                if(reached)assert(role==ATLAS_GORGE_FLANK);
            }
            assert(!AtlasLandform_IsOpenHydraulicShoulder(role)||role==ATLAS_GORGE_BENCH||role==ATLAS_GORGE_RAMP);
            u8 borderHeight=0x5a;
            u8 border=AtlasGorge_RampBorder(raw,bed,d,&borderHeight);
            if(border)
            {
                assert(border==ATLAS_GORGE_WALL&&borderHeight==raw&&!borderEnded);
                unsigned offset=d>ATLAS_GORGE_BENCH_WIDTH?d-ATLAS_GORGE_BENCH_WIDTH:0;
                assert(raw>=bed+1+offset*ATLAS_GORGE_RAMP_GRADE+ATLAS_GORGE_RAMP_SIDE_RISE);
                returns++;
            }
            else
            {
                assert(borderHeight==0x5a);
                borderEnded=TRUE;
            }
            previous=h;checked++;
        }
        assert(h==raw&&((!ramp&&raw-bed>=ATLAS_GORGE_WALL_RISE)||reached));
    }
    u8 h=0x5a;
    assert(!AtlasGorge_Bank(130,130,1,FALSE,&h)&&h==0x5a);
    assert(!AtlasGorge_Bank(129,130,1,TRUE,&h)&&h==0x5a);

    /* D8 is strictly the new actual blocked rock wall, not a dune,
     * ordinary pass, river, or a marker added to older generations. */
    u16 sem=174u<<8|ATLAS_GORGE_WALL_RELIEF|(2<<2);
    for(sGeneration=3;sGeneration<=41;sGeneration++)
    {assert(!AtlasHydraulicBank_IsGorgeWall(sem));assert(!AtlasHydraulicBank_IsWall(ATLAS_HYDRAULIC_WALL_FLOOR,sem));}
    sGeneration=42;
    assert(AtlasHydraulicBank_IsGorgeWall(sem));
    assert(AtlasHydraulicBank_IsWall(ATLAS_HYDRAULIC_WALL_FLOOR,sem));
    assert(!AtlasHydraulicBank_IsWall(ATLAS_HYDRAULIC_WALL_FLOOR&~PACK_COLLISION(1),sem));
    assert(!AtlasHydraulicBank_IsGorgeWall(sem^4));
    assert(!AtlasHydraulicBank_IsGorgeWall(sem|ATLAS_RIVER));

    /* Keep wildlife suitability for the two new passable shelves
     * exactly aligned with existing hydraulic shoulders. Wall and
     * internal-only flank markers never admit an encounter. */
    const u16 species[]={SPECIES_WIGLETT,SPECIES_FRIGIBAX,SPECIES_PIKACHU,SPECIES_PIPLUP,SPECIES_CRABOMINABLE};
    for(unsigned biome=ATLAS_JUNGLE;biome<=ATLAS_WETLAND;biome++)
    for(unsigned temperature=0;temperature<256;temperature+=17)
    for(unsigned i=0;i<sizeof(species)/sizeof(*species);i++)
    {
        struct AtlasCell c={.elevation=170,.temperature=temperature,.moisture=180,.valley=255,.biome=biome,.landform=ATLAS_HYDRAULIC_SHOULDER,.waterform=ATLAS_DRY};
        bool8 allowed=AtlasLandSuitability_Allows(species[i],&c);
        c.landform=ATLAS_GORGE_BENCH;assert(AtlasLandSuitability_Allows(species[i],&c)==allowed);
        c.landform=ATLAS_GORGE_RAMP;assert(AtlasLandSuitability_Allows(species[i],&c)==allowed);
        c.landform=ATLAS_GORGE_WALL;assert(!AtlasLandSuitability_Allows(species[i],&c));
        c.landform=ATLAS_GORGE_FLANK;assert(!AtlasLandSuitability_Allows(species[i],&c));
    }
    assert(ramps&&walls&&returns);
    printf("PASS %u gorge profile cells, %u bounded ramp cells, %u supported solid wall cells, %u supported ramp-side return checks; marker and habitat parity\n",checked,ramps,walls,returns);
    return 0;
}
