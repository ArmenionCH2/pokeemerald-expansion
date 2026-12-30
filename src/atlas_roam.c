#include "global.h"
#include "atlas_roam.h"

s32 AtlasRoam_X(s32 x)
{
    if ((u32)x < ATLAS_WORLD_WIDTH) return x;
    x %= ATLAS_WORLD_WIDTH;
    return x < 0 ? x + ATLAS_WORLD_WIDTH : x;
}

// Both arguments are canonical longitudes.
s32 AtlasRoam_Delta(s32 x, s32 origin)
{
    s32 d = x - origin;
    if (d > ATLAS_WORLD_WIDTH/2) return d - ATLAS_WORLD_WIDTH;
    if (d < -ATLAS_WORLD_WIDTH/2) return d + ATLAS_WORLD_WIDTH;
    return d;
}

struct AtlasActorSpawnKey AtlasRoam_Key(const struct AtlasRoam *pool, const struct AtlasTrack *t)
{
    return (struct AtlasActorSpawnKey){.worldSeed=pool->seed, .generationVersion=pool->version,
        .worldX=t->homeX, .worldY=t->homeY, .species=t->species, .layer=t->layer};
}

static const struct AtlasTrack *FindTrack(const struct AtlasRoam *pool, const struct AtlasActorSpawnKey *key)
{
    if (!pool || !AtlasActor_SpawnKeyValid(key) || pool->count>ATLAS_TRACKS
     || pool->seed!=key->worldSeed || pool->version!=key->generationVersion) return NULL;
    for (unsigned i = 0; i < pool->count; i++)
    {
        const struct AtlasTrack *t=&pool->tracks[i];
        if (t->layer==key->layer && t->homeX==key->worldX
         && t->homeY==key->worldY && t->species==key->species) return t;
    }
    return NULL;
}

struct AtlasTrack *AtlasRoam_Find(struct AtlasRoam *pool,const struct AtlasActorSpawnKey *key)
{
    const struct AtlasTrack *t=FindTrack(pool,key);
    return t ? &pool->tracks[t-pool->tracks] : NULL;
}

static const struct AtlasExcursionAnchor *FindAnchor(const struct AtlasRoam *pool,
                                                     const struct AtlasTrack *t)
{
    if (!pool || !t || pool->count>ATLAS_TRACKS) return NULL;
    for (unsigned i=0;i<ATLAS_EXCURSION_ANCHORS;i++)
    {
        const struct AtlasExcursionAnchor *a=&pool->excursions[i];
        if (a->state && a->resident && a->resident<=pool->count
         && &pool->tracks[a->resident-1]==t)
            return a;
    }
    return NULL;
}

static bool8 IsActive(const struct AtlasExcursionAnchor *a)
{
    return a && (a->state==ATLAS_EXCURSION_RESERVED_NEW
              || a->state==ATLAS_EXCURSION_RESERVED_REUSE
              || a->state==ATLAS_EXCURSION_RIDING);
}

static unsigned ResidentId(const struct AtlasRoam *pool, const struct AtlasTrack *t)
{
    if (!pool || !t || pool->count>ATLAS_TRACKS) return 0;
    for (unsigned i=0;i<pool->count;i++)
        if (&pool->tracks[i]==t) return i+1;
    return 0;
}

// phase is the NEXT fixed resident slot. The previous poll for this
// resident was index+1 modulo 50; elapsed stays in 0..49 even on wrap.
static unsigned SincePoll(const struct AtlasRoam *pool,const struct AtlasTrack *t)
{
    if (!pool || !t || pool->count>ATLAS_TRACKS || pool->phase>=ATLAS_TRACKS
        || t<pool->tracks || t>=pool->tracks+pool->count) return ATLAS_TRACKS;
    unsigned after=1+(t-pool->tracks);
    if (after==ATLAS_TRACKS) after=0;
    return pool->phase>=after ? pool->phase-after : pool->phase+ATLAS_TRACKS-after;
}

u8 AtlasRoam_MealRemaining(const struct AtlasRoam *pool,const struct AtlasTrack *t)
{
    unsigned age=SincePoll(pool,t);
    if (age>=ATLAS_TRACKS || !t->mealRest || t->wait<=age
        || t->wait-age>ATLAS_DETACHED_MEAL_REST) return 0;
    return t->wait-age;
}

void AtlasRoam_NativeMealRest(struct AtlasRoam *pool,struct AtlasTrack *t,u8 rest)
{
    unsigned age=SincePoll(pool,t);
    if (age>=ATLAS_TRACKS || !t->live || !rest || rest>ATLAS_DETACHED_MEAL_REST) return;
    // Behavior has executed this tick, but Next advances the shared phase
    // afterward. Store the anchor for the *completed* active-field tick.
    if (++age==ATLAS_TRACKS) age=0;
    t->mealRest=TRUE;
    t->wait=rest+age;
}

void AtlasRoam_DetachedMealRest(struct AtlasTrack *t)
{
    t->mealRest=TRUE;
    t->wait=ATLAS_DETACHED_MEAL_REST; // current resident's poll, age zero
}

void AtlasRoam_EndMealRest(struct AtlasTrack *t)
{
    if (t->mealRest)
    {
        t->mealRest=FALSE;
        t->wait=ATLAS_RETRACE_TICKS;
    }
}

static bool8 ValidPosition(s32 x,s32 y)
{
    return (u32)x<ATLAS_WORLD_WIDTH && y>=-ATLAS_WORLD_HALF_HEIGHT && y<ATLAS_WORLD_HALF_HEIGHT;
}

static unsigned Distance(s32 x,s32 y,s32 cx,s32 cy)
{
    s32 dx=AtlasRoam_Delta(x,cx),dy=y-cy;
    return (dx<0 ? -dx : dx)+(dy<0 ? -dy : dy);
}

bool8 AtlasRoam_ExcursionTracked(const struct AtlasRoam *pool,const struct AtlasTrack *t)
{
    return FindAnchor(pool,t)!=NULL;
}

bool8 AtlasRoam_ExcursionWithin(s32 originX,s32 originY,s32 x,s32 y,unsigned maxDistance)
{
    x=AtlasRoam_X(x);
    originX=AtlasRoam_X(originX);
    return ValidPosition(x,y) && ValidPosition(originX,originY)
        && Distance(x,y,originX,originY)<=maxDistance;
}

bool8 AtlasRoam_ExcursionAvailable(const struct AtlasRoam *pool,const struct AtlasTrack *t)
{
    if (!ResidentId(pool,t) || !t->live || !AtlasActor_LayerValid(t->layer)
     || !ValidPosition(t->x,t->y)) return FALSE;
    struct AtlasActorSpawnKey key=AtlasRoam_Key(pool,t);
    if (!AtlasActor_SpawnKeyValid(&key)) return FALSE;
    bool8 available=FALSE;
    for (unsigned i=0;i<ATLAS_EXCURSION_ANCHORS;i++)
    {
        const struct AtlasExcursionAnchor *a=&pool->excursions[i];
        if (IsActive(a)) return FALSE; // one active carrier across the whole pool
        if (!a->state || (a->state==ATLAS_EXCURSION_RETAINED
         && a->resident && a->resident<=pool->count && &pool->tracks[a->resident-1]==t))
            available=TRUE;
    }
    return available;
}

bool8 AtlasRoam_ExcursionActive(const struct AtlasRoam *pool,const struct AtlasTrack *t)
{
    return IsActive(FindAnchor(pool,t));
}

bool8 AtlasRoam_ExcursionBegin(struct AtlasRoam *pool,struct AtlasTrack *t)
{
    if (!AtlasRoam_ExcursionAvailable(pool,t)) return FALSE;
    const struct AtlasExcursionAnchor *found=FindAnchor(pool,t);
    if (found)
    {
        pool->excursions[found-pool->excursions].state=ATLAS_EXCURSION_RESERVED_REUSE;
        return TRUE;
    }
    for (unsigned i=0;i<ATLAS_EXCURSION_ANCHORS;i++)
        if (!pool->excursions[i].state)
        {
            pool->excursions[i]=(struct AtlasExcursionAnchor){
                .x=t->x,.y=t->y,.resident=ResidentId(pool,t),.state=ATLAS_EXCURSION_RESERVED_NEW};
            return TRUE;
        }
    return FALSE;
}

bool8 AtlasRoam_ExcursionCancel(struct AtlasRoam *pool,struct AtlasTrack *t)
{
    const struct AtlasExcursionAnchor *found=FindAnchor(pool,t);
    if (!found) return FALSE;
    struct AtlasExcursionAnchor *a=&pool->excursions[found-pool->excursions];
    if (a->state==ATLAS_EXCURSION_RESERVED_NEW) *a=(struct AtlasExcursionAnchor){0};
    else if (a->state==ATLAS_EXCURSION_RESERVED_REUSE) a->state=ATLAS_EXCURSION_RETAINED;
    else return FALSE;
    return TRUE;
}

bool8 AtlasRoam_ExcursionMove(struct AtlasRoam *pool,struct AtlasTrack *t,s32 x,s32 y)
{
    const struct AtlasExcursionAnchor *found=FindAnchor(pool,t);
    x=AtlasRoam_X(x);
    if (!IsActive(found) || !t->live || !ValidPosition(x,y)
     || !ValidPosition(t->x,t->y) || Distance(x,y,t->x,t->y)>1) return FALSE;
    struct AtlasExcursionAnchor *a=&pool->excursions[found-pool->excursions];
    // Actual transport also interrupts the ordinary meal pause.
    AtlasRoam_EndMealRest(t);
    // Actual transport strides are not an autonomous return path.
    t->x=a->x=x;
    t->y=a->y=y;
    t->steps=t->trail=0;
    a->state=ATLAS_EXCURSION_RIDING;
    return TRUE;
}

bool8 AtlasRoam_ExcursionRelease(struct AtlasRoam *pool,struct AtlasTrack *t,s32 x,s32 y)
{
    if (!AtlasRoam_ExcursionMove(pool,t,x,y)) return FALSE;
    const struct AtlasExcursionAnchor *found=FindAnchor(pool,t);
    struct AtlasExcursionAnchor *a=&pool->excursions[found-pool->excursions];
    // Back at the original neighborhood: ordinary existing residency is
    // sufficient. Otherwise protect the exact birth at its new territory.
    if (Distance(t->x,t->y,t->homeX,t->homeY)<=6) *a=(struct AtlasExcursionAnchor){0};
    else a->state=ATLAS_EXCURSION_RETAINED;
    return TRUE;
}

bool8 AtlasRoam_SpatialCommit(struct AtlasRoam *pool,struct AtlasTrack *t,s32 x,s32 y)
{
    const struct AtlasExcursionAnchor *found=FindAnchor(pool,t);
    if (!found || (found->state!=ATLAS_EXCURSION_RESERVED_NEW && found->state!=ATLAS_EXCURSION_RESERVED_REUSE)
        || !t->live || t->layer!=ATLAS_LAYER_SURFACE || !ValidPosition(x,y)
        || !ValidPosition(t->x,t->y) || !Distance(t->x,t->y,x,y)
        || Distance(t->x,t->y,x,y)>ATLAS_SPATIAL_LOCAL_RADIUS
        || AtlasRoam_OccupiedLayer(pool,x,y,t->layer))return FALSE;
    struct AtlasExcursionAnchor *a=&pool->excursions[found-pool->excursions];
    t->x=a->x=x;t->y=a->y=y;
    t->trail=t->steps=0;t->wait=ATLAS_RETRACE_TICKS;t->mealRest=FALSE;
    t->live=FALSE;
    a->state=ATLAS_EXCURSION_RETAINED;
    return TRUE;
}

void AtlasRoam_SpatialArrived(struct AtlasRoam *pool,struct AtlasTrack *t)
{
    const struct AtlasExcursionAnchor *found=FindAnchor(pool,t);
    if (found && found->state==ATLAS_EXCURSION_RETAINED && t->live
        && Distance(t->x,t->y,t->homeX,t->homeY)<=6)
        pool->excursions[found-pool->excursions]=(struct AtlasExcursionAnchor){0};
}

// Choose a replacement without changing the pool. Preserve the 50-track
// surface budget until another layer is visited, then its original 10-track
// residency floor. Both native actors and relocated anchors are protected.
static const struct AtlasTrack *EvictionCandidate(const struct AtlasRoam *pool,unsigned layer)
{
    enum { LAYER_RESIDENCY_FLOOR = 10 };
    unsigned sameCount=0;
    const struct AtlasTrack *same=NULL,*other=NULL;
    for (unsigned i=0;i<pool->count;i++)
    {
        const struct AtlasTrack *t=&pool->tracks[i];
        bool8 match=t->layer==layer;
        if (match) sameCount++;
        if (t->live || FindAnchor(pool,t)) continue;
        const struct AtlasTrack **victim=match ? &same : &other;
        if (!*victim || t->age>(*victim)->age) *victim=t;
    }
    return sameCount<LAYER_RESIDENCY_FLOOR && other ? other : same ? same : other;
}

static const struct AtlasTrack *AttachmentSlot(const struct AtlasRoam *pool,
                                              const struct AtlasActorSpawnKey *key,s32 x,s32 y)
{
    if (!pool || !AtlasActor_SpawnKeyValid(key) || pool->count>ATLAS_TRACKS
     || y < -ATLAS_WORLD_HALF_HEIGHT || y>=ATLAS_WORLD_HALF_HEIGHT) return NULL;
    if (pool->count && (pool->seed!=key->worldSeed || pool->version!=key->generationVersion)) return NULL;
    const struct AtlasTrack *entry=FindTrack(pool,key);
    if (entry)
    {
        // A retained identity only reattaches at its actual location, never
        // its old seed-selected origin. Active carriers cannot acquire a twin.
        const struct AtlasExcursionAnchor *a=FindAnchor(pool,entry);
        return !a || (!IsActive(a) && !entry->live && entry->x==AtlasRoam_X(x) && entry->y==y) ? entry : NULL;
    }
    return pool->count<ATLAS_TRACKS ? &pool->tracks[pool->count] : EvictionCandidate(pool,key->layer);
}

bool8 AtlasRoam_CanAttach(const struct AtlasRoam *pool,const struct AtlasActorSpawnKey *key,s32 x,s32 y)
{
    return AttachmentSlot(pool,key,x,y)!=NULL;
}

struct AtlasTrack *AtlasRoam_Attach(struct AtlasRoam *pool,const struct AtlasActorSpawnKey *key,s32 x,s32 y)
{
    const struct AtlasTrack *selected=AttachmentSlot(pool,key,x,y);
    if (!selected) return NULL;
    unsigned id=selected-pool->tracks;
    if (!pool->count)
    {
        pool->seed=key->worldSeed;
        pool->version=key->generationVersion;
    }
    struct AtlasTrack *entry=&pool->tracks[id];
    // Members can share a species; only exact birth coordinates and layer
    // distinguish a returning resident from an allocated replacement.
    if (id==pool->count || entry->species!=key->species || entry->layer!=key->layer
     || entry->homeX!=key->worldX || entry->homeY!=key->worldY)
    {
        if (id==pool->count) pool->count++;
        *entry=(struct AtlasTrack){.homeX=key->worldX,.homeY=key->worldY,.species=key->species,.x=AtlasRoam_X(x),.y=y,.layer=key->layer};
    }
    for (unsigned i = 0; i < pool->count; i++)
        if (pool->tracks[i].age < 255) pool->tracks[i].age++;
    entry->age = 0;
    entry->live = TRUE;
    if (!AtlasRoam_MealRemaining(pool,entry))
    {
        entry->mealRest=FALSE;
        entry->wait=ATLAS_RETRACE_TICKS;
    }
    return entry;
}

// Store four reverse cardinal steps. Never infer a path across a teleport.
void AtlasRoam_Record(struct AtlasTrack *t, s32 x, s32 y)
{
    x = AtlasRoam_X(x);
    int dx = AtlasRoam_Delta(t->x,x), dy = t->y-y;
    if (!dx && !dy) return;
    AtlasRoam_EndMealRest(t); // committed world movement, not camera recentering
    if ((dx == 0 && (dy == 1 || dy == -1)) || (dy == 0 && (dx == 1 || dx == -1)))
    {
        unsigned dir = dx ? (dx > 0 ? 1 : 0) : (dy > 0 ? 3 : 2);
        t->trail = (t->trail << 2) | dir;
        if (t->steps < 4) t->steps++;
    }
    else t->steps = t->trail = 0;
    t->x = x;
    t->y = y;
}

bool8 AtlasRoam_OccupiedLayer(const struct AtlasRoam *pool, s32 x, s32 y, unsigned layer)
{
    if (!pool || pool->count>ATLAS_TRACKS || !AtlasActor_LayerValid(layer)) return TRUE;
    for (unsigned i = 0; i < pool->count; i++)
        if (pool->tracks[i].layer == layer && pool->tracks[i].x == x && pool->tracks[i].y == y) return TRUE;
    return FALSE;
}

bool8 AtlasRoam_Occupied(const struct AtlasRoam *pool, s32 x, s32 y)
{
    return AtlasRoam_OccupiedLayer(pool,x,y,ATLAS_LAYER_SURFACE);
}

// Fixed slots keep the update cadence independent of population changes.
struct AtlasTrack *AtlasRoam_Next(struct AtlasRoam *pool)
{
    unsigned slot = pool->phase;
    pool->phase = slot+1 == ATLAS_TRACKS ? 0 : slot+1;
    struct AtlasTrack *t=slot<pool->count ? &pool->tracks[slot] : NULL;
    // Detached expiry is evaluated on the same poll as before. Retain the
    // ordinary wait value for Step's unused-fraction accounting.
    if (t && !t->live && t->mealRest && t->wait<=ATLAS_TRACKS) t->mealRest=FALSE;
    return t;
}

bool8 AtlasRoam_InRange(const struct AtlasRoam *pool,const struct AtlasTrack *t,s32 x,s32 y)
{
    if (!pool || !t || !ValidPosition(x,y) || !ValidPosition(t->x,t->y)) return FALSE;
    const struct AtlasExcursionAnchor *a=FindAnchor(pool,t);
    if (IsActive(a)) return FALSE;
    s32 cx=a ? a->x : t->homeX,cy=a ? a->y : t->homeY;
    if (!ValidPosition(cx,cy)) return FALSE;
    unsigned distance=Distance(x,y,cx,cy);
    return distance<=6 || distance<Distance(t->x,t->y,cx,cy);
}

void AtlasRoam_Step(struct AtlasRoam *pool, struct AtlasTrack *t, bool8 awake,
                    unsigned elapsed, AtlasRoamPermit permit, void *context)
{
    if (t->live || !awake || !elapsed || !permit || !AtlasActor_LayerValid(t->layer)
     || AtlasRoam_ExcursionActive(pool,t)) return;
    if (t->wait > elapsed)
    {
        t->wait -= elapsed;
        return;
    }
    t->mealRest=FALSE;
    // Carry the unused fraction of the polling interval into the next step.
    t->wait = ATLAS_RETRACE_TICKS - (elapsed-t->wait) % ATLAS_RETRACE_TICKS;
    bool8 trail = t->steps != 0;
    unsigned first = t->trail & 3;
    if (!trail)
    {
        u32 choice = (u32)t->homeX ^ (u32)t->homeY ^ pool->seed
                   ^ t->species ^ (++t->turn * 2654435761u)
                   ^ (t->layer == ATLAS_LAYER_UNDERWATER ? 0xD1B54A35u : 0);
        first = (choice ^ (choice >> 16)) & 3;
    }
    for (unsigned attempt=0; attempt<(trail ? 1u : 4u); attempt++)
    {
        unsigned dir = (first+attempt) & 3;
        s32 x = AtlasRoam_X(t->x + (dir == 1) - (dir == 0));
        s32 y = t->y + (dir == 3) - (dir == 2);
        if (y < -ATLAS_WORLD_HALF_HEIGHT || y >= ATLAS_WORLD_HALF_HEIGHT) continue;
        if (!trail && !AtlasRoam_InRange(pool,t,x,y)) continue;
        if (!permit(t,x,y,trail,context) || AtlasRoam_OccupiedLayer(pool,x,y,t->layer)) continue;
        t->x = x;
        t->y = y;
        if (trail)
        {
            t->trail >>= 2;
            t->steps--;
        }
        return;
    }
}

struct AtlasTrack *AtlasRoam_NearLayer(struct AtlasRoam *pool, s32 x, s32 y, unsigned layer)
{
    if (!pool || pool->count>ATLAS_TRACKS || !AtlasActor_LayerValid(layer)) return NULL;
    // Keep admission work bounded while the player traverses empty areas.
    for (unsigned i = 0; i < pool->count && i < 8; i++)
    {
        struct AtlasTrack *t = &pool->tracks[pool->cursor];
        pool->cursor = pool->cursor+1 == pool->count ? 0 : pool->cursor+1;
        if (!t->species || t->live || t->layer!=layer || AtlasRoam_ExcursionActive(pool,t)) continue;
        int dx = AtlasRoam_Delta(t->x,x), dy = t->y-y;
        if (dx < -7 || dx > 7 || dy < -5 || dy > 5) continue;
        if (dx < -1 || dx > 1 || dy < -1 || dy > 1) return t;
    }
    return NULL;
}

struct AtlasTrack *AtlasRoam_Near(struct AtlasRoam *pool, s32 x, s32 y)
{
    return AtlasRoam_NearLayer(pool,x,y,ATLAS_LAYER_SURFACE);
}
