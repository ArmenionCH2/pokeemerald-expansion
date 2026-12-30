/* Compile-only contract for the ARM layouts read by the mGBA harness.
 * Host structure alignment is not interchangeable with the GBA ABI. */
#include "global.h"
#include <stdbool.h>
#include "global.fieldmap.h"
#include "sprite.h"
#include "window.h"
#include "constants/flags.h"
#include "field_weather.h"
#include "atlas_geo.h"
#include "atlas_world.h"
#include "atlas_map_nav.h"
#include "atlas_field_internal.h"
#include "atlas_orchard.h"
#include "atlas_ride_trust.h"

#define OFFSET(type, field, expected) \
    _Static_assert(__builtin_offsetof(struct type, field) == expected, #type "." #field " ABI drift")
#define SIZE(type, expected) \
    _Static_assert(sizeof(struct type) == expected, #type " ABI drift")

_Static_assert(FLAG_HIDE_MAP_NAME_POPUP == 0x4000 && SPECIAL_FLAGS_START == 0x4000, "popup-only fixture bit drift");
SIZE(AtlasMapPin, 20);
SIZE(AtlasMapCueTracker, 44);
OFFSET(AtlasMapCueTracker, valid, 41);
SIZE(Window, 12);
OFFSET(Window, tileData, 8);
OFFSET(WindowTemplate, tilemapLeft, 1);
OFFSET(WindowTemplate, width, 3);
OFFSET(WindowTemplate, height, 4);
OFFSET(WindowTemplate, baseBlock, 6);
SIZE(SpeciesInfo, 264);
OFFSET(SpeciesInfo, speciesName, 44);
OFFSET(SpeciesInfo, height, 62); // packed 16-bit natDexNum immediately precedes it
OFFSET(SaveBlock1, dexSeen, 13720);
OFFSET(SaveBlock1, dexCaught, 13849);
_Static_assert(sizeof(((struct SaveBlock1 *)0)->dexSeen) == 129, "save dex flag width");
SIZE(LevelUpMove, 4);
OFFSET(LevelUpMove, level, 2);
SIZE(AtlasActorAdmissionSlot, 28);
OFFSET(AtlasActorAdmissionSlot, generation, 16);
OFFSET(AtlasActorAdmissionSlot, binding, 20);
OFFSET(AtlasActorAdmissionSlot, localId, 24);
OFFSET(AtlasActorAdmissionSlot, state, 25);
OFFSET(AtlasActorAdmissionSlot, bound, 26);
SIZE(ObjectEvent, 36);
OFFSET(ObjectEvent, initialCoords, 0x0c);
OFFSET(ObjectEvent, range, 0x19);
OFFSET(ObjectEvent, currentCoords, 0x10);
OFFSET(ObjectEvent, previousCoords, 0x14);
OFFSET(ObjectEvent, spriteId, 0x23);
OFFSET(ObjectEvent, movementActionId, 0x1c);
OFFSET(PlayerAvatar, tileTransitionState, 3);
OFFSET(BackupMapLayout, map, 8);
_Static_assert(T_TILE_TRANSITION == 1 && ATLAS_DRY == 0, "Study presentation observer semantics");
SIZE(Sprite, 0x44);
SIZE(SpriteFrameImage, 8);
OFFSET(Sprite, images, 0x0c);
OFFSET(Sprite, sheetTileStart, 0x40);
OFFSET(Sprite, callback, 0x1c);
OFFSET(Sprite, data, 0x2e);
OFFSET(Sprite, x, 0x20);
OFFSET(Sprite, y, 0x22);
OFFSET(Sprite, y2, 0x26);
SIZE(Brain, 28);
OFFSET(Brain, seenX, 12);
OFFSET(Brain, seenY, 16);
OFFSET(Brain, noise, 20);
OFFSET(Brain, sight, 21);
OFFSET(Brain, fear, 22);
OFFSET(Brain, temper, 23);
OFFSET(Brain, intent, 26);
SIZE(AtlasIntent, 2);
SIZE(AtlasCall, 8);
OFFSET(AtlasCall, audience, 4);
OFFSET(AtlasCall, kind, 6);
OFFSET(AtlasCall, remaining, 7);
SIZE(AtlasRelations, 36);
SIZE(Relation, 4);
OFFSET(Relation, calm, 0);
OFFSET(Relation, wary, 2);
OFFSET(Relation, greet, 3);
SIZE(AtlasBonds, 100);
SIZE(AtlasBond, 6);
OFFSET(AtlasBond, observer, 0);
OFFSET(AtlasBond, peer, 1);
OFFSET(AtlasBond, memory, 2);
SIZE(AtlasTrack, 24);
OFFSET(AtlasTrack, homeX, 0);
OFFSET(AtlasTrack, homeY, 4);
OFFSET(AtlasTrack, x, 8);
OFFSET(AtlasTrack, y, 12);
OFFSET(AtlasTrack, species, 16);
OFFSET(AtlasTrack, live, 22);
OFFSET(AtlasRoam, count, 1201);
OFFSET(AtlasRoam, phase, 1202);
// The new per-call facing uses an existing alignment byte.
SIZE(AtlasFarmView, 52);
OFFSET(AtlasFarmView, facing, 10);
OFFSET(AtlasFarmView, activityPhase, 11);
OFFSET(AtlasFarmView, patchX, 12);

SIZE(AtlasActorHandle, 8);
SIZE(AtlasAction, 12);
OFFSET(AtlasAction, steps, 4);
OFFSET(AtlasAction, missed, 5);
OFFSET(AtlasAction, aimX, 7);
OFFSET(AtlasAction, aimY, 8);
OFFSET(AtlasAction, targetsSupport, 9);
SIZE(AtlasDuel, 96);
OFFSET(AtlasDuel, active, 20);
OFFSET(AtlasDuel, kind, 21);
OFFSET(AtlasDuel, notice, 22);
OFFSET(AtlasDuel, noticeTicks, 23);
OFFSET(AtlasDuel, action, 24);
OFFSET(AtlasDuel, learnedPair, 49);
OFFSET(AtlasDuel, elapsed, 50);
OFFSET(AtlasDuel, dodgeCooldown, 52);
OFFSET(AtlasDuel, support, 60);
OFFSET(AtlasSupport, action, 8);
OFFSET(AtlasSupport, active, 22);
OFFSET(AtlasSupport, side, 23);
OFFSET(AtlasSupport, learned, 26);
_Static_assert(DUEL_GUARD != DUEL_BLOCK, "Guard and block are distinct phases");

/* Exported v3 journal byte layout observed by map-revamp native tour. */
#include "atlas_state.h"
SIZE(AtlasSaveState, 1456);
OFFSET(AtlasSaveState, magic, 0);
OFFSET(AtlasSaveState, seed, 4);
OFFSET(AtlasSaveState, seconds, 8);
OFFSET(AtlasSaveState, version, 12);
OFFSET(AtlasSaveState, frames, 14);
OFFSET(AtlasSaveState, count, 15);
OFFSET(AtlasSaveState, journal, 16);

OFFSET(SaveBlock1, vars, 0x139c);
OFFSET(SaveBlock1, pos, 0);

// Native underwater weather observer: read-only regional persistence and
// actual weather publication must use the ARM layout rather than host ABI.
OFFSET(SaveBlock1, weather, 0x2e);
OFFSET(Weather, currWeather, 528);
OFFSET(Weather, nextWeather, 529);
OFFSET(Weather, weatherChangeComplete, 531);

// Actual native GEO result coordinates, node and menu selection.
OFFSET(AtlasGeoResult, x, 0);
OFFSET(AtlasGeoResult, y, 4);
OFFSET(AtlasGeoResult, node, 10);
OFFSET(AtlasGeoResult, type, 12);
OFFSET(SaveBlock1, objectEvents, 0xa30);

/* Mountain climate witness reads the immutable native macro plan. */
#include "atlas_plan.h"
SIZE(AtlasPlanNode, 12);
OFFSET(AtlasPlanNode, height, 8);
OFFSET(AtlasPlanNode, rain, 9);
OFFSET(AtlasPlanNode, humidity, 10);

#include "atlas_water_food.h"
SIZE(AtlasWaterFoodSite, 12);
OFFSET(AtlasWaterFoodSite, remaining, 8);
OFFSET(AtlasWaterFoodSite, layer, 10);
SIZE(AtlasWaterFood, 104);
_Static_assert(ATLAS_CUE_AQUATIC==3 && ATLAS_CUE_SURFACE_AQUATIC==5, "native meal cue ABI");

/* Controlled trust-cache fixture uses only these actual linked layouts. */
SIZE(AtlasRideTrustEntry,20);
OFFSET(AtlasRideTrustEntry,key,0);
OFFSET(AtlasRideTrustEntry,points,16);
OFFSET(AtlasRideTrustEntry,cooldown,17);
OFFSET(AtlasRideTrustEntry,apart,18);
OFFSET(AtlasRideTrustEntry,age,19);
SIZE(AtlasRideTrust,88);
OFFSET(AtlasRideTrust,entries,0);
OFFSET(AtlasRideTrust,seed,80);
OFFSET(AtlasRideTrust,version,84);
