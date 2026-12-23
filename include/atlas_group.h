#ifndef GUARD_ATLAS_GROUP_H
#define GUARD_ATLAS_GROUP_H
#include "atlas_actor_identity.h"

enum AtlasGroupType { ATLAS_GROUP_SOLITARY, ATLAS_GROUP_HERD, ATLAS_GROUP_PACK, ATLAS_GROUP_SCHOOL, ATLAS_GROUP_TYPE_COUNT };
enum AtlasGroupAction { ATLAS_GROUP_NONE, ATLAS_GROUP_SEPARATE, ATLAS_GROUP_COHERE, ATLAS_GROUP_ALIGN };
enum AtlasGroupPeerFlags { ATLAS_GROUP_VISIBLE=1, ATLAS_GROUP_COMPATIBLE=2, ATLAS_GROUP_FAMILIAR=4, ATLAS_GROUP_MOVING=8, ATLAS_GROUP_BUSY=16, ATLAS_GROUP_WARY=32, ATLAS_GROUP_INNATE_GUIDE=64, ATLAS_GROUP_INNATE_FOLLOWER=128 };
/* Innate role is an eligibility relation, never individual familiarity. */
enum AtlasGroupRole { ATLAS_GROUP_ROLE_NONE, ATLAS_GROUP_ROLE_FOLLOWER, ATLAS_GROUP_ROLE_LEADER };
enum AtlasGroupRole AtlasGroup_InterSpeciesRole(u16 observer,u16 peer);
/* For interspecies-only participants; does not enable ordinary same-species groups. */
u8 AtlasGroup_CooperationType(u16 species);
enum { ATLAS_GROUP_MAX_PEERS=8, ATLAS_GROUP_RANGE=4, ATLAS_GROUP_SPACING=2 };
struct AtlasGroupView
{
    struct AtlasActorHandle id;
    u32 rank;
    u8 layer,type,legal,turn;
    bool8 ready;
};
struct AtlasGroupPeer
{
    struct AtlasActorHandle id;
    u32 rank;
    s8 dx,dy;
    u8 layer,heading,flags;
};
struct AtlasGroupDecision
{
    struct AtlasActorHandle guide;
    u8 action,direction;
};
/* Stable individual preference, not a reserved leader ID. Equal ranks
 * never follow one another. Call only with a validated current birth key. */
u32 AtlasGroup_Rank(const struct AtlasActorSpawnKey *key);
/* Bounded current observations. Legal bits: 1<<native direction.
 * Returns one proposed step; native consumption must revalidate it. */
struct AtlasGroupDecision AtlasGroup_Choose(const struct AtlasGroupView *view,
    const struct AtlasGroupPeer *peers,unsigned count);
#endif
