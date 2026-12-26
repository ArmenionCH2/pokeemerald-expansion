#include "atlas_tactics.h"

static int Magnitude(int n) { return n<0 ? -n : n; }

struct AtlasRangeBand AtlasTactics_Range(enum AtlasStyle style, unsigned hp,
                                       int cautious, int pressed, int pressWeak)
{
    if (style==STYLE_CLOSE) return (struct AtlasRangeBand){1,1};
    // At short range Water Gun does more damage. Only take this risk for an
    // actual opportunity; a visible advance or low condition favors space.
    if (pressWeak && style==STYLE_WATER && !pressed) return (struct AtlasRangeBand){2,2};
    if (hp<=9 || cautious || pressed) return (struct AtlasRangeBand){3,3};
    return (struct AtlasRangeBand){2,3};
}

int AtlasTactics_InReach(enum AtlasStyle style, int dx, int dy)
{
    if ((dx && dy) || (!dx && !dy)) return 0;
    int d=Magnitude(dx)+Magnitude(dy);
    return d==1 || (style!=STYLE_CLOSE && d<=3);
}

int AtlasTactics_Score(struct AtlasOption tile, enum AtlasStyle style,
                       struct AtlasRangeBand band, int staying)
{
    unsigned distance=Magnitude(tile.dx)+Magnitude(tile.dy);
    if (!distance || distance>4 || tile.fromPatch>4) return -1000;
    int error=distance<band.near ? band.near-distance : distance>band.far ? distance-band.far : 0;
    int score=-12*error-2*tile.fromPatch;
    if (tile.clear && AtlasTactics_InReach(style,tile.dx,tile.dy))
    {
        score+=32;
        // Do not pace between equally useful firing squares. An actual threat,
        // closed lane, risky distance or material advantage can still move us.
        if (staying && !error) score+=8;
    }
    return score;
}

unsigned AtlasTactics_ReactionTick(unsigned baseSpeed, unsigned hp, int cautious)
{
    // Remaining telegraph frames, not a movement-speed override. Fast, alert
    // observers respond sooner; tired/slow ones can miss the observation.
    unsigned tick=baseSpeed>=95 ? 36 : baseSpeed>=50 ? 34 : 29;
    if (cautious && tick<36) tick+=2;
    if (hp<=9) tick-=4;
    return tick;
}

int AtlasTactics_Threat(int dx,int dy,int aimX,int aimY,int leadX,int leadY,int reflexive)
{
    // The ring marks the endpoint during windup. A wary observer can hold
    // still when a guessed sidestep is marked; an impetuous one can be baited
    // by the original lane. No other rival position or future intent is read.
    if (dx==aimX && dy==aimY) return 1;
    return reflexive && Magnitude(leadX)+Magnitude(leadY)==1
        && dx==aimX-leadX && dy==aimY-leadY;
}

enum AtlasMove AtlasTactics_Attack(enum AtlasStyle style, unsigned distance)
{
    if (distance<2 || style==STYLE_CLOSE) return FIELD_TACKLE;
    return style==STYLE_ROCK ? FIELD_ROCK_THROW : FIELD_WATER_GUN;
}

unsigned AtlasTactics_Damage(enum AtlasMove move, unsigned distance, int committed)
{
    if (move==FIELD_ROCK_THROW) return committed ? 10 : 4;
    if (move==FIELD_WATER_GUN && distance==3) return 2;
    return 3;
}
