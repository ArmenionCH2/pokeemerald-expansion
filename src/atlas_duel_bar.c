#include "global.h"
#include "constants/rgb.h"
#include "atlas_behavior.h"
#include "atlas_duel.h"
#include "atlas_orchard.h"
#include "atlas_swim.h"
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
};
#define FRAME(n) obj_frame_tiles(sPixels[n])
static const struct SpriteFrameImage sFrames[] =
{
    FRAME(0), FRAME(1), FRAME(2), FRAME(3), FRAME(4), FRAME(5), FRAME(6),
    FRAME(7), FRAME(8), FRAME(9), FRAME(10), FRAME(11), FRAME(12),
    FRAME(13), FRAME(14), FRAME(15), FRAME(16), FRAME(17), FRAME(18),
    FRAME(19), FRAME(20), FRAME(21), FRAME(22), FRAME(23), FRAME(24),
    FRAME(25), FRAME(26), FRAME(27), FRAME(28), FRAME(29), FRAME(30),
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
        sprite->y = owner->y + y;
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
    if (sprite->data[3] != frame)
    {
        RequestSpriteFrameImageCopy(frame,sprite->oam.tileNum,sFrames);
        sprite->data[3] = frame;
    }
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
    sprite->oam.priority=2;
    sprite->subpriority=0xf0;
    sprite->invisible=AtlasSwim_Submerged();
    if (sprite->data[3]!=27+(int)stage)
    {
        sprite->data[3]=27+stage;
        RequestSpriteFrameImageCopy(27+stage,sprite->oam.tileNum,sFrames);
    }
}

void AtlasDuel_HideLayerOverlays(void)
{
    for(unsigned i=0;i<MAX_SPRITES;i++)
        if(gSprites[i].inUse && (gSprites[i].callback==SpriteCB_AtlasHealth
          || gSprites[i].callback==SpriteCB_AtlasShot || gSprites[i].callback==SpriteCB_AtlasCrop))
            gSprites[i].invisible=TRUE;
}

static void ShowOverlay(unsigned slot, u32 generation, SpriteCallback callback)
{
    unsigned freeCount=0, crops=0;
    for (unsigned i=0; i<MAX_SPRITES; i++)
    {
        if (!gSprites[i].inUse) freeCount++;
        else if (callback==SpriteCB_AtlasCrop && gSprites[i].callback==callback && ++crops>=3) return;
        else if (gSprites[i].callback==callback && (unsigned)gSprites[i].data[0]==slot) return;
    }
    if (freeCount<=(callback==SpriteCB_AtlasCrop ? 8 : 4) || (IndexOfSpritePaletteTag(ATLAS_BAR_TAG)==0xFF
                      && IndexOfSpritePaletteTag(TAG_NONE)==0xFF)) return;
    unsigned id = CreateSpriteAtEndUnchecked(&sTemplate,0,0,0x51);
    if (id==MAX_SPRITES) return;
    struct Sprite *sprite = &gSprites[id];
    unsigned pal = LoadSpritePalette(&sPalette);
    if (pal==0xFF)
    {
        DestroySprite(sprite);
        return;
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
    next=(next+1)%ATLAS_BEDS;
    if (AtlasBehavior_Crop(bed,px,py,&dx,&dy))
        ShowOverlay(bed,0,SpriteCB_AtlasCrop);
}
