#ifndef GUARD_ATLAS_HABITAT_WEIGHT_H
#define GUARD_ATLAS_HABITAT_WEIGHT_H

#define ATLAS_HABITAT_MAX_MEMBERS 32
#define ATLAS_HABITAT_NO_CHOICE ATLAS_HABITAT_MAX_MEMBERS

/* The masks are local to one already-filtered pool/rarity span. A set
 * eligibility bit has weight two unless explicitly marked one or four.
 * Reject malformed overlapping masks; zero weight is represented by
 * omission from eligibility, not by a fallback candidate. A uniform span
 * uses the original modulo-by-eligible-count choice byte-for-byte. */
static inline unsigned AtlasHabitatWeight_Choose(u32 eligible, u32 weightOne,
                                                 u32 weightFour, u32 pick)
{
    if (!eligible || (weightOne & weightFour)
        || ((weightOne | weightFour) & ~eligible))
        return ATLAS_HABITAT_NO_CHOICE;
    bool8 uniform = (!weightOne && !weightFour) || weightOne == eligible || weightFour == eligible;
    unsigned total = 0;
    for (u32 pending=eligible, one=weightOne, four=weightFour; pending;
         pending>>=1, one>>=1, four>>=1)
        if (pending & 1u)
            total += uniform ? 1 : (one & 1u) ? 1 : (four & 1u) ? 4 : 2;
    unsigned rank=pick % total;
    for (unsigned i=0; eligible; i++,eligible>>=1,weightOne>>=1,weightFour>>=1)
        if (eligible & 1u)
        {
            unsigned weight=uniform ? 1 : (weightOne & 1u) ? 1 : (weightFour & 1u) ? 4 : 2;
            if(rank<weight)return i;
            rank-=weight;
        }
    return ATLAS_HABITAT_NO_CHOICE;
}

#endif
