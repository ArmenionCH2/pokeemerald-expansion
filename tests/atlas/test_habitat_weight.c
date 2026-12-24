/* Pure weighted rank contract with an independently expanded ticket oracle.
 * Zero means excluded; 1/2/4 are relative weights, not rarity changes. */
#include <assert.h>
#include <stdio.h>
#include "global.h"
#include "atlas_habitat_weight.h"
#define COUNT(a) (sizeof(a)/sizeof((a)[0]))

static unsigned Check(const u8 weights[32])
{
    unsigned eligible[32], tickets[128], n=0,total=0,first=0,uniform=TRUE;
    u32 e=0,ones=0,fours=0,draws[]={0,1,2,3,31,32,63,127,128,0x12345678u,0xffffffffu};
    for(unsigned i=0;i<32;i++)
    {
        unsigned w=weights[i];
        if(!w)continue;
        if(!n)first=w;
        else uniform &= w==first;
        eligible[n++]=i;
        e|=1u<<i;
        if(w==1)ones|=1u<<i;
        if(w==4)fours|=1u<<i;
        for(unsigned t=0;t<w;t++)tickets[total++]=i;
    }
    if(!n)
    {
        assert(AtlasHabitatWeight_Choose(0,0,0,0)==ATLAS_HABITAT_NO_CHOICE);
        assert(AtlasHabitatWeight_Choose(0,0,0,0xffffffffu)==ATLAS_HABITAT_NO_CHOICE);
        return 2;
    }
    // Old positions are stable for homogeneous eligible pools. Mixed spans
    // are verified by ticket expansion rather than the production mask walk.
    unsigned period=uniform?n:total;
    unsigned *order=uniform?eligible:tickets;
    for(unsigned pick=0;pick<period;pick++)
        assert(AtlasHabitatWeight_Choose(e,ones,fours,pick)==order[pick]);
    for(unsigned k=0;k<COUNT(draws);k++)
        assert(AtlasHabitatWeight_Choose(e,ones,fours,draws[k])==order[draws[k]%period]);
    return period+COUNT(draws);
}
int main(void)
{
    static const u8 weightsTable[]={0,1,2,4};
    assert(AtlasHabitatWeight_Choose(1,1,1,0)==ATLAS_HABITAT_NO_CHOICE);
    assert(AtlasHabitatWeight_Choose(1,2,0,0)==ATLAS_HABITAT_NO_CHOICE);
    assert(AtlasHabitatWeight_Choose(1,0,0x80000000u,0)==ATLAS_HABITAT_NO_CHOICE);
    unsigned evaluations=0;
    // Every eight-member eligibility/weight combination. Split bits across
    // the mask to exercise high-bit correctness and noncontiguous members.
    for(unsigned encoded=0;encoded<65536;encoded++)
    {
        static const unsigned positions[]={0,2,5,7,15,16,30,31};
        u8 weights[32]={0};
        for(unsigned i=0;i<8;i++)weights[positions[i]]=weightsTable[(encoded>>(2*i))&3];
        evaluations+=Check(weights);
    }
    // Dense spans including all 32 bits and bounded randomized patterns.
    u32 random=0x4a7119c3u;
    for(unsigned sample=0;sample<2048;sample++)
    {
        u8 weights[32];
        for(unsigned i=0;i<32;i++)
        {
            random^=random<<13;random^=random>>17;random^=random<<5;
            weights[i]=sample<4?weightsTable[sample]:weightsTable[random&3];
        }
        evaluations+=Check(weights);
    }
    printf("PASS weighted rarity rank: %u exact oracle selections; all-equal coordinate parity, zero exclusion and 32-bit bounds\n",evaluations);
    return 0;
}
