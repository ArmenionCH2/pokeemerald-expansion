/* Native before/after visual qualification. Both modes use fixed RTC,
 * stock GEO destinations and controller keys only. All terrain/graphics
 * probes are read-only; no fixture edits or artificial teleports. */
static uint32_t trSave,trAvatar,trMap,trMapX,trMapY,trCenterX,trCenterY,trRX,trRY,trEntries,trSemantics;
static unsigned trHash(unsigned h,unsigned value)
{
    return (h^value)*16777619u;
}
static unsigned trOptionalSymbol(const char *name)
{
    FILE *f=fopen(symbolFile,"r");assert(f);
    unsigned addr;char type,word[200];
    while(fscanf(f,"%x %c %199s",&addr,&type,word)==3)
        if(!strcmp(word,name)){fclose(f);return addr;}
    fclose(f);return 0;
}
static void trInit(void)
{
    trSave=symbol("gSaveBlock1Ptr");trAvatar=symbol("gPlayerAvatar");
    trMap=symbol("gBackupMapLayout");trMapX=symbol("sMapX");trMapY=symbol("sMapY");
    trCenterX=symbol("sCenterX");trCenterY=symbol("sCenterY");
    trRX=symbol("sPX");trRY=symbol("sPY");trEntries=symbol("sEntries");trSemantics=symbol("sSemantics");
    // Existing ordinary dry route planner reads this same native grid.
    layerMap=trMap;rivalryMapX=trMapX;rivalryMapY=trMapY;
}
static bool trWater(unsigned e){return (e&1023)>=512&&(e&1023)<887;}
static uint32_t trPlayer(void)
{
    return objectsAddr+36*core->busRead8(core,trAvatar+5);
}
static void trWait(void)
{
    for(unsigned f=0;f<240;f++){
        uint32_t p=trPlayer();
        if(!core->busRead8(core,symbol("sAtlasCameraUpdating")) &&
           !core->busRead8(core,symbol("sWildlifeUpdating")) &&
           core->busRead8(core,trAvatar+3)!=1 && !(core->busRead8(core,p)&2) &&
           core->busRead16(core,p+0x10)==core->busRead16(core,p+0x14) &&
           core->busRead16(core,p+0x12)==core->busRead16(core,p+0x16))return;
        frames(0,1);
    }
    assert(!"Terrain visual route did not settle");
}
static void trPosition(int *x,int *y,int *lx,int *ly)
{
    uint32_t p=trPlayer();
    *lx=core->busRead16(core,p+0x10);*ly=core->busRead16(core,p+0x12);
    s32 wx,wy;nativeWorldPosition(&wx,&wy,FALSE);
    int mx=huntX(*lx),my=huntY(*ly);
    assert(mx==wx&&my==wy);
    *x=wx;*y=wy;
}
static bool trRing(int wx,int wy,unsigned *entry,unsigned *semantic)
{
    int dx=wx-((int32_t)core->busRead32(core,trCenterX)-24);
    int dy=wy-((int32_t)core->busRead32(core,trCenterY)-24);
    if(dx<0||dx>=49||dy<0||dy>=49)return false;
    unsigned at=((dy+core->busRead8(core,trRY))%49)*49+(dx+core->busRead8(core,trRX))%49;
    unsigned e=core->busRead16(core,trEntries+2*at);
    if(!(e&0x8000))return false;
    *entry=e&0x3fff;*semantic=core->busRead16(core,trSemantics+2*at);
    return true;
}
/* Independent read-only reproduction of the native bank-distance geometry.
 * Physical dive permission is also validated below using actual A input. */
static unsigned trBank(int wx,int wy)
{
    unsigned e,s;
    assert(trRing(wx,wy,&e,&s));
    if(!trWater(e)||!(s&3))return 0;
    for(int r=1;r<6;r++)for(int d=-r;d<r;d++){
        int x[]={wx+d,wx+r,wx-d,wx-r},y[]={wy-r,wy+d,wy+r,wy-d};
        for(unsigned q=0;q<4;q++){
            if(!trRing(x[q],y[q],&e,&s)||!trWater(e))return r;
        }
    }
    return 6;
}
struct TrScene { unsigned cliffs,rock,tree,water,raised,slopeWords,mountainWords,highlandWords,screeWords,surfaceWords,shallowWords,openWords,broadWords,groveWords,shrubPairs,bank; };
static struct TrScene trScene(const char *label,bool wet,bool underwater)
{
    const unsigned fnv=2166136261u;
    struct TrScene result={0};
    trWait();frames(0,3);trWait();
    int x,y,lx,ly;trPosition(&x,&y,&lx,&ly);
    uint32_t map=core->busRead32(core,trMap+8);
    int ox=(int32_t)core->busRead32(core,trMapX),oy=(int32_t)core->busRead32(core,trMapY);
    unsigned tileHash=fnv,physicalHash=fnv,semHash=fnv,heightLow=255,heightHigh=0;
    for(int dy=-4;dy<=4;dy++)for(int dx=-6;dx<=6;dx++){
        unsigned e,s;int xx=lx+dx,yy=ly+dy;
        assert(xx>=0&&xx<35&&yy>=0&&yy<34);
        assert(trRing(ox+xx,oy+yy,&e,&s));
        assert(e==core->busRead16(core,map+2*(yy*35+xx)));
        unsigned id=e&1023;bool cliff=AtlasTiles_IsCliff(id);
        if(cliff)assert(e&0xc00);
        result.cliffs+=cliff;result.rock+=id>=384&&id<435;
        result.tree+=(id>=369&&id<378)||(id>=915&&id<924);
        result.water+=trWater(e);
        result.raised+=((s>>4)&7)>0;
        unsigned height=s>>8;if(height<heightLow)heightLow=height;if(height>heightHigh)heightHigh=height;
        tileHash=trHash(tileHash,e);semHash=trHash(semHash,s);
        physicalHash=trHash(physicalHash,(e&0x3c00)|!!cliff|(trWater(e)<<1)|((s&3)<<2));
        if(!dx&&!dy)assert(wet?trWater(e):!(e&0xc00)&&!trWater(e));
    }
    assert(!!core->busRead8(core,symbol("sSwimming"))==wet);
    assert(!!core->busRead16(core,symbol("sBreath"))==underwater);
    result.bank=wet?trBank(ox+lx,oy+ly):0;
    unsigned char slope[1024]={0};
    uint32_t slopeAddr=symbol("gAtlasSlopeWords");
    for(unsigned i=0;i<256;i++){
        unsigned w=core->busRead16(core,slopeAddr+2*i);
        if(w)slope[w&1023]=1;
    }
    unsigned highlandAddr=trOptionalSymbol("gAtlasHighlandSlopeWords");
    if(highlandAddr)for(unsigned i=0;i<128;i++){
        unsigned w=core->busRead16(core,highlandAddr+2*i);
        if(w)slope[w&1023]=1;
    }
    unsigned depthSymbol=trOptionalSymbol("gAtlasSurfaceDepthFirst");
    unsigned depthFirst=depthSymbol?core->busRead16(core,depthSymbol):0;
    unsigned hardware[3]={fnv,fnv,fnv},buffers[3]={fnv,fnv,fnv};
    bool artChecked[63]={0};
    for(unsigned bg=1;bg<=3;bg++){
        uint32_t buffer=core->busRead32(core,symbol(bg==1?"gOverworldTilemapBuffer_Bg1":bg==2?"gOverworldTilemapBuffer_Bg2":"gOverworldTilemapBuffer_Bg3"));
        unsigned cnt=core->busRead16(core,0x04000008+2*bg);
        uint32_t screen=0x06000000+((cnt>>8)&31)*0x800;
        for(unsigned i=0;i<1024;i++){
            unsigned w=core->busRead16(core,buffer+2*i),actual=core->busRead16(core,screen+2*i);
            buffers[bg-1]=trHash(buffers[bg-1],w);hardware[bg-1]=trHash(hardware[bg-1],actual);
            unsigned aid=actual&1023;
            if(bg==2){
                result.slopeWords+=slope[aid];
                result.groveWords+=aid==0x2a3||aid==0x2a4||aid==0x2a5;
                if(i%32!=31){
                    unsigned next=core->busRead16(core,screen+2*(i+1))&1023;
                    result.shrubPairs+=(aid==0x263&&next==0x264)||(aid==0x264&&next==0x263);
                }
            }
            if(depthFirst){
                result.mountainWords+=aid>=950&&aid<976;
                result.screeWords+=aid==984||aid==985;
                result.highlandWords+=aid>=986&&aid<=1012;
                if(((aid>=950&&aid<976)||(aid>=984&&aid<=1012))&&!artChecked[aid-950]){
                    uint32_t art=symbol("gAtlasNatureTiles")+32*(aid-512);
                    for(unsigned b=0;b<32;b++)
                        assert(core->busRead8(core,0x06000000+32*aid+b)==core->busRead8(core,art+b));
                    artChecked[aid-950]=true;
                }
            }
            if(bg==3){
                if(depthFirst)result.surfaceWords+=aid>=depthFirst&&aid<depthFirst+8;
                if((actual>>12)==4){
                    result.shallowWords+=aid==448||aid==449;
                    result.openWords+=aid==454||aid==455;
                    result.broadWords+=aid==456||aid==457;
                }
            }
        }
    }
    int depthFrame=-1;
    if(depthFirst&&wet&&!underwater){
        uint32_t frameAddr=symbol("gAtlasSurfaceDepthFrames");
        unsigned char actual[256],candidate[256];
        bytes(0x06000000+32*depthFirst,actual,sizeof(actual));
        for(unsigned f=0;f<8;f++){
            bytes(frameAddr+256*f,candidate,sizeof(candidate));
            if(!memcmp(actual,candidate,sizeof(actual))){depthFrame=f;break;}
        }
        assert(depthFrame>=0);
    }
    unsigned palHash=fnv,pixelHash=fnv;
    for(unsigned i=0;i<256;i++)palHash=trHash(palHash,core->busRead16(core,0x05000000+2*i));
    for(unsigned i=0;i<240*160;i++)pixelHash=trHash(pixelHash,pixels[i]&0xffffff);
    printf("TERRAIN_SCENE %s world=%d,%d tiles=%08x semantics=%08x physics=%08x cliffs=%u rock=%u tree=%u wet=%u raised=%u height=%u..%u slopeWords=%u mountainWords=%u highlandWords=%u screeWords=%u bank=%u depthFirst=%u depthWords=%u animFrame=%d bands=%u/%u/%u groveWords=%u shrubPairs=%u palette=%08x framebuffer=%08x buffers=%08x/%08x/%08x hardware=%08x/%08x/%08x\n",
           label,x,y,tileHash,semHash,physicalHash,result.cliffs,result.rock,result.tree,result.water,result.raised,heightLow,heightHigh,
           result.slopeWords,result.mountainWords,result.highlandWords,result.screeWords,result.bank,depthFirst,result.surfaceWords,depthFrame,result.shallowWords,result.openWords,result.broadWords,result.groveWords,result.shrubPairs,palHash,pixelHash,buffers[0],buffers[1],buffers[2],hardware[0],hardware[1],hardware[2]);
    char path[128];snprintf(path,sizeof(path),"build/atlas-emulator/terrain-%s.ppm",label);shot(path);
    return result;
}
static bool trWalkTo(int gx,int gy,unsigned maximum)
{
    for(unsigned i=0;i<maximum;i++){
        trWait();int x,y,lx,ly;trPosition(&x,&y,&lx,&ly);
        if(x==gx&&y==gy)return true;
        unsigned key=huntRouteKey(core->busRead32(core,trSave),gx,gy);
        if(!key){frames(0,20);continue;}
        frames(key,8);frames(0,24);trWait();
    }
    return false;
}
static bool trCollision(void)
{
    int x,y,lx,ly;trPosition(&x,&y,&lx,&ly);
    uint32_t map=core->busRead32(core,trMap+8);
    static const int dx[]={1,-1,0,0},dy[]={0,0,1,-1};
    static const unsigned keys[]={16,32,128,64};
    // Find the nearest reachable dry neighbor of a real solid cliff,
    // not merely the closest geometric wall through another obstacle.
    int queue[1190],seen[1190],dist[1190],head=0,tail=0;memset(seen,0,sizeof(seen));
    int start=ly*35+lx;queue[tail++]=start;seen[start]=1;dist[start]=0;
    int gx=0,gy=0,direction=-1;
    while(head<tail && direction<0){
        int at=queue[head++],px=at%35,py=at/35;
        unsigned here=core->busRead16(core,map+2*at);
        for(unsigned d=0;d<4;d++){
            int xx=px+dx[d],yy=py+dy[d];
            if(xx<0||xx>=35||yy<0||yy>=34)continue;
            int next=yy*35+xx;unsigned there=core->busRead16(core,map+2*next);
            if(AtlasTiles_IsCliff(there&1023)&&(there&0xc00)){
                gx=x+px-lx;gy=y+py-ly;direction=d;break;
            }
            if(seen[next]||(there&0xc00)||trWater(there)||
               ((here>>12)&&(there>>12)&&(here>>12)!=(there>>12)))continue;
            if(dist[at]>=18)continue;
            seen[next]=1;dist[next]=dist[at]+1;queue[tail++]=next;
        }
    }
    if(direction<0||!trWalkTo(gx,gy,80))return false;
    trPosition(&x,&y,&lx,&ly);assert(x==gx&&y==gy);
    map=core->busRead32(core,trMap+8);
    unsigned d=direction,wall=core->busRead16(core,map+2*((ly+dy[d])*35+lx+dx[d]));
    assert(AtlasTiles_IsCliff(wall&1023)&&(wall&0xc00));
    frames(keys[d],32);frames(0,32);trWait();trPosition(&x,&y,&lx,&ly);
    assert(x==gx&&y==gy);
    printf("PASS actual blocked cliff contact: tile %u at (%d,%d), held direction did not move player\n",wall&1023,gx+dx[d],gy+dy[d]);
    return true;
}
static int terrainLandVisualTour(void)
{
    assert(core->busRead32(core,symbol("gAtlasWorldSeed"))==2928217779u);
    assert(core->busRead16(core,symbol("sAtlasGenerationVersion"))==34);
    assert(!core->busRead8(core,symbol("sAtlasHabitatFixtureMode")));
    trInit();
    foodGeo(1);frames(0,720);
    int x,y,lx,ly;trPosition(&x,&y,&lx,&ly);
    assert(x==16697876&&y==1489429);
    struct TrScene mountain=trScene("mountain",false,false);
    assert(mountain.cliffs&&mountain.rock&&mountain.slopeWords);
    if(trOptionalSymbol("gAtlasSurfaceDepthFirst"))assert(mountain.mountainWords);
    // Actual stock path toward a broad rocky ridge. It crosses a loaded
    // chunk boundary; physical dry navigation is identical in both ROMs.
    unsigned hits=core->busRead32(core,symbol("gAtlasCacheHits")),miss=core->busRead32(core,symbol("gAtlasCacheMisses"));
    if(!trWalkTo(16697893,1489423,140)){fprintf(stderr,"Rocky ridge target not reached\n");return 3;}
    struct TrScene rocky=trScene("rocky-ridge",false,false);
    assert(rocky.rock>=90&&rocky.cliffs&&rocky.slopeWords);
    if(trOptionalSymbol("gAtlasSurfaceDepthFirst"))assert(rocky.mountainWords);
    if(trOptionalSymbol("gAtlasHighlandSlopeWords"))assert(rocky.highlandWords);
    assert(core->busRead32(core,symbol("gAtlasCacheHits"))>hits);
    assert(core->busRead32(core,symbol("gAtlasCacheMisses"))==miss);
    if(!trCollision()){fprintf(stderr,"Native rock cliff contact not reached\n");return 3;}
    foodGeo(9);frames(0,720);trPosition(&x,&y,&lx,&ly);
    assert(x==16698044&&y==1063714);
    struct TrScene foothill=trScene("foothills",false,false);
    assert(foothill.cliffs&&foothill.rock);
    foodGeo(44);frames(0,720);trPosition(&x,&y,&lx,&ly);
    assert(x==834887&&y==-1915211);
    struct TrScene trees=trScene("wooded-landing",false,false);
    assert(trees.tree>=9&&trees.cliffs);
    hits=core->busRead32(core,symbol("gAtlasCacheHits"));miss=core->busRead32(core,symbol("gAtlasCacheMisses"));
    if(!trWalkTo(834886,-1915195,140)){fprintf(stderr,"Wooded slope target not reached\n");return 3;}
    trees=trScene("wooded-slope",false,false);
    assert(trees.tree>=9&&trees.cliffs&&trees.slopeWords);
    assert(core->busRead32(core,symbol("gAtlasCacheHits"))>hits);
    assert(core->busRead32(core,symbol("gAtlasCacheMisses"))==miss);
    // A fourth stock grove supplies broad intact canopy and low passive
    // understory for the camera decoration comparison.
    for(unsigned i=0;i<4;i++)foodGeo(17);
    frames(0,720);trPosition(&x,&y,&lx,&ly);
    assert(x==12523389&&y==2340691);
    struct TrScene grove=trScene("dense-grove",false,false);assert(grove.tree>=9);
    if(trOptionalSymbol("gAtlasSurfaceDepthFirst"))assert(grove.shrubPairs);
    puts("PASS native rocky mountain, foothills, wooded slope and grove art with physical cliff collision and cached streaming");
    return 0;
}
static int terrainWaterVisualTour(void)
{
    assert(core->busRead32(core,symbol("gAtlasWorldSeed"))==1571784640u);
    assert(core->busRead16(core,symbol("sAtlasGenerationVersion"))==34);
    assert(!core->busRead8(core,symbol("sAtlasHabitatFixtureMode")));
    trInit();
    uint32_t breath=symbol("sBreath"),swim=symbol("sSwimming");
    // Identical genuine starting route to the existing --dive acceptance.
    frames(0,240);frames(34,100);frames(130,140);frames(34,130);frames(0,60);
    assert(core->busRead8(core,swim)&&!core->busRead16(core,breath));
    struct TrScene deep=trScene("water-deep",true,false);
    assert(deep.bank>=3);checkBed(0);

    frames(1,4);frames(0,20);
    assert(core->busRead16(core,breath)>550);checkBed(1);
    trScene("water-under",true,true);
    frames(1,4);frames(0,20);
    assert(!core->busRead16(core,breath)&&core->busRead8(core,swim));checkBed(0);
    frames(1,4);frames(0,530);checkBed(1);
    assert(core->busRead16(core,breath)>0&&core->busRead16(core,breath)<=100);
    frames(0,100);assert(!core->busRead16(core,breath)&&core->busRead8(core,swim));checkBed(0);
    frames(1,4);frames(0,20);assert(core->busRead16(core,breath)>550);
    unsigned framesToShallow=0;
    for(;framesToShallow<440&&core->busRead16(core,breath);framesToShallow++)frames(18,1);
    frames(0,24);
    assert(framesToShallow<440&&!core->busRead16(core,breath)&&core->busRead8(core,swim));checkBed(0);
    struct TrScene shallow=trScene("water-shallow",true,false);
    assert(shallow.bank>0&&shallow.bank<3);
    if(trOptionalSymbol("gAtlasSurfaceDepthFirst")){
        assert(deep.openWords+deep.broadWords>0 && shallow.shallowWords>0);
        assert(deep.surfaceWords+shallow.surfaceWords>0);
    }
    frames(1,4);frames(0,20);assert(!core->busRead16(core,breath)&&core->busRead8(core,swim));
    printf("PASS native shallow-to-deep physical boundary: deep bank %u, shallow bank %u, automatic ascent after %u movement frames, shallow dive refused\n",deep.bank,shallow.bank,framesToShallow);
    return 0;
}
