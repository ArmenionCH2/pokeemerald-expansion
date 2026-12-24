/* Native roster-500 freshwater witness in the original production ROM.
 * Seed 2928217779, third ordinary GEO River destination (24420929,635930).
 * Host real terrain and selector independently predict Dewpider's exact
 * surface birth at (24420930,635935), river tile 558 at generation 34.
 * Nearby dry bank allows entry without an arbitrary teleport or state write.
 * Normal D-pad movement approaches the bank, then paddles closer if necessary.
 */
static int roster500WaterTour(void)
{
    assert(core->busRead32(core,symbol("gAtlasWorldSeed"))==2928217779u);
    assert(core->busRead8(core,symbol("sAtlasHabitatFixtureMode"))==0);
    layerRoam=symbol("sRoam"); layerAttached=symbol("sAttached");
    layerBreath=symbol("sBreath"); layerFault=symbol("sLayerFault");
    layerMap=symbol("gBackupMapLayout"); layerUpdating=symbol("sWildlifeUpdating");
    layerCamera=symbol("sAtlasCameraUpdating");
    rivalryMapX=symbol("sMapX"); rivalryMapY=symbol("sMapY");
    uint32_t savePointer=symbol("gSaveBlock1Ptr"), fade=symbol("gPaletteFade");
    uint32_t oamTable=symbol("sOamTables_32x32");
    uint32_t tasks=symbol("gTasks"), popupFn=symbol("Task_MapNamePopUpWindow");
    for(unsigned i=0;i<3;i++)foodGeo(3);
    uint32_t geo=symbol("gAtlasGeoResult");
    assert(core->busRead32(core,geo)==24420929u &&
           core->busRead32(core,geo+4)==635930u);
    unsigned key=0; bool admitted=false;
    for(unsigned t=0;t<4800;t++)
    {
        uint32_t save=core->busRead32(core,savePointer);
        int px=huntX((int16_t)core->busRead16(core,save)+7);
        int py=huntY((int16_t)core->busRead16(core,save+2)+7);
        // Walk one tile east and one south along the verified dry bank.
        // If the three-slot native roster does not admit the target there,
        // paddle south to the adjacent river cells, then observe naturally.
        if(t%32==0)
        {
            if(t<1200) key=huntRouteKey(save,24420930,635931);
            else if(t<2400) key=px<24420930?16:px>24420930?32:py<635933?128:py>635933?64:0;
            else if(t<3000) key=py>635931?64:py<635931?128:0;
            else key=py<635933?128:py>635933?64:0;
        }
        frames(t%32<8?key:0,1);
        struct LayerView v=observeLayers();
        if(v.layer || !v.mask)continue;
        bool popup=false;
        for(unsigned i=0;i<16;i++)
        {
            uint32_t item=tasks+40*i;
            if(core->busRead8(core,item+4)&&core->busRead32(core,item)==(popupFn|1))
            { popup=true; break; }
        }
        struct ActorView a=actors();
        uint32_t player=objectsAddr+36*core->busRead8(core,symbol("gPlayerAvatar")+5);
        unsigned playerX=core->busRead16(core,player+0x10),playerY=core->busRead16(core,player+0x12);
        for(unsigned i=0;i<3;i++)
        {
            struct LayerKey birth=v.native[i];
            if(!(v.mask&(1u<<i)) || birth.species!=SPECIES_DEWPIDER ||
               birth.x!=24420930u || birth.y!=635935u || birth.layer!=0)continue;
            assert(v.generation[i] && layerFind(&v,birth));
            if(!admitted)
            {
                admitted=true;
                printf("Natural Dewpider birth=%u,%u layer=%u generation=%u frame=%u\n",
                       birth.x,birth.y,birth.layer,v.generation[i],elapsedFrames);
            }
            unsigned x=a.x[i],y=a.y[i];
            if(x>=35||y>=34)continue;
            uint32_t map=core->busRead32(core,layerMap+8);
            unsigned tile=core->busRead16(core,map+2*(35*y+x))&1023;
            if(huntX(x)==(int32_t)birth.x && huntY(y)==(int32_t)birth.y)
                assert(tile==558);
            uint32_t sprite=spritesAddr+0x44*core->busRead8(core,rosterAddr+28*i+21);
            unsigned a0=core->busRead16(core,sprite),a1=core->busRead16(core,sprite+2),a2=core->busRead16(core,sprite+4);
            if(popup||(core->busRead8(core,sprite+0x3e)&4)||(core->busRead8(core,sprite+0x3f)&4)||
               (core->busRead32(core,fade+12)&0x80000000u))continue;
            int sx=a1&511,sy=a0&255;
            if(sx>=256)sx-=512;
            if(sy>=160)sy-=256;
            if(sx<0||sy<0||sx+32>240||sy+32>160||(a0&0x0300)||
               (a0&0x0c00)==0x0800||(a0&0x2000))continue;
            if(abs((int)x-(int)playerX)>5||abs((int)y-(int)playerY)>3)continue;
            if(!presentationOam(sprite,oamTable,a0,a1,a2))continue;
            printf("PASS natural freshwater Dewpider: birth=(%u,%u), occupied=(%d,%d), player=(%d,%d), current tile=%u, hardware OAM visible, frame=%u\n",
                   birth.x,birth.y,huntX(x),huntY(y),huntX(playerX),huntY(playerY),tile,elapsedFrames);
            shot("build/atlas-emulator/roster500-dewpider.ppm");
            return 0;
        }
        if(t%600==0)printf("Dewpider route player=%d,%d current mask=%u admitted=%u\n",px,py,a.mask,admitted);
    }
    return 3;
}
