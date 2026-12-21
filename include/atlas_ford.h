#ifndef GUARD_ATLAS_FORD_H
#define GUARD_ATLAS_FORD_H
extern const u16 gAtlasFordWords[8];
s32 AtlasFord_Row(s32 y);
bool8 AtlasFord_At(s32 x, s32 y);
bool8 AtlasStream_Ford(const u16 *map, s32 x, s32 y, u16 out[4]);
#endif
