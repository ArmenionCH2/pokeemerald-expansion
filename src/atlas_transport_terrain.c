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
            unsigned material=AtlasSlope_Material(previous&1023);
            /* Native grade deliberately returns 0 for unsupported art.
             * Refuse to conflate that unknown with a flat step. */
            if (material<4 && AtlasSlope_Material(entry&1023)==material
                && ((prior>>2)&3)==material && ((semantic>>2)&3)==material)
            {
                out->grade=AtlasClimb_Grade(previous,entry,prior,semantic,nextY-y);
                if (out->grade || !((prior^semantic)&0x70))
                    out->flags|=ATLAS_TRANSPORT_READ_GRADE_KNOWN;
            }
        }
    }
    else if ((semantic&3)!=ATLAS_DRY && AtlasStream_Swimmable(map,nextX,nextY))
    {
        out->flags|=ATLAS_TRANSPORT_READ_SWIM|ATLAS_TRANSPORT_READ_DEPTH_KNOWN;
        // Water's native on-foot collision remains intact; swimming and
        // fords are explicit engine exceptions, never floor assertions.
        if (AtlasStream_Ford(map,nextX,nextY,NULL))
            out->flags|=ATLAS_TRANSPORT_READ_FORD;
        else out->depthMeters=AtlasStream_Depth(map,nextX,nextY);
    }
    else if ((entry&1023)==ATLAS_ICE_LAKE || (entry&1023)==ATLAS_ICE_SEA)
        out->flags|=ATLAS_TRANSPORT_READ_ICE;
    return TRUE;
}
