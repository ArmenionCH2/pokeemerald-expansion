#include "global.h"
#include "atlas_transport_profile.h"
#include "constants/species.h"

struct TransportProfileRow
{
    u16 species;
    struct AtlasTransportProfile profile;
} __attribute__((packed, aligned(2)));

static const struct TransportProfileRow sTransportProfiles[] =
{
#include "data/atlas_transport_profiles.h"
};

_Static_assert(sizeof(struct TransportProfileRow) == 20, "Transport row ROM budget");

bool8 AtlasTransport_Profile(u16 species, struct AtlasTransportProfile *out)
{
    if (!out)
        return FALSE;

    *out = (struct AtlasTransportProfile){0};
    unsigned low = 0, high = sizeof(sTransportProfiles) / sizeof(sTransportProfiles[0]);
    while (low < high)
    {
        unsigned mid = low + (high - low) / 2;
        const struct TransportProfileRow *row = &sTransportProfiles[mid];
        if (species < row->species)
            high = mid;
        else if (species > row->species)
            low = mid + 1;
        else
        {
            *out = row->profile;
            return TRUE;
        }
    }
    return FALSE;
}
