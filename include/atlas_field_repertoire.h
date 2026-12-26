#ifndef GUARD_ATLAS_FIELD_REPERTOIRE_H
#define GUARD_ATLAS_FIELD_REPERTOIRE_H
#include "atlas_tactics.h"
// Learnsets are sampled once when this immutable actor joins an encounter.
unsigned AtlasField_LearnedMoves(u16 species);
bool8 AtlasField_MoveAffects(enum AtlasMove move,u16 species);
#endif
