/* Exhaustive contract for the Gen46 resident seabed slots.  Actual
 * stream/collision and native VRAM qualification are separate contracts. */
#include "global.h"
#include "atlas_bed_art.h"
#include <assert.h>
#include <stdio.h>

static unsigned Pixel(unsigned glyph,unsigned x,unsigned y)
{
    return (gAtlasBedTiles46[glyph*8+y]>>(4*x))&15;
}
static void CheckPalette(unsigned glyph,unsigned bank)
{
    for(unsigned y=0;y<8;y++)
        for(unsigned x=0;x<8;x++)
        {
            unsigned pixel=Pixel(glyph,x,y);
            // Native unused palette entries are marked magenta; solid
            // or open terrain must never accidentally sample them.
            assert(gAtlasUnderwaterPalettes40[(bank-6)*16+pixel]!=0x7C1F);
        }
}
int main(void)
{
    unsigned choices=0;
    for(unsigned i=0;i<ATLAS_BED40_TILE_COUNT;i++)
    {
        assert((gAtlasBedWords46[i]&1023)==ATLAS_BED40_FIRST_TILE+i);
        assert((gAtlasBedWords40[i]&1023)==ATLAS_BED40_FIRST_TILE+i);
        CheckPalette(i,gAtlasBedWords46[i]>>12);
        if(i<4)CheckPalette(i,10);
        if(i>=24 && i<28)CheckPalette(i,8);
    }
    for(unsigned walls=0;walls<16;walls++)
        for(unsigned q=0;q<4;q++)
        {
            // Independent explicit cardinal geometry; ignore diagonals.
            unsigned vertical=q<2?1:4,side=q%2?2:8;
            unsigned expected=(walls&vertical)
              ? ((walls&side)?32+q:12+q)
              : ((walls&side)?8+q:16+q);
            unsigned g=AtlasBed46_WallGlyph(walls,q);
            assert(g==expected);
            assert(g>=8 && (g<20 || g>=32));
            assert(!(gAtlasBedWords46[g]&0x0C00)); // no vertical reflection
            assert((gAtlasBedWords46[g]>>12)==11);
            assert(AtlasBed46_WallGlyph(walls|0xF0,q)==g);
            for(unsigned substrate=0;substrate<3;substrate++)
                assert(AtlasBed46_FloorGlyph(substrate,q)<4);
            choices|=1u<<(g>=32?12+g-32:g-8);
        }
    // Full lamp-lit rock vs dark open floor must be visually different;
    // the old 232 cliff glyph is no longer selected as open stone.
    for(unsigned i=0;i<4;i++)
    {
        assert((gAtlasBedWords46[i]>>12)==11);
        unsigned pixelDifferences=0;
        for(unsigned y=0;y<8;y++)
            for(unsigned x=0;x<8;x++)
                pixelDifferences += Pixel(i,x,y)!=Pixel(32+i,x,y);
        assert(pixelDifferences>32);
    }
    assert((gAtlasBedWords46[ATLAS_BED46_ABYSS]>>12)==9);
    unsigned weeds=0;
    for(unsigned q=0;q<4;q++)
        for(unsigned y=0;y<8;y++)
            for(unsigned x=0;x<8;x++)
            {
                assert(Pixel(ATLAS_BED46_WEED+q,x,y)!=0);
                weeds+=Pixel(ATLAS_BED46_WEED+q,x,y)==8;
            }
    assert(weeds==128); // exact opaque native frame; half the source is background
    assert(choices==0xFFFF);
    // Gen47 reuses the identical 36 native graphics, including middle
    // and dark native palettes for the actual walkable low shelves.
    // Exhaust all actual solid-support masks and second-ring masks.
    unsigned deepFaces=0,darkFaces=0,deepSediment=0,abyss=0;
    for(unsigned walls=0;walls<16;walls++)
        for(unsigned far=0;far<16;far++)
            for(unsigned q=0;q<4;q++)
            {
                unsigned palette;
                unsigned g=AtlasBed47_DeepGlyph(walls,far,q,&palette);
                unsigned vertical=q<2?1:4,side=q%2?2:8;
                unsigned v=(walls&vertical)!=0,h=(walls&side)!=0;
                if(v||h)
                {
                    unsigned oriented=q^(v?2:0)^(h?1:0);
                    assert(g==(v?(h?16:8):12)+oriented);
                    assert(palette==10);
                    deepFaces++;
                }
                else if(walls)
                {
                    unsigned outerV=(walls&(q<2?4:1))!=0;
                    unsigned outerH=(walls&(q%2?8:2))!=0;
                    assert(g==(outerV?(outerH?16:8):12)+q);
                    assert(palette==9);
                    darkFaces++;
                }
                else if(far&(vertical|side))
                {
                    assert(g==2+(unsigned)(q==1||q==2));
                    assert(palette==9);
                    deepSediment++;
                }
                else
                {
                    assert(g==ATLAS_BED46_ABYSS && palette==9);
                    abyss++;
                }
                CheckPalette(g,palette);
                assert(palette!=11 && g<20);
            }
    assert(deepFaces==768 && darkFaces==192 && deepSediment==48 && abyss==16);
    puts("PASS Gen47 1024 deep shelf support masks/quadrants, native mid/dark palette safety and open abyss fallback");
    puts("PASS Gen46 64 native directional mask quadrants, fixed 36-slot bank, valid native palette indices, source seaweed opacity");
    return 0;
}
