#include "atlas_tactics.h"

// Field-time balance, not turn-based power/PP. Damage is resolved once, at
// the marked tile; timing and geometry buy the rival a chance to answer.
static const struct AtlasMoveProfile sMoves[FIELD_MOVE_COUNT] = {
    [FIELD_TACKLE]       = {1,48,40,36,3,3},
    [FIELD_WATER_GUN]    = {3,48,40,44,3,2},
    [FIELD_ROCK_THROW]   = {3,48,40,44,4,4},
    [FIELD_THUNDER_SHOCK]= {2,40,38,50,3,3}, // close, fast tell; long rest
    [FIELD_EMBER]        = {3,54,44,36,3,2}, // slow ignition; quick recovery
    [FIELD_RAZOR_LEAF]   = {3,46,40,52,2,4}, // spacing rewards the far lane
};
const struct AtlasMoveProfile *AtlasTactics_Profile(enum AtlasMove m)
{
    return &sMoves[(unsigned)m<FIELD_MOVE_COUNT?(unsigned)m:FIELD_TACKLE];
}

enum AtlasStyle AtlasTactics_LearnedStyle(unsigned mask,unsigned distance)
{
    // When two reviewed moves are actually known, use the short pulse inside
    // its envelope, a leaf on the outer lane and a cinder between the two.
    if ((mask&KNOWS_SPARK) && distance<=2) return STYLE_SPARK;
    if ((mask&KNOWS_LEAF) && distance>=3) return STYLE_LEAF;
    if (mask&KNOWS_EMBER) return STYLE_EMBER;
    if (mask&KNOWS_LEAF) return STYLE_LEAF;
    return mask&KNOWS_SPARK?STYLE_SPARK:STYLE_CLOSE;
}

unsigned AtlasTactics_Windup(enum AtlasMove m,int committed,int running,int counter)
{
    if (m==FIELD_ROCK_THROW && committed) return 72;
    if (m==FIELD_TACKLE && running) return counter?20:24;
    const struct AtlasMoveProfile *v=AtlasTactics_Profile(m);
    return counter?v->counter:v->windup;
}

static int Magnitude(int n) { return n<0 ? -n : n; }

struct AtlasRangeBand AtlasTactics_Range(enum AtlasStyle style, unsigned hp,
                                       int cautious, int pressed, int pressWeak)
{
    if (style==STYLE_CLOSE) return (struct AtlasRangeBand){1,1};
    if (style==STYLE_SPARK) return (struct AtlasRangeBand){2,2};
    if (style==STYLE_LEAF && !pressWeak) return (struct AtlasRangeBand){3,3};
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
    return d<=AtlasTactics_Profile(AtlasTactics_Attack(style,d))->reach;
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
    return style==STYLE_ROCK ? FIELD_ROCK_THROW : style==STYLE_SPARK ? FIELD_THUNDER_SHOCK
        : style==STYLE_EMBER ? FIELD_EMBER : style==STYLE_LEAF ? FIELD_RAZOR_LEAF : FIELD_WATER_GUN;
}

unsigned AtlasTactics_Damage(enum AtlasMove move, unsigned distance, int committed)
{
    if (move==FIELD_ROCK_THROW && committed) return 10;
    const struct AtlasMoveProfile *v=AtlasTactics_Profile(move);
    return distance>=3?v->farHit:v->nearHit;
}
