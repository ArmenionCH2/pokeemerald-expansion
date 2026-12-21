#ifndef GUARD_ATLAS_TACTICS_H
#define GUARD_ATLAS_TACTICS_H

enum AtlasStyle { STYLE_CLOSE, STYLE_WATER, STYLE_ROCK };
enum AtlasMove { FIELD_TACKLE, FIELD_WATER_GUN, FIELD_ROCK_THROW };

struct AtlasOption
{
    int dx, dy; // Rival relative to the proposed destination.
    int fromPatch;
    int clear;
};

int AtlasTactics_Score(struct AtlasOption tile, enum AtlasStyle style, unsigned hp);
enum AtlasMove AtlasTactics_Attack(enum AtlasStyle style, unsigned distance);
unsigned AtlasTactics_Damage(enum AtlasMove move, unsigned distance, int committed);

#endif
