#include "global.h"
#include "atlas_world.h"
#include "atlas_cave.h"
#include "atlas_discovery.h"
#include "atlas_map_nav.h"
#include "atlas_mount.h"
#include "fieldmap.h"
#include "string_util.h"
#include "atlas_plan.h"
#include "atlas_place.h"
#include "atlas_greeting_feedback.h"
#include "atlas_region.h"
#include "atlas_volcano.h"
#include "script.h"
#include "event_data.h"
#include "constants/flags.h"
#include "map_name_popup.h"
#include "constants/characters.h"

static EWRAM_DATA struct AtlasPlaceTracker sAtlasPlaceTracker = {0};
static EWRAM_DATA struct AtlasPlace sPlace = {0};
static EWRAM_DATA s32 sX = 0, sY = 0;
static EWRAM_DATA u8 sCadence = 0, sPending = 0;
static EWRAM_DATA u16 sLastDoor = 0;
static const u8 sEnter[] = _("Walk up to enter");
static const u8 sClimb[] = _("Walk up to climb");
static EWRAM_DATA bool8 sPositionValid = FALSE;
static EWRAM_DATA u8 sAtlasLocationPopup[ATLAS_PLACE_NAME_BYTES] = {0};
static EWRAM_DATA struct AtlasMapCueTracker sGuideTracker = {0};
static EWRAM_DATA bool8 sGuideRequested = FALSE;
static EWRAM_DATA u8 sGuidePopup = ATLAS_MAP_CUE_NONE;
static const u8 *const sGuideDirections[] = {COMPOUND_STRING("N"), COMPOUND_STRING("NE"),
    COMPOUND_STRING("E"), COMPOUND_STRING("SE"), COMPOUND_STRING("S"),
    COMPOUND_STRING("SW"), COMPOUND_STRING("W"), COMPOUND_STRING("NW")};

bool8 AtlasLocation_RequestGuide(void)
{
    if (!AtlasWorld_IsActive() || !gSaveBlock1Ptr || !gSaveBlock3Ptr || AtlasMount_Active()
        || gSaveBlock1Ptr->registeredItem != ITEM_NONE
        || AtlasMapNav_Selected(&gSaveBlock3Ptr->atlas) == ATLAS_PIN_NONE)
        return FALSE;
    sGuideRequested = TRUE;
    return TRUE;
}

// The map owns its own windows here; ordinary field entry already hid
// the old popup. A deliberate selection (including reselecting the same
// pin) or clear discards transient field state, not the saved marker.
void AtlasLocation_PinChanged(void)
{
    sGuideTracker.valid = FALSE;
    sGuideRequested = FALSE;
    sGuidePopup = ATLAS_MAP_CUE_NONE;
}

static void ClearGuidePopup(void)
{
    if (sGuidePopup != ATLAS_MAP_CUE_NONE && IsMapNamePopupActive())
        HideMapNamePopUpWindow();
    sGuidePopup = ATLAS_MAP_CUE_NONE;
}

void AtlasLocation_ObservePin(const struct AtlasDiscoverySite *site)
{
    if (ArePlayerFieldControlsLocked() || !gSaveBlock3Ptr) return;
    // No extra direction/distance computation for a stationary player or
    // unselected marker. The discovery caller has already validated the
    // actual occupied tile and layer; cue code never changes discovery.
    struct AtlasMapPin point;
    if (site) point = (struct AtlasMapPin){site->x,site->y,site->caveX,site->caveY,site->layer};
    struct AtlasMapGuide guide;
    u8 event = AtlasMapNav_UpdateCue(&gSaveBlock3Ptr->atlas, site ? &point : NULL,
                                  sGuideRequested, &sGuideTracker, &guide);
    if (event == ATLAS_MAP_CUE_NONE) return;
    if (event == ATLAS_MAP_CUE_CLEAR)
    {
        ClearGuidePopup();
        sGuideRequested = FALSE;
        return;
    }
    if (event == ATLAS_MAP_CUE_MOVED)
    {
        // Distances are snapshots, never stale running totals. The arrival
        // notification names an event that already happened, so it may finish.
        if (sGuidePopup == ATLAS_MAP_CUE_SNAPSHOT) ClearGuidePopup();
        return;
    }
    sGuideRequested = FALSE;
    if (IsMapNamePopupActive()) HideMapNamePopUpWindow();
    if (event == ATLAS_MAP_CUE_ARRIVAL)
        StringCopy(sAtlasLocationPopup, COMPOUND_STRING("Pin reached!"));
    else if (guide.status == ATLAS_MAP_GUIDE_OTHER_LAYER)
        StringCopy(sAtlasLocationPopup, COMPOUND_STRING("Pin: change layer"));
    else if (guide.status == ATLAS_MAP_GUIDE_OTHER_CAVE)
        StringCopy(sAtlasLocationPopup, COMPOUND_STRING("Pin: leave cave"));
    else if (guide.status == ATLAS_MAP_GUIDE_RETURN && guide.bearing == ATLAS_MAP_BEARING_HERE)
        StringCopy(sAtlasLocationPopup, COMPOUND_STRING("Ladder: walk up"));
    else if (guide.status == ATLAS_MAP_GUIDE_ENTRANCE && guide.bearing == ATLAS_MAP_BEARING_HERE)
        StringCopy(sAtlasLocationPopup, COMPOUND_STRING("At cave entrance"));
    else
    {
        u8 *end = StringCopy(sAtlasLocationPopup, guide.status == ATLAS_MAP_GUIDE_ENTRANCE
                           ? COMPOUND_STRING("Cave ") : guide.status == ATLAS_MAP_GUIDE_RETURN
                           ? COMPOUND_STRING("Exit ") : COMPOUND_STRING("Pin "));
        end = StringCopy(end, sGuideDirections[guide.bearing]);
        end = StringCopy(end, COMPOUND_STRING(" "));
        end = ConvertIntToDecimalStringN(end, guide.distance, STR_CONV_MODE_LEFT_ALIGN, 8);
        StringCopy(end, guide.distance == 1 ? COMPOUND_STRING(" tile")
                        : guide.distance < 100000 ? COMPOUND_STRING(" tiles") : COMPOUND_STRING("t"));
    }
    ShowMapNamePopupImmediately();
    sGuidePopup = IsMapNamePopupActive() ? event : ATLAS_MAP_CUE_NONE;
}

static const u8 sGreetingAccepted[] = _("Greeted! Visit later");
static const u8 sGreetingSpace[] = _("Give it some room");
static const u8 sGreetingLater[] = _("Visit another time");
static const u8 sFirstAid[] = _("Gave first aid!");
_Static_assert(sizeof(sFirstAid) <= ATLAS_PLACE_NAME_BYTES, "First aid caption must fit");
static const u8 sPlantTended[] = _("Tended wild plant!");
static const u8 sPlantAlready[] = _("Already tended");
static const u8 sPlantRooting[] = _("Let it take root");
static const u8 sPlantRipening[] = _("Leave it to ripen");
_Static_assert(sizeof(sGreetingAccepted) <= ATLAS_PLACE_NAME_BYTES, "Greeting caption must fit");
_Static_assert(sizeof(sGreetingSpace) <= ATLAS_PLACE_NAME_BYTES, "Greeting caption must fit");
_Static_assert(sizeof(sGreetingLater) <= ATLAS_PLACE_NAME_BYTES, "Greeting caption must fit");
_Static_assert(sizeof(sPlantTended) <= ATLAS_PLACE_NAME_BYTES, "Plant caption must fit");
_Static_assert(sizeof(sPlantAlready) <= ATLAS_PLACE_NAME_BYTES && sizeof(sPlantRooting) <= ATLAS_PLACE_NAME_BYTES
    && sizeof(sPlantRipening) <= ATLAS_PLACE_NAME_BYTES, "Plant contact captions must fit");

static bool8 FieldFeedbackReady(void)
{
    return AtlasWorld_IsActive() && gAtlasPlanReady && !AtlasWorld_InCave()
        && !AtlasMount_Active() && !ArePlayerFieldControlsLocked()
        && !FlagGet(FLAG_HIDE_MAP_NAME_POPUP);
}

static bool8 FieldGuideBusy(void)
{
    return sGuideRequested || sGuidePopup != ATLAS_MAP_CUE_NONE;
}

void AtlasLocation_GreetingFeedback(enum AtlasRideTrustResult result, bool8 dryContact)
{
    // Do not interrupt an environmental label, cave hint, selected-pin
    // snapshot or arrival. The original emotion remains the fallback.
    enum AtlasGreetingCue cue = AtlasGreetingFeedback_Select(result, dryContact,
        FieldFeedbackReady(), IsMapNamePopupActive(), FieldGuideBusy());
    if (cue == ATLAS_GREETING_CUE_NONE)
        return;

    StringCopy(sAtlasLocationPopup, cue == ATLAS_GREETING_CUE_ACCEPTED ? sGreetingAccepted
        : cue == ATLAS_GREETING_CUE_SPACE ? sGreetingSpace : sGreetingLater);
    ShowMapNamePopupImmediately();
}

// Receipt of the actual successful native first-aid transaction. No
// new action, consent inference, guide reset, or queued presentation.
void AtlasLocation_FirstAidFeedback(bool8 dryContact)
{
    if (!dryContact || !AtlasFieldFeedback_CanShow(FieldFeedbackReady(),IsMapNamePopupActive(),FieldGuideBusy()))
        return;
    StringCopy(sAtlasLocationPopup,sFirstAid);
    ShowMapNamePopupImmediately();
}

// An actual success or a denied contact with a live growing plant. No
// new action, state, retry or popup queue; no internal timer is displayed.
void AtlasLocation_PlantCare(enum AtlasCropCareResult result)
{
    if (!AtlasFieldFeedback_CanShow(FieldFeedbackReady(),IsMapNamePopupActive(),FieldGuideBusy()))
        return;
    const u8 *caption;
    switch (result)
    {
    case ATLAS_CROP_CARE_TENDED: caption=sPlantTended; break;
    case ATLAS_CROP_CARE_ALREADY: caption=sPlantAlready; break;
    case ATLAS_CROP_CARE_ROOTING: caption=sPlantRooting; break;
    case ATLAS_CROP_CARE_RIPENING: caption=sPlantRipening; break;
    default: return;
    }
    StringCopy(sAtlasLocationPopup,caption);
    ShowMapNamePopupImmediately();
}

void AtlasLocation_Reset(void)
{
    memset(&sAtlasPlaceTracker, 0, sizeof(sAtlasPlaceTracker));
    sLastDoor = 0;
    memset(&sGuideTracker,0,sizeof(sGuideTracker));
    sGuideRequested = FALSE;
    sGuidePopup = ATLAS_MAP_CUE_NONE;
    sPositionValid = FALSE; sCadence = sPending = 0; sAtlasLocationPopup[0] = EOS;
}

u8 *AtlasLocation_PopupName(u8 *dest)
{
    unsigned i = 0;
    do {dest[i] = sAtlasLocationPopup[i];} while (sAtlasLocationPopup[i++] != EOS);
    return dest;
}

static void Encode(const char *text)
{
    unsigned i;
    for (i = 0; text[i] && i + 1 < sizeof(sAtlasLocationPopup); i++)
    {
        char c = text[i];
        sAtlasLocationPopup[i] = c >= 'A' && c <= 'Z' ? CHAR_A + c - 'A'
                  : c >= 'a' && c <= 'z' ? CHAR_a + c - 'a' : CHAR_SPACE;
    }
    sAtlasLocationPopup[i] = EOS;
}

void AtlasLocation_Tick(void)
{
    s32 x, y;
    unsigned level;
    if (!AtlasWorld_IsActive() || !gAtlasPlanReady || ArePlayerFieldControlsLocked()) return;
    // Sky coordinates are projected ground, never an occupied arrival.
    if (sGuideTracker.valid && AtlasMount_Sky()) AtlasLocation_ObservePin(NULL);
    if (sGuidePopup != ATLAS_MAP_CUE_NONE)
    {
        if (IsMapNamePopupActive()) return;
        sGuidePopup = ATLAS_MAP_CUE_NONE;
    }
    if (++sCadence < 12) return;
    sCadence = 0;
    if (AtlasWorld_Generation() >= 30)
    {
        bool8 cave = AtlasWorld_InCave();
        u16 door = MapGridGetMetatileIdAt(gSaveBlock1Ptr->pos.x + MAP_OFFSET,
                                         gSaveBlock1Ptr->pos.y + MAP_OFFSET - 1);
        if (door == (cave ? ATLAS_CAVE_LADDER : ATLAS_CAVE_MOUTH))
        {
            if (sLastDoor != door)
            {
                if (IsMapNamePopupActive()) { HideMapNamePopUpWindow(); return; }
                StringCopy(sAtlasLocationPopup, cave ? sClimb : sEnter);
                ShowMapNamePopup();
                sLastDoor = door;
            }
            return;
        }
        sLastDoor = 0;
        if (cave) return;
    }
    AtlasWorld_GetPosition(&x, &y);
    if (!sPositionValid || x != sX || y != sY)
    {
        struct AtlasCell cell;
        AtlasTerrain_Sample(x, y, &cell);
        sPositionValid = AtlasPlace_Identify(x, y, &cell, &sPlace);
        if (sPositionValid && cell.waterform==ATLAS_DRY && cell.landform!=ATLAS_COAST)
        {
            struct AtlasVolcano volcano;
            u8 region=AtlasRegion_At(x,y);
            if(cell.landform==ATLAS_BACKSWAMP)sPlace.kind=ATLAS_PLACE_BACKSWAMP;
            else if(cell.landform==ATLAS_LEVEE)sPlace.kind=ATLAS_PLACE_LEVEE;
            else if(cell.landform==ATLAS_CANYON)sPlace.kind=ATLAS_PLACE_CANYON;
            else if(AtlasVolcano_Sample(x,y,&volcano))
            {
                sPlace.kind=volcano.distance<volcano.radius/4?ATLAS_PLACE_CALDERA:ATLAS_PLACE_VOLCANO;
                AtlasPlace_SetLandmark(&sPlace,x,y);
            }
            else if(cell.landform==ATLAS_SINKHOLE)sPlace.kind=ATLAS_PLACE_SINKHOLE;
            else if(cell.landform==ATLAS_ROCK_COAST)sPlace.kind=ATLAS_PLACE_ROCK_COAST;
            else if(cell.landform==ATLAS_MESA)sPlace.kind=ATLAS_PLACE_MESA;
            else if(cell.landform==ATLAS_DUNE || cell.landform==ATLAS_DUNE_CREST)sPlace.kind=ATLAS_PLACE_DUNES;
            else if(AtlasWorld_Generation()>=17 && AtlasPlace_FloodplainGround(&cell))
                sPlace.kind=ATLAS_PLACE_FLOODPLAIN;
            else if(cell.landform==ATLAS_KNOLL)sPlace.kind=ATLAS_PLACE_LOW_HILLS;
            else if (region==ATLAS_REGION_PLATEAU) sPlace.kind=ATLAS_PLACE_PLATEAU;
            else if (region==ATLAS_REGION_VALLEY) sPlace.kind=ATLAS_PLACE_VALLEY;
            else if (region==ATLAS_REGION_RIDGE) sPlace.kind=ATLAS_PLACE_RIDGE;
        }
        if (sPositionValid && cell.waterform==ATLAS_DRY)
        {
            unsigned distance,direction;
            u8 watermask=0;
            // Read the resident stencil only. Even at a water-cache boundary,
            // announcing a shore must not synchronously prepare more terrain.
            for (distance=1;distance<=3 && !watermask;distance++)
            {
                static const s8 offsets[4][2]={{1,0},{-1,0},{0,1},{0,-1}};
                for (direction=0;direction<4;direction++)
                {
                    u16 semantic;
                    if (AtlasStream_ReadSemantics(x+offsets[direction][0]*(s32)distance,
                        y+offsets[direction][1]*(s32)distance,&semantic) && (semantic&3))
                        watermask|=1<<(semantic&3);
                }
            }
            AtlasPlace_ApplyShore(&sPlace,watermask);
            if(sPlace.kind==ATLAS_PLACE_LAKE)AtlasPlace_SetLandmark(&sPlace,x,y);
            if(sPlace.kind==ATLAS_PLACE_COAST && cell.landform==ATLAS_ROCK_COAST)sPlace.kind=ATLAS_PLACE_SEA_CLIFF;
            if(sPlace.kind==ATLAS_PLACE_RIVER && AtlasWater_DistributaryNear(x,y,4))
                sPlace.kind=ATLAS_PLACE_DISTRIBUTARY;
            else if(sPlace.kind==ATLAS_PLACE_RIVER && AtlasWater_CreekNear(x,y,4))
                sPlace.kind=AtlasWater_HeadwaterNear(x,y,4)?ATLAS_PLACE_HEADWATER:ATLAS_PLACE_CREEK;
            if(sPlace.kind==ATLAS_PLACE_RIVER)AtlasPlace_SetLandmark(&sPlace,x,y);
        }
        sX = x; sY = y;
    }
    if (!sPositionValid) return;
    u8 changed=AtlasPlace_Update(&sAtlasPlaceTracker, &sPlace);
    if (changed && IsMapNamePopupActive()) HideMapNamePopUpWindow();
    sPending |= changed;
    // Do not drain an old area's queued labels while a new destination is
    // being debounced, especially after a developer teleport or map return.
    if (!sAtlasPlaceTracker.initialized
     || sPlace.landmass!=sAtlasPlaceTracker.previous.landmass
     || sPlace.basin!=sAtlasPlaceTracker.previous.basin
     || sPlace.kind!=sAtlasPlaceTracker.previous.kind
     || sPlace.landmark!=sAtlasPlaceTracker.previous.landmark) return;
    if (IsMapNamePopupActive()) return;
    for (level = 0; level < 3; level++)
    {
        char name[ATLAS_PLACE_NAME_BYTES];
        if (!(sPending & (1 << level))) continue;
        sPending &= ~(1 << level);
        if (level == 2 && sAtlasPlaceTracker.previous.kind == ATLAS_PLACE_OCEAN) continue;
        if (!AtlasPlace_Name(&sAtlasPlaceTracker.previous, level, name)) continue;
        Encode(name); ShowMapNamePopup(); return;
    }
}
