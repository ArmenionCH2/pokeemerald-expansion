#ifndef GUARD_ATLAS_SHORE_H
#define GUARD_ATLAS_SHORE_H

#include "atlas_world.h"
#include "atlas_tiles.h"

static inline u8 AtlasShore_Material(const u16 cells[9], u16 generation, u8 *waterMask)
{
    static const u8 neighbors[8] = {1, 5, 7, 3, 2, 8, 6, 0};
    static const u8 adjoining[4] = {0x3, 0x6, 0xC, 0x9};
    u8 votes[4] = {0};
    u8 mask = 0, material = 0;

    for (unsigned i = 0; i < 8; i++)
    {
        u16 next = cells[neighbors[i]];
        if (next & 3)
        {
            mask |= 1 << i;
            continue;
        }

        u8 weight = 1;
        if (generation >= 31)
        {
            // One cardinal outweighs all four diagonal votes. Cardinal
            // mask bits are complete before we inspect any diagonal.
            if (i < 4)
                weight = 5;
            else if ((mask & adjoining[i - 4]) != adjoining[i - 4])
                continue;
        }

        u8 bank = (next >> 2) & 3;
        if (generation >= 22 && ((next >> 4) & 7) == 6 && bank != 3)
            bank = 2;
        votes[bank] += weight;
    }

    for (unsigned i = 1; i < 4; i++)
        if (votes[i] > votes[material])
            material = i;
    *waterMask = mask;
    return material;
}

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
