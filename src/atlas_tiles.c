#include "global.h"
#include "atlas_world.h"
#include "atlas_plan.h"
#include "atlas_cave.h"
#include "atlas_tiles.h"
#include "atlas_vegetation.h"
#include "atlas_volcano.h"
#include "constants/metatile_labels.h"

/* Compact semantics: geographic height, relief/pass, material and water type.
 * The streaming cache owns persistence; direct queries use the same selector. */
void AtlasTiles_Reset(void) {}
u16 AtlasTiles_Water(u8 mask, u8 material, u8 waterform)
{
    /* Full-water graphics are identical across bank materials. Share their
     * native animated role; slot 887 now holds a sand ground border. */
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
static u16 Describe(s32 x, s32 y, const struct AtlasCell *c, u16 *floor)
{
    u8 relief = AtlasMountain_Relief(x, y, c);
    *floor = AtlasTerrain_BaseTile(x, y, c, !!(relief & 0x80));
    // A temporary collision bit tags prospective mouths until we have
    // the full neighbor stencil. Only dry, raised, non-pass cells qualify.
    if (c->landform == ATLAS_MOUNTAIN && c->valley == 255 && relief >= 0x10 && relief <= 0x30
        && AtlasWorld_Generation() >= 30 && y > -ATLAS_WORLD_HALF_HEIGHT + 3 && y < ATLAS_WORLD_HALF_HEIGHT - 4)
    {
        x %= ATLAS_WORLD_WIDTH;
        if (x < 0) x += ATLAS_WORLD_WIDTH;
        if (x == AtlasCave_Column(x, gAtlasWorldSeed)) *floor |= PACK_COLLISION(2);
    }
    u8 material=Material(c);
    u16 id=*floor&1023;
    // Only unprotected flat ground can participate in a complete run.
    if (id == ATLAS_NATURE_MARSH_GRASS && relief)
        *floor = (*floor & ~1023) | ATLAS_NATURE_GRASS_FIRST;
    if(AtlasWorld_Generation()>=27 && id>=ATLAS_NATURE_SAND_FIRST && id<ATLAS_NATURE_SAND_FIRST+4)material=1;
    if(c->biome!=ATLAS_TUNDRA && AtlasVolcano_Bare(x,y))material=2;
    return ((u16)c->elevation << 8) | relief | (material << 2) | c->waterform;
}
u16 AtlasTiles_Describe(s32 x, s32 y, u16 *floor)
{
    struct AtlasCell c;
    AtlasTerrain_Sample(x, y, &c);
    return Describe(x, y, &c, floor);
}
static u16 PairEdge(u16 floor, u8 mask, unsigned first, unsigned pair)
{
    u8 notch = gAtlasGroundNotchIndex[mask];
    if (notch != 255)
        return (floor & ~1023) | gAtlasPairNotch[pair * ATLAS_GROUND_NOTCH_COUNT + notch];
    if ((mask & 15) == 15) return floor;
    return (floor & ~1023) | (first + (mask & 15));
}

static u16 Ground(u16 floor, const u16 *cells)
{
    static const u8 neighbors[8] = {1, 5, 7, 3, 2, 8, 6, 0};
    u8 material = (cells[4] >> 2) & 3;
    u8 green = 0, sand = 0, snow = 0, rock = 0;
    if (!AtlasTiles_GroundEdge(floor, cells[4])) return floor;
    for (unsigned i = 0; i < 8; i++)
    {
        u16 neighbor = cells[neighbors[i]];
        if (neighbor & 3) continue; /* Water never cuts a dry corner. */
        switch ((neighbor >> 2) & 3)
        {
        case 0: green |= 1 << i; break;
        case 1: sand |= 1 << i; break;
        case 2: rock |= 1 << i; break;
        case 3: snow |= 1 << i; break;
        }
    }
    /* Preserve cardinal priority at junctions. Only let a diagonal choose
     * the outer material when no cardinal edge already chose it. */
    if (!(green & 15))
    {
        if (material == 2)
        {
            if ((sand & 15) || (!(snow & 15) && !green && sand))
                return PairEdge(floor, (u8)~sand, ATLAS_ROCK_SAND_EDGE_FIRST, 0);
            if ((snow & 15) || (!green && snow))
                return PairEdge(floor, (u8)~snow, ATLAS_ROCK_SNOW_EDGE_FIRST, 1);
        }
        if (material == 3 && !(rock & 15) && ((sand & 15) || (!green && sand)))
            return PairEdge(floor, (u8)~sand, ATLAS_SNOW_SAND_EDGE_FIRST, 2);
    }
    if (!green) return floor;
    u8 notch = gAtlasGroundNotchIndex[(u8)~green];
    unsigned first = material == 1 ? ATLAS_SAND_NOTCH_FIRST : material == 2 ? ATLAS_ROCK_NOTCH_FIRST : ATLAS_SNOW_NOTCH_FIRST;
    if (notch != 255) return (floor & ~1023) | (first + notch);
    u8 mask = ~green & 15;
    if(material>=2)return (floor&~1023)|((material==3?ATLAS_SNOW_GROUND_EDGE_FIRST:ATLAS_ROCK_GROUND_EDGE_FIRST)+mask);
    return (floor & ~1023) | (mask == 14 ? ATLAS_NATURE_SAND_EDGE_NORTH : ATLAS_NATURE_SAND_EDGE_FIRST + mask);
}
u16 AtlasTiles_Render(u16 floor, const u16 *cells)
{
    if (AtlasVegetation_IsTree(floor)) floor=AtlasVegetation_Result(floor,FALSE);
    static const u8 neighbors[8] = {1,5,7,3,2,8,6,0};
    u16 center = cells[4];
    u8 water = center & 3, tier = (center >> 4) & 7;
    u8 i, mask = 0, material = 0, count[4] = {0};
    if (!water)
    {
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
            if(center&0x80)return Ground(floor,cells);
            for(i=0;i<8;i++)
            {
                u16 next=cells[neighbors[i]];
                /* Actual height contours descend toward the closed floor.
                 * River/lake openings remain owned by hydrology. */
                if((next&3) || (next>>8)/8>=(center>>8)/8)mask|=1<<i;
            }
            if(mask==255)return Ground(floor,cells);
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
            if(mask==255)return Ground(floor,cells);
            u16 first=((center>>2)&3)==3?ATLAS_NATURE_MOUNTAIN_FIRST+47:ATLAS_ROCK_CLIFF_FIRST;
            return PACK_METATILE(first+gAtlasNatureMaskIndex[mask])|PACK_COLLISION(1)|PACK_ELEVATION(3);
        }
        if(AtlasWorld_Generation()>=19 && tier>=4)
        {
            if(tier==4)return Ground(floor,cells);
            for(i=0;i<8;i++)
            {
                u16 next=cells[neighbors[i]];
                if(next&3)return Ground(floor,cells);
                unsigned other=(next>>4)&7;
                if((other>=5) || (other<4 && (next>>8)>=(center>>8)))mask|=1<<i;
            }
            if(mask==255)return Ground(floor,cells);
            u16 first=((center>>2)&3)==3?ATLAS_NATURE_MOUNTAIN_FIRST+47:ATLAS_DUNE_EDGE_FIRST;
            return PACK_METATILE(first+gAtlasNatureMaskIndex[mask])|PACK_ELEVATION(3);
        }
        if (center & 0x80)
        {
            u16 id=floor&1023;
            if(id>=ATLAS_ROCK_FLOOR_FIRST && id<ATLAS_ROCK_FLOOR_FIRST+4)return Ground(floor,cells);
            if (id>=ATLAS_NATURE_SAND_FIRST && id<ATLAS_NATURE_SAND_FIRST+4) return Ground(floor,cells);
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
        if (!tier) return Ground(floor,cells);
        /* Ordinary mountain tier one cannot occur this low. Each new lowland
         * hill keeps a southern ramp, so its contour cannot seal its summit. */
        if(AtlasWorld_Generation()>=27 && tier==1 && (center>>8)<=164
         && !(cells[7]&3) && !((cells[7]>>4)&7))return Ground(floor,cells);
        for (i = 0; i < 8; i++)
        {
            if (cells[neighbors[i]] & 3) return Ground(floor,cells);
            if (((cells[neighbors[i]] >> 4) & 7) >= tier) mask |= 1 << i;
        }
        if (mask == 255) return Ground(floor,cells);
        u16 first=AtlasWorld_Generation()>=27 && tier==1 && (center>>8)<=164 && ((center>>2)&3)==1?ATLAS_LOW_SAND_CLIFF_FIRST
            :AtlasWorld_Generation()>=14 && ((center>>2)&3)==2?ATLAS_ROCK_CLIFF_FIRST
            :ATLAS_NATURE_MOUNTAIN_FIRST+(((center>>2)&3)==3?47:0);
        return PACK_METATILE(first+gAtlasNatureMaskIndex[mask])|PACK_COLLISION(1)|PACK_ELEVATION(3);
    }
    for (i = 0; i < 8; i++)
        if (cells[neighbors[i]] & 3) mask |= 1 << i;
        else
        {
            u16 next=cells[neighbors[i]];u8 bank=(next>>2)&3;
            if(AtlasWorld_Generation()>=22 && ((next>>4)&7)==6 && bank!=3)bank=2;
            count[bank]++;
        }
    for (i = 1; i < 4; i++) if (count[i] > count[material]) material = i;
    unsigned tile = floor & 1023;
    if (water == ATLAS_RIVER && tile >= ATLAS_FALL_FIRST && tile <= ATLAS_RAPID_TILE)
    {
        // On straight banks keep the shore overlay above the moving water.
        // Bends and junctions retain their ordinary corner graphics.
        if (mask == 255)
            return PACK_METATILE(tile) | PACK_COLLISION(1) | PACK_ELEVATION(3);
        if (tile != ATLAS_RAPID_TILE)
        {
            // Diagonals behind a dry cardinal neighbor are irrelevant.
            unsigned edge;
            if ((mask & 0x3F) == 0x37 || (mask & 0xCF) == 0xCD)
                edge = material * 6 + ((mask & 2) ? 0 : 3);
            else if (material == 0 && (mask == 0x3F || mask == 0xCF))
                edge = mask == 0x3F ? 24 : 27;
            else
                return PACK_METATILE(AtlasTiles_Water(mask, material, water)) | PACK_COLLISION(1) | PACK_ELEVATION(3);
            tile = ATLAS_RAPID_TILE + 1 + edge + tile - ATLAS_FALL_FIRST;
            return PACK_METATILE(tile) | PACK_COLLISION(1) | PACK_ELEVATION(3);
        }
    }
    if (mask == 255 && ((water == ATLAS_SEA && tile == ATLAS_ICE_SEA) || (water == ATLAS_LAKE && tile == ATLAS_ICE_LAKE)))
        return PACK_METATILE(tile) | PACK_COLLISION(1) | PACK_ELEVATION(3);
    return PACK_METATILE(AtlasTiles_Water(mask, material, water)) | PACK_COLLISION(1) | PACK_ELEVATION(3);
}
static u16 Tree(s32 x,s32 y,u16 floor)
{
    u16 floors[9],semantics[9];unsigned i;
    u16 part=AtlasVegetation_Part(floor);
    x-=part%3;y-=part/3;
    for (i=0;i<9;i++) semantics[i]=AtlasTiles_Describe(x+(s32)(i%3),y+(s32)(i/3),&floors[i]);
    bool8 valid=AtlasVegetation_Valid(floors,semantics);
    if(!valid && AtlasVegetation_HillFootprint(floors,semantics))
    {
        u16 halo[25],ignored;
        for(s32 dy=-1;dy<=3;dy++)for(s32 dx=-1;dx<=3;dx++)
            halo[(dy+1)*5+dx+1]=dx>=0 && dx<3 && dy>=0 && dy<3?semantics[dy*3+dx]:AtlasTiles_Describe(x+dx,y+dy,&ignored);
        valid=AtlasVegetation_HillHalo(halo);
    }
    return AtlasVegetation_Result(floor,valid);
}
u16 AtlasTiles_At(s32 x, s32 y, const struct AtlasCell *center)
{
    u16 cells[9], floor, ignored;
    s32 dx, dy;
    cells[4]=Describe(x,y,center,&floor);
    if (AtlasVegetation_IsTree(floor)) return Tree(x,y,floor);
    if (AtlasVegetation_IsMarsh(floor))
    {
        u16 north, south;
        AtlasTiles_Describe(x, y - 1, &north);
        AtlasTiles_Describe(x, y + 1, &south);
        return AtlasVegetation_Marsh(floor, north, south);
    }
    for (dy = -1; dy <= 1; dy++) for (dx = -1; dx <= 1; dx++)
        if (dx || dy) cells[(dy + 1) * 3 + dx + 1] = AtlasTiles_Describe(x + dx, y + dy, &ignored);
    return AtlasTiles_Render(floor, cells);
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
        else
            dest[col] = AtlasVegetation_IsTree(floor) ? Tree(x+col,y,floor) : AtlasTiles_Render(floor, nine);
    }
}
