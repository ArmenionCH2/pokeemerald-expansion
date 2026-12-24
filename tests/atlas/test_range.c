#include "global.h"
#include "atlas_range.h"
#include "atlas_world.h"
#include "constants/species.h"
#include <assert.h>
#include <limits.h>
#include <stdio.h>

static unsigned PopCount(u16 mask)
{
    unsigned n=0;
    for (unsigned i=0;i<ATLAS_RANGE_SECTORS;i++)
        n+=!!(mask&(1u<<i));
    return n;
}

static bool8 Contiguous(u16 mask)
{
    unsigned transitions=0;
    for (unsigned i=0;i<ATLAS_RANGE_SECTORS;i++)
        transitions+=!!(mask&(1u<<i))!=!!(mask&(1u<<((i+1)%ATLAS_RANGE_SECTORS)));
    return transitions==2;
}

static void Coordinates(void)
{
    struct AtlasRangeContext ctx,a,b;
    assert(!AtlasRange_Init(NULL,0,0,0));
    assert(!AtlasRange_Init(&ctx,0,-ATLAS_WORLD_HALF_HEIGHT-1,0));
    assert(!AtlasRange_Allows(&ctx,SPECIES_PIKACHU));
    assert(!AtlasRange_Init(&ctx,0,ATLAS_WORLD_HALF_HEIGHT,0));
    assert(!AtlasRange_Allows(&ctx,SPECIES_PIKACHU));
    assert(!AtlasRange_Allows(NULL,SPECIES_PIKACHU));
    assert(AtlasRange_Init(&ctx,0,-ATLAS_WORLD_HALF_HEIGHT,42) && ctx.sector==0);
    assert(AtlasRange_Init(&ctx,-1,ATLAS_WORLD_HALF_HEIGHT-1,42) && ctx.sector==ATLAS_RANGE_SECTORS-1);
    assert(AtlasRange_Init(&ctx,ATLAS_WORLD_WIDTH,0,42) && ctx.sector==0);
    assert(AtlasRange_Init(&ctx,ATLAS_WORLD_WIDTH+1,0,42) && ctx.sector==0);
    assert(AtlasRange_Init(&a,INT_MIN,0,42));
    s32 x=INT_MIN%ATLAS_WORLD_WIDTH;
    if(x<0)x+=ATLAS_WORLD_WIDTH;
    assert(AtlasRange_Init(&b,x,0,42) && a.seed==b.seed && a.sector==b.sector);
    assert(AtlasRange_Init(&a,INT_MAX,0,42));
    assert(AtlasRange_Init(&b,INT_MAX%ATLAS_WORLD_WIDTH,0,42) && a.sector==b.sector);
    for(unsigned i=0;i<ATLAS_RANGE_SECTORS;i++)
    {
        s32 wx=(u32)(2*i+1)*ATLAS_WORLD_WIDTH/(2*ATLAS_RANGE_SECTORS);
        assert(AtlasRange_Init(&ctx,wx,123,42) && ctx.sector==i);
    }
    assert(!AtlasRange_Mask(SPECIES_NONE,0));
    assert(AtlasRange_Family(SPECIES_NONE)==SPECIES_NONE);
    assert(!AtlasRange_Mask(NUM_SPECIES,0));
    assert(!AtlasRange_Mask(UINT16_MAX,0));
    assert(!AtlasRange_Allows(&ctx,UINT16_MAX));
}

struct RangePair {u16 species,root;};
static const struct RangePair sFamilies[]={
#define ATLAS_RANGE_FAMILY(member, root) {SPECIES_##member,SPECIES_##root},
#include "atlas_range_families.def"
#undef ATLAS_RANGE_FAMILY
};

static void Families(void)
{
    assert(AtlasRange_Family(SPECIES_PIKACHU)==SPECIES_PICHU);
    assert(AtlasRange_Family(SPECIES_RAICHU)==SPECIES_PICHU);
    unsigned total=0,changed=0,min=10000,max=0;
    for (u32 seed=0;seed<64;seed++)
    {
        u16 counts[ATLAS_RANGE_SECTORS]={0};
        unsigned seen=0;
        for (unsigned n=0;n<sizeof(sFamilies)/sizeof(sFamilies[0]);n++)
        {
            u16 id=sFamilies[n].species, rootId=sFamilies[n].root;
            assert(AtlasRange_Family(id)==rootId);
            u16 a=AtlasRange_Mask(id,seed), b=AtlasRange_Mask(rootId,seed);
            assert(a==b && !(a&~ATLAS_RANGE_MASK));
            assert(PopCount(a)>=ATLAS_RANGE_MIN_SPAN && PopCount(a)<=ATLAS_RANGE_MAX_SPAN);
            assert(Contiguous(a));
            for (unsigned i=0;i<ATLAS_RANGE_SECTORS;i++)
            {
                struct AtlasRangeContext ctx;
                s32 wx=(u32)(2*i+1)*ATLAS_WORLD_WIDTH/(2*ATLAS_RANGE_SECTORS);
                assert(AtlasRange_Init(&ctx,wx,0,seed));
                assert(AtlasRange_Allows(&ctx,id)==!!(a&(1u<<i)));
                assert(AtlasRange_Init(&ctx,wx-ATLAS_WORLD_WIDTH,0,seed));
                assert(AtlasRange_Allows(&ctx,id)==!!(a&(1u<<i)));
                counts[i]+=!!(a&(1u<<i));
            }
            changed+=a!=AtlasRange_Mask(id,seed+1);
            seen++;
        }
        assert(seen==400);
        total+=seen;
        for(unsigned i=0;i<ATLAS_RANGE_SECTORS;i++)
        {
            if (counts[i]<min) min=counts[i];
            if (counts[i]>max) max=counts[i];
            assert(counts[i]>0 && counts[i]<seen);
        }
    }
    assert(changed>total*9/10);
    printf("PASS %u family-member masks over 64 seeds, 12 wrapped sectors, contiguous 5..8-band ranges, identical evolutionary ranges, %u..%u of 400 potential species/sector (before habitat filtering)\n",total,min,max);
}
int main(void)
{
    Coordinates();
    Families();
    return 0;
}
