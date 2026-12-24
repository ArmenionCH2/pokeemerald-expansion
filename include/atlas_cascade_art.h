#ifndef GUARD_ATLAS_CASCADE_ART_H
#define GUARD_ATLAS_CASCADE_ART_H
#include "atlas_hydraulic.h"

enum { ATLAS_FLOW_SLOT_COUNT=16, ATLAS_FLOW_FRAME_COUNT=4,
       ATLAS_NATIVE_FALL_FIRST=496, ATLAS_NATIVE_FALL_PALETTE=4 };
extern const u16 gAtlasFlowFirst;
extern const u32 gAtlasFlowFrames[512],gAtlasFlowFrames37[512];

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

/* A camera read cannot generate or repair terrain. Require the exact
 * current ready entry; a pending, stale or mismatched cell is not enough
 * to draw a hydraulic role. Never classify water by its bank art. */
static inline bool8 AtlasCascade_Read(const u16 *map,s32 x,s32 y,unsigned id,u16 out[8])
{
    if (!out || !AtlasCascade_Candidate(id) || !AtlasStream_HasHydraulics() || AtlasWorld_Generation()<37)
        return FALSE;
    u16 entry,semantic;
    return AtlasStream_ReadLocalSemantics(map,x,y,&entry,&semantic)
        && (entry&1023)==id && AtlasCascade_Compose(entry,semantic,gAtlasFlowFirst,out);
}
#endif
