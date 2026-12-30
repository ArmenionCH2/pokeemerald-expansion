#include "global.h"
#include "atlas_swim.h"
#include "atlas_bed_art.h"
#include "palette.h"
#include "atlas_hydraulic.h"
#include "field_camera.h"
#include "atlas_world.h"
#include "atlas_cave.h"
#include "atlas_discovery.h"
#include "atlas_cave_survey.h"
#include "atlas_tile_rules.h"
#include "field_player_avatar.h"
#include "sprite.h"
#include "atlas_place.h"
#include "constants/weather.h"
#include "constants/event_object_movement.h"
#include "constants/map_types.h"
#include "atlas_plan.h"
#include "random.h"
#include "main.h"
#include "script.h"
#include "fieldmap.h"
#include "overworld.h"
#include "event_data.h"
#include "string_util.h"
#include "wild_encounter.h"
#include "atlas_geo.h"
#include "atlas_state.h"
#include "atlas_duel.h"
#include "atlas_behavior.h"
#include "atlas_mount.h"
#include "atlas_weather.h"
#include "field_weather.h"
#include "field_screen_effect.h"
#include "constants/maps.h"
#include "constants/vars.h"
#include "constants/flags.h"

/* Dedicated Atlas world identity with no Emerald story events. */
static const u8 sNoScripts[] = {0};
static const u8 sPlayerName[] = _("ATLAS");
static const struct ObjectEventTemplate sNoObjects[OBJECT_EVENT_TEMPLATES_COUNT] = {{0}};
static const struct MapEvents sNoEvents = {0, 0, 0, 0, sNoObjects, NULL, NULL, NULL};
static const struct MapConnection sConnections[] = {
    {CONNECTION_NORTH, 0, MAP_GROUP(MAP_ATLAS_WORLD), MAP_NUM(MAP_ATLAS_WORLD)},
    {CONNECTION_SOUTH, 0, MAP_GROUP(MAP_ATLAS_WORLD), MAP_NUM(MAP_ATLAS_WORLD)},
    {CONNECTION_WEST, 0, MAP_GROUP(MAP_ATLAS_WORLD), MAP_NUM(MAP_ATLAS_WORLD)},
    {CONNECTION_EAST, 0, MAP_GROUP(MAP_ATLAS_WORLD), MAP_NUM(MAP_ATLAS_WORLD)}
};
static const struct MapConnections sConnectionHeader = {4, sConnections};
static struct MapHeader sHeader;
static u8 sAtlasWeatherCadence;
// Completed native background-buffer presentation, not the requested layer.
static EWRAM_DATA volatile bool8 sBedVisible = FALSE;
static bool8 sBedAtmospherePalettePending;
// Only full native map loads reset presentation. Ordinary surfacing must
// still be observed by AtlasWorld_Tick so it repaints the actual layer.
static void ResetDivePresentation(u16 generation)
{
    if (generation>=46 || AtlasWorld_Generation()>=46) sBedVisible=FALSE;
    sBedAtmospherePalettePending=FALSE;
    AtlasSwim_Surface();
}
// A session-only input latch, never stored in the cave anchor/save. Holding
// north through a native map load cannot immediately enter the opposite side.
static bool8 sCaveStepNeedsRelease;
// Readonly build marker for explicitly verified disposable historical ROM
// fixtures only. Production New Game always defaults to the current version.
static const u8 sAtlasNewGameGeneration __attribute__((used)) = ATLAS_GENERATION_VERSION;
static s32 ReadCoord(u16 low)
{
    return (s32)((u32)VarGet(low) | ((u32)VarGet(low + 1) << 16));
}
static void WriteCoord(u16 low, s32 value)
{
    VarSet(low, (u16)value);
    VarSet(low + 1, (u16)((u32)value >> 16));
}
bool8 AtlasWorld_IsActive(void)
{
    return gSaveBlock1Ptr->location.mapGroup == MAP_GROUP(MAP_ATLAS_WORLD)
        && gSaveBlock1Ptr->location.mapNum == MAP_NUM(MAP_ATLAS_WORLD);
}
bool8 AtlasWorld_UnderwaterAtmosphere(void)
{
    return AtlasSwim_Submerged() && AtlasWorld_IsActive()
        && AtlasWorld_Generation()>=46 && !AtlasWorld_InCave();
}
bool8 AtlasWorld_InCave(void)
{
    return AtlasWorld_Generation() >= 30 && VarGet(VAR_ATLAS_CAVE_ANCHOR) != 0;
}

// While underground the saved chunk still identifies the surface entrance.
// The local player coordinates belong exclusively to the cave.
static void SurfaceAnchor(s32 *x, s32 *y)
{
    unsigned local = VarGet(VAR_ATLAS_CAVE_ANCHOR) - 1;
    *x = ReadCoord(VAR_ATLAS_CHUNK_X_LOW) * 20 + (s32)(local % 20);
    *y = ReadCoord(VAR_ATLAS_CHUNK_Y_LOW) * 20 + (s32)(local / 20);
}

bool8 AtlasWorld_GetCavePosition(s32 *anchorX,s32 *anchorY,s32 *localX,s32 *localY)
{
    if (!anchorX || !anchorY || !localX || !localY || !AtlasWorld_IsActive()
        || !AtlasWorld_InCave() || VarGet(VAR_ATLAS_CAVE_ANCHOR)>400)
        return FALSE;
    s32 cx=ReadCoord(VAR_ATLAS_CHUNK_X_LOW),cy=ReadCoord(VAR_ATLAS_CHUNK_Y_LOW);
    if (cx<0 || cx>=ATLAS_WORLD_WIDTH/20 || cy< -ATLAS_WORLD_HALF_HEIGHT/20
        || cy>=ATLAS_WORLD_HALF_HEIGHT/20 || (u16)gSaveBlock1Ptr->pos.x>=20
        || (u16)gSaveBlock1Ptr->pos.y>=20)
        return FALSE;
    SurfaceAnchor(anchorX,anchorY);
    *localX=gSaveBlock1Ptr->pos.x;
    *localY=gSaveBlock1Ptr->pos.y;
    return TRUE;
}

const struct MapHeader *AtlasWorld_Header(const struct MapHeader *base)
{
    sHeader = *base;
    sHeader.events = &sNoEvents;
    sHeader.mapScripts = sNoScripts;
    sHeader.connections = &sConnectionHeader;
    sHeader.showMapName = FALSE;
    sHeader.allowRunning = TRUE;
    if (AtlasWorld_InCave())
    {
        sHeader.mapType = MAP_TYPE_UNDERGROUND;
        sHeader.weather = WEATHER_NONE;
    }
    else if (gAtlasPlanReady)
    {
        s32 x,y;
        AtlasWorld_GetPosition(&x,&y);
        sHeader.weather=AtlasWeather_Native(AtlasWeather_Regional(&gSaveBlock3Ptr->atlas,x,y));
    }
    return &sHeader;
}
void AtlasWorld_Fill(void)
{
    u16 *map = gBackupMapLayout.map;
    s32 i;
    if (VarGet(VAR_ATLAS_MAGIC) != ATLAS_SAVE_MAGIC)
    {
        WriteCoord(VAR_ATLAS_CHUNK_X_LOW, 0);
        WriteCoord(VAR_ATLAS_CHUNK_Y_LOW, 0);
        VarSet(VAR_ATLAS_MAGIC, ATLAS_SAVE_MAGIC);
    }
    if (AtlasWorld_InCave())
    {
        s32 x, y;
        SurfaceAnchor(&x, &y);
        ResetDivePresentation(AtlasWorld_Generation());
        AtlasStream_Reset();
        AtlasCave_Fill(map, gAtlasWorldSeed, x, y);
        return;
    }
    if (!AtlasStream_Load(map, ReadCoord(VAR_ATLAS_CHUNK_X_LOW), ReadCoord(VAR_ATLAS_CHUNK_Y_LOW)))
    {
        /* A rejected saved chunk must not expose stale terrain or retain an
         * earlier stream/map binding. Keep the save untouched for recovery. */
        ResetDivePresentation(AtlasWorld_Generation());
        AtlasStream_Reset();
        if (map != NULL)
            for (i = 0; i < 35 * 34; i++)
                map[i] = 0x3401; /* Same blocked pending tile as Stream_Load. */
    }
}
bool8 AtlasWorld_SaveValid(void)
{
    if (VarGet(VAR_ATLAS_GENERATION) >= 30 && VarGet(VAR_ATLAS_CAVE_ANCHOR))
    {
        s32 cx = ReadCoord(VAR_ATLAS_CHUNK_X_LOW), cy = ReadCoord(VAR_ATLAS_CHUNK_Y_LOW);
        if (VarGet(VAR_ATLAS_CAVE_ANCHOR) > 400 || cx < 0 || cx >= ATLAS_WORLD_WIDTH / 20
            || cy < -ATLAS_WORLD_HALF_HEIGHT / 20 || cy >= ATLAS_WORLD_HALF_HEIGHT / 20)
            return FALSE;
    }
    return AtlasWorld_IsActive() && VarGet(VAR_ATLAS_MAGIC) == ATLAS_SAVE_MAGIC
        && VarGet(VAR_ATLAS_GENERATION) >= ATLAS_GENERATION_LEGACY
        && VarGet(VAR_ATLAS_GENERATION) <= ATLAS_GENERATION_VERSION
        && AtlasState_Valid(&gSaveBlock3Ptr->atlas, AtlasWorld_ReadSeed());
}
static void TickAtlasClock(void)
{
    AtlasState_Tick(&gSaveBlock3Ptr->atlas);
    if (!gSaveBlock3Ptr->atlas.frames) AtlasDuel_Second();
}

static struct AtlasDiscoveryCursor sDiscovery;
// Observers may stop at a display boundary inside native memmove/encoding.
// The journal is authoritative only after this synchronous batch completes.
static EWRAM_DATA volatile bool8 sAtlasDiscoveryUpdating = FALSE;
#define DISCOVERY_SIDE (2*ATLAS_DISCOVERY_RADIUS_MAX+1)
static u16 sDiscoverySeen[DISCOVERY_SIDE];
extern bool8 gAtlasMapActive;

static void ResetDiscovery(void)
{
    sDiscovery.valid=FALSE;
    memset(sDiscoverySeen,0,sizeof(sDiscoverySeen));
}

static s32 DiscoveryDeltaX(s32 x,s32 center)
{
    s32 delta=x-center;
    if(delta>ATLAS_WORLD_WIDTH/2) delta-=ATLAS_WORLD_WIDTH;
    if(delta< -ATLAS_WORLD_WIDTH/2) delta+=ATLAS_WORLD_WIDTH;
    return delta;
}

static bool8 SameDiscoveryLayer(const struct AtlasDiscoverySite *a,const struct AtlasDiscoverySite *b)
{
    return a->seed==b->seed && a->layer==b->layer && a->caveX==b->caveX && a->caveY==b->caveY;
}

static s32 DiscoveryStepX(const struct AtlasDiscoverySite *a,const struct AtlasDiscoverySite *b)
{
    return a->layer==ATLAS_DISCOVERY_CAVE?a->x-b->x:DiscoveryDeltaX(a->x,b->x);
}

static void ShiftDiscoverySeen(const struct AtlasDiscoverySite *site)
{
    if(!sDiscovery.valid || !SameDiscoveryLayer(site,&sDiscovery.site))
    {
        memset(sDiscoverySeen,0,sizeof(sDiscoverySeen));return;
    }
    s32 dx=DiscoveryStepX(site,&sDiscovery.site),dy=site->y-sDiscovery.site.y;
    if(!dx && !dy) return;
    if(dx< -1 || dx>1 || dy< -1 || dy>1)
    {
        memset(sDiscoverySeen,0,sizeof(sDiscoverySeen));return;
    }

    // A recently recorded tile stays recorded as the one-tile neighborhood
    // shifts. Skip its costly journal scan; hidden/unready rays are not cached.
    u16 rows[DISCOVERY_SIDE]={0};
    for(s32 i=0;i<DISCOVERY_SIDE;i++)
    {
        s32 old=i+dy;
        if((u32)old>=DISCOVERY_SIDE) continue;
        rows[i]=(dx>=0?sDiscoverySeen[old]>>dx:sDiscoverySeen[old]<<-dx)
            & ((1u<<DISCOVERY_SIDE)-1);
    }
    memcpy(sDiscoverySeen,rows,sizeof(rows));
}

static enum AtlasDiscoveryTile DiscoveryTile(s32 dx,s32 dy,void *context)
{
    const struct AtlasDiscoverySite *site=context;
    s32 x=site->x+dx,y=site->y+dy,cx,cy;
    u16 semantic=0;
    if(site->layer==ATLAS_DISCOVERY_CAVE)
    {
        if((u32)x>=20 || (u32)y>=20) return ATLAS_DISCOVERY_TILE_VOID;
        cx=x+MAP_OFFSET;cy=y+MAP_OFFSET;
    }
    else
    {
        if(y< -ATLAS_WORLD_HALF_HEIGHT || y>=ATLAS_WORLD_HALF_HEIGHT) return ATLAS_DISCOVERY_TILE_VOID;
        // Use the live loaded camera neighborhood, not global terrain
        // queries or remote hydrology preparation.
        if(!AtlasStream_ReadSemantics(x,y,&semantic)) return ATLAS_DISCOVERY_TILE_PENDING;
        cx=DiscoveryDeltaX(x,ReadCoord(VAR_ATLAS_CHUNK_X_LOW)*20)+MAP_OFFSET;
        cy=y-ReadCoord(VAR_ATLAS_CHUNK_Y_LOW)*20+MAP_OFFSET;
    }
    if((u32)cx>=gBackupMapLayout.width || (u32)cy>=gBackupMapLayout.height)
        return ATLAS_DISCOVERY_TILE_VOID;
    u16 tile=gBackupMapLayout.map[(u32)cy*gBackupMapLayout.width+cx];
    if(site->layer!=ATLAS_DISCOVERY_CAVE && tile==0x3401)
        return ATLAS_DISCOVERY_TILE_PENDING;
    bool8 water=site->layer!=ATLAS_DISCOVERY_CAVE &&
        (AtlasWorld_Generation() >= 37 ? AtlasHydraulic_Swimmable(tile,semantic) : AtlasSwim_Water(tile));
    if(site->layer==ATLAS_DISCOVERY_UNDERWATER)
        return !water ? ATLAS_DISCOVERY_TILE_VOID
            : AtlasStream_BedSolid(gBackupMapLayout.map,cx,cy) ? ATLAS_DISCOVERY_TILE_SOLID
            : ATLAS_DISCOVERY_TILE_OPEN;
    if((tile&0xC00) && !water)
        return ATLAS_DISCOVERY_TILE_SOLID;
    return ATLAS_DISCOVERY_TILE_OPEN;
}

// Cave generation fills the native apron atomically. Reject stale or
// unassigned roles instead of surveying a possibly wrong layer, while
// using the ordinary actual collision and supercover authority.
static enum AtlasDiscoveryTile SurveyCaveTile(s32 dx,s32 dy,void *context)
{
    const struct AtlasDiscoverySite *site=context;
    enum AtlasDiscoveryTile tile=DiscoveryTile(dx,dy,context);
    if(tile!=ATLAS_DISCOVERY_TILE_OPEN&&tile!=ATLAS_DISCOVERY_TILE_SOLID)return tile;
    s32 cx=site->x+dx+MAP_OFFSET,cy=site->y+dy+MAP_OFFSET;
    unsigned role=AtlasRules_CaveRole(gBackupMapLayout.map[cy*gBackupMapLayout.width+cx]);
    if((tile==ATLAS_DISCOVERY_TILE_OPEN&&role==ATLAS_INTERIOR_FLOOR)
     ||(tile==ATLAS_DISCOVERY_TILE_SOLID&&(role==ATLAS_INTERIOR_WALL||role==ATLAS_INTERIOR_FILL||role==ATLAS_INTERIOR_LADDER)))
        return tile;
    return ATLAS_DISCOVERY_TILE_PENDING;
}

enum AtlasCaveSurveyResult AtlasWorld_SurveyCave(void)
{
    // An explicit Study uses the ordinary locked, paused field. Only an
    // occupied, settled native tile with the exact current cave anchor may
    // survey; no remote, surface, underwater or mounted query.
    if(!gSaveBlock1Ptr||!gSaveBlock3Ptr||!gBackupMapLayout.map||gBackupMapLayout.width!=35
     ||gBackupMapLayout.height!=34||!gAtlasPlanReady||!ArePlayerFieldControlsLocked()
     ||AtlasMount_Active()||AtlasSwim_Submerged()||gPlayerAvatar.objectEventId>=OBJECT_EVENTS_COUNT)
        return ATLAS_CAVE_SURVEY_UNAVAILABLE;
    struct AtlasDiscoverySite site={.seed=gAtlasWorldSeed,.layer=ATLAS_DISCOVERY_CAVE,.radius=3};
    if(!AtlasWorld_GetCavePosition(&site.caveX,&site.caveY,&site.x,&site.y))
        return ATLAS_CAVE_SURVEY_UNAVAILABLE;
    struct AtlasSaveState *state=&gSaveBlock3Ptr->atlas;
    if(state->seed!=site.seed||state->version!=ATLAS_STATE_VERSION
     ||AtlasState_Query(state,site.layer,site.x,site.y,site.caveX,site.caveY)!=ATLAS_DISCOVERY_EXACT)
        return ATLAS_CAVE_SURVEY_UNAVAILABLE;
    const struct ObjectEvent *player=&gObjectEvents[gPlayerAvatar.objectEventId];
    if(!player->active||!player->isPlayer||player->invisible||player->offScreen
     ||player->spriteId>=MAX_SPRITES||player->singleMovementActive
     ||player->currentCoords.x!=site.x+MAP_OFFSET||player->currentCoords.y!=site.y+MAP_OFFSET
     ||player->previousCoords.x!=player->currentCoords.x||player->previousCoords.y!=player->currentCoords.y
     ||gPlayerAvatar.tileTransitionState==T_TILE_TRANSITION||gFieldCamera.x||gFieldCamera.y
     ||SurveyCaveTile(0,0,&site)!=ATLAS_DISCOVERY_TILE_OPEN)
        return ATLAS_CAVE_SURVEY_UNAVAILABLE;
    const struct Sprite *sprite=&gSprites[player->spriteId];
    if(!sprite->inUse||sprite->invisible)return ATLAS_CAVE_SURVEY_UNAVAILABLE;
    s32 sx=(s32)sprite->x+sprite->x2,sy=(s32)sprite->y+sprite->y2;
    if(sprite->coordOffsetEnabled){sx+=gSpriteCoordOffsetX;sy+=gSpriteCoordOffsetY;}
    unsigned face=GetPlayerFacingDirection();
    if(face<1||face>4||sx<16||sx>224||sy<24||sy>136)return ATLAS_CAVE_SURVEY_UNAVAILABLE;
    struct AtlasCaveSurveyView view=AtlasCaveSurvey_Select(face,sx,sy,SurveyCaveTile,&site);
    if(view.pending)return ATLAS_CAVE_SURVEY_UNAVAILABLE;
    if(!view.count)return ATLAS_CAVE_SURVEY_BLOCKED;
    struct AtlasDiscoveryChunk mark={.x=site.caveX,.y=site.caveY,.layer=site.layer};
    unsigned fresh=0;
    for(unsigned i=0;i<view.count;i++)
    {
        s32 x=site.x+view.points[i].dx,y=site.y+view.points[i].dy;
        if((u32)x>=20||(u32)y>=20)return ATLAS_CAVE_SURVEY_UNAVAILABLE;
        if(AtlasState_Query(state,site.layer,x,y,site.caveX,site.caveY)==ATLAS_DISCOVERY_EXACT)
            continue;
        unsigned bit=y*20+x;
        mark.tiles[bit/8]|=1u<<(bit%8);fresh++;
    }
    if(!fresh)return ATLAS_CAVE_SURVEY_KNOWN;
    // Use the same atomic publication marker as ordinary discovery. The
    // existing exact journal merge commits all these proven cells at once,
    // or preserves the complete old state if capacity is insufficient.
    sAtlasDiscoveryUpdating=TRUE;
    bool8 committed=AtlasState_MarkCaveSurvey(state,&mark);
    sAtlasDiscoveryUpdating=FALSE;
    return committed?ATLAS_CAVE_SURVEY_RECORDED:ATLAS_CAVE_SURVEY_REFUSED;
}

struct DiscoveryFieldFrame
{
    struct AtlasDiscoverySite site;
    // A radius <=6 fits at most two adjacent 20-tile chunks on each
    // surface axis. Caves always have one local 20x20 map.
    struct AtlasDiscoveryChunk chunks[4];
    struct {s8 dx,dy;u8 chunk;} marks[ATLAS_DISCOVERY_FRAME_BUDGET];
    u8 count,marked;
};

static enum AtlasDiscoverySight DiscoverySight(s32 dx,s32 dy,void *context)
{
    struct DiscoveryFieldFrame *frame=context;
    const struct AtlasDiscoverySite *site=&frame->site;
    if(sDiscoverySeen[dy+ATLAS_DISCOVERY_RADIUS_MAX]&(1u<<(dx+ATLAS_DISCOVERY_RADIUS_MAX)))
        return ATLAS_DISCOVERY_HIDDEN; // already recorded; skip repeated ray
    return AtlasDiscovery_CheckSight(dx,dy,(dx || dy) && (site->layer!=ATLAS_DISCOVERY_UNDERWATER || AtlasWorld_Generation()>=40),
        DiscoveryTile,&frame->site);
}

static void DiscoveryMark(s32 dx,s32 dy,void *context)
{
    struct DiscoveryFieldFrame *frame=context;
    const struct AtlasDiscoverySite *site=&frame->site;
    s32 x=site->x+dx,y=site->y+dy,cx,cy;
    if(site->layer==ATLAS_DISCOVERY_CAVE)
    {
        cx=site->caveX;cy=site->caveY;
    }
    else
    {
        if(x<0) x+=ATLAS_WORLD_WIDTH;
        if(x>=ATLAS_WORLD_WIDTH) x-=ATLAS_WORLD_WIDTH;
        cx=x/20;cy=AtlasTerrain_FloorDiv(y,20);
        x-=cx*20;y-=cy*20;
    }
    if((u32)x>=20 || (u32)y>=20 || frame->marked>=ATLAS_DISCOVERY_FRAME_BUDGET) return;
    unsigned i=0;
    while(i<frame->count && (frame->chunks[i].x!=cx || frame->chunks[i].y!=cy)) i++;
    if(i==frame->count)
    {
        if(i>=ARRAY_COUNT(frame->chunks)) return;
        frame->count++;
        memset(&frame->chunks[i],0,sizeof(frame->chunks[i]));
        frame->chunks[i].x=cx;frame->chunks[i].y=cy;frame->chunks[i].layer=site->layer;
    }
    unsigned bit=(unsigned)y*20+x;
    frame->chunks[i].tiles[bit/8]|=1u<<(bit%8);
    frame->marks[frame->marked].dx=dx;
    frame->marks[frame->marked].dy=dy;
    frame->marks[frame->marked].chunk=i;
    frame->marked++;
}

static void CommitDiscovery(struct DiscoveryFieldFrame *frame)
{
    // Merge each touched chunk once, avoiding one journal decode/encode per
    // individual visible tile. The recent window remembers only successful
    // durable marks; rejected/corrupt updates are never pretended discovered.
    if(!frame->count)return;
    sAtlasDiscoveryUpdating=TRUE;
    for(unsigned i=0;i<frame->count;i++)
        if(AtlasState_MarkChunk(&gSaveBlock3Ptr->atlas,&frame->chunks[i]))
            for(unsigned m=0;m<frame->marked;m++)
                if(frame->marks[m].chunk==i)
                    sDiscoverySeen[frame->marks[m].dy+ATLAS_DISCOVERY_RADIUS_MAX]
                        |=1u<<(frame->marks[m].dx+ATLAS_DISCOVERY_RADIUS_MAX);
    sAtlasDiscoveryUpdating=FALSE;
}

static bool8 DiscoveryCardinalStride(u8 action)
{
    return (action>=MOVEMENT_ACTION_WALK_SLOW_DOWN && action<=MOVEMENT_ACTION_WALK_NORMAL_RIGHT)
        || (action>=MOVEMENT_ACTION_WALK_FAST_DOWN && action<=MOVEMENT_ACTION_WALK_FAST_RIGHT)
        || (action>=MOVEMENT_ACTION_WALK_FASTER_DOWN && action<=MOVEMENT_ACTION_WALK_FASTER_RIGHT)
        || (action>=MOVEMENT_ACTION_PLAYER_RUN_DOWN && action<=MOVEMENT_ACTION_PLAYER_RUN_RIGHT)
        || (action>=MOVEMENT_ACTION_RIDE_WATER_CURRENT_DOWN && action<=MOVEMENT_ACTION_RIDE_WATER_CURRENT_RIGHT)
        || (action>=MOVEMENT_ACTION_WALK_SLOW_STAIRS_DOWN && action<=MOVEMENT_ACTION_WALK_SLOW_STAIRS_RIGHT);
}

static void DiscoverField(void)
{
    struct AtlasDiscoverySite site={.seed=gAtlasWorldSeed};
    if(gAtlasMapActive || !gBackupMapLayout.map || gBackupMapLayout.width!=35
        || gBackupMapLayout.height!=34 || gPlayerAvatar.objectEventId>=OBJECT_EVENTS_COUNT)
        return;
    const struct ObjectEvent *player=&gObjectEvents[gPlayerAvatar.objectEventId];
    if(!player->active || !player->isPlayer || (u16)gSaveBlock1Ptr->pos.x>=20
        || (u16)gSaveBlock1Ptr->pos.y>=20)
        return;

    // Normal, running, swimming and graded steps shift previousCoords to
    // currentCoords at the moment their sprite takes its final native pixel.
    // The next held movement may start before camera offsets reach zero or
    // avatar transition state catches up. Only the previous coordinate is
    // already occupied during a cardinal stride; do not discover a claimed
    // destination early or guess a path across a warp.
    s32 gx,gy;
    if(!AtlasDiscovery_OccupiedTile(player->previousCoords.x,player->previousCoords.y,
        player->currentCoords.x,player->currentCoords.y,
        gSaveBlock1Ptr->pos.x+MAP_OFFSET,gSaveBlock1Ptr->pos.y+MAP_OFFSET,
        DiscoveryCardinalStride(player->movementActionId),
        !gFieldCamera.x && !gFieldCamera.y && gPlayerAvatar.tileTransitionState!=T_TILE_TRANSITION,
        &gx,&gy))
        return;
    if((u32)gx>=35 || (u32)gy>=34) return;

    if(AtlasWorld_InCave())
    {
        s32 ignoredX,ignoredY;
        if(!AtlasWorld_GetCavePosition(&site.caveX,&site.caveY,&ignoredX,&ignoredY)) return;
        site.x=gx-MAP_OFFSET;site.y=gy-MAP_OFFSET;
        if((u32)site.x>=20 || (u32)site.y>=20) return;
        site.layer=ATLAS_DISCOVERY_CAVE;
        site.radius=AtlasDiscovery_Radius(ATLAS_DISCOVERY_INSIDE_CAVE,0);
    }
    else
    {
        // Object coordinates shift together with the camera on a chunk
        // transition. A previous tile can lie in the apron of the new chunk.
        s32 cx=ReadCoord(VAR_ATLAS_CHUNK_X_LOW),cy=ReadCoord(VAR_ATLAS_CHUNK_Y_LOW);
        if(cx<0 || cx>=ATLAS_WORLD_WIDTH/20 || cy< -ATLAS_WORLD_HALF_HEIGHT/20
            || cy>=ATLAS_WORLD_HALF_HEIGHT/20) return;
        site.x=cx*20+gx-MAP_OFFSET;
        site.y=cy*20+gy-MAP_OFFSET;
        if(site.x<0) site.x+=ATLAS_WORLD_WIDTH;
        if(site.x>=ATLAS_WORLD_WIDTH) site.x-=ATLAS_WORLD_WIDTH;
        if(site.y< -ATLAS_WORLD_HALF_HEIGHT || site.y>=ATLAS_WORLD_HALF_HEIGHT) return;
        u16 semantics;
        if(!AtlasStream_ReadSemantics(site.x,site.y,&semantics)) return;
        site.layer=AtlasSwim_Submerged()?ATLAS_DISCOVERY_UNDERWATER:ATLAS_DISCOVERY_SURFACE;
        if(sDiscovery.valid && SameDiscoveryLayer(&site,&sDiscovery.site)
            && site.x==sDiscovery.site.x && site.y==sDiscovery.site.y)
            site.radius=sDiscovery.site.radius;
        else
        {
            unsigned motion=site.layer==ATLAS_DISCOVERY_UNDERWATER?ATLAS_DISCOVERY_DIVE:
                AtlasSwim_RequiresStroke(gx,gy)?ATLAS_DISCOVERY_SWIM:ATLAS_DISCOVERY_WALK;
            site.radius=AtlasDiscovery_Radius(motion,semantics>>8);
        }
    }
    if(DiscoveryTile(0,0,&site)!=ATLAS_DISCOVERY_TILE_OPEN) return;
    // An unselected map has no cue work, not even a pin decode every frame.
    // The version/byte is only a cheap presence gate; the cue's nav owner
    // still validates the real slot and coordinates. Deliberate map actions
    // invalidate transient cue tracking, without touching discovery.
    if (gSaveBlock3Ptr->atlas.version == ATLAS_STATE_VERSION
        && gSaveBlock3Ptr->atlas.journal[ATLAS_DESTINATION_OFFSET]
        && !AtlasMount_Sky()) AtlasLocation_ObservePin(&site);
    ShiftDiscoverySeen(&site);
    struct DiscoveryFieldFrame frame;
    frame.site=site;frame.count=frame.marked=0;
    AtlasDiscovery_Poll(&sDiscovery,&site,ArePlayerFieldControlsLocked(),DiscoverySight,DiscoveryMark,&frame);
    CommitDiscovery(&frame);
}

void AtlasWorld_Tick(void)
{
    if (AtlasWorld_IsActive())
    {
        s32 x, y;
        if (AtlasWorld_InCave())
        {
            sBedAtmospherePalettePending=FALSE;
            if (!ArePlayerFieldControlsLocked()) TickAtlasClock();
            DiscoverField();
            return;
        }
        AtlasSwim_Update();
        bool8 bed=AtlasSwim_Submerged();
        if (sBedVisible != bed)
        {
            if (AtlasWorld_Generation()>=40)
            {
                // Only native underwater BG palette banks are exchanged.
                // No saved palette buffer: the surface source is immutable.
                // Apply the existing field color-map after restoring it
                // so the surface's time/weather tint remains identical.
                LoadPalette(bed ? gAtlasUnderwaterPalettes40 : &gAtlasNaturePalettes[6][0],
                            6*16,6*16*sizeof(u16));
                if (AtlasWorld_Generation()>=46)
                {
                    // Regional weather remains saved on the surface. The native
                    // weather task owns all effect teardown and new bubble FX.
                    SetNextWeather(bed ? WEATHER_UNDERWATER_BUBBLES : GetSavedWeather());
                    sBedAtmospherePalettePending=TRUE;
                }
                else ApplyWeatherColorMapToPals(6,6);
            }
            // A synchronous full redraw can span a VBlank boundary. Publish
            // completion only after all 1024 buffer entries have been drawn.
            // The normal scheduled BG DMA then publishes them to VRAM.
            DrawWholeMapView();
            sBedVisible = bed;
        }
        if (sBedAtmospherePalettePending && !gPaletteFade.active
            && gWeatherPtr->palProcessingState!=WEATHER_PAL_STATE_SCREEN_FADING_IN
            && gWeatherPtr->palProcessingState!=WEATHER_PAL_STATE_SCREEN_FADING_OUT)
        {
            // Apply both field and OBJ colors, even when the surface weather
            // target gamma is already zero. Native fades retain ownership.
            ApplyWeatherColorMapToPals(0,16);
            ApplyWeatherColorMapToPals(16,16);
            sBedAtmospherePalettePending=FALSE;
        }
        AtlasStream_Tick(ReadCoord(VAR_ATLAS_CHUNK_X_LOW), ReadCoord(VAR_ATLAS_CHUNK_Y_LOW), gSaveBlock1Ptr->pos.x, gSaveBlock1Ptr->pos.y);
        AtlasWorld_GetPosition(&x, &y);
        if (!ArePlayerFieldControlsLocked())
        {
            TickAtlasClock();
            // One cheap macro query per second, without touching hydrology.
            // Let the engine finish/release its previous effect normally.
            if (++sAtlasWeatherCadence>=60 && gAtlasPlanReady)
            {
                u8 weather=AtlasWeather_Native(AtlasWeather_Regional(&gSaveBlock3Ptr->atlas,x,y));
                sAtlasWeatherCadence=0;
                if (GetSavedWeather()!=weather)
                {
                    if (AtlasWorld_UnderwaterAtmosphere()) SetSavedWeather(weather);
                    else SetWeather(weather);
                }
            }
        }
        DiscoverField();
    }
}
void AtlasWorld_Move(u8 direction)
{
    s32 x = ReadCoord(VAR_ATLAS_CHUNK_X_LOW), y = ReadCoord(VAR_ATLAS_CHUNK_Y_LOW);
    /* Malformed saved chunks must not overflow signed increments before
     * existing longitude wrap and terrain landing recovery. */
    if (direction == CONNECTION_NORTH && y > (-2147483647 - 1)) y--;
    if (direction == CONNECTION_SOUTH && y < 2147483647) y++;
    if (direction == CONNECTION_WEST && x > (-2147483647 - 1)) x--;
    if (direction == CONNECTION_EAST && x < 2147483647) x++;
    if (x >= ATLAS_WORLD_SIZE / 20) x = 0;
    if (x < 0) x = ATLAS_WORLD_SIZE / 20 - 1;
    WriteCoord(VAR_ATLAS_CHUNK_X_LOW, x);
    WriteCoord(VAR_ATLAS_CHUNK_Y_LOW, y);
}
void AtlasWorld_NewGame(void)
{
    u32 seed = ((u32)Random() << 16) ^ Random() ^ gMain.vblankCounter1;
    u8 generation=*(const volatile u8 *)&sAtlasNewGameGeneration;
    if (generation<ATLAS_GENERATION_LEGACY || generation>ATLAS_GENERATION_VERSION)
        generation=ATLAS_GENERATION_VERSION;
    sCaveStepNeedsRelease=FALSE;
    ResetDivePresentation(generation);
    AtlasStream_Reset();
    ResetDiscovery();
    VarSet(VAR_ATLAS_CAVE_ANCHOR, 0);
    WriteCoord(VAR_ATLAS_SEED_LOW, seed);
    AtlasDuel_Reset();
    AtlasBehavior_ResetRideTrust();
    AtlasState_Init(&gSaveBlock3Ptr->atlas, seed);
    VarSet(VAR_ATLAS_GENERATION, generation);
    gAtlasGeoStatus = 0;
    AtlasWorld_SetGeneration(generation);
    VarSet(VAR_ATLAS_MAGIC, ATLAS_SAVE_MAGIC);
    StringCopy(gSaveBlock2Ptr->playerName, sPlayerName);
    gSaveBlock2Ptr->playerGender = 0;
    FlagSet(FLAG_SYS_B_DASH);
}
u32 AtlasWorld_ReadSeed(void)
{
    return (u32)ReadCoord(VAR_ATLAS_SEED_LOW);
}
bool8 AtlasWorld_RestoreGeneration(void)
{
    // Treat a held direction from the Continue screen as the old gesture.
    sCaveStepNeedsRelease=TRUE;
    AtlasBehavior_ResetRideTrust();
    ResetDiscovery();
    ResetDivePresentation(VarGet(VAR_ATLAS_GENERATION));
    return AtlasWorld_SetGeneration(VarGet(VAR_ATLAS_GENERATION));
}
void AtlasWorld_FinishNewGame(void)
{
    s32 x = 8, y = 8;
    AtlasTerrain_FindNewGameSpawn(&x, &y);
    WriteCoord(VAR_ATLAS_CHUNK_X_LOW, AtlasTerrain_FloorDiv(x, 20));
    WriteCoord(VAR_ATLAS_CHUNK_Y_LOW, AtlasTerrain_FloorDiv(y, 20));
    VarSet(VAR_ATLAS_MAGIC, ATLAS_SAVE_MAGIC);
    SetWarpDestination(MAP_GROUP(MAP_ATLAS_WORLD), MAP_NUM(MAP_ATLAS_WORLD), WARP_ID_NONE,
        x - AtlasTerrain_FloorDiv(x, 20) * 20, y - AtlasTerrain_FloorDiv(y, 20) * 20);
    WarpIntoMap();
}
void AtlasWorld_GetPosition(s32 *x, s32 *y)
{
    s64 worldX = (s64)ReadCoord(VAR_ATLAS_CHUNK_X_LOW) * ATLAS_CHUNK_SIZE + gSaveBlock1Ptr->pos.x;
    s64 worldY = (s64)ReadCoord(VAR_ATLAS_CHUNK_Y_LOW) * ATLAS_CHUNK_SIZE + gSaveBlock1Ptr->pos.y;

    /* Corrupt saved chunks must not overflow before landing repair can run.
     * Saturation only makes composition defined; it does not validate a save. */
    if (worldX > 2147483647LL)
        worldX = 2147483647LL;
    else if (worldX < (-2147483647LL - 1))
        worldX = -2147483647LL - 1;
    if (worldY > 2147483647LL)
        worldY = 2147483647LL;
    else if (worldY < (-2147483647LL - 1))
        worldY = -2147483647LL - 1;

    *x = (s32)worldX;
    *y = (s32)worldY;
}
static void ReloadAt(s32 localX, s32 localY)
{
    ResetDiscovery();
    ResetDivePresentation(AtlasWorld_Generation());
    AtlasStream_Reset();
    SetWarpDestination(MAP_GROUP(MAP_ATLAS_WORLD), MAP_NUM(MAP_ATLAS_WORLD), WARP_ID_NONE, localX, localY);
    WarpIntoMap();
    gFieldCallback = FieldCB_WarpExitFadeFromBlack;
    SetMainCallback2(CB2_LoadMap);
}

bool8 AtlasWorld_TryCaveStep(u8 direction,bool8 mayStep)
{
    if (!AtlasCave_StepIntent(&sCaveStepNeedsRelease,direction==DIR_NORTH,mayStep)
        || !AtlasWorld_IsActive() || AtlasWorld_Generation()<30 || AtlasMount_Active()
        || AtlasSwim_Submerged() || ArePlayerFieldControlsLocked()
        || gPlayerAvatar.preventStep || !(gPlayerAvatar.flags&PLAYER_AVATAR_FLAG_ON_FOOT)
        || (gPlayerAvatar.flags&PLAYER_AVATAR_FLAG_FORCED_MOVE)
        || gPlayerAvatar.tileTransitionState==T_TILE_TRANSITION
        || gPlayerAvatar.objectEventId>=OBJECT_EVENTS_COUNT)return FALSE;
    const struct ObjectEvent *p=&gObjectEvents[gPlayerAvatar.objectEventId];
    if (!p->active || !p->isPlayer || p->frozen || p->facingDirection!=DIR_NORTH
        || (p->heldMovementActive && !p->heldMovementFinished)
        || p->singleMovementActive
        || p->currentCoords.x!=p->previousCoords.x || p->currentCoords.y!=p->previousCoords.y
        || (u16)gSaveBlock1Ptr->pos.x>=ATLAS_CHUNK_SIZE || (u16)gSaveBlock1Ptr->pos.y>=ATLAS_CHUNK_SIZE
        || p->currentCoords.x!=gSaveBlock1Ptr->pos.x+MAP_OFFSET
        || p->currentCoords.y!=gSaveBlock1Ptr->pos.y+MAP_OFFSET
        || !gBackupMapLayout.map || gBackupMapLayout.width!=35 || gBackupMapLayout.height!=34)
        return FALSE;
    s16 gx=p->currentCoords.x,gy=p->currentCoords.y;
    if (MapGridGetCollisionAt(gx,gy))return FALSE;
    u16 portal=MapGridGetMetatileIdAt(gx,gy-1);
    s32 x,y;
    if (AtlasWorld_InCave())
    {
        s32 localX,localY;
        if (portal!=ATLAS_CAVE_LADDER || !MapGridGetCollisionAt(gx,gy-1)
            || !AtlasWorld_GetCavePosition(&x,&y,&localX,&localY)
            || localX!=ATLAS_CAVE_ENTRY_X || localY!=ATLAS_CAVE_ENTRY_Y)
            return FALSE;
        // Preserve the exact surface landing of this save's original cave.
        if (y<=-ATLAS_WORLD_HALF_HEIGHT
            || (AtlasTerrain_Tile(x,y-1)&1023)!=ATLAS_CAVE_MOUTH
            || (AtlasTerrain_Tile(x,y)&0xC00))return FALSE;
        sCaveStepNeedsRelease=TRUE;
        VarSet(VAR_ATLAS_CAVE_ANCHOR,0);
        AtlasWorld_Teleport(x,y);
        return TRUE;
    }
    if (portal!=ATLAS_CAVE_MOUTH || !MapGridGetCollisionAt(gx,gy-1)
        || AtlasSwim_RequiresStroke(gx,gy))return FALSE;
    u16 entry,semantic;
    // Only a ready native surface pair can enter a cave. Stale stream art,
    // pending apron, a fake mouth on dry ground or a mismatched world key
    // must not create a saved anchor for a different entrance.
    if (!AtlasStream_ReadLocalSemantics(gBackupMapLayout.map,gx,gy,&entry,&semantic)
        || (entry&0xC00) || (semantic&3)!=ATLAS_DRY
        || !AtlasStream_ReadLocalSemantics(gBackupMapLayout.map,gx,gy-1,&entry,&semantic)
        || (entry&1023)!=ATLAS_CAVE_MOUTH || !(entry&0xC00) || (semantic&3)!=ATLAS_DRY)
        return FALSE;
    AtlasWorld_GetPosition(&x,&y);
    if ((u32)x>=ATLAS_WORLD_WIDTH || y<=-ATLAS_WORLD_HALF_HEIGHT || y>=ATLAS_WORLD_HALF_HEIGHT
        || (AtlasTerrain_Tile(x,y-1)&1023)!=ATLAS_CAVE_MOUTH
        || (AtlasTerrain_Tile(x,y)&0xC00))return FALSE;
    sCaveStepNeedsRelease=TRUE;
    VarSet(VAR_ATLAS_CAVE_ANCHOR,1+gSaveBlock1Ptr->pos.x+20*gSaveBlock1Ptr->pos.y);
    ReloadAt(ATLAS_CAVE_ENTRY_X,ATLAS_CAVE_ENTRY_Y);
    return TRUE;
}

void AtlasWorld_Teleport(s32 x, s32 y)
{
    s32 cx,cy;
    /* Do not persist a latitude that the streamer will reject or perform
     * signed chunk/local arithmetic on malformed extreme coordinates. */
    if (y < -ATLAS_WORLD_HALF_HEIGHT || y >= ATLAS_WORLD_HALF_HEIGHT)
        return;
    x %= ATLAS_WORLD_WIDTH; if(x<0)x+=ATLAS_WORLD_WIDTH;
    cx = x/20; cy = AtlasTerrain_FloorDiv(y,20);
    WriteCoord(VAR_ATLAS_CHUNK_X_LOW,cx);WriteCoord(VAR_ATLAS_CHUNK_Y_LOW,cy);
    ReloadAt(x - cx * 20, y - cy * 20);
}
static bool8 SurfaceLandingWater(s32 x,s32 y)
{
    // Do not accept a bank with ordinary-water artwork at a real cascade.
    // Old saves keep their old physical rules.
    if (AtlasWorld_Generation() >= 37)
    {
        struct AtlasCell cell;
        AtlasTerrain_Sample(x,y,&cell);
        return !AtlasHydraulic_LandformRole(&cell) && AtlasSwim_Water(AtlasTiles_At(x,y,&cell));
    }
    return AtlasSwim_Water(AtlasTerrain_Tile(x,y));
}
void AtlasWorld_RepairLanding(void)
{
    s32 x,y,cx,cy;
    AtlasWorld_GetPosition(&x,&y);
    if (AtlasWorld_InCave())
    {
        SurfaceAnchor(&x, &y);
        if ((AtlasTerrain_Tile(x, y - 1) & 1023) == ATLAS_CAVE_MOUTH && !(AtlasTerrain_Tile(x,y) & 0xC00))
        {
            struct AtlasCave cave;
            AtlasCave_Generate(&cave, gAtlasWorldSeed, x, y);
            if (!AtlasCave_Open(&cave, gSaveBlock1Ptr->pos.x, gSaveBlock1Ptr->pos.y))
            {
                gSaveBlock1Ptr->pos.x = ATLAS_CAVE_ENTRY_X;
                gSaveBlock1Ptr->pos.y = ATLAS_CAVE_ENTRY_Y;
            }
            return;
        }
        // A damaged anchor must never trap the player below the surface.
        VarSet(VAR_ATLAS_CAVE_ANCHOR, 0);
    }
    // Continue can resume in open water. Leave repair of invalid positions,
    // hazardous tiles and broken cave anchors to the ordinary dry search.
    else if ((u16)gSaveBlock1Ptr->pos.x < ATLAS_CHUNK_SIZE && (u16)gSaveBlock1Ptr->pos.y < ATLAS_CHUNK_SIZE
             && x >= 0 && x < ATLAS_WORLD_WIDTH && y >= -ATLAS_WORLD_HALF_HEIGHT
             && y < ATLAS_WORLD_HALF_HEIGHT && SurfaceLandingWater(x,y))
        return;
    if(!AtlasTerrain_RepairLanding(&x,&y))return;
    /* A passable saved position may return unchanged with a negative or
     * out-of-world longitude. Keep saved chunk and local X canonical. */
    x %= ATLAS_WORLD_WIDTH;
    if (x < 0)
        x += ATLAS_WORLD_WIDTH;
    cx = x / ATLAS_CHUNK_SIZE;
    cy = AtlasTerrain_FloorDiv(y, ATLAS_CHUNK_SIZE);
    WriteCoord(VAR_ATLAS_CHUNK_X_LOW,cx);WriteCoord(VAR_ATLAS_CHUNK_Y_LOW,cy);
    gSaveBlock1Ptr->pos.x = x - cx * ATLAS_CHUNK_SIZE;
    /* The floor-division chunk product may underflow s32 for INT32_MIN. */
    gSaveBlock1Ptr->pos.y = (s32)((s64)y - (s64)cy * ATLAS_CHUNK_SIZE);
}
