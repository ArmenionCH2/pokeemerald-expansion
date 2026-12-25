#include "global.h"
#include "atlas_memory_map_colors.h"
#include <assert.h>
#include <stdio.h>

/* AtlasRules_Placement needs the actual world's boulder generation rule.
 * No world sampling, stream creation, or generator calls are linked here. */
static u16 sGeneration=54;
u16 AtlasWorld_Generation(void) { return sGeneration; }

static u16 Dry(unsigned id)
{
    return PACK_ELEVATION(3)|PACK_METATILE(id);
}

int main(void)
{
    /* Prepared stream semantics (height, relief, material, water); the
     * material is actual rendered floor evidence, not a climate label. */
    const u16 grass=150u<<8,sand=grass|4,rock=grass|8,snow=grass|12;
    const u16 grassArt=Dry(ATLAS_NATURE_GRASS_FIRST);
    assert(AtlasMemoryMap_Classify(grassArt,grass)==ATLAS_MEMORY_MAP_GREEN);
    assert(AtlasMemoryMap_Classify(Dry(ATLAS_NATURE_SAND_FIRST),sand)==ATLAS_MEMORY_MAP_SAND);
    assert(AtlasMemoryMap_Classify(Dry(ATLAS_NATURE_SNOW_FIRST),snow)==ATLAS_MEMORY_MAP_SNOW);
    assert(AtlasMemoryMap_Classify(Dry(ATLAS_ROCK_FLOOR_FIRST),rock)==ATLAS_MEMORY_MAP_ROCK);
    assert(AtlasMemoryMap_Classify(Dry(ATLAS_NATURE_MARSH_GRASS),grass)==ATLAS_MEMORY_MAP_WOODLAND);
    assert(AtlasMemoryMap_Classify(Dry(ATLAS_MARSH_ROOT),grass)==ATLAS_MEMORY_MAP_WOODLAND);
    assert(AtlasMemoryMap_Classify(Dry(ATLAS_UNDERGROWTH_FIRST),grass)==ATLAS_MEMORY_MAP_WOODLAND);
    assert(AtlasMemoryMap_Classify(Dry(ATLAS_NATURE_FLOWER_FIRST),grass)==ATLAS_MEMORY_MAP_GREEN);
    assert(AtlasMemoryMap_Classify(Dry(ATLAS_NATURE_MOUNTAIN_FIRST),grass)==ATLAS_MEMORY_MAP_ROCK);
    assert(AtlasMemoryMap_Classify(Dry(ATLAS_NATURE_MOUNTAIN_FIRST),snow)==ATLAS_MEMORY_MAP_SNOW);
    assert(AtlasMemoryMap_Classify(Dry(ATLAS_NATURE_MOUNTAIN_FIRST),sand)==ATLAS_MEMORY_MAP_SAND);

    assert(!AtlasMemoryMap_Classify(0,grass));
    assert(!AtlasMemoryMap_Classify(Dry(1),grass));
    assert(!AtlasMemoryMap_Classify(Dry(ATLAS_CAVE_MOUTH),grass));
    assert(!AtlasMemoryMap_Classify(Dry(ATLAS_CAVE_FLOOR),grass));
    assert(!AtlasMemoryMap_Classify(Dry(ATLAS_ICE_SEA),grass));
    assert(!AtlasMemoryMap_Classify(Dry(ATLAS_ICE_LAKE),grass));
    assert(!AtlasMemoryMap_Classify(Dry(ATLAS_NATURE_WATER_FIRST),grass));
    assert(!AtlasMemoryMap_Classify(Dry(ATLAS_SOLID_GRASS_BOULDER)|PACK_COLLISION(1),grass));
    sGeneration=35;
    assert(!AtlasMemoryMap_Classify(Dry(ATLAS_SOLID_GRASS_BOULDER),grass));
    sGeneration=54;
    /* Every possible metatile ID, collision state, and wet semantic
     * must be forbidden as a dry observation when either gate fails. */
    unsigned rejection=0;
    for (unsigned id=0;id<1024;id++)
    {
        for(unsigned collision=1;collision<4;collision++)
        {
            assert(!AtlasMemoryMap_Classify(Dry(id)|PACK_COLLISION(collision),grass));
            rejection++;
        }
        for(unsigned water=1;water<4;water++)
        {
            assert(!AtlasMemoryMap_Classify(Dry(id),grass|water));
            rejection++;
        }
        assert(!AtlasMemoryMap_Classify(PACK_ELEVATION(2)|id,grass));
        rejection++;
    }

    _Static_assert(sizeof(AtlasMemoryMap_Palette)==16*sizeof(u16),"4bpp palette");
    assert(ATLAS_MEMORY_MAP_BLACK==1 && ATLAS_MEMORY_MAP_TEXT==2);
    assert(AtlasMemoryMap_Palette[ATLAS_MEMORY_MAP_BLACK]==RGB_BLACK);
    assert(AtlasMemoryMap_Palette[ATLAS_MEMORY_MAP_TEXT]==RGB_WHITE);
    assert(AtlasMemoryMap_Palette[ATLAS_MEMORY_MAP_ACTOR]==RGB(4,22,25));
    assert(AtlasMemoryMap_Palette[ATLAS_MEMORY_MAP_PIN]==RGB(31,18,3));
    assert(AtlasMemoryMap_ColorStrength(ATLAS_MEMORY_MAP_GREEN,16,FALSE)==ATLAS_MEMORY_MAP_BLACK);
    const u16 playerRgb[]={RGB(13,20,8),RGB(24,21,10),RGB(23,26,28),RGB(17,16,13),RGB(6,14,7)};
    unsigned phaseCases=0;
    for(unsigned terrain=0;terrain<256;terrain++)
        for(unsigned strength=0;strength<256;strength++)
            for(unsigned alternate=0;alternate<2;alternate++)
            {
                unsigned index=AtlasMemoryMap_ColorStrength(terrain,strength,alternate);
                assert(index>0 && index<14);
                if(terrain<ATLAS_MEMORY_MAP_GREEN||terrain>ATLAS_MEMORY_MAP_WOODLAND||!strength||strength>ATLAS_SPATIAL_FOOTPRINT_MAX_STRENGTH)
                    assert(index==ATLAS_MEMORY_MAP_BLACK);
                else if(strength==1 || (strength==2&&alternate))
                    assert(index==ATLAS_MEMORY_MAP_GRAY_INDEX);
                else if(strength<=3)
                    assert(index==ATLAS_MEMORY_MAP_FADED_FIRST+terrain-ATLAS_MEMORY_MAP_GREEN);
                else
                    assert(AtlasMemoryMap_Palette[index]==playerRgb[terrain-ATLAS_MEMORY_MAP_GREEN]);
                phaseCases++;
            }
    for(unsigned terrain=0;terrain<256;terrain++)
        for(unsigned phase=4;phase<256;phase++)
            assert(AtlasMemoryMap_Color(terrain,phase)==ATLAS_MEMORY_MAP_BLACK);
    printf("PASS individual memory map: %u invalid dry footprint states rejected, %u color/strength/phase receipts, opaque black and distinct markers.\n",
        rejection,phaseCases);
}
