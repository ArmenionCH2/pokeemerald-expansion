/* Current generation 35 only. Native stock GEO travel and ordinary input,
 * no artificial actor/map state. Exact generation 34 replay remains separate. */
static void caveNativeArt(int x,int y,unsigned material)
{
    unsigned cell[9],entry;
    for(unsigned q=0;q<9;q++)assert(trRing(x+(int)(q%3)-1,y+(int)(q/3)-1,&entry,&cell[q]));
    unsigned tier=(cell[4]>>4)&7,mask=0;
    static const unsigned neighbors[]={1,5,7,3,2,8,6,0};
    for(unsigned i=0;i<8;i++)if(((cell[neighbors[i]]>>4)&7)>=tier)mask|=1u<<i;
    unsigned base=(material==2?384:material==3?971:924)+
        core->busRead8(core,symbol("gAtlasNatureMaskIndex")+mask);
    uint32_t cliff=base<512?symbol("gAtlasPrimaryMetatiles")+16*base:
        symbol("gAtlasNatureMetatiles")+16*(base-512);
    uint32_t bg[2],hw[2];
    for(unsigned layer=0;layer<2;layer++){
        bg[layer]=core->busRead32(core,symbol(layer?"gOverworldTilemapBuffer_Bg2":"gOverworldTilemapBuffer_Bg3"));
        unsigned control=core->busRead16(core,0x04000008+2*(3-layer));
        hw[layer]=0x06000000+((control>>8)&31)*0x800;
    }
    uint32_t glyph=symbol("gAtlasCaveMouthWords");
    unsigned words[4];
    for(unsigned q=0;q<4;q++){
        words[q]=core->busRead16(core,glyph+2*q);
        unsigned id=words[q]&1023;
        assert(id>=512);
        uint32_t art=symbol("gAtlasNatureTiles")+32*(id-512);
        bool nonzero=false;
        for(unsigned b=0;b<32;b++){
            unsigned byte=core->busRead8(core,0x06000000+32*id+b);
            assert(byte==core->busRead8(core,art+b));nonzero|=byte!=0;
        }
        assert(nonzero);
    }
    uint32_t buffer=core->busRead32(core,symbol("gOverworldTilemapBuffer_Bg1"));
    unsigned control=core->busRead16(core,0x0400000a);
    uint32_t hardware=0x06000000+((control>>8)&31)*0x800;
    unsigned mouths=0;
    for(unsigned i=0;i<1024;i++){
        bool complete=true;
        for(unsigned q=0;q<4;q++){
            unsigned at=((i/32+(q>>1))%32)*32+(i%32+(q&1))%32;
            complete &= core->busRead16(core,buffer+2*at)==words[q] &&
                        core->busRead16(core,hardware+2*at)==words[q];
        }
        if(complete)for(unsigned layer=0;layer<2;layer++)for(unsigned q=0;q<4;q++){
            unsigned at=((i/32+(q>>1))%32)*32+(i%32+(q&1))%32;
            unsigned expected=core->busRead16(core,cliff+8*layer+2*q);
            complete &= core->busRead16(core,bg[layer]+2*at)==expected &&
                        core->busRead16(core,hw[layer]+2*at)==expected;
        }
        mouths+=complete;
    }
    assert(mouths);
    printf("PASS native material %u base cliff %u: %u complete 2x2 BG1 glyphs over matching native cliff BG2/BG3 and linked VRAM art\n",material,base,mouths);
}

static int mountainCaveVisualTour(void)
{
    assert(core->busRead32(core,symbol("gAtlasWorldSeed"))==2928217779u);
    assert(core->busRead16(core,symbol("sAtlasGenerationVersion"))==35);
    assert(!core->busRead8(core,symbol("sAtlasHabitatFixtureMode")));
    trInit();
    unsigned mountains=0,materials=0,passes=0;
    static const unsigned mountainTargets[]={1,7,9};
    for(unsigned visit=0;visit<sizeof(mountainTargets)/sizeof(*mountainTargets);visit++)
    {
        foodGeo(mountainTargets[visit]);frames(0,720);
        if(core->busRead8(core,symbol("gAtlasGeoStatus"))!=1){
            assert(visit!=0); // Generic mountain inspector must not regress.
            continue;
        }
        char label[64];snprintf(label,sizeof(label),"g35-mountain-%u",mountainTargets[visit]);
        struct TrScene scene=trScene(label,false,false);
        if(scene.cliffs && scene.mountainWords && scene.raised)mountains++;
        if(!passes && trCollision())passes++;
    }
    assert(mountains>=2 && passes);
    for(unsigned visit=0;visit<22 && __builtin_popcount(materials)<2;visit++)
    {
        foodGeo(48);frames(0,720);
        if(core->busRead8(core,symbol("gAtlasGeoStatus"))!=1)continue;
        int x,y,lx,ly;trPosition(&x,&y,&lx,&ly);
        unsigned tile=0,semantic=0;
        if(!trRing(x,y-2,&tile,&semantic)||(tile&1023)!=175)continue;
        unsigned material=(semantic>>2)&3;
        printf("NATIVE g35 cave survey visit=%u world=%d,%d mouth=%u material=%u sem=%04x\n",visit+1,x,y-2,tile&1023,material,semantic);
        if(materials&(1u<<material))continue;
        char label[64],path[128];snprintf(label,sizeof(label),"g35-cave-mouth-%u",material);
        trScene(label,false,false);caveNativeArt(x,y-2,material);
        // Stock GEO lands two south of the portal. Walk one tile toward it.
        if(!trWalkTo(x,y-1,32))continue;
        unsigned terrain[400],surface=localPosition(trSave);
        int sx,sy;trPosition(&sx,&sy,&lx,&ly);
        assert(sx==x&&sy==y-1);
        for(unsigned i=0;i<400;i++)terrain[i]=caveTile(i);
        caveNorth(trSave,true);
        assert(localPosition(trSave)==50&&(caveTile(30)&1023)==176&&!actors().mask);
        s32 anchorX,anchorY;nativeWorldPosition(&anchorX,&anchorY,TRUE);
        assert(anchorX==sx&&anchorY==sy);
        snprintf(path,sizeof(path),"build/atlas-emulator/g35-cave-inside-%u.ppm",material);shot(path);
        if(!materials)
        {
            caveMapCheck("build/atlas-emulator/g35-cave-map.ppm");
            caveStep(trSave,20);
            featureColdContinue(48);
            assert(caveAnchor(trSave)&&localPosition(trSave)==70);
            nativeWorldPosition(&anchorX,&anchorY,TRUE);
            assert(anchorX==sx&&anchorY==sy);
            caveStep(trSave,-20);
        }
        caveNorth(trSave,false);
        assert(localPosition(trSave)==surface);
        trPosition(&x,&y,&lx,&ly);
        assert(x==sx&&y==sy);
        for(unsigned i=0;i<400;i++)assert(terrain[i]==caveTile(i));
        snprintf(path,sizeof(path),"build/atlas-emulator/g35-cave-return-%u.ppm",material);shot(path);
        materials|=1u<<material;
        printf("PASS native generation35 cave material=%u exact return terrain and anchor, held D-pad entry/exit\n",material);
    }
    assert(__builtin_popcount(materials)>=2);
    printf("PASS current generation35 mountains=%u blocked cliff=%u cave material mask=%x, save/Continue and no held-input bounce\n",mountains,passes,materials);
    return 0;
}
