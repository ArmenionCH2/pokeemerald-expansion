"""Execute the actual map marker and footer source with read-only host receipts."""
from pathlib import Path
import os
import subprocess
import tempfile

root = Path(__file__).resolve().parents[2]
src = (root / "src/atlas_map.c").read_text()


def extract(signature):
    start = src.index(signature)
    brace = src.index("{", start)
    depth, end = 1, brace + 1
    while depth:
        depth += (src[end] == "{") - (src[end] == "}")
        end += 1
    return src[start:end]


functions = "\n".join(extract(signature) for signature in (
    "static s32 Wrap(", "static bool8 LocalCave(", "static s32 RelativeX(",
    "static bool8 Project(", "static void Marker(", "static void CurrentPoint(",
    "static bool8 SameLayer(", "static bool8 KnownCaveLadder(",
    "static bool8 KnownCaveLadderCursor(", "static void DrawCaveLadder(",
    "static void DrawFooter(", "static void DrawMarkers(",
))
# Subtitle is only chosen in the actual old cave-local Draw branch. The
# native observer verifies actual font pixels instead of simulating a font.
assert "LocalCave()?(KnownCaveLadderCursor(state)?sLadderApproach:sCaveName)" in src
assert 'sLadderApproach[] = _("Ladder approach")' in src

fixture = r'''
#include <assert.h>
#include <stdint.h>
#include <stdbool.h>
#include <string.h>
#include <stdio.h>
#include <stdlib.h>
typedef uint8_t u8,bool8;
typedef uint16_t u16;
typedef uint32_t u32;
typedef int32_t s32;
#define TRUE 1
#define FALSE 0
#define WIDTH 56
#define HEIGHT 25
#define TOP 28
#define ATLAS_WORLD_WIDTH 40075000
#define ATLAS_CAVE_ENTRY_X 10
#define ATLAS_CAVE_ENTRY_Y 2
#define ATLAS_MAP_PIN_COUNT 4
#define ATLAS_PIN_NONE 255
#define PIXEL_FILL(c) ((c)|((c)<<4))
#define COMPOUND_STRING(s) ((const u8 *)(s))
#define FONT_SMALL 0
#define TEXT_SKIP_DRAW 0
#define ITEM_NONE 0
#define LAYER_TERRAIN 0
#define ATLAS_GEO_SWIM_NS 50
#define STR_CONV_MODE_LEFT_ALIGN 0
enum { ATLAS_DISCOVERY_SURFACE, ATLAS_DISCOVERY_UNDERWATER, ATLAS_DISCOVERY_CAVE };
enum AtlasDiscoveryStatus { ATLAS_DISCOVERY_UNKNOWN, ATLAS_DISCOVERY_COARSE, ATLAS_DISCOVERY_EXACT };
enum { ATLAS_MAP_GUIDE_DIRECT, ATLAS_MAP_GUIDE_ENTRANCE, ATLAS_MAP_GUIDE_OTHER_LAYER, ATLAS_MAP_GUIDE_OTHER_CAVE, ATLAS_MAP_GUIDE_RETURN };
#define ATLAS_MAP_BEARING_HERE 8
struct AtlasMapPin {s32 x,y,caveX,caveY;u8 layer;};
struct AtlasMapGuide {s32 dx,dy;u32 distance;u8 bearing,status;};
struct AtlasSaveState {u32 canary[4];};
struct Save3 {struct AtlasSaveState atlas;} save3={{ {1,2,3,4} }},*gSaveBlock3Ptr=&save3;
struct Save1 {u16 registeredItem;} save1,*gSaveBlock1Ptr=&save1;
struct AtlasGeoResult {s32 x,y;u8 type;int distance;} gAtlasGeoResult;
struct AtlasCell {u32 dummy;};
static u8 sAdminView,sDiscoveryLayer,sCaveOverview,sAtlasMapZoom,sPinPanel,sAtlasMapLayer,sPinAction;
static s32 sAtlasMapCursorX,sAtlasMapCursorY,sCaveX,sCaveY;
static const u32 sScales[]={1,4,20,100,1000,10000,100000,800120};
static const u8 *sActionMsg;
static const u8 *sPinActions[]={COMPOUND_STRING("Set / guide pin")};
static const u8 *sLegends[]={COMPOUND_STRING("Terrain"),COMPOUND_STRING("Admin legend")};
static const u8 *sBearingNames[]={COMPOUND_STRING("N"),COMPOUND_STRING("NE"),COMPOUND_STRING("E"),COMPOUND_STRING("SE"),COMPOUND_STRING("S"),COMPOUND_STRING("SW"),COMPOUND_STRING("W"),COMPOUND_STRING("NW"),COMPOUND_STRING("Here")};
static const u8 *sWeather[]={COMPOUND_STRING("Clear")};
static const u8 sPinHelp[]="Up/Down select  A choose  B cancel",sAdminHelp[]="Admin help",sHelp[]="Ordinary map help",sColors[]={0,1,0};
static struct AtlasMapPin live,pins[4];
static bool8 valid[4],guideAvailable;
static u8 selected;
static struct AtlasMapGuide guide;
static enum AtlasDiscoveryStatus result;
static unsigned queryCalls,currentCalls,drawCalls;
static u8 canvas[160][224],expected[160][224];
static char footer[64],help[64];
static bool8 AtlasWorld_GetCavePosition(s32 *a,s32 *b,s32 *x,s32 *y)
{
    currentCalls++;
    if(live.layer!=ATLAS_DISCOVERY_CAVE)return FALSE;
    *a=live.caveX;*b=live.caveY;*x=live.x;*y=live.y;return TRUE;
}
static bool8 AtlasSwim_Submerged(void){return live.layer==ATLAS_DISCOVERY_UNDERWATER;}
static void AtlasWorld_GetPosition(s32 *x,s32 *y){*x=live.x;*y=live.y;}
static bool8 AtlasWorld_InCave(void){return live.layer==ATLAS_DISCOVERY_CAVE;}
static enum AtlasDiscoveryStatus AtlasState_Query(const struct AtlasSaveState *state,u8 layer,s32 x,s32 y,s32 a,s32 b)
{
    assert(state==&save3.atlas && layer==ATLAS_DISCOVERY_CAVE && x==10 && y==2 && a==sCaveX && b==sCaveY);
    queryCalls++;return result;
}
static int AtlasTerrain_FloorDiv(int x,int n){assert(n>0);int q=x/n;return q-(x%n<0);}
static void FillWindowPixelRect(u8 w,u8 fill,unsigned x,unsigned y,unsigned width,unsigned height)
{
    assert(w==0&&x+width<=224&&y+height<=160);
    drawCalls++;for(unsigned i=y;i<y+height;i++) memset(canvas[i]+x,fill&15,width);
}
static bool8 AtlasMapNav_Get(const struct AtlasSaveState *state,u8 slot,struct AtlasMapPin *p)
{
    assert(state==&save3.atlas&&slot<4);
    if(!valid[slot])return FALSE;
    *p=pins[slot];return TRUE;
}
static u8 AtlasMapNav_Selected(const struct AtlasSaveState *state){assert(state==&save3.atlas);return selected;}
static bool8 AtlasMapNav_Guide(const struct AtlasSaveState *state,const struct AtlasMapPin *p,struct AtlasMapGuide *out)
{
    assert(state==&save3.atlas&&p->layer==live.layer);
    if(!guideAvailable)return FALSE;
    *out=guide;return TRUE;
}
static int CrossingProgress(s32 x,s32 y){(void)x;(void)y;return -1;}
static void AtlasTerrain_Sample(s32 x,s32 y,struct AtlasCell *cell){(void)x;(void)y;(void)cell;assert(0);}
static u8 AtlasWeather_Regional(struct AtlasSaveState *state,s32 x,s32 y){(void)state;(void)x;(void)y;assert(0);return 0;}
static u8 *StringCopy(u8 *d,const u8 *s){strcpy((char *)d,(const char *)s);return d+strlen((const char *)s);}
static unsigned StringLength(const u8 *s){return strlen((const char *)s);}
static u8 *ConvertIntToDecimalStringN(u8 *d,int n,int mode,int digits)
{(void)mode;(void)digits;return d+sprintf((char *)d,"%d",n);}
static void AddTextPrinterParameterized3(u8 w,u8 font,unsigned x,unsigned y,const u8 *colors,u8 speed,const u8 *s)
{
    assert(w==0&&font==FONT_SMALL&&x==0&&colors==sColors&&speed==TEXT_SKIP_DRAW&&(y==132||y==144));
    assert(strlen((const char*)s)<64);strcpy(y==132?footer:help,(const char *)s);
}
''' + functions + r'''
static void Default(void)
{
    sAdminView=0;sDiscoveryLayer=ATLAS_DISCOVERY_CAVE;sCaveOverview=0;sAtlasMapZoom=0;
    sAtlasMapCursorX=10;sAtlasMapCursorY=2;sCaveX=100;sCaveY=-50;
    live=(struct AtlasMapPin){16,14,100,-50,ATLAS_DISCOVERY_CAVE};result=ATLAS_DISCOVERY_EXACT;
    sPinPanel=sAtlasMapLayer=sPinAction=0; sActionMsg=NULL;save1.registeredItem=ITEM_NONE;
    selected=ATLAS_PIN_NONE;guideAvailable=0;memset(valid,0,sizeof valid);
    queryCalls=currentCalls=drawCalls=0;memset(canvas,6,sizeof canvas);memset(expected,6,sizeof expected);
    memset(footer,0,sizeof footer);memset(help,0,sizeof help);
}
static void Rect(int x,int y,int w,int h,u8 c)
{assert(x>=0&&y>=0&&x+w<=224&&y+h<=160);for(int i=y;i<y+h;i++)memset(expected[i]+x,c,w);}
static void AssertSave(void)
{assert(save3.atlas.canary[0]==1&&save3.atlas.canary[1]==2&&save3.atlas.canary[2]==3&&save3.atlas.canary[3]==4);}
static void Rails(int x,int y)
{Rect(x,y,1,4,5);Rect(x+3,y,1,4,5);Rect(x+1,y+1,2,1,5);}
static unsigned matrix(void)
{
    unsigned n=0;
    for(unsigned admin=0;admin<2;admin++)for(unsigned layer=0;layer<3;layer++)
    for(unsigned overview=0;overview<2;overview++)for(unsigned zoom=0;zoom<8;zoom++)
    for(unsigned liveLayer=0;liveLayer<3;liveLayer++)for(unsigned dx=0;dx<2;dx++)for(unsigned dy=0;dy<2;dy++)
    for(unsigned status=0;status<3;status++) {
        Default();sAdminView=admin;sDiscoveryLayer=layer;sCaveOverview=overview;sAtlasMapZoom=zoom;
        live.layer=liveLayer;live.caveX+=dx;live.caveY+=dy;result=status;
        bool qualified=!admin&&layer==ATLAS_DISCOVERY_CAVE&&!overview&&!zoom&&liveLayer==ATLAS_DISCOVERY_CAVE&&!dx&&!dy;
        bool intended=qualified&&status==ATLAS_DISCOVERY_EXACT;
        assert(KnownCaveLadder(&save3.atlas,&live)==intended&&queryCalls==qualified);
        queryCalls=0;assert(KnownCaveLadderCursor(&save3.atlas)==intended&&queryCalls==qualified&&currentCalls==1);
        queryCalls=currentCalls=0;sAtlasMapCursorY=1;
        assert(!KnownCaveLadderCursor(&save3.atlas)&&!queryCalls&&!currentCalls);
        sAtlasMapCursorY=2;DrawCaveLadder(&save3.atlas,&live);
        assert(queryCalls==qualified&&drawCalls==(intended?3:0));
        if(intended)Rails(112,76);
        assert(!memcmp(expected,canvas,sizeof canvas));AssertSave();n++;
    }
    return n;
}
static unsigned render(void)
{
    unsigned n=0;
    // Exact marker at viewport edges, including out-of-view cases.
    for(unsigned y=0;y<20;y++)for(unsigned x=0;x<20;x++){
        Default();sAtlasMapCursorX=x;sAtlasMapCursorY=y;
        int px=10-(int)x+28,py=2-(int)y+12;DrawCaveLadder(&save3.atlas,&live);
        bool in=px>=0&&px<56&&py>=0&&py<25;assert(drawCalls==(in?3:0));
        if(in)Rails(px*4,28+py*4);
        assert(!memcmp(expected,canvas,sizeof canvas));AssertSave();n++;
    }
    // Actual DrawMarkers overlays pins/player; retain central mark and
    // selected corners, with rails still visible and no surrounding edits.
    for(unsigned at=0;at<2;at++)for(unsigned pin=0;pin<3;pin++)for(unsigned status=0;status<3;status++){
        Default();result=status;
        if(at){live.x=10;live.y=2;}
        if(pin){valid[0]=1;pins[0]=(struct AtlasMapPin){10,2,100,-50,ATLAS_DISCOVERY_CAVE};selected=pin==2?0:ATLAS_PIN_NONE;}
        DrawMarkers();
        if(status==ATLAS_DISCOVERY_EXACT)Rails(112,76);
        if(pin){Rect(113,77,2,2,10);if(pin==2){Rect(112,76,1,1,10);Rect(115,76,1,1,10);Rect(112,79,1,1,10);Rect(115,79,1,1,10);}}
        if(at)Rect(113,77,2,2,8);else Rect(137,125,2,2,8);
        // Existing white cursor segment is drawn last, even on the ladder.
        Rect(112,78,1,3,1);assert(!memcmp(expected,canvas,sizeof canvas));AssertSave();n++;
    }
    return n;
}
static void footerCases(void)
{
    Default();DrawFooter();assert(!strcmp(footer,"Gold: you  Cream: pins  Rails: exit")&&!strcmp(help,(const char *)sHelp));
    Default();result=ATLAS_DISCOVERY_UNKNOWN;DrawFooter();assert(!strcmp(footer,"Gold: you  Cream: pins  Gray: archive"));
    Default();live.caveY++;DrawFooter();assert(!strcmp(footer,"Gold: you  Cream: pins  Gray: archive")&&!queryCalls);
    Default();sAtlasMapZoom=1;DrawFooter();assert(!strcmp(footer,"Gold: you  Cream: pins  Gray: archive")&&!queryCalls);
    Default();sCaveOverview=1;DrawFooter();assert(!strcmp(footer,"Gold: you  Cream: pins  Gray: archive")&&!queryCalls);
    Default();guideAvailable=1;guide=(struct AtlasMapGuide){-6,-12,13,7,ATLAS_MAP_GUIDE_DIRECT};selected=1;
    DrawFooter();assert(!strcmp(footer,"Guide NW 13 tiles - Field SEL")&&!queryCalls);
    save1.registeredItem=1;DrawFooter();assert(!strcmp(footer,"Guide NW 13 tiles")&&!queryCalls);
    guide.status=ATLAS_MAP_GUIDE_RETURN;DrawFooter();assert(!strcmp(footer,"Exit NW 13 tiles")&&!queryCalls);
    guide.distance=1;DrawFooter();assert(!strcmp(footer,"Exit NW 1 tile")&&!queryCalls);
    guide.bearing=ATLAS_MAP_BEARING_HERE;DrawFooter();assert(!strcmp(footer,"Ladder: walk up")&&!queryCalls);
    guide.status=ATLAS_MAP_GUIDE_OTHER_CAVE;DrawFooter();assert(!strcmp(footer,"Guide: leave cave first")&&!queryCalls);
    guide.status=ATLAS_MAP_GUIDE_OTHER_LAYER;DrawFooter();assert(!strcmp(footer,"Guide: change layer")&&!queryCalls);
    Default();sActionMsg=COMPOUND_STRING("Pin remembered - guide unchanged");DrawFooter();assert(!strcmp(footer,(const char *)sActionMsg)&&!queryCalls);
    Default();sPinPanel=1;DrawFooter();assert(!strcmp(footer,"Pin: Set / guide pin")&&!strcmp(help,(const char*)sPinHelp)&&!queryCalls);
    AssertSave();
}
int main(void)
{
    unsigned m=matrix(),r=render();footerCases();
    printf("PASS actual cave-ladder UI source: %u eligibility/cursor cases, %u raster/precedence/projection checks, 14 footer scenarios; exact save unchanged\n",m,r);
    return 0;
}
'''
with tempfile.TemporaryDirectory(prefix="cave-ladder-") as temp:
    path = Path(temp)
    (path / "fixture.c").write_text(fixture)
    command = [os.environ.get("CC", "cc"), "-std=c99", "-O1", "-g", "-Wall",
               "-Wextra", "-Werror", "-Wno-unused-parameter",
               "-fsanitize=address,undefined", "-fno-omit-frame-pointer",
               str(path / "fixture.c"), "-o", str(path / "fixture")]
    subprocess.run(command, check=True)
    subprocess.run([str(path / "fixture")], check=True)
