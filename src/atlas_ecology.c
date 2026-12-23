#include "global.h"
#include "atlas_orchard.h"
#include "atlas_duel.h"
#include "atlas_relations.h"

// Detached residents only act on the currently buffered map. A busy
// visible patch is reserved for the native warning and battle controller.
static bool8 Available(const struct AtlasFarmView *view, s32 x, s32 y)
{
    return !view->reserved || view->patchY!=y || AtlasRoam_X(view->patchX)!=x;
}

static void Meet(const struct AtlasFarmView *view, struct AtlasRoam *pool, struct AtlasTrack *t,
                 struct AtlasBonds *history)
{
    for (unsigned j=0; j<pool->count; j++)
    {
        const struct AtlasTrack *peer=&pool->tracks[j];
        if (peer==t || peer->live || peer->layer!=t->layer) continue;
        int dy=peer->y-t->y;
        if (dy < -1 || dy>1) continue;
        int dx=AtlasRoam_Delta(peer->x,t->x);
        if ((dy && dx) || (!dy && dx!=1 && dx!=-1)) continue;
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
// pursued. Exact collision, grade, occupancy and home range still apply.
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
                    t->wait=150;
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
                if (!AtlasRoam_InRange(t,route.x,route.y)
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

void AtlasEcology_Poll(struct AtlasOrchard *farm, struct AtlasRoam *pool, struct AtlasTrack *t,
                       struct AtlasBonds *history, const struct AtlasFarmView *view)
{
    if (t->live) return;
    struct AtlasActorSpawnKey key=AtlasRoam_Key(pool,t);
    unsigned hp=AtlasDuel_Health(&key).hp;
    if (!hp) return;
    u8 id=1+(t-pool->tracks);
    unsigned hunger=AtlasOrchard_Appetite(farm,id,&key,ATLAS_TRACKS);
    if (t->layer==view->layer && hp>ATLAS_FIELD_INJURY && view->clear(view->x,view->y))
    {
        Meet(view,pool,t,history);
        if (t->layer==ATLAS_LAYER_SURFACE && t->wait<=ATLAS_TRACKS && Farm(view,pool,t,farm,id,hunger>=BERRY_HUNGRY)) return;
    }
    AtlasRoam_Step(pool,t,TRUE,ATLAS_TRACKS,view->permit,view->context);
}
