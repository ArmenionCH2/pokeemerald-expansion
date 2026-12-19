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
#endif
