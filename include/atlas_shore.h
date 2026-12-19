#ifndef GUARD_ATLAS_SHORE_H
#define GUARD_ATLAS_SHORE_H

#include "atlas_world.h"
#include "atlas_tiles.h"

static inline u16 AtlasShore_Select(u16 floor, u8 water, u8 mask, u8 material)
{
    u16 tile = floor & 1023;

    if (water == ATLAS_RIVER && tile >= ATLAS_FALL_FIRST && tile <= ATLAS_RAPID_TILE)
    {
        if (mask == 255)
            return tile;

        // Keep the bank overlay above moving water on straight falls.
        if (tile != ATLAS_RAPID_TILE)
        {
            unsigned edge;

            // Diagonals behind a dry cardinal neighbor are irrelevant.
            if ((mask & 0x3F) == 0x37 || (mask & 0xCF) == 0xCD)
                edge = material * 6 + ((mask & 2) ? 0 : 3);
            else if (material == 0 && (mask == 0x3F || mask == 0xCF))
                edge = mask == 0x3F ? 24 : 27;
            else
                return AtlasTiles_Water(mask, material, water);

            return ATLAS_RAPID_TILE + 1 + edge + tile - ATLAS_FALL_FIRST;
        }
    }

    if (mask == 255 && ((water == ATLAS_SEA && tile == ATLAS_ICE_SEA)
                     || (water == ATLAS_LAKE && tile == ATLAS_ICE_LAKE)))
        return tile;

    return AtlasTiles_Water(mask, material, water);
}

#endif // GUARD_ATLAS_SHORE_H
