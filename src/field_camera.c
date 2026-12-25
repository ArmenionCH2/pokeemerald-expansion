#include "global.h"
#include "atlas_ford.h"
#include "atlas_cave.h"
#include "atlas_cave_art.h"
#include "atlas_cave_facade_art.h"
#include "atlas_vegetation.h"
#include "atlas_cascade_art.h"
#include "atlas_native_fall_art.h"
#include "atlas_landscape_cliff_art.h"
#include "atlas_mountain_art48.h"
#include "atlas_mountain_art49.h"
#include "atlas_landform_polish54.h"
#include "atlas_hydraulic_banks.h"
#include "atlas_swim.h"
#include "atlas_surface_depth.h"
#include "atlas_shore_art50.h"
#include "atlas_lily.h"
#include "atlas_world.h"
#include "atlas_foliage.h"
#include "atlas_slope.h"
#include "berry.h"
#include "bike.h"
#include "field_camera.h"
#include "field_player_avatar.h"
#include "fieldmap.h"
#include "event_object_movement.h"
#include "gpu_regs.h"
#include "menu.h"
#include "overworld.h"
#include "rotating_gate.h"
#include "sprite.h"
#include "text.h"
#include "tilesets.h"

//EWRAM_DATA bool8 gUnusedBikeCameraAheadPanback = FALSE;   //  Old EWRAM variable that was never set to anything other than false

struct FieldCameraOffset
{
    u8 xPixelOffset;
    u8 yPixelOffset;
    u8 xTileOffset;
    u8 yTileOffset;
    bool8 copyBGToVRAM;
};

static void RedrawMapSliceNorth(struct FieldCameraOffset *, const struct MapLayout *);
static void RedrawMapSliceSouth(struct FieldCameraOffset *, const struct MapLayout *);
static void RedrawMapSliceEast(struct FieldCameraOffset *, const struct MapLayout *);
static void RedrawMapSliceWest(struct FieldCameraOffset *, const struct MapLayout *);
static s32 MapPosToBgTilemapOffset(struct FieldCameraOffset *, s32, s32);
static void DrawWholeMapViewInternal(int, int, const struct MapLayout *);
static void DrawMetatileAt(const struct MapLayout *, u16, int, int);
static void DrawMetatile(s32, const u16 *, u16);
static void CameraPanningCB_PanAhead(void);

static struct FieldCameraOffset sFieldCameraOffset;
static s16 sHorizontalCameraPan;
static s16 sVerticalCameraPan;
static bool8 sBikeCameraPanFlag;
static void (*sFieldCameraPanningCallback)(void);

COMMON_DATA struct CameraObject gFieldCamera = {0};
COMMON_DATA u16 gTotalCameraPixelOffsetY = 0;
COMMON_DATA u16 gTotalCameraPixelOffsetX = 0;

static void ResetCameraOffset(struct FieldCameraOffset *cameraOffset)
{
    cameraOffset->xTileOffset = 0;
    cameraOffset->yTileOffset = 0;
    cameraOffset->xPixelOffset = 0;
    cameraOffset->yPixelOffset = 0;
    cameraOffset->copyBGToVRAM = TRUE;
}

static void AddCameraTileOffset(struct FieldCameraOffset *cameraOffset, u32 xOffset, u32 yOffset)
{
    cameraOffset->xTileOffset += xOffset;
    cameraOffset->xTileOffset %= 32;
    cameraOffset->yTileOffset += yOffset;
    cameraOffset->yTileOffset %= 32;
}

static void AddCameraPixelOffset(struct FieldCameraOffset *cameraOffset, u32 xOffset, u32 yOffset)
{
    cameraOffset->xPixelOffset += xOffset;
    cameraOffset->yPixelOffset += yOffset;
}

void ResetFieldCamera(void)
{
    ResetCameraOffset(&sFieldCameraOffset);
}

void FieldUpdateBgTilemapScroll(void)
{
    u32 r4, r5;
    r5 = sFieldCameraOffset.xPixelOffset + sHorizontalCameraPan;
    r4 = sVerticalCameraPan + sFieldCameraOffset.yPixelOffset + 8;

    SetGpuReg(REG_OFFSET_BG1HOFS, r5);
    SetGpuReg(REG_OFFSET_BG1VOFS, r4);
    SetGpuReg(REG_OFFSET_BG2HOFS, r5);
    SetGpuReg(REG_OFFSET_BG2VOFS, r4);
    SetGpuReg(REG_OFFSET_BG3HOFS, r5);
    SetGpuReg(REG_OFFSET_BG3VOFS, r4);
}

void GetCameraOffsetWithPan(s16 *x, s16 *y)
{
    *x = sFieldCameraOffset.xPixelOffset + sHorizontalCameraPan;
    *y = sFieldCameraOffset.yPixelOffset + sVerticalCameraPan + 8;
}

void DrawWholeMapView(void)
{
    DrawWholeMapViewInternal(gSaveBlock1Ptr->pos.x, gSaveBlock1Ptr->pos.y, gMapHeader.mapLayout);
    sFieldCameraOffset.copyBGToVRAM = TRUE;
}

static void DrawWholeMapViewInternal(int x, int y, const struct MapLayout *mapLayout)
{
    u8 i;
    u8 j;
    u32 r6;
    u8 temp;

    for (i = 0; i < 32; i += 2)
    {
        temp = sFieldCameraOffset.yTileOffset + i;
        if (temp >= 32)
            temp -= 32;
        r6 = temp * 32;
        for (j = 0; j < 32; j += 2)
        {
            temp = sFieldCameraOffset.xTileOffset + j;
            if (temp >= 32)
                temp -= 32;
            DrawMetatileAt(mapLayout, r6 + temp, x + j / 2, y + i / 2);
        }
    }
}

static void RedrawMapSlicesForCameraUpdate(struct FieldCameraOffset *cameraOffset, int x, int y)
{
    const struct MapLayout *mapLayout = gMapHeader.mapLayout;

    if (x > 0)
        RedrawMapSliceWest(cameraOffset, mapLayout);
    if (x < 0)
        RedrawMapSliceEast(cameraOffset, mapLayout);
    if (y > 0)
        RedrawMapSliceNorth(cameraOffset, mapLayout);
    if (y < 0)
        RedrawMapSliceSouth(cameraOffset, mapLayout);
    cameraOffset->copyBGToVRAM = TRUE;
}

static void RedrawMapSliceNorth(struct FieldCameraOffset *cameraOffset, const struct MapLayout *mapLayout)
{
    u8 i;
    u8 temp;
    u32 r7;

    temp = cameraOffset->yTileOffset + 28;
    if (temp >= 32)
        temp -= 32;
    r7 = temp * 32;
    for (i = 0; i < 32; i += 2)
    {
        temp = cameraOffset->xTileOffset + i;
        if (temp >= 32)
            temp -= 32;
        DrawMetatileAt(mapLayout, r7 + temp, gSaveBlock1Ptr->pos.x + i / 2, gSaveBlock1Ptr->pos.y + 14);
    }
}

static void RedrawMapSliceSouth(struct FieldCameraOffset *cameraOffset, const struct MapLayout *mapLayout)
{
    u8 i;
    u8 temp;
    u32 r7 = cameraOffset->yTileOffset * 32;

    for (i = 0; i < 32; i += 2)
    {
        temp = cameraOffset->xTileOffset + i;
        if (temp >= 32)
            temp -= 32;
        DrawMetatileAt(mapLayout, r7 + temp, gSaveBlock1Ptr->pos.x + i / 2, gSaveBlock1Ptr->pos.y);
    }
}

static void RedrawMapSliceEast(struct FieldCameraOffset *cameraOffset, const struct MapLayout *mapLayout)
{
    u8 i;
    u8 temp;
    u32 r6 = cameraOffset->xTileOffset;

    for (i = 0; i < 32; i += 2)
    {
        temp = cameraOffset->yTileOffset + i;
        if (temp >= 32)
            temp -= 32;
        DrawMetatileAt(mapLayout, temp * 32 + r6, gSaveBlock1Ptr->pos.x, gSaveBlock1Ptr->pos.y + i / 2);
    }
}

static void RedrawMapSliceWest(struct FieldCameraOffset *cameraOffset, const struct MapLayout *mapLayout)
{
    u8 i;
    u8 temp;
    u8 r5 = cameraOffset->xTileOffset + 28;

    if (r5 >= 32)
        r5 -= 32;
    for (i = 0; i < 32; i += 2)
    {
        temp = cameraOffset->yTileOffset + i;
        if (temp >= 32)
            temp -= 32;
        DrawMetatileAt(mapLayout, temp * 32 + r5, gSaveBlock1Ptr->pos.x + 14, gSaveBlock1Ptr->pos.y + i / 2);
    }
}

void CurrentMapDrawMetatileAt(int x, int y)
{
    int offset = MapPosToBgTilemapOffset(&sFieldCameraOffset, x, y);

    if (offset >= 0)
    {
        DrawMetatileAt(gMapHeader.mapLayout, offset, x, y);
        sFieldCameraOffset.copyBGToVRAM = TRUE;
    }
}

void DrawDoorMetatileAt(int x, int y, u16 *tiles)
{
    int offset = MapPosToBgTilemapOffset(&sFieldCameraOffset, x, y);

    if (offset >= 0)
    {
        DrawMetatile(METATILE_LAYER_TYPE_COVERED, tiles, offset);
        sFieldCameraOffset.copyBGToVRAM = TRUE;
    }
}

/* Use the actual Emerald primary cliff metatiles, not contour islands,
 * on proven continuous hydraulic wall geometry. The original primary
 * graphics and palette 3 are already resident in Atlas; no new tiles,
 * DMA or persistent state. The underlying packed entry retains its
 * normal Atlas collision/behavior. */
static const u16 *HydraulicCliffArt(const u16 *map, int x, int y, unsigned id)
{
    if (id < ATLAS_ROCK_CLIFF_FIRST || id >= ATLAS_ROCK_CLIFF_FIRST+47 || AtlasWorld_Generation() < 39)
        return NULL;
    u16 entry, semantic;
    if (!AtlasStream_ReadLocalSemantics(map,x,y,&entry,&semantic)
        || (entry&0x3FFF)!=(PACK_METATILE(id)|PACK_COLLISION(1)|PACK_ELEVATION(3))
        || !AtlasHydraulicBank_IsEscarpment(semantic))
        return NULL;
    static const s8 dx[]={0,1,0,-1},dy[]={-1,0,1,0};
    unsigned connected=0;
    for (unsigned i=0;i<4;i++)
    {
        if (!AtlasStream_ReadLocalSemantics(map,x+dx[i],y+dy[i],&entry,&semantic))
            return NULL;
        if ((entry&0xC00) && (AtlasHydraulicBank_IsEscarpment(semantic)
            || AtlasHydraulic_Role(semantic)==ATLAS_HYDRAULIC_LIP
            || AtlasHydraulic_Role(semantic)==ATLAS_HYDRAULIC_FACE
            || AtlasHydraulic_Role(semantic)==ATLAS_HYDRAULIC_RAPID
            || AtlasHydraulic_Role(semantic)==ATLAS_HYDRAULIC_SMALL_LIP
            || AtlasHydraulic_Role(semantic)==ATLAS_HYDRAULIC_SMALL_FACE))
            connected|=1u<<i;
    }
    // At a real transverse end, the native left/right side face closes
    // the escarpment. Interior sections remain continuous top/body/base.
    unsigned native;
    if (!(connected&8)) native=0x7B;
    else if (!(connected&2)) native=0x7D;
    else if (!(connected&1)) native=0x7C;
    else if (!(connected&4)) native=0x91;
    else native=0xA9;
    return gTileset_General.metatiles+native*8;
}

static void DrawMetatileAt(const struct MapLayout *mapLayout, u16 offset, int x, int y)
{
    // Read the ID and layer from the same restored entry.
    bool8 surface = AtlasWorld_IsActive() && gBackupMapLayout.width == 35 && gBackupMapLayout.height == 34;
    if (surface)
        AtlasStream_RestoreArt(gBackupMapLayout.map, x, y);
    if (surface && AtlasSwim_Submerged())
    {
        u16 bed[8];
        if (AtlasStream_Bed(gBackupMapLayout.map,x,y,bed))
        {
            DrawMetatile(METATILE_LAYER_TYPE_COVERED,bed,offset);
            return;
        }
    }
    u16 metatileId = MapGridGetMetatileIdAt(x, y);
    // Generation45 uses authored Emerald brow/threshold words on an
    // actual qualified cave and its verified solid front only. Match
    // physical material and leave the walk-in approach entirely alone.
    if (surface && AtlasWorld_Generation()>=45
        && (metatileId==ATLAS_CAVE_MOUTH || AtlasTiles_IsCliff(metatileId)))
    {
        struct AtlasCaveFacade45 frame;
        struct AtlasCaveFacadeArt45 art;
        if (AtlasStream_CaveFacade45(gBackupMapLayout.map,x,y,&frame)
            && AtlasCaveFacade45_Select(&frame,&art))
        {
            u16 words[8];
            AtlasCaveFacade45_Words(&art,gTileset_General.metatiles,
                gAtlasPrimaryMetatiles,gAtlasNatureMetatiles,words);
            DrawMetatile(METATILE_LAYER_TYPE_COVERED,words,offset);
            return;
        }
    }
    // Restore the actual cliff face beneath the portal aperture. The
    // transparent shadow occupies only the existing blocking mouth cell;
    // native terrain ID, collision, anchor and interaction remain intact.
    u16 caveCliff;
    if (surface && metatileId == ATLAS_CAVE_MOUTH
        && AtlasStream_CaveArt(gBackupMapLayout.map,x,y,&caveCliff))
    {
        const u16 *cliff = caveCliff < 512 ? gAtlasPrimaryMetatiles + caveCliff*8
            : gAtlasNatureMetatiles + (caveCliff-512)*8;
        DrawMetatile(METATILE_LAYER_TYPE_COVERED,cliff,offset);
        // The continuous wall's upper rim keeps its native lip above the
        // rounded aperture. Historical generation 38 keeps its cap join.
        const u16 *frame=AtlasWorld_Generation()>=39 ? gAtlasCaveWallRimWords
            : AtlasWorld_Generation()>=38 ? gAtlasCaveFrameWords : gAtlasCaveMouthWords;
        for (unsigned q = 0; q < 4; q++)
            gOverworldTilemapBuffer_Bg1[offset + (q & 1) + (q >> 1)*32] = frame[q];
        return;
    }
    // Generation 38's optional boulder cap is historical. Generation 39
    // entrances occupy a continuous existing cliff face and must never
    // display a freestanding stone above their doorway.
    if (surface && AtlasWorld_Generation()==38 && metatileId==ATLAS_SOLID_ROCK_BOULDER
        && AtlasStream_CaveCapArt(gBackupMapLayout.map,x,y))
    {
        DrawMetatile(METATILE_LAYER_TYPE_COVERED,gAtlasPrimaryMetatiles+ATLAS_ROCK_FLOOR_FIRST*8,offset);
        for (unsigned q=0;q<4;q++)
            gOverworldTilemapBuffer_Bg1[offset+(q&1)+(q>>1)*32]=gAtlasCaveCapWords[q];
        return;
    }
    if (surface && AtlasWorld_Generation()>=42)
    {
        u16 native;
        u8 material;
        if (AtlasLandscapeCliff_Art(gBackupMapLayout.map,x,y,metatileId,&native,&material))
        {
            const u16 *words=gTileset_General.metatiles+native*8;
            if (material==2 || material==3)
            {
                // Native transparent rock edge over its *actual* lower
                // material floor; the solid Atlas map entry is unchanged.
                const u16 *floor=material==2
                    ? gAtlasPrimaryMetatiles+ATLAS_ROCK_FLOOR_FIRST*8
                    : gAtlasNatureMetatiles+(ATLAS_NATURE_SNOW_FIRST-512)*8;
                u16 composed[8];
                for (unsigned q=0;q<4;q++)
                { composed[q]=floor[q]; composed[q+4]=words[q+4]; }
                DrawMetatile(METATILE_LAYER_TYPE_COVERED,composed,offset);
            }
            else
                DrawMetatile(METATILE_LAYER_TYPE_COVERED,words,offset);
            return;
        }
    }
    if (surface)
    {
        const u16 *cliff=HydraulicCliffArt(gBackupMapLayout.map,x,y,metatileId);
        if (cliff)
        {
            DrawMetatile(METATILE_LAYER_TYPE_COVERED,cliff,offset);
            return;
        }
    }
    // Ordinary mountain ownership is sampled by its actual profile.
    // Give genuine multi-cell cliffs the stock native crest/body/foot
    // and side returns, after all protected cave/hydraulic art.
    if(surface && AtlasWorld_Generation()>=48 && AtlasTiles_IsCliff(metatileId))
    {
        struct AtlasMountainArt48 art;
        if(AtlasStream_MountainArt48(gBackupMapLayout.map,x,y,metatileId,&art))
        {
            u16 words[8];
            if(AtlasWorld_Generation()>=49)
                AtlasMountainArt49_CliffWords(&art,gTileset_General.metatiles,
                    gAtlasPrimaryMetatiles,gAtlasNatureMetatiles,words);
            else
                AtlasMountainArt48_Words(&art,gTileset_General.metatiles,
                    gAtlasPrimaryMetatiles,gAtlasNatureMetatiles,words);
            AtlasLandformPolish54_Apply(gBackupMapLayout.map,x,y,&art,
                gTileset_General.metatiles,gAtlasPrimaryMetatiles,gAtlasNatureMetatiles,words);
            DrawMetatile(METATILE_LAYER_TYPE_COVERED,words,offset);
            return;
        }
    }
    // Small Route119-style falls match the stock lip/face/shadowed
    // receiving row using only resident General words. The packed Atlas
    // physical entry, behavior, depth and collision remain authoritative.
    if (surface && AtlasWorld_Generation()>=41)
    {
        struct AtlasOutletArt outlet;
        if (AtlasRouteFall_Outlet(gBackupMapLayout.map,x,y,metatileId,&outlet))
        {
            const u16 *native=gTileset_General.metatiles+outlet.native*8;
            if (outlet.keepBank)
            {
                u16 blend[8];
                const u16 *bank=gAtlasNatureMetatiles+(metatileId-ATLAS_NATURE_WATER_FIRST)*8;
                for (unsigned q=0;q<4;q++)
                { blend[q]=native[q]; blend[q+4]=bank[q+4]; }
                if (outlet.feather)
                    AtlasSurfaceDepth_Words(ATLAS_SURFACE_DEPTH_OPEN,outlet.feather,gAtlasSurfaceDepthFirst,blend);
                DrawMetatile(METATILE_LAYER_TYPE_COVERED,blend,offset);
            }
            else DrawMetatile(METATILE_LAYER_TYPE_COVERED,native,offset);
            u16 plant[4];
            if (metatileId==ATLAS_LILY_WATER && AtlasStream_Lily(gBackupMapLayout.map,x,y,plant))
                for (unsigned q=0;q<4;q++)
                    gOverworldTilemapBuffer_Bg2[offset+(q&1)+(q>>1)*32]=plant[q];
            return;
        }
        // A stale or rejected gen43 bank must not fall back to a
        // rectangular bank before its diagonal neighbors are ready.
        u16 native=AtlasRouteFall_Select(gBackupMapLayout.map,x,y,metatileId,AtlasWorld_Generation()<43);
        if (native!=ATLAS_ROUTE_FALL_ART_NONE)
        {
            DrawMetatile(METATILE_LAYER_TYPE_COVERED,gTileset_General.metatiles+native*8,offset);
            return;
        }
    }
    // Compose every actual fall/rapid with its own animated water and the
    // selected native bank foreground, including unsupported old masks.
    // This must precede ordinary-water overlays: an ordinary bank ID
    // does not make this hydraulic cell swimmable or diveable.
    if (surface && AtlasCascade_Candidate(metatileId))
    {
        u16 flow[NUM_TILES_PER_METATILE];
        if (AtlasCascade_Read(gBackupMapLayout.map,x,y,metatileId,flow))
        {
            DrawMetatile(MapGridGetMetatileLayerTypeAt(x,y),flow,offset);
            return;
        }
    }
    // Camera-only depth bands, using the same ready surface as swimming
    // and diving. The original bank and foreground words remain intact.
    u16 depthWords[4];
    bool8 depth = surface && AtlasSwim_Water(metatileId)
        && AtlasStream_SurfaceWater(gBackupMapLayout.map,x,y,depthWords);
    bool8 warm = surface && AtlasStream_WarmFoliage(gBackupMapLayout.map, x, y, metatileId);
    u16 overlay[4];
    bool8 pine = surface && AtlasStream_Pine(gBackupMapLayout.map, x, y, metatileId, overlay);
    bool8 decorated = surface && !pine && AtlasStream_GroundOverlay(gBackupMapLayout.map, x, y, metatileId, overlay);
    bool8 waterPlant = surface && ((metatileId == ATLAS_LILY_WATER && AtlasStream_Lily(gBackupMapLayout.map, x, y, overlay))
        || (metatileId == ATLAS_REEF_WATER && AtlasStream_Reef(gBackupMapLayout.map, x, y, overlay)));
    const u16 *metatiles;

    if (metatileId > NUM_METATILES_TOTAL)
        metatileId = 0;
    if (metatileId < GetNumMetatilesInPrimary(mapLayout))
    {
        metatiles = mapLayout->primaryTileset->metatiles;
    }
    else
    {
        metatiles = mapLayout->secondaryTileset->metatiles;
        metatileId -= GetNumMetatilesInPrimary(mapLayout);
    }
    metatiles += metatileId * NUM_TILES_PER_METATILE;
    // Mixed material banks use the native shape of the dry cells that
    // actually touch each quarter; the physical entry still owns collision.
    u16 shore[NUM_TILES_PER_METATILE];
    if(surface && AtlasShoreArt50_Read(gBackupMapLayout.map,x,y,
        MapGridGetMetatileIdAt(x,y),metatiles,gTileset_General.metatiles,shore))
        metatiles=shore;
    // Open high plateau gets the bright native rock top only underneath
    // the normal material/grade/foliage composition. Preserve every
    // actual signed slope/decoration selected by GroundOverlay.
    u16 crown[NUM_TILES_PER_METATILE];
    if(surface && AtlasWorld_Generation()>=48)
    {
        u16 id=MapGridGetMetatileIdAt(x,y);
        struct AtlasMountainArt48 art;
        bool8 modern=AtlasWorld_Generation()>=49;
        if((modern?AtlasMountainArt49_CrownId(id):AtlasMountainArt48_CrownId(id))
           && AtlasStream_MountainCrown48(gBackupMapLayout.map,x,y,id,&art))
        {
            if(modern)
            {
                if(AtlasMountainArt49_GroundWords(&art,id,metatiles,gTileset_General.metatiles,
                    gAtlasPrimaryMetatiles,gAtlasNatureMetatiles,crown))
                    metatiles=crown;
            }
            else
            {
                AtlasMountainArt48_Words(&art,gTileset_General.metatiles,
                    gAtlasPrimaryMetatiles,gAtlasNatureMetatiles,crown);
                metatiles=crown;
            }
        }
    }
    u16 shaded[NUM_TILES_PER_METATILE];
    if (depth || warm || decorated || pine)
    {
        for (unsigned i = 0; i < NUM_TILES_PER_METATILE; i++)
        {
            u16 word = i >= 4 && (pine || (decorated && overlay[i - 4])) ? overlay[i - 4] : metatiles[i];
            if (depth && i < 4)
                word = depthWords[i];
            shaded[i] = warm ? AtlasFoliage_WarmWord(word) : word;
        }
        metatiles = shaded;
    }
    DrawMetatile(MapGridGetMetatileLayerTypeAt(x, y), metatiles, offset);
    if (waterPlant)
        for (unsigned q = 0; q < 4; q++)
            gOverworldTilemapBuffer_Bg2[offset + (q & 1) + (q >> 1) * 32] = overlay[q];
    // A successful depth overlay already excluded fords on this same
    // coherent ready cell; do not run the expensive ford search twice.
    else if (surface && !depth && AtlasStream_Ford(gBackupMapLayout.map, x, y, overlay))
        for (unsigned q = 0; q < 4; q++)
            gOverworldTilemapBuffer_Bg1[offset + (q & 1) + (q >> 1) * 32] = overlay[q];
}

static void DrawMetatile(s32 metatileLayerType, const u16 *tiles, u16 offset)
{
    switch (metatileLayerType)
    {
    case METATILE_LAYER_TYPE_SPLIT:
        // Draw metatile's bottom layer to the bottom background layer.
        gOverworldTilemapBuffer_Bg3[offset] = tiles[0];
        gOverworldTilemapBuffer_Bg3[offset + 1] = tiles[1];
        gOverworldTilemapBuffer_Bg3[offset + 0x20] = tiles[2];
        gOverworldTilemapBuffer_Bg3[offset + 0x21] = tiles[3];

        // Draw transparent tiles to the middle background layer.
        gOverworldTilemapBuffer_Bg2[offset] = 0;
        gOverworldTilemapBuffer_Bg2[offset + 1] = 0;
        gOverworldTilemapBuffer_Bg2[offset + 0x20] = 0;
        gOverworldTilemapBuffer_Bg2[offset + 0x21] = 0;

        // Draw metatile's top layer to the top background layer.
        gOverworldTilemapBuffer_Bg1[offset] = tiles[4];
        gOverworldTilemapBuffer_Bg1[offset + 1] = tiles[5];
        gOverworldTilemapBuffer_Bg1[offset + 0x20] = tiles[6];
        gOverworldTilemapBuffer_Bg1[offset + 0x21] = tiles[7];
        break;
    case METATILE_LAYER_TYPE_COVERED:
        // Draw metatile's bottom layer to the bottom background layer.
        gOverworldTilemapBuffer_Bg3[offset] = tiles[0];
        gOverworldTilemapBuffer_Bg3[offset + 1] = tiles[1];
        gOverworldTilemapBuffer_Bg3[offset + 0x20] = tiles[2];
        gOverworldTilemapBuffer_Bg3[offset + 0x21] = tiles[3];

        // Draw metatile's top layer to the middle background layer.
        gOverworldTilemapBuffer_Bg2[offset] = tiles[4];
        gOverworldTilemapBuffer_Bg2[offset + 1] = tiles[5];
        gOverworldTilemapBuffer_Bg2[offset + 0x20] = tiles[6];
        gOverworldTilemapBuffer_Bg2[offset + 0x21] = tiles[7];

        // Draw transparent tiles to the top background layer.
        gOverworldTilemapBuffer_Bg1[offset] = 0;
        gOverworldTilemapBuffer_Bg1[offset + 1] = 0;
        gOverworldTilemapBuffer_Bg1[offset + 0x20] = 0;
        gOverworldTilemapBuffer_Bg1[offset + 0x21] = 0;
        break;
    case METATILE_LAYER_TYPE_NORMAL:
        // Draw garbage to the bottom background layer.
        gOverworldTilemapBuffer_Bg3[offset] = 0x3014;
        gOverworldTilemapBuffer_Bg3[offset + 1] = 0x3014;
        gOverworldTilemapBuffer_Bg3[offset + 0x20] = 0x3014;
        gOverworldTilemapBuffer_Bg3[offset + 0x21] = 0x3014;

        // Draw metatile's bottom layer to the middle background layer.
        gOverworldTilemapBuffer_Bg2[offset] = tiles[0];
        gOverworldTilemapBuffer_Bg2[offset + 1] = tiles[1];
        gOverworldTilemapBuffer_Bg2[offset + 0x20] = tiles[2];
        gOverworldTilemapBuffer_Bg2[offset + 0x21] = tiles[3];

        // Draw metatile's top layer to the top background layer, which covers object event sprites.
        gOverworldTilemapBuffer_Bg1[offset] = tiles[4];
        gOverworldTilemapBuffer_Bg1[offset + 1] = tiles[5];
        gOverworldTilemapBuffer_Bg1[offset + 0x20] = tiles[6];
        gOverworldTilemapBuffer_Bg1[offset + 0x21] = tiles[7];
        break;
    }
    ScheduleBgCopyTilemapToVram(1);
    ScheduleBgCopyTilemapToVram(2);
    ScheduleBgCopyTilemapToVram(3);
}

static s32 MapPosToBgTilemapOffset(struct FieldCameraOffset *cameraOffset, s32 x, s32 y)
{
    x -= gSaveBlock1Ptr->pos.x;
    x *= 2;
    if (x >= 32 || x < 0)
        return -1;
    x = x + cameraOffset->xTileOffset;
    if (x >= 32)
        x -= 32;

    y = (y - gSaveBlock1Ptr->pos.y) * 2;
    if (y >= 32 || y < 0)
        return -1;
    y = y + cameraOffset->yTileOffset;
    if (y >= 32)
        y -= 32;

    return y * 32 + x;
}

static void CameraUpdateCallback(struct CameraObject *fieldCamera)
{
    if (fieldCamera->spriteId != 0)
    {
        fieldCamera->movementSpeedX = gSprites[fieldCamera->spriteId].sCamera_MoveX;
        fieldCamera->movementSpeedY = gSprites[fieldCamera->spriteId].sCamera_MoveY;
    }
}

void ResetCameraUpdateInfo(void)
{
    gFieldCamera.movementSpeedX = 0;
    gFieldCamera.movementSpeedY = 0;
    gFieldCamera.x = 0;
    gFieldCamera.y = 0;
    gFieldCamera.spriteId = 0;
    gFieldCamera.callback = NULL;
}

u32 InitCameraUpdateCallback(u8 trackedSpriteId)
{
    if (gFieldCamera.spriteId != 0)
        DestroySprite(&gSprites[gFieldCamera.spriteId]);
    gFieldCamera.spriteId = AddCameraObject(trackedSpriteId);
    gFieldCamera.callback = CameraUpdateCallback;
    return 0;
}

void CameraUpdateNoObjectRefresh(void)
{
    int deltaX;
    int deltaY;
    int curMovementOffsetY;
    int curMovementOffsetX;
    int movementSpeedX;
    int movementSpeedY;

    if (gFieldCamera.callback != NULL)
        gFieldCamera.callback(&gFieldCamera);
    movementSpeedX = gFieldCamera.movementSpeedX;
    movementSpeedY = gFieldCamera.movementSpeedY;
    deltaX = 0;
    deltaY = 0;
    curMovementOffsetX = gFieldCamera.x;
    curMovementOffsetY = gFieldCamera.y;


    if (curMovementOffsetX == 0 && movementSpeedX != 0)
    {
        if (movementSpeedX > 0)
            deltaX = 1;
        else
            deltaX = -1;
    }
    if (curMovementOffsetY == 0 && movementSpeedY != 0)
    {
        if (movementSpeedY > 0)
            deltaY = 1;
        else
            deltaY = -1;
    }
    if (curMovementOffsetX != 0 && curMovementOffsetX == -movementSpeedX)
    {
        if (movementSpeedX > 0)
            deltaX = 1;
        else
            deltaX = -1;
    }
    if (curMovementOffsetY != 0 && curMovementOffsetY == -movementSpeedY)
    {
        if (movementSpeedY > 0)
            deltaX = 1;
        else
            deltaX = -1;
    }

    gFieldCamera.x += movementSpeedX;
    gFieldCamera.x %= 16;
    gFieldCamera.y += movementSpeedY;
    gFieldCamera.y %= 16;

    if (deltaX != 0 || deltaY != 0)
    {
        CameraMove(deltaX, deltaY);
        AddCameraTileOffset(&sFieldCameraOffset, deltaX * 2, deltaY * 2);
        RedrawMapSlicesForCameraUpdate(&sFieldCameraOffset, deltaX * 2, deltaY * 2);
    }

    AddCameraPixelOffset(&sFieldCameraOffset, movementSpeedX, movementSpeedY);
}

void CameraUpdate(void)
{
    int deltaX;
    int deltaY;
    int curMovementOffsetY;
    int curMovementOffsetX;
    int movementSpeedX;
    int movementSpeedY;

    if (gFieldCamera.callback != NULL)
        gFieldCamera.callback(&gFieldCamera);
    movementSpeedX = gFieldCamera.movementSpeedX;
    movementSpeedY = gFieldCamera.movementSpeedY;
    deltaX = 0;
    deltaY = 0;
    curMovementOffsetX = gFieldCamera.x;
    curMovementOffsetY = gFieldCamera.y;


    if (curMovementOffsetX == 0 && movementSpeedX != 0)
    {
        if (movementSpeedX > 0)
            deltaX = 1;
        else
            deltaX = -1;
    }
    if (curMovementOffsetY == 0 && movementSpeedY != 0)
    {
        if (movementSpeedY > 0)
            deltaY = 1;
        else
            deltaY = -1;
    }
    if (curMovementOffsetX != 0 && curMovementOffsetX == -movementSpeedX)
    {
        if (movementSpeedX > 0)
            deltaX = 1;
        else
            deltaX = -1;
    }
    if (curMovementOffsetY != 0 && curMovementOffsetY == -movementSpeedY)
    {
        if (movementSpeedY > 0)
            deltaX = 1;
        else
            deltaX = -1;
    }

    gFieldCamera.x += movementSpeedX;
    gFieldCamera.x %= 16;
    gFieldCamera.y += movementSpeedY;
    gFieldCamera.y %= 16;

    if (deltaX != 0 || deltaY != 0)
    {
        CameraMove(deltaX, deltaY);
        UpdateObjectEventsForCameraUpdate(deltaX, deltaY);
        RotatingGatePuzzleCameraUpdate(deltaX, deltaY);
        SetBerryTreesSeen();
        AddCameraTileOffset(&sFieldCameraOffset, deltaX * 2, deltaY * 2);
        RedrawMapSlicesForCameraUpdate(&sFieldCameraOffset, deltaX * 2, deltaY * 2);
        TryDespawnOWEsCrossingMapConnection();
    }

    AddCameraPixelOffset(&sFieldCameraOffset, movementSpeedX, movementSpeedY);
    gTotalCameraPixelOffsetX -= movementSpeedX;
    gTotalCameraPixelOffsetY -= movementSpeedY;
}

void SetCameraPanningCallback(void (*callback)(void))
{
    sFieldCameraPanningCallback = callback;
}

void SetCameraPanning(s16 horizontal, s16 vertical)
{
    sHorizontalCameraPan = horizontal;
    sVerticalCameraPan = vertical + 32;
}

void InstallCameraPanAheadCallback(void)
{
    sFieldCameraPanningCallback = CameraPanningCB_PanAhead;
    sBikeCameraPanFlag = FALSE;
    sHorizontalCameraPan = 0;
    sVerticalCameraPan = 32;
}

void UpdateCameraPanning(void)
{
    if (sFieldCameraPanningCallback != NULL)
        sFieldCameraPanningCallback();
    //Update sprite offset of overworld objects
    gSpriteCoordOffsetX = gTotalCameraPixelOffsetX - sHorizontalCameraPan;
    gSpriteCoordOffsetY = gTotalCameraPixelOffsetY - sVerticalCameraPan - 8;
}

static void CameraPanningCB_PanAhead(void)
{
    InstallCameraPanAheadCallback();
    //  Old code kept for archival purposes
    //  The else condition could never run since gUnusedBikeCameraAheadPanback was never set to TRUE
    //  So the behavior should not change
    /*
    u8 var;

    if (gUnusedBikeCameraAheadPanback == FALSE)
    {
        InstallCameraPanAheadCallback();
    }
    else
    {
        // this code is never reached
        if (gPlayerAvatar.tileTransitionState == T_TILE_TRANSITION)
        {
            sBikeCameraPanFlag ^= 1;
            if (sBikeCameraPanFlag == FALSE)
                return;
        }
        else
        {
            sBikeCameraPanFlag = FALSE;
        }

        var = GetPlayerMovementDirection();
        if (var == 2)
        {
            if (sVerticalCameraPan > -8)
                sVerticalCameraPan -= 2;
        }
        else if (var == 1)
        {
            if (sVerticalCameraPan < 72)
                sVerticalCameraPan += 2;
        }
        else if (sVerticalCameraPan < 32)
        {
            sVerticalCameraPan += 2;
        }
        else if (sVerticalCameraPan > 32)
        {
            sVerticalCameraPan -= 2;
        }
    }
    */
}
