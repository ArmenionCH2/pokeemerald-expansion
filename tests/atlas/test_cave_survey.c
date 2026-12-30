#include "global.h"
#include "atlas_world.h"
#include "atlas_discovery.h"
#include "atlas_cave_survey.h"
#include "atlas_state.h"
#include <assert.h>
#include <stdio.h>

struct Scene {u8 tile[7][7];unsigned reads;};
static enum AtlasDiscoveryTile Probe(s32 x,s32 y,void *context)
{
    struct Scene *s=context;assert(x>=-3&&x<=3&&y>=-3&&y<=3);s->reads++;
    return s->tile[y+3][x+3];
}
static bool8 FaceVisible(unsigned tile){return tile==ATLAS_DISCOVERY_TILE_OPEN||tile==ATLAS_DISCOVERY_TILE_SOLID;}
static unsigned selectorCases(void)
{
    unsigned cases=0;
    static const s8 fx[5]={0,0,0,-1,1},fy[5]={0,1,-1,0,0};
    for(unsigned d=1;d<=4;d++)for(unsigned encoded=0;encoded<16384;encoded++)
    {
        struct Scene s={0};
        // Independent physical lane layout: forward one/two/three, and
        // the two diagonal lanes' respective intermediate/target cells.
        const int front[]={1,2,3,1,2,1,2},side[]={0,0,0,-1,-1,1,1};
        unsigned v[7],code=encoded;
        for(unsigned i=0;i<7;i++)
        {
            v[i]=code%4;code/=4;
            int x=fx[d]*front[i]-fy[d]*side[i],y=fy[d]*front[i]+fx[d]*side[i];
            s.tile[y+3][x+3]=v[i];
        }
        unsigned expected=0;
        if(v[0]==ATLAS_DISCOVERY_TILE_OPEN)
        {
            if(v[1]==ATLAS_DISCOVERY_TILE_OPEN&&FaceVisible(v[2]))expected|=1;
            if(v[3]==ATLAS_DISCOVERY_TILE_OPEN&&FaceVisible(v[4]))expected|=2;
            if(v[5]==ATLAS_DISCOVERY_TILE_OPEN&&FaceVisible(v[6]))expected|=4;
        }
        struct AtlasCaveSurveyView view=AtlasCaveSurvey_Select(d,120,72,Probe,&s);
        unsigned actual=0;
        for(unsigned i=0;i<view.count;i++)
        {
            s32 x=view.points[i].dx,y=view.points[i].dy;
            unsigned flag=0;
            for(unsigned j=0;j<3;j++)
            {
                unsigned at=j==0?2:j==1?4:6;
                if(x==fx[d]*front[at]-fy[d]*side[at]&&y==fy[d]*front[at]+fx[d]*side[at])flag=1u<<j;
            }
            assert(flag&&!(actual&flag));actual|=flag;
        }
        assert(actual==expected && view.count<=3 && s.reads<=12);cases++;
    }
    struct Scene open;
    memset(&open,ATLAS_DISCOVERY_TILE_OPEN,sizeof open);open.reads=0;
    assert(!AtlasCaveSurvey_Select(0,120,72,Probe,&open).count&&!open.reads);
    assert(!AtlasCaveSurvey_Select(5,120,72,Probe,&open).count&&!open.reads);
    assert(!AtlasCaveSurvey_Select(1,120,5,Probe,&open).count&&!open.reads);
    assert(!AtlasCaveSurvey_Select(3,20,72,Probe,&open).count&&!open.reads);
    assert(!AtlasCaveSurvey_Select(1,120,72,NULL,&open).count);
    open.tile[4][3]=ATLAS_DISCOVERY_TILE_PENDING;
    struct AtlasCaveSurveyView v=AtlasCaveSurvey_Select(1,120,72,Probe,&open);
    assert(!v.count&&v.pending);
    return cases;
}
static bool8 Exact(const struct AtlasSaveState *s,unsigned layer,s32 x,s32 y,s32 ax,s32 ay)
{
    return AtlasState_Query(s,layer,x,y,ax,ay)==ATLAS_DISCOVERY_EXACT;
}
static void Set(struct AtlasDiscoveryChunk *c,unsigned bit){c->tiles[bit/8]|=1u<<(bit%8);}
static void Base(struct AtlasSaveState *s,unsigned sparse)
{
    AtlasState_Init(s,123);
    // Dense actual record encodings, mixed surface and water. Fill near
    // the FIFO limit without asking ordinary discovery to evict anything.
    for(unsigned i=0;i<16;i++)
    {
        struct AtlasDiscoveryChunk c={.x=i,.y=0,.layer=i%2};
        for(unsigned t=0;t<400;t++)if((t/20+t%20)&1)Set(&c,t);
        assert(AtlasState_MarkChunk(s,&c));
    }
    assert(AtlasState_UsedBytes(s)==16*57);
    assert(AtlasState_Mark(s,ATLAS_DISCOVERY_CAVE,0,0,1234,5678));
    for(unsigned i=0;i<sparse;i++)assert(AtlasState_Mark(s,ATLAS_DISCOVERY_SURFACE,(i+16)*20,0,0,0));
    assert(AtlasState_UsedBytes(s)==16*57+12+sparse*11);
    struct AtlasMapPin pin={.x=0,.y=0,.caveX=1234,.caveY=5678,.layer=ATLAS_DISCOVERY_CAVE};
    assert(AtlasState_SetPin(s,0,&pin)&&AtlasState_SetDestination(s,0));
    assert(AtlasState_Valid(s,123));
}
static void StateControls(void)
{
    struct AtlasSaveState s,before,after;
    struct AtlasDiscoveryChunk mark={.x=1234,.y=5678,.layer=ATLAS_DISCOVERY_CAVE};
    Set(&mark,63);Set(&mark,210);Set(&mark,399);
    Base(&s,3);before=s;
    assert(AtlasState_UsedBytes(&s)==957);
    assert(!AtlasState_MarkCaveSurvey(&s,&mark));
    assert(!memcmp(&s,&before,sizeof s)); // capacity denial byte-for-byte
    // Identical optional survey fits when there are eleven more bytes;
    // all existing records, history and pin/destination must survive.
    Base(&s,2);before=s;
    assert(AtlasState_MarkCaveSurvey(&s,&mark));
    assert(s.count==before.count&&AtlasState_Valid(&s,123));
    assert(!memcmp(s.journal+ATLAS_HISTORY_OFFSET,before.journal+ATLAS_HISTORY_OFFSET,
            ATLAS_JOURNAL_BYTES-ATLAS_HISTORY_OFFSET));
    for(unsigned i=0;i<before.count;i++)
    {
        struct AtlasDiscoveryChunk old,now;
        assert(AtlasState_GetDiscoveryChunk(&before,i,&old));
        unsigned found=0;
        for(unsigned j=0;j<s.count;j++)
        {
            assert(AtlasState_GetDiscoveryChunk(&s,j,&now));
            if(now.x!=old.x||now.y!=old.y||now.layer!=old.layer)continue;
            found++;
            for(unsigned b=0;b<ATLAS_VISIT_BYTES;b++)
                assert(now.tiles[b]==(old.tiles[b]|(old.layer==ATLAS_DISCOVERY_CAVE?mark.tiles[b]:0)));
        }
        assert(found==1);
    }
    for(unsigned t=0;t<400;t++)
        assert(Exact(&s,ATLAS_DISCOVERY_CAVE,t%20,t/20,1234,5678)==(t==0||t==63||t==210||t==399));
    assert(!Exact(&s,ATLAS_DISCOVERY_CAVE,3,3,1235,5678));
    after=s;assert(AtlasState_MarkCaveSurvey(&s,&mark));assert(!memcmp(&s,&after,sizeof s));
    mark.x++;assert(!AtlasState_MarkCaveSurvey(&s,&mark));assert(!memcmp(&s,&after,sizeof s));mark.x--;
    mark.layer=ATLAS_DISCOVERY_SURFACE;assert(!AtlasState_MarkCaveSurvey(&s,&mark));assert(!memcmp(&s,&after,sizeof s));
    mark.layer=ATLAS_DISCOVERY_UNDERWATER;assert(!AtlasState_MarkCaveSurvey(&s,&mark));assert(!memcmp(&s,&after,sizeof s));mark.layer=ATLAS_DISCOVERY_CAVE;
    memset(mark.tiles,0,sizeof mark.tiles);assert(!AtlasState_MarkCaveSurvey(&s,&mark));assert(!memcmp(&s,&after,sizeof s));Set(&mark,3);
    s.journal[6]=255;before=s;assert(!AtlasState_MarkCaveSurvey(&s,&mark));assert(!memcmp(&s,&before,sizeof s));
}
int main(void)
{
    unsigned cases=selectorCases();StateControls();
    printf("PASS %u cardinal cave forward-wedge matrices, real open/solid/void/pending rays, viewport clipping, invalid direction, and no-eviction exact survey transaction incl capacity denial/repeat/other anchor/layer/corruption\n",cases);
}
