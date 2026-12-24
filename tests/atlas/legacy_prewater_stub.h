#ifndef TEST_ATLAS_LEGACY_PREWATER_STUB_H
#define TEST_ATLAS_LEGACY_PREWATER_STUB_H

#include <assert.h>
#include "global.h"
#include "atlas_landscape.h"

/* These isolated water tests exercise the frozen generations with a
 * synthetic GroundHeight oracle. A gen42-only landscape query would be
 * a regression, not an opportunity to fabricate test relief. */
bool8 AtlasTerrain_PreWaterProfile(s32 x,s32 y,struct AtlasGroundProfile *out)
{
    (void)x;(void)y;(void)out;
    assert(!"unexpected gen42 landscape query in legacy water contract");
    return FALSE;
}

#endif
