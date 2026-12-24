#ifndef GUARD_ATLAS_NATIVE_FALL_ART_H
#define GUARD_ATLAS_NATIVE_FALL_ART_H
#include "atlas_cascade_art.h"
#include "atlas_hydraulic_banks.h"
#include "atlas_ford.h"
#include "atlas_surface_depth.h"

/* General's resident stock metatile words, not Atlas metatile IDs.
 * Route119 / Route114: native lip with stone corners, repeated falling
 * face, then shadowed ordinary water. Ever Grande's bright C1 foam belongs
 * to the separate large-fall grammar. No additional graphics or palette. */
#define ATLAS_ROUTE_FALL_ART_NONE 0xFFFF
enum AtlasRouteFallArt
{
    ATLAS_ROUTE_FALL_FEEDER = 0x170,
    ATLAS_ROUTE_FALL_FEEDER_LEFT = 0x190,
    ATLAS_ROUTE_FALL_FEEDER_RIGHT = 0x192,
    ATLAS_ROUTE_FALL_BANK_NW = 0x188, ATLAS_ROUTE_FALL_BANK_N = 0x189,
    ATLAS_ROUTE_FALL_BANK_NE = 0x18A,
    ATLAS_ROUTE_FALL_INSET_NW = 0x198, ATLAS_ROUTE_FALL_INSET_NE = 0x19A,
    ATLAS_ROUTE_FALL_LIP = 0x0B3,
    ATLAS_ROUTE_FALL_LIP_LEFT = 0x0BB,
    ATLAS_ROUTE_FALL_LIP_RIGHT = 0x0BC,
    ATLAS_ROUTE_FALL_FACE = 0x0B9,
    ATLAS_ROUTE_FALL_TOE = 0x034,
    ATLAS_ROUTE_FALL_TOE_LEFT = 0x02C,
    ATLAS_ROUTE_FALL_TOE_RIGHT = 0x03C,
};

static inline bool8 AtlasRouteFall_DryWall(u16 entry,u16 semantic)
{
    unsigned id=entry&1023;
    return (entry&0xFC00)==0x3400
        && id>=ATLAS_ROCK_CLIFF_FIRST && id<ATLAS_ROCK_CLIFF_FIRST+47
        && (AtlasHydraulicBank_IsEscarpment(semantic) || AtlasHydraulicBank_IsGorgeWall(semantic));
}

/* Require actual ready river cells and their packed collision/elevation,
 * not water-looking art on another physical terrain domain. */
static inline bool8 AtlasRouteFall_River(u16 entry,u16 semantic,unsigned code)
{
    return (entry&0xFC00)==0x3400
        && (!(semantic&0x80) || (AtlasWorld_Generation()>=44 && code==ATLAS_HYDRAULIC_PLUNGE_POOL
                                && (semantic&0xF0)==0x80))
        && (semantic&3)==ATLAS_RIVER && AtlasHydraulic_Code(semantic)==code
        && (code==ATLAS_HYDRAULIC_SMALL_LIP || code==ATLAS_HYDRAULIC_SMALL_FACE
            ? AtlasCascade_Candidate(entry&1023) : AtlasSwim_Water(entry));
}

/* A tiny ready-only stencil; never sample terrain or mutate the map.
 * Return NONE for a stale/mismatched neighbor, malformed role transition,
 * or non-rectangular falling row. A proven center may still draw its
 * plain native lip/face through AtlasCascade_Compose while awaiting a
 * complete stencil: it must not invent a shoreline silhouette. */
static inline u16 AtlasRouteFall_Select(const u16 *map,s32 x,s32 y,unsigned id,bool8 ordinary)
{
    if (AtlasWorld_Generation()<41 || !AtlasStream_HasHydraulics()
        || (!AtlasCascade_Candidate(id) && !AtlasSwim_Water(id)))
        return ATLAS_ROUTE_FALL_ART_NONE;
    u16 entry,semantic;
    if (!AtlasStream_ReadLocalSemantics(map,x,y,&entry,&semantic)
        || (entry&1023)!=id)
        return ATLAS_ROUTE_FALL_ART_NONE;
    unsigned code=AtlasHydraulic_Code(semantic);
    if ((!ordinary && !code) || (code && code<ATLAS_HYDRAULIC_SMALL_LIP)
        || code>ATLAS_HYDRAULIC_SMALL_FOOT || !AtlasRouteFall_River(entry,semantic,code))
        return ATLAS_ROUTE_FALL_ART_NONE;

    u16 neighbor[4],meaning[4];
    static const s8 dx[]={0,0,-1,1},dy[]={-1,1,0,0};
    // North/south: associate ordinary water only with the immediate
    // narrow feeder and receiving rows of a real small cascade.
    for (unsigned i=0;i<2;i++)
        if (!AtlasStream_ReadLocalSemantics(map,x+dx[i],y+dy[i],&neighbor[i],&meaning[i]))
            return ATLAS_ROUTE_FALL_ART_NONE;
    unsigned north=AtlasHydraulic_Code(meaning[0]),south=AtlasHydraulic_Code(meaning[1]);
    if (!AtlasRouteFall_River(neighbor[0],meaning[0],north)
        || !AtlasRouteFall_River(neighbor[1],meaning[1],south))
        return ATLAS_ROUTE_FALL_ART_NONE;
    if (code==ATLAS_HYDRAULIC_SMALL_LIP)
    {
        if (north || south!=ATLAS_HYDRAULIC_SMALL_FACE)
            return ATLAS_ROUTE_FALL_ART_NONE;
    }
    else if (code==ATLAS_HYDRAULIC_SMALL_FACE)
    {
        if ((north!=ATLAS_HYDRAULIC_SMALL_LIP && north!=ATLAS_HYDRAULIC_SMALL_FACE)
            || (south!=ATLAS_HYDRAULIC_SMALL_FACE && south!=ATLAS_HYDRAULIC_SMALL_FOOT))
            return ATLAS_ROUTE_FALL_ART_NONE;
    }
    else if (code==ATLAS_HYDRAULIC_SMALL_FOOT)
    {
        if (north!=ATLAS_HYDRAULIC_SMALL_FACE || (south && south!=ATLAS_HYDRAULIC_PLUNGE_POOL))
            return ATLAS_ROUTE_FALL_ART_NONE;
    }
    else
    {
        if (!((!north && south==ATLAS_HYDRAULIC_SMALL_LIP)
            || (north==ATLAS_HYDRAULIC_SMALL_FOOT && !south))
            || AtlasStream_Ford(map,x,y,NULL))
            return ATLAS_ROUTE_FALL_ART_NONE;
    }

    bool8 edge[2];
    bool8 falling=code==ATLAS_HYDRAULIC_SMALL_LIP || code==ATLAS_HYDRAULIC_SMALL_FACE;
    for (unsigned i=2;i<4;i++)
    {
        if (!AtlasStream_ReadLocalSemantics(map,x+dx[i],y+dy[i],&neighbor[i],&meaning[i]))
            return ATLAS_ROUTE_FALL_ART_NONE;
        edge[i-2]=(meaning[i]&3)==ATLAS_DRY;
        if (edge[i-2])
        {
            if (falling && !AtlasRouteFall_DryWall(neighbor[i],meaning[i]))
                return ATLAS_ROUTE_FALL_ART_NONE;
        }
        else if (!AtlasRouteFall_River(neighbor[i],meaning[i],code))
            return ATLAS_ROUTE_FALL_ART_NONE;
    }
    if (edge[0] && edge[1])
        return ATLAS_ROUTE_FALL_ART_NONE; // Native recipes have at least two columns.
    if (code==ATLAS_HYDRAULIC_SMALL_LIP)
        return edge[0]?ATLAS_ROUTE_FALL_LIP_LEFT:edge[1]?ATLAS_ROUTE_FALL_LIP_RIGHT:ATLAS_ROUTE_FALL_LIP;
    if (code==ATLAS_HYDRAULIC_SMALL_FACE)
        return ATLAS_ROUTE_FALL_FACE;
    if (code==ATLAS_HYDRAULIC_SMALL_FOOT)
        return edge[0]?ATLAS_ROUTE_FALL_TOE_LEFT:edge[1]?ATLAS_ROUTE_FALL_TOE_RIGHT:ATLAS_ROUTE_FALL_TOE;
    return edge[0]?ATLAS_ROUTE_FALL_FEEDER_LEFT:edge[1]?ATLAS_ROUTE_FALL_FEEDER_RIGHT:ATLAS_ROUTE_FALL_FEEDER;
}

static inline u16 AtlasRouteFall_Art(const u16 *map,s32 x,s32 y,unsigned id)
{
    return AtlasRouteFall_Select(map,x,y,id,TRUE);
}

/* Trace a short, ready, uninterrupted lane of river to a genuine lip or
 * receiving toe. Reading only the neighbors of the visible tile prevents
 * a waterfall from recoloring disconnected, parallel or distant streams.
 * Exact straight edges use the stock bank; at a bend the real Atlas bank
 * foreground stays above the native blue plane. No terrain/sprite writes. */
struct AtlasOutletArt { u16 native; u8 feather; bool8 keepBank; };
enum { ATLAS_OUTLET_REACH=5 };
/* An eight-neighbor ready mask of the actual Gen44 receiving basin.
 * The fixed Gen43 search can only see straight columns under the toe;
 * the widened physical pool also contains lanes outside that footprint.
 * Code 8 is written only by hydrology inside its measured pool. At a
 * bend, select the General Route119 bank whose silhouette matches
 * the real dry contacts. Other/compound/material-sensitive shores
 * retain their procedural shore words above the same blue water. */
static inline bool8 AtlasRouteFall_Pool(const u16 *map,s32 x,s32 y,struct AtlasOutletArt *out)
{
    // The caller has already proven the READY center is genuine pool.
    // The published bank metatile encodes its sampled surrounding land.
    // Camera prefetch can draw the row just before all adjacent entries
    // are READY. Use the known blue water and existing bank in that case;
    // an unfinished corner must never leave a permanent pale stripe.
    *out=(struct AtlasOutletArt){ATLAS_ROUTE_FALL_FEEDER,0,TRUE};
    static const s8 dx[]={0,1,0,-1,1,1,-1,-1},dy[]={-1,0,1,0,-1,1,1,-1};
    unsigned dry=0;
    bool8 mismatchedMaterial=FALSE,tail=FALSE;
    for (unsigned i=0;i<8;i++)
    {
        u16 entry,sem;
        if (!AtlasStream_ReadLocalSemantics(map,x+dx[i],y+dy[i],&entry,&sem))
            return TRUE;
        if ((sem&3)==ATLAS_DRY)
        {
            dry|=1u<<i;
            // A snow or sand bank needs its own Atlas foreground. D8
            // and rocky terrain are compatible with original stone edging.
            unsigned m=(sem>>2)&3;
            if (m==1 || m==3) mismatchedMaterial=TRUE;
        }
        else
        {
            unsigned code=AtlasHydraulic_Code(sem);
            if (!AtlasRouteFall_River(entry,sem,code)) return TRUE;
            if (i==2 && !code) tail=TRUE;
        }
    }
    unsigned edges=dry&15u;
    u16 native=ATLAS_ROUTE_FALL_FEEDER;
    bool8 keep=FALSE;
    if (edges==0 && !(dry&(ATLAS_DEPTH_SE|ATLAS_DEPTH_SW)))
    {
        unsigned topCorners=dry&(ATLAS_DEPTH_NW|ATLAS_DEPTH_NE);
        if (topCorners==(ATLAS_DEPTH_NE|ATLAS_DEPTH_NW)) keep=TRUE;
        else if (topCorners) native=topCorners==ATLAS_DEPTH_NW?ATLAS_ROUTE_FALL_INSET_NW:ATLAS_ROUTE_FALL_INSET_NE;
    }
    else if (edges==ATLAS_DEPTH_W && !(dry&(ATLAS_DEPTH_NE|ATLAS_DEPTH_SE))) native=ATLAS_ROUTE_FALL_FEEDER_LEFT;
    else if (edges==ATLAS_DEPTH_E && !(dry&(ATLAS_DEPTH_NW|ATLAS_DEPTH_SW))) native=ATLAS_ROUTE_FALL_FEEDER_RIGHT;
    else if (edges==ATLAS_DEPTH_N && !(dry&(ATLAS_DEPTH_SE|ATLAS_DEPTH_SW))) native=ATLAS_ROUTE_FALL_BANK_N;
    else if (edges==(ATLAS_DEPTH_N|ATLAS_DEPTH_W) && !(dry&ATLAS_DEPTH_SE)) native=ATLAS_ROUTE_FALL_BANK_NW;
    else if (edges==(ATLAS_DEPTH_N|ATLAS_DEPTH_E) && !(dry&ATLAS_DEPTH_SW)) native=ATLAS_ROUTE_FALL_BANK_NE;
    else keep=TRUE;
    out->feather=tail?ATLAS_DEPTH_S:0;
    out->keepBank=keep || tail || mismatchedMaterial;
    out->native=out->keepBank?ATLAS_ROUTE_FALL_FEEDER:native;
    return TRUE;
}

static inline bool8 AtlasRouteFall_Outlet(const u16 *map,s32 x,s32 y,unsigned id,struct AtlasOutletArt *out)
{
    u16 entry,sem;
    if (!out || !AtlasSwim_Water(id)) return FALSE;
    unsigned generation=AtlasWorld_Generation();
    bool8 hazard=AtlasStream_HasHydraulics();
    if (generation<43 || (generation<44 && !hazard)
        || !AtlasStream_ReadLocalSemantics(map,x,y,&entry,&sem)
        || (entry&1023)!=id)
        return FALSE;
    if (generation>=44 && (sem&0xF0)==0x80
        && AtlasRouteFall_River(entry,sem,ATLAS_HYDRAULIC_PLUNGE_POOL))
        return AtlasRouteFall_Pool(map,x,y,out);
    // The pool itself is swimmable, not counted by the hazard fast path.
    // A camera at its edge need not have an active falling face in the ring.
    if (!hazard || (sem&0xF0) || !AtlasRouteFall_River(entry,sem,0)) return FALSE;
    unsigned dist=0;
    int direction=0;
    for (int d=-1;d<=1;d+=2)
    {
        unsigned goal=d>0?ATLAS_HYDRAULIC_SMALL_LIP:ATLAS_HYDRAULIC_SMALL_FOOT;
        for (unsigned n=1;n<=ATLAS_OUTLET_REACH;n++)
        {
            if (!AtlasStream_ReadLocalSemantics(map,x,y+d*(s32)n,&entry,&sem)) break;
            if (AtlasRouteFall_River(entry,sem,goal))
            {
                // Demand a real face on the other side, not a lone role
                // spilled onto ordinary water during a stream transition.
                if (AtlasStream_ReadLocalSemantics(map,x,y+d*((s32)n+1),&entry,&sem)
                    && AtlasRouteFall_River(entry,sem,ATLAS_HYDRAULIC_SMALL_FACE))
                { direction=d;dist=n; }
                break;
            }
            if ((sem&0xF0) || !AtlasRouteFall_River(entry,sem,0)) break;
        }
        if (dist) break;
    }
    if (!dist || AtlasStream_Ford(map,x,y,NULL)) return FALSE;
    unsigned mask=0;
    bool8 straight=TRUE;
    for (int side=-1;side<=1;side+=2)
    {
        int dry=-1;
        for (int row=-1;row<=1;row++)
        {
            if (!AtlasStream_ReadLocalSemantics(map,x+side,y+row,&entry,&sem)) return FALSE;
            bool8 land=(sem&3)==ATLAS_DRY;
            if (!land && !AtlasRouteFall_River(entry,sem,AtlasHydraulic_Code(sem))) return FALSE;
            if (dry>=0 && dry!=land) straight=FALSE;
            dry=land;
            if (!row && land) mask|=side<0?1:2;
        }
    }
    out->feather=dist==ATLAS_OUTLET_REACH?(direction>0?ATLAS_DEPTH_N:ATLAS_DEPTH_S):0;
    out->keepBank=(!straight || mask==3 || out->feather);
    out->native=!out->keepBank && mask==1?ATLAS_ROUTE_FALL_FEEDER_LEFT
               :!out->keepBank && mask==2?ATLAS_ROUTE_FALL_FEEDER_RIGHT:ATLAS_ROUTE_FALL_FEEDER;
    return TRUE;
}
#endif
