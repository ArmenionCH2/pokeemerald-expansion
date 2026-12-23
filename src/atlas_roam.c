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

struct AtlasTrack *AtlasRoam_Find(struct AtlasRoam *pool, const struct AtlasActorSpawnKey *key)
{
    if (!pool || !AtlasActor_SpawnKeyValid(key) || pool->count>ATLAS_TRACKS
     || pool->seed!=key->worldSeed || pool->version!=key->generationVersion) return NULL;
    for (unsigned i = 0; i < pool->count; i++)
    {
        struct AtlasTrack *t=&pool->tracks[i];
        if (t->layer==key->layer && t->homeX==key->worldX
         && t->homeY==key->worldY && t->species==key->species) return t;
    }
    return NULL;
}

struct AtlasTrack *AtlasRoam_Attach(struct AtlasRoam *pool, const struct AtlasActorSpawnKey *key, s32 x, s32 y)
{
    if (!pool || !AtlasActor_SpawnKeyValid(key) || pool->count>ATLAS_TRACKS
     || y < -ATLAS_WORLD_HALF_HEIGHT || y >= ATLAS_WORLD_HALF_HEIGHT) return NULL;
    if (!pool->count)
    {
        pool->seed=key->worldSeed;
        pool->version=key->generationVersion;
    }
    if (pool->seed!=key->worldSeed || pool->version!=key->generationVersion) return NULL;
    struct AtlasTrack *entry = AtlasRoam_Find(pool,key);
    if (!entry)
    {
        if (pool->count < ATLAS_TRACKS)
            entry = &pool->tracks[pool->count++];
        else
        {
            // Preserve the old 50-track surface pool until another layer is
            // actually visited. At capacity each layer can seed ten tracks,
            // then preferentially recycles its own detached history.
            enum { LAYER_RESIDENCY_FLOOR = 10 };
            unsigned sameCount=0;
            struct AtlasTrack *same=NULL, *other=NULL;
            for (unsigned i = 0; i < pool->count; i++)
            {
                struct AtlasTrack *t = &pool->tracks[i];
                bool8 match=t->layer==key->layer;
                if (match) sameCount++;
                if (t->live) continue;
                struct AtlasTrack **victim=match ? &same : &other;
                if (!*victim || t->age > (*victim)->age) *victim=t;
            }
            entry = sameCount < LAYER_RESIDENCY_FLOOR && other ? other : same ? same : other;
            if (!entry) return NULL;
        }
        *entry = (struct AtlasTrack){.homeX=key->worldX,.homeY=key->worldY,.species=key->species,.x=AtlasRoam_X(x),.y=y,.layer=key->layer};
    }
    for (unsigned i = 0; i < pool->count; i++)
        if (pool->tracks[i].age < 255) pool->tracks[i].age++;
    entry->age = 0;
    entry->live = TRUE;
    entry->wait = ATLAS_RETRACE_TICKS;
    return entry;
}

// Store four reverse cardinal steps. Never infer a path across a teleport.
void AtlasRoam_Record(struct AtlasTrack *t, s32 x, s32 y)
{
    x = AtlasRoam_X(x);
    int dx = AtlasRoam_Delta(t->x,x), dy = t->y-y;
    if (!dx && !dy) return;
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
    return slot < pool->count ? &pool->tracks[slot] : NULL;
}

bool8 AtlasRoam_InRange(const struct AtlasTrack *t, s32 x, s32 y)
{
    int dx = AtlasRoam_Delta(x,t->homeX), dy = y-t->homeY;
    int ox = AtlasRoam_Delta(t->x,t->homeX), oy = t->y-t->homeY;
    int distance = (dx<0 ? -dx : dx) + (dy<0 ? -dy : dy);
    return distance<=6 || distance<(ox<0 ? -ox : ox)+(oy<0 ? -oy : oy);
}

void AtlasRoam_Step(struct AtlasRoam *pool, struct AtlasTrack *t, bool8 awake,
                    unsigned elapsed, AtlasRoamPermit permit, void *context)
{
    if (t->live || !awake || !elapsed || !permit || !AtlasActor_LayerValid(t->layer)) return;
    if (t->wait > elapsed)
    {
        t->wait -= elapsed;
        return;
    }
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
        if (!trail && !AtlasRoam_InRange(t,x,y)) continue;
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
        if (!t->species || t->live || t->layer!=layer) continue;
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
