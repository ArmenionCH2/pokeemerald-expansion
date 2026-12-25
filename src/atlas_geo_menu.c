#include "global.h"
#include "atlas_world.h"
#include "atlas_swim.h"
#include "fieldmap.h"
#include "atlas_plan.h"
#include "atlas_geo.h"
#include "bg.h"
#include "gpu_regs.h"
#include "main.h"
#include "menu.h"
#include "overworld.h"
#include "field_screen_effect.h"
#include "palette.h"
#include "sprite.h"
#include "string_util.h"
#include "text.h"
#include "window.h"
#include "constants/rgb.h"

static const struct BgTemplate sBg[]={{.bg=0,.charBaseIndex=0,.mapBaseIndex=31,.screenSize=0,.paletteMode=0,.priority=0,.baseTile=0}};
static const struct WindowTemplate sWindows[]={{.bg=0,.tilemapLeft=1,.tilemapTop=1,.width=27,.height=17,.paletteNum=15,.baseBlock=1},DUMMY_WIN_TEMPLATE};
static const u8 sTitle[] = _("GEO TP - TERRAIN INSPECTOR");
static const u8 sLand[] = _("Landmass (continent / island)");
static const u8 sMountain[] = _("Mountain / natural pass");
static const u8 sLake[] = _("Lake shore");
static const u8 sRiver[] = _("River bank");
static const u8 sCoast[] = _("Coast");
static const u8 sVolcano[] = _("Dormant volcano / caldera");
static const u8 sReturn[] = _("Return to previous location");
static const u8 sRidge[] = _("Ridge outlook");
static const u8 sValley[] = _("River valley / terraces");
static const u8 sFoothills[] = _("Foothills / low ridges");
static const u8 sMouth[] = _("River mouth");
static const u8 sTributary[] = _("Tributary / small river");
static const u8 sForest[] = _("Forest clearing");
static const u8 sDesert[] = _("Desert");
static const u8 sTundra[] = _("Tundra / cold plain");
static const u8 sWetland[] = _("Wetland / marsh edge");
static const u8 sPlateau[] = _("Plateau / broad upland");
static const u8 sGrove[] = _("Forest grove (generation 7)");
static const u8 sSandEdge[] = _("Sand / grass boundary");
static const u8 sBackswamp[] = _("Backswamp / wet floodplain");
static const u8 sDistributary[] = _("Coastal distributary channel");
static const u8 sLevee[] = _("Natural river levee");
static const u8 sCanyon[] = _("River canyon / bedrock walls");
static const u8 sRockSnow[] = _("Rock / snow boundary");
static const u8 sSinkhole[] = _("Karst sinkhole / closed hollow");
static const u8 sRockSand[] = _("Rock / sand boundary");
static const u8 sSeaCliff[] = _("Sea cliffs / rocky coast");
static const u8 sHeadwater[] = _("Headwater / small tributary");
static const u8 sMesa[] = _("Mesa / flat-capped upland");
static const u8 sRockEdge[] = _("Rock / grass boundary");
static const u8 sSnowEdge[] = _("Snow / grass boundary");
static const u8 sDunes[] = _("Dunes / walkable sand ridges");
static const u8 sCreek[] = _("Local creek / tributary");
static const u8 sFloodplain[] = _("Floodplain / river-fed soil");
static const u8 sEstuary[] = _("Estuary / flared river mouth");
static const u8 sPurpleBlooms[] = _("Purple humid clearing");
static const u8 sWaterfall[] = _("Waterfall / river drop");
static const u8 sTaiga[] = _("Taiga grove");
static const u8 sSwim[] = _("River crossing - swim west");
static const u8 sSwimNS[] = _("River crossing - swim north");
static const u8 sFord[] = _("Stepping stones - walk west");
static const u8 sCave[] = _("Cave mouth - walk north");
static const u8 sPass[] = _("Mountain crossing");
static const u8 sRapids[] = _("River rapids");
static const u8 sWoodedHills[] = _("Wooded lowland hills");
static const u8 sLowHills[] = _("Lowland hills / ramps");
static const u8 sRockCorner[] = _("Rock / grass inner corner");
static const u8 sSnowCorner[] = _("Snow / grass inner corner");
static const u8 sSandCorner[] = _("Sand / grass inner corner");
static const u8 sIceShore[] = _("Cold sea / surface ice");
static const u8 sGoldBlooms[] = _("Gold warm clearing");
static const u8 sBlooms[] = _("Warm flowering clearing");
static const u8 sIsland[] = _("Island / island chain");
static const u8 sGorge[] = _("Elevated river gorge");
static const u8 sElevatedWaterfall[] = _("Elevated waterfall");
static const u8 sDeepTrench[] = _("Deep ocean trench");
static const u8 *const sLabels[]={sLand,sMountain,sLake,sRiver,sCoast,sVolcano,sReturn,sRidge,sValley,sFoothills,sMouth,sTributary,sForest,sDesert,sTundra,sWetland,sPlateau,sGrove,sSandEdge,sIsland,sEstuary,sFloodplain,sCreek,sDunes,sRockEdge,sSnowEdge,sMesa,sHeadwater,sSeaCliff,sRockSand,sSinkhole,sRockSnow,sCanyon,sBackswamp,sLevee,sDistributary,sBlooms,sPurpleBlooms,sGoldBlooms,sIceShore,sSandCorner,sRockCorner,sSnowCorner,sLowHills,sWoodedHills,sWaterfall,sRapids,sPass,sCave,sTaiga,sSwim,sSwimNS,sFord,sGorge,sElevatedWaterfall,sDeepTrench};
static const u8 sX[] = _("X: ");
static const u8 sY[] = _("  Y: ");
static const u8 sArrow[] = _(">");
static const u8 sHelp[] = _("L/R: page   A: go   B: back");
static const u8 sSearching[] = _("Searching real terrain...");
static const u8 sMissing[] = _("No safe landing found. Try again.");
static const u8 sNoOutlet[] = _("No elevated waterfall found on this search.");
static const u8 sSoon[] = _("This geography is not generated yet.");
static const u8 sNoReturn[] = _("No previous teleport in this world.");
static const u8 sColors[]={1,2,3};
EWRAM_DATA static u8 sGeoChoice = 0, sMessage = 0;
EWRAM_DATA static bool8 sSearchingNow = 0, sBookmark = 0;
EWRAM_DATA static s32 sReturnX = 0, sReturnY = 0;
EWRAM_DATA static u32 sReturnSeed = 0;
static void VBlank(void){TransferPlttBuffer();}
static void Print(u8 x,u8 y,const u8 *text){AddTextPrinterParameterized3(0,FONT_SMALL,x,y,sColors,TEXT_SKIP_DRAW,text);}
static u8 *Coordinate(u8 *dest, s32 value)
{
    if (value<0) dest=StringCopy(dest,COMPOUND_STRING("-"));
    return ConvertUIntToDecimalStringN(dest,value<0 ? 0u-(u32)value : (u32)value,STR_CONV_MODE_LEFT_ALIGN,8);
}

static unsigned GeoCount(void){return AtlasWorld_Generation()>=47?ATLAS_GEO_COUNT:AtlasWorld_Generation()>=43?ATLAS_GEO_DEEP_TRENCH:AtlasWorld_Generation()==42?ATLAS_GEO_ELEVATED_WATERFALL:ATLAS_GEO_GORGE;}

static void Draw(void)
{
    u8 i,first=(sGeoChoice/6)*6;
    u8 line[48],*end;
    s32 x,y;
    FillWindowPixelBuffer(0,PIXEL_FILL(1));Print(2,0,sTitle);
    end=ConvertIntToDecimalStringN(line,sGeoChoice/6+1,STR_CONV_MODE_LEFT_ALIGN,2);
    end=StringCopy(end,COMPOUND_STRING("/"));
    ConvertIntToDecimalStringN(end,(GeoCount()+5)/6,STR_CONV_MODE_LEFT_ALIGN,2);Print(196,0,line);
    for(i=first;i<GeoCount() && i<first+6;i++)
    {Print(14,22+13*(i-first),sLabels[i]);if(i==sGeoChoice)Print(2,22+13*(i-first),sArrow);}
    AtlasWorld_GetPosition(&x,&y);end=StringCopy(line,sX);
    end=Coordinate(end,x);
    end=StringCopy(end,sY);Coordinate(end,y);Print(2,98,line);
    Print(2,110,sHelp);
    if(sSearchingNow)Print(2,122,sSearching);
    else if(sMessage)Print(2,122,sMessage==1?
        (sGeoChoice==ATLAS_GEO_ELEVATED_WATERFALL?sNoOutlet:sMissing):sMessage==2?sSoon:sNoReturn);
    else if (!AtlasWorld_InCave())
    {
        unsigned depth=AtlasStream_Depth(gBackupMapLayout.map,gSaveBlock1Ptr->pos.x+7,gSaveBlock1Ptr->pos.y+7);
        if (depth)
        {
            end=StringCopy(line,COMPOUND_STRING("Water depth  "));
            end=ConvertIntToDecimalStringN(end,depth,STR_CONV_MODE_LEFT_ALIGN,4);
            if (depth<ATLAS_DIVE_MIN_METERS) StringCopy(end,COMPOUND_STRING(" m   Shallow"));
            else StringCopy(end,COMPOUND_STRING(" m   A to dive or rise"));
            Print(2,122,line);
        }
    }
    CopyWindowToVram(0,COPYWIN_FULL);
}
static void Leave(void)
{
    FreeAllWindowBuffers();SetVBlankCallback(NULL);
    gFieldCallback=FieldCB_ReturnToFieldNoScript;
    SetMainCallback1(CB1_Overworld);
    SetMainCallback2(CB2_ReturnToField);
}
static void Go(s32 x,s32 y)
{
    /* The menu must remain alive if the teleport's latitude gate rejects
     * a malformed result; teardown before a failed warp would strand UI. */
    if (y < -ATLAS_WORLD_HALF_HEIGHT || y >= ATLAS_WORLD_HALF_HEIGHT)
    {
        sSearchingNow = FALSE;
        sMessage = 1;
        Draw();
        return;
    }
    AtlasWorld_GetPosition(&sReturnX,&sReturnY);sReturnSeed=gAtlasWorldSeed;sBookmark=TRUE;
    FreeAllWindowBuffers();SetVBlankCallback(NULL);
    AtlasWorld_Teleport(x,y);
}
static void GeoMenu_Run(void)
{
    if(JOY_NEW(B_BUTTON))
    {
        if(sSearchingNow){sSearchingNow=FALSE;Draw();}else Leave();
        return;
    }
    if(sSearchingNow)
    {
        u8 status=AtlasGeo_Step();
        if(status==1){Go(gAtlasGeoResult.x,gAtlasGeoResult.y);return;}
        if(status){sSearchingNow=FALSE;sMessage=status==3?2:1;Draw();}
        return;
    }
    if(JOY_NEW(DPAD_UP)){sGeoChoice=sGeoChoice?sGeoChoice-1:GeoCount()-1;sMessage=0;Draw();}
    if(JOY_NEW(DPAD_DOWN)){sGeoChoice=(sGeoChoice+1)%GeoCount();sMessage=0;Draw();}
    if(JOY_NEW(L_BUTTON) || JOY_NEW(R_BUTTON))
    {
        unsigned pages=(GeoCount()+5)/6,page=sGeoChoice/6,slot=sGeoChoice%6;
        page=(page+(JOY_NEW(R_BUTTON)?1:pages-1))%pages;
        sGeoChoice=page*6+slot;
        if(sGeoChoice>=GeoCount())sGeoChoice=GeoCount()-1;
        sMessage=0;Draw();
    }
    if(JOY_NEW(A_BUTTON))
    {
        if(sGeoChoice==ATLAS_GEO_RETURN)
        {
            if(sBookmark && sReturnSeed==gAtlasWorldSeed){s32 x=sReturnX,y=sReturnY;Go(x,y);return;}
            sMessage=3;Draw();return;
        }
        AtlasGeo_Begin(sGeoChoice);sSearchingNow=TRUE;sMessage=0;Draw();
    }
}
void CB2_AtlasGeoMenu(void)
{
    if(sGeoChoice>=GeoCount())sGeoChoice=GeoCount()-1;
    SetMainCallback1(NULL);SetVBlankCallback(NULL);SetGpuReg(REG_OFFSET_DISPCNT,0);
    ResetSpriteData();ResetPaletteFade();ResetBgsAndClearDma3BusyFlags(0);InitBgsFromTemplates(0,sBg,1);
    ChangeBgX(0,0,BG_COORD_SET);ChangeBgY(0,0,BG_COORD_SET);
    SetGpuReg(REG_OFFSET_BLDCNT,0);SetGpuReg(REG_OFFSET_WININ,0);SetGpuReg(REG_OFFSET_WINOUT,0);
    memset((void *)VRAM,0,VRAM_SIZE);
    InitWindows(sWindows);DeactivateAllTextPrinters();PutWindowTilemap(0);
    LoadPalette(gStandardMenuPalette,BG_PLTT_ID(15),PLTT_SIZE_4BPP);
    gPlttBufferUnfaded[0]=RGB(31,31,31);gPlttBufferFaded[0]=RGB(31,31,31);
    sSearchingNow=FALSE;sMessage=0;Draw();ShowBg(0);SetVBlankCallback(VBlank);SetMainCallback2(GeoMenu_Run);
}
