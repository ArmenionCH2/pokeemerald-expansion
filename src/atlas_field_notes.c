#include "global.h"
#include "atlas_field_notes.h"
#include "atlas_diet.h"
#include "atlas_group.h"
#include "atlas_aquatic.h"

static u8 GroupClue(u16 species)
{
    // One existing authored roster, not an inferred social personality.
    switch(species)
    {
#define ATLAS_GROUP(name,style) case SPECIES_##name: return ATLAS_GROUP_##style;
#include "atlas_group_species.def"
#undef ATLAS_GROUP
    default: return ATLAS_GROUP_SOLITARY;
    }
}
AtlasFieldNotes AtlasFieldNotes_Get(u16 species,u16 generation)
{
    AtlasFieldNotes n={0};
    n.habitat=AtlasPokemon_NoteHabitats(species,generation);
    // A generic Dex or compatibility fallback is not reviewed Atlas ecology.
    if (!n.habitat.habitats || n.habitat.historical) return n;
    if (n.habitat.habitats&ATLAS_NOTE_WATER_MASK)
    {
        if (AtlasAquatic_Species(species))
        {
            struct AtlasDietProfile p=AtlasDiet_Profile(species);
            unsigned mask=(p.favorites>>ATLAS_FOOD_ALGAE)&7;
            if (p.kind!=ATLAS_DIET_UNREVIEWED)
                n.food=mask==1?ATLAS_NOTE_ALGAE:mask==2?ATLAS_NOTE_PLANKTON:
                       mask==4?ATLAS_NOTE_BENTHIC:ATLAS_NOTE_FOOD_NONE;
        }
    }
    else if (n.habitat.habitats&ATLAS_NOTE_LAND_MASK)
    {
        unsigned mask=AtlasDiet_LandFavorites(species);
        n.food=mask==1?ATLAS_NOTE_BERRIES:mask==2?ATLAS_NOTE_LEAVES:
               mask==4?ATLAS_NOTE_LAND_INVERTEBRATES:ATLAS_NOTE_FOOD_NONE;
    }
    n.group=GroupClue(species);
    return n;
}
