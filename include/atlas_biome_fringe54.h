#ifndef GUARD_ATLAS_BIOME_FRINGE54_H
#define GUARD_ATLAS_BIOME_FRINGE54_H

#include "atlas_world.h"

/* These are visual plant-cover policies, not a climate classifier. The
 * native floor/cover machinery still decides material, complete crowns,
 * slopes, collision and protected connectors; no extra geographic probe. */
static inline bool8 AtlasBiomeFringe54_Eligible(const struct AtlasCell *c)
{
    if (!c || c->waterform != ATLAS_DRY || c->landform != ATLAS_PLAIN
        || c->valley != 255 || c->elevation>=156 || c->temperature<45)
        return FALSE;
    return c->biome==ATLAS_TAIGA || c->biome==ATLAS_GRASSLAND
        || c->biome==ATLAS_FOREST || c->biome==ATLAS_JUNGLE
        || c->biome==ATLAS_SAVANNA;
}

static inline s32 AtlasBiomeFringe54_Bound(s32 v,s32 lo,s32 hi)
{
    return v<lo?lo:v>hi?hi:v;
}

/* Interpolate native tall-cover thresholds in climate space. Every
 * forest/grass/savanna edge uses the same expression, not a biome's hard
 * step. The caller supplies the original spatially coherent TallCover.
 * Dry savanna's existing actual sand material must retain priority. */
static inline bool8 AtlasBiomeFringe54_TallThreshold(const struct AtlasCell *c,s32 *out)
{
    if (!out || !AtlasBiomeFringe54_Eligible(c))
        return FALSE;
    // Existing meadow boulder nomination requires ordinary bare meadow
    // at e135+, moisture<116. Do not create/remove such eligibility.
    if(c->biome==ATLAS_GRASSLAND && c->elevation>=135 && c->moisture<116)
        return FALSE;
    s32 m=c->moisture,t=c->temperature;
    s32 wet=AtlasBiomeFringe54_Bound(m-112,0,40);
    s32 threshold=160-wet*15/40;
    threshold+=AtlasBiomeFringe54_Bound(112-m,0,40);
    s32 heat=AtlasBiomeFringe54_Bound(t-160,0,32);
    s32 humid=AtlasBiomeFringe54_Bound(m-140,0,32);
    threshold-=20*(heat<humid?heat:humid)/32;

    /* Cold and dry taiga becomes sparse gradually, approaching the
     * historical 165 threshold in its ordinary humid core. */
    s32 cold=AtlasBiomeFringe54_Bound(95-t,0,25);
    s32 taiga=165+AtlasBiomeFringe54_Bound(105-m,0,25);
    threshold=(threshold*(25-cold)+taiga*cold)/25;
    threshold+=2*AtlasBiomeFringe54_Bound(55-t,0,10);
    *out=threshold;
    return TRUE;
}

/* Low native miniature plants belong to the same humid transition.
 * Outside the narrow boundary the original lush 4/32 or sparse 1/32
 * frequency remains unchanged. No species/habitat label is overwritten.
 * Return TRUE only for real ordinary fringe conditions; legacy material
 * and climate gates remain the caller's fallback. */
static inline bool8 AtlasBiomeFringe54_ShrubThreshold(const struct AtlasCell *c,
                                                      unsigned regional,unsigned *out)
{
    if(!out || !AtlasBiomeFringe54_Eligible(c) || c->temperature<85)
        return FALSE;
    if(c->biome==ATLAS_GRASSLAND)
    {
        if(c->moisture<120 || c->moisture>132)return FALSE;
    }
    else if(c->biome==ATLAS_FOREST || c->biome==ATLAS_JUNGLE)
    {
        if(c->moisture<132)return FALSE;
    }
    else return FALSE;
    unsigned lush=(unsigned)AtlasBiomeFringe54_Bound(c->moisture-116,0,40);
    *out=regional>=96?lush/10:lush>=24;
    return TRUE;
}

#endif
