"""Host-only regression of the real health overlay and sprite queue functions.

Extract the native C bodies unchanged, compile against minimal sprite/VRAM
and actor/encounter adapters, and use the real AtlasVitals implementation.
This tests admission and receipt semantics, not ARM layout, rendering or
native sprite teardown while jobs are pending. The native tour is separate.
"""
import argparse
import os
from pathlib import Path
import re
import subprocess
import tempfile

ROOT = Path(__file__).resolve().parents[2]
parser = argparse.ArgumentParser(description=__doc__)
parser.add_argument("--source-root", type=Path, default=ROOT,
                    help="Exact source revision for matched baseline replay")
args = parser.parse_args()
root = args.source_root.resolve()


def function(path, declaration):
    source = path.read_text()
    start = source.index(declaration + "\n{")
    brace = source.index("{", start)
    depth = 1
    end = brace + 1
    while depth:
        depth += (source[end] == "{") - (source[end] == "}")
        end += 1
    return source[start:end]


renderer = root / "src/atlas_duel_bar.c"
queue = root / "src/sprite.c"
behavior = root / "src/atlas_behavior.c"
capacity = re.search(r"^#define MAX_SPRITE_COPY_REQUESTS (\d+)$",
                     queue.read_text(), re.M).group(1)
# Use the real queue capacity/record definition, not a duplicated queue model.
record = re.search(r"struct SpriteCopyRequest\s*\{[^}]*\};",
                   queue.read_text()).group(0)
prefix = r"""
#include <assert.h>
#include <stdint.h>
#include <stdbool.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "atlas_vitals.h"
typedef uint8_t u8, bool8;
typedef uint16_t u16;
typedef uint32_t u32;
enum { FALSE=0, TRUE=1, TILE_SIZE_4BPP=32, ATLAS_BAR_TAG=0x8005, DUEL_WINDUP=2 };
struct SpriteFrameImage { const u8 *data; u16 size; bool8 relativeFrames; };
struct OamData { unsigned tileNum, paletteNum; };
struct Sprite {
    struct OamData oam;
    int16_t data[8], x, y, x2, y2;
    int8_t centerToCornerVecY;
    bool inUse, invisible;
};
struct ObjectEvent { unsigned spriteId; };
struct SpawnKey { unsigned life; };
struct Slot { struct SpawnKey key; };
struct AtlasActorRuntime { struct Slot slots[3]; };
struct Action { unsigned phase; };
struct Handle { unsigned slot; };
struct AtlasDuel {
    struct Handle pair[2]; struct Action action[2];
    struct { struct Action action; } support;
};
static struct Sprite gSprites[2];
static struct ObjectEvent actor = {0};
static struct AtlasActorRuntime roster;
static struct AtlasDuel duel;
static struct AtlasVitals health;
static bool8 bound, encounter, supporting;
static unsigned exactSlot=1;
static u32 exactGeneration=0xfedc9876;
static unsigned frees, paletteFrees, healthReads, checks;
static u8 vram[1024*TILE_SIZE_4BPP];
#define OBJ_VRAM0 (vram)
#define CpuCopy16(src,dest,size) memcpy((dest),(src),(size))
static u8 pixels[25][64];
static struct SpriteFrameImage sFrames[25];
static struct ObjectEvent *AtlasBehavior_Owner(unsigned slot,u32 generation)
{
    return bound && slot==exactSlot && generation==exactGeneration ? &actor : NULL;
}
static struct AtlasActorRuntime *AtlasActorRuntime_PeekRoster(void) { return &roster; }
static struct AtlasVitals AtlasDuel_Health(struct SpawnKey *key)
{
    assert(key==&roster.slots[exactSlot].key);
    ++healthReads;
    return health;
}
static struct AtlasDuel *AtlasField_Encounter(unsigned slot)
{
    assert(slot==exactSlot);
    return encounter ? &duel : NULL;
}
static bool8 AtlasCombat_Supporting(struct AtlasDuel *d,unsigned slot)
{
    assert(d==&duel && slot==exactSlot); return supporting;
}
static bool8 AtlasDuel_Shot(unsigned slot,u32 gen,int*x,int*y,unsigned*frame)
{
    (void)slot; (void)gen; (void)x; (void)y; (void)frame; abort();
}
static void DestroySprite(struct Sprite *sprite) { sprite->inUse=false; ++frees; }
static u16 GetSpritePaletteTagByPaletteNum(u8 pal) { return pal==2 ? ATLAS_BAR_TAG : 0; }
static void FieldEffectFreePaletteIfUnused(u8 pal) { assert(pal==2); ++paletteFrees; }
"""
queue_data = f"""
#define MAX_SPRITE_COPY_REQUESTS {capacity}
{record}
static bool8 sShouldProcessSpriteCopyRequests;
static u8 sSpriteCopyRequestCount;
static struct SpriteCopyRequest sSpriteCopyRequests[MAX_SPRITE_COPY_REQUESTS];
"""
functions = [
    function(queue, "bool8 TryRequestSpriteFrameImageCopy(u16 index, u16 tileNum, const struct SpriteFrameImage *images)"),
    function(queue, "void RequestSpriteFrameImageCopy(u16 index, u16 tileNum, const struct SpriteFrameImage *images)"),
    function(queue, "void ProcessSpriteCopyRequests(void)"),
    function(behavior, "bool8 AtlasDuel_Bar(unsigned slot, u32 generation, struct AtlasVitals *v, bool8 *charging)"),
    function(renderer, "static void UpdateOverlay(struct Sprite *sprite, bool8 shot)"),
    function(renderer, "static void SpriteCB_AtlasHealth(struct Sprite *sprite)"),
]
body = r"""
#define CHECK(c) do { ++checks; if (!(c)) { \
    fprintf(stderr, "%s:%d failure: %s [hp=%u progress=%u marker=%d queue=%u]\n", \
            __FILE__,__LINE__,#c,health.hp,health.progress,gSprites[1].data[3],sSpriteCopyRequestCount); \
    exit(1); } } while (0)
static struct Sprite *bar(void) { return &gSprites[1]; }
static void drain(void)
{
    sShouldProcessSpriteCopyRequests=TRUE;
    ProcessSpriteCopyRequests();
    CHECK(!sSpriteCopyRequestCount && !sShouldProcessSpriteCopyRequests);
}
static void fill(unsigned n,unsigned old)
{
    for(unsigned i=0;i<n;i++)
        CHECK(TryRequestSpriteFrameImageCopy(old,bar()->oam.tileNum,sFrames));
}
static int rendered(unsigned frame)
{
    return !memcmp(vram+32*bar()->oam.tileNum,pixels[frame],64);
}
static void init(unsigned old)
{
    assert(!sSpriteCopyRequestCount);
    memset(gSprites,0,sizeof gSprites);
    gSprites[0]=(struct Sprite){.x=120,.y=104,.x2=3,.y2=-2,.centerToCornerVecY=-16,.inUse=true};
    gSprites[1]=(struct Sprite){.oam={186,2},.inUse=true,.data={1,0x9876,0xfedc,old}};
    roster.slots[1].key.life=exactGeneration;
    frees=paletteFrees=healthReads=0;
    bound=true; encounter=true; supporting=false; duel.pair[1].slot=1;
    fill(1,old); drain(); CHECK(rendered(old));
}
static void transition(struct AtlasVitals desired,unsigned frame,unsigned old)
{
    CHECK(old!=frame);
    init(old); health=desired;
    struct AtlasVitals before=health;
    // Saturate the actual queue with valid copies of the old image.
    fill(MAX_SPRITE_COPY_REQUESTS,old);
    CHECK(!TryRequestSpriteFrameImageCopy(frame,bar()->oam.tileNum,sFrames));
    for(unsigned retry=0;retry<3;retry++) {
        SpriteCB_AtlasHealth(bar());
        CHECK(bar()->data[3]==(int)old && rendered(old) &&
              sSpriteCopyRequestCount==MAX_SPRITE_COPY_REQUESTS);
        CHECK(bar()->inUse && !memcmp(&before,&health,sizeof health));
    }
    drain();
    SpriteCB_AtlasHealth(bar());
    CHECK(bar()->data[3]==(int)frame && sSpriteCopyRequestCount==1 && rendered(old));
    // Receipt means accepted, not necessarily copied yet; skip redundant
    // requests until actual native publication.
    SpriteCB_AtlasHealth(bar()); CHECK(sSpriteCopyRequestCount==1);
    drain(); CHECK(rendered(frame));
    SpriteCB_AtlasHealth(bar());
    CHECK(!sSpriteCopyRequestCount && rendered(frame) && !memcmp(&before,&health,sizeof health));
    CHECK(bar()->x==120 && bar()->x2==3 && bar()->y==94 && bar()->y2==-2);
}
int main(void)
{
    for(unsigned frame=0;frame<25;frame++) {
        // Distinct synthetic image bytes; no real game art in this adapter.
        memset(pixels[frame],(int)(frame+1),64);
        sFrames[frame]=(struct SpriteFrameImage){pixels[frame],64,FALSE};
    }
    transition((struct AtlasVitals){.hp=4},4,8); // exact observed native failure
    unsigned cases=1;
    for(unsigned hp=1;hp<=ATLAS_FIELD_MAX_HP;hp++) {
        transition((struct AtlasVitals){.hp=hp},hp,(hp==12)?11:12); ++cases;
    }
    // Gray reserve at every reachable progress second (including full
    // gray, before the first yellow HP returns).
    for(unsigned p=0;p<=ATLAS_GRAY_CAPACITY*ATLAS_GRAY_SECONDS+ATLAS_HP_SECONDS;p++) {
        struct AtlasVitals desired={.hp=0,.progress=p};
        unsigned gray=p<=5?24:24-(p-5+9)/10;
        unsigned frame=gray==24?0:13+gray/2;
        CHECK(AtlasVitals_Gray(desired)==gray);
        transition(desired,frame,12); ++cases;
    }
    // One slot left: exact boundary admits the new bar as last job.
    init(8); health=(struct AtlasVitals){.hp=4};
    fill(MAX_SPRITE_COPY_REQUESTS-1,8);
    SpriteCB_AtlasHealth(bar());
    CHECK(bar()->data[3]==4 && sSpriteCopyRequestCount==MAX_SPRITE_COPY_REQUESTS);
    drain(); CHECK(rendered(4));
    // If health changes again during sustained pressure, publish newest
    // desired frame, not the earlier rejected one.
    init(8); health=(struct AtlasVitals){.hp=4};
    fill(MAX_SPRITE_COPY_REQUESTS,8);
    SpriteCB_AtlasHealth(bar()); CHECK(bar()->data[3]==8);
    health.hp=2; SpriteCB_AtlasHealth(bar()); CHECK(bar()->data[3]==8);
    drain(); SpriteCB_AtlasHealth(bar()); CHECK(sSpriteCopyRequestCount==1);
    drain(); CHECK(bar()->data[3]==2 && rendered(2));
    // Rejection persists until correct lifetime/eligibility, including
    // invalid old generation, detached owner and full HP outside combat.
    for(unsigned control=0;control<3;control++) {
        init(8); health=(struct AtlasVitals){.hp=4};
        fill(MAX_SPRITE_COPY_REQUESTS,8); SpriteCB_AtlasHealth(bar());
        CHECK(bar()->data[3]==8); drain();
        if(control==0) ++bar()->data[1]; // generation differs, same slot
        if(control==1) bound=false;
        if(control==2) { health.hp=12; encounter=false; }
        unsigned reads=healthReads;
        SpriteCB_AtlasHealth(bar());
        CHECK(!bar()->inUse && frees==1 && paletteFrees==1 && !sSpriteCopyRequestCount);
        CHECK(healthReads==reads+(control==2));
    }
    // New/rebound sprite starts with invalid receipt (-1), so even a
    // full queue never makes an unaccepted first image authoritative.
    init(8); health.hp=4; bar()->data[3]=-1;
    fill(MAX_SPRITE_COPY_REQUESTS,8);
    SpriteCB_AtlasHealth(bar()); CHECK(bar()->data[3]==-1);
    drain(); SpriteCB_AtlasHealth(bar()); CHECK(bar()->data[3]==4 && sSpriteCopyRequestCount==1);
    drain(); CHECK(rendered(4));
    gSprites[0].invisible=true; duel.action[1].phase=DUEL_WINDUP;
    bar()->data[4]=7; SpriteCB_AtlasHealth(bar());
    CHECK(bar()->invisible && bar()->y2==-4 && !sSpriteCopyRequestCount);
    supporting=true; duel.support.action.phase=0; SpriteCB_AtlasHealth(bar());
    CHECK(bar()->y2==-2);
    printf("PASS health overlay queue: %u transition cases; %u assertions; retry, capacity, latest state, stale lifetime, full-health hide, rebind, placement and visibility\n",cases,checks);
    return 0;
}
"""
with tempfile.TemporaryDirectory(prefix="atlas-bar-receipt-") as temp:
    path = Path(temp) / "test.c"
    path.write_text(prefix + queue_data + "\n".join(functions) + body)
    exe = Path(temp) / "test"
    subprocess.run([os.environ.get("CC", "cc"), "-std=c99", "-Wall", "-Wextra",
                    "-Werror", "-g", "-O1", "-fsanitize=undefined",
                    "-I" + str(root / "include"), str(path),
                    str(root / "src/atlas_vitals.c"), "-o", str(exe)], check=True)
    subprocess.run([str(exe)], check=True)
