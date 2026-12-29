#ifndef GUARD_ATLAS_SPECIES_POSE_H
#define GUARD_ATLAS_SPECIES_POSE_H
struct ObjectEvent;
struct Sprite;
struct SpriteFrameImage;

/* Optional, owned-frame artwork for field wildlife, not a global follower skin. */
const struct SpriteFrameImage *AtlasSpeciesPose_Neutral(u16 graphicsId);
bool8 AtlasSpeciesPose_UsesPrivateTiles(const struct Sprite *sprite);
void AtlasSpeciesPose_EndLease(struct Sprite *sprite, bool8 swappingToSheet);
/* Read-only stance eligibility: actual owned, non-combat dry stride. */
bool8 AtlasSpeciesPose_WeightedWalk(struct ObjectEvent *actor);
void AtlasSpeciesPose_Update(struct ObjectEvent *actor, struct Sprite *sprite);
#endif
