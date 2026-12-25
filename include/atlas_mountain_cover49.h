#ifndef GUARD_ATLAS_MOUNTAIN_COVER49_H
#define GUARD_ATLAS_MOUNTAIN_COVER49_H

#include "atlas_world.h"

/* The first four values share the existing semantic ground-material
 * encoding. KEEP means the ordinary historic tile path owns this cell. */
enum AtlasMountainCover49
{
    ATLAS_COVER49_GREEN, ATLAS_COVER49_SAND, ATLAS_COVER49_ROCK,
    ATLAS_COVER49_SNOW, ATLAS_COVER49_KEEP
};

/* The Gen48 walking surface is a local ordinal, not the macro elevation
 * used by AtlasHabitat_Sample. Its actual raised component can be read
 * relative to the same highland datum without double-counting altitude. */
static inline unsigned AtlasMountainCover49_Rise(const struct AtlasCell *c,u8 surface)
{
    if(c->elevation<179)return 0;
    unsigned datum=179+(c->elevation-179)/4;
    return surface>datum?surface-datum:0;
}

static inline int AtlasMountainCover49_Temperature(const struct AtlasCell *c,unsigned rise)
{
    int local=(int)c->temperature-(int)rise/3;
    return local>0?local:0;
}

/* Climate selects the material on ordinary, genuinely raised mountain
 * terrain. The actual biome, macro height, local heights, tiers and pass
 * flags are not changed. The existing smooth scree field moves the
 * boundaries a few units only: no independent per-tile color rolls. */
static inline u8 AtlasMountainCover49_Select(const struct AtlasCell *c,u8 surface,u8 relief,
                                             bool8 ordinary,u8 field)
{
    if(AtlasWorld_Generation()<49 || !ordinary || !surface || c->waterform
        || c->valley!=255 || c->elevation<179 || (relief&0x70)>0x30
        || (c->landform!=ATLAS_MOUNTAIN && c->landform!=ATLAS_HILL))
        return ATLAS_COVER49_KEEP;

    unsigned rise=AtlasMountainCover49_Rise(c,surface);
    int temperature=AtlasMountainCover49_Temperature(c,rise);
    int fringe=((int)field-128)/32;

    /* Cold climate alone is not a white-paint override. Moisture plus
     * the actual cold local surface supports a coherent snow cap. Very
     * cold wet ground may be snowy at the foot too; dry alpine terrain
     * instead exposes stone. Incremental crest cooling is deliberately
     * much smaller than the existing macro-altitude lapse rate. */
    int snowline=32+((int)c->moisture-100)/10+fringe;
    if(c->temperature<=55 && c->moisture>=78 && temperature<=snowline
        && (rise>=10 || c->temperature<=25))return ATLAS_COVER49_SNOW;

    // On warm or humid slopes the soil can sustain green terraces much
    // farther upward than a wind-exposed dry shoulder. Even a lush
    // highland retains exposed rock at its actual upper crest.
    int rockline=28+((int)c->moisture-120)/7+((int)c->temperature-80)/12+fringe;
    if(c->elevation>195)rockline-=(c->elevation-195)/5;
    if(rockline<17)rockline=17;
    if(rockline>42)rockline=42;
    if(rise>=(unsigned)rockline || temperature<31
        || (c->moisture<65 && c->biome!=ATLAS_DESERT))return ATLAS_COVER49_ROCK;

    // Sand remains a real arid-biome floor at sheltered low elevations.
    // Mountain elevation alone cannot turn a forest into desert or ice.
    if(c->biome==ATLAS_DESERT)return ATLAS_COVER49_SAND;
    return ATLAS_COVER49_GREEN;
}

#endif
