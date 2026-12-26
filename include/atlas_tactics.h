#ifndef GUARD_ATLAS_TACTICS_H
#define GUARD_ATLAS_TACTICS_H

enum AtlasStyle { STYLE_CLOSE, STYLE_WATER, STYLE_ROCK, STYLE_SPARK, STYLE_EMBER, STYLE_LEAF };
enum AtlasMove { FIELD_TACKLE, FIELD_WATER_GUN, FIELD_ROCK_THROW, FIELD_THUNDER_SHOCK, FIELD_EMBER, FIELD_RAZOR_LEAF, FIELD_MOVE_COUNT };

enum AtlasLearnedBit { KNOWS_SPARK=1, KNOWS_EMBER=2, KNOWS_LEAF=4 };
struct AtlasMoveProfile { unsigned char reach, windup, counter, recovery, nearHit, farHit; };
const struct AtlasMoveProfile *AtlasTactics_Profile(enum AtlasMove move);
enum AtlasStyle AtlasTactics_LearnedStyle(unsigned mask,unsigned distance);
unsigned AtlasTactics_Windup(enum AtlasMove move,int committed,int running,int counter);

struct AtlasOption
{
    int dx, dy; // Rival relative to the proposed destination.
    int fromPatch;
    int clear;
};

// Available moves constrain attack geometry, not a fixed combat role.
struct AtlasRangeBand { unsigned near, far; };
struct AtlasRangeBand AtlasTactics_Range(enum AtlasStyle style, unsigned hp,
                                       int cautious, int pressed, int pressWeak);
int AtlasTactics_InReach(enum AtlasStyle style, int dx, int dy);
int AtlasTactics_Score(struct AtlasOption tile, enum AtlasStyle style,
                       struct AtlasRangeBand band, int staying);
unsigned AtlasTactics_ReactionTick(unsigned baseSpeed, unsigned hp, int cautious);
int AtlasTactics_Threat(int dx,int dy,int aimX,int aimY,int leadX,int leadY,int reflexive);
enum AtlasMove AtlasTactics_Attack(enum AtlasStyle style, unsigned distance);
unsigned AtlasTactics_Damage(enum AtlasMove move, unsigned distance, int committed);

#endif
