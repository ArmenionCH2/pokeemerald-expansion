#ifndef GUARD_ATLAS_VEGETATION_H
#define GUARD_ATLAS_VEGETATION_H
#include "atlas_tiles.h"

/* Unassigned Atlas-primary roles, never emitted by generations 3–35. */
#define ATLAS_SOLID_ROCK_BOULDER 255
#define ATLAS_SOLID_GRASS_BOULDER 287
static inline bool8 AtlasVegetation_IsBoulder(u16 entry)
{
    unsigned id = entry & 1023;
    return id == ATLAS_SOLID_ROCK_BOULDER || id == ATLAS_SOLID_GRASS_BOULDER;
}

/* The halo is semantic, not artwork. Only an ordinary flat dry surface
 * with room for a full local bypass can own a one-cell obstacle. The
 * distinct 10-tile lattice leaves five cells between possible obstacles. */
static inline bool8 AtlasVegetation_BoulderHalo(u16 proposal, const u16 halo[25])
{
    if (AtlasWorld_Generation() < 36 || !AtlasVegetation_IsBoulder(proposal)
        || (proposal & 0xFC00) != PACK_ELEVATION(3)) return FALSE;
    unsigned material = (proposal & 1023) == ATLAS_SOLID_ROCK_BOULDER ? 2 : 0;
    unsigned center = halo[12], tier = (center >> 4) & 7;
    if (tier > 3 || (center & 0x8F) != (material << 2)) return FALSE;
    unsigned low = 255, high = 0;
    for (unsigned i = 0; i < 25; i++)
    {
        if ((halo[i] & 255) != (center & 255)) return FALSE;
        unsigned height = halo[i] >> 8;
        if (height < low) low = height;
        if (height > high) high = height;
    }
    return high - low <= 2;
}
static inline u16 AtlasVegetation_BoulderBase(u16 proposal)
{
    unsigned base = (proposal & 1023) == ATLAS_SOLID_ROCK_BOULDER
        ? ATLAS_ROCK_FLOOR_FIRST : ATLAS_NATURE_GRASS_FIRST;
    return (proposal & ~1023) | base;
}

/* A vertical run ends in one Fortree root. Already-resolved roots still
 * count as proposals in the streaming ring. An isolated proposal has no
 * eligible neighbor, so discarding it cannot affect another run. */
static inline bool8 AtlasVegetation_IsMarsh(u16 floor)
{
    u16 id = floor & 1023;
    return id == ATLAS_NATURE_MARSH_GRASS || id == ATLAS_MARSH_ROOT;
}

static inline u16 AtlasVegetation_Marsh(u16 floor, u16 north, u16 south)
{
    if (AtlasVegetation_IsMarsh(south)) return floor;
    return (floor & ~1023) | (AtlasVegetation_IsMarsh(north) ? ATLAS_MARSH_ROOT : ATLAS_NATURE_GRASS_FIRST);
}

/* A proposal is never exposed as a partial canopy. Both direct rendering and
 * the streaming ring validate the same complete 3x3 footprint first. */
static inline bool8 AtlasVegetation_IsTree(u16 floor)
{
    u16 id=floor&1023;
    return (id>=ATLAS_NATURE_TREE_FIRST && id<ATLAS_NATURE_TREE_FIRST+9)
        || (id>=ATLAS_ALT_TREE_FIRST && id<ATLAS_ALT_TREE_FIRST+9);
}
/* Highland proposals must not bypass the real cliff renderer on rejection.
 * This includes existing grass proposals above the lowland hill band. */
static inline bool8 AtlasVegetation_HighlandHaloRequired49(u16 semantic)
{
    unsigned low=semantic&255;
    return (low==0x10 || low==0x20) && (semantic>>8)>164
        && AtlasWorld_Generation()>=49;
}
static inline u16 AtlasVegetation_RejectRaised49(u16 proposal)
{
    // Retain the temporary cave proposal flag until physical tile resolution.
    return (proposal&~1023)|ATLAS_NATURE_GRASS_FIRST;
}
static inline u16 AtlasVegetation_First(u16 floor)
{
    u16 id=floor&1023;
    return id>=ATLAS_ALT_TREE_FIRST && id<ATLAS_ALT_TREE_FIRST+9?ATLAS_ALT_TREE_FIRST:ATLAS_NATURE_TREE_FIRST;
}
static inline u16 AtlasVegetation_Part(u16 floor)
{
    return (floor&1023)-AtlasVegetation_First(floor);
}
static inline bool8 AtlasVegetation_Valid(const u16 floors[9],const u16 semantics[9])
{
    unsigned i,low=255,high=0;
    if(!AtlasVegetation_IsTree(floors[0]) || AtlasVegetation_Part(floors[0]))return FALSE;
    u16 first=AtlasVegetation_First(floors[0]);
    for (i=0;i<9;i++)
    {
        unsigned height=semantics[i]>>8;
        if ((floors[i]&1023)!=first+i || (semantics[i]&0xF3)) return FALSE;
        if (height<low) low=height;
        if (height>high) high=height;
    }
    return high-low<=2;
}
/* Low inland green beach crowns require a full ordinary dry 5x5 area.
 * Keep this predicate on the exact cached semantic stencil, not a new
 * coast approximation. The one-cell ring gives a route on every side;
 * the shared five-cell proposal lattice keeps other crowns out of it. */
static inline bool8 AtlasVegetation_CoastalFootprint53(const u16 cells[9])
{
    if (AtlasWorld_Generation()<53) return FALSE;
    for (unsigned i=0;i<9;i++)
        if ((cells[i]>>8)>=121 && (cells[i]>>8)<=122 && !(cells[i]&255))
            return TRUE;
    return FALSE;
}
static inline bool8 AtlasVegetation_CoastalHalo53(const u16 halo[25])
{
    if (AtlasWorld_Generation()<53) return FALSE;
    unsigned low=255, high=0;
    for (unsigned i=0;i<25;i++)
    {
        unsigned height=halo[i]>>8;
        if ((halo[i]&255) || height<121) return FALSE;
        if (height<low) low=height;
        if (height>high) high=height;
    }
    return high-low<=2;
}
/* Lowland hilltops can carry whole crowns only when their complete footprint
 * and one-cell halo are on the same raised surface. Cliff/ramp edges stay clear. */
static inline bool8 AtlasVegetation_HillFootprint(const u16 floors[9],const u16 semantics[9])
{
    if(AtlasWorld_Generation()<27 || !AtlasVegetation_IsTree(floors[0]) || AtlasVegetation_Part(floors[0]))return FALSE;
    unsigned low=255,high=0,first=AtlasVegetation_First(floors[0]);
    if(AtlasVegetation_HighlandHaloRequired49(semantics[4]))
    {
        unsigned key=semantics[4]&255;
        // Existing green, ordinary lower terraces only. Never cover the
        // crest, a pass, water, mixed material or tentative cave owner.
        if((key&0x8F) || (key&0x70)>0x20)return FALSE;
        for(unsigned i=0;i<9;i++)
        {
            unsigned height=semantics[i]>>8;
            if((floors[i]&1023)!=first+i || (floors[i]&PACK_COLLISION(2))
                || (semantics[i]&255)!=key || height<=164)return FALSE;
            if(height<low)low=height;
            if(height>high)high=height;
        }
        return high-low<=2;
    }
    for(unsigned i=0;i<9;i++)
    {
        unsigned height=semantics[i]>>8;
        if((floors[i]&1023)!=first+i || (semantics[i]&0xF3)!=0x10 || height>164)return FALSE;
        if(height<low)low=height;
        if(height>high)high=height;
    }
    return high-low<=2;
}
static inline bool8 AtlasVegetation_HillHalo(const u16 halo[25])
{
    if(AtlasVegetation_HighlandHaloRequired49(halo[12]))
    {
        unsigned key=halo[12]&255,band=halo[12]>>10;
        if((key&0x8F) || (key&0x70)>0x20)return FALSE;
        // Preserve a continuous one-cell bypass on the exact same tier and
        // four-unit grade band. No crown can conceal an actual climb edge.
        for(unsigned i=0;i<25;i++)
            if((halo[i]&255)!=key || (halo[i]>>10)!=band || (halo[i]>>8)<=164)return FALSE;
        return TRUE;
    }
    for(unsigned i=0;i<25;i++)if((halo[i]&0xF3)!=0x10 || (halo[i]>>8)>164)return FALSE;
    return TRUE;
}
static inline u16 AtlasVegetation_Result(u16 floor,bool8 valid)
{
    return valid?(floor|PACK_COLLISION(1)):(PACK_METATILE(ATLAS_NATURE_GRASS_FIRST)|PACK_ELEVATION(3));
}
#endif
