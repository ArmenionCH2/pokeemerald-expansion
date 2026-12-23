#include <assert.h>
#include <stdio.h>
#include "global.h"
#include "atlas_graphics_guard.h"

static void PlanCases(void)
{
    struct AtlasGraphicsPlan p;
    assert(AtlasGraphics_Plan(5,3072,512,700,128,&p));
    assert(p.tiles==112 && p.outputBytes==3072 && p.scratchBytes==1528);
    assert(AtlasGraphics_Plan(6,4096,512,501,91,&p));
    assert(p.tiles==144 && p.scratchBytes==1096);
    assert(AtlasGraphics_Plan(1,12288,2048,1,1,&p));
    assert(p.tiles==448 && !p.scratchBytes);
    assert(AtlasGraphics_Plan(0,3072,512,0,0,&p));
    assert(p.tiles==112 && !p.scratchBytes);
    assert(!AtlasGraphics_Plan(7,3072,512,1,1,&p));
    assert(!p.tiles && !p.outputBytes && !p.scratchBytes);
    assert(!AtlasGraphics_Plan(5,0,512,1,1,&p));
    assert(!AtlasGraphics_Plan(5,3072,0,1,1,&p));
    assert(!AtlasGraphics_Plan(5,3072,96,1,1,&p));
    assert(!AtlasGraphics_Plan(5,3000,512,1,1,&p));
    assert(!AtlasGraphics_Plan(5,3072,512,0,1,&p));
    assert(!AtlasGraphics_Plan(5,3072,512,1,0,&p));
    assert(!AtlasGraphics_Plan(5,3072,512,16384,1,&p));
    assert(!AtlasGraphics_Plan(5,3072,512,1,8192,&p));
    assert(!AtlasGraphics_Plan(5,3072,512,1,1,NULL));
}

static const unsigned Header=16; // ARM MemBlock ABI

/* Model the native first-fit allocator independently. A zero remainder
 * denotes a consumed free block. Intervening allocated blocks separate
 * these free regions, so no merge is needed during the two allocations. */
static unsigned Allocate(unsigned *blocks, unsigned n, unsigned wanted)
{
    wanted=(wanted+3)&~3u;
    for (unsigned i=0;i<n;i++)
    {
        if (blocks[i]<wanted) continue;
        unsigned left=blocks[i]-wanted;
        blocks[i]=left>=2*Header ? left-Header : 0;
        return TRUE;
    }
    return FALSE;
}

static unsigned HeapFits(const unsigned *blocks,unsigned n,unsigned first,unsigned second)
{
    struct AtlasGraphicsHeapProbe p;
    assert(AtlasGraphics_HeapBegin(&p,first,second,Header));
    for(unsigned i=0;i<n;i++) AtlasGraphics_HeapFreeBlock(&p,blocks[i]);
    return AtlasGraphics_HeapFits(&p);
}

static void HeapCases(void)
{
    struct AtlasGraphicsHeapProbe p;
    assert(!AtlasGraphics_HeapBegin(&p,0,4,Header));
    assert(!AtlasGraphics_HeapFits(&p));
    assert(!AtlasGraphics_HeapBegin(&p,0xFFFFFFFF,0,Header));
    assert(!AtlasGraphics_HeapBegin(&p,4,4,0));
    assert(!AtlasGraphics_HeapBegin(NULL,4,4,Header));
    // Earlier block satisfies scratch, later block supplies decoded pixels.
    unsigned separate[]={1604,3072};
    assert(HeapFits(separate,2,3072,1602));
    unsigned combined[]={3072+16+1604};
    assert(HeapFits(combined,1,3072,1602));
    combined[0]-=4;
    assert(!HeapFits(combined,1,3072,1602));
    unsigned outputOnly[]={3072};
    assert(HeapFits(outputOnly,1,3072,0));
    // The allocator consumes a remainder smaller than two headers.
    unsigned absorbed[]={3072+28};
    assert(!HeapFits(absorbed,1,3072,4));
    unsigned exact[]={3072+32};
    assert(HeapFits(exact,1,3072,4));

    // Deterministic exhaustive order-sensitive samples straddling split,
    // alignment and exact-fit boundaries for native-size payloads.
    const unsigned sizes[]={0,4,12,16,24,28,32,340,344,360,1600,1604,1620,
        3068,3072,3076,3100,3104,3412,3420,3424,4672,4688,4692,4092,4096,4100,5192,5208,5212};
    const unsigned pairs[][2]={{3072,342},{3072,1602},{4096,1096},{4096,2},{3072,0}};
    for(unsigned a=0;a<sizeof(sizes)/sizeof(sizes[0]);a++)
        for(unsigned b=0;b<sizeof(sizes)/sizeof(sizes[0]);b++)
            for(unsigned c=0;c<sizeof(sizes)/sizeof(sizes[0]);c++)
                for(unsigned k=0;k<sizeof(pairs)/sizeof(pairs[0]);k++)
                {
                    unsigned blocks[]={sizes[a],sizes[b],sizes[c]};
                    unsigned actual=HeapFits(blocks,3,pairs[k][0],pairs[k][1]);
                    unsigned expected=Allocate(blocks,3,pairs[k][0])&&
                        (!pairs[k][1]||Allocate(blocks,3,pairs[k][1]));
                    assert(actual==expected);
                }
}

static void SheetCases(void)
{
    u16 tags[]={42,43,ATLAS_GRAPHICS_TAG_NONE};
    u16 ranges[][2]={{0,112},{112,144},{999,999}};
    u8 bitmap[128]={0};
    for(unsigned i=0;i<256;i++)bitmap[i/8]|=1u<<(i%8);
    u16 start;
    assert(AtlasGraphics_Sheet(tags,ranges,3,bitmap,0,42,112,&start)==ATLAS_GRAPHICS_READY && start==0);
    assert(AtlasGraphics_Sheet(tags,ranges,3,bitmap,0,43,144,&start)==ATLAS_GRAPHICS_READY && start==112);
    assert(AtlasGraphics_Sheet(tags,ranges,3,bitmap,0,44,112,&start)==ATLAS_GRAPHICS_MISSING && start==0xFFFF);
    assert(AtlasGraphics_Sheet(tags,ranges,3,bitmap,1,42,112,&start)==ATLAS_GRAPHICS_INVALID && start==0xFFFF);
    assert(AtlasGraphics_Sheet(tags,ranges,3,bitmap,0,42,144,&start)==ATLAS_GRAPHICS_INVALID);
    assert(AtlasGraphics_Sheet(tags,ranges,3,bitmap,0,0xFFFF,112,&start)==ATLAS_GRAPHICS_INVALID);
    assert(AtlasGraphics_Sheet(tags,ranges,3,bitmap,0,42,0,&start)==ATLAS_GRAPHICS_INVALID);
    tags[2]=42;
    assert(AtlasGraphics_Sheet(tags,ranges,3,bitmap,0,42,112,&start)==ATLAS_GRAPHICS_INVALID);
    tags[2]=0xFFFF;
    ranges[1][0]=111;
    assert(AtlasGraphics_Sheet(tags,ranges,3,bitmap,0,42,112,&start)==ATLAS_GRAPHICS_INVALID);
    ranges[1][0]=112;
    bitmap[0]&=~1u;
    assert(AtlasGraphics_Sheet(tags,ranges,3,bitmap,0,42,112,&start)==ATLAS_GRAPHICS_INVALID);
    bitmap[0]|=1;
    ranges[0][0]=1000;
    assert(AtlasGraphics_Sheet(tags,ranges,3,bitmap,0,42,112,&start)==ATLAS_GRAPHICS_INVALID);
    ranges[0][0]=0;
    assert(AtlasGraphics_Sheet(tags,ranges,3,bitmap,0,42,112,NULL)==ATLAS_GRAPHICS_INVALID);
    assert(AtlasGraphics_Sheet(tags,ranges,3,bitmap,0,42,112,&start)==ATLAS_GRAPHICS_READY && start==0);
}

static void PaletteAndReceiptCases(void)
{
    u16 tags[16];
    for(unsigned i=0;i<16;i++)tags[i]=0x4000+i;
    u8 palette;
    // Cache hit continues to work with zero spare palette slots.
    assert(AtlasGraphics_Palette(tags,0,0x4005,&palette)==ATLAS_GRAPHICS_READY && palette==5);
    assert(AtlasGraphics_Palette(tags,0,0x4444,&palette)==ATLAS_GRAPHICS_MISSING && palette==0xFF);
    assert(AtlasGraphics_Palette(tags,6,0x4005,&palette)==ATLAS_GRAPHICS_MISSING);
    tags[6]=0x4005;
    assert(AtlasGraphics_Palette(tags,0,0x4005,&palette)==ATLAS_GRAPHICS_INVALID && palette==0xFF);
    assert(AtlasGraphics_Palette(tags,17,0x4005,&palette)==ATLAS_GRAPHICS_INVALID);
    assert(AtlasGraphics_Palette(tags,0,0xFFFF,&palette)==ATLAS_GRAPHICS_INVALID);

    struct AtlasGraphicsReceipt p={.sheetTag=42,.sheetStart=0,.sheetTiles=112,
        .paletteTag=0x4005,.palette=5};
    assert(!AtlasGraphics_ReleaseSheet(&p,42,0,112));
    assert(!AtlasGraphics_ReleasePalette(&p,0x4005,5));
    p.newSheet=p.newPalette=TRUE;
    assert(AtlasGraphics_ReleaseSheet(&p,42,0,112));
    assert(AtlasGraphics_ReleasePalette(&p,0x4005,5));
    assert(!AtlasGraphics_ReleaseSheet(&p,43,0,112));
    assert(!AtlasGraphics_ReleaseSheet(&p,42,1,112));
    assert(!AtlasGraphics_ReleaseSheet(&p,42,0,144));
    assert(!AtlasGraphics_ReleasePalette(&p,0x4006,5));
    assert(!AtlasGraphics_ReleasePalette(&p,0x4005,6));
    assert(!AtlasGraphics_ReleasePalette(&p,0x4005,0xFF));
    // These checks authorize only an exact newly introduced resource; the
    // native caller still must prove it has no living sprite references.
}

int main(void)
{
    PlanCases();
    HeapCases();
    SheetCases();
    PaletteAndReceiptCases();
    puts("PASS: native OBJ preflight model, shared cache receipts and exact heap fit");
}
