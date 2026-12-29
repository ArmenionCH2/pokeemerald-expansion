#ifndef GUARD_ATLAS_SWIM_H
#define GUARD_ATLAS_SWIM_H
#include "atlas_tiles.h"

// Legacy tile/art classifier only: ordinary water and bank masks. Some
// hydraulic river cells use ordinary bank graphics. Actual movement, depth
// and admission must use the authoritative ready-stream or semantic check.
static inline bool8 AtlasSwim_Water(u16 entry)
{
    unsigned id = entry & 1023;
    return id >= ATLAS_NATURE_WATER_FIRST && id < ATLAS_NATURE_WATER_FIRST + ATLAS_NATURE_WATER_COUNT;
}

bool8 AtlasStream_Swimmable(const u16 *map, s32 x, s32 y);
bool8 AtlasSwim_CanEnter(s16 x, s16 y);
bool8 AtlasSwim_RequiresStroke(s16 x, s16 y);
enum { ATLAS_DIVE_MIN_METERS = 3, ATLAS_DIVE_BREATH = 600 };
// A hard unassisted kick spends one extra unit on an active field update.
static inline u16 AtlasSwim_BreathAfterKick(u16 air, bool8 hardKick)
{
    const unsigned cost = hardKick ? 2u : 1u;
    return air > cost ? air - cost : 0;
}
bool8 AtlasStream_Diveable(const u16 *map, s32 x, s32 y);
struct AtlasBedCell;
bool8 AtlasStream_BedGeometry(const u16 *map,s32 x,s32 y,struct AtlasBedCell *bed);
bool8 AtlasStream_BedSolid(const u16 *map,s32 x,s32 y);
bool8 AtlasStream_SubmergedPassable(const u16 *map,s32 x,s32 y);
bool8 AtlasStream_Bed(const u16 *map, s32 x, s32 y, u16 out[8]);
u16 AtlasStream_Depth(const u16 *map, s32 x, s32 y);
bool8 AtlasSwim_ToggleDive(void);
bool8 AtlasSwim_Submerged(void);
void AtlasSwim_Surface(void);
/* Called after a carrier transaction commits. Surface rides restore the
 * trainer sheet; submerged rides retain the diver art and breath gauge. */
void AtlasSwim_OnMount(void);
void AtlasSwim_Update(void);
#endif
