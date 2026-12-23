#include "global.h"
#include "atlas_group.h"
#include "atlas_actor_admission.h"
#include "constants/species.h"

static const s8 sGroupX[]={0,0,0,-1,1},sGroupY[]={0,1,-1,0,0};
static unsigned Range(int dx,int dy)
{
    return (dx<0?-dx:dx)+(dy<0?-dy:dy);
}
u32 AtlasGroup_Rank(const struct AtlasActorSpawnKey *key)
{
    if (!AtlasActor_SpawnKeyValid(key)) return 0;
    u32 h=key->worldSeed ^ (u32)key->worldX*0x9E3779B1u ^ (u32)key->worldY*0x85EBCA77u
        ^ (u32)key->species*0xC2B2AE35u ^ (u32)key->generationVersion*0x7FEB352Du
        ^ (u32)key->layer*0x846CA68Bu ^ 0x41C64E6Du;
    h=(h^(h>>16))*0x7FEB352Du;
    h=(h^(h>>15))*0x846CA68Bu;
    return h^(h>>16);
}
enum AtlasGroupRole AtlasGroup_InterSpeciesRole(u16 observer,u16 peer)
{
#define ATLAS_COOPERATION_PAIR(follower,leader,style) \
    if (observer==SPECIES_##follower && peer==SPECIES_##leader) return ATLAS_GROUP_ROLE_FOLLOWER; \
    if (observer==SPECIES_##leader && peer==SPECIES_##follower) return ATLAS_GROUP_ROLE_LEADER;
#include "atlas_cooperation_pairs.def"
#undef ATLAS_COOPERATION_PAIR
    return ATLAS_GROUP_ROLE_NONE;
}
u8 AtlasGroup_CooperationType(u16 species)
{
#define ATLAS_COOPERATION_PAIR(follower,leader,style) \
    if (species==SPECIES_##follower || species==SPECIES_##leader) return ATLAS_GROUP_##style;
#include "atlas_cooperation_pairs.def"
#undef ATLAS_COOPERATION_PAIR
    return ATLAS_GROUP_SOLITARY;
}
static bool8 HandleValid(struct AtlasActorHandle id)
{
    return id.generation && id.slot<ATLAS_ACTOR_ROSTER_CAPACITY;
}
static bool8 Seen(const struct AtlasGroupView *view,const struct AtlasGroupPeer *p)
{
    unsigned required=ATLAS_GROUP_VISIBLE|ATLAS_GROUP_COMPATIBLE;
    return HandleValid(p->id) && p->id.slot!=view->id.slot && p->layer==view->layer
        && (p->flags&required)==required
        && !(p->flags&~(required|ATLAS_GROUP_FAMILIAR|ATLAS_GROUP_MOVING|ATLAS_GROUP_BUSY|ATLAS_GROUP_WARY|ATLAS_GROUP_INNATE_GUIDE|ATLAS_GROUP_INNATE_FOLLOWER))
        && (p->flags&(ATLAS_GROUP_INNATE_GUIDE|ATLAS_GROUP_INNATE_FOLLOWER))!=(ATLAS_GROUP_INNATE_GUIDE|ATLAS_GROUP_INNATE_FOLLOWER)
        && Range(p->dx,p->dy)>0 && Range(p->dx,p->dy)<=ATLAS_GROUP_RANGE;
}
static bool8 Guide(const struct AtlasGroupPeer *p)
{
    return (p->flags&ATLAS_GROUP_FAMILIAR) && !(p->flags&(ATLAS_GROUP_BUSY|ATLAS_GROUP_WARY));
}
static bool8 Better(const struct AtlasGroupPeer *p,const struct AtlasGroupPeer *old)
{
    if (!old) return TRUE;
    if (p->rank!=old->rank) return p->rank<old->rank;
    unsigned d=Range(p->dx,p->dy),previous=Range(old->dx,old->dy);
    return d!=previous ? d<previous : p->id.slot<old->id.slot;
}
// Cross-species role edges are directed and acyclic. Within a species,
// rank must still strictly decrease. Innate roles do not bypass Guide().
static bool8 CanFollow(const struct AtlasGroupView *v,const struct AtlasGroupPeer *p)
{
    if (p->flags&ATLAS_GROUP_INNATE_FOLLOWER) return FALSE;
    return (p->flags&ATLAS_GROUP_INNATE_GUIDE) || p->rank<v->rank;
}
static bool8 BetterGuide(const struct AtlasGroupPeer *p,const struct AtlasGroupPeer *old)
{
    if (!old) return TRUE;
    bool8 innate=!!(p->flags&ATLAS_GROUP_INNATE_GUIDE);
    bool8 prior=!!(old->flags&ATLAS_GROUP_INNATE_GUIDE);
    return innate!=prior ? innate : Better(p,old);
}
// Every visible compatible peer, even wary or currently busy ones, affects spacing.
static bool8 Spacing(const struct AtlasGroupPeer *peers,unsigned count,unsigned visible,unsigned dir)
{
    for (unsigned j=0;j<count;j++)
    {
        if (!(visible&(1u<<j))) continue;
        const struct AtlasGroupPeer *p=&peers[j];
        unsigned d=Range(p->dx,p->dy),next=Range(p->dx-sGroupX[dir],p->dy-sGroupY[dir]);
        if (d<ATLAS_GROUP_SPACING ? next<=d : next<ATLAS_GROUP_SPACING) return FALSE;
    }
    return TRUE;
}
static struct AtlasGroupDecision Decide(const struct AtlasGroupPeer *p,unsigned action,unsigned dir)
{
    return (struct AtlasGroupDecision){.guide=p->id,.action=action,.direction=dir};
}
struct AtlasGroupDecision AtlasGroup_Choose(const struct AtlasGroupView *v,const struct AtlasGroupPeer *peers,unsigned count)
{
    struct AtlasGroupDecision none={0};
    if (!v || !v->ready || !HandleValid(v->id) || !AtlasActor_LayerValid(v->layer)
        || v->type<=ATLAS_GROUP_SOLITARY || v->type>=ATLAS_GROUP_TYPE_COUNT
        || (!peers && count) || count>ATLAS_GROUP_MAX_PEERS || (v->legal&~30u)) return none;
    unsigned visible=0;
    const struct AtlasGroupPeer *near=NULL,*guide=NULL;
    for (unsigned i=0;i<count;i++)
    {
        const struct AtlasGroupPeer *p=&peers[i];
        if (!Seen(v,p)) continue;
        bool8 ambiguous=FALSE;
        for (unsigned j=0;j<count;j++)
            if (j!=i && p->id.slot==peers[j].id.slot) ambiguous=TRUE;
        if (ambiguous) return none;
        visible|=1u<<i;
        if (!Guide(p)) continue;
        if (Range(p->dx,p->dy)<ATLAS_GROUP_SPACING && Better(p,near)) near=p;
        if (CanFollow(v,p) && BetterGuide(p,guide)) guide=p;
    }
    if (near)
    {
        for (unsigned n=0;n<4;n++)
        {
            unsigned dir=1+((v->turn+n)&3u);
            if ((v->legal&(1u<<dir)) && Spacing(peers,count,visible,dir))
                return Decide(near,ATLAS_GROUP_SEPARATE,dir);
        }
        return none;
    }
    if (!guide) return none;
    unsigned d=Range(guide->dx,guide->dy),desired=v->type==ATLAS_GROUP_HERD ? 3 : 2;
    unsigned heading=(guide->flags&ATLAS_GROUP_MOVING) && guide->heading>=1 && guide->heading<=4 ? guide->heading : 0;
    if (d>desired)
    {
        if (heading && (v->legal&(1u<<heading)) && Spacing(peers,count,visible,heading)
            && Range(guide->dx-sGroupX[heading],guide->dy-sGroupY[heading])<d)
            return Decide(guide,ATLAS_GROUP_COHERE,heading);
        for (unsigned n=0;n<4;n++)
        {
            unsigned dir=1+((v->turn+n)&3u);
            if ((v->legal&(1u<<dir)) && Spacing(peers,count,visible,dir)
                && Range(guide->dx-sGroupX[dir],guide->dy-sGroupY[dir])<d)
                return Decide(guide,ATLAS_GROUP_COHERE,dir);
        }
        return none;
    }
    if (heading && (v->legal&(1u<<heading)) && Spacing(peers,count,visible,heading)
        && Range(guide->dx-sGroupX[heading],guide->dy-sGroupY[heading])<=ATLAS_GROUP_RANGE)
        return Decide(guide,ATLAS_GROUP_ALIGN,heading);
    return none;
}
