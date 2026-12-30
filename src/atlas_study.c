#include "global.h"
#include <stdbool.h>
#include "atlas_study.h"
#include "atlas_cave_survey.h"
#include "atlas_study_motion.h"
#include "atlas_actor_runtime.h"
#include "atlas_field_internal.h"
#include "atlas_plan.h"
#include "atlas_world.h"
#include "atlas_swim.h"
#include "atlas_mount.h"
#include "field_player_avatar.h"
#include "fieldmap.h"
#include "pokemon.h"
#include "pokedex.h"
#include "sprite.h"
#include "string_util.h"
#include "constants/event_objects.h"
#include "constants/pokedex.h"
#include "constants/species.h"

static const u8 sLook[] = _("Species seen: {STR_VAR_2}\nFace it head-on, 1-3 tiles away.");
static const u8 sFlower[] = _("Wild flowers feed Pokémon.\nA can tend a growing flower.");
static const u8 sCave[] = _("Species seen: {STR_VAR_2}\nNo wildlife in sight here.");
static const u8 sFirst[] = _("First sighting: {STR_VAR_1}!\n{STR_VAR_3}");
static const u8 sKnown[] = _("You recognize {STR_VAR_1}.\n{STR_VAR_3}");
static const u8 sWatch[] = _("It's still. Wait quietly.");
static const u8 sAway[] = _("Moving away. Give it room.");
static const u8 sGreeting[] = _("If it stays, press A to greet.");
static const u8 sGreetingLater[] = _("Wait. Up close, try A to greet.");
static const u8 sMoving[] = _("Let it finish moving.");
static const u8 sHelp[] = _("If it stays, try A up close.");
static const u8 sInjury[] = _("It looks hurt. Give it room.");
static const u8 sDuel[] = _("Give the encounter some space.");

static const u8 sSurveyMapped[] = _("Mapped the view ahead.\nCheck WORLD MAP.");
static const u8 sSurveyKnown[] = _("This view is already mapped.\nTry another direction.");
static const u8 sSurveyBlocked[] = _("Can't see farther this way.\nTry another direction.");
static const u8 sSurveyRefused[] = _("Couldn't add to the map.\nExisting notes kept.");
static const u8 sSurveyUnavailable[] = _("Can't survey from here.\nTry a settled spot.");

static const u8 *StudyCave(void)
{
    switch(AtlasWorld_SurveyCave())
    {
    case ATLAS_CAVE_SURVEY_RECORDED:return sSurveyMapped;
    case ATLAS_CAVE_SURVEY_KNOWN:return sSurveyKnown;
    case ATLAS_CAVE_SURVEY_BLOCKED:return sSurveyBlocked;
    case ATLAS_CAVE_SURVEY_REFUSED:return sSurveyRefused;
    default:return sSurveyUnavailable;
    }
}

static const u8 *StudyHint(const u8 *hint)
{
    u16 count = gSaveBlock1Ptr ? GetNationalPokedexCount(FLAG_GET_SEEN) : 0;
    ConvertIntToDecimalStringN(gStringVar2, count, STR_CONV_MODE_LEFT_ALIGN, 4);
    return hint;
}

// Called only on an explicit menu choice. The roster scan is bounded to
// the live native slots. Never scan the habitat, remote records or save
// for a possible target. Retain no actor pointers across calls.
const u8 *AtlasStudy_RecordFacing(void)
{
    if (!gSaveBlock1Ptr || !AtlasWorld_IsActive())
        return StudyHint(sCave);
    if (AtlasWorld_InCave())
        return StudyCave();

    struct AtlasActorAdmissionRoster *roster = AtlasActorRuntime_PeekRoster();
    if (!roster || !gBackupMapLayout.map || gPlayerAvatar.objectEventId >= OBJECT_EVENTS_COUNT)
        return StudyHint(sLook);

    struct ObjectEvent *player = &gObjectEvents[gPlayerAvatar.objectEventId];
    unsigned dir = GetPlayerFacingDirection();
    if (!player->active || !player->isPlayer || dir < DIR_SOUTH || dir > DIR_EAST)
        return StudyHint(sLook);

    unsigned nearest = ATLAS_ACTOR_ROSTER_CAPACITY;
    struct ObjectEvent *resident = NULL;
    int distance = 4;
    for (unsigned i = 0; i < ATLAS_ACTOR_ROSTER_CAPACITY; i++)
    {
        const struct AtlasActorAdmissionSlot *slot = &roster->slots[i];
        // Owner validates layer, slot generation, map, active native
        // object and sprite binding before any sprite array access.
        struct ObjectEvent *actor = AtlasBehavior_Owner(i, slot->generation);
        if (!actor || actor->invisible || actor->offScreen || gSprites[actor->spriteId].invisible)
            continue;
        int dx = actor->currentCoords.x - player->currentCoords.x;
        int dy = actor->currentCoords.y - player->currentCoords.y;
        int ahead = dx * sX[dir] + dy * sY[dir];
        if (ahead <= 0 || ahead >= distance || dx != ahead * sX[dir] || dy != ahead * sY[dir])
            continue;
        nearest = i;
        resident = actor;
        distance = ahead;
    }
    if (!resident)
        return AtlasBehavior_StudyFlower(player->currentCoords.x+sX[dir],player->currentCoords.y+sY[dir])
            ? sFlower : StudyHint(sLook);

    const struct AtlasActorSpawnKey *key = &roster->slots[nearest].key;
    // Look from the resident back along the same lane: this trace understands
    // the resident's medium. A dry-only ray would hide ordinary swimmers.
    if (key->worldSeed != gAtlasWorldSeed || key->generationVersion != AtlasWorld_Generation()
     || !AtlasField_ClearLane(resident->currentCoords.x, resident->currentCoords.y,
                              -distance * sX[dir], -distance * sY[dir], resident, player))
        return StudyHint(sLook);
    u16 species = key->species;
    if (species == SPECIES_NONE || species >= NUM_SPECIES || !(resident->graphicsId & OBJ_EVENT_MON)
     || (resident->graphicsId & OBJ_EVENT_MON_SPECIES_MASK) != species)
        return StudyHint(sLook);
    enum NationalDexOrder dex = SpeciesToNationalPokedexNum(species);
    if (dex == NATIONAL_DEX_NONE || dex > NATIONAL_DEX_COUNT)
        return StudyHint(sLook);

    bool8 known = GetSetPokedexFlag(dex, FLAG_GET_SEEN);
    StringCopy(gStringVar1, GetSpeciesName(species));
    struct AtlasVitals v = AtlasDuel_Health(key);
    const u8 *cue = sWatch;
    if (AtlasField_Encounter(nearest))
        cue = sDuel;
    else if (v.hp < ATLAS_FIELD_MAX_HP)
        cue = !AtlasSwim_Submerged() && !AtlasMount_Active()
            && AtlasBehavior_CareReady(nearest,roster->slots[nearest].generation) ? sHelp : sInjury;
    else
    {
        // Describe the native observable step rather than reading private
        // fear/trust state. A resident may be leaving for its own purposes.
        enum AtlasStudyMotion motion = AtlasStudy_VisibleMotion(
            resident->singleMovementActive,
            resident->currentCoords.x - player->currentCoords.x,
            resident->currentCoords.y - player->currentCoords.y,
            resident->previousCoords.x - player->currentCoords.x,
            resident->previousCoords.y - player->currentCoords.y);
        if (motion == ATLAS_STUDY_AWAY)
            cue = sAway;
        else if (motion == ATLAS_STUDY_MOVING)
            cue = sMoving;
        else
        {
            // Dry, adjacent, stationary residents already accept the
            // ordinary A greeting offer in the field. Do not call the
            // interaction here: menus freeze the actors, and the actual
            // response must be decided again after returning to the world.
            const struct Brain *brain = AtlasField_Brain(nearest);
            struct AtlasStudyGreetingView greeting = {
                .distance = distance,
                .motion = motion,
                .nativeCurrent = brain && brain->generation == roster->slots[nearest].generation,
                .drySurface = key->layer == ATLAS_LAYER_SURFACE && !AtlasSwim_Submerged()
                    && !AtlasSwim_RequiresStroke(player->currentCoords.x, player->currentCoords.y)
                    && AtlasField_Dry(player->currentCoords.x, player->currentCoords.y)
                    && AtlasField_Dry(resident->currentCoords.x, resident->currentCoords.y),
                .unmounted = !AtlasMount_Active(),
                .settled = !player->singleMovementActive
                    && player->currentCoords.x == player->previousCoords.x
                    && player->currentCoords.y == player->previousCoords.y
                    && gPlayerAvatar.tileTransitionState != T_TILE_TRANSITION
                    && !resident->singleMovementActive && !resident->heldMovementActive
                    && resident->currentCoords.x == resident->previousCoords.x
                    && resident->currentCoords.y == resident->previousCoords.y,
                .facingEachOther = resident->facingDirection == Toward(
                    player->currentCoords.x - resident->currentCoords.x,
                    player->currentCoords.y - resident->currentCoords.y),
                // Suppression only, not displayed emotional measurements.
                // Never instruct a player to chase an agitated resident.
                .untroubled = brain && !brain->fear && !brain->noise
                    && brain->intent.priority <= INTENT_ALERT,
            };
            if (AtlasStudy_OfferGreeting(greeting))
                cue = sGreeting;
            else if (AtlasStudy_TeachGreeting(greeting))
                cue = sGreetingLater;
        }
    }
    StringCopy(gStringVar3, cue);
    if (!known)
        GetSetPokedexFlag(dex, FLAG_SET_SEEN);
    return known ? sKnown : sFirst;
}
