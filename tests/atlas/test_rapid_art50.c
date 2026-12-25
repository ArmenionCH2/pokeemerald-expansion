/* Renderer contract for Gen50's actual native southward current pair.
 * The natural descending geometry is independently exercised in the
 * water_polish50 contract and native current visit. This fake read-only
 * map isolates exact READY ownership, terminal selection and bank words.
 */
#include "global.h"
#include "atlas_cascade_art.h"
#include <assert.h>
#include <stdio.h>
#include <string.h>

static u16 generation=50,entries[3],semantics[3];
static u16 binding;
static bool8 ready[3];
static unsigned reads;
u16 AtlasWorld_Generation(void){return generation;}
bool8 AtlasStream_HasHydraulics(void){return TRUE;}
bool8 AtlasStream_ReadLocalSemantics(const u16 *map,s32 x,s32 y,u16 *entry,u16 *semantic)
{
    reads++;
    if(map!=&binding || x!=17 || y<16 || y>18 || !ready[y-16])
        return FALSE;
    *entry=entries[y-16];
    *semantic=semantics[y-16];
    return TRUE;
}

static u16 Water(unsigned id){return 0x3400|id;}
static u16 River(unsigned height,unsigned role){return (height<<8)|(role<<4)|ATLAS_RIVER;}
static u16 Body(unsigned q){return 0x4000|(gAtlasFlowFirst+12+((q^(q>>1))&1));}
static u16 Edge(unsigned type,unsigned q){return 0x4000|((q&1)?0x400:0)|(gAtlasFlowFirst+13+type);}
static const u16 *Original(unsigned id){return id<512?gAtlasPrimaryMetatiles+8*id:gAtlasNatureMetatiles+8*(id-512);}

static void Set(unsigned id,unsigned terminal)
{
    entries[1]=Water(id);semantics[1]=River(150,ATLAS_HYDRAULIC_RAPID);
    entries[0]=Water(ATLAS_RAPID_TILE);
    entries[2]=Water(ATLAS_RAPID_TILE);
    semantics[0]=River(151,ATLAS_HYDRAULIC_RAPID);
    semantics[2]=River(149,ATLAS_HYDRAULIC_RAPID);
    if(terminal==1){entries[0]=Water(ATLAS_NATURE_WATER_FIRST);semantics[0]=River(150,0);}
    if(terminal==2){entries[2]=Water(ATLAS_NATURE_WATER_FIRST);semantics[2]=River(149,0);}
    ready[0]=ready[1]=ready[2]=TRUE;
    reads=0;
}
static void Assert(unsigned id,unsigned terminal)
{
    u16 words[8];
    assert(AtlasCascade_Read(&binding,17,17,id,words));
    for(unsigned q=0;q<4;q++)
    {
        unsigned edge=terminal && q/2==terminal-1;
        assert(words[q]==(edge?Edge(terminal,q):Body(q)));
        assert(words[q+4]==Original(id)[q+4]);
    }
    // Rendered art never grants access to the physical hydraulic cell.
    assert(AtlasHydraulic_Hazard(semantics[1]));
    assert(!AtlasHydraulic_Swimmable(entries[1],semantics[1]));
}
int main(void)
{
    unsigned cases=0;
    for(unsigned id=0;id<1024;id++)if(AtlasCascade_Candidate(id))
        for(unsigned term=0;term<3;term++)
        {
            Set(id,term);Assert(id,term);assert(reads==3);
            // Stale/pending neighbor cannot infer a shaped endpoint.
            ready[0]=FALSE;Assert(id,0);
            ready[0]=TRUE;ready[2]=FALSE;Assert(id,0);
            ready[2]=TRUE;ready[1]=FALSE;
            assert(!AtlasCascade_Read(&binding,17,17,id,(u16[8]){0}));
            ready[1]=TRUE;
            assert(!AtlasCascade_Read(NULL,17,17,id,(u16[8]){0}));
            assert(!AtlasCascade_Read(&binding,17,17,id+1,(u16[8]){0}));
            // All Gen37–49 rapid words retain their exact full-flow strip.
            for(generation=37;generation<50;generation++)
            {
                u16 words[8];reads=0;
                assert(AtlasCascade_Read(&binding,17,17,id,words));
                assert(reads==1);
                for(unsigned q=0;q<4;q++)
                {
                    assert(words[q]==(0x1000u|(gAtlasFlowFirst+12+q)));
                    assert(words[q+4]==Original(id)[q+4]);
                }
            }
            generation=50;
            cases++;
        }
    // Strict guards against nonriver water, opposing cross-slope, unknown
    // hydraulic role, an ordinary-looking hydraulic tile, ford, or wrong
    // physical rapid neighbor. The nonqualified fallback remains current.
    for(unsigned term=1;term<=2;term++)
    {
        unsigned i=term==1?0:2,j=2-i;
        Set(ATLAS_RAPID_TILE,term);
        semantics[i]=(semantics[i]&~3)|ATLAS_LAKE;Assert(ATLAS_RAPID_TILE,0);
        Set(ATLAS_RAPID_TILE,term);
        semantics[i]=River(term==1?149:151,0);Assert(ATLAS_RAPID_TILE,0);
        Set(ATLAS_RAPID_TILE,term);
        semantics[i]=River(term==1?154:145,0);Assert(ATLAS_RAPID_TILE,0);
        Set(ATLAS_RAPID_TILE,term);
        semantics[i]|=0x90;Assert(ATLAS_RAPID_TILE,0);
        Set(ATLAS_RAPID_TILE,term);
        semantics[i]|=ATLAS_HYDRAULIC_RAPID<<4;Assert(ATLAS_RAPID_TILE,0);
        Set(ATLAS_RAPID_TILE,term);
        entries[i]=Water(ATLAS_RAPID_TILE);Assert(ATLAS_RAPID_TILE,0);
        Set(ATLAS_RAPID_TILE,term);
        semantics[j]=River(150,ATLAS_HYDRAULIC_RAPID);Assert(ATLAS_RAPID_TILE,0);
        Set(ATLAS_RAPID_TILE,term);
        entries[j]=ATLAS_RAPID_TILE;Assert(ATLAS_RAPID_TILE,0);
    }
    // Native waterfall words do not change when current graphics do.
    for(unsigned id=0;id<1024;id++)if(AtlasCascade_Candidate(id))
        for(unsigned role=1;role<=3;role++)
        {
            u16 a[8],b[8];generation=49;
            assert(AtlasCascade_Compose(Water(id),River(150,role),gAtlasFlowFirst,a));
            generation=50;
            assert(AtlasCascade_Compose(Water(id),River(150,role),gAtlasFlowFirst,b));
            assert(!memcmp(a,b,sizeof(a)));
        }
    printf("PASS Gen50 current: %u actual candidate ID/terminal combinations, READY/pending/stale and physical endpoint guards; exact Gen37–49 strip and native falls preserved\n",cases);
}
