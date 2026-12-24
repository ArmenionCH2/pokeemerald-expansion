#ifndef GUARD_ATLAS_BED_GEOMETRY_H
#define GUARD_ATLAS_BED_GEOMETRY_H

#include "atlas_world.h"
#include "atlas_plan.h"

/* One physical, deterministic bottom cell. Only raised rock/reef cores
 * obstruct a submerged actor; sediment, plants and low rocky shoulders
 * can be crossed. Neither these classifications nor their visual words
 * modify the surface water membership, gameplay depth, or macro plan. */
enum AtlasBedSubstrate { ATLAS_BED_SAND, ATLAS_BED_SILT, ATLAS_BED_STONE };
enum AtlasBedFeature
{
    ATLAS_BED_BARE, ATLAS_BED_EELGRASS, ATLAS_BED_KELP,
    ATLAS_BED_CORAL, ATLAS_BED_REEF, ATLAS_BED_ROCK
};

struct AtlasBedCell
{
    u8 substrate, feature, tone, relief;
};

enum { ATLAS_BED_GRID = 10, ATLAS_BED_PLANT_GRID = 20 };
_Static_assert(ATLAS_WORLD_WIDTH % ATLAS_BED_GRID == 0
               && ATLAS_WORLD_WIDTH % ATLAS_BED_PLANT_GRID == 0,
               "Underwater feature lattices must close at longitude seam");

static inline bool8 AtlasBed_Solid(struct AtlasBedCell bed)
{
    return bed.relief == 2
        && (bed.feature == ATLAS_BED_ROCK || bed.feature == ATLAS_BED_REEF);
}

static inline u32 AtlasBed_Hash(u32 seed, u32 x, u32 y, u32 salt)
{
    u32 h=seed ^ x*0x9E3779B1u ^ y*0x85EBCA77u ^ salt;
    h=(h^(h>>16))*0x7FEB352Du;
    return h^(h>>15);
}

static inline unsigned AtlasBed_Sediment(u32 seed, unsigned gx, unsigned gy,
                                        unsigned lx, unsigned ly)
{
    // Bilinear local sediment field. Do not sprinkle independently hashed
    // sand/stone pixels across otherwise continuous geological material.
    unsigned east=(gx+1==ATLAS_WORLD_WIDTH/ATLAS_BED_GRID)?0:gx+1;
    unsigned a=AtlasBed_Hash(seed,gx,gy,0x42454453u)>>24;
    unsigned b=AtlasBed_Hash(seed,east,gy,0x42454453u)>>24;
    unsigned c=AtlasBed_Hash(seed,gx,gy+1,0x42454453u)>>24;
    unsigned d=AtlasBed_Hash(seed,east,gy+1,0x42454453u)>>24;
    unsigned u=lx,v=ly,k=ATLAS_BED_GRID;
    return ((a*(k-u)+b*u)*(k-v)+(c*(k-u)+d*u)*v)/(ATLAS_BED_GRID*ATLAS_BED_GRID);
}

static inline bool8 AtlasBed_Ellipse(int x,int y,int rx,int ry)
{
    int xx=x*x,yy=y*y,ww=rx*rx,hh=ry*ry;
    return xx*hh+yy*ww <= ww*hh;
}

/* Passable vegetation follows a larger soft-edged formation, independent
 * of the obstacle parcels. Its overlapping ellipses are 14–18 cells
 * across, like native extensive underwater grass beds rather than many
 * one-cell decorations. Real rocks, dry shore and depth can interrupt
 * the plants without adding a collision gap or a phantom rock. */
static inline bool8 AtlasBed_PlantField(u32 seed,s32 wrappedX,s32 worldY)
{
    unsigned x=wrappedX,y=worldY+ATLAS_WORLD_HALF_HEIGHT;
    unsigned gx=x/ATLAS_BED_PLANT_GRID,gy=y/ATLAS_BED_PLANT_GRID;
    unsigned lx=x%ATLAS_BED_PLANT_GRID,ly=y%ATLAS_BED_PLANT_GRID;
    u32 h=AtlasBed_Hash(seed,gx,gy,0x504C414Eu);
    if ((h>>24)>=168)return FALSE;
    int dx=(int)lx-9-(int)(h&1),dy=(int)ly-9-(int)((h>>1)&1);
    int rx=7+(int)((h>>2)%3),ry=7+(int)((h>>4)%3);
    int ox=(h&64)?4:-4,oy=(h&128)?3:-3;
    return AtlasBed_Ellipse(dx,dy,rx,ry) || AtlasBed_Ellipse(dx-ox,dy-oy,5,5);
}

/* Shared irregular rock/coral parcel. The movement and discovery
 * hot paths can evaluate this alone, without four sediment hashes and
 * the wide passable plant-field hash. Camera and collision share the
 * exact same geometry and relief function. */
static inline u8 AtlasBed_Formation(u32 seed,unsigned gx,unsigned gy,unsigned lx,unsigned ly,
                                     unsigned form,bool8 warm,bool8 sunlit,u8 *relief)
{
    *relief=0;
    u32 h=AtlasBed_Hash(seed,gx,gy,0x52454546u);
    unsigned roll=h>>24;
    unsigned feature;
    if (form!=ATLAS_SEA)
        feature=roll>=116 && roll<176?ATLAS_BED_ROCK:ATLAS_BED_BARE;
    else if (warm && sunlit)
        feature=roll<60?ATLAS_BED_CORAL:roll<120?ATLAS_BED_REEF
            :roll>=170 && roll<208?ATLAS_BED_ROCK:ATLAS_BED_BARE;
    else if (sunlit)
        feature=roll>=112 && roll<176?ATLAS_BED_ROCK:ATLAS_BED_BARE;
    else
        feature=roll<128?ATLAS_BED_ROCK:ATLAS_BED_BARE;
    if (feature==ATLAS_BED_BARE)return feature;
    int dx=(int)lx-4-(int)(h&1),dy=(int)ly-4-(int)((h>>1)&1);
    int rx=3+(int)((h>>2)&1),ry=3+(int)((h>>3)&1);
    int ox=(h&16)?2:-2,oy=(h&32)?1:-1;
    if (!AtlasBed_Ellipse(dx,dy,rx,ry) && !AtlasBed_Ellipse(dx-ox,dy-oy,2,2))
        return ATLAS_BED_BARE;
    if (feature==ATLAS_BED_ROCK || feature==ATLAS_BED_REEF)
    {
        *relief=1;
        // Two unblocked tiles along each parcel edge, leaving a
        // four-wide corridor between neighboring solid cores.
        if (lx>=2 && lx<ATLAS_BED_GRID-2 && ly>=2 && ly<ATLAS_BED_GRID-2
            && (AtlasBed_Ellipse(dx,dy,rx-1,ry-1)
                || AtlasBed_Ellipse(dx-ox,dy-oy,1,1)))
            *relief=2;
    }
    return feature;
}

static inline bool8 AtlasBed_SolidAt(u32 seed,s32 wrappedX,s32 worldY,
                                     u8 form,unsigned bankDistance,unsigned floorHeight)
{
    if (bankDistance<3 || form==ATLAS_DRY || form>ATLAS_LAKE
        || worldY < -ATLAS_WORLD_HALF_HEIGHT || worldY >= ATLAS_WORLD_HALF_HEIGHT)
        return FALSE;
    if (wrappedX<0 || wrappedX>=ATLAS_WORLD_WIDTH)
    {
        wrappedX%=ATLAS_WORLD_WIDTH;
        if (wrappedX<0)wrappedX+=ATLAS_WORLD_WIDTH;
    }
    unsigned x=wrappedX,y=worldY+ATLAS_WORLD_HALF_HEIGHT;
    unsigned lx=x%ATLAS_BED_GRID,ly=y%ATLAS_BED_GRID;
    if (lx<2 || lx>=ATLAS_BED_GRID-2 || ly<2 || ly>=ATLAS_BED_GRID-2)return FALSE;
    unsigned drop=form==ATLAS_SEA && floorHeight<ATLAS_PLAN_SEA ? ATLAS_PLAN_SEA-floorHeight : 0;
    unsigned latitude=worldY<0 ? (u32)-worldY : (u32)worldY;
    bool8 warm=latitude < ATLAS_WORLD_HALF_HEIGHT*11/20;
    bool8 sunlit=form!=ATLAS_SEA || drop<=10;
    u8 relief;
    AtlasBed_Formation(seed,x/ATLAS_BED_GRID,y/ATLAS_BED_GRID,lx,ly,form,warm,sunlit,&relief);
    return relief==2;
}

/* Local semantic height is the ocean floor ordinal for sea, with the
 * actual ready bank distance (1..5) taking priority at shallow shores.
 * The caller validates wet membership, hydraulic exclusion and readiness;
 * neither this routine nor its pure geometry reads a stream or a cache.
 * Valid signed longitude inputs wrap canonically, and the polar apron is
 * never treated as real underwater terrain. */
static inline struct AtlasBedCell AtlasBed_Classify(u32 seed,s32 wrappedX,s32 worldY,
                                                    u8 form,unsigned bankDistance,
                                                    unsigned floorHeight)
{
    struct AtlasBedCell bed={ATLAS_BED_SAND,ATLAS_BED_BARE,0,0};
    if (!bankDistance || form==ATLAS_DRY || form>ATLAS_LAKE
        || worldY < -ATLAS_WORLD_HALF_HEIGHT || worldY >= ATLAS_WORLD_HALF_HEIGHT)
        return bed;
    if (wrappedX<0 || wrappedX>=ATLAS_WORLD_WIDTH)
    {
        wrappedX%=ATLAS_WORLD_WIDTH;
        if(wrappedX<0)wrappedX+=ATLAS_WORLD_WIDTH;
    }
    if (bankDistance>5) bankDistance=5;
    unsigned gx=(u32)wrappedX/ATLAS_BED_GRID, gy=(u32)(worldY+ATLAS_WORLD_HALF_HEIGHT)/ATLAS_BED_GRID;
    unsigned lx=(u32)wrappedX%ATLAS_BED_GRID, ly=(u32)(worldY+ATLAS_WORLD_HALF_HEIGHT)%ATLAS_BED_GRID;
    unsigned drop=form==ATLAS_SEA && floorHeight<ATLAS_PLAN_SEA ? ATLAS_PLAN_SEA-floorHeight : 0;
    unsigned latitude=worldY<0 ? (u32)-worldY : (u32)worldY;
    bool8 warm=latitude < ATLAS_WORLD_HALF_HEIGHT*11/20;
    // The existing gameplay depth estimate is 6 + drop^2/2 meters.
    // Keep photosynthetic sea life primarily in the bright 0–56 m
    // shelf; deeper basins carry rock and sediment, not sunlit reefs.
    bool8 sunlit=form!=ATLAS_SEA || drop<=10;
    bool8 deep=form==ATLAS_SEA && drop>32;
    unsigned sediment=AtlasBed_Sediment(seed,gx,gy,lx,ly);

    bed.tone=bankDistance<3?3:bankDistance<5?2:1;
    // Broad distant open shelves retain light sandy substrate, whereas
    // truly deep sea does not carry a uniformly bright shallow bottom.
    if (form==ATLAS_SEA && bankDistance>=5 && drop<=10)bed.tone=2;
    if (form==ATLAS_SEA)
        bed.substrate=sediment<(deep?48:88)?ATLAS_BED_SILT
            : sediment>(deep?120:190)?ATLAS_BED_STONE:ATLAS_BED_SAND;
    else
        bed.substrate=sediment<156?ATLAS_BED_SILT
            : sediment>220?ATLAS_BED_STONE:ATLAS_BED_SAND;

    // Shallow approaches always remain obstacle-free and without plants
    // painted across the shore. It is legal to swim out here and surface.
    if (bankDistance<3)return bed;

    bed.feature=AtlasBed_Formation(seed,gx,gy,lx,ly,form,warm,sunlit,&bed.relief);
    if (bed.feature==ATLAS_BED_BARE && sunlit && AtlasBed_PlantField(seed,wrappedX,worldY))
        bed.feature=form==ATLAS_SEA && !warm ? ATLAS_BED_KELP : ATLAS_BED_EELGRASS;
    if (bed.relief)bed.substrate=ATLAS_BED_STONE;
    return bed;
}

#endif
