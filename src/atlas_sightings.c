#include "global.h"
#include "atlas_sightings.h"
#include "atlas_field_notes.h"
#include "atlas_land_suitability.h"
#include "atlas_group.h"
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
static u8 sSightingsSelection, sSightingsNote;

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

/* General authored field-guide clues, never a tracked individual or location. */
static const u8 *NoteHabitatName(unsigned id,bool8 historical)
{
    switch(id)
    {
    case ATLAS_NOTE_GRASSLAND: return COMPOUND_STRING("Grasslands");
    case ATLAS_NOTE_JUNGLE: return COMPOUND_STRING("Jungle regions");
    case ATLAS_NOTE_FOREST: return COMPOUND_STRING("Forests");
    case ATLAS_NOTE_SAVANNA: return COMPOUND_STRING("Savannas");
    case ATLAS_NOTE_DESERT: return COMPOUND_STRING("Deserts");
    case ATLAS_NOTE_TAIGA: return COMPOUND_STRING("Taiga");
    case ATLAS_NOTE_TUNDRA: return COMPOUND_STRING("Tundra");
    case ATLAS_NOTE_WETLAND: return COMPOUND_STRING("Wetlands");
    case ATLAS_NOTE_COAST: return COMPOUND_STRING("Coasts");
    case ATLAS_NOTE_UPLAND: return COMPOUND_STRING("Highlands");
    case ATLAS_NOTE_SHORE_WATER: return COMPOUND_STRING("Coastal sea");
    case ATLAS_NOTE_RIVER: return COMPOUND_STRING("River water");
    case ATLAS_NOTE_LAKE: return COMPOUND_STRING("Lake water");
    case ATLAS_NOTE_OFFSHORE: return COMPOUND_STRING("Offshore seas");
    case ATLAS_NOTE_DEEP: return historical?COMPOUND_STRING("Deep sea"):COMPOUND_STRING("Deep sea (dive)");
    case ATLAS_NOTE_COLD_WATER: return historical?COMPOUND_STRING("Cold lakes"):COMPOUND_STRING("Cold seas");
    case ATLAS_NOTE_BANK: return COMPOUND_STRING("Inland riverbanks");
    case ATLAS_NOTE_VOLCANIC: return COMPOUND_STRING("Volcanic terrain");
    default: return NULL;
    }
}
static const u8 *NoteTerrainName(unsigned rule)
{
    switch(rule)
    {
    case ATLAS_LAND_RULE_SANDY_SHORE: return COMPOUND_STRING("Flat, sandy coastal shores");
    case ATLAS_LAND_RULE_COOL_SHORE: return COMPOUND_STRING("Cool coastal shores");
    case ATLAS_LAND_RULE_CRAG: return COMPOUND_STRING("Rocky crags and cliff margins");
    case ATLAS_LAND_RULE_SNOWY_HIGHLAND: return COMPOUND_STRING("Snowy mountain highlands");
    case ATLAS_LAND_RULE_COOL_FOREST_OR_CRAG: return COMPOUND_STRING("Cool woodland or crags");
    case ATLAS_LAND_RULE_WOODLAND: return COMPOUND_STRING("Woodland away from shores");
    case ATLAS_LAND_RULE_PEAT_WETLAND: return COMPOUND_STRING("Cool wet lowlands, backswamps");
    case ATLAS_LAND_RULE_RIVER_MARGIN: return COMPOUND_STRING("River margins and floodplains");
    default: return NULL;
    }
}
static const u8 *NoteFood(unsigned food)
{
    switch(food)
    {
    case ATLAS_NOTE_BERRIES:return COMPOUND_STRING("Favors berries. Watch berry plants.");
    case ATLAS_NOTE_LEAVES:return COMPOUND_STRING("Favors leaves and seeds.");
    case ATLAS_NOTE_LAND_INVERTEBRATES:return COMPOUND_STRING("Favors small invertebrates.");
    case ATLAS_NOTE_ALGAE:return COMPOUND_STRING("Favors algae.");
    case ATLAS_NOTE_PLANKTON:return COMPOUND_STRING("Favors plankton.");
    case ATLAS_NOTE_BENTHIC:return COMPOUND_STRING("Favors bottom-dwelling food.");
    default:return NULL;
    }
}
static const u8 *NoteGroup(unsigned group)
{
    switch(group)
    {
    case ATLAS_GROUP_HERD:return COMPOUND_STRING("May gather in herds.");
    case ATLAS_GROUP_PACK:return COMPOUND_STRING("May move together in packs.");
    case ATLAS_GROUP_SCHOOL:return COMPOUND_STRING("May swim with others.");
    default:return NULL;
    }
}
static const u8 *SightingsName(enum Species species)
{
    return species==SPECIES_NONE?COMPOUND_STRING("Name unavailable"):GetSpeciesName(species);
}
static void NoteHabitats(AtlasNoteHabitatProfile h)
{
    const u8 *terrain=NoteTerrainName(h.terrainRule);
    if (terrain)
    {
        SightingsText(FONT_SMALL,8,49,sBodyColors,terrain);
        return;
    }
    u8 line[64]={EOS},joined[64];
    unsigned row=0;
    // At most two readable examples lines; never a complete range promise.
    for (unsigned id=0;id<ATLAS_NOTE_HABITAT_COUNT;id++)
    {
        if (!(h.habitats&(1u<<id))) continue;
        const u8 *name=NoteHabitatName(id,h.historical);
        if (!name) continue;
        unsigned len=StringLength(line);
        if (len+StringLength(name)+2>=sizeof joined)
            joined[0]=EOS;
        else
        {
            u8 *end=StringCopy(joined,line);
            if (len) end=StringCopy(end,COMPOUND_STRING(", "));
            StringCopy(end,name);
        }
        if (joined[0]==EOS || GetStringWidth(FONT_SMALL,joined,-1)>208)
        {
            if (len) SightingsText(FONT_SMALL,8,49+16*row++,sBodyColors,line);
            if (row>=2) return;
            StringCopy(line,name);
        }
        else StringCopy(line,joined);
    }
    if (StringLength(line)) SightingsText(FONT_SMALL,8,49+16*row,sBodyColors,line);
}
static void DrawNotes(u16 dex)
{
    enum Species species=NationalPokedexNumToSpecies(dex);
    AtlasFieldNotes n=AtlasFieldNotes_Get(species,AtlasWorld_Generation());
    const u8 *name=SightingsName(species);
    if (GetStringWidth(FONT_SMALL,name,-1)>208) name=COMPOUND_STRING("Name unavailable");
    FillWindowPixelBuffer(0,PIXEL_FILL(1));
    FillWindowPixelRect(0,4,0,0,224,31);
    SightingsText(GetStringWidth(FONT_NORMAL,name,-1)<=208?FONT_NORMAL:FONT_SMALL,8,2,sHeaderColors,name);
    SightingsText(FONT_SMALL,8,18,sHeaderColors,COMPOUND_STRING("FIELD NOTES"));
    if (n.habitat.habitats)
    {
        SightingsText(FONT_NORMAL,8,32,sBodyColors,COMPOUND_STRING("Habitat clues"));
        NoteHabitats(n.habitat);
        const u8 *food=NoteFood(n.food), *group=NoteGroup(n.group);
        SightingsText(FONT_NORMAL,8,79,sBodyColors,COMPOUND_STRING("Food and company"));
        SightingsText(FONT_SMALL,8,96,sBodyColors,food?food:COMPOUND_STRING("No reviewed food clue."));
        SightingsText(FONT_SMALL,8,112,sBodyColors,group?group:COMPOUND_STRING("Watch quietly and give room."));
    }
    else
    {
        SightingsText(FONT_NORMAL,8,44,sBodyColors,COMPOUND_STRING("No reviewed field notes yet."));
        SightingsText(FONT_SMALL,8,67,sBodyColors,COMPOUND_STRING("Your sighting is still recorded."));
    }
    FillWindowPixelRect(0,4,0,130,224,30);
    SightingsText(FONT_SMALL,8,132,sHeaderColors,COMPOUND_STRING("General ecology, not locations."));
    SightingsText(FONT_SMALL,8,144,sHeaderColors,COMPOUND_STRING("B: list"));
    CopyWindowToVram(0,COPYWIN_FULL);
}

static void DrawSightings(void)
{
    u16 entries[ATLAS_SIGHTINGS_PER_PAGE];
    u8 line[40], *end;
    unsigned used = AtlasSightings_Collect(NATIONAL_DEX_COUNT,sSightingsCount,
        sSightingsPage,IsSeen,NULL,entries);

    if (sSightingsNote && sSightingsSelection<used)
    {
        DrawNotes(entries[sSightingsSelection]);
        return;
    }
    sSightingsNote=0;
    if (sSightingsSelection>=used) sSightingsSelection=used?used-1:0;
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
            const u8 *name=SightingsName(species);
            u8 font=GetStringWidth(FONT_NORMAL,name,-1)<=104?FONT_NORMAL:FONT_SMALL;
            // A corrupt or unsupported name must not reveal a different
            // species, and the bounded column must remain legible.
            if (GetStringWidth(font,name,-1)>104) name=COMPOUND_STRING("Name unavailable");
            if (sSightingsSelection==i)
                FillWindowPixelRect(0,4,2+108*(i%2),39+18*(i/2),3,9);
            SightingsText(font,8+108*(i%2),35+18*(i/2),sBodyColors,name);
        }
    }
    FillWindowPixelRect(0,4,0,130,224,30);
    end = StringCopy(line,COMPOUND_STRING("Page "));
    end = ConvertIntToDecimalStringN(end,sSightingsPage+1,STR_CONV_MODE_LEFT_ALIGN,3);
    end = StringCopy(end,COMPOUND_STRING(" / "));
    ConvertIntToDecimalStringN(end,AtlasSightings_Pages(sSightingsCount),STR_CONV_MODE_LEFT_ALIGN,3);
    SightingsText(FONT_SMALL,8,132,sHeaderColors,line);
    if (AtlasSightings_Pages(sSightingsCount)>1)
        SightingsText(FONT_SMALL,100,132,sHeaderColors,COMPOUND_STRING("L/R: pages"));
    SightingsText(FONT_SMALL,8,144,sHeaderColors,
        used?COMPOUND_STRING("D-pad: choose   A: notes   B: back"):COMPOUND_STRING("B: back"));
    CopyWindowToVram(0,COPYWIN_FULL);
}

static void SightingsRun(void)
{
    if (IsDma3ManagerBusyWithBgCopy()) return;
    if (JOY_NEW(B_BUTTON))
    {
        if (sSightingsNote)
        {
            sSightingsNote=0;
            DrawSightings();
            return;
        }
        FreeAllWindowBuffers();
        SetVBlankCallback(NULL);
        SetMainCallback2(CB2_ReturnToFieldWithOpenMenu);
        return;
    }
    if (sSightingsNote) return;
    unsigned used=sSightingsCount-sSightingsPage*ATLAS_SIGHTINGS_PER_PAGE;
    if (used>ATLAS_SIGHTINGS_PER_PAGE) used=ATLAS_SIGHTINGS_PER_PAGE;
    if (JOY_NEW(A_BUTTON) && sSightingsSelection<used)
    {
        sSightingsNote=1;
        DrawSightings();
        return;
    }
    bool previous=JOY_REPEAT(L_BUTTON)!=0, next=JOY_REPEAT(R_BUTTON)!=0;
    if (previous!=next)
    {
        u16 page=AtlasSightings_MovePage(sSightingsPage,sSightingsCount,next?1:-1);
        if (page!=sSightingsPage)
        {
            sSightingsPage=page;
            sSightingsSelection=0;
            DrawSightings();
        }
        return;
    }
    int dx=!!JOY_REPEAT(DPAD_RIGHT)-!!JOY_REPEAT(DPAD_LEFT);
    int dy=!!JOY_REPEAT(DPAD_DOWN)-!!JOY_REPEAT(DPAD_UP);
    unsigned cell=AtlasSightings_MoveCell(used,sSightingsSelection,dx,dy);
    if (cell!=sSightingsSelection)
    {
        sSightingsSelection=cell;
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
    sSightingsSelection=sSightingsNote=0;
    sSightingsCount=gSaveBlock1Ptr?GetNationalPokedexCount(FLAG_GET_SEEN):0;
    DrawSightings();
    ShowBg(0);
    SetVBlankCallback(SightingsVBlank);
    SetMainCallback2(SightingsRun);
}
