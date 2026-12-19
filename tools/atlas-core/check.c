#include "global.h"
#include "atlas_plan.h"
#include "atlas_climate.h"
#include "adapter.h"
#include "contract.h"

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
    return 0;
}
