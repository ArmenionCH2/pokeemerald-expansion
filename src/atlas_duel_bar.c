#include "global.h"
#include "constants/event_object_movement.h"
#include "constants/rgb.h"
#include "atlas_behavior.h"
#include "atlas_duel.h"
#include "atlas_combat_motion.h"
#include "atlas_orchard.h"
#include "atlas_swim.h"
#include "atlas_world.h"
#include "event_object_movement.h"
#include "field_effect.h"
#include "fieldmap.h"
#include "sprite.h"

#define ATLAS_BAR_TAG 0x8005
// Two adjacent 8x8 OBJ tiles. Each of the six visible segments spans two
// pixels. The bar lifts slightly during the windup.
#define PIX(h,n) ((h) < 0 ? ((n) < -(h)-1 ? 2u : 5u) : NORMAL(h,n))
#define NORMAL(h,n) ((h) > 6 ? ((n) < 2*((h)-6) ? 4u : 3u) : ((n) < 2*(h) ? 3u : 2u))
#define ROW(h,i) (PIX(h,i) | PIX(h,i+1)<<4 | PIX(h,i+2)<<8 | PIX(h,i+3)<<12 | PIX(h,i+4)<<16 | PIX(h,i+5)<<20)
#define BAR(h) {0,0,0x11111110, (ROW(h,0)<<8)|0x10, (ROW(h,0)<<8)|0x10,0x11111110,0,0, \
                0,0,0x01111111, ROW(h,6)|0x01000000,ROW(h,6)|0x01000000,0x01111111,0,0}
static const u32 sPixels[][16] =
{
    BAR(0), BAR(1), BAR(2), BAR(3), BAR(4), BAR(5), BAR(6),
    BAR(7), BAR(8), BAR(9), BAR(10), BAR(11), BAR(12),
    BAR(-1), BAR(-2), BAR(-3), BAR(-4), BAR(-5), BAR(-6),
    BAR(-7), BAR(-8), BAR(-9), BAR(-10), BAR(-11), BAR(-12),
    // Aim ring, water and rock. Each uses the center of a 16x8 OBJ.
    {0x66000000, 0x00600000, 0x00060000, 0x60060000, 0x60060000, 0x00060000, 0x00600000, 0x66000000,
     0x00000066, 0x00000600, 0x00006000, 0x00006006, 0x00006006, 0x00006000, 0x00000600, 0x00000066},
    {0x11000000, 0x78100000, 0x77810000, 0x77810000, 0x77710000, 0x77710000, 0x77100000, 0x11000000,
     0x00000011, 0x00000177, 0x00001777, 0x00001799, 0x00001799, 0x00001777, 0x00000177, 0x00000011},
    {0x11000000, 0xaa100000, 0x2aa10000, 0x22a10000, 0x22210000, 0x52210000, 0x55100000, 0x11000000,
     0x00000011, 0x0000012a, 0x00001222, 0x00001552, 0x00001555, 0x00001555, 0x00000155, 0x00000011},
    // 16x8 sprout, buds and ripe fruit. Two 4bpp tiles per frame.
    {0x00000000, 0x00000000, 0x0bbb0000, 0xbcc4b000, 0xccbb0000, 0xbb000000, 0xddd00000, 0xdd000000,
     0x00000000, 0x0000bb00, 0x000bc4b0, 0x000bbcb0, 0x00000bcb, 0x00000bbc, 0x00000ddb, 0x000000dd},
    {0xb0000000, 0x4b0bb000, 0xccbc4b00, 0xbd3bcb00, 0xb33db000, 0xbbccb000, 0xccbb0000, 0xbbb00000,
     0x000000bb, 0x00bb0bc4, 0x0bc4bcbb, 0x0cbcbcc4, 0x00bd3bcc, 0x00bd33bc, 0x000bbccb, 0x00000bbb},
    {0xbb000000, 0x4cbbb000, 0xcbcc4b00, 0xbbbcbcb0, 0xbeeeeb00, 0xe669eb00, 0xee66e000, 0xbbeeb000,
     0x0000000b, 0x00bbb0b4, 0x0bc4cbbb, 0x0bbcceee, 0x0bcbe69e, 0x0bbee66e, 0x00bbeeeb, 0x000bbbbb},
    // focus: authored 16x8 effect; low nibble is the leftmost pixel.
    {0x00000000,0x66000000,0x00600000,0x00060000,0x00060000,0x00600000,0x66000000,0x00000000,
     0x00000000,0x00000660,0x00006000,0x00060009,0x00060000,0x00006000,0x00000660,0x00000000},
    // jetE: authored 16x8 effect; low nibble is the leftmost pixel.
    {0x00000000,0x70000000,0x87777000,0x88887771,0x87777770,0x77710000,0x00000000,0x00000000,
     0x00000000,0x00008877,0x00077888,0x01789998,0x01788888,0x00177777,0x00017771,0x00000000},
    // jetW: authored 16x8 effect; low nibble is the leftmost pixel.
    {0x00000000,0x77880000,0x88877000,0x89998710,0x88888710,0x77777100,0x17771000,0x00000000,
     0x00000000,0x00000007,0x00077778,0x17778888,0x07777778,0x00001777,0x00000000,0x00000000},
    // jetV: authored 16x8 effect; low nibble is the leftmost pixel.
    {0x78000000,0x88000000,0x88700000,0x98700000,0x98700000,0x87700000,0x71000000,0x10000000,
     0x00000007,0x00000077,0x00000777,0x00000778,0x00001789,0x00001778,0x00000177,0x00000011},
    // gritNear: authored 16x8 effect; low nibble is the leftmost pixel.
    {0x00000000,0xa0000000,0x0a200000,0x0a000000,0x200a5000,0x52a00000,0x55000000,0x00000000,
     0x00000000,0x00000000,0x0000000a,0x000000a0,0x000005a0,0x00000a02,0x00000055,0x00000000},
    // gritFar: authored 16x8 effect; low nibble is the leftmost pixel.
    {0x00000000,0x00000200,0x0000a000,0x00000000,0x00200000,0x00000000,0x05000500,0x00000000,
     0x00000000,0x000a0000,0x00000000,0x00020000,0x000000a0,0x00000000,0x00005000,0x00000000},
    // waterNear: authored 16x8 effect; low nibble is the leftmost pixel.
    {0x00000000,0x00800000,0x08700000,0x87000000,0x97078000,0x88770000,0x77000000,0x00000000,
     0x00000000,0x00000800,0x00000780,0x00000078,0x00087079,0x00007778,0x00000077,0x00000000},
    // waterFar: authored 16x8 effect; low nibble is the leftmost pixel.
    {0x00000000,0x00000800,0x00007000,0x00000000,0x00800000,0x00007000,0x07700000,0x00000000,
     0x00000000,0x00080000,0x00000000,0x00070000,0x00000800,0x00070008,0x00000770,0x00000000},
    // hitNear: authored 16x8 effect; low nibble is the leftmost pixel.
    {0x30000000,0x93000300,0x99336000,0x99930000,0x99993660,0x99300000,0x93030000,0x30000000,
     0x00000000,0x00030003,0x00006339,0x00000399,0x00669399,0x00000039,0x00003003,0x00000000},
    // hitFar: authored 16x8 effect; low nibble is the leftmost pixel.
    {0x00000000,0x90000030,0x00006000,0x00300000,0x00003000,0x00000600,0x03000000,0x00000000,
     0x00000000,0x00300000,0x00030000,0x00000030,0x00006000,0x00000000,0x00000300,0x00000000},
    // bolt A
    {0x30000000,0x93000000,0x39300000,0x99930000,0x33000000,0x00000000,0x30000000,0x03000000,
     0x00000003,0x00000039,0x00000000,0x00003399,0x00000393,0x00000093,0x00000003,0x00000000},
    // bolt B
    {0x00000000,0x30000000,0x93000000,0x99300000,0x00330000,0x00000000,0x30000000,0x03000000,
     0x00000003,0x00000009,0x00000003,0x00000399,0x00000393,0x00000093,0x00000003,0x00000000},
    // cinder A
    {0x60000000,0x00000000,0x00600000,0x36000000,0x93360000,0x93600000,0x36000000,0x60000000,
     0x00000006,0x00000063,0x00000693,0x00006393,0x00063939,0x00063339,0x00006333,0x00000006},
    // cinder B
    {0x06000000,0x60000000,0x30600000,0x36000000,0x33060000,0x93600000,0x36000000,0x60000000,
     0x00000000,0x00000600,0x00000066,0x00000639,0x00006399,0x00063399,0x00006333,0x00000066},
    // leaf face
    {0x00000000,0x00000000,0xb0000000,0x4cb00000,0x944b0000,0x494cb000,0xbbc4cb00,0x0000bb00,
     0x00bb0000,0x00b44cb0,0x00b4444c,0x000bc494,0x0000bc49,0x00000bbc,0x00000000,0x00000000},
    // leaf edge
    {0x00000000,0x00000000,0x00000000,0xb0000000,0x9cb00000,0xb44b0000,0x000bb000,0x00000000,
     0x00000000,0x000bb000,0x000b44b0,0x0000b49c,0x000000b4,0x00000000,0x00000000,0x00000000},
    // static near
    {0x00300000,0x03900000,0x03000000,0x30003000,0x93330000,0x33000000,0x00300000,0x00030000,
     0x00300000,0x00330000,0x00003000,0x00000339,0x00033339,0x00000030,0x00003900,0x00003000},
    // static far
    {0x00030000,0x00003000,0x00000000,0x00000300,0x00000000,0x00000000,0x00090000,0x00030000,
     0x00030000,0x00090000,0x00000000,0x00300000,0x00000000,0x00000000,0x00003000,0x00030000},
    // ash near
    {0x06000000,0x00060000,0x30600000,0x600d0000,0x36000000,0x60060000,0x00d00000,0x00000000,
     0x00000000,0x00060003,0x00000066,0x00060636,0x00000063,0x00000606,0x000000d0,0x00000000},
    // ash far
    {0x00060000,0x00000000,0x0d000000,0x00000000,0x00006000,0x00000000,0x00d00000,0x00000000,
     0x00000000,0x00000600,0x00000000,0x006000d0,0x00000000,0x000d0000,0x00000600,0x00000000},
    // leaf chips near
    {0x00b00000,0x04cb0000,0x0bc00000,0xb0000000,0x4cb00000,0x0b4b0000,0x00bb0000,0x00000000,
     0x000b0000,0x000bcb00,0x00000cb0,0x0000000b,0x000b4b00,0x0000cb00,0x00000000,0x00000000},
    // leaf chips far
    {0x00bc0000,0x000b0000,0x00000000,0x00000000,0x00000b00,0x00000000,0x00b00000,0x00c00000,
     0x000b0000,0x000c0000,0x00000000,0x00b00000,0x00000000,0x00bc0000,0x00000000,0x00000000},
    // berry carried from bush
    {0xb0000000,0xcb000000,0xeee00000,0x699e0000,0x669e0000,0x666e0000,0xeee00000,0x00000000,
     0x000000b4,0x0000000b,0x0000000e,0x000000e6,0x000000e6,0x000000e6,0x0000000e,0x00000000},
    // leaf to mouth
    {0x00000000,0x00000000,0xb0000000,0x4cb00000,0xc4cb0000,0xbcb00000,0x00bd0000,0x00000000,
     0x00000000,0x00000bb0,0x00000b44,0x000000b4,0x0000000b,0x00000000,0x00000000,0x00000000},
    // litter morsel
    {0x00000000,0x00000000,0xdd000000,0xaad00000,0x93d00000,0xad000000,0xd0000000,0x00000000,
     0x00000000,0x00000000,0x00000000,0x000000dd,0x00000daa,0x00000dda,0x0000000d,0x00000000},
    // aquatic forage morsel
    {0x00000000,0x00000000,0x8b000000,0xc9b00000,0x8b000000,0xcb000000,0x00000000,0x00000000,
     0x00000000,0x0000000b,0x000000bc,0x00000b8c,0x000000bc,0x0000000b,0x00000000,0x00000000},
    // berry crumbs
    {0x00000000,0x0e600000,0x0ee00000,0x00000000,0xe0000000,0x00000000,0x00000000,0x00000000,
     0x00000000,0x00000e00,0x00000000,0x00000e60,0x00000000,0x00000000,0x00000000,0x00000000},
    // plant crumbs
    {0x00000000,0x00cb0000,0x00b00000,0x00000000,0xb0000000,0x00000000,0x00000000,0x00000000,
     0x00000000,0x00000c00,0x00000000,0x00000b40,0x00000000,0x00000000,0x00000000,0x00000000},
    // wet crumbs
    {0x00000000,0x00800000,0x00790000,0x00000000,0x80000000,0x00000000,0x00000000,0x00000000,
     0x00000000,0x00000700,0x00000000,0x00000780,0x00000000,0x00000000,0x00000000,0x00000000},
    // soft earth scuff
    {0x00000000,0x00000000,0x0a000000,0x000ad000,0x000d0000,0x0a000000,0x000d0000,0x00000000,
     0x00000000,0x00000000,0x00000000,0x000a0000,0x00000002,0x000ad000,0x000d0000,0x00000000},
};
#define FRAME(n) obj_frame_tiles(sPixels[n])
static const struct SpriteFrameImage sFrames[] =
{
    FRAME(0), FRAME(1), FRAME(2), FRAME(3), FRAME(4), FRAME(5), FRAME(6),
    FRAME(7), FRAME(8), FRAME(9), FRAME(10), FRAME(11), FRAME(12),
    FRAME(13), FRAME(14), FRAME(15), FRAME(16), FRAME(17), FRAME(18),
    FRAME(19), FRAME(20), FRAME(21), FRAME(22), FRAME(23), FRAME(24),
    FRAME(25), FRAME(26), FRAME(27), FRAME(28), FRAME(29), FRAME(30),
    FRAME(31),FRAME(32),FRAME(33),FRAME(34),FRAME(35),FRAME(36),FRAME(37),FRAME(38),FRAME(39),FRAME(40),
    FRAME(41),FRAME(42),FRAME(43),FRAME(44),FRAME(45),FRAME(46),FRAME(47),FRAME(48),FRAME(49),FRAME(50),FRAME(51),FRAME(52),
    FRAME(53),FRAME(54),FRAME(55),FRAME(56),FRAME(57),FRAME(58),FRAME(59),FRAME(60),
};
static const u16 sColors[16] = {0,RGB(3,4,6),RGB(16,17,19),RGB(31,25,4),RGB(6,29,11),RGB(6,7,9),
    RGB(31,9,4),RGB(3,18,31),RGB(18,29,31),RGB(31,31,31),RGB(28,20,11),
    RGB(4,10,6),RGB(9,20,6),RGB(14,8,4),RGB(18,3,6)};
static const struct SpritePalette sPalette = {sColors,ATLAS_BAR_TAG};
static const struct OamData sOam =
{
    .shape=SPRITE_SHAPE(16x8), .size=SPRITE_SIZE(16x8), .priority=1,
};

static void UpdateOverlay(struct Sprite *sprite, bool8 shot)
{
    unsigned slot = sprite->data[0];
    u32 gen = (u16)sprite->data[1] | ((u32)(u16)sprite->data[2]<<16);
    struct ObjectEvent *actor = AtlasBehavior_Owner(slot,gen);
    struct AtlasVitals v;
    bool8 charging;
    int x=0,y=0;
    unsigned image=0;
    if (!actor || !(shot ? AtlasDuel_Shot(slot,gen,&x,&y,&image) : AtlasDuel_Bar(slot,gen,&v,&charging)))
    {
        u8 pal = sprite->oam.paletteNum;
        DestroySprite(sprite);
        if (GetSpritePaletteTagByPaletteNum(pal)==ATLAS_BAR_TAG)
            FieldEffectFreePaletteIfUnused(pal);
        return;
    }
    struct Sprite *owner = &gSprites[actor->spriteId];
    sprite->x = owner->x;
    if (shot)
    {
        sprite->x += x;
        sprite->y = owner->y - owner->centerToCornerVecY - 8 + y; // ground-tile center even for large graphics
        sprite->invisible = owner->invisible;
        if ((unsigned)sprite->data[3]!=image)
        {
            RequestSpriteFrameImageCopy(image,sprite->oam.tileNum,sFrames);
            sprite->data[3]=image;
        }
        return;
    }
    // Monster graphics have transparent padding above the silhouette.
    sprite->y = owner->y + owner->centerToCornerVecY + 6;
    sprite->x2 = owner->x2;
    sprite->data[4] = (sprite->data[4]+1)&15;
    sprite->y2 = owner->y2 - (charging && sprite->data[4]>=8 ? 2 : 0);
    sprite->invisible = owner->invisible;
    unsigned gray = v.hp ? 0 : AtlasVitals_Gray(v);
    int frame = v.hp || gray == ATLAS_GRAY_CAPACITY ? v.hp : 13 + gray/2;
    // A full native copy queue did not publish this frame. Keep the
    // old receipt so the next callback retries, even if HP stays unchanged.
    if (sprite->data[3] != frame
        && TryRequestSpriteFrameImageCopy(frame,sprite->oam.tileNum,sFrames))
        sprite->data[3] = frame;
}

static void SpriteCB_AtlasHealth(struct Sprite *sprite)
{
    UpdateOverlay(sprite,FALSE);
}

static void SpriteCB_AtlasShot(struct Sprite *sprite)
{
    UpdateOverlay(sprite,TRUE);
}

static const struct SpriteTemplate sTemplate =
{
    .tileTag=TAG_NONE, .paletteTag=ATLAS_BAR_TAG, .oam=&sOam,
    .anims=gDummySpriteAnimTable, .images=sFrames, .affineAnims=gDummySpriteAffineAnimTable,
    .callback=SpriteCB_AtlasHealth,
};

static void SpriteCB_AtlasCrop(struct Sprite *sprite)
{
    s32 px,py;
    s16 dx,dy;
    unsigned stage=0;
    if (AtlasWorld_IsActive() && !AtlasWorld_InCave())
    {
        AtlasWorld_GetPosition(&px,&py);
        stage=AtlasBehavior_Crop(sprite->data[0],px,py,&dx,&dy);
    }
    if (!stage)
    {
        u8 pal=sprite->oam.paletteNum;
        DestroySprite(sprite);
        if (GetSpritePaletteTagByPaletteNum(pal)==ATLAS_BAR_TAG)
            FieldEffectFreePaletteIfUnused(pal);
        return;
    }
    s16 x=gSaveBlock1Ptr->pos.x+MAP_OFFSET+dx;
    s16 y=gSaveBlock1Ptr->pos.y+MAP_OFFSET+dy;
    SetSpritePosToOffsetMapCoords(&x,&y,8,7);
    sprite->x=x;
    sprite->y=y;
    // Keep fruit at foot level, but do not let tall grass or the
    // claimant's 32px sprite cover the sole clue to a food encounter.
    bool8 focal=sprite->data[0]==ATLAS_BEDS;
    sprite->oam.priority=focal ? 1 : 2;
    sprite->subpriority=focal ? 0x50 : 0xf0;
    sprite->invisible=AtlasSwim_Submerged();
    // A plant is steady during approach. A real feeding wait dips the
    // branch gently; two claimants make it rustle. Never shake other flowers.
    u16 phase=(u16)(++sprite->data[4])&31;
    sprite->data[4]=phase;
    sprite->x2=(focal ? ((px+dx)&1 ? 4 : -4) : 0)
        +(stage==5 ? (phase<6 ? -2 : phase<12 ? 2 : 0) : 0);
    sprite->y2=(focal ? 5 : 0)+(stage==4 && phase<10 ? 2 : 0);
    unsigned frame=stage>=3 ? 30 : 27+stage;
    if (sprite->data[3]!=(int)frame)
    {
        sprite->data[3]=frame;
        RequestSpriteFrameImageCopy(frame,sprite->oam.tileNum,sFrames);
    }
}

// This check is made only after a denied, real adjacent crop transaction.
// Optional sprites may be hidden, delayed, recycled or absent under pressure.
// Validate current ecology stage, exact mapped tile and the live callback's
// last image. The renderer never grants or consumes a growing cycle.
bool8 AtlasCrop_VisibleGrowing(unsigned bed,s16 x,s16 y)
{
    if (bed>=ATLAS_BEDS || !gSaveBlock1Ptr || !AtlasWorld_IsActive() || AtlasWorld_InCave()
        || AtlasSwim_Submerged()) return FALSE;
    s32 px,py;
    s16 dx,dy;
    AtlasWorld_GetPosition(&px,&py);
    unsigned stage=AtlasBehavior_Crop(bed,px,py,&dx,&dy);
    if ((stage!=1 && stage!=2) || x!=gSaveBlock1Ptr->pos.x+MAP_OFFSET+dx
        || y!=gSaveBlock1Ptr->pos.y+MAP_OFFSET+dy) return FALSE;
    SetSpritePosToOffsetMapCoords(&x,&y,8,7);
    for (unsigned i=0;i<MAX_SPRITES;i++)
    {
        const struct Sprite *s=&gSprites[i];
        if (s->inUse && !s->invisible && s->coordOffsetEnabled && s->callback==SpriteCB_AtlasCrop
            && s->data[0]==bed && !s->data[1] && !s->data[2] && s->data[3]==27+stage
            && s->x==x && s->y==y && !s->x2 && !s->y2) return TRUE;
    }
    return FALSE;
}

static void SpriteCB_AtlasLanding(struct Sprite *sprite)
{
    unsigned packed=(u16)sprite->data[0],slot=packed&255,age=packed>>11;
    unsigned kind=(packed>>8)&7;
    u32 gen=(u16)sprite->data[1]|((u32)(u16)sprite->data[2]<<16);
    struct ObjectEvent *owner=AtlasBehavior_Owner(slot,gen);
    if (!owner || !AtlasWorld_IsActive() || AtlasWorld_InCave() || age>=10)
    {
        u8 pal=sprite->oam.paletteNum;
        DestroySprite(sprite);
        if(GetSpritePaletteTagByPaletteNum(pal)==ATLAS_BAR_TAG)FieldEffectFreePaletteIfUnused(pal);
        return;
    }
    s32 px,py;
    AtlasWorld_GetPosition(&px,&py);
    s32 wx=(s32)((u16)sprite->data[4]|((u32)(u16)sprite->data[5]<<16));
    s32 wy=(s32)((u16)sprite->data[6]|((u32)(u16)sprite->data[7]<<16));
    s32 dx=wx-px,dy=wy-py;
    if(dx>ATLAS_WORLD_WIDTH/2)dx-=ATLAS_WORLD_WIDTH;
    if(dx< -ATLAS_WORLD_WIDTH/2)dx+=ATLAS_WORLD_WIDTH;
    sprite->invisible=dx< -9 || dx>9 || dy< -7 || dy>7;
    if(!sprite->invisible)
    {
        s16 x=gSaveBlock1Ptr->pos.x+MAP_OFFSET+dx,y=gSaveBlock1Ptr->pos.y+MAP_OFFSET+dy;
        SetSpritePosToOffsetMapCoords(&x,&y,8,kind==ATLAS_LAND_CONTACT?4:8);
        sprite->x=x;sprite->y=y;
        unsigned frame=AtlasMotion_LandImage(kind,age);
        if(sprite->data[3]!=(int)frame)
        {
            RequestSpriteFrameImageCopy(frame,sprite->oam.tileNum,sFrames);
            sprite->data[3]=frame;
        }
    }
    sprite->data[0]+=1<<11;
}

// One transaction, one brief action. Unlike the passive plant, morsels
// are front-of-actor sprites: the viewer can follow the bite even when a
// large species stands directly on top of its source tile.
enum { FOOD_TRAVEL=14, FOOD_CHEW=28, FOOD_END=36, FOOD_SCUFF_END=12 };
static void SpriteCB_AtlasFood(struct Sprite *sprite)
{
    unsigned slot=(u16)sprite->data[0]&255,cue=(u16)sprite->data[0]>>8;
    u32 gen=(u16)sprite->data[1]|((u32)(u16)sprite->data[2]<<16);
    unsigned age=(u16)sprite->data[3]>>8,last=(u8)sprite->data[3];
    bool8 aquatic=cue==ATLAS_CUE_AQUATIC || cue==ATLAS_CUE_SURFACE_AQUATIC;
    struct ObjectEvent *a=AtlasBehavior_Owner(slot,gen);
    if (!a || !AtlasWorld_IsActive() || AtlasWorld_InCave()
        || AtlasSwim_Submerged()!=(cue==ATLAS_CUE_AQUATIC)
        || age>=(cue==ATLAS_CUE_YIELD ? FOOD_SCUFF_END : FOOD_END))
    {
        u8 pal=sprite->oam.paletteNum;
        DestroySprite(sprite);
        if (GetSpritePaletteTagByPaletteNum(pal)==ATLAS_BAR_TAG)
            FieldEffectFreePaletteIfUnused(pal);
        return;
    }
    struct Sprite *owner=&gSprites[a->spriteId];
    s32 px,py;
    AtlasWorld_GetPosition(&px,&py);
    s32 wx=(s32)((u16)sprite->data[4]|((u32)(u16)sprite->data[5]<<16));
    s32 wy=(s32)((u16)sprite->data[6]|((u32)(u16)sprite->data[7]<<16));
    int dx=AtlasRoam_Delta(AtlasRoam_X(wx),AtlasRoam_X(px)),dy=wy-py;
    sprite->invisible=owner->invisible || dx < -9 || dx > 9 || dy < -7 || dy > 7;
    unsigned frame=aquatic?56:53+cue;
    if (!sprite->invisible)
    {
        s16 x=gSaveBlock1Ptr->pos.x+MAP_OFFSET+dx,y=gSaveBlock1Ptr->pos.y+MAP_OFFSET+dy;
        SetSpritePosToOffsetMapCoords(&x,&y,8,6);
        if (cue==ATLAS_CUE_YIELD)
        {
            frame=60; y-=age/4;
        }
        else
        {
            int facing=a->facingDirection;
            int mx=owner->x+owner->x2+(facing==DIR_WEST ? -6 : facing==DIR_EAST ? 6 : 0);
            int my=owner->y+owner->y2-owner->centerToCornerVecY-(facing==DIR_NORTH ? 17 : 12);
            int t=age<FOOD_TRAVEL ? age : FOOD_TRAVEL;
            x+=(mx-x)*t/FOOD_TRAVEL;
            y+=(my-y)*t/FOOD_TRAVEL;
            y-=t*(FOOD_TRAVEL-t)/12;
            if (age>=FOOD_TRAVEL && age<FOOD_CHEW) y-=((age-FOOD_TRAVEL)/3)&1;
            if (age>=FOOD_CHEW)
            {
                frame=cue==ATLAS_CUE_BERRY ? 57 : aquatic ? 59 : 58;
                y-=(age-FOOD_CHEW)/3;
            }
        }
        sprite->x=x; sprite->y=y;
        if (last!=frame) {RequestSpriteFrameImageCopy(frame,sprite->oam.tileNum,sFrames);last=frame;}
    }
    sprite->data[3]=((age+1)<<8)|last;
}

void AtlasDuel_HideLayerOverlays(void)
{
    for(unsigned i=0;i<MAX_SPRITES;i++)
        if(gSprites[i].inUse && (gSprites[i].callback==SpriteCB_AtlasHealth
          || gSprites[i].callback==SpriteCB_AtlasFood || gSprites[i].callback==SpriteCB_AtlasLanding || gSprites[i].callback==SpriteCB_AtlasShot || gSprites[i].callback==SpriteCB_AtlasCrop))
            gSprites[i].invisible=TRUE;
}

static struct Sprite *ShowOverlay(unsigned slot, u32 generation, SpriteCallback callback)
{
    unsigned freeCount=0, crops=0, bites=0;
    for (unsigned i=0; i<MAX_SPRITES; i++)
    {
        if (!gSprites[i].inUse) freeCount++;
        else if (gSprites[i].callback==callback && (unsigned)gSprites[i].data[0]==slot
               && (u16)gSprites[i].data[1]==(u16)generation && (u16)gSprites[i].data[2]==(generation>>16))
            return &gSprites[i];
        else if (gSprites[i].callback==SpriteCB_AtlasCrop && gSprites[i].data[0]!=ATLAS_BEDS) crops++;
        else if (gSprites[i].callback==SpriteCB_AtlasFood) bites++;
    }
    // Reserve a focal-plant slot so two background regrowth records
    // cannot starve the current food story. All are optional under pressure.
    if ((callback==SpriteCB_AtlasCrop && slot!=ATLAS_BEDS && crops>=2)
      || (callback==SpriteCB_AtlasFood && bites>=2)) return NULL;
    if (freeCount<=((callback==SpriteCB_AtlasCrop || callback==SpriteCB_AtlasFood) ? 8 : 4) || (IndexOfSpritePaletteTag(ATLAS_BAR_TAG)==0xFF
                      && IndexOfSpritePaletteTag(TAG_NONE)==0xFF)) return NULL;
    // A sidestep can place a health bar exactly over the old target tile.
    // The short-lived tell/projectile/landing draws in front of the bar.
    unsigned id = CreateSpriteAtEndUnchecked(&sTemplate,0,0,callback==SpriteCB_AtlasShot?0x48:0x51);
    if (id==MAX_SPRITES) return NULL;
    struct Sprite *sprite = &gSprites[id];
    unsigned pal = LoadSpritePalette(&sPalette);
    if (pal==0xFF)
    {
        DestroySprite(sprite);
        return NULL;
    }
    sprite->callback = callback;
    sprite->oam.paletteNum = pal;
    sprite->coordOffsetEnabled = TRUE;
    sprite->invisible = TRUE;
    sprite->data[0] = slot;
    sprite->data[1] = generation;
    sprite->data[2] = generation>>16;
    sprite->data[3] = -1;
    sprite->animPaused = TRUE;
    return sprite;
}

void AtlasDuel_ShowBar(unsigned slot, u32 generation)
{
    ShowOverlay(slot,generation,SpriteCB_AtlasHealth);
}

void AtlasDuel_ShowShot(unsigned slot, u32 generation)
{
    ShowOverlay(slot,generation,SpriteCB_AtlasShot);
}

// Stagger admissions and reserve objects for movement and combat.
void AtlasCrop_Update(s32 px, s32 py)
{
    static u8 next;
    s16 dx,dy;
    unsigned bed=next;
    next=(next+1)%(ATLAS_BEDS+1);
    if (AtlasBehavior_Crop(bed,px,py,&dx,&dy))
        ShowOverlay(bed,0,SpriteCB_AtlasCrop);
}


// Ranged release converts its existing shot OBJ in place. A contact-only
// Tackle can request one under the same four-free-object reserve. The exact
// world point survives movement of either participant and camera rebasing.
void AtlasDuel_ShowLanding(unsigned slot,u32 gen,const struct AtlasAction *a,unsigned kind)
{
    struct ObjectEvent *owner=AtlasBehavior_Owner(slot,gen);
    if(!owner || kind>=ATLAS_LAND_COUNT || !AtlasWorld_IsActive() || AtlasWorld_InCave())return;
    struct Sprite *sprite=ShowOverlay(slot,gen,SpriteCB_AtlasShot);
    if(!sprite)return;
    s32 x,y;
    AtlasWorld_GetPosition(&x,&y);
    x+=owner->currentCoords.x-(gSaveBlock1Ptr->pos.x+MAP_OFFSET)+a->aimX;
    y+=owner->currentCoords.y-(gSaveBlock1Ptr->pos.y+MAP_OFFSET)+a->aimY;
    if(x<0)x+=ATLAS_WORLD_WIDTH;
    if(x>=ATLAS_WORLD_WIDTH)x-=ATLAS_WORLD_WIDTH;
    sprite->data[0]=slot|(kind<<8);
    sprite->data[4]=(u16)x;sprite->data[5]=(u32)x>>16;
    sprite->data[6]=(u16)y;sprite->data[7]=(u32)y>>16;
    sprite->callback=SpriteCB_AtlasLanding;
    SpriteCB_AtlasLanding(sprite);
}


void AtlasFood_Show(unsigned slot,u32 generation,s32 x,s32 y,enum AtlasFoodCue cue)
{
    if ((unsigned)cue>=ATLAS_CUE_COUNT || !AtlasBehavior_Owner(slot,generation)) return;
    struct Sprite *sprite=ShowOverlay(slot|(cue<<8),generation,SpriteCB_AtlasFood);
    if (!sprite) return;
    sprite->data[3]=255;
    sprite->data[4]=(u16)x; sprite->data[5]=(u32)x>>16;
    sprite->data[6]=(u16)y; sprite->data[7]=(u32)y>>16;
    sprite->subpriority=0x49;
    SpriteCB_AtlasFood(sprite);
}
