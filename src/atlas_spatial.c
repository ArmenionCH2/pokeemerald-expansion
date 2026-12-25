#include "global.h"
#include "atlas_spatial.h"
#include "atlas_spatial_memory.h"
#include "atlas_spatial_wildlife.h"
#include "atlas_actor_runtime.h"
#include "atlas_aquatic.h"
#include "atlas_mount.h"
#include "atlas_roam.h"
#include "atlas_swim.h"
#include "atlas_tiles.h"
#include "atlas_tile_rules.h"
#include "atlas_world.h"
#include "atlas_geo.h" // existing native reload entry, never GEO menu/search
#include "atlas_plan.h"
#include "event_object_movement.h"
#include "fieldmap.h"
#include "field_message_box.h"
#include "main.h"
#include "menu.h"
#include "palette.h"
#include "script.h"
#include "sound.h"
#include "string_util.h"
#include "task.h"
#include "text.h"
#include "window.h"
#include "constants/songs.h"

/* Transient, bounded snapshot. Remembered coordinates identify the
 * Pokémon's recalled tile; the player arrives on a currently verified
 * adjacent pad. The menu's index is never a teleport authorization. */
struct SpatialChoice
{
    s32 companionX,companionY,playerX,playerY;
    u8 strength,visits,index,reserved;
};

static EWRAM_DATA struct AtlasSpatialMenu
{
    struct AtlasActorSpawnKey key;
    struct AtlasActorHandle handle;
    s32 originX,originY;
    struct SpatialChoice rows[ATLAS_SPATIAL_PLACES];
    u8 count,cursor,active,windowId,waitRelease,status;
} sSpatial={0};

_Static_assert(ATLAS_SPATIAL_PLACES==4,"Four local remembered-place lines");
_Static_assert(sizeof(struct SpatialChoice)==20,"Spatial menu row observer layout");
_Static_assert(__builtin_offsetof(struct AtlasSpatialMenu,rows)==32
    && __builtin_offsetof(struct AtlasSpatialMenu,count)==112
    && __builtin_offsetof(struct AtlasSpatialMenu,cursor)==113
    && __builtin_offsetof(struct AtlasSpatialMenu,active)==114
    && __builtin_offsetof(struct AtlasSpatialMenu,windowId)==115,
    "Spatial menu observer ABI");
_Static_assert(sizeof(sSpatial)==120,"Bounded transient spatial menu budget");

/* BG0 tiles 1..240 are separate from the field message window (0x194),
 * map name popup (0x107) and native standard border (0x214). The normal
 * scene, palette and callbacks stay loaded until a confirmed warp. */
static const struct WindowTemplate sWindow =
{
    .bg=0,.tilemapLeft=3,.tilemapTop=4,.width=24,.height=10,
    .paletteNum=15,.baseBlock=1
};
static const u8 sTitle[]=_("Remembered places");
static const u8 sArrow[]=_(">");
static const u8 sTravel[]=_("A: Travel    B: Back");
static const u8 sEmpty[]=_("No nearby safe memories.");
static const u8 sExplore[]=_("Explore nearby with it.");
static const u8 sCancel[]=_("B: Back");
static const u8 sChanged[]=_("Place unavailable. Try again.");
static const u8 sFaint[]=_("Faint");
static const u8 sClear[]=_("Clear");
static const u8 sStrong[]=_("Strong");
static const u8 sColors[]={1,2,3};
static void Task_Spatial(u8 taskId);

bool8 AtlasSpatial_Active(void)
{
    return sSpatial.active && FuncIsActiveTask(Task_Spatial);
}

void AtlasSpatial_Reset(void)
{
    // Native clear already owns any old task/window resources. Never
    // dereference a window ID retained from an earlier field session.
    memset(&sSpatial,0,sizeof(sSpatial));
    sSpatial.windowId=WINDOW_NONE;
}

enum {SPATIAL_READY, SPATIAL_CHANGED, SPATIAL_COMMIT_PENDING};

static bool8 CurrentOrigin(s32 *x,s32 *y)
{
    if (!x || !y || !AtlasWorld_IsActive() || AtlasWorld_InCave()
        || AtlasSwim_Submerged() || AtlasMount_Active() || !gAtlasPlanReady
        || !gSaveBlock1Ptr || (u16)gSaveBlock1Ptr->pos.x>=ATLAS_CHUNK_SIZE
        || (u16)gSaveBlock1Ptr->pos.y>=ATLAS_CHUNK_SIZE
        || !gBackupMapLayout.map || gBackupMapLayout.width!=35 || gBackupMapLayout.height!=34
        || gPlayerAvatar.objectEventId>=OBJECT_EVENTS_COUNT
        || !(gPlayerAvatar.flags&PLAYER_AVATAR_FLAG_ON_FOOT)
        || (gPlayerAvatar.flags&PLAYER_AVATAR_FLAG_FORCED_MOVE))
        return FALSE;
    const struct ObjectEvent *p=&gObjectEvents[gPlayerAvatar.objectEventId];
    if (!p->active || !p->isPlayer || p->frozen || p->singleMovementActive
        || (p->heldMovementActive && !p->heldMovementFinished)
        || gPlayerAvatar.tileTransitionState==T_TILE_TRANSITION
        || p->currentCoords.x!=p->previousCoords.x || p->currentCoords.y!=p->previousCoords.y
        || p->currentCoords.x!=gSaveBlock1Ptr->pos.x+MAP_OFFSET
        || p->currentCoords.y!=gSaveBlock1Ptr->pos.y+MAP_OFFSET)
        return FALSE;
    AtlasWorld_GetPosition(x,y);
    return (u32)*x<ATLAS_WORLD_WIDTH && *y>=-ATLAS_WORLD_HALF_HEIGHT && *y<ATLAS_WORLD_HALF_HEIGHT;
}

static bool8 OwnsSource(void)
{
    s32 x,y;
    return AtlasActor_SpawnKeyValid(&sSpatial.key)
        && sSpatial.key.layer==ATLAS_LAYER_SURFACE
        && gAtlasWorldSeed==sSpatial.key.worldSeed
        && AtlasWorld_Generation()==sSpatial.key.generationVersion
        && AtlasWildlife_SpatialSpecies(sSpatial.key.species)
        && CurrentOrigin(&x,&y)
        && x==sSpatial.originX && y==sSpatial.originY
        && AtlasBehavior_SpatialWilling(sSpatial.handle,&sSpatial.key);
}

/* Coordinate conversion never warms or searches world geography. The
 * matching current native backup map/semantic receipt is mandatory. */
static bool8 LocalPoint(s32 x,s32 y,s16 *gx,s16 *gy)
{
    if ((u32)x>=ATLAS_WORLD_WIDTH || y< -ATLAS_WORLD_HALF_HEIGHT || y>=ATLAS_WORLD_HALF_HEIGHT)
        return FALSE;
    s32 dx=AtlasRoam_Delta(x,sSpatial.originX);
    s32 dy=y-sSpatial.originY;
    s32 lx=gSaveBlock1Ptr->pos.x+MAP_OFFSET+dx;
    s32 ly=gSaveBlock1Ptr->pos.y+MAP_OFFSET+dy;
    if ((u32)lx>=35 || (u32)ly>=34)
        return FALSE;
    *gx=lx;*gy=ly;
    return TRUE;
}

static bool8 Vacant(s16 gx,s16 gy)
{
    for (unsigned i=0;i<OBJECT_EVENTS_COUNT;i++)
    {
        const struct ObjectEvent *a=&gObjectEvents[i];
        if (a->active && ((a->currentCoords.x==gx && a->currentCoords.y==gy)
            || (a->previousCoords.x==gx && a->previousCoords.y==gy)))
            return FALSE;
    }
    return TRUE;
}

static bool8 DryPad(s16 gx,s16 gy,u16 *semantic)
{
    u16 entry;
    if (!AtlasStream_ReadLocalSemantics(gBackupMapLayout.map,gx,gy,&entry,semantic)
        || (*semantic&3)!=ATLAS_DRY || (entry&0xC00)
        || (entry&0xF000)!=PACK_ELEVATION(3)
        || MapGridGetCollisionAt(gx,gy) || MapGridGetElevationAt(gx,gy)!=3
        || AtlasSwim_RequiresStroke(gx,gy)
        || !Vacant(gx,gy))
        return FALSE;
    unsigned role=AtlasRules_Placement(entry);
    return (role==ATLAS_SINGLE || role==ATLAS_CONTOUR)
        && !AtlasTiles_IsCliff(entry&1023);
}

static unsigned DistanceFromOrigin(s32 x,s32 y)
{
    s32 dx=AtlasRoam_Delta(x,sSpatial.originX),dy=y-sSpatial.originY;
    return (dx<0?-dx:dx)+(dy<0?-dy:dy);
}

/* One exact recalled native companion tile and one dry clear adjacent
 * player tile. Their current floor/tier ordinals agree; no invented
 * ceiling, water landing, cliff repair, unloaded coordinate or actor
 * overlap. Wildlife separately checks detached ownership and capacity. */
static bool8 SafePair(s32 cx,s32 cy,s32 px,s32 py)
{
    s32 dx=AtlasRoam_Delta(px,cx),dy=py-cy;
    if ((dx<0?-dx:dx)+(dy<0?-dy:dy)!=1 || DistanceFromOrigin(cx,cy)<3)
        return FALSE;
    s16 gx,gy,pgx,pgy;u16 a,b;
    return LocalPoint(cx,cy,&gx,&gy) && LocalPoint(px,py,&pgx,&pgy)
        && DryPad(gx,gy,&a) && DryPad(pgx,pgy,&b)
        && !((a^b)&0xFF70)
        && AtlasField_SurfaceLayer(sSpatial.key.species,gx,gy,ATLAS_LAYER_SURFACE)
        && AtlasWildlife_SpatialCanRelocate(sSpatial.handle,&sSpatial.key,px,py,cx,cy);
}

static bool8 FindPair(const struct AtlasSpatialPlace *place,unsigned index,struct SpatialChoice *row)
{
    static const s8 dx[]={0,0,-1,1},dy[]={1,-1,0,0};
    if (DistanceFromOrigin(place->x,place->y)<3)
        return FALSE;
    for (unsigned i=0;i<4;i++)
    {
        s32 px=AtlasRoam_X(place->x+dx[i]),py=place->y+dy[i];
        if (!SafePair(place->x,place->y,px,py)) continue;
        *row=(struct SpatialChoice){place->x,place->y,px,py,place->strength,place->visits,index,0};
        return TRUE;
    }
    return FALSE;
}

static void Populate(void)
{
    sSpatial.count=0;
    memset(sSpatial.rows,0,sizeof(sSpatial.rows));
    const struct AtlasSpatialMemory *memory=AtlasWildlife_SpatialMemory();
    if (!memory) return;
    for (unsigned i=0;i<ATLAS_SPATIAL_PLACES;i++)
    {
        struct AtlasSpatialPlace place;
        if (!AtlasSpatialMemory_Get(memory,&sSpatial.key,i,&place))
            continue;
        struct SpatialChoice row;
        if (FindPair(&place,i,&row))
            sSpatial.rows[sSpatial.count++]=row;
    }
    // Stable nearest-first ordering; ties preserve memory slots.
    for (unsigned i=1;i<sSpatial.count;i++)
    {
        struct SpatialChoice row=sSpatial.rows[i];
        unsigned d=DistanceFromOrigin(row.companionX,row.companionY),j=i;
        while (j && DistanceFromOrigin(sSpatial.rows[j-1].companionX,sSpatial.rows[j-1].companionY)>d)
        {
            sSpatial.rows[j]=sSpatial.rows[j-1];
            --j;
        }
        sSpatial.rows[j]=row;
    }
    if (sSpatial.cursor>=sSpatial.count) sSpatial.cursor=0;
}

static void Print(u8 x,u8 y,const u8 *text)
{
    AddTextPrinterParameterized3(sSpatial.windowId,FONT_SMALL,x,y,sColors,TEXT_SKIP_DRAW,text);
}

static void Draw(void)
{
    FillWindowPixelBuffer(sSpatial.windowId,PIXEL_FILL(1));
    Print(3,0,sTitle);
    for (unsigned i=0;i<sSpatial.count;i++)
    {
        const struct SpatialChoice *row=&sSpatial.rows[i];
        s32 dx=AtlasRoam_Delta(row->companionX,sSpatial.originX),dy=row->companionY-sSpatial.originY;
        u8 line[32];
        u8 *end=ConvertUIntToDecimalStringN(line,DistanceFromOrigin(row->companionX,row->companionY),STR_CONV_MODE_LEFT_ALIGN,2);
        end=StringCopy(end,COMPOUND_STRING(" steps "));
        if (dy) end=StringCopy(end,dy<0?COMPOUND_STRING("N"):COMPOUND_STRING("S"));
        if (dx) StringCopy(end,dx<0?COMPOUND_STRING("W"):COMPOUND_STRING("E"));
        if (i==sSpatial.cursor) Print(3,13+12*i,sArrow);
        Print(15,13+12*i,line);
        Print(132,13+12*i,row->strength>=10?sStrong:row->strength>=5?sClear:sFaint);
    }
    if (!sSpatial.count)
    {
        Print(3,24,sEmpty);
        Print(3,38,sExplore);
    }
    Print(3,65,sSpatial.status==SPATIAL_CHANGED?sChanged:sSpatial.count?sTravel:sCancel);
    PutWindowTilemap(sSpatial.windowId);
    CopyWindowToVram(sSpatial.windowId,COPYWIN_FULL);
}

static void Close(u8 taskId,bool8 unlock)
{
    ClearStdWindowAndFrameToTransparent(sSpatial.windowId,TRUE);
    RemoveWindow(sSpatial.windowId);
    sSpatial.active=FALSE;
    sSpatial.status=SPATIAL_READY;
    sSpatial.windowId=WINDOW_NONE;
    DestroyTask(taskId);
    if (unlock) UnlockPlayerFieldControls();
}

static bool8 Confirm(const struct SpatialChoice *row)
{
    struct AtlasSpatialPlace place;
    const struct AtlasSpatialMemory *memory=AtlasWildlife_SpatialMemory();
    // Rotate/replace/forget between menu population and confirmation must
    // never substitute a different remembered destination.
    return OwnsSource() && memory
        && AtlasSpatialMemory_Get(memory,&sSpatial.key,row->index,&place)
        && place.x==row->companionX && place.y==row->companionY
        && SafePair(row->companionX,row->companionY,row->playerX,row->playerY)
        && AtlasWildlife_SpatialRelocate(sSpatial.handle,&sSpatial.key,row->playerX,row->playerY,
                                        row->companionX,row->companionY);
}

static void Task_Spatial(u8 taskId)
{
    if (sSpatial.status==SPATIAL_COMMIT_PENDING)return;
    if (!gTasks[taskId].data[0])
    {
        gTasks[taskId].data[0]=1;
        SetStandardWindowBorderStyle(sSpatial.windowId,FALSE);
        Draw();
    }
    if (!OwnsSource())
    {
        PlaySE(SE_FAILURE);
        Close(taskId,TRUE);
        return;
    }
    if (JOY_NEW(B_BUTTON))
    {
        PlaySE(SE_SELECT);
        Close(taskId,TRUE);
        return;
    }
    // Opening through R+A must never also confirm the first destination.
    if (sSpatial.waitRelease)
    {
        if (!(gMain.heldKeys&(A_BUTTON|R_BUTTON)))sSpatial.waitRelease=FALSE;
        return;
    }
    if (sSpatial.count && (JOY_REPEAT(DPAD_UP) || JOY_REPEAT(DPAD_DOWN)))
    {
        if (JOY_REPEAT(DPAD_UP))
            sSpatial.cursor=sSpatial.cursor?sSpatial.cursor-1:sSpatial.count-1;
        else
            sSpatial.cursor=(sSpatial.cursor+1)%sSpatial.count;
        sSpatial.status=SPATIAL_READY;
        PlaySE(SE_SELECT);
        Draw();
        return;
    }
    if (!JOY_NEW(A_BUTTON))return;
    if (!sSpatial.count)
    {
        PlaySE(SE_FAILURE);
        return;
    }
    // RunTasks executes before the old scene's AnimateSprites and
    // CameraUpdate. Changing map ownership here would mix old-map native
    // coordinates with new world coordinates for the rest of this tick.
    // Queue the exact selected row; the next CB1 owns the entire commit.
    sSpatial.status=SPATIAL_COMMIT_PENDING;
}

bool8 AtlasSpatial_CommitPending(void)
{
    if (sSpatial.status!=SPATIAL_COMMIT_PENDING)return FALSE;
    u8 taskId=FindTaskIdByFunc(Task_Spatial);
    if (!sSpatial.active || taskId>=NUM_TASKS)
    {
        AtlasSpatial_Reset(); // stale session, no resource/lock ownership
        return FALSE;
    }
    if (!OwnsSource())
    {
        PlaySE(SE_FAILURE);
        Close(taskId,TRUE);
        return TRUE;
    }
    if (sSpatial.cursor>=sSpatial.count || sSpatial.cursor>=ATLAS_SPATIAL_PLACES)
    {
        sSpatial.status=SPATIAL_CHANGED;
        Populate();
        Draw();
        return TRUE;
    }
    struct SpatialChoice row=sSpatial.rows[sSpatial.cursor];
    if (!Confirm(&row))
    {
        PlaySE(SE_FAILURE);
        if (!OwnsSource())
            Close(taskId,TRUE);
        else
        {
            sSpatial.status=SPATIAL_CHANGED;
            Populate();
            Draw();
        }
        return TRUE;
    }
    PlaySE(SE_SELECT);
    sSpatial.status=SPATIAL_READY;
    Close(taskId,FALSE); // warp owns the field lock and native reload
    AtlasWorld_Teleport(row.playerX,row.playerY);
    return TRUE;
}

bool8 AtlasSpatial_Begin(struct AtlasActorHandle handle,const struct AtlasActorSpawnKey *key)
{
    s32 x,y;
    if (AtlasSpatial_Active() || !AtlasActor_SpawnKeyValid(key) || key->layer!=ATLAS_LAYER_SURFACE
        || key->worldSeed!=gAtlasWorldSeed || key->generationVersion!=AtlasWorld_Generation()
        || !AtlasWildlife_SpatialSpecies(key->species)
        || ArePlayerFieldControlsLocked() || !IsFieldMessageBoxHidden()
        || GetStartMenuWindowId()!=WINDOW_NONE || gPaletteFade.active
        || !CurrentOrigin(&x,&y) || !AtlasBehavior_SpatialWilling(handle,key))
        return FALSE;
    // CreateTask's exhausted return value is ambiguous (0); preflight a
    // real free task, and check its callback before exposing the menu.
    bool8 slotAvailable=FALSE;
    for (unsigned i=0;i<NUM_TASKS;i++)slotAvailable|=!gTasks[i].isActive;
    if (!slotAvailable)return FALSE;

    memset(&sSpatial,0,sizeof(sSpatial));
    sSpatial.key=*key;sSpatial.handle=handle;
    sSpatial.originX=x;sSpatial.originY=y;
    Populate();
    u32 id=AddWindow(&sWindow);
    if (id==WINDOW_NONE)return FALSE;
    sSpatial.windowId=id;
    u8 task=CreateTask(Task_Spatial,80);
    if (task>=NUM_TASKS || !gTasks[task].isActive || gTasks[task].func!=Task_Spatial)
    {
        RemoveWindow(id);
        sSpatial.windowId=WINDOW_NONE;
        return FALSE;
    }
    sSpatial.active=TRUE;
    sSpatial.waitRelease=TRUE;
    LockPlayerFieldControls();
    return TRUE;
}
