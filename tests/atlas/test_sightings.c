#include "atlas_sightings.h"
#include <assert.h>
#include <limits.h>
#include <stdio.h>
#include <string.h>
#define LIMIT 1025
struct Flags { unsigned char data[(LIMIT+7)/8]; unsigned reads; };
static bool seen(unsigned dex, void *context)
{
    struct Flags *f=context;
    assert(dex>=1 && dex<=LIMIT);
    f->reads++;
    return (f->data[(dex-1)/8] >> ((dex-1)%8)) & 1;
}
static void record(struct Flags *f,unsigned dex)
{
    assert(dex && dex<=LIMIT);
    f->data[(dex-1)/8] |= 1u << ((dex-1)%8);
}
static unsigned check(struct Flags *f)
{
    struct Flags original=*f;
    uint16_t expected[LIMIT], actual[ATLAS_SIGHTINGS_PER_PAGE];
    unsigned count=0, visited=0;
    for(unsigned i=1;i<=LIMIT;i++)
        if(seen(i,f))expected[count++]=i;
    for(unsigned page=0;page<AtlasSightings_Pages(count);page++)
    {
        memset(actual,0,sizeof actual);
        f->reads=0;
        unsigned n=AtlasSightings_Collect(LIMIT,count,page,seen,f,actual);
        assert(n<=ATLAS_SIGHTINGS_PER_PAGE && f->reads<=LIMIT);
        assert(visited+n<=count);
        for(unsigned i=0;i<n;i++)assert(actual[i]==expected[visited+i]);
        for(unsigned i=n;i<ATLAS_SIGHTINGS_PER_PAGE;i++)assert(!actual[i]);
        visited+=n;
        const unsigned last=AtlasSightings_Pages(count)-1;
        assert(AtlasSightings_MovePage(page,count,-1)==(page?page-1:0));
        assert(AtlasSightings_MovePage(page,count,1)==(page<last?page+1:last));
        assert(AtlasSightings_MovePage(page,count,0)==page);
    }
    assert(visited==count);
    f->reads=0;
    assert(!AtlasSightings_Collect(LIMIT,count,AtlasSightings_Pages(count),seen,f,actual));
    assert(!AtlasSightings_Collect(LIMIT,count,UINT_MAX,seen,f,actual));
    assert(!AtlasSightings_Collect(UINT_MAX,count,0,seen,f,actual));
    assert(!AtlasSightings_Collect(LIMIT,LIMIT+1,0,seen,f,actual));
    assert(!f->reads);
    assert(AtlasSightings_MovePage(UINT_MAX,count,0)==AtlasSightings_Pages(count)-1);
    assert(!memcmp(original.data,f->data,sizeof f->data));
    return AtlasSightings_Pages(count);
}
int main(void)
{
    struct Flags f={0};
    unsigned pages=check(&f), samples=1;
    for(unsigned i=1;i<=LIMIT;i++){record(&f,i);pages+=check(&f);samples++;}
    for(unsigned i=1;i<=LIMIT;i++)
    {
        memset(&f,0,sizeof f);
        record(&f,i);
        pages+=check(&f);samples++;
    }
    // Irregular holes, cross-byte and final dex bit, arbitrary repeated
    // flag registration, and 0/1/10/11/... page boundaries.
    unsigned rng=0x782453f1u;
    for(unsigned trial=0;trial<512;trial++)
    {
        memset(&f,0,sizeof f);
        for(unsigned i=1;i<=LIMIT;i++)
        {
            rng=rng*1664525u+1013904223u;
            if((rng>>16)%103 < trial%104){record(&f,i);record(&f,i);}
        }
        pages+=check(&f);samples++;
    }
    printf("PASS %u read-only sighting bitmaps, %u complete rank pages, no unseen or duplicate identities\n",samples,pages);
}
