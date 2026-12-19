#ifndef ATLAS_PLAN_WEATHER_ADAPTER_H
#define ATLAS_PLAN_WEATHER_ADAPTER_H
#include "weather.h"
// Include global.h and atlas_plan.h first. Caller selects the plan region
// and time bucket. Temperature uses the plan statistics' cold threshold.
static inline enum AtlasSky AtlasWeather_Plan(uint32_t seed, uint32_t region,
    uint32_t period, const struct AtlasPlanSample *sample, const struct AtlasHabitat *habitat)
{
    if (!sample || !habitat)
        return SKY_DEFER;
    struct AtlasConditions q = {seed, region, period, sample->rain,
                                habitat->temperature < 70, SKY_DEFER};
    return AtlasWeather_Query(q);
}

#include "sandbox.h"
#if ATLAS_WORLD
// Use native simulation time and fronts. Never substitute the pilot forecast.
static inline struct AtlasObservation AtlasObservePlan(const struct AtlasSaveState *clock, s32 x, s32 y)
{
    struct AtlasObservation site = {0, SKY_DEFER, 0};
    if (!clock || !gAtlasPlanReady || clock->seed != gAtlasWorldSeed ||
        y < -ATLAS_WORLD_HALF_HEIGHT || y >= ATLAS_WORLD_HALF_HEIGHT)
        return site;
    x %= ATLAS_WORLD_WIDTH;
    if (x < 0) x += ATLAS_WORLD_WIDTH;
    struct AtlasCell cell;
    AtlasTerrain_Sample(x, y, &cell);
    site.seconds = clock->seconds;
    site.passable = cell.waterform == ATLAS_DRY && !(AtlasTerrain_Tile(x, y) & 0x0c00);
    switch (AtlasWeather_Regional(clock, x, y)) {
    case ATLAS_WEATHER_CLEAR: site.sky = SKY_CLEAR; break;
    case ATLAS_WEATHER_RAIN: site.sky = SKY_RAIN; break;
    case ATLAS_WEATHER_SNOW: site.sky = SKY_SNOW; break;
    case ATLAS_WEATHER_FOG: site.sky = SKY_FOG; break;
    }
    return site;
}
#endif
#endif
