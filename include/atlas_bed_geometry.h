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

/* Gen46 seabed relief uses the shape of an actual broad shelf/reef spine,
 * rather than repeatedly placing the little Gen40 rounded islands.
 * The native Emerald underwater maps show long, connected rock faces
 * beside winding open passages and continuous grass beds. Our procedural
 * world needs traversable water everywhere: retain a two-cell open
 * perimeter on every parcel (four-cell passage between neighboring cores).
 * Each spine cross-section is contiguous, with overlapping cross-sections
 * and a one-cell passable apron. A single hash defines the orientation,
 * unequal taper, bend and broadness of the whole formation. */
enum { ATLAS_BED46_GRID=20 };
_Static_assert(ATLAS_WORLD_WIDTH % ATLAS_BED46_GRID == 0,
               "Gen46 underwater formation must close at longitude seam");

static inline bool8 AtlasBed46_Interior(int lx,int ly)
{
    return lx>=2 && lx<ATLAS_BED46_GRID-2 && ly>=2 && ly<ATLAS_BED46_GRID-2;
}

static inline bool8 AtlasBed46_Core(u32 h,int lx,int ly,bool8 deep)
{
    if(!AtlasBed46_Interior(lx,ly))return FALSE;
    int x=lx-9-(int)(h&1),y=ly-9-(int)((h>>1)&1);
    int u=(h&4)?x:y,v=(h&4)?y:x;
    int length=deep?7+(int)((h>>3)&1):6+(int)((h>>3)%3);
    // Each of the two ends can differ by one unit, rather than mirroring
    // a synthetic capsule symmetrically around its midpoint.
    if(u<0)length-=(h>>5)&1;
    int a=u<0?-u:u,remaining=length-a;
    if(remaining<0)return FALSE;
    int width=(deep?5:3)+(int)((h>>6)%3);
    int taper=1+remaining*2;
    if(width>taper)width=taper;
    // A shallow re-entrant side/bend is coherent over several rows. The
    // transverse center changes by at most one cell between adjacent
    // rows, guaranteeing cardinal connectivity even at the tapered ends.
    int bend=0;
    if(u<-2)bend=((h&0x100)?1:-1)*((-u-2)/3);
    if(u>2)bend=((h&0x200)?1:-1)*((u-2)/3);
    if((h&0x400) && u>=-1 && u<=2 && width>2)width--;
    int west=width,east=width;
    if((h&0x800) && u>=-3 && u<=1 && east>1)east--;
    if((h&0x1000) && u>=0 && u<=3 && west>1)west--;
    return v>=bend-west && v<=bend+east;
}

static inline unsigned AtlasBed46_Drop(unsigned form,unsigned floorHeight)
{
    return form==ATLAS_SEA && floorHeight<ATLAS_PLAN_SEA?ATLAS_PLAN_SEA-floorHeight:0;
}

static inline u8 AtlasBed46_Feature(u32 h,unsigned form,bool8 warm,bool8 sunlit,bool8 deep)
{
    unsigned roll=h>>24;
    /* Shelves and reefs share the real sea-floor domain. Freshwater has
     * only rock and submerged vegetation; no ocean coral or cold flora.
     * Much deeper benthic basins favor dense elongated rock relief, not
     * photosynthetic grass or bright shallow reefs. */
    if(form!=ATLAS_SEA)return roll<72?ATLAS_BED_ROCK:ATLAS_BED_BARE;
    if(warm && sunlit)
        return roll<45?ATLAS_BED_CORAL:roll<124?ATLAS_BED_REEF
            :roll<170?ATLAS_BED_ROCK:ATLAS_BED_BARE;
    if(sunlit)return roll<90?ATLAS_BED_ROCK:ATLAS_BED_BARE;
    return roll<(deep?204:164)?ATLAS_BED_ROCK:ATLAS_BED_BARE;
}

static inline u8 AtlasBed46_Formation(u32 h,int lx,int ly,unsigned form,
                                      bool8 warm,bool8 sunlit,bool8 deep,u8 *relief)
{
    *relief=0;
    u8 feature=AtlasBed46_Feature(h,form,warm,sunlit,deep);
    if(feature==ATLAS_BED_BARE)return feature;
    bool8 core=AtlasBed46_Core(h,lx,ly,deep);
    if(!core
        && !AtlasBed46_Core(h,lx-1,ly,deep) && !AtlasBed46_Core(h,lx+1,ly,deep)
        && !AtlasBed46_Core(h,lx,ly-1,deep) && !AtlasBed46_Core(h,lx,ly+1,deep))
        return ATLAS_BED_BARE;
    if(feature==ATLAS_BED_ROCK || feature==ATLAS_BED_REEF)*relief=core?2:1;
    return feature;
}

/* Smooth, broad substrate fields carry vegetation organically across
 * lattice boundaries. Rootable sediments support plants, while a second
 * independent, smoothly interpolated byte carves winding contour gaps
 * through large meadows. The same four hashes supply both fields: no
 * extra random calls, mutable state, or isolated per-cell weed holes. */
struct AtlasBed46Fields { u8 sediment,channel; };

static inline unsigned AtlasBed46_Mix(unsigned a,unsigned b,unsigned c,unsigned d,
                                      unsigned lx,unsigned ly)
{
    const unsigned k=ATLAS_BED46_GRID;
    return ((a*(k-lx)+b*lx)*(k-ly)+(c*(k-lx)+d*lx)*ly)/(k*k);
}

static inline struct AtlasBed46Fields AtlasBed46_Sediment(u32 seed,unsigned gx,unsigned gy,
                                                         unsigned lx,unsigned ly,bool8 plants)
{
    unsigned east=(gx+1==ATLAS_WORLD_WIDTH/ATLAS_BED46_GRID)?0:gx+1;
    u32 a=AtlasBed_Hash(seed,gx,gy,0x5348454Cu);
    u32 b=AtlasBed_Hash(seed,east,gy,0x5348454Cu);
    u32 c=AtlasBed_Hash(seed,gx,gy+1,0x5348454Cu);
    u32 d=AtlasBed_Hash(seed,east,gy+1,0x5348454Cu);
    struct AtlasBed46Fields f;
    f.sediment=AtlasBed46_Mix(a>>24,b>>24,c>>24,d>>24,lx,ly);
    f.channel=plants?AtlasBed46_Mix((a>>16)&255,(b>>16)&255,(c>>16)&255,(d>>16)&255,lx,ly):0;
    return f;
}

static inline bool8 AtlasBed46_Vegetated(struct AtlasBed46Fields f,unsigned form,
                                       bool8 warm,unsigned bankDistance)
{
    /* River flow leaves a broader open passage in the center than on its
     * margins. Shelves favor broad kelp/eelgrass bands with smaller gaps;
     * lakebeds lie between the two. All are the same coherent field. */
    unsigned min=form==ATLAS_SEA?(warm?100:80):110;
    unsigned max=form==ATLAS_SEA?194:188;
    if(f.sediment<min || f.sediment>max)return FALSE;
    unsigned lo=form==ATLAS_RIVER?(bankDistance>=5?102:111):form==ATLAS_LAKE?112:118;
    unsigned hi=form==ATLAS_RIVER?(bankDistance>=5?160:147):form==ATLAS_LAKE?144:138;
    return f.channel<lo || f.channel>hi;
}

/* Reuse the parcel hash in the stream's movement and wall-neighbor hot
 * path. A roll beyond the deepest rock threshold can never be solid,
 * independent of the macro floor height; skip that height query without
 * recomputing either the hash or the local coordinates afterward. */
static inline bool8 AtlasBed46_PotentialSolid(u32 h,unsigned form)
{
    return (h>>24)<(form==ATLAS_SEA?204u:72u);
}

static inline bool8 AtlasBed46_SolidCore(u32 h,int lx,int ly,unsigned form,
                                       s32 worldY,unsigned floorHeight)
{
    unsigned drop=AtlasBed46_Drop(form,floorHeight);
    unsigned latitude=worldY<0?(u32)-worldY:(u32)worldY;
    bool8 warm=latitude<ATLAS_WORLD_HALF_HEIGHT*11/20;
    bool8 sunlit=form!=ATLAS_SEA || drop<=10,deep=form==ATLAS_SEA&&drop>32;
    u8 feature=AtlasBed46_Feature(h,form,warm,sunlit,deep);
    return (feature==ATLAS_BED_ROCK || feature==ATLAS_BED_REEF)
        && AtlasBed46_Core(h,lx,ly,deep);
}

/* This fast collision predicate uses exactly the same physical spine as
 * the renderer. No apron, sediment or vegetation sampling, no state. */
static inline bool8 AtlasBed_SolidAt46(u32 seed,s32 wrappedX,s32 worldY,
                                      u8 form,unsigned bankDistance,unsigned floorHeight)
{
    if(bankDistance<3 || form==ATLAS_DRY || form>ATLAS_LAKE
       || worldY< -ATLAS_WORLD_HALF_HEIGHT || worldY>=ATLAS_WORLD_HALF_HEIGHT)return FALSE;
    if(wrappedX<0 || wrappedX>=ATLAS_WORLD_WIDTH)
    {
        wrappedX%=ATLAS_WORLD_WIDTH;
        if(wrappedX<0)wrappedX+=ATLAS_WORLD_WIDTH;
    }
    unsigned x=wrappedX,y=worldY+ATLAS_WORLD_HALF_HEIGHT;
    int lx=x%ATLAS_BED46_GRID,ly=y%ATLAS_BED46_GRID;
    if(!AtlasBed46_Interior(lx,ly))return FALSE;
    u32 h=AtlasBed_Hash(seed,x/ATLAS_BED46_GRID,y/ATLAS_BED46_GRID,0x5350494Eu);
    return AtlasBed46_PotentialSolid(h,form)
        && AtlasBed46_SolidCore(h,lx,ly,form,worldY,floorHeight);
}

static inline struct AtlasBedCell AtlasBed_Classify46(u32 seed,s32 wrappedX,s32 worldY,
                                                      u8 form,unsigned bankDistance,unsigned floorHeight)
{
    struct AtlasBedCell bed={ATLAS_BED_SAND,ATLAS_BED_BARE,0,0};
    if(!bankDistance || form==ATLAS_DRY || form>ATLAS_LAKE
       || worldY< -ATLAS_WORLD_HALF_HEIGHT || worldY>=ATLAS_WORLD_HALF_HEIGHT)return bed;
    if(wrappedX<0 || wrappedX>=ATLAS_WORLD_WIDTH)
    {
        wrappedX%=ATLAS_WORLD_WIDTH;
        if(wrappedX<0)wrappedX+=ATLAS_WORLD_WIDTH;
    }
    unsigned x=wrappedX,y=worldY+ATLAS_WORLD_HALF_HEIGHT;
    unsigned gx=x/ATLAS_BED46_GRID,gy=y/ATLAS_BED46_GRID;
    unsigned lx=x%ATLAS_BED46_GRID,ly=y%ATLAS_BED46_GRID;
    unsigned drop=AtlasBed46_Drop(form,floorHeight);
    unsigned latitude=worldY<0?(u32)-worldY:(u32)worldY;
    bool8 warm=latitude<ATLAS_WORLD_HALF_HEIGHT*11/20;
    bool8 sunlit=form!=ATLAS_SEA || drop<=10,deep=form==ATLAS_SEA&&drop>32;
    // Preserve unrestricted shallow exits and the exact dive-depth gate.
    if(bankDistance>=3)
    {
        u32 h=AtlasBed_Hash(seed,gx,gy,0x5350494Eu);
        bed.feature=AtlasBed46_Formation(h,lx,ly,form,warm,sunlit,deep,&bed.relief);
    }
    bool8 plants=bankDistance>=3 && bed.feature==ATLAS_BED_BARE && sunlit;
    struct AtlasBed46Fields fields=AtlasBed46_Sediment(seed,gx,gy,lx,ly,plants);
    unsigned sediment=fields.sediment;
    bed.tone=bankDistance<3?3:bankDistance<5?2:1;
    if(form==ATLAS_SEA && bankDistance>=5 && sunlit)bed.tone=2;
    if(form==ATLAS_SEA)
        bed.substrate=sediment<(deep?48:88)?ATLAS_BED_SILT
            :sediment>(deep?120:190)?ATLAS_BED_STONE:ATLAS_BED_SAND;
    else
        bed.substrate=sediment<156?ATLAS_BED_SILT
            :sediment>220?ATLAS_BED_STONE:ATLAS_BED_SAND;
    if(bed.relief)bed.substrate=ATLAS_BED_STONE;
    if(plants && AtlasBed46_Vegetated(fields,form,warm,bankDistance))
        bed.feature=form==ATLAS_SEA&&!warm?ATLAS_BED_KELP:ATLAS_BED_EELGRASS;
    return bed;
}

#endif
