#ifndef GUARD_ATLAS_LANDSCAPE_H
#define GUARD_ATLAS_LANDSCAPE_H

/* Generation 42 physical landscape, before any river or bank fit.
 * Height is the same ordinal as the actual ground and water surfaces,
 * NOT the legacy normalized dry mountain rendering height. Relief uses
 * the existing tier nibble and pass bit. A highland candidate is ordinary
 * terrain, not permission to carve a cliff or a waterfall. */
struct AtlasGroundProfile
{
    u8 height, relief;
    bool8 highland;
    u8 base; /* physical datum before ordinary local uplift */
    bool8 localRelief; /* this independent foothill envelope owns the tier */
    u8 bedrockDrop; /* Gen43: usable step in independently generated foothill rock, zero elsewhere. */
    u8 potential; /* diagnostic ridge score; not committed physical height */
    s32 lipY; /* Canonical world row of the local upper rock lip. */
};

/* Pure in world coordinates: never queries or prepares water. For earlier
 * generations height is the historical ground height and highland is false.
 * An unavailable plan or location beyond the poles returns FALSE. */
bool8 AtlasTerrain_PreWaterProfile(s32 x,s32 y,struct AtlasGroundProfile *out);

/* Internal ordinary-land field. The terrain caller excludes all protected
 * landscape forms before invoking it. Does not query terrain or water. */
void AtlasMountain_PreWaterProfile(s32 x,s32 y,u8 base,struct AtlasGroundProfile *out);

#endif
