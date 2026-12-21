#ifndef GUARD_ATLAS_LILY_H
#define GUARD_ATLAS_LILY_H

#define ATLAS_LILY_WATER 558 // Full freshwater, with an empty upper layer.
#define ATLAS_REEF_WATER 746 // Full sea, clear of transition art.
extern const u16 gAtlasReefWords[8];
bool8 AtlasReef_At(s32 x, s32 y, u16 out[4]);
bool8 AtlasStream_Reef(const u16 *map, s32 x, s32 y, u16 out[4]);

extern const u16 gAtlasLilyWords[12];
bool8 AtlasLily_At(s32 x, s32 y, u16 out[4]);
bool8 AtlasStream_Lily(const u16 *map, s32 x, s32 y, u16 out[4]);

#endif
