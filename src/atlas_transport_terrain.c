#include "global.h"
#include "atlas_transport_terrain.h"
#include "atlas_world.h"
#include "atlas_swim.h"
#include "atlas_ford.h"
#include "atlas_climb.h"
#include "atlas_tile_rules.h"

static bool8 InGrid(s32 x,s32 y)
{
    return (u32)x < 35 && (u32)y < 34;
}

static bool8 CaveTile(const u16 *map,s32 x,s32 y,u16 *entry)
{
    if (!map || !InGrid(x,y)) return FALSE;
    u16 tile=map[y*35+x];
    unsigned role=AtlasRules_CaveRole(tile);
    if (role==ATLAS_INTERIOR_INVALID || role==ATLAS_INTERIOR_UNUSED
        || (tile&0xFC00)!=(PACK_ELEVATION(3)|PACK_COLLISION(role!=ATLAS_INTERIOR_FLOOR))) return FALSE;
    *entry=tile;
    return TRUE;
}

/* Require the actual authoritative ready cell even for a dry bank.
 * A zero depth means a known unusable water lane, not a missing sample.
 * Depth already applies the exact native swim/hydraulic/ford gates. */
static bool8 WetLaneDepth(const u16 *map,s32 x,s32 y,u16 *depth)
{
    u16 entry,semantic;
    if (!AtlasStream_ReadLocalSemantics(map,x,y,&entry,&semantic)) return FALSE;
    *depth=(semantic&3)!=ATLAS_DRY ? AtlasStream_Depth(map,x,y) : 0;
    return TRUE;
}

static void WaterEdge(const u16 *map,s32 x,s32 y,s32 nx,s32 ny,
                      struct AtlasTransportReadout *out)
{
    u16 source,ls,ld,rs,rd;
    s32 dx=ny-y,dy=x-nx;
    if (!out->depthMeters || !WetLaneDepth(map,x,y,&source) || !source
        || !WetLaneDepth(map,x-dx,y-dy,&ls)
        || !WetLaneDepth(map,nx-dx,ny-dy,&ld)
        || !WetLaneDepth(map,x+dx,y+dy,&rs)
        || !WetLaneDepth(map,nx+dx,ny+dy,&rd)) return;
    out->sourceDepthMeters=source;
    out->leftDepthMeters=ls<ld ? ls : ld;
    out->rightDepthMeters=rs<rd ? rs : rd;
    out->flags|=ATLAS_TRANSPORT_READ_WATER_EDGE_KNOWN;
}

bool8 AtlasTransportTerrain_Sample(const u16 *map,bool8 cave,s32 x,s32 y,
                                    s32 nextX,s32 nextY,struct AtlasTransportReadout *out)
{
    if (!out) return FALSE;
    memset(out,0,sizeof(*out));
    u16 entry,semantic,previous,prior;
    bool8 cardinal=InGrid(x,y) && InGrid(nextX,nextY)
        && ((x==nextX && (y==nextY-1 || y==nextY+1))
         || (y==nextY && (x==nextX-1 || x==nextX+1)));
    if (cave)
    {
        if (!CaveTile(map,nextX,nextY,&entry)) return FALSE;
        out->entry=entry;
        out->flags=ATLAS_TRANSPORT_READ_VALID|ATLAS_TRANSPORT_READ_CAVE;
        if (entry&0xC00) out->flags|=ATLAS_TRANSPORT_READ_BLOCKED;
        else
        {
            out->flags|=ATLAS_TRANSPORT_READ_DRY;
            // No numeric floor or grade exists in native caves.
            if (cardinal && CaveTile(map,x,y,&previous) && !(previous&0xC00))
            {
                s32 dx=nextY-y,dy=x-nextX;
                u16 left,right;
                if (CaveTile(map,nextX-dx,nextY-dy,&left)
                    && CaveTile(map,nextX+dx,nextY+dy,&right))
                {
                    out->corridorWidth=1+!(left&0xC00)+!(right&0xC00);
                    out->flags|=ATLAS_TRANSPORT_READ_CORRIDOR_KNOWN;
                }
            }
        }
        return TRUE;
    }
    if (!AtlasStream_ReadLocalSemantics(map,nextX,nextY,&entry,&semantic)) return FALSE;
    out->entry=entry;
    out->flags=ATLAS_TRANSPORT_READ_VALID;
    if (entry&0xC00) out->flags|=ATLAS_TRANSPORT_READ_BLOCKED;
    if ((semantic&3)==ATLAS_DRY && !(entry&0xC00))
    {
        out->flags|=ATLAS_TRANSPORT_READ_DRY|ATLAS_TRANSPORT_READ_FLOOR_KNOWN;
        out->floorIndex=semantic>>8;
        out->reliefTier=(semantic>>4)&7;
        if (cardinal && AtlasStream_ReadLocalSemantics(map,x,y,&previous,&prior)
            && !(previous&0xC00) && !(prior&3))
        {
            // A perpendicular three-tile stencil establishes a bounded
            // corridor, never infinite lateral clearance or an actor-free lane.
            s32 dx=nextY-y,dy=x-nextX;
            u16 left,right,leftSem,rightSem;
            if (AtlasStream_ReadLocalSemantics(map,nextX-dx,nextY-dy,&left,&leftSem)
                && AtlasStream_ReadLocalSemantics(map,nextX+dx,nextY+dy,&right,&rightSem))
            {
                out->corridorWidth=1+(!(left&0xC00) && !(leftSem&3))
                                   +(!(right&0xC00) && !(rightSem&3));
                out->flags|=ATLAS_TRANSPORT_READ_CORRIDOR_KNOWN;
            }
            // Equal native ordinal floor and terrace is flat in the terrain
            // model even if the tiles' art cannot participate in a ramp.
            if (!((prior^semantic)&0xFF70))
                out->flags|=ATLAS_TRANSPORT_READ_LEVEL_MODEL;
            // Native grade returns zero for unsupported art as well as
            // genuine level ground. Share its domain, including dunes.
            out->grade=AtlasClimb_Grade(previous,entry,prior,semantic,nextY-y);
            if (AtlasClimb_GradeKnown(previous,entry,prior,semantic,out->grade))
                out->flags|=ATLAS_TRANSPORT_READ_GRADE_KNOWN;
        }
    }
    else if ((semantic&3)!=ATLAS_DRY && AtlasStream_Swimmable(map,nextX,nextY))
    {
        out->flags|=ATLAS_TRANSPORT_READ_SWIM|ATLAS_TRANSPORT_READ_DEPTH_KNOWN;
        // Water's native on-foot collision remains intact; swimming and
        // fords are explicit engine exceptions, never floor assertions.
        if (AtlasStream_Ford(map,nextX,nextY,NULL))
            out->flags|=ATLAS_TRANSPORT_READ_FORD;
        else
        {
            out->depthMeters=AtlasStream_Depth(map,nextX,nextY);
            if (cardinal) WaterEdge(map,x,y,nextX,nextY,out);
        }
    }
    else if ((entry&1023)==ATLAS_ICE_LAKE || (entry&1023)==ATLAS_ICE_SEA)
        out->flags|=ATLAS_TRANSPORT_READ_ICE;
    return TRUE;
}

/* Each lane uses the same authoritative bed and water gate as the player.
 * Dry, shallow or bed-solid lanes are known unusable, never inferred clear. */
static bool8 DiveLaneDepth(const u16 *map,s32 x,s32 y,u16 *depth,u16 *entry)
{
    u16 semantic;
    if (!AtlasStream_ReadLocalSemantics(map,x,y,entry,&semantic)) return FALSE;
    *depth=(semantic&3)!=ATLAS_DRY && AtlasStream_SubmergedPassable(map,x,y)
        ? AtlasStream_Depth(map,x,y) : 0;
    return TRUE;
}

bool8 AtlasTransportTerrain_SampleDive(const u16 *map,s32 x,s32 y,s32 nx,s32 ny,
                                      struct AtlasTransportReadout *out)
{
    if (!out) return FALSE;
    memset(out,0,sizeof(*out));
    if (!InGrid(x,y) || !InGrid(nx,ny) ||
        !((x==nx && (y==ny-1 || y==ny+1)) ||
          (y==ny && (x==nx-1 || x==nx+1)))) return FALSE;
    u16 source,dest,ls,ld,rs,rd,entry,ignored;
    s32 dx=ny-y,dy=x-nx;
    if (!DiveLaneDepth(map,x,y,&source,&ignored) || !source ||
        !DiveLaneDepth(map,nx,ny,&dest,&entry) || !dest ||
        !DiveLaneDepth(map,x-dx,y-dy,&ls,&ignored) ||
        !DiveLaneDepth(map,nx-dx,ny-dy,&ld,&ignored) ||
        !DiveLaneDepth(map,x+dx,y+dy,&rs,&ignored) ||
        !DiveLaneDepth(map,nx+dx,ny+dy,&rd,&ignored)) return FALSE;
    out->entry=entry;
    out->flags=ATLAS_TRANSPORT_READ_VALID|ATLAS_TRANSPORT_READ_SWIM
        |ATLAS_TRANSPORT_READ_DEPTH_KNOWN|ATLAS_TRANSPORT_READ_DIVE_EDGE_KNOWN;
    if (entry&0xC00) out->flags|=ATLAS_TRANSPORT_READ_BLOCKED;
    out->sourceDepthMeters=source;
    out->depthMeters=dest;
    if (ls && ld)
    {
        out->leftDepthMeters=ls<ld ? ls : ld;
        out->leftMaxDepthMeters=ls>ld ? ls : ld;
    }
    if (rs && rd)
    {
        out->rightDepthMeters=rs<rd ? rs : rd;
        out->rightMaxDepthMeters=rs>rd ? rs : rd;
    }
    return TRUE;
}

/* Outdoor ground can lie underneath a flying carrier. Collision remains
 * intact in the map; only the specifically recognized air edge may use
 * this abstraction. No underground or portal class is inferred open. */
struct SkyCell
{
    u16 entry,semantic;
    bool8 air,pad;
};

static bool8 ReadSkyCell(const u16 *map,s32 x,s32 y,struct SkyCell *out)
{
    if (!AtlasStream_ReadLocalSemantics(map,x,y,&out->entry,&out->semantic)) return FALSE;
    unsigned role=AtlasRules_Placement(out->entry);
    // All recognized actual outdoor entries use native elevation three.
    out->air=(out->entry&0xF000)==PACK_ELEVATION(3)
        && role!=ATLAS_UNASSIGNED && role!=ATLAS_CAVE_ONLY && role!=ATLAS_PORTAL;
    out->pad=out->air && !(out->entry&0xC00) && !(out->semantic&3)
        && role!=ATLAS_WATER_SURFACE && role!=ATLAS_CROWN && role!=ATLAS_BOULDER
        && !AtlasTiles_IsCliff(out->entry&1023);
    return TRUE;
}

static bool8 SamePad(const struct SkyCell *a,const struct SkyCell *b)
{
    // Raw height and relief tier are ordinal, not physical elevation.
    // All cells in a pad must share the two verified center ordinals.
    return a->pad && b->pad && !((a->semantic^b->semantic)&0xFF70);
}

bool8 AtlasTransportTerrain_SampleSky(const u16 *map,s32 x,s32 y,s32 nx,s32 ny,
                                     struct AtlasTransportReadout *out)
{
    if (!out) return FALSE;
    memset(out,0,sizeof(*out));
    if (!InGrid(x,y) || !InGrid(nx,ny) ||
        !((x==nx && (y==ny-1 || y==ny+1)) ||
          (y==ny && (x==nx-1 || x==nx+1)))) return FALSE;
    struct SkyCell a,b,ls,ld,rs,rd;
    s32 dx=ny-y,dy=x-nx;
    if (!ReadSkyCell(map,x,y,&a) || !a.air ||
        !ReadSkyCell(map,nx,ny,&b) || !b.air ||
        !ReadSkyCell(map,x-dx,y-dy,&ls) ||
        !ReadSkyCell(map,nx-dx,ny-dy,&ld) ||
        !ReadSkyCell(map,x+dx,y+dy,&rs) ||
        !ReadSkyCell(map,nx+dx,ny+dy,&rd)) return FALSE;
    out->entry=b.entry;
    out->flags=ATLAS_TRANSPORT_READ_VALID|ATLAS_TRANSPORT_READ_AIR_EDGE_KNOWN;
    if (b.entry&0xC00) out->flags|=ATLAS_TRANSPORT_READ_BLOCKED;
    if (b.pad) out->flags|=ATLAS_TRANSPORT_READ_DRY;
    out->corridorWidth=1+(ls.air && ld.air)+(rs.air && rd.air);
    if (SamePad(&a,&b))
    {
        out->flags|=ATLAS_TRANSPORT_READ_SKY_PAD_KNOWN;
        out->skyPadWidth=1+(SamePad(&a,&ls) && SamePad(&a,&ld))
                          +(SamePad(&a,&rs) && SamePad(&a,&rd));
    }
    return TRUE;
}
