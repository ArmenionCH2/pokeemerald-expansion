#ifndef GUARD_ATLAS_HYDRAULIC_BANKS_H
#define GUARD_ATLAS_HYDRAULIC_BANKS_H
#include "atlas_tiles.h"
#include "atlas_world.h"

/* A generation-38 hydraulic wall carries a blocked native floor proposal
 * and relief tier six. Ordinary coastal cliffs use tier six, but never
 * this exact blocked rock floor. Shoulders use open rock floor proposals.
 * No extra streaming semantic bits or terrain sampling are required. */
#define ATLAS_HYDRAULIC_WALL_RELIEF 0x60
/* Tier six plus the otherwise unused pass bit distinguishes a modern
 * hydraulic escarpment from ordinary coastal tier six. The raw and final
 * entries are always collision-blocked: movement/grade consumers reject
 * them before interpreting the bit. GroundEdge keeps the stream's
 * stencil path active even though its ordinary pass fast path is set. */
#define ATLAS_HYDRAULIC_ESCARPMENT_RELIEF 0xE0
/* Gen42's actual longitudinal gorge cliff shares the blocked hydraulic
 * rock floor but needs a distinct rendering orientation. Tier5 + pass +
 * rock (D8) is not the native sand dune tier. The floor and collision
 * contract remains authoritative; no extra semantic bits or VRAM. */
#define ATLAS_GORGE_WALL_RELIEF 0xD0
static inline bool8 AtlasHydraulicBank_IsGorgeWall(u16 semantic)
{
    return AtlasWorld_Generation() >= 42
        && (semantic & 0xff) == (ATLAS_GORGE_WALL_RELIEF | (2 << 2));
}
static inline bool8 AtlasHydraulicBank_IsEscarpment(u16 semantic)
{
    return (semantic & 0xff) == (ATLAS_HYDRAULIC_ESCARPMENT_RELIEF | (2 << 2));
}
static inline bool8 AtlasHydraulicBank_WallSemantic(u16 semantic)
{
    return (semantic & 0xff) == (ATLAS_HYDRAULIC_WALL_RELIEF | (2 << 2))
        || (AtlasWorld_Generation() >= 39 && AtlasHydraulicBank_IsEscarpment(semantic))
        || AtlasHydraulicBank_IsGorgeWall(semantic);
}
#define ATLAS_HYDRAULIC_WALL_FLOOR (PACK_METATILE(ATLAS_ROCK_FLOOR_FIRST) | PACK_COLLISION(1) | PACK_ELEVATION(3))
static inline bool8 AtlasHydraulicBank_IsWall(u16 floor, u16 center)
{
    return floor == ATLAS_HYDRAULIC_WALL_FLOOR
        && AtlasHydraulicBank_WallSemantic(center);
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
            || (AtlasHydraulicBank_WallSemantic(next)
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
