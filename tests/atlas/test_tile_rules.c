#include "global.h"
#include "atlas_world.h"
#include "atlas_plan.h"
#include "atlas_tile_rules.h"
#include <assert.h>
#include <stdio.h>

static void Catalogue(void)
{
    unsigned unused = 0, trees = 0;
    for (unsigned id = 0; id < 1024; id++)
    {
        struct AtlasTileRule r = AtlasRules_Inspect(id | 0x3400);
        if (r.placement == ATLAS_UNASSIGNED) { unused++; continue; }
        assert(r.layer <= 2 && r.behavior < NUM_METATILE_BEHAVIORS);
        assert(r.maskPixels == (id == ATLAS_NATURE_MARSH_GRASS ? 8 : 0));
        if (r.placement == ATLAS_CROWN) { assert(r.layer == 2 && r.foreground); trees++; }
        if (r.placement == ATLAS_REED) assert(!r.layer && !r.foreground && r.behavior == MB_ATLAS_REEDS);
        if (r.placement == ATLAS_ROOT) assert(!r.foreground && r.behavior == MB_NORMAL);
        if (r.placement == ATLAS_WATER_SURFACE)
            assert(r.behavior == MB_POND_WATER || r.behavior == MB_OCEAN_WATER);
        if (id >= 288 && id <= 321) assert(r.animations & ATLAS_ANIM_FLOW);
        if (id >= 378 && id <= 381) assert(r.animations == ATLAS_ANIM_BLOOM);
        if (id >= 1022) assert(r.animations == ATLAS_ANIM_FLOWER);
    }
    assert(unused == 4 && trees == 18);
    assert(!AtlasRules_Inspect(558).animations);
    assert(AtlasRules_Inspect(746).animations & ATLAS_ANIM_WATER);
    assert(AtlasRules_Inspect(367).placement == ATLAS_SINGLE && AtlasRules_Inspect(367).foreground);
    assert(AtlasRules_Inspect(13).behavior == MB_TALL_GRASS);
}

static void Groups(void)
{
    u16 w[25];
    for (unsigned part = 0; part < 9; part++)
    {
        unsigned start = 12 - part % 3 - 5 * (part / 3);
        for (unsigned i = 0; i < 25; i++) w[i] = 0x3000 | 888;
        for (unsigned i = 0; i < 9; i++) w[start+i%3+i/3*5] = 0x3400 | (915+i);
        assert(AtlasRules_CheckWindow(w) == ATLAS_TILE_OK);
        for (unsigned i = 0; i < 9; i++)
        {
            unsigned pos = start+i%3+i/3*5;
            w[pos] = 0x3400 | (369+i);
            assert(AtlasRules_CheckWindow(w) == ATLAS_BAD_GROUP);
            w[pos] = 0x3400 | (915+i);
        }
    }
    for (unsigned i = 0; i < 25; i++) w[i] = 0x3000 | 888;
    w[12] = 0x3000 | 900;
    assert(AtlasRules_CheckWindow(w) == ATLAS_BAD_GROUP);
    w[17] = 0x3000 | 223;
    assert(!AtlasRules_CheckWindow(w));
    w[17] = 0x3000 | 888;
    w[12] = 0x3000 | 223;
    assert(AtlasRules_CheckWindow(w) == ATLAS_BAD_GROUP);
    w[7] = 0x3000 | 900;
    assert(!AtlasRules_CheckWindow(w));
    w[17] = w[7];
    assert(AtlasRules_CheckWindow(w) == ATLAS_BAD_GROUP);
    w[12] = 0x3000 | 558;
    assert(AtlasRules_CheckWindow(w) == ATLAS_BAD_FLAGS);
    w[12] |= PACK_COLLISION(1);
    assert(AtlasRules_CheckWindow(w) == ATLAS_BAD_BANK);
    w[12] = 0x3000 | ATLAS_CAVE_LADDER;
    assert(AtlasRules_CheckWindow(w) == ATLAS_WRONG_DOMAIN);
}

static void Stream(s32 cx, s32 cy)
{
    static u16 map[35*34];
    u16 w[25];
    AtlasStream_Reset();
    assert(AtlasStream_Load(map,cx,cy));
    for (int y = 2; y < 32; y++) for (int x = 2; x < 33; x++)
    {
        for (int i = 0; i < 25; i++) w[i] = map[(y-2+i/5)*35+x-2+i%5];
        int wx = cx*20+x-7, wy = cy*20+y-7;
        unsigned issue = AtlasRules_CheckWorld(w, wx, wy);
        if (issue) fprintf(stderr, "tile %x at %d,%d issue %u\n",w[12],wx,wy,issue);
        assert(!issue);
        w[12] = 0x3000 | ((w[12]&1023) == 901 ? 902 : 901);
        assert(AtlasRules_CheckWorld(w, wx, wy) == ATLAS_BAD_TRANSITION);
    }
}

static void Contacts(void)
{
    // Rows own borders against columns. Test both sides of every dry pair.
    static const unsigned owns[4][4] = {
        {0,0,0,0}, {1,0,0,0}, {1,1,0,1}, {1,1,0,0}
    };
    for (unsigned center = 0; center < 4; center++)
        for (unsigned other = 0; other < 4; other++)
        {
            u8 masks[4] = {0};
            masks[other] = 1;
            assert(AtlasRules_Border(center, masks[0], masks[1], masks[2], masks[3])
                   == (owns[center][other] ? other : ATLAS_NO_EDGE));
        }
    assert(AtlasRules_Border(ATLAS_ROCK, 16, 1, 0, 2) == ATLAS_SAND);
    assert(AtlasRules_Border(ATLAS_ROCK, 1, 2, 0, 4) == ATLAS_GREEN);
    assert(AtlasRules_Border(ATLAS_SNOW, 0, 1, 2, 0) == ATLAS_NO_EDGE);

    static const unsigned around[] = {7,13,17,11,8,18,16,6};
    static const unsigned stencil[] = {1,5,7,3,2,8,6,0};
    for (unsigned mask = 0; mask < 256; mask++)
        for (unsigned material = 0; material < 4; material++)
        {
            u16 w[25] = {0}, cells[9] = {0};
            cells[4] = ATLAS_RIVER;
            for (unsigned i = 0; i < 8; i++)
            {
                bool8 wet = !!(mask & (1u << i));
                w[around[i]] = wet ? 0x3400 | 558 : 0x3000 | 888;
                cells[stencil[i]] = wet ? ATLAS_RIVER : material << 2;
            }
            for (unsigned phase = 0; phase < 4; phase++)
            {
                w[12] = AtlasTiles_Render(ATLAS_FALL_FIRST + phase, cells);
                assert(!AtlasRules_CheckWindow(w));
            }
            w[12] = 0x3400 | AtlasTiles_Water(mask, material, ATLAS_SEA);
            assert(!AtlasRules_CheckWindow(w));
            w[12] = 0x3400 | AtlasTiles_Water(mask ^ 1, material, ATLAS_SEA);
            assert(AtlasRules_CheckWindow(w) == ATLAS_BAD_BANK);
        }
}

static void Export(void)
{
    static const char *const placements[] = {
        "unassigned", "single", "3x3 crown", "reed", "root", "contour",
        "water", "portal", "cave only"
    };
    static const char *const interiors[] = {
        "", "floor", "wall contour", "enclosed rock", "ladder", "unused"
    };
    static const char *const animations[] = {
        "flower", "water", "sand bank", "waterfall", "green bank", "flow", "bloom"
    };
    puts("id,placement,cave_role,part_x,part_y,behavior,layer,upper_quadrants,standing_cover_px,graphics_animation");
    for (unsigned id = 0; id < 1024; id++)
    {
        struct AtlasTileRule r = AtlasRules_Inspect(id);
        printf("%u,%s,%s,", id, placements[r.placement], interiors[AtlasRules_CaveRole(id)]);
        if (r.placement == ATLAS_CROWN)
            printf("%u,%u,", AtlasVegetation_Part(id)%3, AtlasVegetation_Part(id)/3);
        else printf(",,");
        printf("%u,%u,%u,%u,", r.behavior, r.layer, r.foreground, r.maskPixels);
        for (unsigned i = 0; i < 7; i++)
            if (r.animations & (1u << i)) printf("%s ", animations[i]);
        puts("");
    }
}

int main(int argc, char **argv)
{
    if (argc == 2 && !strcmp(argv[1], "--csv"))
    {
        Export();
        return 0;
    }
    Catalogue();
    Groups();
    Contacts();
    assert(AtlasWorld_SetGeneration(30));
    assert(AtlasPlan_Begin(0x6821d2d2u));
    while (!AtlasPlan_Step(256));
    Stream(209300,42558);
    Stream(0,0);
    Stream(1,490000);
    puts("PASS Atlas rules: slots, bindings, groups, contacts and 2790 streamed windows");
}
