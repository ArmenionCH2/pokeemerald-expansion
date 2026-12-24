/* Natural volcanic-specialist witness in the unmodified production ROM.
 * The stock Volcano GEO destination and immutable birth are from the
 * independent real-geometry/selector witness. No actor injection, fixture
 * switch, teleport to arbitrary coordinates, or field state writes.
 * Seed 1571784640, first GEO5 (6261718,1918086). A dry, same-elevation
 * route 3E+11N leads to (6261721,1918075), two tiles south of the
 * changed Torkoal birth (baseline species 312 at that exact coordinate).
 */
static int volcanoHabitatTour(void)
{
    static const uint32_t seed=1571784640u;
    static const unsigned visits=1, species=SPECIES_TORKOAL, expectedTile=431;
    static const int launchX=6261718, launchY=1918086, birthX=6261721, birthY=1918073;
    static const int goalX=6261721, goalY=1918075;
    assert(core->busRead32(core,symbol("gAtlasWorldSeed"))==seed);
    assert(core->busRead8(core,symbol("sAtlasHabitatFixtureMode"))==0);
    assert(core->busRead16(core,symbol("sAtlasGenerationVersion"))==34);
    layerRoam=symbol("sRoam");layerAttached=symbol("sAttached");
    layerBreath=symbol("sBreath");layerFault=symbol("sLayerFault");
    layerMap=symbol("gBackupMapLayout");layerUpdating=symbol("sWildlifeUpdating");
    layerCamera=symbol("sAtlasCameraUpdating");
    rivalryMapX=symbol("sMapX");rivalryMapY=symbol("sMapY");
    uint32_t savePointer=symbol("gSaveBlock1Ptr"),fade=symbol("gPaletteFade");
    uint32_t oamTable=symbol("sOamTables_32x32");
    uint32_t tasks=symbol("gTasks"),popupFn=symbol("Task_MapNamePopUpWindow");
    for(unsigned i=0;i<visits;i++)foodGeo(5);
    uint32_t geo=symbol("gAtlasGeoResult");
    printf("Volcanic destination (%d,%d), witness (%d,%d), goal (%d,%d)\n",
           (int32_t)core->busRead32(core,geo),(int32_t)core->busRead32(core,geo+4),
           birthX,birthY,goalX,goalY);
    assert((int32_t)core->busRead32(core,geo)==launchX &&
           (int32_t)core->busRead32(core,geo+4)==launchY);
    unsigned key=0;bool admitted=false;
    for(unsigned t=0;t<6000;t++)
    {
        uint32_t save=core->busRead32(core,savePointer);
        int px=huntX((int16_t)core->busRead16(core,save)+7);
        int py=huntY((int16_t)core->busRead16(core,save+2)+7);
        if(t%32==0)
            key=(!core->busRead8(core,layerUpdating) && !core->busRead8(core,layerCamera))
                ? huntRouteKey(save,goalX,goalY) : 0;
        frames(t%32<8?key:0,1);
        struct LayerView v=observeLayers();
        if(incompleteSince)continue;
        assert(!v.layer);
        // A known candidate's exact immutable birth cannot resolve to the
        // broad-pool species when the new native selector is actually linked.
        for(unsigned j=0;j<v.count;j++)
        {
            struct LayerKey resident=v.resident[j];
            if(resident.x==(uint32_t)birthX && (int32_t)resident.y==birthY && !resident.layer
               && resident.species!=species)
            {
                fprintf(stderr,"Volcanic selector mismatch at exact birth (%d,%d): expected %u, got %u\n",
                        birthX,birthY,species,resident.species);
                return 1;
            }
        }
        struct ActorView a=actors();
        bool popup=false;
        for(unsigned i=0;i<16;i++){
            uint32_t item=tasks+40*i;
            if(core->busRead8(core,item+4)&&core->busRead32(core,item)==(popupFn|1)){popup=true;break;}
        }
        uint32_t player=objectsAddr+36*core->busRead8(core,symbol("gPlayerAvatar")+5);
        unsigned playerX=core->busRead16(core,player+0x10),playerY=core->busRead16(core,player+0x12);
        for(unsigned i=0;i<3;i++)
        {
            struct LayerKey birth=v.native[i];
            if(!(v.mask&(1u<<i)) || birth.species!=species || birth.x!=(uint32_t)birthX ||
               (int32_t)birth.y!=birthY || birth.layer!=0)continue;
            assert(v.generation[i] && layerFind(&v,birth));
            if(!admitted)
            {
                admitted=true;
                printf("Natural volcanic specialist species=%u birth=%u,%d layer=0 generation=%u frame=%u\n",
                        species,birth.x,(int32_t)birth.y,v.generation[i],elapsedFrames);
            }
            unsigned x=a.x[i],y=a.y[i];
            if(x>=35||y>=34)continue;
            uint32_t map=core->busRead32(core,layerMap+8);
            unsigned tile=core->busRead16(core,map+2*(35*y+x));
            if(huntX(x)==birthX && huntY(y)==birthY)
                assert((tile&1023)==expectedTile && !(tile&0xc00));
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
            printf("PASS natural volcanic specialist: species=%u birth=(%u,%d) occupied=(%d,%d) player=(%d,%d) current tile=%u hardware OAM visible frame=%u\n",
                   species,birth.x,(int32_t)birth.y,huntX(x),huntY(y),huntX(playerX),huntY(playerY),tile&1023,elapsedFrames);
            shot("build/atlas-emulator/volcanic-habitat.ppm");
            return 0;
        }
        if(t%600==0)
        {
            printf("Volcanic route player=%d,%d mask=%u admitted=%u resident=%u\n",px,py,a.mask,admitted,v.count);
            for(unsigned j=0;j<3;j++)if(a.mask&(1u<<j))
                printf("live species %u birth %u,%d pos=%d,%d\n",v.native[j].species,v.native[j].x,(int32_t)v.native[j].y,huntX(a.x[j]),huntY(a.y[j]));
            for(unsigned j=0;j<v.count;j++)if(abs((int)v.resident[j].x-birthX)<=15&&abs((int32_t)v.resident[j].y-birthY)<=15)
                printf("resident species %u birth %u,%d\n",v.resident[j].species,v.resident[j].x,(int32_t)v.resident[j].y);
        }
    }
    return 3;
}
