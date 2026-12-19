#include "global.h"
#include "atlas_swim.h"
#include "atlas_world.h"
#include "constants/event_object_movement.h"
#include "fieldmap.h"
#include "sprite.h"

// One 16x32 OBJ in native tiled order. The VBlank copy reuses the player's
// allocated tiles, palette, facing flip and priority. No extra OAM entry.
EWRAM_DATA static u32 sSwimFrame[64] = {0};
EWRAM_DATA static bool8 sSwimming = FALSE;
EWRAM_DATA static u8 sStrokeClock = 0;

bool8 AtlasSwim_CanEnter(s16 x, s16 y)
{
    return (gPlayerAvatar.flags & PLAYER_AVATAR_FLAG_ON_FOOT)
        && AtlasWorld_IsActive() && !AtlasWorld_InCave()
        && AtlasStream_Swimmable(gBackupMapLayout.map, x, y);
}

static unsigned Row(unsigned y)
{
    return (y / 8) * 16 + y % 8;
}

// Four strokes, five rows each. Low nibble is the leftmost pixel.
// Shoulder, hands, dark waterline and bright foam use the avatar palette.
static const u32 sStroke[4][5][2] = {
    {{0x88C40000,0x00004C88},{0xDDC82400,0x00428CDD},{0x88843140,0x04134888},{0x99794490,0x09449799},{0xEEE9900E,0xE0099EEE}},
    {{0x88C40000,0x00004C88},{0xDDC84000,0x00048CDD},{0x88842140,0x04124888},{0x99794419,0x91449799},{0xE9990EE0,0x0EE0999E}},
    {{0x88C40000,0x00004C88},{0xDDC84214,0x41248CDD},{0x88884439,0x93448888},{0x99799EE0,0x0EE99799},{0xEEE90000,0x00009EEE}},
    {{0x88C44214,0x41244C88},{0xDDC84439,0x93448CDD},{0x88889EE0,0x0EE98888},{0x99799000,0x00099799},{0xEE9000E0,0x0E0009EE}},
};

// In profile one hand reaches forward before sweeping beneath the chin.
// Standard east-facing OBJ flips also mirror this wake.
static const u32 sProfile[4][5][2] = {
    {{0x48840000,0x00000488},{0x2C484214,0x000048D4},{0x44333349,0x00994884},{0x9799EE90,0x0EE99779},{0xE9900000,0xE00099EE}},
    {{0x48840000,0x00000488},{0x2C484400,0x000048D4},{0x32114249,0x00994884},{0x944499E0,0xE0999779},{0xE99EE000,0x00EE99EE}},
    {{0x48840000,0x00000488},{0x2C484000,0x000048D4},{0x21449900,0x00994884},{0x4499EE00,0x0EE99799},{0x99E00000,0xE0099EEE}},
    {{0x48840000,0x00000488},{0x2C484000,0x000048D4},{0x44499000,0x00994211},{0x9979E000,0xEE994443},{0xEE990000,0x0099EEEE}},
};

void AtlasSwim_Update(void)
{
    if (gPlayerAvatar.objectEventId >= OBJECT_EVENTS_COUNT) return;
    const struct ObjectEvent *player = &gObjectEvents[gPlayerAvatar.objectEventId];
    if (!player->active || !player->isPlayer || player->spriteId >= MAX_SPRITES) return;
    struct Sprite *sprite = &gSprites[player->spriteId];
    if (!sprite->inUse || !sprite->images || !sprite->images[0].relativeFrames
        || sprite->images[0].size != sizeof(sSwimFrame)) return;
    unsigned pose = player->facingDirection == DIR_SOUTH ? 0 : player->facingDirection == DIR_NORTH ? 1 : 2;
    // Movement claims the destination before the first pixel is drawn.
    // Only a shoreline stride changes the pose. It still takes 16 updates.
    const struct Coords16 *feet = &player->currentCoords;
    if (player->movementActionId >= MOVEMENT_ACTION_WALK_NORMAL_DOWN
        && player->movementActionId <= MOVEMENT_ACTION_WALK_NORMAL_RIGHT
        && sprite->data[5] < 8)
        feet = &player->previousCoords;
    if (!AtlasSwim_CanEnter(feet->x, feet->y))
    {
        if (sSwimming)
            RequestSpriteFrameImageCopy(pose, sprite->oam.tileNum, sprite->images);
        sSwimming = FALSE;
        return;
    }

    sSwimming = TRUE;
    // Use the current avatar's own facing frame above the waterline.
    const u32 *head = (const u32 *)sprite->images[0].data + pose * 64;
    // Both paces advance the stroke clock by 60 ticks per full tile.
    bool8 fast = player->movementActionId >= MOVEMENT_ACTION_WALK_FAST_DOWN
              && player->movementActionId <= MOVEMENT_ACTION_WALK_FAST_RIGHT;
    sStrokeClock += gPlayerAvatar.tileTransitionState ? (fast ? 5 : 3) : 1;
    unsigned phase = (sStrokeClock >> 4) & 3;
    const u32 (*stroke)[2] = pose == 2 ? sProfile[phase] : sStroke[phase];
    unsigned sink = phase == 1 || phase == 2 ? 4 : 3;
    // Top eight rows are always transparent in the normal avatar sheet.
    for (unsigned y = 8; y < 27; y++)
    {
        unsigned dst = Row(y), src = Row(y - sink);
        sSwimFrame[dst] = head[src];
        sSwimFrame[dst+8] = head[src+8];
    }
    for (unsigned y = 0; y < 5; y++)
    {
        unsigned dst = Row(27 + y);
        sSwimFrame[dst] = stroke[y][0];
        sSwimFrame[dst+8] = stroke[y][1];
    }
    RequestSpriteCopy((const u8 *)sSwimFrame, (u8 *)OBJ_VRAM0 + sprite->oam.tileNum * TILE_SIZE_4BPP, sizeof(sSwimFrame));
}
