#ifndef GUARD_ATLAS_CAVE_FACADE_ART_H
#define GUARD_ATLAS_CAVE_FACADE_ART_H

#include "atlas_cave_art.h"

/* Gen45 surface artwork. The original Emerald outdoor dungeon doorway
 * is a two-cell-high combination: 09F (brow), 0A7 (threshold). A natural
 * Atlas cliff is usually one cell deep. For that real one-row structure
 * compose the native brow's bottom quarters with the native threshold's
 * bottom quarters rather than painting a cap on walkable ground.
 *
 * The physical streaming owner verifies the mouth and each independent
 * claimed solid cell from the same sampled terrain. This art contract
 * derives no world positions, writes no collision, creates no entrances
 * and allocates no new art, palette, ROM table or persistent field. */
enum {
    ATLAS_CAVE45_BROW = 0x09F,
    ATLAS_CAVE45_BROW_CREST = 0x064,
    ATLAS_CAVE45_THRESHOLD = 0x0A7,
    ATLAS_CAVE45_SINGLE = 0x079,
    ATLAS_CAVE45_CREST = 0x07C,
    ATLAS_CAVE45_BODY = 0x0A9,
    ATLAS_CAVE45_FOOT = 0x091,
    ATLAS_CAVE45_LEFT = 0x070,
    ATLAS_CAVE45_RIGHT = 0x072,
    ATLAS_CAVE45_LEFT_HEEL = 0x078,
    ATLAS_CAVE45_RIGHT_HEEL = 0x07A,
    ATLAS_CAVE45_LEFT_TURN = 0x07B,
    ATLAS_CAVE45_RIGHT_TURN = 0x07D,
    ATLAS_CAVE45_ROUNDED_CROWN = 0x0E0,
    ATLAS_CAVE45_NO_FLOOR = 255,
    ATLAS_CAVE45_SIDE_REACH = 6,
};
enum { ATLAS_CAVE45_N=1, ATLAS_CAVE45_E=2, ATLAS_CAVE45_S=4, ATLAS_CAVE45_W=8 };

/* dx,dy locate the requested cell relative to its verified mouth. Only
 * the actual aperture, cardinally connected flank, or an independently
 * blocked upper row qualifies. Solid and dry are mutually exclusive
 * cardinal masks around this center; material is the owning mouth's
 * exposed local stone type, floor[i] the neighboring lower material. */
struct AtlasCaveFacade45 {
    s8 dx,dy;
    u8 material;
    bool8 roof;
    u8 solid,dry;
    u8 floor[4];
};
bool8 AtlasStream_CaveFacade45(const u16 *map,s32 x,s32 y,struct AtlasCaveFacade45 *out);

struct AtlasCaveFacadeArt45 {
    u16 native;
    u8 palette,floor;
    bool8 compact;
    u8 rounded,cornerFloor[2];
};

static inline u8 AtlasCaveFacade45_Palette(unsigned material)
{
    // Actual bare rock and snow-clad cliffs are gray exposed stone,
    // not ice-colored white openings. Native palette3 is the normal
    // grass-country brown cliff; Granite Cave uses the same palette3
    // on a sand shore. Atlas palette7 repurposes color indices for
    // dune/ground interfaces and would make the doorway sill turquoise.
    static const u8 palettes[]={3,3,8,8};
    return palettes[material&3];
}

static inline bool8 AtlasCaveFacade45_Select(const struct AtlasCaveFacade45 *f,
                                             struct AtlasCaveFacadeArt45 *art)
{
    if (!f || !art || f->material>3 || f->dx< -ATLAS_CAVE45_SIDE_REACH
        || f->dx>ATLAS_CAVE45_SIDE_REACH || f->dy< -1 || f->dy>0
        || (f->dy<0 && (f->dx< -2 || f->dx>2)))
        return FALSE;
    struct AtlasCaveFacadeArt45 a={0};
    a.palette=AtlasCaveFacade45_Palette(f->material);
    a.floor=ATLAS_CAVE45_NO_FLOOR;
    if (!f->dx)
    {
        if (!f->dy)
        {
            a.native=ATLAS_CAVE45_THRESHOLD;
            a.compact=!f->roof;
        }
        else
        {
            if (!f->roof) return FALSE;
            a.native=f->solid&ATLAS_CAVE45_N?ATLAS_CAVE45_BROW:ATLAS_CAVE45_BROW_CREST;
            if (a.native==ATLAS_CAVE45_BROW_CREST && (f->dry&ATLAS_CAVE45_N))
            {
                // A physically exposed top corner can curve into its real
                // surrounding floor. Use the rounded original General E0
                // rock crown's upper quarters, but retain the native dark
                // A0/A1 brow below. Connected sides stay solid in the
                // familiar 064 crest; no floating boulder or painted cap.
                if (f->dry&ATLAS_CAVE45_W) {a.rounded|=1;a.cornerFloor[0]=f->floor[3];}
                if (f->dry&ATLAS_CAVE45_E) {a.rounded|=2;a.cornerFloor[1]=f->floor[1];}
            }
        }
    }
    else
    {
        bool8 west=f->dx<0;
        unsigned outward=west?ATLAS_CAVE45_W:ATLAS_CAVE45_E;
        bool8 outerOpen=(f->dry&outward)!=0;
        bool8 southOpen=(f->dry&ATLAS_CAVE45_S)!=0;
        if (f->dy<0)
        {
            // A true upper shoulder has a solid connection, not a
            // decorative boulder or an extension drawn onto grass.
            if (outerOpen)
                a.native=west?ATLAS_CAVE45_LEFT_TURN:ATLAS_CAVE45_RIGHT_TURN;
            else
                a.native=f->solid&ATLAS_CAVE45_N?ATLAS_CAVE45_BODY:ATLAS_CAVE45_CREST;
        }
        else if (outerOpen && (!(f->solid&ATLAS_CAVE45_N) || (f->solid&ATLAS_CAVE45_S)))
        {
            // Use the exact handed native heel at a real lower-facing
            // termination; preserve the actual adjacent dry material
            // in its transparent quarters rather than a grass sticker.
            a.native=west?(southOpen?ATLAS_CAVE45_LEFT_HEEL:ATLAS_CAVE45_LEFT)
                         :(southOpen?ATLAS_CAVE45_RIGHT_HEEL:ATLAS_CAVE45_RIGHT);
            a.floor=f->floor[west?3:1];
        }
        else if (southOpen)
        {
            // At the bounded cut with an actual continuing cliff, use
            // a fully opaque native return rather than an apparent gap.
            // Its side facet meets the ordinary distant contour.
            if ((f->dx==ATLAS_CAVE45_SIDE_REACH || f->dx== -ATLAS_CAVE45_SIDE_REACH)
                && (f->solid&outward))
                a.native=west?ATLAS_CAVE45_LEFT_TURN:ATLAS_CAVE45_RIGHT_TURN;
            else
                a.native=f->solid&ATLAS_CAVE45_N?ATLAS_CAVE45_FOOT:ATLAS_CAVE45_SINGLE;
        }
        else
            a.native=ATLAS_CAVE45_BODY;
    }
    *art=a;
    return TRUE;
}

static inline const u16 *AtlasCaveFacade45_Floor(unsigned material,const u16 *primary,const u16 *nature)
{
    if (material==0) return nature+(ATLAS_NATURE_GRASS_FIRST-512)*8;
    if (material==1) return nature+(ATLAS_NATURE_SAND_FIRST-512)*8;
    if (material==2) return primary+ATLAS_ROCK_FLOOR_FIRST*8;
    if (material==3) return nature+(ATLAS_NATURE_SNOW_FIRST-512)*8;
    return NULL;
}

static inline void AtlasCaveFacade45_Words(const struct AtlasCaveFacadeArt45 *a,
                                           const u16 *general,const u16 *primary,const u16 *nature,
                                           u16 out[8])
{
    const u16 *source=general+a->native*8;
    const u16 *floor=AtlasCaveFacade45_Floor(a->floor,primary,nature);
    for (unsigned q=0;q<8;q++)
    {
        u16 word=source[q];
        if (a->compact && q<2)
            word=general[ATLAS_CAVE45_BROW*8+2+q];
        if (floor && q<4) word=floor[q];
        else if ((word>>12)==3) word=(word&0x0FFF)|(a->palette<<12);
        out[q]=word;
    }
    for(unsigned q=0;q<2;q++)if(a->rounded&(1u<<q))
    {
        const u16 *corner=AtlasCaveFacade45_Floor(a->cornerFloor[q],primary,nature);
        if(!corner)continue;
        out[q]=corner[q];
        u16 rock=general[ATLAS_CAVE45_ROUNDED_CROWN*8+4+q];
        out[4+q]=(rock&0x0FFF)|(a->palette<<12);
    }
}
#endif
