#ifndef GUARD_ATLAS_CASCADE_ART_H
#define GUARD_ATLAS_CASCADE_ART_H
#include "atlas_hydraulic.h"

enum { ATLAS_FLOW_SLOT_COUNT=16, ATLAS_FLOW_FRAME_COUNT=4 };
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
static inline bool8 AtlasCascade_Compose(u16 entry,u16 semantic,unsigned firstTile,u16 out[8])
{
    unsigned id=entry&1023,role=AtlasHydraulic_Role(semantic);
    if (!out || !role || (semantic&0x80) || (entry&0xfc00)!=0x3400
        || !AtlasCascade_Candidate(id)
        || firstTile<512 || firstTile>1024-ATLAS_FLOW_SLOT_COUNT)
        return FALSE;
    const u16 *original=id<512?gAtlasPrimaryMetatiles+id*8
        :gAtlasNatureMetatiles+(id-512)*8;
    for (unsigned q=0;q<4;q++)
    {
        out[q]=0x1000 | (firstTile+(role-ATLAS_HYDRAULIC_LIP)*4+q);
        out[q+4]=original[q+4];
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
