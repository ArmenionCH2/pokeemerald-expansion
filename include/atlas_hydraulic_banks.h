#ifndef GUARD_ATLAS_HYDRAULIC_BANKS_H
#define GUARD_ATLAS_HYDRAULIC_BANKS_H
#include "atlas_tiles.h"

/* A generation-38 hydraulic wall carries a blocked native floor proposal
 * and relief tier six. Ordinary coastal cliffs use tier six, but never
 * this exact blocked rock floor. Shoulders use open rock floor proposals.
 * No extra streaming semantic bits or terrain sampling are required. */
#define ATLAS_HYDRAULIC_WALL_RELIEF 0x60
#define ATLAS_HYDRAULIC_WALL_FLOOR (PACK_METATILE(ATLAS_ROCK_FLOOR_FIRST) | PACK_COLLISION(1) | PACK_ELEVATION(3))
static inline bool8 AtlasHydraulicBank_IsWall(u16 floor, u16 center)
{
    return floor == ATLAS_HYDRAULIC_WALL_FLOOR
        && (center & 0xff) == (ATLAS_HYDRAULIC_WALL_RELIEF | (2 << 2));
}

static inline u16 AtlasHydraulicBank_Render(u16 floor, const u16 *cells)
{
    const u8 neighbors[8] = {1,5,7,3,2,8,6,0};
    u8 mask = 0;
    for (unsigned i=0; i<8; i++)
    {
        u16 next = cells[neighbors[i]];
        /* Water always opens the face, even where the nearby upstream
         * water surface is above the wall's local downstream shoulder.
         * Dry equal/higher ground joins the ledge, as does adjacent rock
         * within one ledge step; grass is not drawn
         * across the blocked wall. */
        if (!(next & 3) && ((next >> 8) >= (cells[4] >> 8)
            || ((next & 0xff) == (ATLAS_HYDRAULIC_WALL_RELIEF | (2 << 2))
                && (next >> 8) + 6 >= (cells[4] >> 8))))
            mask |= 1 << i;
    }
    /* A closed interior of a designated solid wall must not become an
     * invisible obstacle (flat ground). Use the native solid cliff cap
     * for this interior, not a sparse boulder role: adjacent enclosed
     * wall cells are legitimate, adjacent standalone boulders are not. */
    unsigned id = ATLAS_ROCK_CLIFF_FIRST + gAtlasNatureMaskIndex[mask == 255 ? 0 : mask];
    return (floor & ~1023) | PACK_METATILE(id);
}
#endif
