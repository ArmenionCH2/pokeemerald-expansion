#include "global.h"
#include "atlas_world.h"
#include "atlas_state.h"
#include <assert.h>
#include <stdio.h>
#include <limits.h>

static bool8 Exact(const struct AtlasSaveState *s,u8 layer,s32 x,s32 y,s32 ax,s32 ay)
{
    return AtlasState_Query(s,layer,x,y,ax,ay)==ATLAS_DISCOVERY_EXACT;
}
static unsigned CoarseCount(const struct AtlasSaveState *s,u8 layer)
{
    unsigned n=0,x,y;
    for (y=0;y<ATLAS_HISTORY_HEIGHT;y++) for (x=0;x<ATLAS_HISTORY_WIDTH;x++)
        n+=AtlasState_HistoryCell(s,layer,x,y);
    return n;
}
static void RandomCoverage(void)
{
    struct AtlasSaveState state;
    unsigned i,c,t;
    u32 rng=123;
    u8 expected[25][50]={{0}};
    AtlasState_Init(&state,123);
    for (i=0;i<20000;i++)
    {
        rng=rng*1664525u+1013904223u;c=(rng>>16)%25;
        rng=rng*1664525u+1013904223u;t=(rng>>16)%400;
        assert(AtlasState_Visit(&state,c*20+t%20,t/20));
        expected[c][t/8]|=1<<(t%8);
    }
    assert(AtlasState_Valid(&state,123));
    assert(AtlasState_UsedBytes(&state)<=ATLAS_DISCOVERY_BYTES);
    for(c=0;c<25;c++) for(t=0;t<400;t++)
    {
        enum AtlasDiscoveryStatus status=AtlasState_Query(&state,ATLAS_DISCOVERY_SURFACE,c*20+t%20,t/20,0,0);
        if (status==ATLAS_DISCOVERY_EXACT) assert(expected[c][t/8]&(1<<(t%8)));
        if (expected[c][t/8]&(1<<(t%8))) assert(status!=ATLAS_DISCOVERY_UNKNOWN);
    }
    assert(CoarseCount(&state,ATLAS_DISCOVERY_SURFACE)==1);
    assert(!CoarseCount(&state,ATLAS_DISCOVERY_UNDERWATER));
}
static void LongWalks(void)
{
    struct AtlasSaveState state,before;
    unsigned c,t;
    AtlasState_Init(&state,123);
    for (c=0;c<ATLAS_JOURNAL_MAX_CHUNKS;c++)
        for (t=0;t<20;t++) assert(AtlasState_Visit(&state,c*20+7,t));
    assert(state.count==ATLAS_DISCOVERY_MAX_CHUNKS && AtlasState_UsedBytes(&state)==11*state.count);
    assert(AtlasState_Valid(&state,123));
    for(c=0;c<(unsigned)ATLAS_JOURNAL_MAX_CHUNKS-state.count;c++)
        for(t=0;t<20;t++)
        {
            assert(!AtlasState_Explored(&state,c*20+7,t));
            assert(AtlasState_History(&state,ATLAS_DISCOVERY_SURFACE,c*20+7,t));
        }
    for(;c<ATLAS_JOURNAL_MAX_CHUNKS;c++) for(t=0;t<20;t++)
    {
        assert(AtlasState_Explored(&state,c*20+7,t));
        assert(!AtlasState_Explored(&state,c*20+6,t));
    }
    before=state;
    assert(AtlasState_Visit(&state,(ATLAS_JOURNAL_MAX_CHUNKS-1)*20+7,19));
    assert(!memcmp(&before,&state,sizeof(state))); // repeat exact visit no writes
    assert(AtlasState_Visit(&state,4000,4000));
    assert(AtlasState_Explored(&state,4000,4000));
    assert(AtlasState_Valid(&state,123));
    // Duplicate coordinates and unsupported descriptors fail validation.
    AtlasState_Init(&state,123);assert(AtlasState_Visit(&state,0,0));
    unsigned second=AtlasState_UsedBytes(&state);
    assert(AtlasState_Visit(&state,20,0));
    memcpy(state.journal+second,state.journal,6);
    assert(!AtlasState_Valid(&state,123));
}
static void LegacyUpgrade(void)
{
    struct AtlasSaveState state,legacy,invalid,before;
    struct AtlasVisitedChunk chunk;
    unsigned c,t;
    memset(&state,0,sizeof(state));
    state.magic=ATLAS_STATE_MAGIC;state.seed=123;state.version=1;
    state.seconds=77;state.frames=59;state.count=24;
    for (c=0;c<24;c++)
    {
        state.visited[c].x=c*777;
        state.visited[c].y=-500075+c*123;
        for (t=0;t<400;t++) // checkerboard remains fragmented in either orientation
            if (!((t/20+t%20)&1)) state.visited[c].tiles[t/8]|=1<<(t%8);
    }
    legacy=state;
    assert(AtlasState_Valid(&state,123));assert(AtlasState_Upgrade(&state));
    assert(state.version==ATLAS_STATE_VERSION && state.count==ATLAS_DISCOVERY_BYTES/57);
    assert(state.seconds==77 && state.frames==59 && state.seed==123);
    assert(AtlasState_UsedBytes(&state)==state.count*57 && AtlasState_Valid(&state,123));
    for(c=0;c<24;c++)
    {
        s32 x=legacy.visited[c].x*20,y=legacy.visited[c].y*20;
        for(t=0;t<400;t++)
        {
            bool8 expected=!((t/20+t%20)&1);
            if (expected) assert(AtlasState_History(&state,ATLAS_DISCOVERY_SURFACE,x+t%20,y+t/20));
            assert(AtlasState_Explored(&state,x+t%20,y+t/20)==(expected && c>=24u-state.count));
        }
        if (c>=24u-state.count)
        {
            assert(AtlasState_GetChunk(&state,c-(24-state.count),&chunk));
            assert(chunk.x==legacy.visited[c].x && chunk.y==legacy.visited[c].y);
            assert(!memcmp(chunk.tiles,legacy.visited[c].tiles,50));
        }
    }
    before=state;assert(AtlasState_Upgrade(&state));assert(!memcmp(&before,&state,sizeof(state)));
    invalid=legacy;invalid.version=99;before=invalid;
    assert(!AtlasState_Upgrade(&invalid));assert(!memcmp(&invalid,&before,sizeof(invalid)));
    invalid=state;invalid.journal[6]=128;before=invalid;
    assert(!AtlasState_Upgrade(&invalid));assert(!memcmp(&invalid,&before,sizeof(invalid)));

    // Historical v2 bytes: 130 encoded one-run chunks, full old budget.
    // Every record crosses the longitude range; y index near north pole.
    memset(&state,0,sizeof(state));state.magic=ATLAS_STATE_MAGIC;state.seed=123;state.version=2;
    state.seconds=99;state.frames=15;state.count=130;
    for(c=0;c<130;c++)
    {
        u32 cx=c*15400,cy=1000+c*5000;u8 *p=state.journal+c*11;
        p[0]=cx;p[1]=cx>>8;p[2]=cx>>16;p[3]=cy;p[4]=cy>>8;p[5]=cy>>16;
        p[6]=1;p[7]=7;p[8]=0;p[9]=7;p[10]=0;
    }
    assert(AtlasState_Valid(&state,123));
    assert(AtlasState_UsedBytes(&state)==1430);
    before=state;invalid=state;invalid.journal[11+6]=127;
    legacy=invalid;assert(!AtlasState_Upgrade(&invalid));assert(!memcmp(&legacy,&invalid,sizeof(invalid)));
    assert(AtlasState_Upgrade(&state) && AtlasState_Valid(&state,123));
    assert(state.count==ATLAS_DISCOVERY_MAX_CHUNKS && state.seconds==99 && state.frames==15);
    for(c=0;c<130;c++)
    {
        s32 x=c*15400*20+7,y=((s32)(1000+c*5000)-ATLAS_WORLD_HALF_HEIGHT/20)*20;
        assert(AtlasState_Explored(&before,x,y));
        assert(AtlasState_History(&state,ATLAS_DISCOVERY_SURFACE,x,y));
        assert(AtlasState_Explored(&state,x,y)==(c>=130u-state.count));
        assert(!AtlasState_Explored(&state,x+1,y));
    }
}
static void LayersAndPins(void)
{
    struct AtlasSaveState state,before;
    struct AtlasDiscoveryChunk chunk={0},decoded;
    struct AtlasMapPin pin={-1,0,0,0,ATLAS_DISCOVERY_SURFACE},out;
    unsigned x,y,i;
    AtlasState_Init(&state,123);
    assert(AtlasState_Mark(&state,ATLAS_DISCOVERY_SURFACE,-1,-1,0,0));
    assert(AtlasState_Mark(&state,ATLAS_DISCOVERY_UNDERWATER,-1,-1,0,0));
    assert(Exact(&state,ATLAS_DISCOVERY_SURFACE,ATLAS_WORLD_WIDTH-1,-1,0,0));
    assert(Exact(&state,ATLAS_DISCOVERY_UNDERWATER,ATLAS_WORLD_WIDTH-1,-1,0,0));
    // Exact layer distinction in same world chunk.
    assert(AtlasState_Mark(&state,ATLAS_DISCOVERY_UNDERWATER,-2,-1,0,0));
    assert(!Exact(&state,ATLAS_DISCOVERY_SURFACE,-2,-1,0,0));
    assert(AtlasState_Mark(&state,ATLAS_DISCOVERY_CAVE,19,19,-1,ATLAS_WORLD_HALF_HEIGHT-1));
    assert(AtlasState_Mark(&state,ATLAS_DISCOVERY_CAVE,0,0,ATLAS_WORLD_WIDTH-2,ATLAS_WORLD_HALF_HEIGHT-1));
    assert(Exact(&state,ATLAS_DISCOVERY_CAVE,19,19,ATLAS_WORLD_WIDTH-1,ATLAS_WORLD_HALF_HEIGHT-1));
    assert(!Exact(&state,ATLAS_DISCOVERY_CAVE,19,19,ATLAS_WORLD_WIDTH-2,ATLAS_WORLD_HALF_HEIGHT-1));
    assert(AtlasState_Query(&state,ATLAS_DISCOVERY_CAVE,10,10,-1,ATLAS_WORLD_HALF_HEIGHT-1)==ATLAS_DISCOVERY_UNKNOWN);
    assert(!AtlasState_Mark(&state,ATLAS_DISCOVERY_CAVE,20,0,-1,0));
    assert(!AtlasState_Mark(&state,ATLAS_DISCOVERY_CAVE,0,0,0,ATLAS_WORLD_HALF_HEIGHT));
    assert(!AtlasState_Mark(&state,255,0,0,0,0));
    assert(AtlasState_Mark(&state,ATLAS_DISCOVERY_CAVE,1,0,INT_MIN,-ATLAS_WORLD_HALF_HEIGHT));
    assert(Exact(&state,ATLAS_DISCOVERY_CAVE,1,0,INT_MIN,-ATLAS_WORLD_HALF_HEIGHT));
    assert(AtlasState_Valid(&state,123));

    // Bounded chunk mask writes, cross macro-cell edges when x/y near boundary.
    chunk.layer=ATLAS_DISCOVERY_SURFACE;chunk.x=(ATLAS_WORLD_WIDTH/ATLAS_HISTORY_WIDTH)/20;
    chunk.y=0;chunk.tiles[0]=1;chunk.tiles[49]=128;
    assert(AtlasState_MarkChunk(&state,&chunk));assert(AtlasState_Valid(&state,123));
    assert(AtlasState_Explored(&state,chunk.x*20,0));
    assert(AtlasState_Explored(&state,chunk.x*20+19,19));
    assert(!AtlasState_Explored(&state,chunk.x*20+1,0));
    before=state;assert(AtlasState_MarkChunk(&state,&chunk));assert(!memcmp(&before,&state,sizeof(state)));
    assert(AtlasState_GetDiscoveryChunk(&state,state.count-1,&decoded));
    assert(decoded.x==chunk.x && decoded.y==chunk.y && decoded.layer==chunk.layer);

    // Every coarse cell/layer survives exact journal compaction, with no
    // exact false positives. Use each cell's center; no shared layer history.
    assert(AtlasState_SetPin(&state,0,&pin));assert(AtlasState_GetPin(&state,0,&out));
    assert(out.x==ATLAS_WORLD_WIDTH-1 && out.y==0 && out.layer==0);
    pin.layer=ATLAS_DISCOVERY_CAVE;pin.x=19;pin.y=0;pin.caveX=-1;pin.caveY=ATLAS_WORLD_HALF_HEIGHT-1;
    assert(AtlasState_SetPin(&state,1,&pin));
    assert(AtlasState_GetPin(&state,1,&out) && out.layer==2 && out.x==19 && out.y==0
        && out.caveX==ATLAS_WORLD_WIDTH-1 && out.caveY==ATLAS_WORLD_HALF_HEIGHT-1);
    assert(AtlasState_SetDestination(&state,1) && AtlasState_GetDestination(&state)==1);
    before=state;assert(!AtlasState_SetDestination(&state,3));assert(!memcmp(&before,&state,sizeof(state)));
    pin.y=20;assert(!AtlasState_SetPin(&state,2,&pin));assert(!memcmp(&before,&state,sizeof(state)));
    for(i=0;i<2;i++) for(y=0;y<ATLAS_HISTORY_HEIGHT;y++) for(x=0;x<ATLAS_HISTORY_WIDTH;x++)
    {
        s32 wx=((u32)(x*2+1)*ATLAS_WORLD_WIDTH)/(ATLAS_HISTORY_WIDTH*2);
        s32 wy=(s32)(((u32)(y*2+1)*(2u*ATLAS_WORLD_HALF_HEIGHT))/(ATLAS_HISTORY_HEIGHT*2))-ATLAS_WORLD_HALF_HEIGHT;
        assert(AtlasState_Mark(&state,i,wx,wy,0,0));
        assert(Exact(&state,i,wx,wy,0,0));
        assert(!Exact(&state,i,wx+1,wy,0,0));
        assert(AtlasState_HistoryCell(&state,i,x,y));
    }
    assert(CoarseCount(&state,ATLAS_DISCOVERY_SURFACE)==ATLAS_HISTORY_WIDTH*ATLAS_HISTORY_HEIGHT);
    assert(CoarseCount(&state,ATLAS_DISCOVERY_UNDERWATER)==ATLAS_HISTORY_WIDTH*ATLAS_HISTORY_HEIGHT);
    assert(AtlasState_History(&state,ATLAS_DISCOVERY_CAVE,-1,ATLAS_WORLD_HALF_HEIGHT-1));
    assert(!Exact(&state,ATLAS_DISCOVERY_CAVE,19,19,-1,ATLAS_WORLD_HALF_HEIGHT-1));
    assert(AtlasState_Query(&state,ATLAS_DISCOVERY_CAVE,19,19,-1,ATLAS_WORLD_HALF_HEIGHT-1)==ATLAS_DISCOVERY_UNKNOWN);
    assert(AtlasState_GetDestination(&state)==1 && AtlasState_GetPin(&state,1,&out));
    assert(AtlasState_Valid(&state,123));
    before=state;
    state.journal[ATLAS_PIN_OFFSET+8]=0;assert(!AtlasState_Valid(&state,123));
    state=before;state.journal[ATLAS_DESTINATION_OFFSET]=255;assert(!AtlasState_Valid(&state,123));
    state=before;assert(AtlasState_ClearPin(&state,1));assert(AtlasState_GetDestination(&state)==ATLAS_PIN_NONE);
    assert(!AtlasState_GetPin(&state,1,&out));assert(AtlasState_Valid(&state,123));
}
static void CrossLayerPressure(void)
{
    struct AtlasSaveState state,before;
    struct AtlasDiscoveryChunk mark={0},a,b;
    AtlasState_Init(&state,123);
    // 16 incompressible checkerboards occupy 912 bytes. Alternate layers
    // so the oldest surface loses exact detail first, not the newer
    // underwater record or either layer's permanent geographic history.
    const s32 stride=ATLAS_WORLD_WIDTH/ATLAS_HISTORY_WIDTH/20+1;
    for(unsigned n=0;n<16;n++)
    {
        // Distinct coarse cells ensure the evicted record's history bit
        // is unique, not accidentally preserved by another nearby visit.
        mark.x=n*stride;mark.y=0;mark.layer=n&1;
        memset(mark.tiles,0,sizeof(mark.tiles));
        for(unsigned t=0;t<400;t++)
            if(!((t/20+t%20)&1))mark.tiles[t/8]|=1u<<(t%8);
        assert(AtlasState_MarkChunk(&state,&mark));
    }
    assert(state.count==16 && AtlasState_UsedBytes(&state)==16*57);
    assert(AtlasState_Mark(&state,ATLAS_DISCOVERY_CAVE,0,0,1234,5678));
    struct AtlasMapPin pin={.x=0,.y=0,.caveX=1234,.caveY=5678,.layer=ATLAS_DISCOVERY_CAVE};
    assert(AtlasState_SetPin(&state,0,&pin) && AtlasState_SetDestination(&state,0));
    assert(state.count==17 && AtlasState_UsedBytes(&state)==16*57+12);
    before=state;
    assert(AtlasState_Query(&before,ATLAS_DISCOVERY_SURFACE,0,0,0,0)==ATLAS_DISCOVERY_EXACT);
    mark.x=1234;mark.y=5678;mark.layer=ATLAS_DISCOVERY_CAVE;
    assert(AtlasState_MarkChunk(&state,&mark));
    // 912+58 would exceed 967. Exactly the oldest 57-byte record
    // is dropped, 15 surviving surface/underwater records are unchanged,
    // and the same cave's 200 actual marked tiles remain exact.
    assert(AtlasState_UsedBytes(&state)==15*57+58 && state.count==16);
    assert(AtlasState_Valid(&state,123));
    assert(!memcmp(state.journal+ATLAS_HISTORY_OFFSET,before.journal+ATLAS_HISTORY_OFFSET,
                   ATLAS_JOURNAL_BYTES-ATLAS_HISTORY_OFFSET));
    assert(AtlasState_Query(&state,ATLAS_DISCOVERY_SURFACE,0,0,0,0)==ATLAS_DISCOVERY_COARSE);
    assert(AtlasState_Query(&state,ATLAS_DISCOVERY_UNDERWATER,stride*20,0,0,0)==ATLAS_DISCOVERY_EXACT);
    assert(AtlasState_Query(&state,ATLAS_DISCOVERY_SURFACE,stride*20,0,0,0)==ATLAS_DISCOVERY_UNKNOWN);
    for(unsigned t=0;t<400;t++)
        assert(AtlasState_Query(&state,ATLAS_DISCOVERY_SURFACE,t%20,t/20,0,0)==ATLAS_DISCOVERY_COARSE);
    for(unsigned i=0;i<15;i++)
    {
        assert(AtlasState_GetDiscoveryChunk(&before,i+1,&a));
        assert(AtlasState_GetDiscoveryChunk(&state,i,&b));
        assert(a.x==b.x && a.y==b.y && a.layer==b.layer && !memcmp(a.tiles,b.tiles,50));
    }
    for(unsigned t=0;t<400;t++)
        assert(Exact(&state,ATLAS_DISCOVERY_CAVE,t%20,t/20,1234,5678)==!((t/20+t%20)&1));
    puts("PASS cave exact growth evicts only necessary oldest surface detail, retains other layers and permanent history/pins");
}
int main(void)
{
    RandomCoverage();LongWalks();LegacyUpgrade();LayersAndPins();CrossLayerPressure();
    puts("PASS adaptive journal, exact/approx history, old v1/v2 migration, independent layers/caves, bounded pins and capacity");
    return 0;
}
