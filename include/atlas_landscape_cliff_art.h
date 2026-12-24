#ifndef GUARD_ATLAS_LANDSCAPE_CLIFF_ART_H
#define GUARD_ATLAS_LANDSCAPE_CLIFF_ART_H
#include "atlas_hydraulic_banks.h"
#include "atlas_hydraulic.h"

/* General's original long cliff returns and front pieces. The native
 * graphics already occupy primary VRAM. The renderer only chooses words
 * on a real gen42 blocked gorge cell; the packed Atlas entry, collision,
 * material, grade and navigation remain unchanged. */
enum AtlasLandscapeCliffMetatile
{
    ATLAS_GORGE_WEST_EDGE = 0x070, ATLAS_GORGE_EAST_EDGE = 0x072,
    ATLAS_GORGE_WEST_FACE = 0x073, ATLAS_GORGE_EAST_FACE = 0x075,
    ATLAS_GORGE_WEST_HEEL = 0x078, ATLAS_GORGE_EAST_HEEL = 0x07A,
    ATLAS_GORGE_SINGLE_FRONT = 0x079,
    ATLAS_GORGE_WEST_TURN = 0x07B, ATLAS_GORGE_EAST_TURN = 0x07D,
    ATLAS_GORGE_CREST = 0x07C, ATLAS_GORGE_FOOT = 0x091, ATLAS_GORGE_BODY = 0x0A9,
    ATLAS_GORGE_EAST_CONCAVE = 0x074, ATLAS_GORGE_WEST_CONCAVE = 0x089,
    ATLAS_GORGE_SAND_WEST_EDGE = 0x088, ATLAS_GORGE_SAND_EAST_EDGE = 0x08A,
    ATLAS_GORGE_SAND_WEST_HEEL = 0x090, ATLAS_GORGE_SAND_EAST_HEEL = 0x092,
};
enum { ATLAS_GORGE_NATIVE_FLOOR=255, ATLAS_GORGE_MIN_ART_DROP=2 };
struct AtlasLandscapeNeighbor { u16 entry, semantic; };

static inline bool8 AtlasLandscapeCliff_Wall(struct AtlasLandscapeNeighbor a)
{
    unsigned id=a.entry&1023;
    return (a.entry&0xFC00)==0x3400
        && id>=ATLAS_ROCK_CLIFF_FIRST && id<ATLAS_ROCK_CLIFF_FIRST+47
        && AtlasHydraulicBank_IsGorgeWall(a.semantic);
}

/* Adjacent genuine natural cliff contours can establish connectivity,
 * but the new camera art is never drawn on an unrelated natural tile. */
static inline bool8 AtlasLandscapeCliff_Connected(struct AtlasLandscapeNeighbor a,unsigned height)
{
    return !(a.semantic&3) && (a.entry&0xC00) && AtlasTiles_IsCliff(a.entry&1023)
        && (unsigned)(a.semantic>>8)+1>=height;
}

static inline unsigned AtlasLandscapeCliff_FallCode(struct AtlasLandscapeNeighbor a)
{
    unsigned id=a.entry&1023;
    if ((a.entry&0xFC00)!=0x3400
        || (!(id>=ATLAS_FALL_FIRST && id<ATLAS_FALL_FIRST+34) && !AtlasSwim_Water(a.entry)))
        return ATLAS_HYDRAULIC_NONE;
    return AtlasHydraulic_Code(a.semantic);
}

static inline bool8 AtlasLandscapeCliff_HighGround(struct AtlasLandscapeNeighbor a,unsigned height)
{
    return !(a.semantic&3) && (unsigned)(a.semantic>>8)+1>=height;
}

static inline bool8 AtlasLandscapeCliff_Lower(struct AtlasLandscapeNeighbor a,unsigned height)
{
    if ((unsigned)(a.semantic>>8)+ATLAS_GORGE_MIN_ART_DROP>height)
        return FALSE;
    if (!(a.semantic&3))
        return !(a.entry&0xC00) || AtlasLandscapeCliff_Wall(a);
    return (a.semantic&3)==ATLAS_RIVER && AtlasHydraulic_Swimmable(a.entry,a.semantic);
}

/* Transparent stock edges have either grass or sand background. For a
 * real rock/snow lower floor, keep the exact native primary face words
 * but ask the caller to use the existing Atlas material floor beneath
 * them. Never show grass under a physically rocky or snowy contour. A
 * wet or blocked lower neighbor gets an opaque face, not false dry land
 * or apparent swimmable water in the blocked wall tile. */
static inline u16 AtlasLandscapeCliff_Side(bool8 west,bool8 heel,
                                          struct AtlasLandscapeNeighbor low,u8 *floorMaterial)
{
    if ((low.semantic&3) || (low.entry&0xC00))
        return west?(heel?ATLAS_GORGE_WEST_CONCAVE:ATLAS_GORGE_WEST_FACE)
                   :(heel?ATLAS_GORGE_EAST_CONCAVE:ATLAS_GORGE_EAST_FACE);
    unsigned material=(low.semantic>>2)&3;
    if (material==1)
        return west?(heel?ATLAS_GORGE_SAND_WEST_HEEL:ATLAS_GORGE_SAND_WEST_EDGE)
                   :(heel?ATLAS_GORGE_SAND_EAST_HEEL:ATLAS_GORGE_SAND_EAST_EDGE);
    if (material>=2)
        *floorMaterial=material;
    return west?(heel?ATLAS_GORGE_WEST_HEEL:ATLAS_GORGE_WEST_EDGE)
               :(heel?ATLAS_GORGE_EAST_HEEL:ATLAS_GORGE_EAST_EDGE);
}

static inline bool8 AtlasLandscapeCliff_ReadNeighbor(const u16 *map,s32 x,s32 y,
                                                     struct AtlasLandscapeNeighbor *out)
{
    return AtlasStream_ReadLocalSemantics(map,x,y,&out->entry,&out->semantic);
}

/* Screen-oriented native composition on actual ordinal height/solid
 * contours. Read the complete ready 3x3 before selecting a corner; for
 * one thicker return/front, follow a bounded ray across a connected
 * wall to a genuinely lower neighbor. Missing geometry is not a cue to
 * invent a return. No terrain sampling, cache repair or global scan. */
static inline bool8 AtlasLandscapeCliff_Art(const u16 *map,s32 x,s32 y,unsigned id,
                                            u16 *nativeId,u8 *floorMaterial)
{
    if (!nativeId || !floorMaterial || id<ATLAS_ROCK_CLIFF_FIRST
        || id>=ATLAS_ROCK_CLIFF_FIRST+47 || AtlasWorld_Generation()<42)
        return FALSE;
    struct AtlasLandscapeNeighbor cell;
    if (!AtlasLandscapeCliff_ReadNeighbor(map,x,y,&cell) || (cell.entry&1023)!=id
        || !AtlasLandscapeCliff_Wall(cell))
        return FALSE;
    unsigned height=cell.semantic>>8;
    // N,E,S,W, then NE,SE,SW,NW.
    static const s8 dx[]={0,1,0,-1,1,1,-1,-1},dy[]={-1,0,1,0,-1,1,1,-1};
    struct AtlasLandscapeNeighbor near[8];
    u8 lower=0,solid=0;
    for (unsigned i=0;i<8;i++)
    {
        if (!AtlasLandscapeCliff_ReadNeighbor(map,x+dx[i],y+dy[i],&near[i]))
            return FALSE;
        if (AtlasLandscapeCliff_Lower(near[i],height)) lower|=1u<<i;
        if (AtlasLandscapeCliff_Connected(near[i],height)) solid|=1u<<i;
    }

    // Actual falling water, when present, uses the existing transverse
    // cliff vocabulary. A ready safe toe is ordinary lower water.
    unsigned eastCode=AtlasLandscapeCliff_FallCode(near[1]),westCode=AtlasLandscapeCliff_FallCode(near[3]);
    bool8 eastFall=eastCode==ATLAS_HYDRAULIC_SMALL_LIP || eastCode==ATLAS_HYDRAULIC_SMALL_FACE;
    bool8 westFall=westCode==ATLAS_HYDRAULIC_SMALL_LIP || westCode==ATLAS_HYDRAULIC_SMALL_FACE;
    u8 base=ATLAS_GORGE_NATIVE_FLOOR;
    u16 selected=0xffff;
    bool8 west=(lower&8)!=0,east=(lower&2)!=0,north=(lower&1)!=0,south=(lower&4)!=0;
    bool8 northSolid=(solid&1)!=0,southSolid=(solid&4)!=0;
    if (eastFall || westFall)
    {
        if (eastFall && westFall)return FALSE;
        // Water lip/body meets a transverse front; a connected return
        // at its downstream end turns the rock face into the valley.
        unsigned role=eastFall?eastCode:westCode;
        unsigned downCode=AtlasLandscapeCliff_FallCode(near[eastFall?5:6]);
        if (role==ATLAS_HYDRAULIC_SMALL_LIP)
            selected=ATLAS_GORGE_CREST;
        else if (downCode==ATLAS_HYDRAULIC_SMALL_FOOT)
            selected=southSolid?(eastFall?ATLAS_GORGE_EAST_CONCAVE:ATLAS_GORGE_WEST_CONCAVE):ATLAS_GORGE_FOOT;
        else
            selected=ATLAS_GORGE_BODY;
    }
    else if (west!=east && (northSolid || southSolid || (south && (solid&(west?2:8)))))
    {
        // A real side cliff continues along the lower valley, including
        // its lower heel. The opaque core is chosen when the lower
        // neighbor is water or another blocked rock tier.
        if (north && !northSolid && southSolid)
            selected=west?ATLAS_GORGE_WEST_TURN:ATLAS_GORGE_EAST_TURN;
        else
            selected=AtlasLandscapeCliff_Side(west,south && !southSolid,near[west?3:1],&base);
    }
    else if (south && !west && !east)
    {
        if (northSolid)
            selected=ATLAS_GORGE_FOOT;
        else if (AtlasLandscapeCliff_HighGround(near[0],height))
            selected=ATLAS_GORGE_SINGLE_FRONT;
    }
    else if (!west && !east && !south)
    {
        // An inward corner has both connected cardinal faces and the
        // actual lower diagonal. Source 074/089 are opposite handed.
        bool8 eastCorner=(lower&(1u<<5)) && (solid&2) && southSolid;
        bool8 westCorner=(lower&(1u<<6)) && (solid&8) && southSolid;
        if (eastCorner!=westCorner)
            selected=eastCorner?ATLAS_GORGE_EAST_CONCAVE:ATLAS_GORGE_WEST_CONCAVE;
        else
        {
            bool8 side[2]={FALSE,FALSE};
            unsigned facing[2]={3,1};
            for (unsigned i=0;i<2;i++)
            {
                unsigned d=facing[i];
                if ((solid&(1u<<d)) && (northSolid || southSolid))
                {
                    struct AtlasLandscapeNeighbor outer;
                    if (!AtlasLandscapeCliff_ReadNeighbor(map,x+2*dx[d],y,&outer))
                        return FALSE;
                    side[i]=AtlasLandscapeCliff_Lower(outer,height);
                }
            }
            if (side[0]!=side[1])
                selected=side[0]?ATLAS_GORGE_WEST_FACE:ATLAS_GORGE_EAST_FACE;
            else if (southSolid && (northSolid || AtlasLandscapeCliff_HighGround(near[0],height)))
            {
                // Thick front: confirm the genuinely lower ground
                // behind a short connected southward wall run.
                for (unsigned d=2;d<=3;d++)
                {
                    struct AtlasLandscapeNeighbor outer;
                    if (!AtlasLandscapeCliff_ReadNeighbor(map,x,y+(s32)d,&outer))
                        return FALSE;
                    if (AtlasLandscapeCliff_Lower(outer,height))
                    {
                        selected=northSolid?ATLAS_GORGE_BODY:ATLAS_GORGE_CREST;
                        break;
                    }
                    if (!AtlasLandscapeCliff_Connected(outer,height))
                        break;
                }
            }
        }
    }
    if (selected==0xffff)
        return FALSE;
    *nativeId=selected;*floorMaterial=base;
    return TRUE;
}
#endif
