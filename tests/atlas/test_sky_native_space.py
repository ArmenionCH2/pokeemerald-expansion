"""Execute the exact native sky-space gate with controlled native dependencies."""
from pathlib import Path
import os
import subprocess

root = Path(__file__).resolve().parents[2]
source = (root / "src/event_object_movement.c").read_text()
start = source.index("bool8 AtlasSkyNativeStepClear(")
brace = source.index("{", start)
depth = 1
end = brace + 1
while depth:
    depth += (source[end] == "{") - (source[end] == "}")
    end += 1
function = source[start:end]
out = root / "build/atlas-tests"
out.mkdir(parents=True, exist_ok=True)
fixture = out / "sky_native_space.c"
fixture.write_text(r'''
#include <assert.h>
#include <stdint.h>
#include <stddef.h>
#include <string.h>
#include <stdio.h>
typedef uint8_t bool8;
typedef int16_t s16;
#define TRUE 1
#define FALSE 0
#define OBJECT_EVENTS_COUNT 16
enum Direction {DIR_NONE, DIR_SOUTH, DIR_NORTH, DIR_WEST, DIR_EAST, DIR_NORTHWEST};
enum Connection {CONNECTION_INVALID=-1, CONNECTION_NONE, CONNECTION_EAST};
struct Coords {s16 x,y;};
struct ObjectEvent
{
    bool8 active,isPlayer,trackedByCamera,otherLayer;
    unsigned directionOverwrite,currentElevation;
    struct Coords currentCoords,previousCoords;
};
static struct ObjectEvent gObjectEvents[OBJECT_EVENTS_COUNT];
static struct {unsigned objectEventId;} gPlayerAvatar;
static bool8 sky,world,cave,wet,outOfRange,camera,directional,wrongElevation;
static enum Connection border;
static bool8 AtlasMount_Sky(void) {return sky;}
static bool8 AtlasWorld_IsActive(void) {return world;}
static bool8 AtlasWorld_InCave(void) {return cave;}
static bool8 AtlasSwim_Submerged(void) {return wet;}
static void MoveCoords(enum Direction dir,s16 *x,s16 *y)
{
    assert(dir>=DIR_SOUTH && dir<=DIR_EAST);
    if(dir==DIR_SOUTH) ++*y;
    if(dir==DIR_NORTH) --*y;
    if(dir==DIR_WEST) --*x;
    if(dir==DIR_EAST) ++*x;
}
static bool8 IsCoordOutsideObjectEventMovementRange(struct ObjectEvent *p,s16 x,s16 y)
{(void)p;(void)x;(void)y;return outOfRange;}
static enum Connection GetMapBorderIdAt(s16 x,s16 y)
{(void)x;(void)y;return border;}
static bool8 CanCameraMoveInDirection(enum Direction dir)
{(void)dir;return camera;}
static bool8 IsMetatileDirectionallyImpassable(struct ObjectEvent *p,s16 x,s16 y,enum Direction dir)
{(void)p;(void)x;(void)y;(void)dir;return directional;}
static bool8 IsElevationMismatchAt(unsigned floor,s16 x,s16 y)
{(void)floor;(void)x;(void)y;return wrongElevation;}
static bool8 AtlasBehavior_IsOtherLayer(struct ObjectEvent *p)
{return p->otherLayer;}
// Deliberately omit raw walk collision, ordinary encounter/collision,
// ledge and warp APIs; the sky-space gate cannot call them at all.
''' + function + r'''
static struct ObjectEvent *Reset(void)
{
    memset(gObjectEvents,0,sizeof gObjectEvents);
    gPlayerAvatar.objectEventId=0;
    sky=world=camera=TRUE;
    cave=wet=outOfRange=directional=wrongElevation=FALSE;
    border=CONNECTION_NONE;
    struct ObjectEvent *p=&gObjectEvents[0];
    p->active=p->isPlayer=p->trackedByCamera=TRUE;
    p->currentCoords=(struct Coords){10,10};
    p->previousCoords=p->currentCoords;
    p->currentElevation=3;
    p->directionOverwrite=DIR_NORTHWEST;
    return p;
}
static unsigned GateCases(void)
{
    unsigned cases=0;
    for(unsigned dir=DIR_SOUTH;dir<=DIR_EAST;dir++)
    {
        for(unsigned mask=0;mask<1024;mask++)
        {
            struct ObjectEvent *p=Reset();
            sky=!(mask&1);world=!(mask&2);cave=!!(mask&4);wet=!!(mask&8);
            p->active=!(mask&16);p->isPlayer=!(mask&32);outOfRange=!!(mask&64);
            border=(mask&128)?CONNECTION_INVALID:CONNECTION_EAST;
            camera=!(mask&256);directional=!!(mask&512);
            s16 x=p->currentCoords.x,y=p->currentCoords.y;
            MoveCoords(dir,&x,&y);
            assert(AtlasSkyNativeStepClear(p,x,y,dir)==(mask==0));
            assert(p->directionOverwrite==(mask?DIR_NORTHWEST:DIR_NONE));
            cases++;
        }
        struct ObjectEvent *p=Reset();
        s16 x=p->currentCoords.x,y=p->currentCoords.y;
        MoveCoords(dir,&x,&y);
        wrongElevation=TRUE;assert(!AtlasSkyNativeStepClear(p,x,y,dir));cases++;
        wrongElevation=FALSE;
        gPlayerAvatar.objectEventId=OBJECT_EVENTS_COUNT;assert(!AtlasSkyNativeStepClear(p,x,y,dir));cases++;
        gPlayerAvatar.objectEventId=1;assert(!AtlasSkyNativeStepClear(p,x,y,dir));cases++;
        gPlayerAvatar.objectEventId=0;
        assert(!AtlasSkyNativeStepClear(NULL,x,y,dir));cases++;
        assert(!AtlasSkyNativeStepClear(p,x+1,y,dir));cases++;
        assert(!AtlasSkyNativeStepClear(p,x,y,DIR_NONE));cases++;
        assert(!AtlasSkyNativeStepClear(p,x,y,DIR_NORTHWEST));cases++;
        p->trackedByCamera=FALSE;camera=FALSE;
        assert(AtlasSkyNativeStepClear(p,x,y,dir));cases++;
    }
    return cases;
}
static unsigned OccupancyCases(void)
{
    unsigned cases=0;
    for(unsigned dir=DIR_SOUTH;dir<=DIR_EAST;dir++)
    for(unsigned i=1;i<OBJECT_EVENTS_COUNT;i++)
    for(unsigned flags=0;flags<16;flags++)
    {
        struct ObjectEvent *p=Reset(),*other=&gObjectEvents[i];
        s16 x=p->currentCoords.x,y=p->currentCoords.y;MoveCoords(dir,&x,&y);
        other->active=!!(flags&1);other->otherLayer=!!(flags&2);
        other->currentCoords=(flags&4)?(struct Coords){x,y}:(struct Coords){15,15};
        other->previousCoords=(flags&8)?(struct Coords){x,y}:(struct Coords){15,15};
        bool8 expected=!(other->active && !other->otherLayer && (flags&12));
        assert(AtlasSkyNativeStepClear(p,x,y,dir)==expected);
        assert(p->directionOverwrite==(expected?DIR_NONE:DIR_NORTHWEST));
        cases++;
    }
    return cases;
}
int main(void)
{
    printf("PASS native sky-space gates: %u; actor occupancy: %u (controlled native mocks)\n",
           GateCases(),OccupancyCases());
    return 0;
}
''')
exe = out / "sky_native_space"
subprocess.run([os.environ.get("CC", "cc"), "-std=c99", "-O1", "-Wall", "-Wextra",
                "-Werror", "-fno-pie", "-no-pie", "-fsanitize=address,undefined",
                str(fixture), "-o", str(exe)], check=True)
subprocess.run([str(exe)], check=True)
