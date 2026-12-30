#include "global.h"
#include "atlas_sightings.h"
#include "bg.h"
#include "gpu_regs.h"
#include "main.h"
#include "menu.h"
#include "overworld.h"
#include "palette.h"
#include "pokedex.h"
#include "pokemon.h"
#include "sprite.h"
#include "string_util.h"
#include "text.h"
#include "window.h"
#include "constants/pokedex.h"
#include "constants/rgb.h"
#include "constants/species.h"

// Same single 28x20 modal BG window and return path as the native Atlas map.
// Nothing about the active creature, map or guide is recorded by this view.
static const struct BgTemplate sSightingsBg[] = {
    {.bg=0,.charBaseIndex=0,.mapBaseIndex=31,.screenSize=0,.paletteMode=0,.priority=0,.baseTile=0}
};
static const struct WindowTemplate sSightingsWindow[] = {
    {.bg=0,.tilemapLeft=1,.tilemapTop=0,.width=28,.height=20,.paletteNum=15,.baseBlock=1},
    DUMMY_WIN_TEMPLATE
};
static const u16 sSightingsPalette[16] = {
    RGB(5,10,9), RGB(29,28,23), RGB(5,11,10), RGB(22,22,17),
    RGB(8,16,13), RGB(31,30,24), RGB(16,20,15), RGB(27,25,20)
};
static const u8 sBodyColors[] = {1,2,3};
static const u8 sHeaderColors[] = {4,5,4};
static u16 sSightingsPage, sSightingsCount;

static bool IsSeen(unsigned dex, void *unused)
{
    (void)unused;
    return GetSetPokedexFlag(dex, FLAG_GET_SEEN) != 0;
}
static void SightingsVBlank(void)
{
    LoadOam();
    ProcessSpriteCopyRequests();
    TransferPlttBuffer();
}
static void SightingsText(u8 font, u8 x, u8 y, const u8 *colors, const u8 *text)
{
    AddTextPrinterParameterized3(0,font,x,y,colors,TEXT_SKIP_DRAW,text);
}

static void DrawSightings(void)
{
    u16 entries[ATLAS_SIGHTINGS_PER_PAGE];
    u8 line[40], *end;
    unsigned used = AtlasSightings_Collect(NATIONAL_DEX_COUNT,sSightingsCount,
        sSightingsPage,IsSeen,NULL,entries);

    FillWindowPixelBuffer(0,PIXEL_FILL(1));
    FillWindowPixelRect(0,4,0,0,224,31);
    SightingsText(FONT_NORMAL,8,2,sHeaderColors,COMPOUND_STRING("SIGHTINGS"));
    end = StringCopy(line,COMPOUND_STRING("Observed species: "));
    ConvertIntToDecimalStringN(end,sSightingsCount,STR_CONV_MODE_LEFT_ALIGN,4);
    SightingsText(FONT_SMALL,8,18,sHeaderColors,line);
    if (!used)
    {
        SightingsText(FONT_NORMAL,8,42,sBodyColors,COMPOUND_STRING("No sightings recorded yet."));
        SightingsText(FONT_NORMAL,8,66,sBodyColors,COMPOUND_STRING("Face a Pokémon head-on."));
        SightingsText(FONT_NORMAL,8,86,sBodyColors,COMPOUND_STRING("Stand 1-3 tiles away."));
        SightingsText(FONT_NORMAL,8,106,sBodyColors,COMPOUND_STRING("Choose FIELD STUDY."));
    }
    else
    {
        for (unsigned i=0;i<used;i++)
        {
            enum Species species=NationalPokedexNumToSpecies(entries[i]);
            const u8 *name=species==SPECIES_NONE?COMPOUND_STRING("Name unavailable"):GetSpeciesName(species);
            u8 font=GetStringWidth(FONT_NORMAL,name,-1)<=104?FONT_NORMAL:FONT_SMALL;
            // A corrupt or unsupported name must not reveal a different
            // species, and the bounded column must remain legible.
            if (GetStringWidth(font,name,-1)>104) name=COMPOUND_STRING("Name unavailable");
            SightingsText(font,8+108*(i%2),35+18*(i/2),sBodyColors,name);
        }
    }
    FillWindowPixelRect(0,4,0,130,224,30);
    end = StringCopy(line,COMPOUND_STRING("Page "));
    end = ConvertIntToDecimalStringN(end,sSightingsPage+1,STR_CONV_MODE_LEFT_ALIGN,3);
    end = StringCopy(end,COMPOUND_STRING(" / "));
    ConvertIntToDecimalStringN(end,AtlasSightings_Pages(sSightingsCount),STR_CONV_MODE_LEFT_ALIGN,3);
    SightingsText(FONT_SMALL,8,132,sHeaderColors,line);
    SightingsText(FONT_SMALL,8,144,sHeaderColors,
        AtlasSightings_Pages(sSightingsCount)>1?COMPOUND_STRING("D-pad: pages    B: back"):COMPOUND_STRING("B: back"));
    CopyWindowToVram(0,COPYWIN_FULL);
}

static void SightingsRun(void)
{
    if (IsDma3ManagerBusyWithBgCopy()) return;
    if (JOY_HELD(B_BUTTON))
    {
        FreeAllWindowBuffers();
        SetVBlankCallback(NULL);
        SetMainCallback2(CB2_ReturnToFieldWithOpenMenu);
        return;
    }
    bool previous=JOY_REPEAT(DPAD_UP|DPAD_LEFT|L_BUTTON)!=0;
    bool next=JOY_REPEAT(DPAD_DOWN|DPAD_RIGHT|R_BUTTON)!=0;
    if (previous==next) return;
    u16 page=AtlasSightings_MovePage(sSightingsPage,sSightingsCount,next?1:-1);
    if (page!=sSightingsPage)
    {
        sSightingsPage=page;
        DrawSightings();
    }
}
void CB2_AtlasSightings(void)
{
    SetVBlankCallback(NULL);
    SetGpuReg(REG_OFFSET_DISPCNT,0);
    ResetSpriteData();
    ResetPaletteFade();
    ResetBgsAndClearDma3BusyFlags(0);
    InitBgsFromTemplates(0,sSightingsBg,ARRAY_COUNT(sSightingsBg));
    InitWindows(sSightingsWindow);
    DeactivateAllTextPrinters();
    PutWindowTilemap(0);
    LoadPalette(sSightingsPalette,BG_PLTT_ID(15),sizeof(sSightingsPalette));
    sSightingsPage=0;
    sSightingsCount=gSaveBlock1Ptr?GetNationalPokedexCount(FLAG_GET_SEEN):0;
    DrawSightings();
    ShowBg(0);
    SetVBlankCallback(SightingsVBlank);
    SetMainCallback2(SightingsRun);
}
