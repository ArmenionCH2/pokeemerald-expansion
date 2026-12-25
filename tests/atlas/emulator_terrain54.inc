/* Native final terrain polish: real stock GEO menu selections, D-pad and
 * camera observations only. Same fixed RTC and exact world coordinates for
 * current/historical comparisons. The observer never writes terrain state. */
static unsigned tfGen;
static void tfShot(const char *part,const char *label,bool wet)
{
    ltWaitPopup();
    char tag[100];snprintf(tag,sizeof tag,"g%u-final-%s-%s",tfGen,part,label);
    struct TrScene scene=trScene(tag,wet,false);
    printf("FINAL TERRAIN g%u %s %s tree=%u cliffs=%u water=%u shrubPairs=%u\n",
           tfGen,part,label,scene.tree,scene.cliffs,scene.water,scene.shrubPairs);
}
static void tfInit(void)
{
    tfGen=core->busRead16(core,symbol("sAtlasGenerationVersion"));
    assert(tfGen==53||tfGen==54);
    assert(!core->busRead8(core,symbol("sAtlasHabitatFixtureMode")));trInit();
    sbGen=tfGen;sbSeed=core->busRead32(core,symbol("gAtlasWorldSeed"));
    layerRoam=symbol("sRoam");layerAttached=symbol("sAttached");layerBreath=symbol("sBreath");
    layerFault=symbol("sLayerFault");layerMap=trMap;layerUpdating=symbol("sWildlifeUpdating");layerCamera=symbol("sAtlasCameraUpdating");
    mbGen=mlGen=tfGen;
}
static void tfGo(unsigned type,unsigned visit,int x,int y)
{
    for(unsigned i=1;i<=visit;i++){
        bool good=gvGeo(type);
        int a,b,lx,ly;trPosition(&a,&b,&lx,&ly);
        printf("FINAL GEO g%u type=%u visit=%u success=%u world=(%d,%d)\n",tfGen,type,i,good,a,b);
        if(i==visit)assert(good);
    }
    const char *route=getenv("ATLAS_TERRAIN54_WALK");
    if(route){
        assert(strlen(route)<=128);
        gvRunDry(route,false);
        int a,b,lx,ly;trPosition(&a,&b,&lx,&ly);assert(a==x&&b==y&&gvDry(a,b));
    }else assert(trWalkTo(x,y,100)&&gvDry(x,y));
}
static void tfWords(int x,int y,unsigned bg,unsigned out[4])
{
    int a,b,lx,ly;
    trPosition(&a,&b,&lx,&ly);
    assert(abs(a-x)<=6&&abs(b-y)<=4);
    hyLayers(lx+x-a,ly+y-b,bg,out);
}
static void tfCoast(void)
{
    assert(sbSeed==1571784640u);
    const int x=32714660,y=1915160,tx=x+3,ty=y;
    tfGo(4,5,x,y);
    tfShot("shore","shared",false);
    unsigned e,s;assert(trRing(tx,ty,&e,&s));
    assert((e&1023)==0x2ff&&(s&3)==ATLAS_SEA);
    unsigned mid[4];tfWords(tx,ty,2,mid);
    unsigned seen=0,native=0;
    for(unsigned q=0;q<4;q++){
        unsigned w=core->busRead16(core,symbol("gMetatiles_General")+0x146*16+8+q*2);
        seen+=!!mid[q];native+=mid[q]==w&&!!w;
        static const unsigned historical[4]={0x72f2,0x72f7,0x72fc,0};
        if(tfGen==54)assert(mid[q]==w);
        else assert(mid[q]==historical[q]);
    }
    printf("FINAL SHORE g%u world=(%d,%d) entry=%04x sem=%04x BG2=%04x %04x %04x %04x native=%u/3\n",
           tfGen,tx,ty,e,s,mid[0],mid[1],mid[2],mid[3],native);
    assert(seen==3&&(tfGen==54?native==3:native<3));
    // Stock landing and surveyed two dry steps, then the actual edited
    // shore tile; prove the bank is still normal shallow swimming.
    assert(gvDry(x+1,y)&&gvDry(x+2,y));
    assert(wpStep(0,x+1,y)&&wpStep(0,x+2,y));
    tfShot("shore","contact",false);
    assert(sbDistance(tx,ty)==1&&wpStep(0,tx,ty));
    assert(core->busRead8(core,symbol("sSwimming")));
    tfShot("shore","shallow",true);
    assert(wpStep(1,x+2,y)&&wpStep(1,x+1,y)&&wpStep(1,x,y));
    int a,b,lx,ly;trPosition(&a,&b,&lx,&ly);
    assert(a==x&&b==y&&!core->busRead8(core,symbol("sSwimming")));
    featureColdContinue(28);
    tfShot("shore","continue",false);
}
/* Site format: stock GEO type, visit, exact camera x/y and known target
 * x/y (aligned 8x8 owner for woods; exact changed cell in other parts). */
static void tfSite(unsigned *type,unsigned *visit,int *x,int *y,int *tx,int *ty)
{
    const char *site=getenv("ATLAS_TERRAIN54_SITE");char rest;
    assert(site&&sscanf(site,"%u,%u,%d,%d,%d,%d%c",type,visit,x,y,tx,ty,&rest)==6);
    assert(*type<56&&*visit>=1&&*visit<=16);
}
static bool tfWholeCrown(int x,int y)
{
    unsigned e,s;
    if(!trRing(x,y,&e,&s))return false;
    unsigned id=e&1023;
    if(id!=ATLAS_NATURE_TREE_FIRST&&id!=ATLAS_ALT_TREE_FIRST)return false;
    for(unsigned i=0;i<9;i++){
        assert(trRing(x+(int)(i%3),y+(int)(i/3),&e,&s));
        assert((e&1023)==id+i&&(e&0xc00)&&!(s&3));
    }
    return true;
}
static void tfWoods(void)
{
    unsigned type,visit;int x,y,bx,by;
    tfSite(&type,&visit,&x,&y,&bx,&by);
    assert(!(bx&7)&&!(by&7));
    tfGo(type,visit,x,y);tfShot("woods","shared",false);
    if(tfGen==54){
        unsigned mask=0;
        for(unsigned i=0;i<4;i++)
            if(tfWholeCrown(bx+1+3*(i&1),by+1+3*(i>>1)))mask|=1u<<i;
        assert((mask&3)==3||(mask&5)==5||(mask&10)==10||(mask&12)==12);
        printf("PASS Gen54 actual adjacent complete native crowns block=%d,%d mask=%x\n",bx,by,mask);
        for(unsigned i=0;i<8;i++){
            assert(gvDry(bx+i,by)&&gvDry(bx+i,by+7));
            assert(gvDry(bx,by+i)&&gvDry(bx+7,by+i));
        }
        int hx=0,hy=0,dir=-1;
        // The perimeter lane must be a real reachable native path.
        for(int i=1;i<=6&&dir<0;i++){
            int sx[4]={bx,bx+7,bx+i,bx+i},sy[4]={by+i,by+i,by,by+7};
            for(unsigned d=0;d<4;d++){
                unsigned e,t;
                if(trRing(sx[d]+ttDx[d],sy[d]+ttDy[d],&e,&t)&&ttTree(e)&&(e&0xc00)){
                    hx=sx[d];hy=sy[d];dir=d;break;
                }
            }
        }
        assert(dir>=0&&trWalkTo(hx,hy,100));
        frames(ttKeys[dir],32);frames(0,32);trWait();
        int a,b,lx,ly;trPosition(&a,&b,&lx,&ly);assert(a==hx&&b==hy);
        tfShot("woods","held-block",false);
        assert(trWalkTo(bx,by,100));
        gvRunDry("EEEEEEESSSSSSSWWWWWWWNNNNNNN",false);
        trPosition(&a,&b,&lx,&ly);assert(a==bx&&b==by);
        printf("PASS native 28-step dry perimeter around grouped crowns, held tree collision\n");
        assert(trWalkTo(x,y,100));
    }
    featureColdContinue(type);tfShot("woods","continue",false);
}
static void tfMountain(void)
{
    unsigned type,visit,q,oldWord,newWord;int x,y,tx,ty;
    tfSite(&type,&visit,&x,&y,&tx,&ty);
    const char *change=getenv("ATLAS_TERRAIN54_WORD");char rest;
    assert(change&&sscanf(change,"%u,%x,%x%c",&q,&oldWord,&newWord,&rest)==3&&q<4);
    const char *prefix=getenv("ATLAS_TERRAIN54_PREFIX");
    if(prefix){
        unsigned p,n;assert(sscanf(prefix,"%u,%u%c",&p,&n,&rest)==2&&p<56&&n<=16);
        for(unsigned i=0;i<n;i++)assert(gvGeo(p));
    }
    tfGo(type,visit,x,y);tfShot("mountain","shared",false);
    unsigned e,s,lower[4],upper[4],expected[8],native,crown;
    assert(trRing(tx,ty,&e,&s)&&mlWall(e,s));
    assert(mbFace49(tx,ty,expected,&native,&crown)&&(native==0x68||native==0x6a));
    tfWords(tx,ty,3,lower);tfWords(tx,ty,2,upper);
    for(unsigned i=0;i<4;i++)assert(upper[i]==expected[i+4]);
    printf("FINAL MOUNTAIN g%u world=(%d,%d) native=%03x entry=%04x sem=%04x BG3=%04x %04x %04x %04x quarter=%u historical=%04x new=%04x\n",
        tfGen,tx,ty,native,e,s,lower[0],lower[1],lower[2],lower[3],q,oldWord,newWord);
    unsigned ne,ns,ee,es,ce,cs;
    int d=native==0x68?-1:1;
    assert(trRing(tx,ty-1,&ne,&ns)&&trRing(tx+d,ty,&ee,&es)&&trRing(tx+d,ty-1,&ce,&cs));
    printf("MOUNTAIN READY N entry=%04x sem=%04x side entry=%04x sem=%04x diagonal entry=%04x sem=%04x and old expected q%u=%04x\n",ne,ns,ee,es,ce,cs,q,expected[q]);
    unsigned sideBG[4],sideExpected[4]={0};
    tfWords(tx+d,ty,3,sideBG);
    bool sideCrown=mlExpectedCrown48(tx+d,ty,sideExpected);
    printf("MOUNTAIN SIDE actual BG3=%04x %04x %04x %04x independently qualified crown=%u q%u=%04x tag=%u\n",
       sideBG[0],sideBG[1],sideBG[2],sideBG[3],sideCrown,q,sideExpected[q],gvAccent(tx+d,ty));
    assert(lower[q]==(tfGen==54?newWord:oldWord));
    // This particular corner's lower outside face is separated from the
    // reachable camera by a ridge. Read its actual blocking entry and
    // separately prove real held input against the accessible cliff.
    assert(mlContact(54));tfShot("mountain","held-block",false);
    int a,b,lx,ly;trPosition(&a,&b,&lx,&ly);assert(a==x&&b==y);
    featureColdContinue(type==1?7:type);tfShot("mountain","continue",false);
}
static void tfCoverWitness(int tx,int ty,unsigned oldId,unsigned newId)
{
    unsigned e,s;assert(trRing(tx,ty,&e,&s)&&gvDry(tx,ty));
    assert((e&1023)==(tfGen==54?newId:oldId)&&oldId!=newId);
    assert(oldId==0x00d||newId==0x00d||
           oldId==ATLAS_UNDERGROWTH_FIRST||oldId==ATLAS_UNDERGROWTH_FIRST+1||
           newId==ATLAS_UNDERGROWTH_FIRST||newId==ATLAS_UNDERGROWTH_FIRST+1);
    printf("PASS Gen%u actual walkable climate cover at (%d,%d) id=%03x old=%03x new=%03x sem=%04x\n",tfGen,tx,ty,e&1023,oldId,newId,s);
    assert(trWalkTo(tx,ty,100));
    unsigned words[4],nonzero=0;
    for(unsigned bg=1;bg<=3;bg++){
        tfWords(tx,ty,bg,words);
        printf("GEN54 COVER layer%u %04x %04x %04x %04x\n",bg,words[0],words[1],words[2],words[3]);
        for(unsigned q=0;q<4;q++)nonzero+=!!(words[q]&1023);
    }
    assert(nonzero>=4);
}
static void tfTransition(void)
{
    unsigned type,visit;int x,y,tx,ty;
    tfSite(&type,&visit,&x,&y,&tx,&ty);tfGo(type,visit,x,y);
    tfShot("transition","shared",false);
    unsigned tall=0,grass=0,partial=0,shrubs=0;
    for(int dy=-4;dy<=4;dy++)for(int dx=-6;dx<=6;dx++){
        unsigned e,s;assert(trRing(x+dx,y+dy,&e,&s));
        unsigned id=e&1023;
        if(id==0x00d){assert(!(s&3)&&!(e&0xc00));tall++;}
        if(id==ATLAS_UNDERGROWTH_FIRST||id==ATLAS_UNDERGROWTH_FIRST+1){
            assert(!(s&3)&&!(e&0xc00));shrubs++;
        }
        grass+=id>=ATLAS_NATURE_GRASS_FIRST&&id<ATLAS_NATURE_GRASS_FIRST+4;
        partial+=ttTree(e);
    }
    printf("FINAL TRANSITION g%u world=(%d,%d) nativeTall=%u grass=%u shrubs=%u crownParts=%u\n",tfGen,x,y,tall,grass,shrubs,partial);
    unsigned oldId,newId;char rest;
    const char *change=getenv("ATLAS_TERRAIN54_WORD");
    assert(change&&sscanf(change,"%x,%x%c",&oldId,&newId,&rest)==2);
    tfCoverWitness(tx,ty,oldId,newId);tfShot("transition","step",false);
    const char *second=getenv("ATLAS_TERRAIN54_SECOND");
    if(second){
        assert(sscanf(second,"%d,%d,%x,%x%c",&tx,&ty,&oldId,&newId,&rest)==4);
        tfCoverWitness(tx,ty,oldId,newId);tfShot("transition","second-step",false);
    }
    assert(trWalkTo(x,y,100));
    featureColdContinue(type);tfShot("transition","continue",false);
}
static int terrain54VisualTour(void)
{
    tfInit();
    const char *part=getenv("ATLAS_TERRAIN54_PART");
    assert(part);
    if(!strcmp(part,"shore"))tfCoast();
    else if(!strcmp(part,"woods"))tfWoods();
    else if(!strcmp(part,"mountain"))tfMountain();
    else if(!strcmp(part,"transition"))tfTransition();
    else assert(!"Unknown final terrain native part");
    printf("PASS Gen%u final terrain %s actual native visual and movement/save witness\n",tfGen,part);
    return 0;
}
