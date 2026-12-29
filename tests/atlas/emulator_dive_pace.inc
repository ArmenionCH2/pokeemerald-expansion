/* Native same-route comparison. Only ordinary pad input; reads current ROM
 * state and the player's uploaded OBJ tiles. No save, actor or clock writes. */
static bool8 divePaceTrail(uint32_t obj)
{
    // The two outside pixels mark exertion; the ambient pair never uses them.
    for (unsigned y=10; y<=12; y++)
    {
        unsigned row = 4*((y/8)*16 + y%8);
        if ((core->busRead8(core,obj+row) & 15) == 6
            || (core->busRead8(core,obj+row+8*4+3) >> 4) == 6)
            return TRUE;
    }
    return FALSE;
}

// During a mid-stride ascent the full redraw may finish in the middle of
// the native camera callback. Detect its actual hardware publication rather
// than sampling the first VBlank after the air counter reached zero.
static unsigned divePaceSubmergedEntries(void)
{
    unsigned first=core->busRead16(core,symbol("gAtlasBedWords40"))&1023;
    uint32_t bg=0x06000000+((core->busRead16(core,0x0400000E)>>8)&31)*0x800;
    uint32_t fg=0x06000000+((core->busRead16(core,0x0400000C)>>8)&31)*0x800;
    unsigned n=0;
    for (unsigned i=0; i<1024; i++)
    {
        unsigned b=core->busRead16(core,bg+i*2)&1023, f=core->busRead16(core,fg+i*2)&1023;
        n+=(b>=first && b<first+20) || (b>=first+32 && b<first+36)
           || (f>=first+20 && f<first+32);
    }
    return n;
}

// Called at the first observed zero, NOT after a fixed sleep. The established
// Gen54 full-layer publication bound is 24 display frames; on this route
// the matching parent took three more displays to publish the actual VRAM.
static void divePaceSurfacePublication(const char *phase)
{
    uint32_t visible=symbol("sBedVisible");
    unsigned redraw=0, hw=0;
    while(core->busRead8(core,visible) && redraw<24) { frames(0,1); redraw++; }
    assert(!core->busRead8(core,visible));
    unsigned entries=divePaceSubmergedEntries();
    while(entries && hw<4) { frames(0,1); hw++; entries=divePaceSubmergedEntries(); }
    printf("Low-air %s ascent: buffer %u display frames + %u until surface VRAM, %u submerged map entries left\n",
           phase,redraw,hw,entries);
    assert(!entries);
}

static void divePaceTour(const char *mode, uint32_t breath, uint32_t swim)
{
    bool8 strong = strcmp(mode,"strong") == 0;
    assert(strong || strcmp(mode,"easy") == 0);
    uint32_t save=symbol("gSaveBlock1Ptr"), avatar=symbol("gPlayerAvatar");
    uint32_t sprite=spritesAddr+0x44*core->busRead8(core,avatar+4);
    uint32_t obj=0x06010000+32*(core->busRead16(core,sprite+4)&1023);
    bool8 current=core->busRead16(core,symbol("sAtlasGenerationVersion"))>=54;
    unsigned keys=strong ? 34 : 32, steps=0, first=0, last=0, before=0, after=0;
    int prev=localPosition(save);
    bool8 visible=FALSE, captured=FALSE;
    for (unsigned i=0; i<360 && steps<5; i++)
    {
        frames(keys,1);
        unsigned air=core->busRead16(core,breath);
        assert(air);
        bool8 trail=divePaceTrail(obj);
        visible |= trail;
        if (!captured && steps==2 && ((!strong || !current) || trail))
        {
            shot(strong ? "build/atlas-emulator/dive-strong.ppm" : "build/atlas-emulator/dive-easy.ppm");
            captured=TRUE;
        }
        int pos=localPosition(save);
        if (pos==prev) continue;
        assert(pos==prev-1); // identical contiguous riverbed; no skipped squares
        prev=pos;
        if (++steps==1) { first=i; before=air; }
        if (steps==5) { last=i; after=air; }
    }
    assert(steps==5 && captured && visible==(strong && current));
    // The display cadence depends on the scene; air values count actual
    // active field updates. Check the tradeoff rather than exact frame timing.
    unsigned used=before-after;
    assert(strong ? (last-first<100 && (current ? used>80 && used<100 : used==48))
                  : (last-first>=100 && used==80));
    printf("PASS dive pace %s: four riverbed tiles, %u display frames, %u air, strong OBJ trail %u\n",
           mode,last-first,used,visible);
    frames(0,48); // finish the claimed fifth stride; now the swimmer is still
    unsigned initial=core->busRead16(core,breath), old=initial, spent=0;
    for (unsigned i=0; i<64; i++)
    {
        frames(2,1);
        unsigned air=core->busRead16(core,breath);
        assert(prev==localPosition(save) && air<=old && old-air<=1 && !divePaceTrail(obj));
        spent+=old-air; old=air;
    }
    assert(spent>16 && spent==initial-old);
    if (strong && current)
    {
        unsigned wait=0;
        while(core->busRead16(core,breath)>12 && ++wait<1000) frames(0,1);
        assert(core->busRead16(core,breath)==12);
        old=12;
        bool8 charged=FALSE;
        for (unsigned i=0; i<48 && old; i++)
        {
            frames(18,1); // return along the very same confirmed-deep corridor
            unsigned air=core->busRead16(core,breath);
            assert(air<=old && old-air<=2);
            if(old-air==2) charged=TRUE;
            old=air;
        }
        assert(charged && !old);
        divePaceSurfacePublication("mid-stride");
    }
    else { frames(1,4); frames(0,24); }
    assert(!core->busRead16(core,breath) && core->busRead8(core,swim));
    checkBed(0);
    printf("PASS idle B: %u air across 64 frames with no surcharge or strong wake; %s ascent\n",
           spent,strong && current ? "exertion expiry" : "manual");
}
