#include "global.h"
#include "atlas_cave.h"
#include "atlas_tile_rules.h"

// The only mutable generation state is a local 20-row bitmap. Map queries
// never consume the engine RNG, including when the player resumes a save.
static u32 Next(u32 *state)
{
    *state = *state * 1664525u + 1013904223u;
    return *state >> 16;
}

bool8 AtlasCave_Open(const struct AtlasCave *cave, s32 x, s32 y)
{
    return (u32)x < 20 && (u32)y < 20 && (cave->rows[y] & (1u << x));
}

static void Carve(struct AtlasCave *cave, s32 x, s32 y)
{
    if (x >= 1 && x <= 18 && y >= ATLAS_CAVE_ENTRY_Y && y <= 18)
        cave->rows[y] |= 1u << x;
}

static void Chamber(struct AtlasCave *cave, s32 x, s32 y, s32 rx, s32 ry)
{
    for (s32 dy = -ry; dy <= ry; dy++)
        for (s32 dx = -rx; dx <= rx; dx++)
            if (dx * dx * ry * ry + dy * dy * rx * rx <= rx * rx * ry * ry)
                Carve(cave, x + dx, y + dy);
}

static void Tunnel(struct AtlasCave *cave, s32 x, s32 y, s32 tx, s32 ty, u32 *state)
{
    // Take one cardinal step toward the next chamber on each iteration.
    // Occasional passing bays break up long one-tile stretches.
    while (x != tx || y != ty)
    {
        u32 roll = Next(state);
        if (y == ty || (x != tx && (roll & 1)))
            x += tx > x ? 1 : -1;
        else
            y += ty > y ? 1 : -1;
        Carve(cave, x, y);
        if ((roll & 6) == 0) Carve(cave, x + 1, y);
    }
}

void AtlasCave_Generate(struct AtlasCave *cave, u32 seed, s32 x, s32 y)
{
    u32 state = seed ^ (u32)x * 0x9e3779b1u ^ (u32)y * 0x85ebca6bu;
    s32 hubX = 8 + Next(&state) % 4;
    s32 hubY = 9 + Next(&state) % 3;
    memset(cave, 0, sizeof(*cave));
    Chamber(cave, ATLAS_CAVE_ENTRY_X, 4, 3, 2);
    Chamber(cave, hubX, hubY, 3, 2);
    Tunnel(cave, ATLAS_CAVE_ENTRY_X, 4, hubX, hubY, &state);
    for (unsigned i = 0; i < 4; i++)
    {
        s32 cx = (i & 1 ? 14 : 3) + Next(&state) % 3;
        s32 cy = (i < 2 ? 5 : 14) + Next(&state) % 3;
        s32 rx = 2 + Next(&state) % 2;
        s32 ry = 2 + Next(&state) % 2;
        Chamber(cave, cx, cy, rx, ry);
        Tunnel(cave, hubX, hubY, cx, cy, &state);
    }
}

void AtlasCave_Fill(u16 *map, u32 seed, s32 x, s32 y)
{
    struct AtlasCave cave;
    AtlasCave_Generate(&cave, seed, x, y);
    u32 detail = seed ^ (u32)x ^ ((u32)y << 16);
    // Fill the entire native camera apron to prevent surface tiles leaking in.
    for (s32 py = -7; py < 27; py++)
    {
        for (s32 px = -7; px < 28; px++)
        {
            u32 roll = Next(&detail);
            bool8 open = AtlasCave_Open(&cave, px, py);
            u16 id;
            if (open)
            {
                unsigned variant = (roll >> 4) & 3;
                id = variant ? ATLAS_CAVE_FLOOR_VARIANT + variant - 1 : ATLAS_CAVE_FLOOR;
                if (!(roll & 7)) id = ATLAS_CAVE_DUST + ((roll >> 3) & 1);
            }
            else if (px == ATLAS_CAVE_ENTRY_X && py == ATLAS_CAVE_ENTRY_Y - 1)
                id = ATLAS_CAVE_LADDER;
            else
            {
                static const s8 dx[] = {0,1,0,-1,1,1,-1,-1};
                static const s8 dy[] = {-1,0,1,0,-1,1,1,-1};
                u8 mask = 0;
                for (unsigned i = 0; i < 8; i++)
                    if (!AtlasCave_Open(&cave, px + dx[i], py + dy[i])) mask |= 1 << i;
                id = 0;
                if (mask == 255)
                {
                    unsigned variant = (roll >> 4) & 3;
                    if (variant) id = ATLAS_CAVE_ROCK_VARIANT + variant - 1;
                    if (!(roll & 15)) id = ATLAS_CAVE_BOULDER + ((roll >> 4) & 1);
                }
                id = AtlasRules_CaveWall(mask, id);
            }
            map[(py + 7) * 35 + px + 7] = PACK_METATILE(id) | PACK_COLLISION(!open) | PACK_ELEVATION(3);
        }
    }
}
