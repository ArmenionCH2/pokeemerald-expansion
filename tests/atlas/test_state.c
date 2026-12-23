#include "global.h"
#include "atlas_world.h"
#include "atlas_state.h"
#include <assert.h>
#include <limits.h>
#include <stdio.h>

int main(void)
{
    struct AtlasSaveState state, before, restored;
    unsigned i;
    AtlasState_Init(&state,123);
    assert(AtlasState_Valid(&state,123));
    assert(sizeof(state)==1456);
    assert(!AtlasState_Valid(&state,124));
    assert(AtlasState_Query(&state,ATLAS_DISCOVERY_SURFACE,-1,-1,0,0)==ATLAS_DISCOVERY_UNKNOWN);
    assert(AtlasState_Visit(&state,-1,-1));
    assert(AtlasState_Explored(&state,ATLAS_WORLD_WIDTH-1,-1));
    assert(!AtlasState_Explored(&state,ATLAS_WORLD_WIDTH-2,-1));
    assert(AtlasState_Query(&state,ATLAS_DISCOVERY_SURFACE,ATLAS_WORLD_WIDTH-2,-1,0,0)==ATLAS_DISCOVERY_COARSE);
    assert(!AtlasState_Explored(&state,0,-1));
    assert(AtlasState_Visit(&state,ATLAS_WORLD_WIDTH,0));
    assert(AtlasState_Explored(&state,0,0));
    assert(!AtlasState_Visit(&state,INT_MAX,INT_MIN));
    assert(!AtlasState_Visit(&state,0,ATLAS_WORLD_HALF_HEIGHT));
    assert(AtlasState_Visit(&state,INT_MIN,-ATLAS_WORLD_HALF_HEIGHT));
    for (i=0;i<ATLAS_JOURNAL_MAX_CHUNKS;i++) assert(AtlasState_Visit(&state,i*20,40));
    assert(state.count > ATLAS_JOURNAL_CHUNKS && state.count<=ATLAS_DISCOVERY_MAX_CHUNKS);
    assert(AtlasState_Visit(&state,80000,80000)); // overflow demotes oldest, keeps new exact detail
    assert(!AtlasState_Explored(&state,-1,-1));
    assert(AtlasState_History(&state,ATLAS_DISCOVERY_SURFACE,-1,-1));
    assert(AtlasState_Explored(&state,80000,80000));
    assert(AtlasState_Query(&state,ATLAS_DISCOVERY_UNDERWATER,80000,80000,0,0)==ATLAS_DISCOVERY_UNKNOWN);
    for (i=0;i<3600;i++) AtlasState_Tick(&state);
    assert(state.seconds==60 && state.frames==0);
    memcpy(&restored,&state,sizeof(restored));
    assert(AtlasState_Valid(&restored,123));
    assert(AtlasState_History(&restored,ATLAS_DISCOVERY_SURFACE,-1,-1));
    assert(!AtlasState_Explored(&restored,-1,-1));
    before=state;
    for (i=0;i<1000;i++)
    {
        assert(AtlasState_Weather(&state,-1,0,180,220)==AtlasState_Weather(&restored,ATLAS_WORLD_WIDTH-1,0,180,220));
        assert(!AtlasState_Explored(&state,777,777));
    }
    assert(memcmp(&before,&state,sizeof(state))==0); // Map/weather queries never discover.
    state.seconds=UINT_MAX;state.frames=59;AtlasState_Tick(&state);
    assert(state.seconds==UINT_MAX && state.frames==0);
    restored.version++;assert(!AtlasState_Valid(&restored,123));
    restored=state;restored.count=255;assert(!AtlasState_Valid(&restored,123));
    restored=state;restored.journal[6]=127;assert(!AtlasState_Valid(&restored,123));
    printf("PASS exact and coarse fog, seam/poles, adaptive capacity, layer isolation, read-only queries, persistence and clock (%zu bytes)\n",sizeof(state));
}
