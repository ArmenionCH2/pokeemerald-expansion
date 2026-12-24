#ifndef GUARD_ATLAS_SLOPE_H
#define GUARD_ATLAS_SLOPE_H
#include "atlas_tiles.h"
#include "atlas_world.h"

// Each 16px patch spans four floor centers. The four participating
// metatiles draw one quarter apiece, with the same NW, NE, SW, SE mask.
extern const u16 gAtlasSlopeWords[256];
extern const u16 gAtlasHighlandSlopeWords[128];
bool8 AtlasStream_Slope(const u16 *map, s32 x, s32 y, u16 id, u16 out[4]);

static inline unsigned AtlasSlope_Material(unsigned id)
{
    if (id >= ATLAS_NATURE_GRASS_FIRST && id < ATLAS_NATURE_SNOW_FIRST + 4)
        return id < ATLAS_NATURE_SAND_FIRST ? 0 : id < ATLAS_NATURE_SNOW_FIRST ? 1 : 3;
    if (id >= ATLAS_ROCK_FLOOR_FIRST && id < ATLAS_ROCK_FLOOR_FIRST + 4)
        return 2;
    return 4;
}

static inline u16 AtlasSlope_QuarterStyled(unsigned material, unsigned q, const u16 *cells, bool8 gorge)
{
    unsigned a = cells[0], b = cells[1], c = cells[3], d = cells[4];
    if ((a | b | c | d) & 3) return 0;
    // Follow terrace entrances first. Within a terrace, accent every
    // fourth unit of geographic height. Never join different materials.
    if (((a ^ b) | (a ^ c) | (a ^ d)) & 12) return 0;
    unsigned bits = 0x70;
    bool8 sameTier = !(((a ^ b) | (a ^ c) | (a ^ d)) & bits);
    // Presentation only: the same original quantized height mask is
    // shaded diffusely on dry upland grass, rock and snow. Preserve
    // all ordinary lowland/entrance/sand art and actual movement grade.
    bool8 highland = sameTier && (a & bits) <= 0x30 && material != 1
        && (a >> 8) > 164 && (b >> 8) > 164 && (c >> 8) > 164 && (d >> 8) > 164
        && AtlasWorld_Generation() >= 34;
    if (sameTier)
        bits = 0xFC00;
    else if (!((a | b | c | d) & 0x80)
          && !(((a & bits) == 0x10 && !(c & bits) && (a >> 8) <= 164)
            || ((b & bits) == 0x10 && !(d & bits) && (b >> 8) <= 164)))
        return 0; // Steep faces already have their own blocking artwork.
    a &= bits;
    b &= bits;
    c &= bits;
    d &= bits;
    unsigned low = a < b ? a : b;
    if (c < low) low = c;
    if (d < low) low = d;
    unsigned mask = (a > low) | ((b > low) << 1) | ((c > low) << 2) | ((d > low) << 3);
    unsigned index = mask * 4 + (3 - q);
    if (highland || gorge)
    {
        u16 word = gAtlasHighlandSlopeWords[(material == 0 ? 0 : 64) + index];
        if (word && material == 3) word = (word & 0x0FFF) | 0x9000;
        return word;
    }
    return gAtlasSlopeWords[material * 64 + index];
}

static inline u16 AtlasSlope_Quarter(unsigned material,unsigned q,const u16 *cells)
{
    return AtlasSlope_QuarterStyled(material,q,cells,FALSE);
}

static inline bool8 AtlasSlope_Select(unsigned material, const u16 cells[9], u16 out[4])
{
    if (material >= 4 || ((cells[4] >> 2) & 3) != material) return FALSE;
    for (unsigned q = 0; q < 4; q++)
        out[q] = AtlasSlope_Quarter(material, q, cells + q + (q >> 1));
    return (out[0] | out[1] | out[2] | out[3]) != 0;
}
#endif
