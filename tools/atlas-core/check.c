#include "global.h"
#include "atlas_plan.h"
#include "atlas_world.h"
#include "atlas_state.h"
#include "atlas_weather.h"
#include "atlas_climate.h"
#include "adapter.h"
#include "contract.h"
#include "example.h"

int main(void)
{
    CHECK(Contract() == 0);
    struct AtlasPlanSample sample = {0};
    struct AtlasHabitat habitat = {0};
    u8 vapor;
    AtlasClimate_Transport(24, 250, 121, 255, FALSE, &vapor, &sample.rain);
    CHECK(sample.rain == 255);
    CHECK(AtlasWeather_Plan(1, 2, 3, &sample, &habitat) == SKY_SNOW);
    habitat.temperature = 70;
    CHECK(AtlasWeather_Plan(1, 2, 3, &sample, &habitat) == SKY_RAIN);
    CHECK(AtlasWeather_Plan(1, 2, 3, 0, &habitat) == SKY_DEFER);
    struct AtlasSaveState clock = {0};
    struct AtlasObservation site;
    AtlasState_Init(&clock, 123);
    CHECK(AtlasWorld_SetGeneration(27) && AtlasPlan_Begin(clock.seed));
    for (int i = 0; i < 10000 && !gAtlasPlanReady; i++)
        AtlasPlan_Step(256);
    CHECK(gAtlasPlanReady);
    s32 x, y;
    CHECK(AtlasTerrain_FindSpawn(&x, &y));
    for (int frame = 0; frame < 60; frame++) AtlasState_Tick(&clock);
    CHECK(clock.seconds == 1);
    CHECK(AtlasObservePlan(&clock, x, ATLAS_WORLD_HALF_HEIGHT).sky == SKY_DEFER);
    site = AtlasObservePlan(&clock, x, y);
    CHECK(site.seconds == clock.seconds && site.sky != SKY_DEFER);
    CHECK(Exercise(site) == 0);
    return 0;
}
