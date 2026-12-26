#include "global.h"
#include "pokemon.h"
#include "constants/moves.h"
#include "atlas_field_repertoire.h"

unsigned AtlasField_LearnedMoves(u16 species)
{
    // Wildlife have no party level. This is deliberately an early-learnset
    // eligibility cutoff, NOT a claim about the individual's experience.
    // Read the configured native form/learnset, not a typing or species list.
    const struct LevelUpMove *set=GetSpeciesLevelUpLearnset(species);
    unsigned mask=0;
    for (unsigned i=0; set && i<32 && set[i].move!=LEVEL_UP_MOVE_END; i++)
    {
        if (set[i].level>12) continue;
        switch (set[i].move)
        {
        case MOVE_THUNDER_SHOCK: mask|=KNOWS_SPARK; break;
        case MOVE_EMBER:         mask|=KNOWS_EMBER; break;
        case MOVE_RAZOR_LEAF:    mask|=KNOWS_LEAF; break;
        default: break;
        }
    }
    return mask;
}
bool8 AtlasField_MoveAffects(enum AtlasMove move,u16 species)
{
    return move!=FIELD_THUNDER_SHOCK || !IsSpeciesOfType(species,TYPE_GROUND);
}
