#ifndef GUARD_ATLAS_AQUATIC_H
#define GUARD_ATLAS_AQUATIC_H
#include "constants/species.h"

// The birthplace determines the pool. Once admitted, fish can follow
// connected water across river mouths without resampling the terrain.
static inline bool8 AtlasAquatic_Species(u16 species)
{
    switch (species)
    {
#define ATLAS_AQUATIC_SPECIES(species) case SPECIES_##species:
#include "atlas_water_species_active.def"
#undef ATLAS_AQUATIC_SPECIES
        return TRUE;
    default:
        return FALSE;
    }
}

bool8 AtlasField_Surface(u16 species, int x, int y);
bool8 AtlasField_SurfaceLayer(u16 species, int x, int y, unsigned layer);
#endif
