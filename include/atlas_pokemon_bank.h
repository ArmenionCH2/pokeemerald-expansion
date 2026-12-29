#ifndef GUARD_ATLAS_POKEMON_BANK_H
#define GUARD_ATLAS_POKEMON_BANK_H
#include "atlas_hydraulic.h"

enum AtlasBankEvidence { ATLAS_BIRTH_BANK_UNKNOWN, ATLAS_BIRTH_BANK_NONE, ATLAS_BIRTH_BANK_FRESHWATER };

/* Exactly one current dry cardinal step to ordinary river/lake water is
 * sufficient. Incomplete negatives cannot justify a different species
 * at the same immutable birth coordinate when the stream finishes. */
static inline enum AtlasBankEvidence AtlasPokemon_BankEvidence(
    const u16 entries[4],const u16 semantics[4],unsigned ready)
{
    for (unsigned i=0;i<4;i++)
    {
        unsigned medium=semantics[i]&3;
        if ((ready&(1u<<i)) && (medium==ATLAS_RIVER || medium==ATLAS_LAKE)
         && AtlasHydraulic_Swimmable(entries[i],semantics[i]))
            return ATLAS_BIRTH_BANK_FRESHWATER;
    }
    return (ready&15)==15 ? ATLAS_BIRTH_BANK_NONE : ATLAS_BIRTH_BANK_UNKNOWN;
}
#endif
