#ifndef GUARD_ATLAS_GROUND_H
#define GUARD_ATLAS_GROUND_H

#include "atlas_tile_rules.h"

static inline u16 AtlasGround_Pair(u16 floor, u8 mask, unsigned first, unsigned pair)
{
    u8 notch = gAtlasGroundNotchIndex[mask];
    if (notch != 255)
        return (floor & ~1023) | gAtlasPairNotch[pair * ATLAS_GROUND_NOTCH_COUNT + notch];
    if ((mask & 15) == 15) return floor;
    return (floor & ~1023) | (first + (mask & 15));
}

static inline u16 AtlasGround_Select(u16 floor, const u16 *cells)
{
    static const u8 neighbors[8] = {1, 5, 7, 3, 2, 8, 6, 0};
    u8 material = (cells[4] >> 2) & 3;
    u8 green = 0, sand = 0, snow = 0, rock = 0;
    if (!AtlasTiles_GroundEdge(floor, cells[4])) return floor;
    for (unsigned i = 0; i < 8; i++)
    {
        u16 neighbor = cells[neighbors[i]];
        if (neighbor & 3) continue; /* Water never cuts a dry corner. */
        switch ((neighbor >> 2) & 3)
        {
        case 0: green |= 1 << i; break;
        case 1: sand |= 1 << i; break;
        case 2: rock |= 1 << i; break;
        case 3: snow |= 1 << i; break;
        }
    }
    switch (AtlasRules_Border(material, green, sand, rock, snow))
    {
    case ATLAS_SAND:
        if (material == ATLAS_ROCK)
            return AtlasGround_Pair(floor, (u8)~sand, ATLAS_ROCK_SAND_EDGE_FIRST, 0);
        return AtlasGround_Pair(floor, (u8)~sand, ATLAS_SNOW_SAND_EDGE_FIRST, 2);
    case ATLAS_SNOW:
        return AtlasGround_Pair(floor, (u8)~snow, ATLAS_ROCK_SNOW_EDGE_FIRST, 1);
    case ATLAS_GREEN:
        break;
    default:
        return floor;
    }
    u8 notch = gAtlasGroundNotchIndex[(u8)~green];
    unsigned first = material == 1 ? ATLAS_SAND_NOTCH_FIRST : material == 2 ? ATLAS_ROCK_NOTCH_FIRST : ATLAS_SNOW_NOTCH_FIRST;
    if (notch != 255) return (floor & ~1023) | (first + notch);
    u8 mask = ~green & 15;
    if(material>=2)return (floor&~1023)|((material==3?ATLAS_SNOW_GROUND_EDGE_FIRST:ATLAS_ROCK_GROUND_EDGE_FIRST)+mask);
    return (floor & ~1023) | (mask == 14 ? ATLAS_NATURE_SAND_EDGE_NORTH : ATLAS_NATURE_SAND_EDGE_FIRST + mask);
}

#endif // GUARD_ATLAS_GROUND_H
