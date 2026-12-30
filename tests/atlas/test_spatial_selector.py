"""Execute spatial selector/confirmation source with controlled native receipts."""
from pathlib import Path
import os
import subprocess
root = Path(__file__).resolve().parents[2]
source = (root / "src/atlas_spatial.c").read_text()


def extract(signature, source=source):
    start = source.index(signature)
    brace = source.index("{", start)
    depth = 1
    end = brace + 1
    while depth:
        depth += (source[end] == "{") - (source[end] == "}")
        end += 1
    return source[start:end]


nav_source = (root / "src/atlas_map_nav.c").read_text()
functions = "\n".join(extract(signature, nav_source) for signature in (
    "static u32 Abs(", "u32 AtlasMapNav_LinearDistance(")) + "\n" + "\n".join(extract(signature) for signature in (
    "static bool8 LocalPoint(", "static bool8 Vacant(",
    "static bool8 DryPad(", "static unsigned DistanceFromOrigin(",
    "static bool8 SafePair(", "static bool8 RememberedPin(", "static bool8 FindPair(",
    "static void Populate(", "static void AreaBounds(", "static void BuildView(", "static s32 PixelOffset(",
    "static bool8 Project(", "static void MapRect(", "static void AreaEdge(", "static void PaintAreas(", "static void PaintCell(",
    "static void PaintFootprint(", "static void Pin(", "static bool8 GuidePadMatches(", "static void FormatPinLine(", "static bool8 Confirm(",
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
typedef uint64_t u64;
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
#define ATLAS_SPATIAL_MIN_DESTINATION_STRENGTH 2
#define ATLAS_SPATIAL_FOOTPRINT_MIN_SELECT 2
#define ATLAS_SPATIAL_FOOTPRINT_CELLS 48
enum {ATLAS_AREA_LOCAL,ATLAS_AREA_NEIGHBORHOOD,ATLAS_AREA_REGION,ATLAS_AREA_TIERS};
#define ATLAS_AREA_SLOTS 6
#define ATLAS_MEMORY_MAP_GREEN 2
#define ATLAS_MEMORY_MAP_GRAY_INDEX 13
#define VIEW_LEFT 4
#define VIEW_TOP 14
#define VIEW_WIDTH 200
#define VIEW_HEIGHT 72
#define VIEW_X (VIEW_LEFT+VIEW_WIDTH/2)
#define VIEW_Y (VIEW_TOP+VIEW_HEIGHT/2)
#define ATLAS_MEMORY_MAP_BLACK 1
#define ATLAS_MEMORY_MAP_TEXT 2
#define ATLAS_MEMORY_MAP_PIN 15
#define PIXEL_FILL(color) ((color)|((color)<<4))
enum {ATLAS_FOOTPRINT_PHASE_BLACK,ATLAS_FOOTPRINT_PHASE_GRAY,ATLAS_FOOTPRINT_PHASE_DIM,
      ATLAS_FOOTPRINT_PHASE_FADED,ATLAS_FOOTPRINT_PHASE_FULL};
#define OBJECT_EVENTS_COUNT 16
#define MAP_OFFSET 7
#define PACK_ELEVATION(x) ((x)<<12)
#define GRID_SIZE (35*34)
enum { ATLAS_UNASSIGNED, ATLAS_SINGLE, ATLAS_CONTOUR, ATLAS_CROWN };
struct AtlasActorSpawnKey {u16 species;};
struct AtlasActorHandle {u32 generation;u16 slot;};
struct AtlasSpatialPlace {s32 x,y;u8 strength,visits;};
struct AtlasSpatialMemory {struct AtlasSpatialPlace rows[4];bool8 valid[4];};
struct AtlasSpatialFootprintCell {s32 x,y;u8 terrain,strength,visits,age;};
struct AtlasSpatialArea {s32 x,y;u16 side;u8 strength,visits;};
struct AtlasSpatialFootprint
{
    struct AtlasSpatialArea areas[3][6];
    struct AtlasSpatialFootprintCell cells[ATLAS_SPATIAL_FOOTPRINT_CELLS];
    bool8 valid[ATLAS_SPATIAL_FOOTPRINT_CELLS];
};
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
    u8 count,cursor,active,windowId,waitRelease,status,zoom,paletteLoaded;
} sSpatial;
#define ATLAS_DISCOVERY_SURFACE 0
#define ATLAS_PIN_NONE 255
#define STR_CONV_MODE_LEFT_ALIGN 0
#define COMPOUND_STRING(s) ((const u8*)(s))
struct AtlasMapPin {s32 x,y,caveX,caveY;u8 layer;};
struct AtlasSaveState {u8 destination;struct AtlasMapPin pins[3];bool8 valid[3];};
static struct {struct AtlasSaveState atlas;} save3,*gSaveBlock3Ptr=&save3;
static u8 AtlasMapNav_Selected(const struct AtlasSaveState *state)
{return state->destination;}
static bool8 AtlasMapNav_Get(const struct AtlasSaveState *state,u8 i,struct AtlasMapPin *out)
{if(i>=3||!state->valid[i])return FALSE;*out=state->pins[i];return TRUE;}
static const u8 sStrong[]="Strong",sClear[]="Clear",sFaint[]="Fading";
static u8 *StringCopy(u8 *dst,const u8 *src)
{while(*src)*dst++=*src++;*dst=0;return dst;}
static u8 *ConvertUIntToDecimalStringN(u8 *dst,u32 value,u8 mode,u8 digits)
{(void)mode;(void)digits;return dst+sprintf((char*)dst,"%u",value);}
static struct SpatialMapView
{
    s32 centerX,centerY;
    u32 stride;
    u8 pixels,zoom,reserved[2];
} sSpatialView;
static u8 pixels[120][208];
static unsigned paintCalls;
static void FillWindowPixelRect(u8 windowId,u8 color,s32 x,s32 y,s32 width,s32 height)
{
    (void)windowId;
    assert(x>=VIEW_LEFT&&y>=VIEW_TOP&&width>0&&height>0
        && x+width<=VIEW_LEFT+VIEW_WIDTH&&y+height<=VIEW_TOP+VIEW_HEIGHT);
    assert((color&15)==(color>>4));
    for(s32 j=y;j<y+height;j++)for(s32 i=x;i<x+width;i++)pixels[j][i]=color&15;
    paintCalls++;
}
static unsigned AtlasSpatialFootprint_Phase(unsigned strength)
{return strength>15?0:strength>=4?4:strength;}
static u8 AtlasMemoryMap_ColorStrength(u8 terrain,u8 strength,bool8 alternate)
{
    if(terrain<2||terrain>6||!strength||strength>15)return 1;
    if(strength>=4)return 3+terrain-2;
    if(strength==3||(strength==2&&!alternate))return 8+terrain-2;
    return 13;
}
struct Coords {s16 x,y;};
struct ObjectEvent {bool8 active;struct Coords currentCoords,previousCoords;};
static struct ObjectEvent gObjectEvents[OBJECT_EVENTS_COUNT];
static struct {struct Coords pos;} save,*gSaveBlock1Ptr=&save;
static u16 entries[GRID_SIZE],semantics[GRID_SIZE];
static bool8 ready[GRID_SIZE],nativeCollision[GRID_SIZE],stroke[GRID_SIZE];
static u8 elevation[GRID_SIZE];
static struct {const u16 *map;} gBackupMapLayout={entries};
static struct AtlasSpatialMemory memory;
static struct AtlasSpatialFootprint footprint;
static bool8 sourceValid,memoryExists,footprintExists,speciesValid,canRelocate,commitAllowed,commitBreakSource;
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
static const struct AtlasSpatialFootprint *AtlasWildlife_SpatialFootprint(void)
{return footprintExists?&footprint:NULL;}
static bool8 AtlasSpatialFootprint_Get(const struct AtlasSpatialFootprint *f,
    const struct AtlasActorSpawnKey *key,unsigned index,struct AtlasSpatialFootprintCell *out)
{
    assert(f==&footprint&&key==&sSpatial.key&&index<ATLAS_SPATIAL_FOOTPRINT_CELLS);
    if(!f->valid[index]||!f->cells[index].strength)return FALSE;
    *out=f->cells[index];return TRUE;
}
static bool8 AtlasSpatialFootprint_GetArea(const struct AtlasSpatialFootprint *f,
    const struct AtlasActorSpawnKey *key,unsigned tier,unsigned i,struct AtlasSpatialArea *out)
{
    assert(f==&footprint && key==&sSpatial.key && tier<3 && i<6);
    *out=f->areas[tier][i];return out->strength>0;
}
static bool8 AtlasSpatialFootprint_Find(const struct AtlasSpatialFootprint *f,
    const struct AtlasActorSpawnKey *key,s32 x,s32 y,struct AtlasSpatialFootprintCell *out)
{
    for(unsigned i=0;i<ATLAS_SPATIAL_FOOTPRINT_CELLS;i++)
    {
        struct AtlasSpatialFootprintCell cell;
        if(AtlasSpatialFootprint_Get(f,key,i,&cell)&&cell.x==x&&cell.y==y){*out=cell;return TRUE;}
    }
    return FALSE;
}
static void Remember(unsigned index,s32 x,s32 y,u8 terrain,u8 strength)
{
    footprint.valid[index]=TRUE;
    footprint.cells[index]=(struct AtlasSpatialFootprintCell){x,y,terrain,strength,1,0};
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
    memset(&footprint,0,sizeof footprint);memset(&sSpatialView,0,sizeof sSpatialView);
    memset(pixels,1,sizeof pixels);paintCalls=0;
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
    sourceValid=memoryExists=footprintExists=speciesValid=canRelocate=commitAllowed=TRUE;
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
        Remember(0,p.x,p.y,2,4);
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
        for(unsigned i=0;i<4;i++)
        {
            memory.valid[i]=!!(mask&(1u<<i));
            Remember(i,p[i].x,p[i].y,2,4);
        }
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
static unsigned GuideFooterCases(void)
{
    unsigned cases=0;u8 line[40];
    for(unsigned slot=0;slot<4;slot++)for(unsigned layer=0;layer<4;layer++)
    for(unsigned offset=0;offset<4;offset++)for(unsigned valid=0;valid<2;valid++)
    {
        Reset();memset(&save3,0,sizeof save3);gSaveBlock3Ptr=&save3;
        struct SpatialChoice row={105,200,105,201,4,1,0,0};
        sSpatial.cursor=1;sSpatial.count=2;
        save3.atlas.destination=slot==3?ATLAS_PIN_NONE:slot;
        if(slot<3){
            save3.atlas.valid[slot]=valid;
            save3.atlas.pins[slot]=(struct AtlasMapPin){105+(offset==2),201+(offset==1)-(offset==3),0,0,layer};
        }
        struct AtlasSaveState before=save3.atlas;
        assert(GuidePadMatches(&row)==(slot<3&&layer==ATLAS_DISCOVERY_SURFACE&&offset==0&&valid));
        FormatPinLine(line,&row);assert(!strcmp((char*)line,"Pin 2/2  5 tiles  Clear"));
        assert(!memcmp(&before,&save3.atlas,sizeof before));
        assert(!commitCalls);cases++;
    }
    Reset();struct SpatialChoice row={0,200,0,201,10,1,0,0};
    sSpatial.originX=ATLAS_WORLD_WIDTH-3;sSpatial.originY=200;sSpatial.cursor=0;sSpatial.count=1;
    FormatPinLine(line,&row);assert(!strcmp((char*)line,"Pin 1/1  3 tiles  Strong"));
    row.strength=2;FormatPinLine(line,&row);assert(!strcmp((char*)line,"Pin 1/1  3 tiles  Fading"));
    assert(!GuidePadMatches(NULL));gSaveBlock3Ptr=NULL;assert(!GuidePadMatches(&row));gSaveBlock3Ptr=&save3;
    return cases+4;
}
static unsigned CommitCases(void)
{
    unsigned cases=0;
    for(unsigned mask=0;mask<1024;mask++)
    {
        Reset();
        struct SpatialChoice row={105,200,105,201,7,2,1,0};
        sourceValid=!(mask&1);memoryExists=!(mask&2);
        memory.valid[1]=!(mask&4);
        memory.rows[1]=(struct AtlasSpatialPlace){(mask&8)?106:105,200,(mask&128)?1:7,2};
        Remember(0,105,200,2,(mask&256)?1:4);
        footprintExists=!(mask&512);
        if(mask&16)ready[Offset(22,18)]=FALSE;
        canRelocate=!(mask&32);commitAllowed=!(mask&64);
        assert(Confirm(&row)==(mask==0));
        assert(commitCalls==((mask&~64u)?0:1));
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
    memory.valid[1]=TRUE;Remember(0,105,200,2,4);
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
static unsigned FadingPinCases(void)
{
    unsigned cases=0;
    for(unsigned a=0;a<=15;a++)for(unsigned b=0;b<=15;b++)
    {
        Reset();
        memory.rows[0]=(struct AtlasSpatialPlace){105,200,a,1};
        memory.valid[0]=TRUE;Remember(0,105,200,2,b);
        Populate();
        assert(sSpatial.count==(a>=2&&b>=2));
        assert(!commitCalls);
        cases++;
    }
    return cases;
}
static unsigned MapRenderCases(void)
{
    unsigned cases=0;
    for(unsigned zoom=2;zoom<=2;zoom++)
    for(unsigned strength=0;strength<=15;strength++)
    for(unsigned terrain=2;terrain<=6;terrain++)
    {
        Reset();sSpatial.zoom=zoom;
        // Two genuine exact remembered cells separated by an unobserved
        // patch. No procedural sampler is available to this fixture.
        Remember(0,100,200,terrain,strength);
        Remember(1,104,200,5,4);
        BuildView(&footprint,100,200);
        PaintFootprint(&footprint);
        s32 px,py,qx,qy,unknownX,unknownY;
        assert(Project(100,200,&px,&py)&&Project(104,200,&qx,&qy));
        assert(Project(102,200,&unknownX,&unknownY));
        assert(pixels[unknownY][unknownX]==1&&pixels[qy][qx]==6);
        unsigned size=sSpatialView.pixels;
        u8 primary=AtlasMemoryMap_ColorStrength(terrain,strength,FALSE);
        unsigned observed=0,dim=0;
        for(s32 j=py-(s32)size/2;j<py-(s32)size/2+(s32)size;j++)
            for(s32 i=px-(s32)size/2;i<px-(s32)size/2+(s32)size;i++)
            {
                if(pixels[j][i]==primary)observed++;
                else if(strength==2&&pixels[j][i]==13)dim++;
                else assert(0);
            }
        assert(observed+dim==size*size);
        if(strength==2)assert(dim>0&&observed>0);
        // Exactly the authorized squares may contain terrain pixels.
        for(unsigned y=0;y<120;y++)for(unsigned x=0;x<208;x++)
        {
            bool8 first=(s32)x>=px-(s32)size/2&&(s32)x<px-(s32)size/2+(s32)size
                &&(s32)y>=py-(s32)size/2&&(s32)y<py-(s32)size/2+(s32)size;
            bool8 second=(s32)x>=qx-(s32)size/2&&(s32)x<qx-(s32)size/2+(s32)size
                &&(s32)y>=qy-(s32)size/2&&(s32)y<qy-(s32)size/2+(s32)size;
            if(!first&&!second)assert(pixels[y][x]==1);
        }
        cases++;
    }
    Reset();sSpatial.originX=1;sSpatial.zoom=2;
    Remember(0,ATLAS_WORLD_WIDTH-1,200,2,4);Remember(1,4,200,3,4);
    BuildView(&footprint,1,200);PaintFootprint(&footprint);
    s32 ax,ay,bx,by;
    assert(Project(ATLAS_WORLD_WIDTH-1,200,&ax,&ay)&&Project(4,200,&bx,&by));
    assert(bx>ax&&bx-ax==5*sSpatialView.pixels&&ay==by);cases++;
    // Independently enumerate which pixels may light: area borders only.
    for(unsigned z=0;z<3;z++)
    for(unsigned st=0;st<=15;st++)
    for(unsigned edge=0;edge<4;edge++)
    {
        Reset();sSpatial.zoom=z;
        unsigned tier=2-z,side=16u<<(tier*3);
        s32 startX=edge&1?(ATLAS_WORLD_WIDTH-1)&-(int)side:0;
        s32 startY=edge&2?(-ATLAS_WORLD_HALF_HEIGHT)&-(int)side:0;
        s32 x=startX+2,y=(startY < -ATLAS_WORLD_HALF_HEIGHT?-ATLAS_WORLD_HALF_HEIGHT:startY)+2;
        struct AtlasSpatialArea a={startX,startY,side,st,1};
        footprint.areas[tier][1]=a;
        footprint.areas[(tier+1)%3][0]=(struct AtlasSpatialArea){0,0,16,12,2};
        BuildView(&footprint,x,y);PaintAreas(&footprint);
        assert(z==0?(sSpatialView.stride>=32&&sSpatialView.pixels==1):
               z==1?(sSpatialView.stride==4&&sSpatialView.pixels==1):
                     (sSpatialView.stride==1&&sSpatialView.pixels==4));
        s32 x0,y0,x1,y1;
        s32 lastX=startX+side-1,firstY=startY < -ATLAS_WORLD_HALF_HEIGHT?-ATLAS_WORLD_HALF_HEIGHT:startY;
        if(lastX>=ATLAS_WORLD_WIDTH)lastX=ATLAS_WORLD_WIDTH-1;
        (void)Project(startX,firstY,&x0,&y0);(void)Project(lastX,startY+side-1,&x1,&y1);
        unsigned visible=0;
        for(s32 j=VIEW_TOP;j<VIEW_TOP+VIEW_HEIGHT;j++)for(s32 i=VIEW_LEFT;i<VIEW_LEFT+VIEW_WIDTH;i++)
        {
            bool8 border=st&&j>=y0&&j<=y1&&i>=x0&&i<=x1&&(j==y0||j==y1||i==x0||i==x1);
            unsigned expected=border?AtlasMemoryMap_ColorStrength(2,st,((i^j)&1)):1;
            assert(pixels[j][i]==expected);visible+=border;
        }
        if(st)assert(visible);
        // Only exact observations, not these area receipts, can enable a teleport pin.
        Populate();assert(!sSpatial.count);
        cases++;
    }
    Reset();sSpatial.zoom=0;footprint.areas[2][0]=(struct AtlasSpatialArea){0,0,1024,4,1};
    footprint.areas[2][1]=(struct AtlasSpatialArea){ATLAS_WORLD_WIDTH & -1024,0,1024,4,1};
    BuildView(&footprint,1,200);assert(sSpatialView.stride>=32&&sSpatialView.stride<64);
    assert(Project(1,200,&ax,&ay));Pin(1,200,TRUE);assert(pixels[ay][ax]==2);cases++;
    Reset();BuildView(NULL,100,200);PaintFootprint(NULL);PaintAreas(NULL);assert(!paintCalls);cases++;
    return cases;
}
int main(void)
{
    printf("PASS exact selected surface Guide footer and geometric player pad distances: %u cases\n",GuideFooterCases());
    unsigned pads=NativePadCases(),pairs=PairCases(),rows=SelectorCases(),commits=CommitCases(),pending=PendingCases();
    unsigned fading=FadingPinCases(),map=MapRenderCases();
    printf("PASS spatial selector: %u pad/local, %u pair, %u list, %u confirmation, %u deferred commit, %u fading pin, %u map render checks (controlled native mocks)\n",
           pads,pairs,rows,commits,pending,fading,map);
    return 0;
}
''')
exe = out / "spatial_selector"
subprocess.run([os.environ.get("CC", "cc"), "-std=c99", "-O1", "-Wall", "-Wextra",
                "-Werror", "-fno-pie", "-no-pie", "-fsanitize=address,undefined",
                str(fixture), "-o", str(exe)], check=True)
subprocess.run([str(exe)], check=True)
