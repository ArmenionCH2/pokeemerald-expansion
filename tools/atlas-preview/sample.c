#include "global.h"
#include "atlas_world.h"
#include "atlas_ford.h"
#include "atlas_lily.h"
#include "atlas_swim.h"
#include "atlas_foliage.h"
#include "atlas_plan.h"
#include "atlas_slope.h"
#include "atlas_vegetation.h"
#include <errno.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>

enum { MAX_SIDE = 128, ROW_CHUNK = 35 };

static bool8 ParseDecimal(const char *arg, long long minimum, long long maximum, long long *value)
{
    const char *digits = arg;
    if (*digits == '+' || *digits == '-')
        digits++;
    if (*digits < '0' || *digits > '9')
        return FALSE;

    char *end;
    errno = 0;
    long long number = strtoll(arg, &end, 10);
    if (errno || *end || number < minimum || number > maximum)
        return FALSE;
    *value = number;
    return TRUE;
}

int main(int argc, char **argv)
{
    long long generation, seed, x, y, width, height;
    if (argc != 7
        || !ParseDecimal(argv[1], 0, UINT16_MAX, &generation)
        || !ParseDecimal(argv[2], 0, UINT32_MAX, &seed)
        || !ParseDecimal(argv[3], -ATLAS_WORLD_WIDTH, ATLAS_WORLD_WIDTH, &x)
        || !ParseDecimal(argv[4], -ATLAS_WORLD_HALF_HEIGHT, ATLAS_WORLD_HALF_HEIGHT - 1, &y)
        || !ParseDecimal(argv[5], 1, MAX_SIDE, &width)
        || !ParseDecimal(argv[6], 1, MAX_SIDE, &height)
        || y + height > ATLAS_WORLD_HALF_HEIGHT)
    {
        fputs("Usage: sample generation seed worldX worldY width height (decimal, within Atlas bounds)\n", stderr);
        return EXIT_FAILURE;
    }

    if (!AtlasWorld_SetGeneration((u16)generation))
    {
        fprintf(stderr, "Unsupported Atlas generation %lld\n", generation);
        return EXIT_FAILURE;
    }
    if (!AtlasPlan_Begin((u32)seed))
    {
        fputs("Could not start Atlas planning\n", stderr);
        return EXIT_FAILURE;
    }
    while (!AtlasPlan_Step(256)) {}

    for (s32 row = 0; row < height; row++)
    {
        u8 bytes[11 * MAX_SIDE];
        s32 worldY = (s32)y + row;
        for (s32 offset = 0; offset < width; offset += ROW_CHUNK)
        {
            u16 tiles[ROW_CHUNK];
            u16 count = width - offset < ROW_CHUNK ? width - offset : ROW_CHUNK;
            s32 worldX = (s32)x + offset;
            AtlasTiles_FillRow(tiles, worldX, worldY, count);
            for (u16 i = 0; i < count; i++)
            {
                u16 point = AtlasTerrain_Tile(worldX + i, worldY);
                if (tiles[i] != point)
                {
                    fprintf(stderr, "Atlas row/point mismatch at (%ld, %ld): 0x%04x != 0x%04x\n",
                            (long)(worldX + i), (long)worldY, (unsigned)tiles[i], (unsigned)point);
                    return EXIT_FAILURE;
                }
                bytes[11 * (offset + i)] = tiles[i] & 255;
                bytes[11 * (offset + i) + 1] = tiles[i] >> 8;
                bytes[11 * (offset + i) + 2] = AtlasTerrain_WarmFoliage(worldX + i, worldY, tiles[i] & 1023);
                u16 overlay[4] = {0};
                unsigned material = AtlasSlope_Material(tiles[i] & 1023);
                if (material < 4 && worldY > -ATLAS_WORLD_HALF_HEIGHT && worldY < ATLAS_WORLD_HALF_HEIGHT-1)
                {
                    u16 cells[9], ignored;
                    u8 biome = 0;
                    for (int j = 0; j < 9; j++)
                        cells[j] = j == 4 ? AtlasTiles_DescribeBiome(worldX+i, worldY, &ignored, &biome)
                                          : AtlasTiles_Describe(worldX+i+j%3-1, worldY+j/3-1, &ignored);
                    if (!AtlasSlope_Select(material, cells, overlay))
                    {
                        if (AtlasFoliage_Regional(worldX+i, worldY, tiles[i] & 1023, cells, overlay))
                            bytes[11 * (offset + i) + 2] |= 32;
                        else if (AtlasFoliage_BankFlower(worldX+i, worldY, tiles[i] & 1023, cells, overlay))
                            bytes[11 * (offset + i) + 2] |= 4;
                        else if (AtlasGrove_At(worldX+i, worldY, tiles[i] & 1023, cells, overlay))
                            bytes[11 * (offset + i) + 2] |= 64;
                        else if (AtlasFoliage_Biome(worldX+i, worldY, tiles[i] & 1023, cells, biome, overlay))
                            bytes[11 * (offset + i) + 2] |= 128;
                    }
                }
                u16 id = tiles[i] & 1023;
                if (AtlasSwim_Water(id) && AtlasFord_At(worldX+i, worldY))
                {
                    unsigned variant = ((u32)(worldX+i) ^ (u32)worldY ^ gAtlasWorldSeed) & 1;
                    for (unsigned q=0;q<4;q++) overlay[q] = gAtlasFordWords[4*variant+q];
                    bytes[11 * (offset + i) + 2] |= 8;
                }
                if (id == ATLAS_REEF_WATER && AtlasReef_At(worldX+i, worldY, overlay))
                    bytes[11 * (offset + i) + 2] |= 128;
                if (id == ATLAS_LILY_WATER && AtlasLily_At(worldX+i, worldY, overlay))
                    bytes[11 * (offset + i) + 2] |= 16;
                if (AtlasVegetation_IsTree(id))
                {
                    int part = AtlasVegetation_Part(id);
                    s32 centerY = worldY + 1 - part / 3;
                    u16 ignored, center = AtlasTiles_Describe(worldX+i+1-part%3, centerY, &ignored);
                    if (AtlasFoliage_Pine(id, centerY, center >> 8, overlay))
                        bytes[11 * (offset + i) + 2] |= 2;
                }
                for (int q = 0; q < 4; q++)
                {
                    bytes[11 * (offset + i) + 3 + 2*q] = overlay[q] & 255;
                    bytes[11 * (offset + i) + 4 + 2*q] = overlay[q] >> 8;
                }
            }
        }
        if (fwrite(bytes, 11, (size_t)width, stdout) != (size_t)width)
        {
            perror("Writing Atlas samples");
            return EXIT_FAILURE;
        }
    }
    if (fflush(stdout) == EOF)
    {
        perror("Flushing Atlas samples");
        return EXIT_FAILURE;
    }
    return EXIT_SUCCESS;
}
