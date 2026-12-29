#include "global.h"
#include <stdbool.h>
#include "sprite.h"
#include "main.h"
#include "config/overworld.h"
#include "atlas_species_pose.h"
#include "atlas_aquatic.h"
#include "atlas_actor_runtime.h"
#include "atlas_field_internal.h"
#include "atlas_combat_motion.h"
#include "atlas_gait_score.h"
#include "atlas_ground_stride.h"
#include "event_object_movement.h"
#include "pokemon.h"
#include "atlas_dodge_motion.h"
#include "constants/event_objects.h"
#include "constants/event_object_movement.h"
#include "constants/species.h"

enum { WORDS_PER_POSE = (32*32/2) / sizeof(u32) };
static const u32 sPikachu[] = INCGFX_U32("graphics/atlas/poses/pikachu.png", ".4bpp", "-mwidth 4 -mheight 4");
static const u32 sZigzagoon[] = INCGFX_U32("graphics/atlas/poses/zigzagoon.png", ".4bpp", "-mwidth 4 -mheight 4");

/* Native six-frame lookup, including its original east/west mirroring.
 * Each expressive bank holds a distinct south/north/side cel. Native walk
 * timing still owns which foot/orientation is selected in the neutral bank. */
#define CEL(pic,n) { .data = &(pic)[(n)*WORDS_PER_POSE], .size = WORDS_PER_POSE*sizeof(u32) }
#define SIX(pic,a,b,c,d,e,f) {CEL(pic,a),CEL(pic,b),CEL(pic,c),CEL(pic,d),CEL(pic,e),CEL(pic,f)}
#define BANKS(pic) { SIX(pic,0,1,2,3,4,5), SIX(pic,6,6,7,7,8,8), SIX(pic,9,9,10,10,11,11), SIX(pic,12,12,13,13,14,14), SIX(pic,15,15,16,16,17,17) }
static const struct SpriteFrameImage sPoseBanks[2][POSE_COUNT][6] = {BANKS(sPikachu), BANKS(sZigzagoon)};

static int CatalogIndex(u16 id)
{
    /* No unreviewed female/form/shiny variants. Their existing sheets win. */
    if (id == (OBJ_EVENT_MON | SPECIES_PIKACHU)) return 0;
    if (id == (OBJ_EVENT_MON | SPECIES_ZIGZAGOON)) return 1;
    return -1;
}

const struct SpriteFrameImage *AtlasSpeciesPose_Neutral(u16 id)
{
    int k = CatalogIndex(id);
    return k < 0 ? NULL : sPoseBanks[k][NEUTRAL];
}

bool8 AtlasSpeciesPose_UsesPrivateTiles(const struct Sprite *s)
{
    if (!s->inUse || s->usingSheet) return FALSE;
    for (unsigned k=0;k<2;k++) for (unsigned p=0;p<POSE_COUNT;p++)
        if (s->images == sPoseBanks[k][p]) return TRUE;
    return FALSE;
}

static enum AtlasGaitPose StepPose(const struct ObjectEvent *a, const struct Sprite *s)
{
    unsigned id = a->movementActionId;
    bool fast = id >= MOVEMENT_ACTION_WALK_FAST_DOWN && id <= MOVEMENT_ACTION_WALK_FAST_RIGHT;
    bool normal = id >= MOVEMENT_ACTION_WALK_NORMAL_DOWN && id <= MOVEMENT_ACTION_WALK_NORMAL_RIGHT;
    unsigned duration = AtlasDodge_Duration(s->data[4]), age = s->data[5];
    if (a->singleMovementActive && (normal || fast) && duration && age && age < duration)
    {
        // The pilot bodies load against the ground, lean into the push,
        // stretch in flight, then put their weight on a foot to brake.
        unsigned beat = duration == 8 ? age-1 : (age-1)/2;
        return beat == 0 ? GATHER : beat <= 2 ? BANK : beat <= 4 ? EXTEND : PLANT;
    }
    return AtlasGait_Stride(a->singleMovementActive && (normal || fast), fast,
                            a->facingDirection == a->movementDirection,
                            s->data[5]); // Emerald's stride timer, not global time.
}

static enum AtlasGaitPose ActivePose(const struct ObjectEvent *a, const struct Sprite *s, unsigned i)
{
    enum AtlasGaitPose stride = StepPose(a,s);
    if (stride != NEUTRAL) return stride;
    struct AtlasDuel *d = AtlasField_Encounter(i);
    if (!d || !d->active || !AtlasCombat_Contains(d,i)) return NEUTRAL;
    unsigned k = d->pair[0].slot == i ? 0 : 1;
    if (AtlasBehavior_Owner(i,d->pair[k].generation) != a) return NEUTRAL;
    const struct AtlasAction *act = &d->action[k];
    if (act->phase == DUEL_WINDUP && act->move == FIELD_TACKLE)
    {
        if (act->remaining <= 5) return EXTEND;
        if (act->remaining <= 14) return GATHER;
    }
    if (act->phase == DUEL_RECOVERY && act->move == FIELD_TACKLE
     && (act->aimX || act->aimY) && act->remaining <= AtlasMotion_Recovery(act)
     && AtlasMotion_Recovery(act)-act->remaining < 6)
        return PLANT;
    return NEUTRAL;
}

/* A reviewed neutral-body motion is chosen from sheet morphology, not
 * type or a generic walking-in-place rule. These two ray-finned swimmers
 * have visible alternate fin/tail silhouettes in all three native views.
 * Water walkers and unreviewed swimmer sheets are not given the fish beat. */
enum AtlasRestMotion { REST_MOTION_NONE, REST_WINGS, REST_FINS };

static enum AtlasRestMotion RestMotion(u16 id)
{
    switch (id)
    {
    case OBJ_EVENT_MON | SPECIES_YANMA: return REST_WINGS;
    case OBJ_EVENT_MON | SPECIES_GOLDEEN:
    case OBJ_EVENT_MON | SPECIES_MAGIKARP: return REST_FINS;
    default: return REST_MOTION_NONE;
    }
}

static void UpdateRestingBody(struct ObjectEvent *a, struct Sprite *s, unsigned slot)
{
    enum AtlasRestMotion motion = RestMotion(a->graphicsId);
    if (!OW_GFX_COMPRESS || !motion || s->sheetSpan != 4
     || s->animBeginning || s->animNum > ANIM_STD_GO_FAST_EAST
     || (!s->animPaused && s->animNum > ANIM_STD_FACE_EAST)
     || a->singleMovementActive || a->heldMovementActive
     || a->frozen || a->disableAnim || a->inanimate || a->invisible
     || a->offScreen || s->invisible || a->facingDirection < DIR_SOUTH
     || a->facingDirection > DIR_EAST)
        return;
    /* Native packed follower sheet: leading frame, then one directional
     * cel pair. Leave native mirroring and animation/movement clocks alone. */
    unsigned firstPair = a->facingDirection == DIR_SOUTH ? 0 : a->facingDirection == DIR_NORTH ? 2 : 4;
    unsigned first = s->sheetTileStart + ((1 + firstPair) << 4);
    if (s->oam.tileNum != first && s->oam.tileNum != first + 16)
        return;
    struct AtlasActorAdmissionRoster *r = AtlasActorRuntime_PeekRoster();
    if (!r)
        return;
    unsigned phase = gMain.vblankCounter1 + (unsigned)r->slots[slot].key.worldX;
    bool second;
    if (motion == REST_WINGS)
        second = s->animPaused ? (phase & 8) != 0
                               : s->animDelayCounter >= 4 && s->animDelayCounter < 12;
    else
        /* A brief fin stroke followed by a longer hold. Fresh native FACE
         * repeats the neutral cel every 16 ticks; take its middle window.
         * A settled swimmer uses an offset 32-tick cycle, not a wing beat. */
        second = s->animPaused ? (phase & 31) < 10
                               : s->animDelayCounter >= 5 && s->animDelayCounter < 10;
    unsigned next = first + (second ? 16 : 0);
    if (s->oam.tileNum == next || AtlasField_Bound(&r->slots[slot]) != a
     || AtlasField_Encounter(slot) || !AtlasDuel_Health(&r->slots[slot].key).hp)
        return;
    /* The stroke is a water-contact motion; prove the actual loaded habitat
     * and layer before selecting the fin pose. Never apply it on dry land,
     * an unpublished bed, or a native sprite belonging to another layer. */
    if (motion == REST_FINS && !AtlasField_SurfaceLayer(r->slots[slot].key.species,
            a->currentCoords.x,a->currentCoords.y,r->slots[slot].key.layer))
        return;
    s->oam.tileNum = next;
}

/* A shell supported by short legs is a reviewed stance property, not a
 * generic speed penalty for Rock/Steel types, flying bodies or all mass.
 * More body profiles can opt in after their native locomotion is reviewed. */
static enum AtlasGroundStanceBody GroundStanceBody(u16 graphicsId)
{
    return graphicsId == (OBJ_EVENT_MON | SPECIES_TORKOAL)
        ? ATLAS_STANCE_COMPACT_SHELL : ATLAS_STANCE_UNREVIEWED;
}

bool8 AtlasSpeciesPose_WeightedWalk(struct ObjectEvent *a)
{
    unsigned slot = a->localId-100;
    if (slot >= ATLAS_ACTOR_ROSTER_CAPACITY || a->isPlayer || a->frozen
     || a->heldMovementActive || !a->singleMovementActive || a->inanimate
     || a->directionOverwrite || GroundStanceBody(a->graphicsId)==ATLAS_STANCE_UNREVIEWED)
        return FALSE;
    struct AtlasActorAdmissionRoster *r=AtlasActorRuntime_PeekRoster();
    if (!r || AtlasField_Bound(&r->slots[slot]) != a
     || r->slots[slot].key.layer != ATLAS_LAYER_SURFACE || AtlasField_Encounter(slot))
        return FALSE;
    unsigned species=r->slots[slot].key.species;
    if (a->graphicsId != (OBJ_EVENT_MON | species) || AtlasAquatic_Species(species)
     || Distance(a->currentCoords.x-a->previousCoords.x,a->currentCoords.y-a->previousCoords.y)!=1
     || !AtlasField_Dry(a->previousCoords.x,a->previousCoords.y)
     || !AtlasField_Dry(a->currentCoords.x,a->currentCoords.y))
        return FALSE;
    const struct ObjectEventGraphicsInfo *info=GetObjectEventGraphicsInfo(a->graphicsId);
    return info && AtlasGroundStride_Reviewed(GroundStanceBody(a->graphicsId),
        GetSpeciesWeight(species),GetSpeciesHeight(species),GetSpeciesBaseSpeed(species),
        info->tracks==TRACKS_FOOT);
}

void AtlasSpeciesPose_Update(struct ObjectEvent *a, struct Sprite *s)
{
    unsigned slot = a->localId-100;
    if (slot >= ATLAS_ACTOR_ROSTER_CAPACITY) return;
    if (s->usingSheet)
    {
        UpdateRestingBody(a, s, slot);
        return;
    }
    int kind = CatalogIndex(a->graphicsId);
    if (kind < 0) return;
    const struct SpriteFrameImage (*banks)[6] = sPoseBanks[kind];
    /* Never repurpose another object's images, even if its local ID overlaps. */
    unsigned old;
    for (old=0;old<POSE_COUNT;old++) if (s->images == banks[old]) break;
    if (old == POSE_COUNT) return;
    enum AtlasGaitPose pose = NEUTRAL;
    struct AtlasActorAdmissionRoster *r = AtlasActorRuntime_PeekRoster();
    if (r && AtlasField_Bound(&r->slots[slot]) == a && !a->frozen && !a->heldMovementActive)
        pose = ActivePose(a,s,slot);
    if (pose == old) return;
    unsigned cmd = s->animBeginning ? 0 : s->animCmdIndex;
    unsigned frame = s->anims[s->animNum][cmd].frame.imageValue;
    if (frame >= 6)
        frame = a->facingDirection == DIR_NORTH ? 2 : a->facingDirection == DIR_SOUTH ? 0 : 4;
    /* A private 16-tile lease; never modify a shared sheet. Retry if the
     * native VBlank copy queue is full rather than retaining a stale cel. */
    if (TryRequestSpriteFrameImageCopy(frame,s->oam.tileNum,banks[pose]))
        s->images = banks[pose];
}
