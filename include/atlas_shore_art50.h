#ifndef GUARD_ATLAS_SHORE_ART50_H
#define GUARD_ATLAS_SHORE_ART50_H
#include "atlas_shore.h"
#include "atlas_water_polish54.h"

/* The physical shoreline metatile still uses the established whole-cell
 * material vote. Each of its four foreground glyphs has an equivalent shape
 * in every material bank. Choose that existing glyph from the dry land
 * actually touching the quadrant, not an unrelated majority on the far
 * side of the tile. No new graphics, geometry or gameplay state. */
static inline bool8 AtlasShoreArt50_Candidate(u16 id)
{
    return id>=ATLAS_NATURE_WATER_FIRST
        && id<ATLAS_NATURE_WATER_FIRST+ATLAS_NATURE_WATER_COUNT
        && id!=558 && id!=746;
}

static inline u8 AtlasShoreArt50_DryMaterial(u16 semantic)
{
    u8 material=(semantic>>2)&3;
    // Match the established coastal escarpment's exposed stone, not its turf.
    if(((semantic>>4)&7)==6 && material!=3)material=2;
    return material;
}

static inline u8 AtlasShoreArt50_QuarterMaterial(const u16 cells[9],unsigned q,u8 fallback)
{
    static const u8 vertical[4]={1,1,7,7},horizontal[4]={3,5,3,5},corner[4]={0,2,6,8};
    u16 a=cells[vertical[q]],b=cells[horizontal[q]],d=cells[corner[q]];
    bool8 dryA=!(a&3),dryB=!(b&3);
    u8 ma=AtlasShoreArt50_DryMaterial(a),mb=AtlasShoreArt50_DryMaterial(b);
    if(dryA && dryB)
    {
        if(ma==mb)return ma;
        // Two dry cardinal edges meet in a single existing convex glyph.
        // Prefer their actual shared material if the touching dry corner
        // continues either. Otherwise keep stable vertical precedence;
        // there is no fake third material or distant whole-bank vote.
        if(!(d&3))
        {
            u8 md=AtlasShoreArt50_DryMaterial(d);
            if(md==ma || md==mb)return md;
        }
        return ma;
    }
    if(dryA)return ma;
    if(dryB)return mb;
    if(!(d&3))return AtlasShoreArt50_DryMaterial(d);
    return fallback; // fully wet quadrant; no foreground glyph
}

/* General’s authored sandy beach and offshore shelf use the same
 * transparent animated sand edge strip. Match an exact native geometry,
 * not just a direction: unsupported pinches or combined shapes keep the
 * established narrower Atlas bank, particularly in fresh water. */
static inline unsigned AtlasShoreArt50_NativeRole(u8 mask)
{
    // Canonicalize irrelevant diagonal bits behind closed cardinal edges.
    unsigned c=mask&15;
    static const u8 sides[4]={3,6,12,9};
    for(unsigned i=0;i<4;i++)
        if((c&sides[i])==sides[i] && (mask&(16u<<i)))c|=16u<<i;
    switch(c)
    {
    case 0x6E:return 0x12C; // N
    case 0xCD:return 0x123; // E
    case 0x9B:return 0x196; // S
    case 0x37:return 0x125; // W
    case 0xEF:return 0x12B; // NE only
    case 0x7F:return 0x12D; // NW only
    case 0xDF:return 0x195; // SE only
    case 0xBF:return 0x197; // SW only
    default:return 0;
    }
}

static inline bool8 AtlasShoreArt50_Words(u16 generation,u16 id,const u16 cells[9],
    const u16 *base,const u16 *nature,const u16 *general,u16 out[8])
{
    if(generation<50 || !AtlasShoreArt50_Candidate(id) || !(cells[4]&3)
        || (cells[4]&0xF0))return FALSE; // exclude every hydraulic/receiving role
    u8 mask,material=AtlasShore_Material(cells,generation,&mask);
    if(mask==255)return FALSE;
    unsigned start=ATLAS_NATURE_WATER_FIRST+((cells[4]&3)==ATLAS_SEA?188:0);
    unsigned shape=gAtlasNatureMaskIndex[mask];
    if(id!=start+material*47+shape)return FALSE; // stale geometry, do not guess
    unsigned replacement[4],changed=0;
    unsigned native=(cells[4]&3)==ATLAS_SEA && general ? AtlasShoreArt50_NativeRole(mask) : 0;
    if(generation>=54 && !native && (cells[4]&3)==ATLAS_SEA && general)
        native=AtlasWaterPolish54_ConvexSandRole(mask,cells);
    if(native)
    {
        // Native shoreline's dry fringe is broader but exactly follows
        // the same quadrant topology. Require every upper glyph to be a
        // source sand animation word and every existing shape occupied
        // before allowing any native substitution.
        for(unsigned q=0;q<4;q++)
        {
            u16 w=general[native*8+4+q];
            if(!!w!=!!base[4+q]
                || (w && ((w>>12)!=5 || (w&1023)<464 || (w&1023)>=474
                           || AtlasShoreArt50_QuarterMaterial(cells,q,material)!=1)))
            {native=0;break;}
        }
    }
    for(unsigned q=0;q<4;q++)
    {
        replacement[q]=base[4+q];
        if(!base[4+q])continue;
        if(native)
        {
            replacement[q]=general[native*8+4+q];
            changed|=(replacement[q]!=base[q+4])<<q;
            continue;
        }
        u8 local=AtlasShoreArt50_QuarterMaterial(cells,q,material);
        if(local==material)continue;
        unsigned alt=start+local*47+shape;
        if(!AtlasShoreArt50_Candidate(alt))return FALSE;
        u16 word=nature[(alt-ATLAS_NATURE_WATER_FIRST)*8+4+q];
        if(!word)return FALSE; // silhouette must remain present
        replacement[q]=word;
        changed|=(word!=base[q+4])<<q;
    }
    if(!changed)return FALSE;
    for(unsigned q=0;q<4;q++)
    {
        out[q]=base[q]; // animation and depth composition remain the callers'
        out[q+4]=replacement[q];
    }
    return TRUE;
}

/* Only a coherent READY 3x3 from the current surface backup can authorize
 * foreground substitution. No deferred probe, world resampling or mutation.
 * The caller handles dedicated cascade, outlet, and underwater rendering
 * before reaching this ordinary-surface composition. */
static inline bool8 AtlasShoreArt50_Read(const u16 *map,s32 x,s32 y,u16 id,
    const u16 *base,const u16 *general,u16 out[8])
{
    if(AtlasWorld_Generation()<50 || !AtlasShoreArt50_Candidate(id))return FALSE;
    u16 center,cells[9];
    if(!AtlasStream_ReadLocalSemantics(map,x,y,&center,&cells[4])
        || (center&1023)!=id || !(cells[4]&3) || (cells[4]&0xF0))return FALSE;
    // Read only current neighbors. Dedicated water overlays are already
    // handled above; their physical water membership still shapes banks.
    for(s32 dy=-1;dy<=1;dy++)for(s32 dx=-1;dx<=1;dx++)
    {
        if(!dx&&!dy)continue;
        u16 entry;
        if(!AtlasStream_ReadLocalSemantics(map,x+dx,y+dy,&entry,&cells[(dy+1)*3+dx+1]))
            return FALSE;
    }
    return AtlasShoreArt50_Words(AtlasWorld_Generation(),id,cells,base,gAtlasNatureMetatiles,general,out);
}
#endif
