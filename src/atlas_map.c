#include "global.h"
#include "atlas_world.h"
#include "atlas_geo.h"
#include "atlas_crossing.h"
#include "atlas_plan.h"
#include "atlas_state.h"
#include "atlas_map_nav.h"
#include "atlas_map_pin_menu.h"
#include "atlas_cave.h"
#include "atlas_swim.h"
#include "atlas_tile_rules.h"
#include "atlas_place.h"
#include "atlas_weather.h"
#include "atlas_region.h"
#include "atlas_volcano.h"
#include "atlas_mesa.h"
#include "atlas_karst.h"
#include "bg.h"
#include "gpu_regs.h"
#include "main.h"
#include "menu.h"
#include "overworld.h"
#include "palette.h"
#include "sprite.h"
#include "string_util.h"
#include "text.h"
#include "window.h"
#include "constants/rgb.h"
#include "constants/characters.h"

#define WIDTH 56
#define HEIGHT 25
#define TOP 28
enum {LAYER_TERRAIN,LAYER_ELEVATION,LAYER_TEMPERATURE,LAYER_HUMIDITY,LAYER_MOISTURE,LAYER_BASINS,LAYER_WEATHER,LAYER_REGIONS,LAYER_LOCAL_RELIEF,LAYER_COUNT};
static const u32 sScales[] = {1, 4, 20, 100, 1000, 10000, 100000, (2*ATLAS_WORLD_HALF_HEIGHT)/HEIGHT};
static const struct BgTemplate sBg[] = {{.bg=0, .charBaseIndex=0, .mapBaseIndex=31, .screenSize=0, .paletteMode=0, .priority=0, .baseTile=0}};
static const struct WindowTemplate sWindows[] = {{.bg=0,.tilemapLeft=1,.tilemapTop=0,.width=28,.height=20,.paletteNum=15,.baseBlock=1},DUMMY_WIN_TEMPLATE};
static const u16 sPalette[16] = {RGB_BLACK, RGB_WHITE, RGB(10,20,30), RGB(4,20,6), RGB(24,21,8), RGB(22,27,29), RGB(15,14,12), RGB(8,25,16), RGB(31,10,8), RGB(4,8,22), RGB(30,28,15), RGB(30,17,5), RGB(23,4,4), RGB(4,22,25), RGB(21,9,24), RGB(24,24,24)};
static const u8 sColors[] = {0,1,0};
/* The diagnostic palette stays byte-for-byte separate from the cartographic
 * one. Never let a skin change alter the admin layer's test colors. */
static const u16 sPlayerPalette[16] = {RGB_BLACK, RGB_WHITE, RGB(7,18,24), RGB(13,20,8), RGB(24,21,10), RGB(23,26,28), RGB(17,16,13), RGB(6,14,7), RGB(31,18,3), RGB(2,4,6), RGB(30,27,13), RGB(14,15,13), RGB(9,12,14), RGB(7,11,19), RGB(12,17,17), RGB(21,23,21)};
static const u8 *const sMapLayerNames[] = {COMPOUND_STRING("SURFACE"),COMPOUND_STRING("UNDERWATER"),COMPOUND_STRING("CAVE")};
static const u8 *const sZoomNames[] = {COMPOUND_STRING("LOCAL"),COMPOUND_STRING("LOCAL"),COMPOUND_STRING("REGION"),COMPOUND_STRING("REGION"),COMPOUND_STRING("REGION"),COMPOUND_STRING("CONTINENT"),COMPOUND_STRING("CONTINENT"),COMPOUND_STRING("WORLD")};
static const u8 sApprox[] = _("Archived area - detail unknown");
static const u8 sCaveName[] = _("Discovered cave");
static const u8 sLadderApproach[] = _("Ladder approach");
static const u8 sPinFull[] = _("Pin slots full (4)");
static const u8 sPinAmbiguous[] = _("Zoom in to choose pin");
static const u8 sPinRemoved[] = _("Pin removed");
static const u8 sGuideCleared[] = _("Destination cleared");
static const u8 sNoPin[] = _("No pin under cursor");
static const u8 sPinRemembered[] = _("Pin remembered - guide unchanged");
static const u8 sPinAlready[] = _("Already pinned");
static const u8 *const sPinActions[] = {
    [ATLAS_MAP_PIN_GUIDE] = COMPOUND_STRING("Set / guide pin"),
    [ATLAS_MAP_PIN_REMEMBER] = COMPOUND_STRING("Remember pin only"),
    [ATLAS_MAP_PIN_REMOVE] = COMPOUND_STRING("Remove pin"),
    [ATLAS_MAP_PIN_CLEAR] = COMPOUND_STRING("Clear destination"),
    [ATLAS_MAP_PIN_CANCEL] = COMPOUND_STRING("Cancel")
};
_Static_assert(ARRAY_COUNT(sPinActions) == ATLAS_MAP_PIN_ACTION_COUNT, "Pin menu action count");
static const u8 *const sBearingNames[] = {COMPOUND_STRING("N"),COMPOUND_STRING("NE"),COMPOUND_STRING("E"),COMPOUND_STRING("SE"),COMPOUND_STRING("S"),COMPOUND_STRING("SW"),COMPOUND_STRING("W"),COMPOUND_STRING("NW"),COMPOUND_STRING("Here"),COMPOUND_STRING("-")};
static const u8 *const sAtlasMapLayers[] = {COMPOUND_STRING("ATLAS - TERRAIN"),COMPOUND_STRING("ATLAS - ELEVATION"),COMPOUND_STRING("ATLAS - TEMPERATURE"),COMPOUND_STRING("ATLAS - HUMIDITY"),COMPOUND_STRING("ATLAS - SOIL MOISTURE"),COMPOUND_STRING("ATLAS - DRAINAGE BASINS"),COMPOUND_STRING("ATLAS - WEATHER FRONTS"),COMPOUND_STRING("ATLAS - REGIONAL RELIEF"),COMPOUND_STRING("ATLAS - LOCAL RELIEF")};
static const u8 sHelp[] = _("L/R zoom A pin SEL layer START home");
static const u8 sPinHelp[] = _("Up/Down select  A choose  B cancel");
static const u8 sAdminHelp[] = _("L/R zoom  START layer  L+SEL exit");
static const u8 sUnknown[] = _("Unexplored");
static const u8 *const sLegends[] = {COMPOUND_STRING(""),COMPOUND_STRING("Deep: blue  Low: green  High: gray"),COMPOUND_STRING("Cold: blue   Hot: red"),COMPOUND_STRING("Dry: sand   Humid: blue"),COMPOUND_STRING("Dry: sand   Wet: blue"),COMPOUND_STRING("Colors separate drainage catchments"),COMPOUND_STRING("Dry front: sand   Wet front: blue"),COMPOUND_STRING("Plateau: gold Valley: green Ridge: pink"),COMPOUND_STRING("Raised: gold Pits: pink Cliffs: gray")};

static const u8 sClear[] = _("Clear");
static const u8 sRain[] = _("Rain");
static const u8 sSnow[] = _("Snow");
static const u8 sFog[] = _("Fog");
static const u8 *const sWeather[] = {sClear, sRain, sSnow, sFog};
static s32 sAtlasMapCursorX, sAtlasMapCursorY;
static u8 sAtlasMapZoom, sAtlasMapRow, sChunk, sAtlasMapLayer, sAtlasMapColumn;
static u16 sTile;
static u16 sAtlasMapRiver;
static bool8 sAdminView;
/* Player map passes are resumable: silhouette, history, exact, done. */
enum {MAP_OUTLINE, MAP_HISTORY, MAP_EXACT, MAP_DONE};
static u8 sMapPass, sDiscoveryLayer, sCaveRecord, sWorldZoom, sRetainedRecord;
static bool8 sHistoryReady;
static u16 sOutlineIndex, sHistoryIndex;
static s32 sCaveX, sCaveY, sWorldX, sWorldY;
static bool8 sPinPanel, sCaveOverview, sOutlinePrev;
static u8 sOutlineLand[(WIDTH*2+7)/8];
static u8 sPinAction;
static const u8 *sActionMsg;
EWRAM_DATA bool8 gAtlasMapActive = FALSE;
static u8 sPainted[(WIDTH * HEIGHT + 7) / 8];

static void VBlank(void) { LoadOam(); ProcessSpriteCopyRequests(); TransferPlttBuffer(); }
static s32 Wrap(s32 x) { x %= ATLAS_WORLD_WIDTH; return x < 0 ? x + ATLAS_WORLD_WIDTH : x; }
static bool8 LocalCave(void) { return !sAdminView && sDiscoveryLayer==ATLAS_DISCOVERY_CAVE && !sCaveOverview; }
static bool8 PlayerOverview(void)
{
    return !sAdminView && !LocalCave() && sAtlasMapZoom >= 5;
}
static bool8 MacroSummary(void)
{
    if (PlayerOverview()) return TRUE;
    /* At 100 tiles/pixel the 3 km outlet and its width are resolvable. */
    return sAdminView && sScales[sAtlasMapZoom]>=100
        && !(AtlasWorld_Generation()>=15 && sScales[sAtlasMapZoom]==100);
}
static bool8 RiverStroke(s32 x,s32 y)
{
    return sAdminView && ((AtlasWorld_Generation()>=15 && sScales[sAtlasMapZoom]==100)
        || (AtlasWorld_Generation()>=18 && (sScales[sAtlasMapZoom]==4 || sScales[sAtlasMapZoom]==20)))
        && AtlasWater_RiverNear(x,y,(sScales[sAtlasMapZoom]*71+99)/100);
}
static struct AtlasCell Sample(s32 x, s32 y)
{
    struct AtlasCell cell={0};
    if (MacroSummary())
    {
        struct AtlasPlanSample plan;
        struct AtlasHabitat habitat;
        // A continental pixel summarizes macro notes, not a remote metre of
        // detailed riverbank geometry. Player calls occur only for known exact tiles.
        AtlasPlan_SampleDetail(Wrap(x),y,&plan);
        cell.elevation=plan.height;bool8 mesaGround=FALSE,karstGround=FALSE;
        cell.waterform=plan.height<ATLAS_PLAN_SEA?ATLAS_SEA:plan.lake?ATLAS_LAKE:ATLAS_DRY;
        if(cell.waterform==ATLAS_DRY && sScales[sAtlasMapZoom]<=1000)
        {
            struct AtlasVolcano volcano;
            struct AtlasKarst karst;karstGround=AtlasKarst_Sample(x,y,&karst);
            struct AtlasMesa mesa;mesaGround=AtlasMesa_Sample(x,y,&mesa) && mesa.uplift>0;
            if(AtlasVolcano_Sample(x,y,&volcano) || mesaGround || karstGround)
            {
                struct AtlasPlanSample ground;
                cell.elevation=AtlasTerrain_GroundHeight(x,y,&ground);
            }
        }
        AtlasHabitat_Sample(y,cell.elevation,plan.rain,plan.humidity,cell.waterform,&habitat);
        cell.temperature=habitat.temperature;cell.humidity=habitat.humidity;cell.moisture=habitat.moisture;
        cell.landform=cell.elevation<128?ATLAS_COAST:cell.elevation>185?ATLAS_MOUNTAIN:cell.elevation>155?ATLAS_HILL:ATLAS_PLAIN;
        if(karstGround){cell.landform=ATLAS_SINKHOLE;cell.valley=255;}
        if(mesaGround){cell.landform=ATLAS_MESA;cell.valley=255;}
        cell.biome=cell.waterform==ATLAS_SEA?ATLAS_OCEAN:cell.waterform!=ATLAS_DRY?ATLAS_WETLAND
            :cell.temperature<45?ATLAS_TUNDRA:cell.temperature<85?ATLAS_TAIGA
            :cell.elevation<132 && cell.moisture>160?ATLAS_WETLAND
            :cell.temperature>160 && cell.moisture<98?ATLAS_DESERT
            :cell.temperature>175 && cell.moisture>155?ATLAS_JUNGLE
            :cell.moisture>132?ATLAS_FOREST:cell.temperature>150 && cell.moisture<125?ATLAS_SAVANNA:ATLAS_GRASSLAND;
    }
    else AtlasTerrain_Sample(Wrap(x), y, &cell);
    return cell;
}
static u8 Color(s32 x, s32 y)
{
    if (sAtlasMapLayer==LAYER_REGIONS)
    {
        static const u8 colors[]={9,4,3,11,6,10,7,14,0};
        return colors[AtlasRegion_At(x,y)];
    }
    struct AtlasCell cell=Sample(x,y);
    if(sAtlasMapLayer==LAYER_LOCAL_RELIEF)
    {
        if(cell.waterform || RiverStroke(x,y))return 2;
        if(MacroSummary() && cell.landform!=ATLAS_MESA && cell.landform!=ATLAS_SINKHOLE)return cell.elevation<155?3:cell.elevation<185?4:cell.elevation<215?11:6;
        u8 surface;
        unsigned tier=(AtlasMountain_Profile(x,y,&cell,&surface)>>4)&7;
        if (surface)
            return surface>=220 ? 14 : surface>=204 ? 6 : surface>=188 ? 11 : surface>=176 ? 4 : 3;
        if(tier==7)return cell.landform==ATLAS_CANYON?6:14;
        if(tier==6)return 6;
        if(tier>=4)return tier>=5?11:4;
        return tier==3?6:tier==2?11:tier==1?4:3;
    }
    if (sAtlasMapLayer==LAYER_TEMPERATURE)
        return cell.temperature<45?5:cell.temperature<85?9:cell.temperature<135?7:cell.temperature<175?4:cell.temperature<210?11:8;
    if (sAtlasMapLayer==LAYER_HUMIDITY || sAtlasMapLayer==LAYER_MOISTURE || sAtlasMapLayer==LAYER_WEATHER)
    {
        u8 value=sAtlasMapLayer==LAYER_HUMIDITY?cell.humidity:sAtlasMapLayer==LAYER_MOISTURE?cell.moisture
            :255-AtlasWeather_Potential(&gSaveBlock3Ptr->atlas,x,y);
        return value<70?4:value<110?10:value<150?3:value<190?7:2;
    }
    if (sAtlasMapLayer==LAYER_ELEVATION)
    {
        if(cell.waterform==ATLAS_SEA && !MacroSummary())
        {
            struct AtlasPlanSample floor;
            cell.elevation=AtlasTerrain_GroundHeight(x,y,&floor);
        }
        return cell.waterform==ATLAS_SEA?(cell.elevation<60?9:cell.elevation<100?2:13)
             :cell.waterform!=ATLAS_DRY?2:cell.elevation<145?3:cell.elevation<170?4:cell.elevation<195?11:6;
    }
    if (sAtlasMapLayer==LAYER_BASINS)
    {
        struct AtlasPlace place;
        if (cell.waterform!=ATLAS_DRY) return cell.waterform==ATLAS_SEA?2:9;
        if (!AtlasPlace_Identify(x,y,&cell,&place) || !place.basin) return 6;
        return 3+place.basin%13;
    }
    if (!sAdminView && sDiscoveryLayer == ATLAS_DISCOVERY_UNDERWATER)
    {
        // Underwater discovery records are independently keyed. Marine
        // shelf/basin shading is an ordinal seabed elevation approximation,
        // not a water-depth meter. Freshwater uses the plain water color.
        if (cell.waterform!=ATLAS_SEA)return 2;
        struct AtlasPlanSample floor;
        u8 elevation = MacroSummary() ? cell.elevation : AtlasTerrain_GroundHeight(x,y,&floor);
        return elevation < 85 ? 13 : elevation < 110 ? 2 : 14;
    }
    if (cell.waterform != ATLAS_DRY) return 2;
    if(RiverStroke(x,y))return 2;
    if (cell.biome == ATLAS_TUNDRA || cell.biome == ATLAS_TAIGA) return 5;
    if(cell.landform==ATLAS_BACKSWAMP)return 7;
    if(cell.landform==ATLAS_LEVEE)return 3;
    if (cell.landform == ATLAS_MOUNTAIN || cell.landform==ATLAS_MESA || (cell.landform==ATLAS_CANYON && cell.valley!=0)
     || (cell.landform==ATLAS_ROCK_COAST && cell.moisture<110)) return 6;
    if (cell.landform==ATLAS_DUNE || cell.landform==ATLAS_DUNE_CREST || cell.biome == ATLAS_DESERT || (cell.landform == ATLAS_COAST && cell.biome != ATLAS_WETLAND)) return 4;
    if (!sAdminView && !PlayerOverview() && (cell.biome == ATLAS_FOREST || cell.biome == ATLAS_JUNGLE)) return 7;
    return cell.biome == ATLAS_WETLAND ? 7 : 3;
}
static bool8 Pixel(u32 px, u32 py, s32 x, s32 y,u8 *warmBudget,u8 *exactBudget)
{
    u32 bit = py * WIDTH + px;
    if (sPainted[bit / 8] & (1 << (bit % 8))) return TRUE;
    if (!*exactBudget)return FALSE;
    if(sAtlasMapLayer!=LAYER_REGIONS && !MacroSummary())
    {
        bool8 ready=FALSE;
        while(*warmBudget)
        {
            (*warmBudget)--;
            if(AtlasWater_Prewarm(x,y)){ready=TRUE;break;}
        }
        if(!ready)return FALSE;
    }
    (*exactBudget)--;
    sPainted[bit / 8] |= 1 << (bit % 8);
    /* PIXEL_FILL evaluates its argument twice. Geography is stateful and
     * expensive, so sample once and reuse the palette index. */
    u8 color=Color(x,y);
    FillWindowPixelRect(0, PIXEL_FILL(color), px*4, TOP+py*4, 4, 4);
    if (!sAdminView && sDiscoveryLayer==ATLAS_DISCOVERY_SURFACE && sAtlasMapZoom==0)
    {
        // Real final metatile class at a known tile only. A tree glyph is
        // derived from the exact tile, never a guessed biome or unseen crown.
        u16 entry=AtlasTerrain_Tile(x,y);
        unsigned placement=AtlasRules_Placement(entry);
        if (placement==ATLAS_CROWN)
            FillWindowPixelRect(0,PIXEL_FILL(7),px*4+1,TOP+py*4+1,2,2);
        else if (placement==ATLAS_WATER_SURFACE)
        {
            u8 waterColor=(entry&1023)==ATLAS_ICE_LAKE || (entry&1023)==ATLAS_ICE_SEA?5:2;
            FillWindowPixelRect(0,PIXEL_FILL(waterColor),px*4,TOP+py*4,4,4);
        }
        else if (placement==ATLAS_REED || placement==ATLAS_ROOT || (entry&1023)==METATILE_General_TallGrass)
            FillWindowPixelRect(0,PIXEL_FILL(7),px*4+1,TOP+py*4+2,2,1);
        else if (placement==ATLAS_PORTAL)
            FillWindowPixelRect(0,PIXEL_FILL(10),px*4+1,TOP+py*4+1,2,2);
        else if (entry&0x0C00)
            FillWindowPixelRect(0,PIXEL_FILL(6),px*4+1,TOP+py*4+1,2,2);
    }
    return TRUE;
}
static s32 RelativeX(s32 x)
{
    s32 dx = x - sAtlasMapCursorX;
    if (LocalCave()) return dx;
    if (dx > ATLAS_WORLD_WIDTH/2) dx -= ATLAS_WORLD_WIDTH;
    if (dx < -ATLAS_WORLD_WIDTH/2) dx += ATLAS_WORLD_WIDTH;
    return dx;
}
static bool8 Project(s32 x, s32 y, s32 *px, s32 *py)
{
    *px = AtlasTerrain_FloorDiv(RelativeX(x), sScales[sAtlasMapZoom]) + WIDTH/2;
    *py = AtlasTerrain_FloorDiv(y-sAtlasMapCursorY, sScales[sAtlasMapZoom]) + HEIGHT/2;
    return *px >= 0 && *px < WIDTH && *py >= 0 && *py < HEIGHT;
}
static void Marker(s32 x, s32 y, u8 color)
{
    s32 px, py;
    if (Project(x,y,&px,&py))
        FillWindowPixelRect(0, PIXEL_FILL(color), px*4+1, TOP+py*4+1, 2, 2);
}
static void CurrentPoint(struct AtlasMapPin *point)
{
    memset(point,0,sizeof(*point));
    if (AtlasWorld_GetCavePosition(&point->caveX,&point->caveY,&point->x,&point->y))
        point->layer=ATLAS_DISCOVERY_CAVE;
    else
    {
        point->layer=AtlasSwim_Submerged()?ATLAS_DISCOVERY_UNDERWATER:ATLAS_DISCOVERY_SURFACE;
        AtlasWorld_GetPosition(&point->x,&point->y);
        point->x=Wrap(point->x);
    }
}
static bool8 SameLayer(const struct AtlasMapPin *point)
{
    if (sAdminView) return point->layer!=ATLAS_DISCOVERY_CAVE;
    return sDiscoveryLayer==point->layer
        && (point->layer!=ATLAS_DISCOVERY_CAVE || (LocalCave() && point->caveX==sCaveX && point->caveY==sCaveY));
}
/* The ladder's occupied approach was seen during real cave exploration.
 * Do not display a fixed coordinate in an archived, other, unknown or
 * coarsely projected cave just because its generator has a ladder. */
static bool8 KnownCaveLadder(const struct AtlasSaveState *state,const struct AtlasMapPin *player)
{
    return LocalCave() && sAtlasMapZoom==0 && player->layer==ATLAS_DISCOVERY_CAVE
        && player->caveX==sCaveX && player->caveY==sCaveY
        && AtlasState_Query(state,ATLAS_DISCOVERY_CAVE,ATLAS_CAVE_ENTRY_X,ATLAS_CAVE_ENTRY_Y,
                            sCaveX,sCaveY)==ATLAS_DISCOVERY_EXACT;
}
static bool8 KnownCaveLadderCursor(const struct AtlasSaveState *state)
{
    if (sAtlasMapCursorX!=ATLAS_CAVE_ENTRY_X || sAtlasMapCursorY!=ATLAS_CAVE_ENTRY_Y)
        return FALSE;
    struct AtlasMapPin player;
    CurrentPoint(&player);
    return KnownCaveLadder(state,&player);
}
static void DrawCaveLadder(const struct AtlasSaveState *state,const struct AtlasMapPin *player)
{
    s32 px,py;
    if (!KnownCaveLadder(state,player) || !Project(ATLAS_CAVE_ENTRY_X,ATLAS_CAVE_ENTRY_Y,&px,&py))
        return;
    // Existing pale palette index and a compact rung/rail shape. Draw
    // before the actual player, remembered pin and selected pin corners;
    // the two outer rail pixels remain distinct when those marks coincide.
    FillWindowPixelRect(0,PIXEL_FILL(5),px*4,TOP+py*4,1,4);
    FillWindowPixelRect(0,PIXEL_FILL(5),px*4+3,TOP+py*4,1,4);
    FillWindowPixelRect(0,PIXEL_FILL(5),px*4+1,TOP+py*4+1,2,1);
}
static void CursorPoint(struct AtlasMapPin *point)
{
    memset(point,0,sizeof(*point));
    point->layer=sDiscoveryLayer;
    point->x=sAtlasMapCursorX;point->y=sAtlasMapCursorY;
    if (sDiscoveryLayer==ATLAS_DISCOVERY_CAVE)
        point->caveX=sCaveX,point->caveY=sCaveY;
}
static s8 CursorPin(void)
{
    struct AtlasSaveState *state=&gSaveBlock3Ptr->atlas;
    struct AtlasMapPin point;
    CursorPoint(&point);
    s8 slot=AtlasMapNav_Find(state,&point);
    if (slot>=0) return slot;
    /* A pin may be under the center cursor at broad zoom even if its exact
     * coordinate differs. Match only that one projected cell, not remote pins. */
    for (unsigned i=0;i<ATLAS_MAP_PIN_COUNT;i++)
    {
        s32 px,py;
        if (AtlasMapNav_Get(state,i,&point) && SameLayer(&point)
         && Project(point.x,point.y,&px,&py) && px==WIDTH/2 && py==HEIGHT/2)
        {
            if (slot>=0)return -2; // ambiguous projected match
            slot=i;
        }
    }
    return slot;
}
static int CrossingProgress(s32 x, s32 y)
{
    if (sAdminView || sDiscoveryLayer!=ATLAS_DISCOVERY_SURFACE || AtlasWorld_InCave() || AtlasSwim_Submerged() || gAtlasGeoStatus != 1) return -1;
    return AtlasCrossing_Progress(&gAtlasGeoResult, x, y);
}
static void DrawCrossing(int steps)
{
    bool8 vertical = gAtlasGeoResult.type == ATLAS_GEO_SWIM_NS;
    u8 line[40], *end;
    end = StringCopy(line, vertical ? COMPOUND_STRING("North ") : COMPOUND_STRING("West "));
    end = ConvertIntToDecimalStringN(end, gAtlasGeoResult.distance - steps, STR_CONV_MODE_LEFT_ALIGN, 3);
    end = StringCopy(end, vertical ? COMPOUND_STRING("   South ") : COMPOUND_STRING("   East "));
    ConvertIntToDecimalStringN(end, steps, STR_CONV_MODE_LEFT_ALIGN, 3);
    AddTextPrinterParameterized3(0,FONT_SMALL,110,0,sColors,TEXT_SKIP_DRAW,line);
}
static void DrawFooter(void)
{
    const u8 *line=NULL;
    u8 buffer[55];
    struct AtlasSaveState *state=&gSaveBlock3Ptr->atlas;
    FillWindowPixelRect(0,PIXEL_FILL(0),0,128,WIDTH*4,32);
    if (sPinPanel)
    {
        u8 *end=StringCopy(buffer,COMPOUND_STRING("Pin: "));
        StringCopy(end,sPinActions[sPinAction]);
        line=buffer;
    }
    else if (sActionMsg) line=sActionMsg;
    else if (sAdminView && sAtlasMapLayer!=LAYER_TERRAIN) line=sLegends[sAtlasMapLayer];
    else if (!sAdminView)
    {
        struct AtlasMapPin player;
        struct AtlasMapGuide guide;
        CurrentPoint(&player);
        if (AtlasMapNav_Guide(state,&player,&guide))
        {
            if (guide.status==ATLAS_MAP_GUIDE_OTHER_LAYER) line=COMPOUND_STRING("Guide: change layer");
            else if (guide.status==ATLAS_MAP_GUIDE_OTHER_CAVE) line=COMPOUND_STRING("Guide: leave cave first");
            else if (guide.status==ATLAS_MAP_GUIDE_RETURN && guide.bearing==ATLAS_MAP_BEARING_HERE)
                line=COMPOUND_STRING("Ladder: walk up");
            else
            {
                u8 *end=StringCopy(buffer,guide.status==ATLAS_MAP_GUIDE_ENTRANCE?COMPOUND_STRING("Entrance ")
                    :guide.status==ATLAS_MAP_GUIDE_RETURN?COMPOUND_STRING("Exit "):COMPOUND_STRING("Guide "));
                end=StringCopy(end,sBearingNames[guide.bearing]);
                end=StringCopy(end,COMPOUND_STRING(" "));
                end=ConvertIntToDecimalStringN(end,guide.distance,STR_CONV_MODE_LEFT_ALIGN,8);
                StringCopy(end,guide.distance==1?COMPOUND_STRING(" tile"):COMPOUND_STRING(" tiles"));
                line=buffer;
            }
        }
        else line=KnownCaveLadder(state,&player)?COMPOUND_STRING("Gold: you  Cream: pins  Rails: exit")
                                               :COMPOUND_STRING("Gold: you  Cream: pins  Gray: archive");
    }
    else if (!AtlasWorld_InCave())
    {
        struct AtlasCell cell; s32 x,y;
        AtlasWorld_GetPosition(&x,&y); AtlasTerrain_Sample(x,y,&cell);
        line=sWeather[AtlasWeather_Regional(state,x,y)];
    }
    if (!sPinPanel && !sAdminView && line && !sActionMsg
        && gSaveBlock1Ptr->registeredItem == ITEM_NONE && AtlasMapNav_Selected(state) != ATLAS_PIN_NONE)
    {
        // The ordinary map SELECT button still switches discovery layers;
        // the hint explicitly identifies the separate field shortcut.
        u8 *end = line == buffer ? buffer + StringLength(buffer) : StringCopy(buffer,line);
        StringCopy(end,COMPOUND_STRING(" - Field SEL"));
        line=buffer;
    }
    if (line) AddTextPrinterParameterized3(0,FONT_SMALL,0,132,sColors,TEXT_SKIP_DRAW,line);
    AddTextPrinterParameterized3(0,FONT_SMALL,0,144,sColors,TEXT_SKIP_DRAW,sPinPanel?sPinHelp:sAdminView?sAdminHelp:sHelp);
}
static void Draw(void)
{
    struct AtlasCell cell;
    struct AtlasSaveState *state = &gSaveBlock3Ptr->atlas;
    FillWindowPixelBuffer(0, PIXEL_FILL(0));
    LoadPalette(sAdminView?sPalette:sPlayerPalette,BG_PLTT_ID(15),sizeof(sPalette));
    memset(sPainted,0,sizeof(sPainted));
    u8 title[40],*end=title;
    if (!sAdminView)
    {
        end=StringCopy(end,sDiscoveryLayer==ATLAS_DISCOVERY_CAVE && sCaveOverview?COMPOUND_STRING("CAVE ARCHIVE"):sMapLayerNames[sDiscoveryLayer]);
        end=StringCopy(end,COMPOUND_STRING(" - "));
        StringCopy(end,sZoomNames[sAtlasMapZoom]);
    }
    AddTextPrinterParameterized3(0,FONT_SMALL,0,0,sColors,TEXT_SKIP_DRAW,sAdminView?sAtlasMapLayers[sAtlasMapLayer]:title);
    enum AtlasDiscoveryStatus seen=ATLAS_DISCOVERY_UNKNOWN;
    if (!sAdminView && !(sDiscoveryLayer==ATLAS_DISCOVERY_CAVE && sCaveOverview))
        seen=AtlasState_Query(state,sDiscoveryLayer,sAtlasMapCursorX,sAtlasMapCursorY,sCaveX,sCaveY);
    if (!sAdminView && sDiscoveryLayer==ATLAS_DISCOVERY_CAVE)
    {
        AddTextPrinterParameterized3(0,FONT_SMALL,0,12,sColors,TEXT_SKIP_DRAW,
          LocalCave()?(KnownCaveLadderCursor(state)?sLadderApproach:sCaveName)
                     :COMPOUND_STRING("Archive - A opens known cave"));
    }
    else if (!sAdminView && sDiscoveryLayer==ATLAS_DISCOVERY_UNDERWATER && seen==ATLAS_DISCOVERY_EXACT)
        AddTextPrinterParameterized3(0,FONT_SMALL,0,12,sColors,TEXT_SKIP_DRAW,COMPOUND_STRING("Explored water"));
    else if (sAdminView || seen==ATLAS_DISCOVERY_EXACT)
    {
        struct AtlasPlace place;
        char name[ATLAS_PLACE_NAME_BYTES];
        u8 encoded[ATLAS_PLACE_NAME_BYTES];unsigned i;
        cell=Sample(sAtlasMapCursorX,sAtlasMapCursorY);
        // At broad zoom prefer continent/region names over local fragments.
        if (AtlasPlace_Identify(sAtlasMapCursorX,sAtlasMapCursorY,&cell,&place)
         && ((PlayerOverview() && AtlasPlace_Name(&place,0,name))
           || AtlasPlace_Name(&place,1,name) || AtlasPlace_Name(&place,0,name)))
        {
            for (i=0;name[i] && i+1<sizeof(encoded);i++)
                encoded[i]=name[i]>='A' && name[i]<='Z'?CHAR_A+name[i]-'A':name[i]>='a' && name[i]<='z'?CHAR_a+name[i]-'a':CHAR_SPACE;
            encoded[i]=EOS;
            AddTextPrinterParameterized3(0,FONT_SMALL,0,12,sColors,TEXT_SKIP_DRAW,encoded);
        }
    }
    else AddTextPrinterParameterized3(0,FONT_SMALL,0,12,sColors,TEXT_SKIP_DRAW,sUnknown);
    if (!AtlasWorld_InCave())
    {
        s32 x,y;
        AtlasWorld_GetPosition(&x,&y);
        int steps=CrossingProgress(x,y);
        if (steps>=0) DrawCrossing(steps);
    }
    DrawFooter();
    sAtlasMapRow = sAtlasMapColumn = sChunk = sTile = sAtlasMapRiver = 0;
    sOutlineIndex=sHistoryIndex=sRetainedRecord=0;sHistoryReady=FALSE;
    sMapPass=PlayerOverview()?MAP_OUTLINE
        :LocalCave() || (!sAdminView && (seen==ATLAS_DISCOVERY_EXACT
          || !AtlasState_History(state,sDiscoveryLayer,sAtlasMapCursorX,sAtlasMapCursorY)))?MAP_EXACT:MAP_HISTORY;
    memset(sOutlineLand,0,sizeof(sOutlineLand));sOutlinePrev=FALSE;
    CopyWindowToVram(0,COPYWIN_FULL);
}
static void RiverOverlay(void)
{
    unsigned budget=24;
    while (budget-- && sAtlasMapRiver<ATLAS_PLAN_COUNT)
    {
        u16 id=sAtlasMapRiver++,parent=gAtlasPlan[id].parent;
        if (parent>=ATLAS_PLAN_COUNT || parent==id || gAtlasPlan[id].height<ATLAS_PLAN_SEA || (gAtlasPlan[id].runoff<600 && !AtlasWater_IsSmallRiver(id))) continue;
        s32 ax=(s32)((u32)(id%ATLAS_PLAN_WIDTH)*ATLAS_WORLD_WIDTH/ATLAS_PLAN_WIDTH)-sAtlasMapCursorX;
        s32 bx=(s32)((u32)(parent%ATLAS_PLAN_WIDTH)*ATLAS_WORLD_WIDTH/ATLAS_PLAN_WIDTH)-sAtlasMapCursorX;
        if (ax>ATLAS_WORLD_WIDTH/2) ax-=ATLAS_WORLD_WIDTH;
        if (ax< -ATLAS_WORLD_WIDTH/2) ax+=ATLAS_WORLD_WIDTH;
        if (bx>ATLAS_WORLD_WIDTH/2) bx-=ATLAS_WORLD_WIDTH;
        if (bx< -ATLAS_WORLD_WIDTH/2) bx+=ATLAS_WORLD_WIDTH;
        ax=AtlasTerrain_FloorDiv(ax,sScales[sAtlasMapZoom])+WIDTH/2;
        bx=AtlasTerrain_FloorDiv(bx,sScales[sAtlasMapZoom])+WIDTH/2;
        if (ax-bx>WIDTH/2 || bx-ax>WIDTH/2) continue; // split at the displayed longitude seam
        s32 ay=AtlasTerrain_FloorDiv((id/ATLAS_PLAN_WIDTH)*(2*ATLAS_WORLD_HALF_HEIGHT/(ATLAS_PLAN_HEIGHT-1))-ATLAS_WORLD_HALF_HEIGHT-sAtlasMapCursorY,sScales[sAtlasMapZoom])+HEIGHT/2;
        s32 by=AtlasTerrain_FloorDiv((parent/ATLAS_PLAN_WIDTH)*(2*ATLAS_WORLD_HALF_HEIGHT/(ATLAS_PLAN_HEIGHT-1))-ATLAS_WORLD_HALF_HEIGHT-sAtlasMapCursorY,sScales[sAtlasMapZoom])+HEIGHT/2;
        ax=ax*4+2;bx=bx*4+2;ay=ay*4+2;by=by*4+2;
        s32 dx=ax>bx?ax-bx:bx-ax,dy=ay>by?by-ay:ay-by;
        s32 sx=ax<bx?1:-1,sy=ay<by?1:-1,error=dx+dy;
        for (;;)
        {
            if (ax>=0 && ax<WIDTH*4 && ay>=0 && ay<HEIGHT*4)
                FillWindowPixelRect(0,PIXEL_FILL(9),ax,TOP+ay,1,1);
            if (ax==bx && ay==by) break;
            s32 twice=2*error;
            if (twice>=dy) {error+=dy;ax+=sx;}
            if (twice<=dx) {error+=dx;ay+=sy;}
        }
    }
}
/* Coarse shoreline is derived solely from the already resident 96x48
 * world plan. No AtlasTerrain/Sample/river prewarm occurs for unknown cells.
 * Interpolation is approximate and deliberately omits all inland features. */
static bool8 PlanLand(s32 x,s32 y)
{
    if (y < -ATLAS_WORLD_HALF_HEIGHT || y >= ATLAS_WORLD_HALF_HEIGHT) return FALSE;
    u32 a=(u32)Wrap(x)*ATLAS_PLAN_WIDTH;
    u32 b=(u32)(y+ATLAS_WORLD_HALF_HEIGHT)*(ATLAS_PLAN_HEIGHT-1);
    unsigned col=a/ATLAS_WORLD_WIDTH,row=b/(2*ATLAS_WORLD_HALF_HEIGHT);
    unsigned fx=(a%ATLAS_WORLD_WIDTH)/(ATLAS_WORLD_WIDTH/256);
    unsigned fy=(b%(2*ATLAS_WORLD_HALF_HEIGHT))/((2*ATLAS_WORLD_HALF_HEIGHT)/256);
    if (fx>255)fx=255;
    if (fy>255)fy=255;
    unsigned right=(col+1)%ATLAS_PLAN_WIDTH, bottom=row+1<ATLAS_PLAN_HEIGHT?row+1:row;
    unsigned h0=gAtlasPlan[row*ATLAS_PLAN_WIDTH+col].height*(256-fx)+gAtlasPlan[row*ATLAS_PLAN_WIDTH+right].height*fx;
    unsigned h1=gAtlasPlan[bottom*ATLAS_PLAN_WIDTH+col].height*(256-fx)+gAtlasPlan[bottom*ATLAS_PLAN_WIDTH+right].height*fx;
    return h0*(256-fy)+h1*fy>=ATLAS_PLAN_SEA*65536u;
}
static void PaintOutline(void)
{
    unsigned budget=80;
    s32 scale=sScales[sAtlasMapZoom]/2;
    while (budget-- && sOutlineIndex<WIDTH*HEIGHT*4)
    {
        unsigned px=sOutlineIndex%(WIDTH*2),py=sOutlineIndex/(WIDTH*2);
        s32 dx=((s32)px-WIDTH)*scale,x=Wrap(sAtlasMapCursorX+dx),y=sAtlasMapCursorY+((s32)py-HEIGHT)*scale;
        sOutlineIndex++;
        bool8 valid=!(sAtlasMapZoom==ARRAY_COUNT(sScales)-1 && (dx>=ATLAS_WORLD_WIDTH/2 || dx< -ATLAS_WORLD_WIDTH/2))
            && y>= -ATLAS_WORLD_HALF_HEIGHT && y<ATLAS_WORLD_HALF_HEIGHT;
        bool8 land=valid&&PlanLand(x,y);
        u8 mask=1u<<(px%8);
        bool8 above=!!(sOutlineLand[px/8]&mask);
        if (land)sOutlineLand[px/8]|=mask;else sOutlineLand[px/8]&=~mask;
        u8 color=land?0:9;
        if ((px && land!=sOutlinePrev) || (py && land!=above)) color=12;
        sOutlinePrev=land;
        if (valid)FillWindowPixelRect(0,PIXEL_FILL(color),px*2,TOP+py*2,2,2);
    }
    if (sOutlineIndex>=WIDTH*HEIGHT*4) sMapPass=MAP_HISTORY;
}
/* Reuse the exact-pixel bitset as a temporary retained-macro bitset before
 * MAP_EXACT. AtlasState_History alone cannot distinguish a freshly visited
 * cell from one whose fine records have all been demoted. */
_Static_assert(ATLAS_HISTORY_WIDTH*ATLAS_HISTORY_HEIGHT<=WIDTH*HEIGHT,"Retained history scratch");
static unsigned RetainedCell(s32 x,s32 y)
{
    u32 col=(u32)x*ATLAS_HISTORY_WIDTH/ATLAS_WORLD_WIDTH;
    u32 row=(u32)(y+ATLAS_WORLD_HALF_HEIGHT)*ATLAS_HISTORY_HEIGHT/(2u*ATLAS_WORLD_HALF_HEIGHT);
    return row*ATLAS_HISTORY_WIDTH+col;
}
static void MarkRetained(unsigned bit)
{
    sPainted[bit/8]|=1u<<(bit%8);
}
static bool8 Retained(unsigned bit)
{
    return !!(sPainted[bit/8]&(1u<<(bit%8)));
}
static void BuildRetained(const struct AtlasSaveState *state)
{
    unsigned budget=4;
    while (budget-- && sRetainedRecord<state->count)
    {
        struct AtlasDiscoveryChunk chunk;
        if (!AtlasState_GetDiscoveryChunk(state,sRetainedRecord++,&chunk))
        {
            // A malformed record is not proof of erased detail. Suppress the
            // coarse-only indicator instead of asserting unsupported history.
            memset(sPainted,255,sizeof(sPainted));sRetainedRecord=state->count;
            break;
        }
        if (chunk.layer!=sDiscoveryLayer)continue;
        if (chunk.layer==ATLAS_DISCOVERY_CAVE)
        {
            MarkRetained(RetainedCell(chunk.x,chunk.y));continue;
        }
        s32 x=chunk.x*20,y=chunk.y*20;
        unsigned first=RetainedCell(x,y),last=RetainedCell(x+19,y+19);
        if (first==last)
        {
            // A valid fine record has at least one exact tile in this cell.
            MarkRetained(first);continue;
        }
        // A record can straddle macro boundaries. Mark only the cells of
        // actual retained tiles, never all of its bounding rectangle.
        for (unsigned bit=0;bit<400;bit++)
            if (chunk.tiles[bit/8]&(1u<<(bit%8)))
                MarkRetained(RetainedCell(x+bit%20,y+bit/20));
    }
}
static void FinishHistory(void)
{
    memset(sPainted,0,sizeof(sPainted));
    sMapPass=MAP_EXACT;
}
static void PaintHistory(const struct AtlasSaveState *state)
{
    unsigned budget=72;
    if (!sHistoryReady)
    {
        BuildRetained(state);
        if (sRetainedRecord<state->count)return;
        sHistoryReady=TRUE;
        if (AtlasState_History(state,sDiscoveryLayer,sAtlasMapCursorX,sAtlasMapCursorY)
          && !Retained(RetainedCell(sAtlasMapCursorX,sAtlasMapCursorY)))
        {
            // Only an entirely demoted macro cell earns this archive label.
            // Specific unvisited tiles remain black, even inside that cell.
            FillWindowPixelRect(0,PIXEL_FILL(0),0,12,WIDTH*4,16);
            AddTextPrinterParameterized3(0,FONT_SMALL,0,12,sColors,TEXT_SKIP_DRAW,sApprox);
        }
    }
    if (!PlayerOverview())
    {
        // At narrow zoom retain precise black fog. The cursor subtitle is
        // the deliberately coarse archive indicator, not a false tiled fill.
        FinishHistory();return;
    }
    while (budget-- && sHistoryIndex<ATLAS_HISTORY_WIDTH*ATLAS_HISTORY_HEIGHT)
    {
        unsigned bit=sHistoryIndex++,col=bit%ATLAS_HISTORY_WIDTH,row=bit/ATLAS_HISTORY_WIDTH;
        if (Retained(bit)||!AtlasState_HistoryCell(state,sDiscoveryLayer,col,row))continue;
        // One neutral mark at the macro cell center: coarse-only archive,
        // not a claim that the center or whole cell was visited.
        s32 x=(u32)(col*2+1)*ATLAS_WORLD_WIDTH/(2*ATLAS_HISTORY_WIDTH);
        s32 y=(s32)((u32)(row*2+1)*((u32)2*ATLAS_WORLD_HALF_HEIGHT)/(2*ATLAS_HISTORY_HEIGHT))-ATLAS_WORLD_HALF_HEIGHT;
        Marker(x,y,11);
    }
    if (sHistoryIndex>=ATLAS_HISTORY_WIDTH*ATLAS_HISTORY_HEIGHT) FinishHistory();
}
static void PaintExact(struct AtlasSaveState *state,u8 *warmBudget,u8 *exactBudget)
{
    struct AtlasDiscoveryChunk chunk;
    if (sChunk>=state->count) {sMapPass=MAP_DONE;return;}
    if (!AtlasState_GetDiscoveryChunk(state,sChunk,&chunk)) {sMapPass=MAP_DONE;return;}
    if (chunk.layer!=sDiscoveryLayer || (LocalCave() && (chunk.x!=sCaveX || chunk.y!=sCaveY)))
    {
        sChunk++;sTile=0;return;
    }
    if (sCaveOverview && sDiscoveryLayer==ATLAS_DISCOVERY_CAVE)
    {
        Marker(chunk.x,chunk.y,10);
        sChunk++;sTile=0;return;
    }
    struct AtlasCave cave;
    if (LocalCave()) AtlasCave_Generate(&cave,gAtlasWorldSeed,sCaveX,sCaveY);
    u32 bit;
    for (bit=sTile;bit<400;bit++)
    {
        if (!(chunk.tiles[bit/8] & (1 << (bit%8)))) continue;
        s32 x=bit%20,y=bit/20,px,py;
        if (!LocalCave()) x+=chunk.x*20,y+=chunk.y*20;
        if (!Project(x,y,&px,&py)) continue;
        if (LocalCave())
        {
            if (!*exactBudget)break;
            (*exactBudget)--;
            u8 color=AtlasCave_Open(&cave,x,y)?6:11;
            FillWindowPixelRect(0,PIXEL_FILL(color),px*4,TOP+py*4,4,4);
        }
        else if (!Pixel(px,py,x,y,warmBudget,exactBudget)) break;
    }
    sTile=bit;
    if (sTile==400) {sTile=0;sChunk++;}
    if (sChunk>=state->count)sMapPass=MAP_DONE;
}
static void DrawMarkers(void)
{
    struct AtlasMapPin player;
    CurrentPoint(&player);
    if (!sAdminView)
    {
        struct AtlasSaveState *state=&gSaveBlock3Ptr->atlas;
        DrawCaveLadder(state,&player);
        for (unsigned i=0;i<ATLAS_MAP_PIN_COUNT;i++)
        {
            struct AtlasMapPin pin;
            if (!AtlasMapNav_Get(state,i,&pin)) continue;
            s32 x=pin.x,y=pin.y,px,py;
            if (!SameLayer(&pin))
            {
                if (!(sCaveOverview && pin.layer==ATLAS_DISCOVERY_CAVE))continue;
                x=pin.caveX;y=pin.caveY;
            }
            Marker(x,y,10);
            if (AtlasMapNav_Selected(state)==i && Project(x,y,&px,&py))
            {
                // Selected destination has the four cream corners. This
                // stays readable at 4px map cells without painting terrain.
                FillWindowPixelRect(0,PIXEL_FILL(10),px*4,TOP+py*4,1,1);
                FillWindowPixelRect(0,PIXEL_FILL(10),px*4+3,TOP+py*4,1,1);
                FillWindowPixelRect(0,PIXEL_FILL(10),px*4,TOP+py*4+3,1,1);
                FillWindowPixelRect(0,PIXEL_FILL(10),px*4+3,TOP+py*4+3,1,1);
            }
        }
    }
    if (sAtlasMapZoom<=2 && CrossingProgress(player.x,player.y)>=0)
    {
        // Development guide stays on the inspected line without marking discovery.
        const struct AtlasGeoResult *r=&gAtlasGeoResult;
        bool8 vertical=r->type==ATLAS_GEO_SWIM_NS;
        for (int d=0;d<r->distance;d+=2*sScales[sAtlasMapZoom])
            Marker(r->x-(vertical?0:d),r->y-(vertical?d:0),10);
        Marker(r->x-(vertical?0:r->distance),r->y-(vertical?r->distance:0),10);
    }
    if (sAdminView && player.layer==ATLAS_DISCOVERY_CAVE)
        Marker(player.caveX,player.caveY,8);
    else if (sCaveOverview && player.layer==ATLAS_DISCOVERY_CAVE)
        Marker(player.caveX,player.caveY,8);
    else if (SameLayer(&player))
        Marker(player.x,player.y,8);
    FillWindowPixelRect(0,PIXEL_FILL(1),WIDTH*2,TOP+HEIGHT*2,1,3);
}
static void Paint(void)
{
    struct AtlasSaveState *state = &gSaveBlock3Ptr->atlas;
    s32 y;
    u8 warmBudget=8; /* Same bounded preparation cadence as overworld streaming. */
    // Bound actual detailed sampling even when every water cache hit is cheap.
    u8 exactBudget=sAdminView?8:LocalCave()||PlayerOverview()?64:sAtlasMapZoom==0?4:16;
    if (sAdminView)
    {
        if (sAtlasMapRow>=HEIGHT)
        {
            if (sScales[sAtlasMapZoom]<100000 || sAtlasMapRiver>=ATLAS_PLAN_COUNT
             || (sAtlasMapLayer!=LAYER_TERRAIN && sAtlasMapLayer!=LAYER_ELEVATION && sAtlasMapLayer!=LAYER_BASINS)) return;
            RiverOverlay();
        }
        unsigned budget=sAtlasMapLayer==LAYER_REGIONS?2:sScales[sAtlasMapZoom]>=100?8:1;
        while (budget-- && sAtlasMapRow<HEIGHT)
        {
            y = sAtlasMapCursorY + ((s32)sAtlasMapRow-HEIGHT/2) * (s32)sScales[sAtlasMapZoom];
            s32 horizontal=((s32)sAtlasMapColumn-WIDTH/2)*(s32)sScales[sAtlasMapZoom];
            bool8 outsideGlobe=sAtlasMapZoom==ARRAY_COUNT(sScales)-1
                && (horizontal>ATLAS_WORLD_WIDTH/2 || horizontal< -ATLAS_WORLD_WIDTH/2);
            if (!outsideGlobe && y >= -ATLAS_WORLD_HALF_HEIGHT && y < ATLAS_WORLD_HALF_HEIGHT)
                if (!Pixel(sAtlasMapColumn,sAtlasMapRow,Wrap(sAtlasMapCursorX+((s32)sAtlasMapColumn-WIDTH/2)*(s32)sScales[sAtlasMapZoom]),y,&warmBudget,&exactBudget)) break;
            if (++sAtlasMapColumn==WIDTH) {sAtlasMapColumn=0;sAtlasMapRow++;}
        }
    }
    else
    {
        if (sMapPass==MAP_DONE)return;
        if (sMapPass==MAP_OUTLINE) PaintOutline();
        else if (sMapPass==MAP_HISTORY) PaintHistory(state);
        else PaintExact(state,&warmBudget,&exactBudget);
    }
    DrawMarkers();
    CopyWindowToVram(0,COPYWIN_GFX);
}
static void SaveWorldView(void)
{
    if (!LocalCave()) sWorldX=sAtlasMapCursorX,sWorldY=sAtlasMapCursorY,sWorldZoom=sAtlasMapZoom;
}
static void RestoreWorldView(void)
{
    sAtlasMapCursorX=sWorldX;sAtlasMapCursorY=sWorldY;sAtlasMapZoom=sWorldZoom;
}
static bool8 LoadCaveRecord(unsigned first,bool8 underCursor)
{
    struct AtlasSaveState *state=&gSaveBlock3Ptr->atlas;
    struct AtlasDiscoveryChunk chosen;
    unsigned candidate=255;
    for (unsigned i=first;i<state->count;i++)
    {
        struct AtlasDiscoveryChunk chunk;
        if (!AtlasState_GetDiscoveryChunk(state,i,&chunk) || chunk.layer!=ATLAS_DISCOVERY_CAVE) continue;
        if (underCursor)
        {
            s32 px,py;
            if (!Project(chunk.x,chunk.y,&px,&py) || px!=WIDTH/2 || py!=HEIGHT/2)continue;
            if (candidate!=255)return FALSE; // zoom in or cycle the exact cave list
        }
        chosen=chunk;candidate=i;
        if (!underCursor)break;
    }
    if (candidate==255)return FALSE;
    SaveWorldView();
    sCaveRecord=candidate;sCaveX=chosen.x;sCaveY=chosen.y;sCaveOverview=FALSE;
    sDiscoveryLayer=ATLAS_DISCOVERY_CAVE;sAtlasMapZoom=0;sAtlasMapCursorX=sAtlasMapCursorY=10;
    return TRUE;
}
static bool8 LoadPinnedCave(void)
{
    struct AtlasMapPin pin,chosen;
    struct AtlasSaveState *state=&gSaveBlock3Ptr->atlas;
    bool8 found=FALSE;
    for (unsigned i=0;i<ATLAS_MAP_PIN_COUNT;i++)
    {
        s32 px,py;
        if (!AtlasMapNav_Get(state,i,&pin) || pin.layer!=ATLAS_DISCOVERY_CAVE
          || !Project(pin.caveX,pin.caveY,&px,&py) || px!=WIDTH/2 || py!=HEIGHT/2) continue;
        if (found && (pin.caveX!=chosen.caveX || pin.caveY!=chosen.caveY)) return FALSE;
        if (!found)chosen=pin,found=TRUE;
    }
    if (!found)return FALSE;
    SaveWorldView();
    sCaveRecord=255;sCaveX=chosen.caveX;sCaveY=chosen.caveY;sCaveOverview=FALSE;
    sDiscoveryLayer=ATLAS_DISCOVERY_CAVE;sAtlasMapZoom=0;sAtlasMapCursorX=chosen.x;sAtlasMapCursorY=chosen.y;
    return TRUE;
}
static void CenterPlayer(void)
{
    struct AtlasMapPin player;
    CurrentPoint(&player);
    if (sAdminView)
    {
        sAtlasMapCursorX=player.layer==ATLAS_DISCOVERY_CAVE?player.caveX:player.x;
        sAtlasMapCursorY=player.layer==ATLAS_DISCOVERY_CAVE?player.caveY:player.y;
        if (sAtlasMapZoom==ARRAY_COUNT(sScales)-1)sAtlasMapCursorY=0;
        return;
    }
    SaveWorldView();
    if (player.layer==ATLAS_DISCOVERY_CAVE)
    {
        sCaveX=player.caveX;sCaveY=player.caveY;sCaveOverview=FALSE;sCaveRecord=255;
        sAtlasMapZoom=0;
    }
    else
    {
        if (LocalCave())sAtlasMapZoom=sWorldZoom;
        sCaveOverview=FALSE;
    }
    sDiscoveryLayer=player.layer;sAtlasMapCursorX=player.x;sAtlasMapCursorY=player.y;
    if (sAtlasMapZoom==ARRAY_COUNT(sScales)-1)sAtlasMapCursorY=0;
}
static void NextLayer(void)
{
    if (sDiscoveryLayer==ATLAS_DISCOVERY_SURFACE) sDiscoveryLayer=ATLAS_DISCOVERY_UNDERWATER;
    else if (sDiscoveryLayer==ATLAS_DISCOVERY_UNDERWATER)
    {
        SaveWorldView();
        sDiscoveryLayer=ATLAS_DISCOVERY_CAVE;sCaveOverview=TRUE;
    }
    else if (!LoadCaveRecord(sCaveOverview||sCaveRecord==255?0:sCaveRecord+1,FALSE))
    {
        if (LocalCave())RestoreWorldView();
        sCaveOverview=FALSE;sDiscoveryLayer=ATLAS_DISCOVERY_SURFACE;
    }
}
static bool8 HandlePinPanel(void)
{
    if (!sPinPanel) return FALSE;
    if (JOY_NEW(B_BUTTON))
        sPinPanel=FALSE,sActionMsg=NULL;
    else if (JOY_REPEAT(DPAD_UP))
        sPinAction=(sPinAction+ARRAY_COUNT(sPinActions)-1)%ARRAY_COUNT(sPinActions);
    else if (JOY_REPEAT(DPAD_DOWN))
        sPinAction=(sPinAction+1)%ARRAY_COUNT(sPinActions);
    else if (JOY_NEW(A_BUTTON))
    {
        struct AtlasSaveState *state=&gSaveBlock3Ptr->atlas;
        bool8 guideChanged=FALSE;
        s8 slot=sPinAction<=ATLAS_MAP_PIN_REMOVE?CursorPin():-1;
        if (slot==-2)sActionMsg=sPinAmbiguous;
        else if (sPinAction==ATLAS_MAP_PIN_GUIDE || sPinAction==ATLAS_MAP_PIN_REMEMBER)
        {
            bool8 existing=slot>=0;
            if (!existing)
            {
                struct AtlasMapPin point;
                CursorPoint(&point);slot=AtlasMapNav_Add(state,&point);
            }
            if (slot<0)sActionMsg=sPinFull;
            else if (sPinAction==ATLAS_MAP_PIN_REMEMBER)
                sActionMsg=existing?sPinAlready:sPinRemembered;
            else
            {
                guideChanged=AtlasMapNav_Select(state,slot);
                sActionMsg=guideChanged?NULL:sPinFull;
            }
        }
        else if (sPinAction==ATLAS_MAP_PIN_REMOVE)
        {
            guideChanged=slot>=0 && AtlasMapNav_Delete(state,slot);
            sActionMsg=guideChanged?sPinRemoved:sNoPin;
        }
        else if (sPinAction==ATLAS_MAP_PIN_CLEAR)
        {
            guideChanged=AtlasMapNav_Select(state,ATLAS_PIN_NONE);
            sActionMsg=guideChanged?sGuideCleared:sNoPin;
        }
        // Only deliberate successful guidance changes renew/clear the
        // field cue identity. Remembering any marker, refusing an action,
        // or either form of cancellation leaves the prior guide untouched.
        if (guideChanged)AtlasLocation_PinChanged();
        sPinPanel=FALSE;
        Draw(); // erases removed marker; redraws geometry from saved discovery.
        return TRUE;
    }
    else {Paint();return TRUE;}
    DrawFooter();
    CopyWindowToVram(0,COPYWIN_GFX);
    Paint();
    return TRUE;
}
static void Run(void)
{
    if (HandlePinPanel())return;
    bool8 changed=FALSE;
    s32 step=LocalCave()||sAtlasMapZoom==0?1:sScales[sAtlasMapZoom]*8;
    if (JOY_NEW(B_BUTTON))
    {
        gAtlasMapActive=FALSE;
        FreeAllWindowBuffers();SetVBlankCallback(NULL);
        SetMainCallback2(CB2_ReturnToFieldWithOpenMenu);return;
    }
#ifndef NDEBUG
    if (JOY_NEW(SELECT_BUTTON) && JOY_HELD(L_BUTTON))
    {
        // Explicit developer-only chord; plain SELECT cannot reveal admin geography.
        if (!sAdminView && LocalCave())
        {
            RestoreWorldView();sCaveOverview=FALSE;sDiscoveryLayer=ATLAS_DISCOVERY_SURFACE;
        }
        sAdminView=!sAdminView;sAtlasMapLayer=LAYER_TERRAIN;sActionMsg=NULL;
        Draw();Paint();return;
    }
#endif
    if (JOY_REPEAT(DPAD_LEFT))sAtlasMapCursorX-=step,changed=TRUE;
    if (JOY_REPEAT(DPAD_RIGHT))sAtlasMapCursorX+=step,changed=TRUE;
    if (JOY_REPEAT(DPAD_UP))sAtlasMapCursorY-=step,changed=TRUE;
    if (JOY_REPEAT(DPAD_DOWN))sAtlasMapCursorY+=step,changed=TRUE;
    if (LocalCave())
    {
        if (sAtlasMapCursorX<0)sAtlasMapCursorX=0;
        if (sAtlasMapCursorX>19)sAtlasMapCursorX=19;
        if (sAtlasMapCursorY<0)sAtlasMapCursorY=0;
        if (sAtlasMapCursorY>19)sAtlasMapCursorY=19;
    }
    else
    {
        sAtlasMapCursorX=Wrap(sAtlasMapCursorX);
        if (sAtlasMapCursorY< -ATLAS_WORLD_HALF_HEIGHT)sAtlasMapCursorY=-ATLAS_WORLD_HALF_HEIGHT;
        if (sAtlasMapCursorY>=ATLAS_WORLD_HALF_HEIGHT)sAtlasMapCursorY=ATLAS_WORLD_HALF_HEIGHT-1;
        if (JOY_NEW(L_BUTTON) && sAtlasMapZoom>0)sAtlasMapZoom--,changed=TRUE;
        if (JOY_NEW(R_BUTTON) && sAtlasMapZoom+1<ARRAY_COUNT(sScales))
        {
            sAtlasMapZoom++;changed=TRUE;
        }
        if (sAtlasMapZoom==ARRAY_COUNT(sScales)-1)sAtlasMapCursorY=0; // both poles fit even while panning
    }
    if (sAdminView)
    {
        if (JOY_NEW(START_BUTTON))sAtlasMapLayer=(sAtlasMapLayer+1)%LAYER_COUNT,changed=TRUE;
        if (JOY_NEW(A_BUTTON))CenterPlayer(),changed=TRUE;
    }
    else
    {
        if (JOY_NEW(START_BUTTON))CenterPlayer(),changed=TRUE;
        if (JOY_NEW(SELECT_BUTTON))NextLayer(),changed=TRUE;
        if (JOY_NEW(A_BUTTON))
        {
            if (sCaveOverview)
            {
                if (LoadCaveRecord(0,TRUE)||LoadPinnedCave())changed=TRUE;
                else
                {
                    sActionMsg=COMPOUND_STRING("No known cave at cursor");
                    DrawFooter();CopyWindowToVram(0,COPYWIN_GFX);
                }
            }
            else
            {
                sPinPanel=TRUE;sPinAction=ATLAS_MAP_PIN_GUIDE;sActionMsg=NULL;
                DrawFooter();CopyWindowToVram(0,COPYWIN_GFX);
            }
        }
    }
    if (changed){sActionMsg=NULL;Draw();}
    Paint();
}
void CB2_AtlasMap(void)
{
    gAtlasMapActive=TRUE;
    SetVBlankCallback(NULL);SetGpuReg(REG_OFFSET_DISPCNT,0);
    ResetSpriteData();ResetPaletteFade();ResetBgsAndClearDma3BusyFlags(0);
    InitBgsFromTemplates(0,sBg,1);InitWindows(sWindows);
    DeactivateAllTextPrinters();PutWindowTilemap(0);
    sAtlasMapZoom=0;sAtlasMapLayer=LAYER_TERRAIN;sAdminView=FALSE;
    sDiscoveryLayer=ATLAS_DISCOVERY_SURFACE;sCaveRecord=255;sCaveOverview=FALSE;
    sPinPanel=FALSE;sPinAction=ATLAS_MAP_PIN_GUIDE;sActionMsg=NULL;
    struct AtlasMapPin player;
    CurrentPoint(&player);
    sWorldX=player.layer==ATLAS_DISCOVERY_CAVE?player.caveX:player.x;
    sWorldY=player.layer==ATLAS_DISCOVERY_CAVE?player.caveY:player.y;
    sWorldZoom=0;sAtlasMapCursorX=sWorldX;sAtlasMapCursorY=sWorldY;
    CenterPlayer();
    Draw();ShowBg(0);SetVBlankCallback(VBlank);SetMainCallback2(Run);
}
