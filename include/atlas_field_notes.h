#ifndef GUARD_ATLAS_FIELD_NOTES_H
#define GUARD_ATLAS_FIELD_NOTES_H

// Like other native Atlas interfaces, include global.h first.

/* Coarse authored habitat hints, never a local lookup, suitability verdict,
 * live relocation, probability, discovery, or guaranteed encounter. Bits
 * follow production pool ordinal groups, not generated-world coordinates. */
enum AtlasNoteHabitat
{
    ATLAS_NOTE_GRASSLAND, ATLAS_NOTE_JUNGLE, ATLAS_NOTE_FOREST,
    ATLAS_NOTE_SAVANNA, ATLAS_NOTE_DESERT, ATLAS_NOTE_TAIGA,
    ATLAS_NOTE_TUNDRA, ATLAS_NOTE_WETLAND, ATLAS_NOTE_COAST,
    ATLAS_NOTE_UPLAND, ATLAS_NOTE_SHORE_WATER, ATLAS_NOTE_RIVER,
    ATLAS_NOTE_LAKE, ATLAS_NOTE_OFFSHORE, ATLAS_NOTE_DEEP,
    ATLAS_NOTE_COLD_WATER, ATLAS_NOTE_BANK, ATLAS_NOTE_VOLCANIC,
    ATLAS_NOTE_HABITAT_COUNT
};
#define ATLAS_NOTE_BIT(id) (1u << (id))
#define ATLAS_NOTE_LAND_MASK ((1u << ATLAS_NOTE_SHORE_WATER)-1)
#define ATLAS_NOTE_WATER_MASK (((1u << ATLAS_NOTE_BANK)-1) & ~ATLAS_NOTE_LAND_MASK)
typedef struct AtlasNoteHabitatProfile
{
    u32 habitats;
    u8 terrainRule;
    bool8 historical;
} AtlasNoteHabitatProfile;
AtlasNoteHabitatProfile AtlasPokemon_NoteHabitats(u16 species,u16 generation);
enum AtlasNoteFood
{
    ATLAS_NOTE_FOOD_NONE, ATLAS_NOTE_BERRIES, ATLAS_NOTE_LEAVES,
    ATLAS_NOTE_LAND_INVERTEBRATES, ATLAS_NOTE_ALGAE,
    ATLAS_NOTE_PLANKTON, ATLAS_NOTE_BENTHIC
};
typedef struct AtlasFieldNotes
{
    AtlasNoteHabitatProfile habitat;
    u8 food;
    u8 group;
} AtlasFieldNotes;
AtlasFieldNotes AtlasFieldNotes_Get(u16 species,u16 generation);
#endif
