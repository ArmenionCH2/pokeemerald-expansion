#include "atlas_tactics.h"

int AtlasTactics_Score(struct AtlasOption tile, enum AtlasStyle style, unsigned hp)
{
    int distance = (tile.dx < 0 ? -tile.dx : tile.dx) + (tile.dy < 0 ? -tile.dy : tile.dy);
    if (!distance || distance > 4 || tile.fromPatch > 4) return -1000;
    int ideal = style == STYLE_CLOSE ? 1 : hp <= 9 ? 3 : 2;
    int error = distance > ideal ? distance-ideal : ideal-distance;
    int score = -12*error - 2*tile.fromPatch;
    if (tile.clear && (!tile.dx || !tile.dy) && distance <= 3
     && (distance == 1 || style != STYLE_CLOSE))
        score += 32;
    return score;
}

enum AtlasMove AtlasTactics_Attack(enum AtlasStyle style, unsigned distance)
{
    if (distance < 2) return FIELD_TACKLE;
    return style == STYLE_ROCK ? FIELD_ROCK_THROW : FIELD_WATER_GUN;
}

unsigned AtlasTactics_Damage(enum AtlasMove move, unsigned distance, int committed)
{
    if (move == FIELD_ROCK_THROW) return committed ? 10 : 4;
    if (move == FIELD_WATER_GUN && distance == 3) return 2;
    return 3;
}
