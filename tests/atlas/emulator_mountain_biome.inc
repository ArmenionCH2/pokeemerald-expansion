/* Gen49 native mountain climate/material witness. All travel is through
 * the normal GEO menu and D-pad. The observer never replaces native
 * terrain, vegetation, collision, avatar or camera state. */
struct MbScene {
    unsigned material[4],open[4],raised[4],walls[4],terrainEdges,contacts[4][4];
    unsigned trees,treeCollision,wholeTrees,wallConnected,lowest,highest,minTemp,maxTemp,glyphs,cliffWords;
    unsigned crownCells,crownWords,retainedEdgeWords,borderCrownCells,faceCells,faceCrownCells;
};
static unsigned mbGen;
static void mbShot(unsigned site,const char *phase)
{
    char path[144];
    snprintf(path,sizeof(path),"build/atlas-emulator/g%u-mountain-biome-%u-%s.ppm",mbGen,site,phase);
    shot(path);
}
static uint32_t mbMetatile(unsigned id)
{
    return symbol(id<512?"gAtlasPrimaryMetatiles":"gAtlasNatureMetatiles")+16*(id%512);
}
static bool mbPairNotch(unsigned id,unsigned pair)
{
    uint32_t p=symbol("gAtlasPairNotch")+pair*31;
    for(unsigned i=0;i<31;i++)if(core->busRead8(core,p+i)==id)return true;
    return false;
}
static bool mbHighCrown49(int x,int y,unsigned expected[4],unsigned *replace,unsigned *mixed)
{
    struct MlNeighbor c=mlNeighbor(x,y);
    unsigned id=c.e&1023,mat=(c.s>>2)&3,tier=mlTier(c.s);
    if(!c.ready||c.tag!=1||(c.e&0xfc00)!=0x3000||(c.s&3)||tier<2||tier>3||mat<2)return false;
    unsigned floor=mat==2?431:896;
    bool pure=id-floor<4;
    bool border=mat==2?(AtlasTiles_IsMaterialBorder(id,FALSE)||id-ATLAS_ROCK_SAND_EDGE_FIRST<15||
                       id-ATLAS_ROCK_SNOW_EDGE_FIRST<15||mbPairNotch(id,0)||mbPairNotch(id,1)):
                       (AtlasTiles_IsMaterialBorder(id,TRUE)||id-ATLAS_SNOW_SAND_EDGE_FIRST<15||mbPairNotch(id,2));
    if(!pure&&!border)return false;
    unsigned support=0;
    for(unsigned d=0;d<4;d++){
        struct MlNeighbor n=mlNeighbor(x+ttDx[d],y+ttDy[d]);if(!n.ready)return false;
        int diff=(int)mlHeight(n.s)-(int)mlHeight(c.s);
        support+=n.tag==1&&!(n.s&3)&&mlTier(n.s)>=tier&&mlTier(n.s)<=3&&diff>=-3&&diff<=6;
    }
    if(support<2)return false;
    if(mbGen==48&&!pure)return false;
    uint32_t source=symbol("gMetatiles_General")+16*0x71;
    *replace=*mixed=0;
    for(unsigned q=0;q<4;q++){
        unsigned w=core->busRead16(core,mbMetatile(id)+2*q);
        unsigned base=core->busRead16(core,mbMetatile(floor)+2*q);
        unsigned stock=core->busRead16(core,source+2*q);
        if((stock>>12)==3)stock=(stock&0xfff)|((mat==2?8:9)<<12);
        bool replaceQ=pure||w==base;
        expected[q]=replaceQ?stock:w;
        *replace+=replaceQ;*mixed+=!replaceQ;
    }
    return *replace!=0;
}
static bool mbFace49(int x,int y,unsigned expected[8],unsigned *native,unsigned *floorCrown)
{
    if(!mlExpected48(x,y,expected,native))return false;
    *floorCrown=0;
    if(mbGen<49)return true;
    int dx=0,dy=0;
    switch(*native){
    case 0x70:case 0x78:dx=-1;break;
    case 0x72:case 0x7a:dx=1;break;
    case 0x68:case 0x69:case 0x6a:dy=-1;break;
    default:return true;
    }
    if(mlExpectedCrown48(x+dx,y+dy,expected))*floorCrown=1;
    return true;
}
static struct MbScene mbScene(unsigned site,const char *phase)
{
    trWait();ltWaitPopup();frames(0,3);trWait();
    int x,y,lx,ly;trPosition(&x,&y,&lx,&ly);
    mbShot(site,phase);
    unsigned char cells[117]={0},art[1024]={0};
    uint32_t map=core->busRead32(core,trMap+8);
    struct MbScene v={0};v.lowest=255;v.minTemp=255;
    for(int dy=-4;dy<=4;dy++)for(int dx=-6;dx<=6;dx++){
        unsigned e,s;assert(trRing(x+dx,y+dy,&e,&s));
        assert(e==core->busRead16(core,map+2*((ly+dy)*35+lx+dx)));
        if(s&3)continue;
        unsigned mat=(s>>2)&3,tier=mlTier(s),h=mlHeight(s),id=e&1023;
        v.material[mat]++;v.open[mat]+=mlDry(e,s);v.raised[mat]+=tier>=1&&tier<=3;
        if(h<v.lowest)v.lowest=h;if(h>v.highest)v.highest=h;
        // Macro lapse estimate (terrain climate may include additional
        // physical local elevation/moisture detail). Never use walking
        // surface ordinals as if they were the macro elevation input.
        int macro=(int)sbFloor(x+dx,y+dy);
        int temp=238-abs(y+dy)*200/ATLAS_WORLD_HALF_HEIGHT-(macro>145?(macro-145)*2:0);
        if(temp<0)temp=0;if(temp>255)temp=255;
        if((unsigned)temp<v.minTemp)v.minTemp=temp;if((unsigned)temp>v.maxTemp)v.maxTemp=temp;
        if(mlWall(e,s)){v.walls[mat]++;cells[(dy+4)*13+dx+6]=2;}
        if(ttTree(e)){
            v.trees++;v.treeCollision+=!!(e&0xc00);assert(e&0xc00);
            unsigned base=id>=ATLAS_NATURE_TREE_FIRST?ATLAS_NATURE_TREE_FIRST:ATLAS_ALT_TREE_FIRST;
            if(id==base){
                // Every observed whole tree checks the authoritative
                // nine-part footprint, including ready ring apron.
                for(unsigned t=0;t<9;t++){
                    unsigned te,ts;assert(trRing(x+dx+(int)(t%3),y+dy+(int)(t/3),&te,&ts));
                    assert((te&1023)==base+t&&(te&0xc00)&&!(ts&3));
                }
                v.wholeTrees++;
            }
        }
        if(ttBorder(e)){assert(!(e&0xc00));v.terrainEdges++;}
        for(unsigned d=0;d<4;d+=2){
            unsigned ne,ns;int xx=dx+ttDx[d],yy=dy+ttDy[d];
            if(xx>6||yy>4||!trRing(x+xx,y+yy,&ne,&ns)||(ns&3))continue;
            unsigned nm=(ns>>2)&3;
            if(nm!=mat){v.contacts[mat][nm]++;v.contacts[nm][mat]++;}
        }
        if(!dx&&!dy){assert(mlDry(e,s));assert(!core->busRead8(core,symbol("sSwimming")));}
        unsigned lower[4],middle[4],upper[4];
        hyLayers(lx+dx,ly+dy,3,lower);hyLayers(lx+dx,ly+dy,2,middle);hyLayers(lx+dx,ly+dy,1,upper);
        unsigned expected[8],rep,mixed,native,floorCrown;
        if(mbHighCrown49(x+dx,y+dy,expected,&rep,&mixed)){
            for(unsigned q=0;q<4;q++){
                if(lower[q]!=expected[q])fprintf(stderr,"Biome crown mismatch Gen%u (%d,%d) tile=%u sem=%x q=%u actual=%04x expected=%04x\n",mbGen,x+dx,y+dy,id,s,q,lower[q],expected[q]);
                assert(lower[q]==expected[q]);
            }
            v.crownCells++;v.crownWords+=rep;v.retainedEdgeWords+=mixed;v.borderCrownCells+=!!mixed;
        }
        if(mbFace49(x+dx,y+dy,expected,&native,&floorCrown)){
            for(unsigned q=0;q<4;q++){
                if(lower[q]!=expected[q]||middle[q]!=expected[q+4]||upper[q])
                    fprintf(stderr,"Biome face mismatch Gen%u (%d,%d) role=%x q=%u lower=%04x/%04x mid=%04x/%04x top=%04x\n",mbGen,x+dx,y+dy,native,q,lower[q],expected[q],middle[q],expected[q+4],upper[q]);
                assert(lower[q]==expected[q]&&middle[q]==expected[q+4]&&!upper[q]);
            }
            v.faceCells++;v.faceCrownCells+=floorCrown;
        }
        for(unsigned q=0;q<4;q++){
            unsigned words[]={lower[q],middle[q],upper[q]};
            for(unsigned layer=0;layer<3;layer++){
                unsigned glyph=words[layer]&1023;
                if(glyph>=950&&glyph<=1012){
                    if(mlWall(e,s))v.cliffWords++;
                    if(art[glyph])continue;
                    uint32_t source=symbol("gAtlasNatureTiles")+32*(glyph-512);
                    for(unsigned b=0;b<32;b++)assert(core->busRead8(core,0x06000000+32*glyph+b)==core->busRead8(core,source+b));
                    art[glyph]=1;v.glyphs++;
                }else if(glyph&&!art[glyph]&&mlSourceGlyph(glyph)){
                    art[glyph]=1;v.glyphs++;
                }
            }
        }
    }
    v.wallConnected=upComponent(cells,2);
    printf("NATIVE BIOME g%u site%u %s world=(%d,%d) macro=%u height=%u..%u macro-lapse-estimate=%u..%u mat=%u/%u/%u/%u open=%u/%u/%u/%u raised=%u/%u/%u/%u walls=%u/%u/%u/%u largest=%u grass-rock=%u rock-snow=%u trees=%u solid=%u complete=%u edges=%u stockGlyphs=%u cliffWords=%u\n",
        mbGen,site,phase,x,y,sbFloor(x,y),v.lowest,v.highest,v.minTemp,v.maxTemp,v.material[0],v.material[1],v.material[2],v.material[3],
        v.open[0],v.open[1],v.open[2],v.open[3],v.raised[0],v.raised[1],v.raised[2],v.raised[3],
        v.walls[0],v.walls[1],v.walls[2],v.walls[3],v.wallConnected,v.contacts[0][2],v.contacts[2][3],v.trees,v.treeCollision,v.wholeTrees,v.terrainEdges,v.glyphs,v.cliffWords);
    printf("NATIVE BIOME art g%u site%u crowns=%u replacement-quadrants=%u preserved-mixed-quadrants=%u edge-crowns=%u native-faces=%u continuous-face-floor=%u\n",mbGen,site,v.crownCells,v.crownWords,v.retainedEdgeWords,v.borderCrownCells,v.faceCells,v.faceCrownCells);
    return v;
}
static void mbVisit(unsigned type,unsigned visit,int *x,int *y)
{
    for(unsigned i=0;i<visit;i++){
        foodGeo(type);frames(0,240);trWait();
        assert(core->busRead8(core,symbol("gAtlasGeoStatus"))==1);
        int lx,ly;trPosition(x,y,&lx,&ly);
        uint32_t result=symbol("gAtlasGeoResult");
        assert(core->busRead8(core,result+12)==type);
        assert((int32_t)core->busRead32(core,result)==*x&&(int32_t)core->busRead32(core,result+4)==*y);
        printf("NATIVE GEO biome Gen%u type=%u visit=%u world=(%d,%d) macro=%u\n",mbGen,type,i+1,*x,*y,sbFloor(*x,*y));
    }
}
static bool mbPath(const char *path)
{
    int x,y,lx,ly;trPosition(&x,&y,&lx,&ly);
    for(const char *c=path;*c;c++){
        unsigned d=*c=='E'?0:*c=='W'?1:*c=='S'?2:3;
        int gx=x+ttDx[d],gy=y+ttDy[d];unsigned a,b,s,ns;
        assert(trRing(x,y,&a,&s)&&trRing(gx,gy,&b,&ns)&&mlDry(a,s)&&mlDry(b,ns));
        bool ok=false;
        for(unsigned attempt=0;attempt<3&&!ok;attempt++){
            ok=mlStep(d,gx,gy,false);
            if(!ok){
                int ax,ay;trPosition(&ax,&ay,&lx,&ly);
                if(ax!=x||ay!=y)return false;
                frames(0,90);trWait();
            }
        }
        if(!ok)return false;x=gx;y=gy;
    }
    return true;
}
static bool mbBorderWalk(unsigned site)
{
    int x,y,lx,ly;trPosition(&x,&y,&lx,&ly);
    struct TtWitness w;
    if(!ttReach(TT_BORDER_CROSS,&w))return false;
    struct TtMotion move,back;
    assert(ttStep(w.d,&move));
    mbShot(site,"actual-material-edge-step");
    assert(ttStep(w.d^1,&back));
    int a,b;trPosition(&a,&b,&lx,&ly);assert(a==w.x&&b==w.y);
    assert(trWalkTo(x,y,100));
    printf("PASS Gen%u actual material border crossing %u->%u at (%d,%d), reverse exact, native lift %d..%d\n",
        mbGen,(w.s>>2)&3,(w.t>>2)&3,w.x,w.y,move.minimum,move.maximum);
    return true;
}
static int mountainBiomeVisualTour(void)
{
    mbGen=mlGen=core->busRead16(core,symbol("sAtlasGenerationVersion"));assert(mbGen==48||mbGen==49);
    unsigned seed=core->busRead32(core,symbol("gAtlasWorldSeed"));
    assert(seed==2928217779u||seed==1571784640u||seed==1704718496u);
    assert(!core->busRead8(core,symbol("sAtlasHabitatFixtureMode")));trInit();frames(0,180);
    int x,y;
    if(seed==2928217779u){
        mbVisit(1,1,&x,&y);assert(x==17115124&&y==1063714);
        struct MbScene warm=mbScene(0,"warm-grass-rock");
        assert(warm.wallConnected>=10&&warm.highest>warm.lowest+10&&warm.faceCells&&warm.glyphs);
        if(mbGen==49){
            assert(warm.material[0]&&warm.material[2]&&!warm.material[3]&&warm.contacts[0][2]&&warm.terrainEdges);
            assert(warm.borderCrownCells&&warm.retainedEdgeWords&&warm.faceCrownCells);
            assert(mbBorderWalk(0));
        }else assert(warm.material[2]==117&&!warm.material[0]);
        assert(mlClimb(0));assert(mlContact(0));
        mbVisit(7,2,&x,&y);assert(x==15027893&&y==1914904);
        struct MbScene snow=mbScene(1,"cold-mountain-rock-snow");
        assert(snow.wallConnected>=2&&snow.highest>220&&snow.faceCells&&snow.glyphs);
        if(mbGen==49){
            assert(snow.material[2]&&snow.material[3]&&snow.contacts[2][3]&&snow.terrainEdges);
            assert(snow.raised[3]&&snow.crownCells);
            assert(mbBorderWalk(1));
        }
        assert(mlContact(1));
        // Same exact lower boundary vantage in both generations, chosen
        // from authoritative current and historical natural terrain.
        assert(mbPath("WWS"));
        int lx,ly;trPosition(&x,&y,&lx,&ly);assert(x==15027891&&y==1914905);
        struct MbScene boundary=mbScene(4,"same-location-rock-snow-edge");
        assert(boundary.wallConnected>=2&&boundary.raised[2]&&boundary.crownCells);
        if(mbGen==49)assert(boundary.raised[3]&&boundary.contacts[2][3]&&boundary.terrainEdges);
        assert(mbPath("NEE"));
        trPosition(&x,&y,&lx,&ly);assert(x==15027893&&y==1914904);
        featureColdContinue(7);trWait();mbShot(1,"cold-continue");
        assert(mlClimbs&&mlContacts==2);
        printf("PASS native Gen%u mountain biome warm/cold actual terrain, reciprocal climb and two cliff contacts, cold Continue\n",mbGen);
    }else if(seed==1571784640u){
        mbVisit(1,1,&x,&y);assert(x==40074752&&y==638119);
        assert(mbPath("EEEE" "SS" "EEEEEEEEEE" "EEEEEEEEEE" "SSSSSSSSS"));
        int lx,ly;trPosition(&x,&y,&lx,&ly);assert(x==40074776&&y==638130);
        struct MbScene forest=mbScene(2,"forest-mountain");
        assert(forest.wallConnected>=2&&forest.faceCells&&forest.highest>forest.lowest);
        if(mbGen==49){
            assert(forest.material[0]&&forest.raised[0]&&forest.wholeTrees&&forest.treeCollision>=9);
            assert(ttSolid(mbGen,TT_TREE_CONTACT));mbShot(2,"solid-whole-tree-contact");
        }
        assert(mlContact(2));
        printf("PASS native Gen%u genuinely raised forest/mountain path and actual cliff collision\n",mbGen);
    }else{
        mbVisit(1,2,&x,&y);assert(x==35482832&&y==212524);
        struct MbScene summit=mbScene(3,"snowy-summit");
        assert(summit.wallConnected>=2&&summit.highest>220&&summit.faceCells&&summit.glyphs);
        if(mbGen==49)assert(summit.material[3]==117&&summit.raised[3]==117&&summit.crownCells);
        assert(mlContact(3));assert(mlClimb(3));
        printf("PASS native Gen%u true high mountain snow summit: reciprocal signed grade and blocked rock face\n",mbGen);
    }
    return 0;
}
