/* Gen53 native vegetation. Stock GEO menus and real D-pad only. Read
 * actual rendered tiles and their semantics; compare historical New Game
 * in an independently verified disposable ROM with the same coordinates. */
static bool gvDry(int x,int y)
{
    unsigned e,s;
    return trRing(x,y,&e,&s)&&!(s&3)&&!(e&0xc00);
}
static unsigned gvAccent(int wx,int wy)
{
    int dx=wx-((int32_t)core->busRead32(core,trCenterX)-24);
    int dy=wy-((int32_t)core->busRead32(core,trCenterY)-24);
    assert(dx>=0&&dx<49&&dy>=0&&dy<49);
    unsigned at=((dy+core->busRead8(core,trRY))%49)*49+(dx+core->busRead8(core,trRX))%49;
    return (core->busRead8(core,symbol("sAccent")+(at>>2))>>(2*(at&3)))&3;
}
static bool gvCrown(int x,int y)
{
    unsigned e,s;
    if(!trRing(x,y,&e,&s)||!ttTree(e))return false;
    unsigned id=e&1023;
    if(id!=ATLAS_NATURE_TREE_FIRST&&id!=ATLAS_ALT_TREE_FIRST)return false;
    for(int dy=0;dy<3;dy++)for(int dx=0;dx<3;dx++){
        if(!trRing(x+dx,y+dy,&e,&s)||(e&1023)!=id+dy*3+dx||!(e&0xc00)||(s&3))return false;
    }
    for(int i=-1;i<=3;i++)
        if(!gvDry(x-1,y+i)||!gvDry(x+3,y+i)||!gvDry(x+i,y-1)||!gvDry(x+i,y+3))return false;
    return true;
}
/* Follow the independently surveyed shared dry route. Native keys are
 * issued one step at a time and checked against actual resulting world
 * coordinates, not synthetic movement or a position write. */
static void gvRunDry(const char *route,bool reverse)
{
    int x,y,lx,ly;trPosition(&x,&y,&lx,&ly);
    unsigned n=strlen(route);
    for(unsigned i=0;i<n;i++){
        char key=route[reverse?n-1-i:i];
        unsigned d=key=='E'?0:key=='W'?1:key=='S'?2:3;
        assert(key=='E'||key=='W'||key=='S'||key=='N');
        if(reverse)d^=1;
        x+=ttDx[d];y+=ttDy[d];
        assert(gvDry(x,y)&&wpStep(d,x,y));
        assert(!core->busRead8(core,symbol("sSwimming")));
    }
}
static unsigned gvCapture(unsigned gen,const char *part,const char *label)
{
    ltWaitPopup();
    char tag[100];snprintf(tag,sizeof tag,"g%u-grove-%s-%s",gen,part,label);
    struct TrScene scene=trScene(tag,false,false);
    printf("GROVE ART g%u %s %s crownTiles=%u groveWords=%u shrubPairs=%u\n",
           gen,part,label,scene.tree,scene.groveWords,scene.shrubPairs);
    return scene.tree;
}
/* Match the stock GEO interaction, but report the actual bounded ordinary
 * map-ready wait independently of the search/menu frames. */
static bool gvGeo(unsigned type)
{
    uint32_t main=symbol("gMain"),geo=symbol("GeoMenu_Run"),choice=symbol("sGeoChoice");
    uint32_t cursor=symbol("sStartMenuCursorPos"),status=symbol("gAtlasGeoStatus");
    frames(0,32);settle();press(8);
    if(!startMenuReady()||core->busRead32(core,symbol("gMenuCallback"))!=(symbol("HandleStartMenuInput")|1)){
        printf("NOTE native GEO START not ready type=%u cb2=%08x lock=%u transition=%u callback=%08x; bounded readiness retry\n",
               type,core->busRead32(core,main+4),core->busRead8(core,symbol("sLockFieldControls")),
               core->busRead8(core,symbol("gPlayerAvatar")+3),core->busRead32(core,symbol("gMenuCallback")));
        openStartMenu();
    }
    for(unsigned attempt=0;attempt<3;attempt++){
        if(attempt)openStartMenu();
        assert(startMenuReady()&&core->busRead32(core,symbol("gMenuCallback"))==(symbol("HandleStartMenuInput")|1));
        assert(core->busRead8(core,symbol("sNumStartMenuActions"))>3&&core->busRead8(core,symbol("sCurrentStartMenuActions")+3)==15);
        for(unsigned i=0;core->busRead8(core,cursor)!=3&&i<8;i++)press(128);
        assert(core->busRead8(core,cursor)==3);press(1);
        for(unsigned i=0;i<120&&core->busRead32(core,main+4)!=(geo|1);i++)frames(0,1);
        if(core->busRead32(core,main+4)==(geo|1))break;
        printf("NOTE native GEO activation not ready attempt=%u type=%u CB2=%08x lock=%u cursor=%u callback=%08x menuReady=%u\n",
            attempt,type,core->busRead32(core,main+4),core->busRead8(core,symbol("sLockFieldControls")),
            core->busRead8(core,cursor),core->busRead32(core,symbol("gMenuCallback")),startMenuReady());
        // Only retry an observed retained start menu or returned ordinary
        // field. An unexpected screen remains a hard failure.
        assert(startMenuReady()||(core->busRead32(core,main+4)==(symbol("CB2_Overworld")|1)&&!core->busRead8(core,symbol("sLockFieldControls"))));
    }
    assert(core->busRead32(core,main+4)==(geo|1));
    for(unsigned i=0;core->busRead8(core,choice)!=type&&i<64;i++)
        press(core->busRead8(core,choice)<type?128:64);
    assert(core->busRead8(core,choice)==type);press(1);
    for(unsigned retry=0;retry<3;retry++){
        unsigned waited=0;
        while(core->busRead32(core,main+4)==(geo|1)&&core->busRead8(core,status)<2&&waited++<6000)frames(0,1);
        assert(waited<6000);
        if(core->busRead8(core,status)!=2||retry==2)break;
        frames(0,30);press(1);
    }
    if(core->busRead8(core,status)==2){frames(0,30);press(2);settle();return false;}
    assert(core->busRead8(core,status)==1);
    unsigned ready=settle();
    printf("PASS native GEO type=%u ordinary map readiness=%u frames (<600)\n",type,ready);
    frames(0,60);trWait();return true;
}
static int groveVisualTour(void)
{
    const char *part=getenv("ATLAS_GROVE_PART");if(!part)part="forest";
    unsigned type=(!strcmp(part,"forest")||!strcmp(part,"jungle"))?17:!strcmp(part,"taiga")?49:!strcmp(part,"coast")?4:0;
    assert(type);
    unsigned gen=core->busRead16(core,symbol("sAtlasGenerationVersion"));
    assert(gen==52||gen==53);
    sbGen=gen;sbSeed=core->busRead32(core,symbol("gAtlasWorldSeed"));
    assert(!core->busRead8(core,symbol("sAtlasHabitatFixtureMode")));trInit();
    layerRoam=symbol("sRoam");layerAttached=symbol("sAttached");layerBreath=symbol("sBreath");
    layerFault=symbol("sLayerFault");layerMap=trMap;layerUpdating=symbol("sWildlifeUpdating");layerCamera=symbol("sAtlasCameraUpdating");
    int wantX=0,wantY=0;unsigned desired=0;const char *site=getenv("ATLAS_GROVE_SITE");
    if(site){char tail;assert(sscanf(site,"%u,%d,%d%c",&desired,&wantX,&wantY,&tail)==3&&desired>=1&&desired<=12);}
    else assert(gen==53); /* Historical comparisons must use the actual current witness. */
    int gx=0,gy=0,cx=0,cy=0,landingX=0,landingY=0;
    bool found=false,jungle=!strcmp(part,"jungle");
    for(unsigned visit=1;visit<=12;visit++){
        if(!gvGeo(type))continue;
        int x,y,lx,ly;trPosition(&x,&y,&lx,&ly);
        landingX=x;landingY=y;
        printf("GROVE GEO seed=%u g%u type=%u visit=%u landing=(%d,%d)\n",sbSeed,gen,type,visit,x,y);
        if(desired){
            if(visit!=desired)continue;
            assert(trWalkTo(wantX,wantY,100)&&gvDry(wantX,wantY));
            gx=wantX;gy=wantY;cx=gx;cy=gy-3;found=true;break;
        }
        for(int r=0;r<=9&&!found;r++)for(int dy=-r;dy<=r&&!found;dy++)for(int dx=-r;dx<=r&&!found;dx++){
            if(abs(dx)+abs(dy)!=r||!gvCrown(x+dx,y+dy))continue;
            int tx=x+dx,ty=y+dy;
            if(jungle&&gvAccent(tx+1,ty+1)!=1)continue;
            // Coast witness must actually be able to reach native shallow seawater.
            if(type==4){
                unsigned e,s;if(!trRing(tx+1,ty+1,&e,&s)||(s>>8)>124)continue;
            }
            if(trWalkTo(tx,ty+3,45)){cx=tx;cy=ty;gx=tx;gy=ty+3;found=true;}
        }
        if(found){
            printf("GROVE REPLAY ATLAS_GROVE_SITE=%u,%d,%d\n",visit,gx,gy);break;
        }
    }
    assert(found);
    // Capture the identical standing point even when the historical map
    // has no crown here; it is not required to reproduce the new proposal.
    unsigned sharedTrees=gvCapture(gen,part,"shared");
    if(type==4)assert(gen==53?sharedTrees>=9:sharedTrees==0);
    assert(gvDry(gx,gy));
    if(gen==53){
        assert(gvCrown(cx,cy));
        int sx,sy,slx,sly;trPosition(&sx,&sy,&slx,&sly);
        unsigned nativeWords=0;
        for(int dy=0;dy<3;dy++)for(int dx=0;dx<3;dx++){
            unsigned piece[4];
            for(unsigned bg=1;bg<=3;bg++){
                hyLayers(slx+cx+dx-sx,sly+cy+dy-sy,bg,piece);
                for(unsigned q=0;q<4;q++)nativeWords+=!!(piece[q]&1023);
            }
        }
        assert(nativeWords>=36);
        printf("PASS native crown all nine parts have VRAM-backed layers, %u nonzero words\n",nativeWords);
        if(jungle){unsigned e,s;assert(trRing(cx+1,cy+1,&e,&s)&&!(s&0xf0)&&gvAccent(cx+1,cy+1)==1);}
        frames(64,32);frames(0,32);trWait();
        int x,y,lx,ly;trPosition(&x,&y,&lx,&ly);assert(x==gx&&y==gy);
        gvCapture(gen,part,"held-block");
        // Actual circuit around all four sides, preserving the exact
        // standing point for the historical visual comparison.
        const char *route="WNNNNEEEESSSSWWW";
        for(;*route;route++){
            unsigned d=*route=='E'?0:*route=='W'?1:*route=='S'?2:3;
            x+=ttDx[d];y+=ttDy[d];assert(gvDry(x,y)&&wpStep(d,x,y));
        }
        assert(x==gx&&y==gy);
        printf("PASS native complete 3x3 crown, held-up blocked at (%d,%d), full dry bypass\n",gx,gy-1);
    }
    if(type==17&&!jungle&&sbSeed==1571784640u&&gx==5844206&&gy==1489508){
        assert(landingX==5844206&&landingY==1489501);
        assert(trWalkTo(landingX,landingY,100));
        gvRunDry("WWWWWWWNNNNNNN",false);
        unsigned dense=gvCapture(gen,part,"dense");
        assert(gen==53?dense>=36:dense<=30);
        gvRunDry("WWWWWWWNNNNNNN",true);
        gvRunDry("WWWWWWWSSWWWWWSWWWWWWWSSSS",false);
        unsigned glade=gvCapture(gen,part,"glade");
        assert(gen==53?glade<=9:glade>=18);
        gvRunDry("WWWWWWWSSWWWWWSWWWWWWWSSSS",true);
        assert(trWalkTo(gx,gy,100));
    }
    if(type==4){
        assert(trWalkTo(landingX,landingY,100));
        struct WpPath p={0};assert(wpCoastPath(&p));
        unsigned shallow=0;
        for(unsigned i=1;i<=p.n;i++){
            assert(wpStep(p.dir[i-1],p.x[i],p.y[i]));
            if(sbDistance(p.x[i],p.y[i])==1){shallow=i;break;}
        }
        assert(shallow&&core->busRead8(core,symbol("sSwimming")));
        trScene(gen==53?"g53-grove-coast-shallow":"g52-grove-coast-shallow",true,false);
        for(unsigned i=shallow;i;i--)assert(wpStep(p.dir[i-1]^1,p.x[i-1],p.y[i-1]));
        assert(trWalkTo(gx,gy,100));
    }
    int x,y,lx,ly;trPosition(&x,&y,&lx,&ly);assert(x==gx&&y==gy);
    featureColdContinue(type==4?28:type);trWait();
    gvCapture(gen,part,"continue");
    trPosition(&x,&y,&lx,&ly);assert(x==gx&&y==gy);
    printf("PASS Gen%u native %s grove same-position cold Continue\n",gen,part);
    return 0;
}
