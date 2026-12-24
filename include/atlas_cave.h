#ifndef GUARD_ATLAS_CAVE_H
#define GUARD_ATLAS_CAVE_H

enum {
    ATLAS_CAVE_WALL_FIRST = 64, ATLAS_CAVE_FLOOR_VARIANT = 111, ATLAS_CAVE_ROCK_VARIANT = 114,
    ATLAS_CAVE_MOUTH = 175, ATLAS_CAVE_LADDER, ATLAS_CAVE_ROCK,
    ATLAS_CAVE_FACE, ATLAS_CAVE_SIDE, ATLAS_CAVE_RIM, ATLAS_CAVE_BOULDER,
    ATLAS_CAVE_RUBBLE, ATLAS_CAVE_FLOOR, ATLAS_CAVE_DUST, ATLAS_CAVE_GRAVEL
};
#define ATLAS_CAVE_ENTRY_X 10
#define ATLAS_CAVE_ENTRY_Y 2

// A portal departure requires a new northward gesture after arrival. Releasing
// north (including choosing another direction) arms the next ordinary step.
static inline bool8 AtlasCave_StepIntent(bool8 *needsRelease,bool8 north,bool8 mayStep)
{
    if (!north)
    {
        *needsRelease=FALSE;
        return FALSE;
    }
    return mayStep && !*needsRelease;
}

// A jittered longitude per strip keeps neighboring entrances apart.
static inline s32 AtlasCave_Column(s32 x, u32 seed)
{
    u32 h = ((u32)x >> 4) * 0x9e3779b1u ^ seed;
    return (x & ~15) + 4 + ((h ^ (h >> 16)) & 7);
}

struct AtlasCave { u32 rows[20]; };
void AtlasCave_Generate(struct AtlasCave *cave, u32 seed, s32 x, s32 y);
bool8 AtlasCave_Open(const struct AtlasCave *cave, s32 x, s32 y);
void AtlasCave_Fill(u16 *map, u32 seed, s32 x, s32 y);
#endif
