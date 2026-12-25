#include "global.h"
#include "atlas_world.h"
#include "atlas_plan.h"
#include "atlas_tiles.h"
#include "atlas_ground.h"
#include "atlas_shore.h"
#include "atlas_volcano.h"
#include "atlas_hydraulic.h"
#include "atlas_hydraulic_banks.h"
#include "atlas_cave_art.h"
#include "atlas_mountain_art48.h"
#include "atlas_mountain_cover49.h"

/* Compact semantics: geographic height, relief/pass, material and water type.
 * The streaming cache owns persistence; direct queries use the same selector. */
void AtlasTiles_Reset(void) {}
u16 AtlasTiles_Water(u8 mask, u8 material, u8 waterform)
{
    /* Full-water graphics are identical across bank materials. Share their
     * native full-water role; slot 887 now holds a sand ground border. */
    if (mask == 255) return waterform == ATLAS_SEA ? 746 : 558;
    return ATLAS_NATURE_WATER_FIRST + (waterform == ATLAS_SEA ? 188 : 0) + material * 47 + gAtlasNatureMaskIndex[mask];
}
static u8 Material(const struct AtlasCell *c)
{
    if (c->biome == ATLAS_TUNDRA) return 3;
    if (c->elevation > 205 || c->landform==ATLAS_MESA || (c->landform==ATLAS_CANYON && c->valley!=0)
     || (c->landform==ATLAS_ROCK_COAST && c->moisture<110)) return 2;
    if (c->landform==ATLAS_DUNE || c->landform==ATLAS_DUNE_CREST || c->biome == ATLAS_DESERT || (c->landform == ATLAS_COAST && c->biome != ATLAS_WETLAND)) return 1;
    return 0;
}
/* One sparse proposal per ten-tile square, shifted inside a five-tile
 * clearance margin from nearby candidates. Use only ordinary unprotected
 * highland rock or open dry meadow, not groves, channels or special terrain. */
static u16 BoulderProposal(s32 x,s32 y,const struct AtlasCell *c,u16 floor,u8 material,u8 relief,bool8 bareVolcano)
{
    unsigned id = floor & 1023;
    bool8 rock = material == 2 && id >= ATLAS_ROCK_FLOOR_FIRST && id < ATLAS_ROCK_FLOOR_FIRST+4;
    bool8 meadow = material == 0 && id >= ATLAS_NATURE_GRASS_FIRST && id < ATLAS_NATURE_GRASS_FIRST+4
        && c->biome == ATLAS_GRASSLAND && c->moisture < 116 && c->elevation >= 135
        && c->elevation < 175 && c->landform == ATLAS_PLAIN;
    if (c->waterform || c->valley != 255
        || (relief & 0x80) || (floor & 0xC00)
        || (!rock && !meadow) || (rock && c->landform != ATLAS_HILL && c->landform != ATLAS_MOUNTAIN))
        return floor;
    // Protected volcanic footprints are never covered by a new obstacle.
    if (rock && bareVolcano) return floor;
    x %= ATLAS_WORLD_WIDTH;
    if (x < 0) x += ATLAS_WORLD_WIDTH;
    s32 row = AtlasTerrain_FloorDiv(y,10);
    u32 h = (u32)(x/10)*0x9E3779B1u ^ (u32)row*0x85EBCA77u ^ gAtlasWorldSeed ^ 0x424F554Cu;
    h = (h ^ (h >> 16))*0x7FEB352Du;
    h ^= h >> 15;
    if (x % 10 != 2 + (s32)(h % 6) || y-row*10 != 2 + (s32)((h>>8)%6)
        || ((h>>24)&7) >= (rock ? 7 : 4)) return floor;
    if (meadow && !AtlasTerrain_GroveClearance(x,y)) return floor;
    return PACK_ELEVATION(3) | (rock ? ATLAS_SOLID_ROCK_BOULDER : ATLAS_SOLID_GRASS_BOULDER);
}
static u16 Describe(s32 x, s32 y, const struct AtlasCell *c, u16 *floor,bool8 *ordinary48)
{
    u8 surface;
    bool8 localOwner=FALSE;
    bool8 gen49=AtlasWorld_Generation()>=49;
    bool8 *owner=ordinary48?ordinary48:gen49?&localOwner:NULL;
    u8 relief = owner?AtlasMountain_ProfileArt48(x,y,c,&surface,owner):
                      AtlasMountain_Profile(x,y,c,&surface);
    u8 cover=ATLAS_COVER49_KEEP;
    if(gen49 && *owner)
        cover=AtlasMountainCover49_Select(c,surface,relief,TRUE,AtlasTerrain_ScreeNoise(x,y));
    bool8 caveProposal=FALSE;
    if (c->landform == ATLAS_MOUNTAIN && c->valley == 255 && relief >= 0x10 && relief <= 0x30
        && AtlasWorld_Generation() >= 30 && y > -ATLAS_WORLD_HALF_HEIGHT + 3 && y < ATLAS_WORLD_HALF_HEIGHT - 4)
    {
        s32 wrapped=x%ATLAS_WORLD_WIDTH;if(wrapped<0)wrapped+=ATLAS_WORLD_WIDTH;
        caveProposal=wrapped==AtlasCave_Column(wrapped,gAtlasWorldSeed);
    }
    bool8 clearCover=!!(relief&0x80);
    if(cover!=ATLAS_COVER49_KEEP && (!(relief&0x70) || (relief&0x70)>0x20 || caveProposal))clearCover=TRUE;
    *floor = gen49?AtlasTerrain_BaseTileMaterial49(x,y,c,clearCover,cover)
                  :AtlasTerrain_BaseTile(x,y,c,clearCover);
    // A gen42 gorge wall owns the blocked rock-floor proposal and actual
    // terrain height. Its dedicated D8 stencil marker must not be lost
    // to biome snow/sand, ordinary surface shading or boulder selection.
    if (AtlasWorld_Generation()>=42 && !c->waterform && c->landform==ATLAS_GORGE_WALL)
        return ((u16)c->elevation<<8) | ATLAS_GORGE_WALL_RELIEF | (2<<2);
    // A temporary collision bit tags prospective mouths until we have
    // the full neighbor stencil. Only dry, raised, non-pass cells qualify.
    if (c->landform == ATLAS_MOUNTAIN && c->valley == 255 && relief >= 0x10 && relief <= 0x30
        && AtlasWorld_Generation() >= 30 && y > -ATLAS_WORLD_HALF_HEIGHT + 3 && y < ATLAS_WORLD_HALF_HEIGHT - 4)
    {
        x %= ATLAS_WORLD_WIDTH;
        if (x < 0) x += ATLAS_WORLD_WIDTH;
        if (caveProposal) *floor |= PACK_COLLISION(2);
    }
    u8 material=cover!=ATLAS_COVER49_KEEP?cover:Material(c);
    u16 id=*floor&1023;
    // Only unprotected flat ground can participate in a complete run.
    if (id == ATLAS_NATURE_MARSH_GRASS && relief)
        *floor = (*floor & ~1023) | ATLAS_NATURE_GRASS_FIRST;
    if(cover==ATLAS_COVER49_KEEP && AtlasWorld_Generation()>=27 && id>=ATLAS_NATURE_SAND_FIRST && id<ATLAS_NATURE_SAND_FIRST+4)material=1;
    // Generation36's ecotone floors own their actual local material;
    // preserve the biome for habitat, and match the prepared stencil and
    // shore/corner artwork to the floor rather than the broad biome label.
    if (cover==ATLAS_COVER49_KEEP && AtlasWorld_Generation() >= 36 && !c->waterform)
    {
        if ((id >= ATLAS_NATURE_GRASS_FIRST && id < ATLAS_NATURE_GRASS_FIRST + 4)
            || id == METATILE_General_TallGrass
            || (AtlasWorld_Generation()>=53 && c->landform==ATLAS_COAST
                && AtlasVegetation_IsTree(id))) material = 0;
        else if (id >= ATLAS_NATURE_SAND_FIRST && id < ATLAS_NATURE_SAND_FIRST + 4) material = 1;
        else if (id >= ATLAS_NATURE_SNOW_FIRST && id < ATLAS_NATURE_SNOW_FIRST + 4) material = 3;
        else if (id >= ATLAS_ROCK_FLOOR_FIRST && id < ATLAS_ROCK_FLOOR_FIRST + 4) material = 2;
        else if (id >= ATLAS_NATURE_PASS_FIRST && id < ATLAS_NATURE_PASS_FIRST + 4) material = (id & 1) ? 3 : 0;
    }
    bool8 dryShoulder = AtlasWorld_Generation() >= 36 && !c->waterform && c->valley == 255
        && (c->landform == ATLAS_HILL || c->landform == ATLAS_MOUNTAIN);
    // Reuse the existing volcanic material check for the shifted snowline
    // and boulder veto (only dry shoulders are eligible for either).
    bool8 bareVolcano = cover==ATLAS_COVER49_KEEP
        && (c->biome != ATLAS_TUNDRA || dryShoulder) && AtlasVolcano_Bare(x,y);
    if(c->biome!=ATLAS_TUNDRA && bareVolcano)material=2;
    // Exposed shoulders use native rock floors and the same material
    // masks as their cliff faces. Preserve cave candidates and entrances.
    int rockLine = 188, snowLine = 220;
    if (cover==ATLAS_COVER49_KEEP && dryShoulder && !bareVolcano)
    {
        // Diffuse scree and snowline around actual raised ground. This only
        // changes the facing and floor palette; the physical profile,
        // terrace mask, cave candidates and pass reservations stay intact.
        int shift = ((int)AtlasTerrain_ScreeNoise(x, y) - 128) / 24;
        rockLine += shift;
        snowLine += shift;
    }
    if (cover==ATLAS_COVER49_KEEP
        && (surface >= rockLine || (surface && c->landform == ATLAS_MOUNTAIN && c->biome == ATLAS_TUNDRA)))
    {
        bool8 cap = c->biome == ATLAS_TUNDRA && surface >= snowLine;
        material = cap ? 3 : 2;
        unsigned variant = id >= ATLAS_ROCK_FLOOR_FIRST && id < ATLAS_ROCK_FLOOR_FIRST + 4
            ? id - ATLAS_ROCK_FLOOR_FIRST : id & 3;
        unsigned first = cap ? ATLAS_NATURE_SNOW_FIRST : ATLAS_ROCK_FLOOR_FIRST;
        *floor = (*floor & ~1023) | (first + variant);
    }
    if (AtlasWorld_Generation() >= 36)
        *floor = BoulderProposal(x,y,c,*floor,material,relief,bareVolcano);
    // Water has no dry relief; the real river drop phase is independent of
    // whether the shoreline renderer can represent its animated bank mask.
    if (c->waterform == ATLAS_RIVER)
        relief = AtlasHydraulic_LandformCode(c) << 4;
    return ((u16)(surface ? surface : c->elevation) << 8) | relief | (material << 2) | c->waterform;
}
u16 AtlasTiles_DescribeBiome(s32 x, s32 y, u16 *floor, u8 *biome)
{
    struct AtlasCell c;
    AtlasTerrain_Sample(x, y, &c);
    *biome = c.biome;
    return Describe(x, y, &c, floor,NULL);
}
u16 AtlasTiles_DescribeStream(s32 x,s32 y,u16 *floor,u8 *accent)
{
    struct AtlasCell c;
    bool8 ordinary48=FALSE;
    AtlasTerrain_Sample(x,y,&c);
    u16 semantic=Describe(x,y,&c,floor,&ordinary48);
    *accent=AtlasMountainArt48_Accent(semantic,c.biome,ordinary48);
    return semantic;
}
u16 AtlasTiles_Describe(s32 x, s32 y, u16 *floor)
{
    u8 biome;
    return AtlasTiles_DescribeBiome(x, y, floor, &biome);
}
u16 AtlasTiles_Render(u16 floor, const u16 *cells)
{
    if (AtlasVegetation_IsTree(floor)) floor=AtlasVegetation_Result(floor,FALSE);
    // A bare three-by-three stencil cannot establish boulder clearance.
    if (AtlasVegetation_IsBoulder(floor)) floor=AtlasVegetation_BoulderBase(floor);
    static const u8 neighbors[8] = {1,5,7,3,2,8,6,0};
    u16 center = cells[4];
    u8 water = center & 3, tier = (center >> 4) & 7;
    u8 i, mask = 0;
    if (!water)
    {
        if (AtlasHydraulicBank_IsWall(floor,center)) return AtlasHydraulicBank_Render(floor,cells);
        if (floor & PACK_COLLISION(2))
        {
            floor &= ~PACK_COLLISION(2);
            // A south-facing cliff with a lower, dry approach. No water,
            // existing connector or walkable floor is replaced.
            u16 approach = cells[7] & 0x70;
            u16 adjacent = cells[0] | cells[1] | cells[2] | cells[3] | cells[5] | cells[6] | cells[7] | cells[8];
            if ((cells[1] & 0x70) >= (center & 0x70) && !(adjacent & 3)
                && approach < (center & 0x70) && approach <= (cells[6] & 0x70) && approach <= (cells[8] & 0x70))
                return PACK_METATILE(ATLAS_CAVE_MOUTH) | PACK_COLLISION(1) | PACK_ELEVATION(3);
        }
        if(AtlasWorld_Generation()>=23 && tier==7)
        {
            if(center&0x80)return AtlasGround_Select(floor,cells);
            for(i=0;i<8;i++)
            {
                u16 next=cells[neighbors[i]];
                /* Actual height contours descend toward the closed floor.
                 * River/lake openings remain owned by hydrology. */
                if((next&3) || (next>>8)/8>=(center>>8)/8)mask|=1<<i;
            }
            if(mask==255)return AtlasGround_Select(floor,cells);
            u16 first=((center>>2)&3)==3?ATLAS_NATURE_MOUNTAIN_FIRST+47:ATLAS_ROCK_CLIFF_FIRST;
            return PACK_METATILE(first+gAtlasNatureMaskIndex[mask])|PACK_COLLISION(1)|PACK_ELEVATION(3);
        }
        if(AtlasWorld_Generation()>=22 && tier==6)
        {
            for(i=0;i<8;i++)
            {
                u16 next=cells[neighbors[i]];
                /* Only the seaward face blocks walking. Inland shoulders stay
                 * traversable and do not acquire a false enclosing cliff. */
                if((next&3)==ATLAS_SEA && (center>>8)>=(next>>8)+8)continue;
                mask|=1<<i;
            }
            if(mask==255)return AtlasGround_Select(floor,cells);
            u16 first=((center>>2)&3)==3?ATLAS_NATURE_MOUNTAIN_FIRST+47:ATLAS_ROCK_CLIFF_FIRST;
            return PACK_METATILE(first+gAtlasNatureMaskIndex[mask])|PACK_COLLISION(1)|PACK_ELEVATION(3);
        }
        if(AtlasWorld_Generation()>=19 && tier>=4)
        {
            if(tier==4)return AtlasGround_Select(floor,cells);
            for(i=0;i<8;i++)
            {
                u16 next=cells[neighbors[i]];
                if(next&3)return AtlasGround_Select(floor,cells);
                unsigned other=(next>>4)&7;
                if((other>=5) || (other<4 && (next>>8)>=(center>>8)))mask|=1<<i;
            }
            if(mask==255)return AtlasGround_Select(floor,cells);
            u16 first=((center>>2)&3)==3?ATLAS_NATURE_MOUNTAIN_FIRST+47:ATLAS_DUNE_EDGE_FIRST;
            return PACK_METATILE(first+gAtlasNatureMaskIndex[mask])|PACK_ELEVATION(3);
        }
        if (center & 0x80)
        {
            u16 id=floor&1023;
            if(id>=ATLAS_ROCK_FLOOR_FIRST && id<ATLAS_ROCK_FLOOR_FIRST+4)return AtlasGround_Select(floor,cells);
            if (id>=ATLAS_NATURE_SAND_FIRST && id<ATLAS_NATURE_SAND_FIRST+4) return AtlasGround_Select(floor,cells);
            /* Mark only a connector crossing a terrace change. Flat valley
             * reservations and broad saddle interiors keep their own floor.
             * Reuse sparse floor variants to avoid an artificial dotted line
             * around every contour. Tall grass retains its ground cover.
             * This reads the prepared neighborhood; no terrain resampling. */
            if (!(floor & 3) || (floor & 1023) == METATILE_General_TallGrass) return floor;
            for (i = 0; i < 8; i++)
                if (!(cells[neighbors[i]] & 3) && ((cells[neighbors[i]] >> 4) & 7) != tier)
                    return PACK_METATILE(ATLAS_NATURE_PASS_FIRST + (((center >> 2) & 3) == 3)
                        + ((floor & 1) << 1)) | PACK_ELEVATION(3);
            return floor;
        }
        if (!tier) return AtlasGround_Select(floor,cells);
        /* Ordinary mountain tier one cannot occur this low. Each new lowland
         * hill keeps a southern ramp, so its contour cannot seal its summit. */
        if(AtlasWorld_Generation()>=27 && tier==1 && (center>>8)<=164
         && !(cells[7]&3) && !((cells[7]>>4)&7))return AtlasGround_Select(floor,cells);
        for (i = 0; i < 8; i++)
        {
            if (cells[neighbors[i]] & 3) return AtlasGround_Select(floor,cells);
            if (((cells[neighbors[i]] >> 4) & 7) >= tier) mask |= 1 << i;
        }
        if (mask == 255) return AtlasGround_Select(floor,cells);
        u16 first=AtlasWorld_Generation()>=27 && tier==1 && (center>>8)<=164 && ((center>>2)&3)==1?ATLAS_LOW_SAND_CLIFF_FIRST
            :AtlasWorld_Generation()>=14 && ((center>>2)&3)==2?ATLAS_ROCK_CLIFF_FIRST
            :ATLAS_NATURE_MOUNTAIN_FIRST+(((center>>2)&3)==3?47:0);
        return PACK_METATILE(first+gAtlasNatureMaskIndex[mask])|PACK_COLLISION(1)|PACK_ELEVATION(3);
    }
    u8 material = AtlasShore_Material(cells, AtlasWorld_Generation(), &mask);
    return PACK_METATILE(AtlasShore_Select(floor, water, mask, material))
        | PACK_COLLISION(1) | PACK_ELEVATION(3);
}
static u16 Boulder(s32 x,s32 y,u16 floor)
{
    u16 halo[25],cells[9],ignored;
    for(s32 dy=-2;dy<=2;dy++)for(s32 dx=-2;dx<=2;dx++)
        halo[(dy+2)*5+dx+2]=AtlasTiles_Describe(x+dx,y+dy,&ignored);
    if (AtlasVegetation_BoulderHalo(floor,halo)) return floor | PACK_COLLISION(1);
    for (unsigned i=0;i<9;i++) cells[i]=halo[(1+i/3)*5+1+i%3];
    return AtlasTiles_Render(AtlasVegetation_BoulderBase(floor),cells);
}
static u16 Tree(s32 x,s32 y,u16 floor,bool8 *rerender)
{
    u16 floors[9],semantics[9];unsigned i;
    u16 part=AtlasVegetation_Part(floor);
    *rerender=FALSE;
    x-=part%3;y-=part/3;
    for (i=0;i<9;i++) semantics[i]=AtlasTiles_Describe(x+(s32)(i%3),y+(s32)(i/3),&floors[i]);
    bool8 valid=AtlasVegetation_Valid(floors,semantics);
    bool8 coastal=AtlasVegetation_CoastalFootprint53(semantics);
    if((valid && coastal) || (!valid && AtlasVegetation_HillFootprint(floors,semantics)))
    {
        u16 halo[25],ignored;
        for(s32 dy=-1;dy<=3;dy++)for(s32 dx=-1;dx<=3;dx++)
            halo[(dy+1)*5+dx+1]=dx>=0 && dx<3 && dy>=0 && dy<3?semantics[dy*3+dx]:AtlasTiles_Describe(x+dx,y+dy,&ignored);
        valid=coastal?AtlasVegetation_CoastalHalo53(halo):AtlasVegetation_HillHalo(halo);
    }
    if(!valid && (coastal || AtlasVegetation_HighlandHaloRequired49(semantics[part])))
    {
        // Rejected low-beach proposals must still render real grass/sand
        // borders; rejected raised proposals must not erase a real cliff.
        // Preserve the temporary mouth marker and resolve the true stencil.
        *rerender=TRUE;
        return AtlasVegetation_RejectRaised49(floor);
    }
    return AtlasVegetation_Result(floor,valid);
}
/* A narrow proposal is tentative until the whole physical frame agrees.
 * Point and FillRow paths share the exact halo predicate with the sampled
 * streaming ring. Reading Describe cannot recursively resolve a mouth. */
static bool8 CaveFrame45(s32 x,s32 y)
{
    u16 halo[25],jambs[2],floor;
    for(unsigned i=0;i<25;i++)
    {
        halo[i]=AtlasTiles_Describe(x+(s32)(i%5)-2,y+(s32)(i/5)-2,&floor);
        if(i==11)jambs[0]=floor;
        else if(i==13)jambs[1]=floor;
    }
    return AtlasCaveArt_Frame45(x,y,halo,jambs,0);
}

/* A crown is one new solid rock cell in the already-qualified upper
 * plateau. Keep it physically cardinally attached to the accepted mouth;
 * the actual lower walkway is never changed. */
static bool8 CaveCrown45(s32 x,s32 y,u16 entry)
{
    u16 halo[25],floor,cells[9];
    AtlasTiles_Describe(x,y+1,&floor);
    if(!AtlasCaveArt_Proposal(floor))return FALSE;
    u16 mouth=floor;
    for(unsigned i=0;i<9;i++)
        cells[i]=AtlasTiles_Describe(x+(s32)(i%3)-1,y+(s32)(i/3),&floor);
    if(!AtlasCaveArt_Mouth(mouth,cells) || !CaveFrame45(x,y+1))return FALSE;
    for(unsigned i=0;i<25;i++)
        halo[i]=AtlasTiles_Describe(x+(s32)(i%5)-2,y+(s32)(i/5)-2,&floor);
    return AtlasCaveArt_Crown45(x,y,halo,entry,TRUE);
}

/* Reinterpret only the visible facing of an actual connected wall.
 * The mouth and each possible intermediate retain original collision,
 * elevation, material semantics and pass reservations. */
static bool8 CaveFace39(s32 x,s32 y)
{
    s32 dx=AtlasCaveArt_ColumnOffset(x);
    if (dx==3) return FALSE;
    unsigned w=(dx<0?-dx:dx)+1;
    s32 step=dx<0?-1:1;
    for (unsigned dy=0;dy<=1;dy++)
    {
        if (!dx && !dy) continue;
        s32 mx=x+dx,my=y+dy;
        u16 floor,cells[9],ignored;
        AtlasTiles_Describe(mx,my,&floor);
        if (!AtlasCaveArt_Proposal(floor)) continue;
        for (unsigned i=0;i<9;i++) cells[i]=AtlasTiles_Describe(mx+(s32)(i%3)-1,my+(s32)(i/3)-1,&ignored);
        if (!AtlasCaveArt_Mouth(floor,cells)
            || (AtlasWorld_Generation()>=45 && !CaveFrame45(mx,my))) continue;
        unsigned end=w*(dy+1)-1,solid=1|(1u<<end);
        for (unsigned p=1;p<end;p++)
        {
            s32 px=x+(s32)(p%w)*step,py=y+(s32)(p/w);
            for (unsigned i=0;i<9;i++)
                cells[i]=AtlasTiles_Describe(px+(s32)(i%3)-1,py+(s32)(i/3)-1,i==4?&floor:&ignored);
            if (AtlasCaveArt_RawFace(floor,cells)) solid|=1u<<p;
        }
        if (AtlasCaveArt_LinkedFace(w,dy+1,solid)) return TRUE;
    }
    return FALSE;
}

/* A mouth's real cliff neighbors to W/E/N can show exposed rock. The
 * prepared 3x3 first finds a nearby proposal; only then read its stencil.
 * Never recurse through tile rendering or reserve new blocking cells. */
static u16 CaveShoulder(s32 x,s32 y,u16 entry,const u16 semantics[9],const u16 floors[9])
{
    if (AtlasWorld_Generation() < 38) return entry;
    u16 center=semantics[4];
    if (AtlasWorld_Generation()>=45 && (entry&1023)==ATLAS_CAVE_MOUTH
        && !CaveFrame45(x,y))
        return AtlasTiles_Render(floors[4]&~PACK_COLLISION(2),semantics);
    if(AtlasWorld_Generation()>=45 && AtlasCaveArt_CapCandidate(entry,center)
        && AtlasCaveArt_Proposal(floors[7]) && CaveCrown45(x,y,entry))
        return AtlasCaveArt_CrownEntry45();
    if (AtlasWorld_Generation() >= 39)
        return AtlasCaveArt_Shoulder(entry,center) && CaveFace39(x,y) ? AtlasCaveArt_RockShoulder(entry) : entry;
    if (AtlasCaveArt_CapCandidate(entry,center) && AtlasCaveArt_Proposal(floors[7]))
    {
        u16 mouthCells[9],ignored;
        for (unsigned i=0;i<6;i++) mouthCells[i]=semantics[i+3];
        for (unsigned i=6;i<9;i++) mouthCells[i]=AtlasTiles_Describe(x+(s32)i-7,y+2,&ignored);
        if (AtlasCaveArt_Mouth(floors[7],mouthCells))
        {
            u16 halo[25];
            for (unsigned i=0;i<25;i++)
            {
                unsigned hx=i%5,hy=i/5;
                halo[i]=(hx>=1 && hx<=3 && hy>=1 && hy<=3) ? semantics[(hy-1)*3+hx-1]
                    : (hy==4 && hx>=1 && hx<=3) ? mouthCells[hx+5]
                    : AtlasTiles_Describe(x+(s32)hx-2,y+(s32)hy-2,&ignored);
            }
            if (AtlasCaveArt_Cap(x,y,halo))
                return PACK_METATILE(ATLAS_SOLID_ROCK_BOULDER)|PACK_COLLISION(1)|PACK_ELEVATION(3);
        }
    }
    if (!AtlasCaveArt_Shoulder(entry,center)) return entry;
    static const u8 candidates[] = {3,5,6,7,8};
    for (unsigned j=0;j<sizeof(candidates);j++)
    {
        unsigned at=candidates[j];
        if (!AtlasCaveArt_Proposal(floors[at])) continue;
        s32 nx=x+(s32)(at%3)-1, ny=y+(s32)(at/3)-1;
        u16 cells[9], ignored;
        for (unsigned i=0;i<9;i++)
            cells[i]=AtlasTiles_Describe(nx+(s32)(i%3)-1,ny+(s32)(i/3)-1,&ignored);
        if (AtlasCaveArt_Mouth(floors[at],cells)) return AtlasCaveArt_RockShoulder(entry);
    }
    return entry;
}
u16 AtlasTiles_At(s32 x, s32 y, const struct AtlasCell *center)
{
    u16 cells[9], floors[9], floor;
    s32 dx, dy;
    cells[4]=Describe(x,y,center,&floor,NULL);
    if (AtlasVegetation_IsTree(floor))
    {
        bool8 rerender;
        floor=Tree(x,y,floor,&rerender);
        if(!rerender)return floor;
    }
    if (AtlasVegetation_IsBoulder(floor)) return Boulder(x,y,floor);
    if (AtlasVegetation_IsMarsh(floor))
    {
        u16 north, south;
        AtlasTiles_Describe(x, y - 1, &north);
        AtlasTiles_Describe(x, y + 1, &south);
        return AtlasVegetation_Marsh(floor, north, south);
    }
    floors[4]=floor;
    for (dy = -1; dy <= 1; dy++) for (dx = -1; dx <= 1; dx++)
        if (dx || dy)
        {
            unsigned at=(dy+1)*3+dx+1;
            cells[at] = AtlasTiles_Describe(x + dx, y + dy, &floors[at]);
        }
    return CaveShoulder(x,y,AtlasTiles_Render(floor,cells),cells,floors);
}
void AtlasTiles_FillRow(u16 *dest, s32 x, s32 y, u16 width)
{
    u16 cells[3][37], floors[3][37], nine[9], col;
    s32 dy, dx;
    if (!dest || !width || width > 35) return;
    for (dy = 0; dy < 3; dy++) for (col = 0; col < width + 2; col++)
        cells[dy][col] = AtlasTiles_Describe(x + col - 1, y + dy - 1, &floors[dy][col]);
    for (col = 0; col < width; col++)
    {
        for (dy = 0; dy < 3; dy++) for (dx = 0; dx < 3; dx++) nine[dy * 3 + dx] = cells[dy][col + dx];
        u16 floor = floors[1][col+1];
        if (AtlasVegetation_IsMarsh(floor))
            dest[col] = AtlasVegetation_Marsh(floor, floors[0][col+1], floors[2][col+1]);
        else if(AtlasVegetation_IsTree(floor))
        {
            bool8 rerender;
            dest[col]=Tree(x+col,y,floor,&rerender);
            if(rerender)
            {
                floor=dest[col];
                dest[col]=AtlasTiles_Render(floor,nine);
            }
        }
        else
            dest[col] = AtlasVegetation_IsBoulder(floor) ? Boulder(x+col,y,floor) : AtlasTiles_Render(floor, nine);
        if (AtlasWorld_Generation() >= 38 && !AtlasVegetation_IsTree(floor) && !AtlasVegetation_IsMarsh(floor)
            && !AtlasVegetation_IsBoulder(floor)
            && (AtlasCaveArt_Shoulder(dest[col],nine[4]) || (AtlasWorld_Generation()==38 && AtlasCaveArt_CapCandidate(dest[col],nine[4]))
                || (AtlasWorld_Generation()>=45 && ((dest[col]&1023)==ATLAS_CAVE_MOUTH
                    || (AtlasCaveArt_CapCandidate(dest[col],nine[4]) && AtlasCaveArt_Proposal(floors[2][col+1]))))))
        {
            u16 proposals[9];
            for (dy=0;dy<3;dy++)for (dx=0;dx<3;dx++) proposals[dy*3+dx]=floors[dy][col+dx];
            proposals[4]=floor;
            dest[col]=CaveShoulder(x+col,y,dest[col],nine,proposals);
        }
    }
}
