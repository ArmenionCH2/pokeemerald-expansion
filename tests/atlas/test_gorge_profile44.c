#include "global.h"
#include "atlas_gorge_profile.h"
#include "atlas_hydraulic.h"
#include <assert.h>
#include <stdio.h>

static u16 sGen;
u16 AtlasWorld_Generation(void){return sGen;}

int main(void)
{
    unsigned checked=0;
    for(unsigned rows=3;rows<=4;rows++)
      for(unsigned pattern=0;pattern<16;pattern++)
       for(unsigned side=0;side<2;side++)
        for(unsigned chosen=0;chosen<2;chosen++)
    {
        unsigned before=0;
        unsigned min=255,max=0,taper=0;
        for(int row=-24;row<=(int)rows+44;row++)
        {
            unsigned bench,wall;
            int along=row-(int)rows-12;
            AtlasGorge_Section44(row,rows,along,side,side==chosen,pattern,&bench,&wall);
            assert(bench>=3 && bench<=7 && wall>=1 && wall<=3);
            if(side==chosen && along>=-4 && along<=4)
                assert(bench==ATLAS_GORGE_BENCH_WIDTH && wall==ATLAS_GORGE_WALL_WIDTH);
            if(side==chosen && row>=(int)rows && row<=(int)rows+2)
                assert(bench>=rows+5-row);
            if(before)
            {
                unsigned difference=before>bench?before-bench:bench-before;
                assert(difference<=3); // Joined row-to-row, not disconnected broad shelves.
                taper+=difference;
            }
            before=bench;
            if(bench<min)min=bench;
            if(bench>max)max=bench;
            for(unsigned gap=1;gap<=25;gap++)
              for(unsigned d=1;d<=12;d++)
            {
                u8 height=0,raw=140+gap;
                bool8 ramp=side==chosen && along>=-2 && along<=2;
                unsigned role=AtlasGorge_BankSized(raw,140,d,bench,wall,ramp,&height);
                assert(height<=raw && height>=141);
                if(d<=bench)assert(role==ATLAS_GORGE_BENCH && height==141);
                if(role==ATLAS_GORGE_WALL)
                    assert(!ramp && gap>=ATLAS_GORGE_WALL_RISE && d>bench && d<=bench+wall && height==raw);
                checked++;
            }
        }
        assert(max>min && taper);
    }
    const struct AtlasCell pool={.waterform=ATLAS_RIVER,.landform=ATLAS_PLUNGE_POOL,.elevation=160};
    for(sGen=40;sGen<=44;sGen++)
    {
        u16 sem=0xA080|ATLAS_RIVER; // Same packed upper bit as dry pass, in disjoint wet domain.
        assert(AtlasHydraulic_Code(sem)==(sGen>=44?ATLAS_HYDRAULIC_PLUNGE_POOL:0));
        assert(AtlasHydraulic_LandformCode(&pool)==(sGen>=44?ATLAS_HYDRAULIC_PLUNGE_POOL:0));
        assert(AtlasHydraulic_Role(sem)==0 && AtlasHydraulic_LandformRole(&pool)==0);
        assert(AtlasHydraulic_Hazard(sem)==(sGen<44));
        assert(!AtlasHydraulic_Hazard(sem&~3));
        for(unsigned code=1;code<16;code++)
        {
            if(code==7 && sGen>=41)continue;
            if(code==8 && sGen>=44)continue;
            assert(AtlasHydraulic_Hazard(((u16)code<<4)|ATLAS_RIVER));
        }
    }
    printf("PASS %u real-height asymmetric bank fits; continuous width progression and preserved ramp / code8 generation gates\n",checked);
}
