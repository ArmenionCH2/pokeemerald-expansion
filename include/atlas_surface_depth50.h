#ifndef GUARD_ATLAS_SURFACE_DEPTH50_H
#define GUARD_ATLAS_SURFACE_DEPTH50_H

#include "atlas_surface_depth.h"

/* General's actual animated palette-4 water quarters. The Gen50 surface
 * lake/sea renderer uses the same rounded shore-to-open-water grammar
 * found on Routes 124, 127 and 128, without importing a metatile's original
 * movement behavior or its foreground. Main General water animation
 * already loads tiles 432..461, including all of the words below.
 *
 * Only simple connected stencils have native equivalents. Mixed opposing
 * sides, constrained isolated dark centers and multiple diagonal notches
 * retain the legacy feather, so a genuinely deep center never vanishes
 * into entirely shallow artwork. Rivers, waterfalls and older generations
 * never call this helper.
 */
enum AtlasSurfaceDepth50Shape
{
    ATLAS_DEPTH50_COMPLEX = 0,
    ATLAS_DEPTH50_EDGE,
    ATLAS_DEPTH50_CONVEX,
    ATLAS_DEPTH50_CONCAVE,
};

static inline u8 AtlasSurfaceDepth50_Shape(unsigned tier,u8 lowerMask)
{
    const unsigned card=lowerMask&15,diag=lowerMask&240;
    unsigned touched=0;
    if (card&ATLAS_DEPTH_N) touched|=ATLAS_DEPTH_NW|ATLAS_DEPTH_NE;
    if (card&ATLAS_DEPTH_E) touched|=ATLAS_DEPTH_NE|ATLAS_DEPTH_SE;
    if (card&ATLAS_DEPTH_S) touched|=ATLAS_DEPTH_SE|ATLAS_DEPTH_SW;
    if (card&ATLAS_DEPTH_W) touched|=ATLAS_DEPTH_SW|ATLAS_DEPTH_NW;
    // Every quadrant on the retained deeper side must be supported.
    if (card && (diag&~touched)) return ATLAS_DEPTH50_COMPLEX;
    if (tier<ATLAS_SURFACE_DEPTH_OPEN || tier>ATLAS_SURFACE_DEPTH_BROAD)
        return ATLAS_DEPTH50_COMPLEX;
    if (card==1 || card==2 || card==4 || card==8)
        return ATLAS_DEPTH50_EDGE;
    if (tier==ATLAS_SURFACE_DEPTH_OPEN)
    {
        if (card==3 || card==6 || card==12 || card==9)
            return ATLAS_DEPTH50_CONVEX;
        if (!card && (diag==16 || diag==32 || diag==64 || diag==128))
            return ATLAS_DEPTH50_CONCAVE;
    }
    return ATLAS_DEPTH50_COMPLEX;
}

/* Return exact native lower words for one supported shape. The source
 * IDs listed are audit receipts, not movement/attribute substitutions:
 * shallow-to-open edges 1BE/1B5/1AE/1B7;
 * one remaining open quarter 1A3/19B/19C/1A4;
 * diagonal notch 1BD/1AD/1AF/1BF;
 * open-to-broad edges 199/179/034/178. */
static inline bool8 AtlasSurfaceDepth50_Words(unsigned tier,u8 lowerMask,unsigned firstTile,u16 out[4])
{
    if (!out || firstTile<512 || firstTile>1024-ATLAS_SURFACE_DEPTH_TILE_COUNT)
        return FALSE;
    unsigned shape=AtlasSurfaceDepth50_Shape(tier,lowerMask);
    if (!shape) return AtlasSurfaceDepth_Words(tier,lowerMask,firstTile,out);

    static const u8 vertical[]={ATLAS_DEPTH_N,ATLAS_DEPTH_N,ATLAS_DEPTH_S,ATLAS_DEPTH_S};
    static const u8 horizontal[]={ATLAS_DEPTH_W,ATLAS_DEPTH_E,ATLAS_DEPTH_W,ATLAS_DEPTH_E};
    static const u8 diagonal[]={ATLAS_DEPTH_NW,ATLAS_DEPTH_NE,ATLAS_DEPTH_SW,ATLAS_DEPTH_SE};
    // Stock diagonal corners 1C2..1C5 mix dark and light while retaining
    // the darker inward corner. Their positions are not hardware flips.
    for (unsigned q=0;q<4;q++)
    {
        const unsigned parity=(q^(q>>1))&1;
        unsigned word=(tier==ATLAS_SURFACE_DEPTH_OPEN?454:456)+parity;
        if (shape==ATLAS_DEPTH50_CONCAVE)
        {
            if (lowerMask&diagonal[q]) word=453-q;
        }
        else if (lowerMask&(vertical[q]|horizontal[q]))
            word=(tier==ATLAS_SURFACE_DEPTH_OPEN?448:454)+parity;
        out[q]=0x4000|word;
    }
    return TRUE;
}

#endif
