#include "global.h"
#include "atlas_world.h"
#include "atlas_map_nav.h"
#include <assert.h>
#include <limits.h>
#include <stdio.h>

static struct AtlasMapPin World(u8 layer, s32 x, s32 y)
{
    return (struct AtlasMapPin){ .layer = layer, .x = x, .y = y };
}

static struct AtlasMapPin Cave(s32 anchorX, s32 anchorY, s32 x, s32 y)
{
    return (struct AtlasMapPin){ .layer = ATLAS_DISCOVERY_CAVE, .x = x, .y = y,
                                 .caveX = anchorX, .caveY = anchorY };
}

static void Pins(void)
{
    struct AtlasSaveState state, before, loaded;
    struct AtlasMapPin a, b, decoded;
    AtlasState_Init(&state, 47);
    assert(AtlasMapNav_Selected(&state) == ATLAS_PIN_NONE);
    a = World(ATLAS_DISCOVERY_SURFACE, -1, 5);
    assert(AtlasMapNav_Add(&state, &a) == 0);
    assert(AtlasMapNav_Selected(&state) == ATLAS_PIN_NONE);
    assert(AtlasMapNav_Get(&state, 0, &decoded));
    assert(decoded.x == ATLAS_WORLD_WIDTH - 1 && decoded.y == 5);
    assert(decoded.caveX == 0 && decoded.caveY == 0);
    b = World(ATLAS_DISCOVERY_SURFACE, ATLAS_WORLD_WIDTH - 1, 5);
    b.caveX = INT_MAX; b.caveY = INT_MIN; // irrelevant outside caves
    before = state;
    assert(AtlasMapNav_Find(&state, &b) == 0);
    assert(AtlasMapNav_Add(&state, &b) == 0);
    assert(!memcmp(&state, &before, sizeof(state)));

    b = World(ATLAS_DISCOVERY_UNDERWATER, -1, 5);
    assert(AtlasMapNav_Add(&state, &b) == 1); // Same tile, different layer.
    a = Cave(-1, 5, 10, 2);
    assert(AtlasMapNav_Add(&state, &a) == 2);
    b = Cave(ATLAS_WORLD_WIDTH - 1, 5, 10, 2);
    assert(AtlasMapNav_Find(&state, &b) == 2);
    b.caveY++; // Different cave, same local tile.
    assert(AtlasMapNav_Add(&state, &b) == 3);

    // Pins are merely user markers, not exploration.
    assert(!AtlasState_Explored(&state, ATLAS_WORLD_WIDTH - 1, 5));
    assert(AtlasMapNav_Select(&state, 2));
    assert(AtlasMapNav_Selected(&state) == 2);
    before = state;
    b = World(ATLAS_DISCOVERY_SURFACE, 99, 99);
    assert(AtlasMapNav_Add(&state, &b) == -1);
    assert(!memcmp(&state, &before, sizeof(state))); // No eviction.
    assert(!AtlasMapNav_Select(&state, ATLAS_MAP_PIN_COUNT));
    assert(!AtlasMapNav_Delete(&state, ATLAS_PIN_NONE));
    assert(!memcmp(&state, &before, sizeof(state)));

    // Exact binary copy models saved-state persistence after reload;
    // actual native flash integration is a separate emulator contract.
    memcpy(&loaded, &state, sizeof(loaded));
    assert(AtlasState_Valid(&loaded, 47));
    assert(AtlasMapNav_Selected(&loaded) == 2);
    assert(AtlasMapNav_Get(&loaded, 2, &decoded));
    assert(decoded.layer == ATLAS_DISCOVERY_CAVE && decoded.x == 10 && decoded.y == 2
        && decoded.caveX == ATLAS_WORLD_WIDTH - 1 && decoded.caveY == 5);

    assert(AtlasMapNav_Delete(&loaded, 2));
    assert(AtlasMapNav_Selected(&loaded) == ATLAS_PIN_NONE);
    assert(!AtlasMapNav_Get(&loaded, 2, &decoded));
    assert(!AtlasMapNav_Select(&loaded, 2));
    assert(!AtlasMapNav_Delete(&loaded, 2));
    assert(AtlasMapNav_Add(&loaded, &b) == 2); // Reuse explicit removal.
    assert(AtlasMapNav_Select(&loaded, 2));
    assert(AtlasMapNav_Select(&loaded, ATLAS_PIN_NONE));
    assert(AtlasMapNav_Selected(&loaded) == ATLAS_PIN_NONE);
    assert(AtlasMapNav_Get(&loaded, 2, &decoded)); // Clearing destination retains pin.
    assert(AtlasState_Valid(&loaded, 47));
}

static void Remember(void)
{
    struct AtlasSaveState state,before,expected;
    struct AtlasMapCueTracker trace={0},prior;
    struct AtlasMapGuide guide;
    struct AtlasMapPin current=World(ATLAS_DISCOVERY_SURFACE,10,10);
    struct AtlasMapPin destination=World(ATLAS_DISCOVERY_SURFACE,15,10);
    struct AtlasMapPin others[]={
        { .x=10,.y=10,.layer=ATLAS_DISCOVERY_SURFACE },
        { .x=10,.y=10,.layer=ATLAS_DISCOVERY_UNDERWATER },
        { .x=1,.y=2,.caveX=10,.caveY=10,.layer=ATLAS_DISCOVERY_CAVE }
    };
    AtlasState_Init(&state,112);
    assert(AtlasMapNav_Add(&state,&destination)==0);
    assert(AtlasMapNav_Selected(&state)==ATLAS_PIN_NONE);
    assert(AtlasMapNav_UpdateCue(&state,&current,FALSE,&trace,&guide)==ATLAS_MAP_CUE_NONE);
    assert(AtlasMapNav_Select(&state,0));
    assert(AtlasMapNav_UpdateCue(&state,&current,FALSE,&trace,&guide)==ATLAS_MAP_CUE_SNAPSHOT);
    assert(guide.distance==5 && guide.bearing==ATLAS_MAP_BEARING_E);
    prior=trace;
    for(u8 i=0;i<3;i++)
    {
        before=state;
        assert(AtlasMapNav_Add(&state,&others[i])==i+1);
        expected=before;
        assert(AtlasState_SetPin(&expected,i+1,&others[i]));
        assert(!memcmp(&expected,&state,sizeof state));
        assert(AtlasMapNav_Selected(&state)==0);
        assert(AtlasMapNav_UpdateCue(&state,&current,FALSE,&trace,&guide)==ATLAS_MAP_CUE_NONE);
        assert(!memcmp(&prior,&trace,sizeof trace));
        before=state;
        assert(AtlasMapNav_Add(&state,&others[i])==i+1);
        assert(!memcmp(&before,&state,sizeof state));
    }
    before=state;
    struct AtlasMapPin fifth=World(ATLAS_DISCOVERY_SURFACE,20,10);
    assert(AtlasMapNav_Add(&state,&fifth)==-1);
    assert(AtlasMapNav_Add(&state,&others[0])==1);
    assert(!memcmp(&before,&state,sizeof state));
    assert(AtlasMapNav_UpdateCue(&state,&current,FALSE,&trace,&guide)==ATLAS_MAP_CUE_NONE);
    assert(!memcmp(&prior,&trace,sizeof trace));
    puts("Remember: each layer is separate, exact free-slot writes, existing guide/cue and duplicate/full state preserved");
}

static void Invalid(void)
{
    struct AtlasSaveState state, before;
    struct AtlasMapPin p;
    struct AtlasMapGuide guide;
    AtlasState_Init(&state, 1);
    before = state;
    p = World(ATLAS_DISCOVERY_SURFACE, 0, ATLAS_WORLD_HALF_HEIGHT);
    assert(AtlasMapNav_Add(&state, &p) == -1);
    p.y = -ATLAS_WORLD_HALF_HEIGHT - 1;
    assert(AtlasMapNav_Add(&state, &p) == -1);
    p = Cave(0, 0, -1, 0);
    assert(AtlasMapNav_Add(&state, &p) == -1);
    p.x = 20;
    assert(AtlasMapNav_Add(&state, &p) == -1);
    p = Cave(0, ATLAS_WORLD_HALF_HEIGHT, 0, 0);
    assert(AtlasMapNav_Add(&state, &p) == -1);
    p = World(255, 0, 0);
    assert(AtlasMapNav_Add(&state, &p) == -1);
    assert(AtlasMapNav_Add(&state, NULL) == -1);
    assert(AtlasMapNav_Add(NULL, &p) == -1);
    assert(AtlasMapNav_Find(&state, NULL) == -1);
    assert(!AtlasMapNav_Guide(&state, NULL, &guide));
    assert(!AtlasMapNav_Guide(&state, &p, NULL));
    assert(!AtlasMapNav_Get(&state, 0, NULL));
    assert(!AtlasMapNav_Select(NULL, ATLAS_PIN_NONE));
    assert(!memcmp(&state, &before, sizeof(state)));

    p = World(ATLAS_DISCOVERY_SURFACE, INT_MIN, -ATLAS_WORLD_HALF_HEIGHT);
    assert(AtlasMapNav_Add(&state, &p) == 0);
    s32 expected = INT_MIN % ATLAS_WORLD_WIDTH;
    if (expected < 0) expected += ATLAS_WORLD_WIDTH;
    assert(AtlasMapNav_Get(&state, 0, &p));
    assert(p.x == expected && p.y == -ATLAS_WORLD_HALF_HEIGHT);
    assert(AtlasState_Valid(&state, 1));
}

static void Guides(void)
{
    struct AtlasSaveState state, before;
    struct AtlasMapGuide guide;
    struct AtlasMapPin from, to;
    AtlasState_Init(&state, 99);
    from = World(ATLAS_DISCOVERY_SURFACE, ATLAS_WORLD_WIDTH - 2, 10);
    to = World(ATLAS_DISCOVERY_SURFACE, 1, 6);
    assert(AtlasMapNav_Add(&state, &to) == 0);
    assert(AtlasMapNav_Select(&state, 0));
    before = state;
    assert(AtlasMapNav_Guide(&state, &from, &guide));
    assert(guide.dx == 3 && guide.dy == -4 && guide.distance == 5);
    assert(guide.status == ATLAS_MAP_GUIDE_DIRECT && guide.bearing == ATLAS_MAP_BEARING_NE);
    from = World(ATLAS_DISCOVERY_UNDERWATER, from.x, from.y);
    assert(AtlasMapNav_Guide(&state, &from, &guide));
    assert(guide.status == ATLAS_MAP_GUIDE_OTHER_LAYER && guide.bearing == ATLAS_MAP_BEARING_NONE
        && guide.distance == 0);
    assert(!memcmp(&state, &before, sizeof(state))); // Guide reads only.

    to = Cave(ATLAS_WORLD_WIDTH - 1, 5, 10, 2);
    assert(AtlasMapNav_Add(&state, &to) == 1);
    assert(AtlasMapNav_Select(&state, 1));
    from = World(ATLAS_DISCOVERY_SURFACE, 0, 1);
    assert(AtlasMapNav_Guide(&state, &from, &guide));
    assert(guide.status == ATLAS_MAP_GUIDE_ENTRANCE && guide.dx == -1 && guide.dy == 4
        && guide.distance == 4 && guide.bearing == ATLAS_MAP_BEARING_S);
    from = Cave(-1, 5, 7, 6);
    assert(AtlasMapNav_Guide(&state, &from, &guide));
    assert(guide.status == ATLAS_MAP_GUIDE_DIRECT && guide.dx == 3 && guide.dy == -4
        && guide.distance == 5 && guide.bearing == ATLAS_MAP_BEARING_NE);
    from.caveY++;
    assert(AtlasMapNav_Guide(&state, &from, &guide));
    assert(guide.status == ATLAS_MAP_GUIDE_OTHER_CAVE && guide.bearing == ATLAS_MAP_BEARING_NONE
        && guide.distance == 0);
}

static void Geometry(void)
{
    struct AtlasSaveState state;
    struct AtlasMapGuide guide;
    struct AtlasMapPin from, to;
    static const s32 offsets[][2] = {
        {0,-3},{3,-3},{3,0},{3,3},{0,3},{-3,3},{-3,0},{-3,-3},{0,0}
    };
    AtlasState_Init(&state, 3);
    from = World(ATLAS_DISCOVERY_SURFACE, 100, 100);
    for (u8 i = 0; i < 9; i++)
    {
        to = World(ATLAS_DISCOVERY_SURFACE, from.x + offsets[i][0], from.y + offsets[i][1]);
        assert(AtlasState_SetPin(&state, 0, &to));
        assert(AtlasMapNav_Select(&state, 0));
        assert(AtlasMapNav_Guide(&state, &from, &guide));
        assert(guide.bearing == i);
    }

    // Exercise worst-case antipodal longitude/pole deltas and many
    // deterministic pairs against a square-distance oracle. No floats.
    from = World(ATLAS_DISCOVERY_SURFACE, 0, -ATLAS_WORLD_HALF_HEIGHT);
    to = World(ATLAS_DISCOVERY_SURFACE, ATLAS_WORLD_WIDTH/2, ATLAS_WORLD_HALF_HEIGHT - 1);
    assert(AtlasState_SetPin(&state, 0, &to));
    assert(AtlasMapNav_Guide(&state, &from, &guide));
    assert(guide.dx == ATLAS_WORLD_WIDTH/2 && guide.dy == 2*ATLAS_WORLD_HALF_HEIGHT - 1);
    assert(guide.bearing == ATLAS_MAP_BEARING_SE);
    u32 rng = 17;
    for (u32 i = 0; i < 2000; i++)
    {
        rng = rng*1664525u + 1013904223u;
        from.x = rng % ATLAS_WORLD_WIDTH;
        rng = rng*1664525u + 1013904223u;
        from.y = (s32)(rng % (2*ATLAS_WORLD_HALF_HEIGHT)) - ATLAS_WORLD_HALF_HEIGHT;
        rng = rng*1664525u + 1013904223u;
        to.x = rng % ATLAS_WORLD_WIDTH;
        rng = rng*1664525u + 1013904223u;
        to.y = (s32)(rng % (2*ATLAS_WORLD_HALF_HEIGHT)) - ATLAS_WORLD_HALF_HEIGHT;
        assert(AtlasState_SetPin(&state, 0, &to));
        assert(AtlasMapNav_Guide(&state, &from, &guide));
        assert(guide.dx >= -ATLAS_WORLD_WIDTH/2 && guide.dx <= ATLAS_WORLD_WIDTH/2);
        assert(((s64)from.x + guide.dx - to.x) % ATLAS_WORLD_WIDTH == 0);
        assert(guide.dy == to.y - from.y);
        u64 squared = (u64)((s64)guide.dx*guide.dx + (s64)guide.dy*guide.dy);
        u64 d = guide.distance;
        assert(d*d <= squared && (d+1)*(d+1) > squared);
    }
}

static void FieldCue(void)
{
    struct AtlasSaveState state, before;
    struct AtlasMapCueTracker trace={0};
    struct AtlasMapGuide guide;
    struct AtlasMapPin p=World(ATLAS_DISCOVERY_SURFACE,ATLAS_WORLD_WIDTH-2,12);
    struct AtlasMapPin t=World(ATLAS_DISCOVERY_SURFACE,1,12);
    AtlasState_Init(&state, 42);
    assert(AtlasMapNav_Add(&state,&t)==0);
    before=state;
    assert(AtlasMapNav_UpdateCue(&state,&p,TRUE,&trace,&guide)==ATLAS_MAP_CUE_NONE);
    assert(!memcmp(&state,&before,sizeof state)); // marker alone is not opt-in
    assert(AtlasMapNav_Select(&state,0));before=state;
    assert(AtlasMapNav_UpdateCue(&state,&p,FALSE,&trace,&guide)==ATLAS_MAP_CUE_SNAPSHOT);
    assert(guide.bearing==ATLAS_MAP_BEARING_E && guide.distance==3);
    for(int i=0;i<120;i++)assert(AtlasMapNav_UpdateCue(&state,&p,FALSE,&trace,&guide)==ATLAS_MAP_CUE_NONE);
    p.x=ATLAS_WORLD_WIDTH-1;
    assert(AtlasMapNav_UpdateCue(&state,&p,FALSE,&trace,&guide)==ATLAS_MAP_CUE_MOVED);
    assert(AtlasMapNav_UpdateCue(&state,&p,TRUE,&trace,&guide)==ATLAS_MAP_CUE_SNAPSHOT);
    assert(guide.bearing==ATLAS_MAP_BEARING_E && guide.distance==2);
    p=t;
    assert(AtlasMapNav_UpdateCue(&state,&p,FALSE,&trace,&guide)==ATLAS_MAP_CUE_ARRIVAL);
    assert(guide.status==ATLAS_MAP_GUIDE_DIRECT && guide.distance==0);
    assert(AtlasMapNav_UpdateCue(&state,&p,FALSE,&trace,&guide)==ATLAS_MAP_CUE_NONE);
    p.x++;
    assert(AtlasMapNav_UpdateCue(&state,&p,FALSE,&trace,&guide)==ATLAS_MAP_CUE_MOVED);
    assert(AtlasMapNav_UpdateCue(&state,&p,TRUE,&trace,&guide)==ATLAS_MAP_CUE_SNAPSHOT);
    assert(guide.bearing==ATLAS_MAP_BEARING_W && guide.distance==1);
    p=t; p.layer=ATLAS_DISCOVERY_UNDERWATER;
    assert(AtlasMapNav_UpdateCue(&state,&p,FALSE,&trace,&guide)==ATLAS_MAP_CUE_SNAPSHOT);
    assert(guide.status==ATLAS_MAP_GUIDE_OTHER_LAYER && guide.bearing==ATLAS_MAP_BEARING_NONE);
    p=t;
    assert(AtlasMapNav_UpdateCue(&state,&p,FALSE,&trace,&guide)==ATLAS_MAP_CUE_ARRIVAL);
    assert(!memcmp(&state,&before,sizeof state));
    assert(AtlasMapNav_Select(&state,ATLAS_PIN_NONE));
    assert(AtlasMapNav_UpdateCue(&state,&p,FALSE,&trace,&guide)==ATLAS_MAP_CUE_CLEAR);
    assert(AtlasMapNav_UpdateCue(&state,&p,FALSE,&trace,&guide)==ATLAS_MAP_CUE_NONE);
    t=Cave(1,12,3,4);assert(AtlasState_SetPin(&state,0,&t));assert(AtlasMapNav_Select(&state,0));before=state;
    assert(AtlasMapNav_UpdateCue(&state,&p,FALSE,&trace,&guide)==ATLAS_MAP_CUE_SNAPSHOT);
    assert(guide.status==ATLAS_MAP_GUIDE_ENTRANCE && guide.bearing==ATLAS_MAP_BEARING_HERE);
    p=t;p.caveX++;
    assert(AtlasMapNav_UpdateCue(&state,&p,TRUE,&trace,&guide)==ATLAS_MAP_CUE_SNAPSHOT);
    assert(guide.status==ATLAS_MAP_GUIDE_OTHER_CAVE && guide.bearing==ATLAS_MAP_BEARING_NONE);
    p=t;
    assert(AtlasMapNav_UpdateCue(&state,&p,FALSE,&trace,&guide)==ATLAS_MAP_CUE_ARRIVAL);
    assert(!memcmp(&state,&before,sizeof state));
    assert(AtlasMapNav_UpdateCue(&state,NULL,FALSE,&trace,&guide)==ATLAS_MAP_CUE_CLEAR);
    assert(AtlasMapNav_UpdateCue(&state,&p,FALSE,&trace,&guide)==ATLAS_MAP_CUE_ARRIVAL);
    // A replacement target in the same slot must invalidate the snapshot.
    t.x++;assert(AtlasState_SetPin(&state,0,&t));before=state;
    assert(AtlasMapNav_UpdateCue(&state,&p,FALSE,&trace,&guide)==ATLAS_MAP_CUE_SNAPSHOT);
    assert(guide.bearing==ATLAS_MAP_BEARING_E && guide.distance==1);
    assert(!memcmp(&state,&before,sizeof state));
    puts("Field cue: explicit selection, one-shot arrival, moving snapshot cancellation, seam/layers/cave entrance and exact read-only state passed");
}

static void ReturnLeg(void)
{
    struct AtlasSaveState s, before;
    struct AtlasMapCueTracker tracker={0};
    struct AtlasMapGuide g;
    // Remembering the same local tile in a DIFFERENT cave (including the
    // same coarse macro region) is never evidence for this exit.
    struct AtlasMapPin here=Cave(-1,5,16,14), foreign=Cave(-2,5,10,2);
    struct AtlasMapPin targets[]={World(ATLAS_DISCOVERY_SURFACE,7,10),
        World(ATLAS_DISCOVERY_UNDERWATER,7,10),foreign,Cave(-1,5,16,14)};
    AtlasState_Init(&s,42);
    assert(AtlasState_Mark(&s,ATLAS_DISCOVERY_CAVE,10,2,foreign.caveX,foreign.caveY));
    assert(AtlasState_Mark(&s,ATLAS_DISCOVERY_CAVE,16,14,here.caveX,here.caveY));
    for(int i=0;i<4;i++)assert(AtlasMapNav_Add(&s,&targets[i])==i);
    for(int i=0;i<4;i++){
        assert(AtlasMapNav_Select(&s,i));before=s;
        assert(AtlasMapNav_Guide(&s,&here,&g));
        assert(g.status==(i<2?ATLAS_MAP_GUIDE_OTHER_LAYER:i==2?ATLAS_MAP_GUIDE_OTHER_CAVE:ATLAS_MAP_GUIDE_DIRECT));
        assert(g.bearing==(i==3?ATLAS_MAP_BEARING_HERE:ATLAS_MAP_BEARING_NONE));
        assert(!memcmp(&before,&s,sizeof s));
    }
    assert(AtlasState_Mark(&s,ATLAS_DISCOVERY_CAVE,10,2,here.caveX,here.caveY));
    for(int i=0;i<4;i++){
        assert(AtlasMapNav_Select(&s,i));before=s;
        assert(AtlasMapNav_Guide(&s,&here,&g));
        assert(g.status==(i==3?ATLAS_MAP_GUIDE_DIRECT:ATLAS_MAP_GUIDE_RETURN));
        if(i!=3)assert(g.dx==-6 && g.dy==-12 && g.distance==13 && g.bearing==ATLAS_MAP_BEARING_NW);
        assert(!memcmp(&before,&s,sizeof s));
    }
    assert(AtlasMapNav_Select(&s,0));before=s;
    assert(AtlasMapNav_UpdateCue(&s,&here,FALSE,&tracker,&g)==ATLAS_MAP_CUE_SNAPSHOT);
    here.x=10;here.y=2;
    assert(AtlasMapNav_UpdateCue(&s,&here,FALSE,&tracker,&g)==ATLAS_MAP_CUE_SNAPSHOT);
    assert(g.status==ATLAS_MAP_GUIDE_RETURN&&g.bearing==ATLAS_MAP_BEARING_HERE&&!g.distance);
    for(int i=0;i<120;i++)assert(AtlasMapNav_UpdateCue(&s,&here,FALSE,&tracker,&g)==ATLAS_MAP_CUE_NONE);
    here=World(ATLAS_DISCOVERY_SURFACE,7,9);
    assert(AtlasMapNav_UpdateCue(&s,&here,FALSE,&tracker,&g)==ATLAS_MAP_CUE_SNAPSHOT);
    assert(g.status==ATLAS_MAP_GUIDE_DIRECT&&g.bearing==ATLAS_MAP_BEARING_S&&g.distance==1);
    here.y++;
    assert(AtlasMapNav_UpdateCue(&s,&here,FALSE,&tracker,&g)==ATLAS_MAP_CUE_ARRIVAL);
    assert(!memcmp(&before,&s,sizeof s));
    // The user may retain a pin and regional cave history after the small
    // journal demotes the specific entrance. A former route must go blind.
    here=Cave(-1,5,16,14);
    for(unsigned i=0;i<ATLAS_DISCOVERY_MAX_CHUNKS+4;i++)
        assert(AtlasState_Mark(&s,ATLAS_DISCOVERY_CAVE,1,1,2000+i,5));
    assert(AtlasState_History(&s,ATLAS_DISCOVERY_CAVE,ATLAS_WORLD_WIDTH-1,5));
    before=s;
    assert(AtlasMapNav_Guide(&s,&here,&g));
    assert(g.status==ATLAS_MAP_GUIDE_OTHER_LAYER&&g.bearing==ATLAS_MAP_BEARING_NONE);
    assert(AtlasMapNav_Selected(&s)==0&&!memcmp(&before,&s,sizeof s));
    puts("PASS return bearing only for an exactly remembered local approach; foreign and underwater pins, no false arrival, original pin/whole save untouched");
}

int main(void)
{
    Pins();
    Remember();
    Invalid();
    Guides();
    Geometry();
    ReturnLeg();
    FieldCue();
    puts("Persistent bounded pins, wrapped coordinates, independent caves/layers and nonrouting guidance passed");
}
