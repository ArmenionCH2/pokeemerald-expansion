#include "global.h"
#include "atlas_orchard.h"
#include "atlas_activity.h"
#include "atlas_duel.h"
#include "atlas_relations.h"
#include "atlas_diet.h"
#include "atlas_aquatic.h"
#include "atlas_water_food.h"
#include "atlas_land_food.h"

// Detached residents only act on the currently buffered map. A busy
// visible patch is reserved for the native warning and battle controller.
static bool8 Available(const struct AtlasFarmView *view, s32 x, s32 y)
{
    return !view->reserved || view->patchY!=y || AtlasRoam_X(view->patchX)!=x;
}

static void Meet(const struct AtlasFarmView *view, struct AtlasRoam *pool, struct AtlasTrack *t,
                 struct AtlasBonds *history)
{
    // Same frontal half-plane as native close familiarity. A resident
    // cannot claim a directed visual meeting merely from roster proximity.
    // Unknown facing is insufficient evidence; leave existing bonds alone.
    // Engine cardinal order, also used by AtlasGroup and the host adapter.
    static const s8 fx[]={0,0,0,-1,1}, fy[]={0,1,-1,0,0};
    u8 face=view->facing;
    if (!face || face>4 || !history) return;
    for (unsigned j=0; j<pool->count; j++)
    {
        const struct AtlasTrack *peer=&pool->tracks[j];
        if (peer==t || peer->live || peer->layer!=t->layer) continue;
        int dy=peer->y-t->y;
        if (dy < -1 || dy>1) continue;
        int dx=AtlasRoam_Delta(peer->x,t->x);
        if ((dy && dx) || (!dy && dx!=1 && dx!=-1)) continue;
        if (dx*fx[face]+dy*fy[face]<0) continue;
        if (!view->clear(view->x+dx,view->y+dy)) continue;
        struct AtlasActorSpawnKey key=AtlasRoam_Key(pool,peer);
        if (AtlasDuel_Health(&key).hp<=ATLAS_FIELD_INJURY) continue;
        AtlasBonds_Observe(history,1+(t-pool->tracks),1+j);
    }
}

struct Route
{
    AtlasRoamPermit permit;
    void *context;
    s32 x, y;
};

static bool8 Approach(const struct AtlasTrack *t, s32 x, s32 y, bool8 trail, void *context)
{
    struct Route *route=context;
    return route->x==x && route->y==y && route->permit(t,x,y,trail,route->context);
}

// Look along four short, clear lanes. Only the first legal approach is
// pursued. Exact collision, grade, occupancy and local territory range still apply.
static bool8 Farm(const struct AtlasFarmView *view, struct AtlasRoam *pool, struct AtlasTrack *t,
                  struct AtlasOrchard *farm, u8 id, bool8 hungry)
{
    static const s8 dx[]={-1,1,0,0}, dy[]={0,0,-1,1};
    unsigned blocked=0;
    for (int distance=0; distance<=3; distance++)
    {
        for (unsigned dir=0; dir<(distance ? 4u : 1u); dir++)
        {
            if (blocked & (1u<<dir)) continue;
            int x=view->x+dx[dir]*distance, y=view->y+dy[dir]*distance;
            if (!view->clear(x,y))
            {
                blocked |= 1u<<dir;
                continue;
            }
            if (!view->flower(x,y)) continue;
            s32 wx=AtlasRoam_X(t->x+dx[dir]*distance), wy=t->y+dy[dir]*distance;
            if (!Available(view,wx,wy)) continue;
            if (distance<=1)
            {
                if (hungry && AtlasOrchard_Pick(farm,wx,wy,TRUE))
                {
                    farm->hunger[id-1]=1;
                    AtlasRoam_DetachedMealRest(t);
                    return TRUE;
                }
                if (AtlasOrchard_Tend(farm,wx,wy))
                {
                    t->wait=ATLAS_RETRACE_TICKS;
                    return TRUE;
                }
            }
            else if (hungry && !t->steps && AtlasOrchard_Stock(farm,wx,wy))
            {
                struct Route route={view->permit,view->context,AtlasRoam_X(t->x+dx[dir]),t->y+dy[dir]};
                if (!AtlasRoam_InRange(pool,t,route.x,route.y)
                 || !view->permit(t,route.x,route.y,FALSE,view->context)
                 || AtlasRoam_OccupiedLayer(pool,route.x,route.y,t->layer)) continue;
                AtlasRoam_Step(pool,t,TRUE,ATLAS_TRACKS,Approach,&route);
                return TRUE;
            }
        }
        if (!hungry && distance==1) break;
    }
    return FALSE;
}

// Detached aquatic creatures can consume only locally verified resources
// in their own or adjacent connected water tiles of the loaded layer.
static bool8 WaterMeal(const struct AtlasFarmView *view, struct AtlasTrack *t,
                      struct AtlasOrchard *farm, u8 id)
{
    if (!view->water || !view->depth || !AtlasAquatic_Species(t->species)) return FALSE;
    u8 diet=AtlasDiet_AquaticResourceMask(t->species);
    bool8 surface=t->layer==ATLAS_LAYER_SURFACE;
    if (!diet || (surface && view->water->version<54)) return FALSE;
    unsigned here=0;
    if (surface)
    {
        here=view->depth(view->x,view->y);
        if (!here) return FALSE;
    }
    else if (!view->clear(view->x,view->y)) return FALSE;
    static const s8 dx[]={0,-1,1,0,0},dy[]={0,0,0,-1,1};
    for (unsigned i=0;i<5;i++)
    {
        s32 x=AtlasRoam_X(t->x+dx[i]),y=t->y+dy[i];
        int lx=view->x+dx[i],ly=view->y+dy[i];
        if (!AtlasWaterFood_Candidate(view->water,x,y,t->layer)
         || (!surface && !view->clear(lx,ly))) continue;
        unsigned depth=(!i && surface)?here:view->depth(lx,ly);
        if (AtlasWaterFood_Pick(view->water,x,y,t->layer,depth,diet,TRUE))
        {
            farm->hunger[id-1]=1;
            AtlasRoam_DetachedMealRest(t);
            return TRUE;
        }
    }
    return FALSE;
}

// Detached land neighbors share exact stock with visible wildlife, while
// existing contested berry claims and tend behavior retain priority.
static bool8 LandMeal(const struct AtlasFarmView *view,struct AtlasTrack *t,
                      struct AtlasOrchard *farm,u8 id,unsigned hunger)
{
    if (!view->land || !view->landHabitat || !(AtlasDiet_LandResourceMask(t->species)&ATLAS_LAND_FOOD_ALL))
        return FALSE;
    static const s8 dx[]={0,-1,1,0,0},dy[]={0,0,0,-1,1};
    unsigned best=5,bestOffer=0,bestHabitat=0;
    for (unsigned i=0;i<5;i++)
    {
        s32 x=AtlasRoam_X(t->x+dx[i]),y=t->y+dy[i];
        int lx=view->x+dx[i],ly=view->y+dy[i];
        if (!AtlasLandFood_Candidate(view->land,x,y,t->layer) || !Available(view,x,y) || !view->clear(lx,ly))
            continue;
        unsigned habitat=view->landHabitat(lx,ly);
        unsigned offer=AtlasLandFood_Offer(view->land,x,y,t->layer,habitat,t->species,hunger,TRUE);
        if (offer>bestOffer)
        {
            best=i;bestOffer=offer;bestHabitat=habitat;
        }
    }
    if (best==5 || !AtlasLandFood_Pick(view->land,AtlasRoam_X(t->x+dx[best]),t->y+dy[best],
                                     t->layer,bestHabitat,t->species,hunger,TRUE))
        return FALSE;
    farm->hunger[id-1]=1;
    AtlasRoam_DetachedMealRest(t);
    return TRUE;
}

// A quiet routine consumes an ordinary movement opportunity, not simulation
// time. Reuse Step's normal elapsed fraction/turn accounting. Never deny a
// recorded return trail, a resource approach, or an urgent move here.
static bool8 PauseRoutine(const struct AtlasTrack *t,s32 x,s32 y,bool8 trail,void *context)
{
    return FALSE;
}

void AtlasEcology_Poll(struct AtlasOrchard *farm, struct AtlasRoam *pool, struct AtlasTrack *t,
                       struct AtlasBonds *history, const struct AtlasFarmView *view)
{
    if (t->live) return;
    struct AtlasActorSpawnKey key=AtlasRoam_Key(pool,t);
    unsigned hp=AtlasDuel_Health(&key).hp;
    // Poll also supports direct field-adapter host fixtures. Expired meal
    // phase is not a generic wait (nor a reason to defer injury behavior).
    if (t->mealRest && (hp<=ATLAS_FIELD_INJURY || t->wait<=ATLAS_TRACKS)) t->mealRest=FALSE;
    if (!hp) return;
    u8 id=1+(t-pool->tracks);
    unsigned hunger=AtlasOrchard_Appetite(farm,id,&key,ATLAS_TRACKS);
    if (t->layer==view->layer && hp>ATLAS_FIELD_INJURY)
    {
        // Keep existing dry/underwater social, berry and land-food rules.
        if (view->clear(view->x,view->y))
        {
            Meet(view,pool,t,history);
            if (t->layer==ATLAS_LAYER_SURFACE && t->wait<=ATLAS_TRACKS && Farm(view,pool,t,farm,id,hunger>=BERRY_HUNGRY)) return;
            if (t->layer==ATLAS_LAYER_SURFACE && t->wait<=ATLAS_TRACKS && hunger>=BERRY_HUNGRY
             && LandMeal(view,t,farm,id,hunger)) return;
        }
        // Surface fish are excluded by dry clearance. Their own water
        // validation is a separate policy, not a relaxation of land rules.
        if (t->wait<=ATLAS_TRACKS && hunger>=BERRY_HUNGRY && WaterMeal(view,t,farm,id)) return;
    }
    bool8 pause=view->permit && !t->steps && t->wait<=ATLAS_TRACKS && hp>ATLAS_FIELD_INJURY
        && AtlasActivity_PauseOptional(&key,view->activityPhase,hunger,(u8)(t->turn+1));
    AtlasRoam_Step(pool,t,TRUE,ATLAS_TRACKS,pause?PauseRoutine:view->permit,view->context);
}
