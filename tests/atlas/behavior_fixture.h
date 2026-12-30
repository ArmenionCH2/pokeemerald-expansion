// Mirror only native fields used by the wildlife adapter. Actual movement
// animation and the native collision engine require the emulator.
#include "global.h"
#include <assert.h>
#include <stdio.h>
#define GUARD_EVENT_OBJECT_MOVEMENT_H
#define GUARD_FIELDMAP_H
#define GUARD_WEATHER_H
static u8 localWeather;
static u8 GetCurrentWeather(void) { return localWeather; }
#define GUARD_SCRIPT_H
#define GUARD_SPRITE_H
#define GUARD_CONSTANTS_EVENT_OBJECT_MOVEMENT_H
enum { DIR_NONE, DIR_SOUTH, DIR_NORTH, DIR_WEST, DIR_EAST };
enum { T_NOT_MOVING, T_TILE_TRANSITION, T_TILE_CENTER };
enum { MOVEMENT_TYPE_NONE, COLLISION_NONE = 0, PLAYER_AVATAR_FLAG_ON_FOOT = 1,
       PLAYER_AVATAR_FLAG_FORCED_MOVE = 64, PLAYER_AVATAR_FLAG_DASH = 128,
       OBJECT_EVENTS_COUNT = 16, MAX_SPRITES = 64 };
static struct ObjectEvent {
    int active, localId, mapNum, mapGroup, spriteId, movementType, facingDirection, isPlayer;
    int frozen, heldMovementActive, heldMovementFinished, singleMovementActive, inanimate, directionOverwrite;
    struct { int x, y; } currentCoords, previousCoords;
} gObjectEvents[OBJECT_EVENTS_COUNT];
static struct Sprite { int inUse, data[8], x2, y2; } gSprites[MAX_SPRITES];
static struct { int objectEventId, flags, tileTransitionState; } gPlayerAvatar;
static struct { u16 *map; } gBackupMapLayout;
static int wall, locked, flower, waterColumn, landCover, landCoverY;
#ifndef ATLAS_MEETING_TEST
static int closed, openField, narrowLane;
#endif
static s32 longitude;
static int MapGridGetCollisionAt(int x, int y) { return (wall && x == 11) || (waterColumn && x == waterColumn); }
static u16 MapGridGetMetatileIdAt(int x, int y) { return waterColumn && x == waterColumn ? 512 : flower && x == 11 && y == 10 ? 378 : 0; }
#ifdef ATLAS_MEETING_TEST
static int GetCollisionInDirection(struct ObjectEvent *a, int dir);
#else
static int GetCollisionInDirection(struct ObjectEvent *a, int dir) { return closed || (narrowLane && (dir==DIR_NORTH || dir==DIR_SOUTH)) || (!openField && dir != DIR_WEST); }
#endif
static int GetWalkFastMovementAction(int dir) { return 16 + dir; }
static int GetWalkNormalMovementAction(int dir) { return 8 + dir; }
static int GetFaceDirectionMovementAction(int dir) { return dir; }
static int ArePlayerFieldControlsLocked(void) { return locked; }
#include "constants/species.h"
// Expansion implements this accessor against its species table. Mirror a
// few actual values for the controlled host scenarios; not a production table.
static u32 GetSpeciesBaseSpeed(enum Species species)
{
    switch(species) {
    case SPECIES_ZIGZAGOON:return 60;
    case SPECIES_GEODUDE:return 20;
    case SPECIES_WINGULL:return 85;
#ifdef ATLAS_FLEE_NATIVE_TEST
    case SPECIES_SOBBLE:return 70;
    case SPECIES_TAUROS:return 110;
    case SPECIES_TORKOAL:return 20;
    case SPECIES_MAGIKARP:return 80;
    case SPECIES_RHYHORN:return 25;
#endif
    default:return 50;
    }
}
#define GUARD_DATA_H
struct FollowerMessagePool { int unused; };
#include "constants/rtc.h"
u8 gTimeOfDay=TIME_MORNING; // neutral for historical host fixtures
#include "../../src/atlas_behavior.c"
#include "../../src/atlas_field_native.c"
#include "../../src/atlas_combat.c"
u32 gAtlasWorldSeed;
static int emote[ATLAS_ACTOR_ROSTER_CAPACITY];
static unsigned foodCues[ATLAS_CUE_COUNT],lastFoodSlot;
static s32 lastFoodX,lastFoodY;
void AtlasFood_Show(unsigned slot,u32 generation,s32 x,s32 y,enum AtlasFoodCue cue)
{
    assert((unsigned)cue<ATLAS_CUE_COUNT && AtlasBehavior_Owner(slot,generation));
    foodCues[cue]++;lastFoodX=x;lastFoodY=y;lastFoodSlot=slot;
}
void AtlasBehavior_Emote(unsigned slot, u32 generation, unsigned mood) { emote[slot] = mood + 1; }
// Native compiled learnsets are verified separately on ARM. These stand-ins
// keep the pure field tests independent of the full species table.
unsigned AtlasField_LearnedMoves(u16 s) {
    return s==SPECIES_MAREEP || s==SPECIES_PIKACHU?KNOWS_SPARK:s==SPECIES_TORKOAL?KNOWS_EMBER:
        s==SPECIES_CHIKORITA?KNOWS_LEAF:0;
}
bool8 AtlasField_MoveAffects(enum AtlasMove m,u16 s) {return m!=FIELD_THUNDER_SHOCK || s!=SPECIES_GEODUDE;}
static unsigned landEvents[ATLAS_LAND_COUNT];
void AtlasDuel_ShowLanding(unsigned slot,u32 gen,const struct AtlasAction *a,unsigned kind)
{
    assert(kind<ATLAS_LAND_COUNT && AtlasBehavior_Owner(slot,gen)); landEvents[kind]++;
}
void AtlasDuel_ShowShot(unsigned slot, u32 generation) {}
void AtlasDuel_ShowBar(unsigned slot, u32 generation) {}
static unsigned careFeedbackCalls,dryCareFeedbackCalls;
void AtlasLocation_FirstAidFeedback(bool8 dryContact)
{ careFeedbackCalls++;dryCareFeedbackCalls+=dryContact; }

static struct AtlasActorAdmissionRoster roster;
struct AtlasActorAdmissionRoster *AtlasActorRuntime_PeekRoster(void) { return &roster; }
#ifdef ATLAS_CROP_CARE_TEST
static bool8 careWorldActive=TRUE,careCave;
bool8 AtlasWorld_IsActive(void) { return careWorldActive; }
bool8 AtlasWorld_InCave(void) { return careCave; }
#else
bool8 AtlasWorld_IsActive(void) { return TRUE; }
bool8 AtlasWorld_InCave(void) { return FALSE; }
#endif
// Native wildlife ownership is tested separately. Exercise the adapter's
// existing habitat/collision policy in ordinary and retained-range cases.
static bool8 excursionRangeBlocked;
bool8 AtlasWildlife_ExcursionStepAllowed(unsigned slot,s16 x,s16 y)
{ return !excursionRangeBlocked; }

#ifdef ATLAS_CROP_CARE_TEST
static u16 careWorldGeneration=54;
u16 AtlasWorld_Generation(void) { return careWorldGeneration; }
#else
u16 AtlasWorld_Generation(void) { return 34; }
#endif
void AtlasWorld_GetPosition(s32 *x, s32 *y) { *x = longitude; *y = 10; }
static s8 edgeGrade;
static int gradeX,gradeY;
s8 AtlasStream_Grade(const u16 *map, s32 x, s32 y, s32 nx, s32 ny)
{ return nx==gradeX && ny==gradeY ? edgeGrade : 0; }

static bool8 staleRay;
static int opticOverride=-1, opticOverrideX, opticOverrideY;
u8 AtlasStream_SightTile(const u16 *map,s32 x,s32 y,bool8 dive)
{
    if (opticOverride>=0 && x==opticOverrideX && y==opticOverrideY) return opticOverride;
    if (staleRay || (unsigned)x>=35 || (unsigned)y>=34) return ATLAS_OPTIC_UNKNOWN;
    if (dive) return AtlasStream_SubmergedPassable(map,x,y)?ATLAS_OPTIC_OPEN:ATLAS_OPTIC_SOLID;
    if (MapGridGetCollisionAt(x,y) && !AtlasStream_Swimmable(map,x,y)) return ATLAS_OPTIC_SOLID;
    return MapGridGetMetatileIdAt(x,y)==METATILE_General_TallGrass?ATLAS_OPTIC_COVER:ATLAS_OPTIC_OPEN;
}
static bool8 staleWater, surfaceFord;
static int waterHoleY=-1;
bool8 AtlasStream_Swimmable(const u16 *map, s32 x, s32 y) { return !staleWater && waterColumn && x==waterColumn && y>=0 && y<34 && y!=waterHoleY && !wall; }
bool8 AtlasStream_Diveable(const u16 *map, s32 x, s32 y) { return AtlasStream_Swimmable(map,x,y); }
bool8 AtlasStream_SubmergedPassable(const u16 *map, s32 x, s32 y) { return AtlasStream_Diveable(map,x,y); }
u16 AtlasStream_Depth(const u16 *map, s32 x, s32 y) { return !surfaceFord && AtlasStream_Diveable(map,x,y) ? 3 : 0; }
u8 AtlasStream_LandFoodHabitat(const u16 *map,s32 x,s32 y) { return landCover && x==landCover && y==landCoverY && !MapGridGetCollisionAt(x,y) ? 6 : 0; }
static bool8 submerged;
bool8 AtlasSwim_Submerged(void) { return submerged; }
