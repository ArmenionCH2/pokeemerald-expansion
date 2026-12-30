#include "global.h"
#include "atlas_spatial.h"
#include "atlas_spatial_memory.h"
#include "atlas_spatial_wildlife.h"
#include "atlas_actor_runtime.h"
#include "atlas_behavior.h"
#include "atlas_memory_map_colors.h"
#include "atlas_aquatic.h"
#include "atlas_mount.h"
#include "atlas_roam.h"
#include "atlas_swim.h"
#include "atlas_tiles.h"
#include "atlas_tile_rules.h"
#include "atlas_world.h"
#include "atlas_geo.h" // existing native reload entry, never GEO menu/search
#include "atlas_plan.h"
#include "atlas_map_nav.h"
#include "event_object_movement.h"
#include "fieldmap.h"
#include "field_message_box.h"
#include "main.h"
#include "map_name_popup.h"
#include "menu.h"
#include "palette.h"
#include "pokemon.h"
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
    u8 count,cursor,active,windowId,waitRelease,status,zoom,paletteLoaded;
} sSpatial={0};

_Static_assert(ATLAS_SPATIAL_PLACES==4,"Four local remembered-place lines");
_Static_assert(sizeof(struct SpatialChoice)==20,"Spatial menu row observer layout");
_Static_assert(__builtin_offsetof(struct AtlasSpatialMenu,rows)==32
    && __builtin_offsetof(struct AtlasSpatialMenu,count)==112
    && __builtin_offsetof(struct AtlasSpatialMenu,cursor)==113
    && __builtin_offsetof(struct AtlasSpatialMenu,active)==114
    && __builtin_offsetof(struct AtlasSpatialMenu,windowId)==115
    && __builtin_offsetof(struct AtlasSpatialMenu,zoom)==118
    && __builtin_offsetof(struct AtlasSpatialMenu,paletteLoaded)==119,
    "Spatial menu observer ABI");
_Static_assert(sizeof(sSpatial)==120,"Bounded transient spatial menu budget");

/* Field BG0 tiles 1..390 stay below the message-window tile 0x194.
 * The inactive popup/start-menu ranges can be reused only after normal
 * CB1 has removed the popup and locked the field. The native border uses
 * bank 14; bank 13 is private UI space, not a terrain/dialogue palette.
 * The 26x15 canvas uses 12,480 bytes of the existing window heap. */
static const struct WindowTemplate sWindow =
{
    .bg=0,.tilemapLeft=2,.tilemapTop=2,.width=26,.height=15,
    .paletteNum=13,.baseBlock=1
};
#define SPATIAL_PALETTE_BANK 13
#define VIEW_LEFT 4
#define VIEW_TOP 14
#define VIEW_WIDTH 200
#define VIEW_HEIGHT 72
#define VIEW_X (VIEW_LEFT+VIEW_WIDTH/2)
#define VIEW_Y (VIEW_TOP+VIEW_HEIGHT/2)
#define VIEW_ZOOM_MAX 2
static EWRAM_DATA struct SpatialMapView
{
    s32 centerX,centerY;
    u32 stride; // world tiles per pixel in coarse views, 1 for local terrain
    u8 pixels,zoom,reserved[2]; // pixels per exact tile; stride>1 implies pixels==1
} sSpatialView={0};
_Static_assert(sizeof(sSpatialView)==16,"Spatial map transform observer ABI");
static EWRAM_DATA u16 sSpatialPaletteBackup[2][16]={0};

static const u8 sTitle[]=_("Personal memory");
static const u8 sTitleSuffix[]=_("'s memory");
static const u8 *const sZoomLabels[]={COMPOUND_STRING("REGION 1024"),COMPOUND_STRING("DISTRICT 128"),COMPOUND_STRING("LOCAL 16")};
static const u8 sControls[]=_("D-pad Pin  L/R Zoom  A Go  B Back");
static const u8 sNoPinControls[]=_("L/R Zoom    B Back");
static const u8 sEmpty[]=_("No nearby safe pins.");
static const u8 sChanged[]=_("Place unavailable. Choose again.");
static const u8 sFaint[]=_("Fading");
static const u8 sClear[]=_("Clear");
static const u8 sStrong[]=_("Strong");
static const u8 sToGuide[]=_("To guide");
static const u8 sColors[]={ATLAS_MEMORY_MAP_BLACK,ATLAS_MEMORY_MAP_TEXT,ATLAS_MEMORY_MAP_BLACK};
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
    memset(&sSpatialView,0,sizeof(sSpatialView));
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
        && (!sSpatial.active || ArePlayerFieldControlsLocked())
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

/* Both independent memory records must still be usable. A gray personal
 * cell or a lost narrow footprint cannot become a selectable gold pin,
 * even when the older destination slot has not yet expired. */
static bool8 RememberedPin(const struct AtlasSpatialPlace *place)
{
    struct AtlasSpatialFootprintCell cell;
    const struct AtlasSpatialFootprint *footprint=AtlasWildlife_SpatialFootprint();
    return place && place->strength>=ATLAS_SPATIAL_MIN_DESTINATION_STRENGTH
        && footprint && AtlasSpatialFootprint_Find(footprint,&sSpatial.key,place->x,place->y,&cell)
        && cell.strength>=ATLAS_SPATIAL_FOOTPRINT_MIN_SELECT;
}

static bool8 FindPair(const struct AtlasSpatialPlace *place,unsigned index,struct SpatialChoice *row)
{
    static const s8 dx[]={0,0,-1,1},dy[]={1,-1,0,0};
    if (!RememberedPin(place) || DistanceFromOrigin(place->x,place->y)<3)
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

static bool8 ActorPosition(s32 *x,s32 *y)
{
    const struct ObjectEvent *a=AtlasBehavior_Owner(sSpatial.handle.slot,sSpatial.handle.generation);
    if (!a || !a->active || !gSaveBlock1Ptr)return FALSE;
    *x=AtlasRoam_X(sSpatial.originX+a->currentCoords.x-gSaveBlock1Ptr->pos.x-MAP_OFFSET);
    *y=sSpatial.originY+a->currentCoords.y-gSaveBlock1Ptr->pos.y-MAP_OFFSET;
    return *y>=-ATLAS_WORLD_HALF_HEIGHT && *y<ATLAS_WORLD_HALF_HEIGHT;
}

/* Each remembered area is a boundary, not a blanket terrain reveal. The
 * last partial column/polar row stop at the physical edge of the world. */
static void AreaBounds(const struct AtlasSpatialArea *a,s32 *left,s32 *top,s32 *right,s32 *bottom)
{
    *left=a->x; *top=a->y; *right=a->x+a->side-1; *bottom=a->y+a->side-1;
    if (*right>=ATLAS_WORLD_WIDTH) *right=ATLAS_WORLD_WIDTH-1;
    if (*top < -ATLAS_WORLD_HALF_HEIGHT) *top=-ATLAS_WORLD_HALF_HEIGHT;
    if (*bottom>=ATLAS_WORLD_HALF_HEIGHT) *bottom=ATLAS_WORLD_HALF_HEIGHT-1;
}

static void BuildView(const struct AtlasSpatialFootprint *footprint,s32 actorX,s32 actorY)
{
    sSpatialView.zoom=sSpatial.zoom;
    sSpatialView.pixels=sSpatial.zoom==2?4:1;
    sSpatialView.stride=sSpatial.zoom==2?1:sSpatial.zoom==1?4:32;
    if(sSpatial.zoom)
    {
        const struct SpatialChoice *row=sSpatial.cursor<sSpatial.count?&sSpatial.rows[sSpatial.cursor]:NULL;
        sSpatialView.centerX=row?row->companionX:actorX;
        sSpatialView.centerY=row?row->companionY:actorY;
        return;
    }
    // Fit only surviving regional memories. A view of another Pokémon's
    // journal, the player's discovery grid or unseen terrain is never queried.
    s32 minX=0,maxX=0,minY=actorY,maxY=actorY;
    for(unsigned i=0;i<ATLAS_AREA_SLOTS;i++)
    {
        struct AtlasSpatialArea a;
        if(!footprint || !AtlasSpatialFootprint_GetArea(footprint,&sSpatial.key,ATLAS_AREA_REGION,i,&a))continue;
        s32 l,t,r,b;AreaBounds(&a,&l,&t,&r,&b);
        s32 dx=AtlasRoam_Delta(l,actorX),end=dx+(r-l);
        if(dx<minX)minX=dx;
        if(end>maxX)maxX=end;
        if(t<minY)minY=t;
        if(b>maxY)maxY=b;
    }
    sSpatialView.centerX=AtlasRoam_X(actorX+minX+(maxX-minX)/2);
    sSpatialView.centerY=minY+(maxY-minY)/2;
    unsigned width=maxX-minX+1,height=maxY-minY+1;
    unsigned sx=(width+VIEW_WIDTH-13)/(VIEW_WIDTH-12),sy=(height+VIEW_HEIGHT-13)/(VIEW_HEIGHT-12);
    if(sx>sSpatialView.stride)sSpatialView.stride=sx;
    if(sy>sSpatialView.stride)sSpatialView.stride=sy;
}

static s32 PixelOffset(s32 delta,const struct SpatialMapView *view)
{
    if(view->stride==1)return delta*view->pixels;
    // Mathematical floor keeps opposite sides of the dateline consistent.
    s32 stride=view->stride;
    return delta<0?-(((-delta)+stride-1)/stride):delta/stride;
}

static bool8 Project(s32 x,s32 y,s32 *px,s32 *py)
{
    *px=VIEW_X+PixelOffset(AtlasRoam_Delta(x,sSpatialView.centerX),&sSpatialView);
    *py=VIEW_Y+PixelOffset(y-sSpatialView.centerY,&sSpatialView);
    return *px>=VIEW_LEFT && *px<VIEW_LEFT+VIEW_WIDTH
        && *py>=VIEW_TOP && *py<VIEW_TOP+VIEW_HEIGHT;
}

static void MapRect(s32 x,s32 y,s32 width,s32 height,u8 color)
{
    // Clip terrain and marker art strictly to the opaque map viewport.
    // Text/header/footer are never overwritten by an offscreen cell.
    if(x<VIEW_LEFT){width-=VIEW_LEFT-x;x=VIEW_LEFT;}
    if(y<VIEW_TOP){height-=VIEW_TOP-y;y=VIEW_TOP;}
    if(x+width>VIEW_LEFT+VIEW_WIDTH)width=VIEW_LEFT+VIEW_WIDTH-x;
    if(y+height>VIEW_TOP+VIEW_HEIGHT)height=VIEW_TOP+VIEW_HEIGHT-y;
    if(width>0 && height>0)FillWindowPixelRect(sSpatial.windowId,PIXEL_FILL(color),x,y,width,height);
}

// Paint short clipped outline segments only. Dimming is anchored to screen
// pixels and never paints the unknown interior, not even at coarse zoom.
static void AreaEdge(s32 l,s32 t,s32 r,s32 b,u8 strength)
{
    if(l<VIEW_LEFT)l=VIEW_LEFT;
    if(t<VIEW_TOP)t=VIEW_TOP;
    if(r>=VIEW_LEFT+VIEW_WIDTH)r=VIEW_LEFT+VIEW_WIDTH-1;
    if(b>=VIEW_TOP+VIEW_HEIGHT)b=VIEW_TOP+VIEW_HEIGHT-1;
    if(r<l||b<t)return;
    u8 c=AtlasMemoryMap_ColorStrength(ATLAS_MEMORY_MAP_GREEN,strength,FALSE);
    MapRect(l,t,r-l+1,b-t+1,c);
    if(strength==2)
        for(s32 y=t;y<=b;y++)
            for(s32 x=l+(((l^y)&1)?0:1);x<=r;x+=2)
                MapRect(x,y,1,1,ATLAS_MEMORY_MAP_GRAY_INDEX);
}

static void PaintAreas(const struct AtlasSpatialFootprint *footprint)
{
    if(!footprint)return;
    unsigned tier=ATLAS_AREA_REGION-sSpatial.zoom;
    for(unsigned phase=ATLAS_FOOTPRINT_PHASE_GRAY;phase<=ATLAS_FOOTPRINT_PHASE_FULL;phase++)
        for(unsigned i=0;i<ATLAS_AREA_SLOTS;i++)
        {
            struct AtlasSpatialArea a;
            if(!AtlasSpatialFootprint_GetArea(footprint,&sSpatial.key,tier,i,&a)
                || AtlasSpatialFootprint_Phase(a.strength)!=phase)continue;
            s32 l,t,r,b; AreaBounds(&a,&l,&t,&r,&b);
            s32 dx=AtlasRoam_Delta(l,sSpatialView.centerX),dy=t-sSpatialView.centerY;
            r=VIEW_X+PixelOffset(dx+(r-l),&sSpatialView);
            b=VIEW_Y+PixelOffset(dy+(b-t),&sSpatialView);
            l=VIEW_X+PixelOffset(dx,&sSpatialView);
            t=VIEW_Y+PixelOffset(dy,&sSpatialView);
            AreaEdge(l,t,r,t,a.strength);
            if(b>t)AreaEdge(l,b,r,b,a.strength);
            if(b-t>1){AreaEdge(l,t+1,l,b-1,a.strength);if(r>l)AreaEdge(r,t+1,r,b-1,a.strength);}
        }
}

static void PaintCell(const struct AtlasSpatialFootprintCell *cell)
{
    s32 px,py;
    if(!cell->strength || !Project(cell->x,cell->y,&px,&py))return;
    u8 size=sSpatialView.pixels;
    u8 color=AtlasMemoryMap_ColorStrength(cell->terrain,cell->strength,
        size==1&&(((u32)cell->x^(u32)cell->y)&1));
    if(color==ATLAS_MEMORY_MAP_BLACK)return; // invalid observation never paints
    s32 x=px-size/2,y=py-size/2;
    MapRect(x,y,size,size,color);
    if(cell->strength==2 && size>1)
    {
        // Stable spatial checker, not temporal flicker. Two-pixel squares
        // keep the dimmed stage recognizable at close zoom.
        unsigned block=size>=4?2:1;
        color=AtlasMemoryMap_ColorStrength(cell->terrain,cell->strength,TRUE);
        for(unsigned j=0;j<size;j+=block)
            for(unsigned i=0;i<size;i+=block)
                if(((i/block)^(j/block))&1)MapRect(x+i,y+j,block,block,color);
    }
}

/* Only the closest zoom reveals observed terrain. Every
 * footprint color comes from one exact individual's retained record;
 * there is no geography query, interpolation or invented surrounding tile. */
static void PaintFootprint(const struct AtlasSpatialFootprint *footprint)
{
    if(!footprint)return;
    for(unsigned phase=ATLAS_FOOTPRINT_PHASE_GRAY;phase<=ATLAS_FOOTPRINT_PHASE_FULL;phase++)
        for(unsigned i=0;i<ATLAS_SPATIAL_FOOTPRINT_CELLS;i++)
        {
            struct AtlasSpatialFootprintCell cell;
            if(AtlasSpatialFootprint_Get(footprint,&sSpatial.key,i,&cell)
                && AtlasSpatialFootprint_Phase(cell.strength)==phase)
                PaintCell(&cell);
        }
}

static void Pin(s32 x,s32 y,bool8 selected)
{
    s32 px,py;
    if(!Project(x,y,&px,&py))return;
    const u8 c=ATLAS_MEMORY_MAP_PIN;
    if(!selected)
    {
        MapRect(px-1,py,3,1,c);MapRect(px,py-1,1,3,c);
        return;
    }
    MapRect(px-3,py-3,7,1,c);MapRect(px-3,py+3,7,1,c);
    MapRect(px-3,py-2,1,5,c);MapRect(px+3,py-2,1,5,c);
    MapRect(px,py,1,1,ATLAS_MEMORY_MAP_TEXT);
}

static void DrawLegend(void)
{
    static const u8 *const labels[]={COMPOUND_STRING("Fresh"),COMPOUND_STRING("Fade"),
        COMPOUND_STRING("Gray"),COMPOUND_STRING("Lost")};
    static const u8 colors[]={ATLAS_MEMORY_MAP_FULL_FIRST,ATLAS_MEMORY_MAP_FADED_FIRST,
        ATLAS_MEMORY_MAP_GRAY_INDEX,ATLAS_MEMORY_MAP_BLACK};
    for(unsigned i=0;i<4;i++)
    {
        u8 x=3+51*i;
        FillWindowPixelRect(sSpatial.windowId,PIXEL_FILL(i==3?ATLAS_MEMORY_MAP_TEXT:colors[i]),x,88,7,7);
        if(i==3)FillWindowPixelRect(sSpatial.windowId,PIXEL_FILL(ATLAS_MEMORY_MAP_BLACK),x+1,89,5,5);
        Print(x+10,86,labels[i]);
    }
}

/* The permanent player's guide is only a text annotation on this already
 * qualified landing pair, never another personal memory or a new gold pin.
 * In particular, the companion tile and another layer at the same x/y do
 * not count as the player's exact surface destination. */
static bool8 GuidePadMatches(const struct SpatialChoice *row)
{
    struct AtlasMapPin pin;
    return row && gSaveBlock3Ptr
        && AtlasMapNav_Get(&gSaveBlock3Ptr->atlas,AtlasMapNav_Selected(&gSaveBlock3Ptr->atlas),&pin)
        && pin.layer==ATLAS_DISCOVERY_SURFACE
        && pin.x==row->playerX && pin.y==row->playerY;
}

static void FormatPinLine(u8 *line,const struct SpatialChoice *row)
{
    u8 *end=StringCopy(line,COMPOUND_STRING("Pin "));
    end=ConvertUIntToDecimalStringN(end,sSpatial.cursor+1,STR_CONV_MODE_LEFT_ALIGN,1);
    end=StringCopy(end,COMPOUND_STRING("/"));
    end=ConvertUIntToDecimalStringN(end,sSpatial.count,STR_CONV_MODE_LEFT_ALIGN,1);
    end=StringCopy(end,COMPOUND_STRING("  "));
    // Same straight-line metric as the permanent world Guide, from the
    // actual player origin to the player's verified landing pad.
    u32 tiles=AtlasMapNav_LinearDistance(AtlasRoam_Delta(row->playerX,sSpatial.originX),row->playerY-sSpatial.originY);
    end=ConvertUIntToDecimalStringN(end,tiles,STR_CONV_MODE_LEFT_ALIGN,2);
    end=StringCopy(end,COMPOUND_STRING(" tiles  "));
    StringCopy(end,row->strength>=10?sStrong:row->strength>=4?sClear:sFaint);
}

static void Draw(void)
{
    // BG index 0 would expose the live field; every unknown pixel must
    // be the opaque actual-black index 1 instead.
    FillWindowPixelBuffer(sSpatial.windowId,PIXEL_FILL(ATLAS_MEMORY_MAP_BLACK));
    const struct AtlasSpatialFootprint *footprint=AtlasWildlife_SpatialFootprint();
    s32 actorX=sSpatial.originX,actorY=sSpatial.originY;
    bool8 actor=ActorPosition(&actorX,&actorY);
    BuildView(footprint,actorX,actorY);
    PaintAreas(footprint);
    if(sSpatial.zoom==2)PaintFootprint(footprint);
    s32 px,py;
    if(actor&&Project(actorX,actorY,&px,&py))
    {
        MapRect(px-2,py,5,1,ATLAS_MEMORY_MAP_ACTOR);
        MapRect(px,py-2,1,5,ATLAS_MEMORY_MAP_ACTOR);
    }
    for(unsigned i=0;i<sSpatial.count;i++)
        if(i!=sSpatial.cursor)Pin(sSpatial.rows[i].companionX,sSpatial.rows[i].companionY,FALSE);
    if(sSpatial.cursor<sSpatial.count)
    {
        const struct SpatialChoice *row=&sSpatial.rows[sSpatial.cursor];
        Pin(row->companionX,row->companionY,TRUE);
    }
    u8 title[POKEMON_NAME_LENGTH+sizeof(sTitleSuffix)];
    StringCopy(StringCopy(title,GetSpeciesName(sSpatial.key.species)),sTitleSuffix);
    Print(3,0,GetStringWidth(FONT_SMALL,title,0)<136?title:sTitle);
    Print(142,0,sZoomLabels[sSpatial.zoom]);
    DrawLegend();
    if(sSpatial.status==SPATIAL_CHANGED)
        Print(3,96,sChanged);
    else if(!sSpatial.count)
        Print(3,96,sEmpty);
    else
    {
        const struct SpatialChoice *row=&sSpatial.rows[sSpatial.cursor];
        u8 line[40];
        FormatPinLine(line,row);
        Print(3,96,line);
        // A dedicated footer portion keeps the guide annotation clear of
        // the personal strength and distance. Never overlap the line.
        if (GuidePadMatches(row) && GetStringWidth(FONT_SMALL,line,0)<138)
            Print(146,96,sToGuide);
    }
    Print(3,106,sSpatial.count?sControls:sNoPinControls);
    PutWindowTilemap(sSpatial.windowId);
    CopyWindowToVram(sSpatial.windowId,COPYWIN_FULL);
}

static void LoadMapPalette(void)
{
    unsigned offset=BG_PLTT_ID(SPATIAL_PALETTE_BANK);
    memcpy(sSpatialPaletteBackup[0],gPlttBufferUnfaded+offset,sizeof(sSpatialPaletteBackup[0]));
    memcpy(sSpatialPaletteBackup[1],gPlttBufferFaded+offset,sizeof(sSpatialPaletteBackup[1]));
    LoadPalette(AtlasMemoryMap_Palette,offset,sizeof(AtlasMemoryMap_Palette));
    sSpatial.paletteLoaded=TRUE;
}

static void Close(u8 taskId,bool8 unlock)
{
    if(sSpatial.paletteLoaded)
    {
        ClearStdWindowAndFrameToTransparent(sSpatial.windowId,TRUE);
        unsigned offset=BG_PLTT_ID(SPATIAL_PALETTE_BANK);
        memcpy(gPlttBufferUnfaded+offset,sSpatialPaletteBackup[0],sizeof(sSpatialPaletteBackup[0]));
        memcpy(gPlttBufferFaded+offset,sSpatialPaletteBackup[1],sizeof(sSpatialPaletteBackup[1]));
        sSpatial.paletteLoaded=FALSE;
    }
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
        && RememberedPin(&place)
        && SafePair(row->companionX,row->companionY,row->playerX,row->playerY)
        && AtlasWildlife_SpatialRelocate(sSpatial.handle,&sSpatial.key,row->playerX,row->playerY,
                                        row->companionX,row->companionY);
}

static void Task_Spatial(u8 taskId)
{
    if (sSpatial.status==SPATIAL_COMMIT_PENDING)return;
    if (!OwnsSource())
    {
        PlaySE(SE_FAILURE);
        Close(taskId,TRUE);
        return;
    }
    if (!gTasks[taskId].data[0])
    {
        // CB1 normally hides the location popup immediately after menu
        // acquisition. If a different native UI still owns these tiles,
        // release our undrawn window rather than overwrite its canvas.
        if(IsMapNamePopupActive() || GetMapNamePopUpWindowId()!=WINDOW_NONE
            || GetStartMenuWindowId()!=WINDOW_NONE || !IsFieldMessageBoxHidden())
        {
            PlaySE(SE_FAILURE);
            Close(taskId,TRUE);
            return;
        }
        gTasks[taskId].data[0]=1;
        LoadMapPalette();
        SetStandardWindowBorderStyle(sSpatial.windowId,FALSE);
        Draw();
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
    if(JOY_NEW(L_BUTTON)||JOY_NEW(R_BUTTON))
    {
        u8 old=sSpatial.zoom;
        if(JOY_NEW(L_BUTTON)) {if(sSpatial.zoom)sSpatial.zoom--;}
        else if(sSpatial.zoom<VIEW_ZOOM_MAX)sSpatial.zoom++;
        if(old!=sSpatial.zoom){PlaySE(SE_SELECT);Draw();}
        return;
    }
    if (sSpatial.count && (JOY_REPEAT(DPAD_UP) || JOY_REPEAT(DPAD_DOWN)
        || JOY_REPEAT(DPAD_LEFT) || JOY_REPEAT(DPAD_RIGHT)))
    {
        if (JOY_REPEAT(DPAD_UP)||JOY_REPEAT(DPAD_LEFT))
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
