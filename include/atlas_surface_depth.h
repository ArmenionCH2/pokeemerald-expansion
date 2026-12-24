#ifndef GUARD_ATLAS_SURFACE_DEPTH_H
#define GUARD_ATLAS_SURFACE_DEPTH_H

/* Surface presentation only. Thresholds are the existing gameplay minimum
 * dive distance and the six-tile threshold used before basin-depth sampling.
 * Neither an animated word nor these visual bands creates a new water role. */
enum AtlasSurfaceDepth
{
    ATLAS_SURFACE_DEPTH_NONE,
    ATLAS_SURFACE_DEPTH_SHALLOW,
    ATLAS_SURFACE_DEPTH_OPEN,
    ATLAS_SURFACE_DEPTH_BROAD,
};
enum
{
    ATLAS_SURFACE_DIVE_RADIUS=3,
    ATLAS_SURFACE_BROAD_RADIUS=6,
    ATLAS_SURFACE_DEPTH_TILE_COUNT=8,
};
enum
{
    ATLAS_DEPTH_N=1, ATLAS_DEPTH_E=2, ATLAS_DEPTH_S=4, ATLAS_DEPTH_W=8,
    ATLAS_DEPTH_NE=16, ATLAS_DEPTH_SE=32, ATLAS_DEPTH_SW=64, ATLAS_DEPTH_NW=128,
};
static inline enum AtlasSurfaceDepth AtlasSurfaceDepth_Class(unsigned distance)
{
    if (!distance)return ATLAS_SURFACE_DEPTH_NONE;
    if (distance<ATLAS_SURFACE_DIVE_RADIUS)return ATLAS_SURFACE_DEPTH_SHALLOW;
    if (distance<ATLAS_SURFACE_BROAD_RADIUS)return ATLAS_SURFACE_DEPTH_OPEN;
    return ATLAS_SURFACE_DEPTH_BROAD;
}

/* Center already has a wet (2*radius-1)^2 square. A neighboring square
 * differs only by the outer ring. A bank/pending cell on that ring makes
 * exactly these adjacent centers one level shallower. This is symmetric
 * across north/south/east/west, diagonal corners and world wrapping. */
static inline u8 AtlasSurfaceDepth_LowerMask(unsigned radius,int dx,int dy)
{
    static const s8 ox[]={0,1,0,-1,1,1,-1,-1};
    static const s8 oy[]={-1,0,1,0,-1,1,1,-1};
    if (radius!=ATLAS_SURFACE_DIVE_RADIUS && radius!=ATLAS_SURFACE_BROAD_RADIUS)return 0;
    int r=radius,limit=r-1;
    if (dx< -r || dx>r || dy< -r || dy>r
        || (dx!=r && dx!= -r && dy!=r && dy!= -r))return 0;
    u8 mask=0;
    for (unsigned i=0;i<8;i++)
        if (dx-ox[i]>= -limit && dx-ox[i]<=limit && dy-oy[i]>= -limit && dy-oy[i]<=limit)
            mask|=1u<<i;
    return mask;
}

/* Use original General animated palette4 shallow (0x19E), ordinary ocean
 * (0x170) and darker ocean (0x171) patterns. Only deeper tiles feather their
 * outer quarters toward a lesser band. Even an isolated diveable tile
 * retains the darker core; neighboring shallow art never implies diving. */
static inline bool8 AtlasSurfaceDepth_Words(unsigned tier,u8 lowerMask,unsigned firstTile,u16 out[4])
{
    static const u16 base[]={0,448,454,456};
    static const u8 vertical[]={ATLAS_DEPTH_N,ATLAS_DEPTH_N,ATLAS_DEPTH_S,ATLAS_DEPTH_S};
    static const u8 horizontal[]={ATLAS_DEPTH_W,ATLAS_DEPTH_E,ATLAS_DEPTH_W,ATLAS_DEPTH_E};
    static const u8 diagonal[]={ATLAS_DEPTH_NW,ATLAS_DEPTH_NE,ATLAS_DEPTH_SW,ATLAS_DEPTH_SE};
    if (!out || tier<ATLAS_SURFACE_DEPTH_SHALLOW || tier>ATLAS_SURFACE_DEPTH_BROAD
        || firstTile<512 || firstTile>1024-ATLAS_SURFACE_DEPTH_TILE_COUNT)return FALSE;
    for (unsigned q=0;q<4;q++)
    {
        unsigned word=base[tier]+((q^(q>>1))&1);
        if (tier>ATLAS_SURFACE_DEPTH_SHALLOW)
        {
            bool8 v=(lowerMask&vertical[q])!=0,h=(lowerMask&horizontal[q])!=0;
            if (v || h || (lowerMask&diagonal[q]))
            {
                unsigned motif=v?(h?2:0):h?1:3; // N, W, both, diagonal
                word=(firstTile+(tier-ATLAS_SURFACE_DEPTH_OPEN)*4+motif)
                    | ((q&1)?0x400:0) | ((q&2)?0x800:0);
            }
        }
        out[q]=0x4000|word;
    }
    return TRUE;
}

extern const u16 gAtlasSurfaceDepthFirst;
extern const u32 gAtlasSurfaceDepthFrames[ATLAS_SURFACE_DEPTH_TILE_COUNT*8*8];
bool8 AtlasStream_SurfaceWater(const u16 *map,s32 x,s32 y,u16 out[4]);
#endif
