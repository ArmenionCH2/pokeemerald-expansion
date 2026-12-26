#ifndef GUARD_ATLAS_COMBAT_MOTION_H
#define GUARD_ATLAS_COMBAT_MOTION_H
#include "atlas_duel.h"

/* Pure, presentation-only scores. Time is authoritative action time, not a
 * second animation clock. Offsets never enter the movement/collision grid. */
enum AtlasCombatImage {
    ATLAS_FX_AIM=25, ATLAS_FX_WATER=26, ATLAS_FX_ROCK=27,
    /* 28..30 belong to the existing orchard. */
    ATLAS_FX_FOCUS=31, ATLAS_FX_JET_E, ATLAS_FX_JET_W, ATLAS_FX_JET_V,
    ATLAS_FX_GRIT_NEAR, ATLAS_FX_GRIT_FAR, ATLAS_FX_SPLASH_NEAR, ATLAS_FX_SPLASH_FAR,
    ATLAS_FX_HIT_CORE, ATLAS_FX_HIT_EDGE,
    ATLAS_FX_BOLT_A,ATLAS_FX_BOLT_B,ATLAS_FX_CINDER_A,ATLAS_FX_CINDER_B,
    ATLAS_FX_LEAF_FACE,ATLAS_FX_LEAF_EDGE,ATLAS_FX_STATIC_A,ATLAS_FX_STATIC_B,
    ATLAS_FX_ASH_A,ATLAS_FX_ASH_B,ATLAS_FX_CHIPS_A,ATLAS_FX_CHIPS_B
};
enum AtlasLanding { ATLAS_LAND_GRIT, ATLAS_LAND_SPLASH, ATLAS_LAND_CONTACT, ATLAS_LAND_STATIC, ATLAS_LAND_ASH, ATLAS_LAND_CHIPS, ATLAS_LAND_COUNT };

static inline unsigned AtlasMotion_Recovery(const struct AtlasAction *a)
{
    return a->committed ? 56 : AtlasTactics_Profile(a->move)->recovery;
}

static inline void AtlasMotion_Body(const struct AtlasAction *a, int *x, int *y)
{
    int push=0,lift=0,t=a->remaining;
    if (a->phase==DUEL_WINDUP)
    {
        if (a->move==FIELD_TACKLE)
        {
            if (t<=5) {push=8-t; lift=-1;}
            else if (t<=11) {push=-4; lift=2;}
            else if (t<=24) {push=-2; lift=1;}
        }
        else if (t<=16 && t>=11)
        {push=a->move==FIELD_ROCK_THROW ? 4:3;lift=-2;}
        else if(t<=28 && t>16)
        {push=a->move==FIELD_ROCK_THROW ? -3:-2;lift=a->move==FIELD_ROCK_THROW ? 2:1;}
        else if(t<=40 && t>28) {push=-1;lift=1;}
    }
    else if (a->phase==DUEL_RECOVERY && a->move==FIELD_TACKLE && (a->aimX || a->aimY))
    {
        int age=(int)AtlasMotion_Recovery(a)-t;
        if (age>=0 && age<6)push=(6-age)/2;
    }
    *x=push*((a->aimX>0)-(a->aimX<0));
    *y=lift+push*((a->aimY>0)-(a->aimY<0));
}

static inline void AtlasMotion_Shot(const struct AtlasAction *a,int *x,int *y,unsigned *image)
{
    static const unsigned char arc[17]={0,3,5,7,9,10,11,12,12,12,11,10,9,7,5,3,0};
    unsigned t=a->remaining,step=t>16?16:t?17-t:16;
    *x=a->aimX*(int)step;
    *y=a->aimY*(int)step;
    if(t>16) {*image=t<=22?ATLAS_FX_FOCUS:ATLAS_FX_AIM;return;}
    if (a->move==FIELD_THUNDER_SHOCK)
    {
        // Charge at the caster, then jump across the same checked lane.
        unsigned pulse=step<7?0:(step-6)*16/10;
        *x=a->aimX*(int)pulse; *y=a->aimY*(int)pulse;
        *image=(step&2)?ATLAS_FX_BOLT_A:ATLAS_FX_BOLT_B;
    }
    else if (a->move==FIELD_EMBER)
    {
        *y-=arc[step]/3;
        *image=(step&4)?ATLAS_FX_CINDER_B:ATLAS_FX_CINDER_A;
    }
    else if (a->move==FIELD_RAZOR_LEAF)
    {
        // Small visual flutter, never a second hitbox or a corner-cut.
        int sway=step==16?0:step<5?-2:step<10?2:-1;
        *x+=sway*((a->aimY>0)-(a->aimY<0));
        *y-=sway*((a->aimX>0)-(a->aimX<0));
        *image=(step&2)?ATLAS_FX_LEAF_EDGE:ATLAS_FX_LEAF_FACE;
    }
    else if(a->move==FIELD_ROCK_THROW) {*y-=arc[step];*image=ATLAS_FX_ROCK;}
    else
    {
        *image=(step<3 || step>=15)?ATLAS_FX_WATER:
            a->aimX>0?ATLAS_FX_JET_E:a->aimX<0?ATLAS_FX_JET_W:ATLAS_FX_JET_V;
    }
}

static inline unsigned AtlasMotion_MissKind(enum AtlasMove m)
{
    return m==FIELD_THUNDER_SHOCK?ATLAS_LAND_STATIC:m==FIELD_EMBER?ATLAS_LAND_ASH:
        m==FIELD_RAZOR_LEAF?ATLAS_LAND_CHIPS:m==FIELD_WATER_GUN?ATLAS_LAND_SPLASH:ATLAS_LAND_GRIT;
}
static inline unsigned AtlasMotion_LandImage(unsigned kind,unsigned age)
{
    return (kind==ATLAS_LAND_CONTACT?ATLAS_FX_HIT_CORE:
            kind==ATLAS_LAND_STATIC?ATLAS_FX_STATIC_A:kind==ATLAS_LAND_ASH?ATLAS_FX_ASH_A:
            kind==ATLAS_LAND_CHIPS?ATLAS_FX_CHIPS_A:kind==ATLAS_LAND_SPLASH?ATLAS_FX_SPLASH_NEAR:ATLAS_FX_GRIT_NEAR)+(age>=4);
}
#endif
