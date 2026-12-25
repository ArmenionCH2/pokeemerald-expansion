"""Execute spatial selector/confirmation source with controlled native receipts."""
from pathlib import Path
import os
import subprocess
root = Path(__file__).resolve().parents[2]
source = (root / "src/atlas_spatial.c").read_text()


def extract(signature):
    start = source.index(signature)
    brace = source.index("{", start)
    depth = 1
    end = brace + 1
    while depth:
        depth += (source[end] == "{") - (source[end] == "}")
        end += 1
    return source[start:end]


functions = "\n".join(extract(signature) for signature in (
    "static bool8 LocalPoint(", "static bool8 Vacant(",
    "static bool8 DryPad(", "static unsigned DistanceFromOrigin(",
    "static bool8 SafePair(", "static bool8 FindPair(",
    "static void Populate(", "static bool8 Confirm(",
    "bool8 AtlasSpatial_CommitPending("))
out = root / "build/atlas-tests"
out.mkdir(parents=True, exist_ok=True)
fixture = out / "spatial_selector.c"
fixture.write_text(r'''
#include <assert.h>
#include <stdbool.h>
#include <stdint.h>
#include <stddef.h>
#include <string.h>
#include <stdio.h>
typedef uint8_t u8;
typedef uint8_t bool8;
typedef uint16_t u16;
typedef uint32_t u32;
typedef int8_t s8;
typedef int16_t s16;
typedef int32_t s32;
#define TRUE 1
#define FALSE 0
#define ATLAS_WORLD_WIDTH 40075000
#define ATLAS_WORLD_HALF_HEIGHT 10001500
#define ATLAS_DRY 0
#define ATLAS_LAYER_SURFACE 0
#define ATLAS_SPATIAL_PLACES 4
#define OBJECT_EVENTS_COUNT 16
#define MAP_OFFSET 7
#define PACK_ELEVATION(x) ((x)<<12)
#define GRID_SIZE (35*34)
enum { ATLAS_UNASSIGNED, ATLAS_SINGLE, ATLAS_CONTOUR, ATLAS_CROWN };
struct AtlasActorSpawnKey {u16 species;};
struct AtlasActorHandle {u32 generation;u16 slot;};
struct AtlasSpatialPlace {s32 x,y;u8 strength,visits;};
struct AtlasSpatialMemory {struct AtlasSpatialPlace rows[4];bool8 valid[4];};
struct SpatialChoice
{
    s32 companionX,companionY,playerX,playerY;
    u8 strength,visits,index,reserved;
};
static struct AtlasSpatialMenu
{
    struct AtlasActorSpawnKey key;
    struct AtlasActorHandle handle;
    s32 originX,originY;
    struct SpatialChoice rows[ATLAS_SPATIAL_PLACES];
    u8 count,cursor,active,windowId,waitRelease,status;
} sSpatial;
struct Coords {s16 x,y;};
struct ObjectEvent {bool8 active;struct Coords currentCoords,previousCoords;};
static struct ObjectEvent gObjectEvents[OBJECT_EVENTS_COUNT];
static struct {struct Coords pos;} save,*gSaveBlock1Ptr=&save;
static u16 entries[GRID_SIZE],semantics[GRID_SIZE];
static bool8 ready[GRID_SIZE],nativeCollision[GRID_SIZE],stroke[GRID_SIZE];
static u8 elevation[GRID_SIZE];
static struct {const u16 *map;} gBackupMapLayout={entries};
static struct AtlasSpatialMemory memory;
static bool8 sourceValid,memoryExists,speciesValid,canRelocate,commitAllowed,commitBreakSource;
static unsigned canCalls,commitCalls,closeCalls,drawCalls,warpCalls,resetCalls;
static bool8 closedUnlock;
static u8 mockTask;
enum {SPATIAL_READY, SPATIAL_CHANGED, SPATIAL_COMMIT_PENDING};
#define NUM_TASKS 16
#define SE_FAILURE 1
#define SE_SELECT 2
static void Task_Spatial(u8 taskId){(void)taskId;}
static u8 FindTaskIdByFunc(void (*func)(u8)){assert(func==Task_Spatial);return mockTask;}
static void AtlasSpatial_Reset(void){++resetCalls;memset(&sSpatial,0,sizeof sSpatial);}
static void PlaySE(unsigned effect){assert(effect==SE_FAILURE||effect==SE_SELECT);}
static void Draw(void){++drawCalls;}
static void Close(u8 taskId,bool8 unlock)
{
    assert(taskId==mockTask&&sSpatial.active);
    closeCalls++;closedUnlock=unlock;sSpatial.active=FALSE;sSpatial.status=SPATIAL_READY;
}
static s32 committedX,committedY,committedCompanionX,committedCompanionY;
static unsigned Offset(s32 x,s32 y)
{assert((u32)x<35 && (u32)y<34);return y*35+x;}
static s32 AtlasRoam_X(s32 x)
{if(x<0)x+=ATLAS_WORLD_WIDTH;if(x>=ATLAS_WORLD_WIDTH)x-=ATLAS_WORLD_WIDTH;return x;}
static s32 AtlasRoam_Delta(s32 x,s32 origin)
{
    s32 delta=x-origin;
    if(delta>ATLAS_WORLD_WIDTH/2)delta-=ATLAS_WORLD_WIDTH;
    if(delta< -ATLAS_WORLD_WIDTH/2)delta+=ATLAS_WORLD_WIDTH;
    return delta;
}
static bool8 AtlasStream_ReadLocalSemantics(const u16 *map,s32 x,s32 y,u16 *entry,u16 *semantic)
{
    assert(map==entries);unsigned i=Offset(x,y);
    if(!ready[i])return FALSE;
    *entry=entries[i];*semantic=semantics[i];return TRUE;
}
static bool8 MapGridGetCollisionAt(s32 x,s32 y){return nativeCollision[Offset(x,y)];}
static u8 MapGridGetElevationAt(s32 x,s32 y){return elevation[Offset(x,y)];}
static bool8 AtlasSwim_RequiresStroke(s32 x,s32 y){return stroke[Offset(x,y)];}
static unsigned AtlasRules_Placement(u16 entry)
{
    switch(entry&1023){case 1:return ATLAS_SINGLE;case 2:return ATLAS_CONTOUR;
                       case 3:return ATLAS_CROWN;case 4:return ATLAS_SINGLE;}
    return ATLAS_UNASSIGNED;
}
static bool8 AtlasTiles_IsCliff(u16 id){return id==4;}
static bool8 AtlasField_SurfaceLayer(u16 species,s32 x,s32 y,unsigned layer)
{assert(species==123 && layer==ATLAS_LAYER_SURFACE);Offset(x,y);return speciesValid;}
static const struct AtlasSpatialMemory *AtlasWildlife_SpatialMemory(void)
{return memoryExists?&memory:NULL;}
static bool8 AtlasSpatialMemory_Get(const struct AtlasSpatialMemory *m,
       const struct AtlasActorSpawnKey *key,unsigned index,struct AtlasSpatialPlace *out)
{
    assert(m==&memory&&key==&sSpatial.key&&index<4);
    if(!m->valid[index])return FALSE;
    *out=m->rows[index];return TRUE;
}
static bool8 OwnsSource(void){return sourceValid;}
static bool8 AtlasWildlife_SpatialCanRelocate(struct AtlasActorHandle h,
    const struct AtlasActorSpawnKey *key,s32 x,s32 y,s32 cx,s32 cy)
{
    assert(h.slot==1&&h.generation==12&&key==&sSpatial.key);
    assert((x==cx && (y==cy+1||y==cy-1))||(y==cy&&(AtlasRoam_Delta(x,cx)==1||AtlasRoam_Delta(x,cx)==-1)));
    canCalls++;
    return canRelocate;
}
static bool8 AtlasWildlife_SpatialRelocate(struct AtlasActorHandle h,
    const struct AtlasActorSpawnKey *key,s32 x,s32 y,s32 cx,s32 cy)
{
    assert(h.slot==1&&h.generation==12&&key==&sSpatial.key);
    commitCalls++;committedX=x;committedY=y;committedCompanionX=cx;committedCompanionY=cy;
    if(commitBreakSource)sourceValid=FALSE;
    return commitAllowed;
}
static void AtlasWorld_Teleport(s32 x,s32 y)
{
    assert(commitCalls==1&&commitAllowed&&closeCalls==1&&!closedUnlock&&!sSpatial.active);
    assert(x==committedX&&y==committedY);
    ++warpCalls;
}
''' + functions + r'''
static void Reset(void)
{
    memset(&sSpatial,0,sizeof sSpatial);memset(&memory,0,sizeof memory);
    memset(gObjectEvents,0,sizeof gObjectEvents);
    memset(nativeCollision,0,sizeof nativeCollision);memset(stroke,0,sizeof stroke);
    for(unsigned i=0;i<GRID_SIZE;i++)
    {
        entries[i]=PACK_ELEVATION(3)|1;semantics[i]=0xA000;
        ready[i]=TRUE;elevation[i]=3;
    }
    save.pos=(struct Coords){10,10};
    sSpatial.originX=100;sSpatial.originY=200;
    sSpatial.key.species=123;sSpatial.handle=(struct AtlasActorHandle){.generation=12,.slot=1};
    sourceValid=memoryExists=speciesValid=canRelocate=commitAllowed=TRUE;
    commitBreakSource=FALSE;closedUnlock=FALSE;mockTask=1;
    canCalls=commitCalls=closeCalls=drawCalls=warpCalls=resetCalls=0;
}
static unsigned NativePadCases(void)
{
    unsigned cases=0;
    for(unsigned mask=0;mask<1024;mask++)
    {
        Reset();
        unsigned i=Offset(22,17);
        ready[i]=!(mask&1);
        if(mask&2)entries[i]|=0x400;
        if(mask&4)semantics[i]|=1;
        if(mask&8)entries[i]=(entries[i]&0x0FFF)|PACK_ELEVATION(4);
        nativeCollision[i]=!!(mask&16);stroke[i]=!!(mask&32);
        if(mask&64)elevation[i]=4;
        if(mask&128)entries[i]=(entries[i]&0xFC00)|3;
        if(mask&256)entries[i]=(entries[i]&0xFC00)|4;
        if(mask&512)
        {
            gObjectEvents[1].active=TRUE;
            gObjectEvents[1].previousCoords=(struct Coords){22,17};
        }
        // Crown and cliff overlap in the mock role field, but each is
        // independently rejected; all other physical gates stay tested.
        u16 sem=0;
        assert(DryPad(22,17,&sem)==(mask==0));
        cases++;
    }
    Reset();
    sSpatial.originX=1;
    s16 gx,gy;
    assert(LocalPoint(ATLAS_WORLD_WIDTH-2,200,&gx,&gy));assert(gx==14&&gy==17);cases++;
    assert(!LocalPoint(-1,200,&gx,&gy));cases++;
    assert(!LocalPoint(ATLAS_WORLD_WIDTH,200,&gx,&gy));cases++;
    assert(!LocalPoint(1,ATLAS_WORLD_HALF_HEIGHT,&gx,&gy));cases++;
    assert(!LocalPoint(1+35,200,&gx,&gy));cases++;
    return cases;
}
static unsigned PairCases(void)
{
    unsigned cases=0;
    static const s8 dx[]={0,0,-1,1},dy[]={1,-1,0,0};
    for(unsigned mask=0;mask<16;mask++)
    {
        Reset();
        struct AtlasSpatialPlace p={105,200,7,2};
        for(unsigned n=0;n<4;n++)
            if(mask&(1u<<n))ready[Offset(22+dx[n],17+dy[n])]=FALSE;
        struct SpatialChoice row={0};
        bool8 result=FindPair(&p,2,&row);
        assert(result==(mask!=15));
        if(result)
        {
            unsigned n=0;while(mask&(1u<<n))++n;
            assert(row.companionX==105&&row.companionY==200&&row.playerX==105+dx[n]&&row.playerY==200+dy[n]);
            assert(row.index==2&&row.strength==7&&row.visits==2);
        }
        assert(!commitCalls);cases++;
    }
    Reset();struct AtlasSpatialPlace p={102,200,4,1};struct SpatialChoice row={0};
    assert(!FindPair(&p,0,&row)&&!canCalls);cases++;
    return cases;
}
static unsigned SelectorCases(void)
{
    unsigned cases=0;
    for(unsigned mask=0;mask<16;mask++)
    {
        Reset();sSpatial.cursor=9;
        // Distances to origin: 7, 4, 4, 6. Equal-distance ordering
        // is stable by original remembered slot, not array mutation.
        const struct AtlasSpatialPlace p[4]={{107,200,4,1},{96,200,7,2},
            {100,204,6,1},{100,194,9,3}};
        memcpy(memory.rows,p,sizeof p);
        for(unsigned i=0;i<4;i++)memory.valid[i]=!!(mask&(1u<<i));
        Populate();
        static const unsigned order[]={1,2,3,0};
        unsigned count=0;
        for(unsigned i=0;i<4;i++)
        {
            if(!(mask&(1u<<order[i])))continue;
            assert(sSpatial.rows[count].index==order[i]);
            assert(sSpatial.rows[count].companionX==p[order[i]].x);
            assert(sSpatial.rows[count].companionY==p[order[i]].y);
            count++;
        }
        assert(sSpatial.count==count&&sSpatial.cursor==0&&!commitCalls);cases++;
    }
    Reset();memoryExists=FALSE;Populate();assert(!sSpatial.count&&!commitCalls);cases++;
    return cases;
}
static unsigned CommitCases(void)
{
    unsigned cases=0;
    for(unsigned mask=0;mask<128;mask++)
    {
        Reset();
        struct SpatialChoice row={105,200,105,201,7,2,1,0};
        sourceValid=!(mask&1);memoryExists=!(mask&2);
        memory.valid[1]=!(mask&4);
        memory.rows[1]=(struct AtlasSpatialPlace){(mask&8)?106:105,200,7,2};
        if(mask&16)ready[Offset(22,18)]=FALSE;
        canRelocate=!(mask&32);commitAllowed=!(mask&64);
        assert(Confirm(&row)==(mask==0));
        assert(commitCalls==((mask&63)?0:1));
        if(commitCalls)
        {
            assert(committedX==row.playerX&&committedY==row.playerY);
            assert(committedCompanionX==row.companionX&&committedCompanionY==row.companionY);
        }
        cases++;
    }
    return cases;
}
static void PreparePending(void)
{
    Reset();
    memory.rows[1]=(struct AtlasSpatialPlace){105,200,7,2};
    memory.valid[1]=TRUE;
    Populate();assert(sSpatial.count==1);
    sSpatial.status=SPATIAL_COMMIT_PENDING;sSpatial.active=TRUE;
}
static unsigned PendingCases(void)
{
    unsigned cases=0;
    PreparePending();sSpatial.status=SPATIAL_READY;
    assert(!AtlasSpatial_CommitPending()&&!commitCalls&&!warpCalls&&!closeCalls);cases++;
    PreparePending();mockTask=NUM_TASKS;
    assert(!AtlasSpatial_CommitPending()&&resetCalls==1&&!commitCalls&&!warpCalls&&!closeCalls);cases++;
    PreparePending();sourceValid=FALSE;
    assert(AtlasSpatial_CommitPending()&&closeCalls==1&&closedUnlock&&!commitCalls&&!warpCalls);cases++;
    PreparePending();sSpatial.cursor=3;
    assert(AtlasSpatial_CommitPending()&&drawCalls==1&&!commitCalls&&!warpCalls&&!closeCalls);
    assert(sSpatial.active&&sSpatial.status==SPATIAL_CHANGED&&sSpatial.cursor==0);cases++;
    PreparePending();memory.valid[1]=FALSE;
    assert(AtlasSpatial_CommitPending()&&drawCalls==1&&!commitCalls&&!warpCalls&&!closeCalls);
    assert(sSpatial.active&&sSpatial.status==SPATIAL_CHANGED&&!sSpatial.count);cases++;
    PreparePending();commitAllowed=FALSE;
    assert(AtlasSpatial_CommitPending()&&drawCalls==1&&commitCalls==1&&!warpCalls&&!closeCalls);
    assert(sSpatial.active&&sSpatial.status==SPATIAL_CHANGED);cases++;
    PreparePending();commitAllowed=FALSE;commitBreakSource=TRUE;
    assert(AtlasSpatial_CommitPending()&&commitCalls==1&&!warpCalls&&closeCalls==1&&closedUnlock);
    assert(!sSpatial.active&&!drawCalls);cases++;
    PreparePending();
    assert(AtlasSpatial_CommitPending()&&commitCalls==1&&warpCalls==1&&closeCalls==1&&!closedUnlock);
    assert(!sSpatial.active&&sSpatial.status==SPATIAL_READY&&!resetCalls);cases++;
    assert(!AtlasSpatial_CommitPending()&&commitCalls==1&&warpCalls==1);cases++;
    return cases;
}
int main(void)
{
    unsigned pads=NativePadCases(),pairs=PairCases(),rows=SelectorCases(),commits=CommitCases(),pending=PendingCases();
    printf("PASS spatial selector: %u pad/local, %u pair, %u list, %u confirmation, %u deferred commit checks (controlled native mocks)\n",
           pads,pairs,rows,commits,pending);
    return 0;
}
''')
exe = out / "spatial_selector"
subprocess.run([os.environ.get("CC", "cc"), "-std=c99", "-O1", "-Wall", "-Wextra",
                "-Werror", "-fno-pie", "-no-pie", "-fsanitize=address,undefined",
                str(fixture), "-o", str(exe)], check=True)
subprocess.run([str(exe)], check=True)
