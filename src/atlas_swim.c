#include "global.h"
#include "atlas_ford.h"
#include "atlas_mount.h"
#include "atlas_swim.h"
#include "atlas_world.h"
#include "atlas_actor_identity.h"
#include "constants/event_object_movement.h"
#include "fieldmap.h"
#include "sprite.h"
#include "script.h"

// One 16x32 OBJ in native tiled order. The VBlank copy reuses the player's
// allocated tiles, palette, facing flip and priority. No extra OAM entry.
EWRAM_DATA static u32 sSwimFrame[64] = {0};
EWRAM_DATA static bool8 sSwimming = FALSE;
EWRAM_DATA static u8 sStrokeClock = 0;

static bool8 SurfaceCanEnter(s16 x, s16 y)
{
    return (gPlayerAvatar.flags & PLAYER_AVATAR_FLAG_ON_FOOT)
        && AtlasWorld_IsActive() && !AtlasWorld_InCave()
        && AtlasStream_Swimmable(gBackupMapLayout.map, x, y);
}

bool8 AtlasSwim_CanEnter(s16 x, s16 y)
{
    if (!SurfaceCanEnter(x,y)) return FALSE;
    // The ordinary native water collision exception is still the surface
    // rule. A real submerged stone mass blocks only a submerged traveler.
    // Shallow ordinary water remains allowed so the diver can naturally
    // surface at a bank or ford; all other native collision checks remain.
    return !AtlasSwim_Submerged() || AtlasWorld_Generation()<40
        || !AtlasStream_BedSolid(gBackupMapLayout.map,x,y);
}

bool8 AtlasSwim_RequiresStroke(s16 x, s16 y)
{
    // Animation cadence and shoreline stride depend on surface water,
    // not on whether the same horizontal position contains a seabed rock.
    return SurfaceCanEnter(x, y)
        && !AtlasStream_Ford(gBackupMapLayout.map, x, y, NULL);
}
static bool8 DiveGround(s16 x,s16 y)
{
    return AtlasWorld_Generation()<40 ? AtlasStream_Diveable(gBackupMapLayout.map,x,y)
        : AtlasStream_SubmergedPassable(gBackupMapLayout.map,x,y);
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

// A shallow free dive stays on the surface map. No flash or extra OBJ.
EWRAM_DATA static u16 sBreath = 0;
EWRAM_DATA static struct Coords16 sDiveTile = {0};

bool8 AtlasSwim_Submerged(void)
{
    return sBreath != 0;
}

void AtlasSwim_Surface(void)
{
    sBreath = 0;
}

// Only ordinary field transitions retire native actors. Map loading and cold
// Continue use AtlasSwim_Surface (reset-only) and native map-clear ownership.
static void SurfaceInField(void)
{
    if(sBreath)
    {
        // Emergency ascent cannot depend on a vacant release tile. Retire
        // the temporary rider presentation and retain the exact underwater
        // resident at its last completed position before changing layers.
        if(AtlasMount_Diving()) AtlasMount_ForceSurface();
        (void)AtlasWildlife_ChangeLayer(ATLAS_LAYER_SURFACE);
    }
    AtlasSwim_Surface(); // forced recovery must always succeed
}

bool8 AtlasSwim_ToggleDive(void)
{
    // Ascent is always available, even on a submerged carrier. Entering
    // a dive from a surface ride still requires ordinary safe dismount.
    if (sBreath)
    {
        SurfaceInField();
        return TRUE;
    }
    if (AtlasMount_Active() || !AtlasWorld_IsActive() || AtlasWorld_InCave() || !sSwimming
     || gPlayerAvatar.objectEventId >= OBJECT_EVENTS_COUNT) return FALSE;
    const struct Coords16 *feet = &gObjectEvents[gPlayerAvatar.objectEventId].currentCoords;
    if (!AtlasSwim_CanEnter(feet->x,feet->y)
     || !DiveGround(feet->x,feet->y)
     || !AtlasWildlife_ChangeLayer(ATLAS_LAYER_UNDERWATER))
        return FALSE;
    sDiveTile = *feet;
    sBreath = ATLAS_DIVE_BREATH;
    return TRUE;
}

// Two swim silhouettes in tiled 4bpp rows. The native facing flip
// handles east. A north-facing diver reverses the vertical pose.
static const u32 sDiver[2][12][2] = {
    {
        {0x00055000,0x00055000}, {0x00550000,0x00005500},
        {0x05550000,0x00005550}, {0x66600000,0x00000666},
        {0x66655000,0x00055666}, {0x56665550,0x05556665},
        {0x55566055,0x55066555}, {0x55556000,0x00065555},
        {0x55566000,0x00066555}, {0x55566000,0x00066555},
        {0x55560000,0x00006555}, {0x66600000,0x00000666},
    }, {
        {0x00000000,0x00000000}, {0x55500000,0x00000005},
        {0x00550000,0x00000055}, {0x55566500,0x05555555},
        {0x55665550,0x00055566}, {0x56655550,0x00005566},
        {0x56655550,0x00555666}, {0x55655550,0x55555566},
        {0x55566500,0x00000055}, {0x00550000,0x00000005},
        {0x55500000,0x00000000}, {0x00000000,0x00000000},
    }
};

// Emerald's dedicated dive frames depict a wide mount and dark blue
// silhouette: their native 32x32 OBJ and palette differ from the 16x32
// walking avatar. Keep the avatar allocation and its actual facing artwork
// instead. The two kicking poses use the already-resident green palette
// shades shared by Brendan and May, not another palette or sprite.
static const u32 sDiveFins46[2][2][2][2] = {
    {
        {{0x0FBBF000,0x000FBBF0},{0xFAAAAF00,0x00FBBF00}},
        {{0x00FBBF00,0x0000FBBF},{0x0FBBF000,0x0FAAAAF0}},
    }, {
        {{0xBF000000,0x0FBBF0FB},{0xAF000000,0x00F0FAAA}},
        {{0xBBF00000,0x00FBBF0F},{0x00000000,0x0FFAAAAF}},
    }
};

static void DrawDiveAvatar46(unsigned phase, unsigned pose, const u32 *head)
{
    // Preserve hair/hat, face, shoulders, and clothing from this player's
    // own standing frame. Rows 7-9 remain reserved for the breath gauge;
    // rows 10-12 provide clear space for bubbles. The compact kick starts
    // where the original walking legs would have been.
    for (unsigned y=9; y<=25; y++)
    {
        unsigned src=Row(y), dst=Row(y+4);
        sSwimFrame[dst]=head[src];
        sSwimFrame[dst+8]=head[src+8];
    }
    const u32 (*fins)[2]=sDiveFins46[pose==2][(phase==1 || phase==2) ^ (pose==1)];
    for (unsigned y=0; y<2; y++)
    {
        unsigned dst=Row(30+y);
        sSwimFrame[dst]=fins[y][0];
        sSwimFrame[dst+8]=fins[y][1];
    }
}

static void DrawDive(unsigned phase, unsigned pose, const u32 *head, bool8 hardKick)
{
    memset(sSwimFrame,0,sizeof(sSwimFrame));
    bool8 readable=AtlasWorld_Generation()>=46;
    if (readable)
        DrawDiveAvatar46(phase,pose,head);
    else for (unsigned y=0; y<12; y++)
    {
        const u32 *row=sDiver[pose==2][pose==1 ? 11-y : y];
        unsigned dst=Row(19+y);
        unsigned sweep=(phase==1 || phase==2) && y>=3 && y<=8 ? 4 : 0;
        sSwimFrame[dst]=(row[0]<<sweep) | (row[0]&0xF0000000);
        sSwimFrame[dst+8]=(row[1]>>sweep) | (row[1]&0xF);
    }
    for (unsigned i=0;i<3;i++)
    {
        unsigned y=readable ? 12-((sStrokeClock/4+i)%3) : 18-((sStrokeClock/4+i*3)%9);
        unsigned dst=Row(y)+(i&1)*8;
        sSwimFrame[dst]|=0xE6u << (4*(1+((phase+i)&3)));
    }
    // Strenuous strokes leave a second pair at the outer edges of the trail.
    // These rows are above the trainer and below the air gauge.
    if (hardKick)
    {
        sSwimFrame[Row(10 + (phase & 1))] |= 0x000000E6;
        sSwimFrame[Row(12 - (phase & 1)) + 8] |= 0x6E000000;
    }
    sSwimFrame[Row(7)]=sSwimFrame[Row(7)+8]=0x88888888;
    sSwimFrame[Row(8)]=sSwimFrame[Row(8)+8]=0x88888888;
    sSwimFrame[Row(9)]=sSwimFrame[Row(9)+8]=0x88888888;
    for (unsigned i=0;i<6;i++)
    {
        unsigned x=2+i*2;
        u32 color=i*100<sBreath ? (sBreath<=100 ? 12 : 10) : 6;
        u32 *word=&sSwimFrame[Row(8)+(x/8)*8];
        unsigned shift=4*(x%8);
        *word=(*word & ~(0xFFu<<shift)) | (color*17<<shift);
    }
}

// Return the player's native sheet after surface-water or sky boarding
// commits. No second avatar or extra OBJ is allocated. The same helper
// guards the periodic update so neither custom stroke art nor breath
// animation can overwrite the mounted trainer on a subsequent frame.
void AtlasSwim_OnMount(void)
{
    // A submerged rider continues using DrawDive and its breath gauge.
    // Never reset breath or restore surface trainer art while diving.
    if ((!AtlasMount_Water() && !AtlasMount_Sky()) || AtlasMount_Diving()) return;
    if (sSwimming && gPlayerAvatar.objectEventId < OBJECT_EVENTS_COUNT)
    {
        const struct ObjectEvent *player = &gObjectEvents[gPlayerAvatar.objectEventId];
        if (player->active && player->isPlayer && player->spriteId < MAX_SPRITES)
        {
            struct Sprite *sprite = &gSprites[player->spriteId];
            if (sprite->inUse && sprite->images && sprite->images[0].relativeFrames
                && sprite->images[0].size == sizeof(sSwimFrame))
            {
                unsigned pose = player->facingDirection == DIR_SOUTH ? 0
                              : player->facingDirection == DIR_NORTH ? 1 : 2;
                RequestSpriteFrameImageCopy(pose, sprite->oam.tileNum, sprite->images);
            }
        }
    }
    sSwimming = FALSE;
    sStrokeClock = 0;
    // Surface-water and sky mounts are admitted on the surface.
    // Do not perform a wildlife layer transition while it retains a pin.
    AtlasSwim_Surface();
}

void AtlasSwim_Update(void)
{
    if (AtlasMount_Sky() || (AtlasMount_Water() && !AtlasMount_Diving()))
    {
        AtlasSwim_OnMount();
        return;
    }
    if (gPlayerAvatar.objectEventId >= OBJECT_EVENTS_COUNT)
    {if(sBreath && !ArePlayerFieldControlsLocked())SurfaceInField();return;}
    const struct ObjectEvent *player = &gObjectEvents[gPlayerAvatar.objectEventId];
    if (!player->active || !player->isPlayer || player->spriteId >= MAX_SPRITES)
    {if(sBreath && !ArePlayerFieldControlsLocked())SurfaceInField();return;}
    struct Sprite *sprite = &gSprites[player->spriteId];
    if (!sprite->inUse || !sprite->images || !sprite->images[0].relativeFrames
        || sprite->images[0].size != sizeof(sSwimFrame))
    {if(sBreath && !ArePlayerFieldControlsLocked())SurfaceInField();return;}
    unsigned pose = player->facingDirection == DIR_SOUTH ? 0 : player->facingDirection == DIR_NORTH ? 1 : 2;
    // Movement claims the destination before the first pixel is drawn.
    // Only a shoreline stride changes the pose. It still takes 16 updates.
    const struct Coords16 *feet = &player->currentCoords;
    if (player->movementActionId >= MOVEMENT_ACTION_WALK_NORMAL_DOWN
        && player->movementActionId <= MOVEMENT_ACTION_WALK_NORMAL_RIGHT
        && sprite->data[5] < 8)
        feet = &player->previousCoords;
    if (!AtlasSwim_RequiresStroke(feet->x, feet->y))
    {
        if (sSwimming)
            RequestSpriteFrameImageCopy(pose, sprite->oam.tileNum, sprite->images);
        SurfaceInField();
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
    if (sBreath && (feet->x!=sDiveTile.x || feet->y!=sDiveTile.y))
    {
        sDiveTile=*feet;
        if (!DiveGround(feet->x,feet->y))
            SurfaceInField();
    }
    // The native stride, not the held button, proves the trainer is doing
    // work. A blocked input or resting on a carrier never incurs the surcharge.
    bool8 hardKick = FALSE;
    if (sBreath && !ArePlayerFieldControlsLocked())
    {
        hardKick = fast && gPlayerAvatar.tileTransitionState == T_TILE_TRANSITION
                && !AtlasMount_Diving() && AtlasWorld_Generation() >= 54;
        u16 remaining = AtlasSwim_BreathAfterKick(sBreath, hardKick);
        if (remaining)
            sBreath = remaining;
        else
            SurfaceInField(); // change both native layers while breath is still nonzero
    }
    if (sBreath)
    {
        DrawDive(phase,pose,head,hardKick);
        RequestSpriteCopy((const u8 *)sSwimFrame, (u8 *)OBJ_VRAM0 + sprite->oam.tileNum * TILE_SIZE_4BPP, sizeof(sSwimFrame));
        return;
    }
    sSwimFrame[7] = sSwimFrame[15] = 0;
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
