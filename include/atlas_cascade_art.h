#ifndef GUARD_ATLAS_CASCADE_ART_H
#define GUARD_ATLAS_CASCADE_ART_H
#include "atlas_hydraulic.h"

enum { ATLAS_FLOW_SLOT_COUNT=16, ATLAS_FLOW_FRAME_COUNT=4,
       ATLAS_NATIVE_FALL_FIRST=496, ATLAS_NATIVE_FALL_PALETTE=4 };
extern const u16 gAtlasFlowFirst;
extern const u32 gAtlasFlowFrames[512],gAtlasFlowFrames37[512],gAtlasFlowFrames50[512];

/* Native bank silhouettes already mask every wet/dry quadrant pixel.
 * A hydraulic phase owns the lower water plane, never the bank's top
 * plane. Even the ordinary-looking fallback shoreline therefore displays
 * the proper flow underneath its exact authored contour. */
static inline bool8 AtlasCascade_Candidate(unsigned id)
{
    return (id >= ATLAS_FALL_FIRST && id < ATLAS_FALL_FIRST+34)
        || (id >= ATLAS_NATURE_WATER_FIRST && id < ATLAS_NATURE_WATER_FIRST+188);
}
/* General's actual authored waterfall metatiles B3, B9 and C1 each
 * reference two vertically stacked animated glyphs, mirrored to the
 * right. General's existing native callback uploads all six glyphs to
 * primary VRAM 496..501; no extra palette, animation or slots are needed.
 * Preserve the legacy reindexed strip for prior generations and rapids. */
static inline u16 AtlasCascade_GlyphWord(unsigned role,unsigned q,unsigned firstTile,unsigned generation)
{
    if (generation>=39 && role>=ATLAS_HYDRAULIC_LIP && role<=ATLAS_HYDRAULIC_FOAM)
        return (ATLAS_NATIVE_FALL_PALETTE<<12) | ((q&1)?0x400:0)
            | (ATLAS_NATIVE_FALL_FIRST+(role-ATLAS_HYDRAULIC_LIP)*2+q/2);
    // The actual native southward pair is [A,B;B,A]. Gen50 uses the
    // native shallow-water palette and the identical four rapid slots,
    // reserving the last two for directional boundary motifs.
    if (generation>=50 && role==ATLAS_HYDRAULIC_RAPID)
        return 0x4000 | (firstTile+12+((q^(q>>1))&1));
    return 0x1000 | (firstTile+(role-ATLAS_HYDRAULIC_LIP)*4+q);
}

static inline bool8 AtlasCascade_Compose(u16 entry,u16 semantic,unsigned firstTile,u16 out[8])
{
    unsigned id=entry&1023,role=AtlasHydraulic_Role(semantic);
    unsigned generation=AtlasWorld_Generation();
    bool8 small=generation>=41 && (role==ATLAS_HYDRAULIC_SMALL_LIP || role==ATLAS_HYDRAULIC_SMALL_FACE);
    if (!out || !role || (role>ATLAS_HYDRAULIC_RAPID && !small)
        || (semantic&0x80) || (entry&0xfc00)!=0x3400
        || !AtlasCascade_Candidate(id)
        || firstTile<512 || firstTile>1024-ATLAS_FLOW_SLOT_COUNT)
        return FALSE;
    // Small route falls have full-width native faces, no generic bank
    // foreground. A ready-only camera stencil selects precise lip corners;
    // this plain native fallback never guesses a pending bank silhouette.
    if (small)
        role=role==ATLAS_HYDRAULIC_SMALL_LIP?ATLAS_HYDRAULIC_LIP:ATLAS_HYDRAULIC_FACE;
    const u16 *original=id<512?gAtlasPrimaryMetatiles+id*8
        :gAtlasNatureMetatiles+(id-512)*8;
    for (unsigned q=0;q<4;q++)
    {
        out[q]=AtlasCascade_GlyphWord(role,q,firstTile,generation);
        out[q+4]=small?0:original[q+4];
    }
    return TRUE;
}

/* A terminal rapid row must sit at the actual descending bed endpoint:
 * an adjacent ordinary river on one side and a one-unit descending rapid
 * on the other. The outside bed may be level with the endpoint. Never
 * expose a false normal-water visual on an unverified pending neighbor.
 * Presentation only: the complete center is still a hydraulic obstacle. */
static inline unsigned AtlasRapid50_Terminal(u16 center,u16 aboveEntry,u16 above,
                                            u16 belowEntry,u16 below)
{
    if (AtlasHydraulic_Role(center)!=ATLAS_HYDRAULIC_RAPID)
        return 0;
    unsigned high=above>>8,mid=center>>8,low=below>>8;
    bool8 inlet=AtlasHydraulic_Code(above)==ATLAS_HYDRAULIC_NONE
        && (above&0xF3)==ATLAS_RIVER && AtlasHydraulic_Swimmable(aboveEntry,above)
        && (aboveEntry&0xFC00)==0x3400 && high>=mid && high-mid<=1
        && AtlasHydraulic_Role(below)==ATLAS_HYDRAULIC_RAPID
        && (belowEntry&0xFC00)==0x3400 && AtlasCascade_Candidate(belowEntry&1023)
        && low+1==mid;
    bool8 outlet=AtlasHydraulic_Code(below)==ATLAS_HYDRAULIC_NONE
        && (below&0xF3)==ATLAS_RIVER && AtlasHydraulic_Swimmable(belowEntry,below)
        && (belowEntry&0xFC00)==0x3400 && low<=mid && mid-low<=1
        && AtlasHydraulic_Role(above)==ATLAS_HYDRAULIC_RAPID
        && (aboveEntry&0xFC00)==0x3400 && AtlasCascade_Candidate(aboveEntry&1023)
        && mid+1==high;
    return inlet ? 1 : outlet ? 2 : 0;
}

static inline void AtlasRapid50_Feather(unsigned terminal,unsigned firstTile,u16 out[8])
{
    if (terminal<1 || terminal>2) return;
    unsigned first=(terminal-1)*2;
    for (unsigned q=first;q<first+2;q++)
        out[q]=0x4000 | ((q&1)?0x400:0) | (firstTile+13+terminal);
}

/* A camera read cannot generate or repair terrain. Require the exact
 * current ready entry; a pending, stale or mismatched cell is not enough
 * to draw a hydraulic role. Never classify water by its bank art. */
static inline bool8 AtlasCascade_Read(const u16 *map,s32 x,s32 y,unsigned id,u16 out[8])
{
    if (!out || !AtlasCascade_Candidate(id) || !AtlasStream_HasHydraulics() || AtlasWorld_Generation()<37)
        return FALSE;
    u16 entry,semantic;
    if (!AtlasStream_ReadLocalSemantics(map,x,y,&entry,&semantic)
        || (entry&1023)!=id || !AtlasCascade_Compose(entry,semantic,gAtlasFlowFirst,out))
        return FALSE;
    if (AtlasWorld_Generation()>=50 && AtlasHydraulic_Role(semantic)==ATLAS_HYDRAULIC_RAPID)
    {
        u16 aboveEntry,above,belowEntry,below;
        if (AtlasStream_ReadLocalSemantics(map,x,y-1,&aboveEntry,&above)
            && AtlasStream_ReadLocalSemantics(map,x,y+1,&belowEntry,&below))
            AtlasRapid50_Feather(AtlasRapid50_Terminal(semantic,aboveEntry,above,belowEntry,below),
                gAtlasFlowFirst,out);
    }
    return TRUE;
}
#endif
