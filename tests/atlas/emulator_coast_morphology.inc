/* Native Gen50/51 coastline morphology qualification: ordinary GEO and
 * controller input only. Measure actual land/sea transitions independently
 * of the rendered metatile ID, then walk and swim through the real tiles. */
static bool cmBeachMode;
struct CmScene
{
    unsigned dry,sea,blockedSea,coastal,shallow,deep,edges,turns,span,lines,reversals,phys,sem,art;
};

static unsigned cmAxis(const unsigned forms[117],bool vertical,unsigned *span,
    unsigned *turns,unsigned *reversals)
{
    unsigned lines=vertical?9:13,n=vertical?13:9,count=0;
    int last=-1,min=(int)n,max=-1,previousDirection=0;
    *span=*turns=*reversals=0;
    for(unsigned line=0;line<lines;line++){
        int edge=-1;
        for(unsigned a=1;a<n;a++){
            unsigned f=forms[vertical?line*13+a-1:(a-1)*13+line];
            unsigned g=forms[vertical?line*13+a:a*13+line];
            if((f==ATLAS_DRY&&g==ATLAS_SEA)||(f==ATLAS_SEA&&g==ATLAS_DRY)){
                if(edge>=0){edge=-2;break;}
                edge=a;
            }
        }
        if(edge<0){last=-1;previousDirection=0;continue;}
        count++;
        if(edge<min)min=edge;
        if(edge>max)max=edge;
        if(last>=0&&last!=edge){
            int direction=edge>last?1:-1;
            (*turns)++;
            if(previousDirection&&previousDirection!=direction)(*reversals)++;
            previousDirection=direction;
        }
        last=edge;
    }
    *span=count&&max>=min?max-min:0;
    return count;
}
/* Read-only, native-ready shoreline distance; do not use the candidate
 * beach classifier or its cache. Chebyshev distance is conservative at
 * bends, matching the requirement to retain sand at visible sea edges. */
static unsigned cmBeachDistance(int x,int y)
{
    for(int r=1;r<=8;r++)for(int d=-r;d<r;d++){
        const int xx[]={x+d,x+r,x-d,x-r},yy[]={y-r,y+d,y+r,y-d};
        for(unsigned q=0;q<4;q++){
            unsigned e,s;
            if(!trRing(xx[q],yy[q],&e,&s))continue;
            if((s&3)==ATLAS_SEA)return r;
        }
    }
    return 9; // farther than eight cells: no visible adjacent ocean
}
static void cmBeachReceipt(unsigned gen,unsigned scene,const char *label,int x,int y,int lx,int ly)
{
    unsigned sand=0,green=0,tall=0,trees=0,blocked=0,sea=0,edge=0,nearSand=0,nearGreen=0,nativeGreen=0,sandBorders=0;
    unsigned greenMin=9,sandMax=0,geometry=2166136261u;
    uint32_t map=core->busRead32(core,trMap+8);
    unsigned mat[117],forms[117];
    for(int dy=-4;dy<=4;dy++)for(int dx=-6;dx<=6;dx++){
        unsigned e,s;assert(trRing(x+dx,y+dy,&e,&s));
        assert(e==core->busRead16(core,map+2*((ly+dy)*35+lx+dx)));
        unsigned form=s&3,m=(s>>2)&3,id=e&1023,at=(dy+4)*13+dx+6;
        forms[at]=form;mat[at]=m;
        geometry=trHash(geometry,(s&~12u)|((unsigned)sbWet(x+dx,y+dy)<<16)|(sbDistance(x+dx,y+dy)<<17));
        sea+=form==ATLAS_SEA;
        if(form)continue;
        unsigned dist=cmBeachDistance(x+dx,y+dy);
        sand+=m==1;green+=m==0;tall+=id==0x00d;
        bool tree=(id>=ATLAS_NATURE_TREE_FIRST&&id<ATLAS_NATURE_TREE_FIRST+9)
            ||(id>=ATLAS_ALT_TREE_FIRST&&id<ATLAS_ALT_TREE_FIRST+9);
        trees+=tree;blocked+=!!(e&0xc00);
        nativeGreen+=m==0&&(id==0x00d||tree
            ||(id>=ATLAS_NATURE_GRASS_FIRST&&id<ATLAS_NATURE_GRASS_FIRST+4)
            ||(id>=ATLAS_NATURE_FLOWER_FIRST&&id<ATLAS_NATURE_FLOWER_FIRST+ATLAS_NATURE_FLOWER_COUNT));
        sandBorders+=m==1&&AtlasTiles_IsSandBorder(id);
        if(m==1){if(dist>sandMax)sandMax=dist;nearSand+=dist==1;}
        if(m==0){if(dist<greenMin)greenMin=dist;nearGreen+=dist==1;}
    }
    for(unsigned i=0;i<117;i++)if(!forms[i]){
        if(i%13<12&&!forms[i+1]&&mat[i]!=mat[i+1]&&mat[i]<=1&&mat[i+1]<=1)edge++;
        if(i/13<8&&!forms[i+13]&&mat[i]!=mat[i+13]&&mat[i]<=1&&mat[i+13]<=1)edge++;
    }
    printf("BEACH NATIVE g%u scene%02u %s world=(%d,%d) sand=%u green=%u tall=%u trees=%u blocked=%u sea=%u materialEdges=%u nearSand=%u nearGreen=%u minGreenDistance=%u maxSandDistance=%u nativeGreen=%u sandBorders=%u geometry=%08x\n",gen,scene,label,x,y,sand,green,tall,trees,blocked,sea,edge,nearSand,nearGreen,greenMin,sandMax,nativeGreen,sandBorders,geometry);
    // Frozen ordinary sandy sites only, not arbitrary beach ecology.
    if(scene==1||scene==7){
        assert(sea>=12&&sand>=4&&nearSand>=4);
        assert(!nearGreen);
        unsigned expected=x==11408747&&y==2340755?0xa48129dcu:
            x==11107468&&y==2340757?0x604df993u:
            x==11408745&&y==2340745?0x3fb275c6u:0;
        assert(expected&&geometry==expected);
        if(gen==51)assert(!green);
        else if(scene==1)assert(green>=4&&edge>=2&&greenMin>=2&&nativeGreen>=4&&sandBorders);
        else if(green)assert(greenMin>=2&&nativeGreen);
    }
    // Genuine, naturally reached camera positions a few dry steps inland
    // make the transition visible, without changing the underlying terrain.
    if(scene==8||scene==9){
        assert(sea&&sand&&!nearGreen);
        if(gen==51)assert(!green);
        else assert(green>=(scene==8?20u:30u)&&nativeGreen>=20&&edge>=2&&sandBorders&&greenMin>=2);
    }
}
static struct CmScene cmScene(unsigned gen,unsigned scene,const char *label,bool capture)
{
    trWait();ltWaitPopup();frames(0,3);trWait();
    int x,y,lx,ly;trPosition(&x,&y,&lx,&ly);
    struct CmScene m={0};m.phys=m.sem=m.art=2166136261u;
    unsigned forms[117];uint32_t map=core->busRead32(core,trMap+8);
    for(int dy=-4;dy<=4;dy++)for(int dx=-6;dx<=6;dx++){
        unsigned e,s;assert(trRing(x+dx,y+dy,&e,&s));
        assert(e==core->busRead16(core,map+2*((ly+dy)*35+lx+dx)));
        unsigned at=(dy+4)*13+dx+6,form=s&3;
        forms[at]=form;
        m.dry+=form==ATLAS_DRY;m.sea+=form==ATLAS_SEA;
        if(form==ATLAS_SEA){
            m.blockedSea+=!sbWet(x+dx,y+dy);
            unsigned d=sbDistance(x+dx,y+dy);
            m.coastal+=d==1;m.shallow+=d&&d<3;m.deep+=d>=3;
        }
        m.phys=trHash(m.phys,(e&0x3c00)|((unsigned)sbWet(x+dx,y+dy)<<14)|(sbDistance(x+dx,y+dy)<<16));
        m.sem=trHash(m.sem,s);
        if(!(form==ATLAS_SEA||form==ATLAS_LAKE||form==ATLAS_RIVER))assert(!sbWet(x+dx,y+dy));
        for(unsigned bg=1;bg<=3;bg++){
            unsigned words[4];hyLayers(lx+dx,ly+dy,bg,words);
            for(unsigned q=0;q<4;q++)m.art=trHash(m.art,words[q]);
        }
        if(dx==0&&dy==0)assert(!!core->busRead8(core,symbol("sSwimming"))==!!sbWet(x,y));
    }
    for(unsigned b=0;b<9;b++)for(unsigned a=0;a<13;a++){
        unsigned f=forms[b*13+a];
        if(a+1<13){
            unsigned g=forms[b*13+a+1];m.edges+=(f==ATLAS_SEA&&g==ATLAS_DRY)||(f==ATLAS_DRY&&g==ATLAS_SEA);
        }
        if(b+1<9){
            unsigned g=forms[(b+1)*13+a];m.edges+=(f==ATLAS_SEA&&g==ATLAS_DRY)||(f==ATLAS_DRY&&g==ATLAS_SEA);
        }
    }
    unsigned span[2],turns[2],rev[2],lines[2];
    lines[0]=cmAxis(forms,true,&span[0],&turns[0],&rev[0]);
    lines[1]=cmAxis(forms,false,&span[1],&turns[1],&rev[1]);
    unsigned score[2];
    for(unsigned i=0;i<2;i++)
        score[i]=lines[i]>=5?rev[i]*40+span[i]*3+turns[i]:0;
    unsigned axis=score[1]==score[0]?(lines[1]>lines[0]):(score[1]>score[0]);
    m.lines=lines[axis];m.span=span[axis];m.turns=turns[axis];m.reversals=rev[axis];
    printf("COAST MORPH g%u scene%02u %s world=(%d,%d) dry=%u sea=%u blockedSea=%u coast=%u shallow=%u deep=%u edges=%u lines=%u span=%u turns=%u reversals=%u phys=%08x sem=%08x art=%08x\n",
        gen,scene,label,x,y,m.dry,m.sea,m.blockedSea,m.coastal,m.shallow,m.deep,m.edges,m.lines,m.span,m.turns,m.reversals,m.phys,m.sem,m.art);
    if(capture){
        if(cmBeachMode)cmBeachReceipt(gen,scene,label,x,y,lx,ly);
        char path[128];snprintf(path,sizeof(path),"build/atlas-emulator/g%u-%s-%02u-%s.ppm",gen,cmBeachMode?"beach":"coast-morph",scene,label);shot(path);
    }
    return m;
}
static bool cmCurved(struct CmScene m)
{
    return m.dry>=12&&m.sea>=12&&m.lines>=5&&m.span>=2&&m.turns>=2&&m.edges>=7;
}
static void cmDryRun(const char *route)
{
    int x,y,lx,ly;trPosition(&x,&y,&lx,&ly);
    for(;*route;route++){
        unsigned d=*route=='E'?0:*route=='W'?1:*route=='S'?2:3;
        assert(*route=='E'||*route=='W'||*route=='S'||*route=='N');
        x+=ttDx[d];y+=ttDy[d];unsigned e,sem;
        assert(trRing(x,y,&e,&sem)&&!(sem&3)&&!(e&0xc00));
        assert(wpStep(d,x,y)&&!core->busRead8(core,symbol("sSwimming")));
    }
}
static int coastMorphologyTour(bool beachMode)
{
    unsigned gen=core->busRead16(core,symbol("sAtlasGenerationVersion"));
    cmBeachMode=beachMode;
    assert(beachMode?(gen==51||gen==52):(gen==50||gen==51));
    sbGen=gen;sbSeed=core->busRead32(core,symbol("gAtlasWorldSeed"));
    assert(!core->busRead8(core,symbol("sAtlasHabitatFixtureMode")));trInit();
    layerRoam=symbol("sRoam");layerAttached=symbol("sAttached");layerBreath=symbol("sBreath");
    layerFault=symbol("sLayerFault");layerMap=trMap;layerUpdating=symbol("sWildlifeUpdating");layerCamera=symbol("sAtlasCameraUpdating");
    struct WpPath p={0};bool found=false;
    assert(sbSeed==2928217779u||sbSeed==1571784640u);
    unsigned desired=sbSeed==2928217779u?4:6;
    int targetX=sbSeed==1571784640u?11107468:11408747;
    int targetY=sbSeed==1571784640u?2340757:2340755;
    for(unsigned visit=1;visit<=desired;visit++){
        unsigned began=elapsedFrames;foodGeo(4);unsigned geoFrames=elapsedFrames-began;frames(0,240);trWait();
        printf("NATIVE COAST exact GEO visit%u transition frames=%u\n",visit,geoFrames);
        if(core->busRead8(core,symbol("gAtlasGeoStatus"))!=1)continue;
        cmScene(gen,visit,"natural-landing",false);
        if(visit!=desired)continue;
        int x,y,lx,ly;trPosition(&x,&y,&lx,&ly);
        if(beachMode){
            assert((sbSeed==2928217779u&&x==11408750&&y==2340755)
                ||(sbSeed==1571784640u&&x==11107467&&y==2340755));
            cmScene(gen,8,"natural-beach-landing",true);
        }
        if(sbSeed==2928217779u){
            assert(y==targetY&&x==(gen==50?11408747:11408750));
            while(x>targetX){assert(wpStep(1,x-1,y));x--;}
        }else{
            assert(y==2340755&&x==(gen==50?11107464:11107467));
            while(y<targetY){assert(wpStep(2,x,y+1));y++;}
            while(x<targetX){assert(wpStep(0,x+1,y));x++;}
        }
        struct CmScene landing=cmScene(gen,1,"shared-coast",false);
        if(gen>=51)assert(cmCurved(landing));
        else assert(!landing.span&&!landing.turns);
        if(!landing.dry||!landing.sea||!landing.coastal)continue;
        if(sbSeed==2928217779u && targetX==11408747 && targetY==2340755){
            // Both versions actually reach identical dry comparison tile.
            // Their real shore shape differs, so qualify independent real
            // westward routes to the same physical dive threshold.
            static const unsigned oldDepth[]={0,0,0,0,0,1,2,3};
            static const unsigned newDepth[]={0,0,1,2,2,3};
            const unsigned *depth=gen==50?oldDepth:newDepth;
            p.n=gen==50?7:5;
            for(unsigned i=0;i<=p.n;i++){
                p.x[i]=targetX-i;p.y[i]=targetY;
                if(i<p.n)p.dir[i]=1;
                assert(sbDistance(p.x[i],p.y[i])==depth[i]);
            }
            assert(!sbSolid(p.x[p.n],p.y[p.n]));
        }else if(!wpCoastPath(&p))continue;
        cmScene(gen,1,"curved-land-coast",true);
        printf("NATIVE COAST MORPH visit=%u seed=%u native path",visit,sbSeed);
        for(unsigned j=0;j<=p.n;j++)printf(" (%d,%d)",p.x[j],p.y[j]);
        puts("");found=true;break;
    }
    assert(found);
    bool shallow=false;
    for(unsigned i=1;i<=p.n;i++){
        assert(wpStep(p.dir[i-1],p.x[i],p.y[i]));
        unsigned dep=sbDistance(p.x[i],p.y[i]);
        assert(!!core->busRead8(core,symbol("sSwimming"))==!!dep);
        if(dep==1&&!shallow){
            cmScene(gen,2,"shallow-bank",true);assert(!sbDive(true));shallow=true;
        }
    }
    assert(shallow&&sbDistance(p.x[p.n],p.y[p.n])==3);
    struct CmScene sea=cmScene(gen,3,"depth-three",true);assert(sea.shallow&&sea.deep);
    assert(sbDive(true));{
        char path[128];snprintf(path,sizeof(path),"build/atlas-emulator/g%u-coast-morph-04-underwater.ppm",gen);shot(path);
    }
    unsigned d=p.dir[p.n-1]^1;assert(wpStep(d,p.x[p.n-1],p.y[p.n-1]));
    assert(!core->busRead16(core,layerBreath)&&core->busRead8(core,symbol("sSwimming")));
    assert(!sbDive(true));
    cmScene(gen,5,"automatic-ascent",true);
    assert(wpStep(d^1,p.x[p.n],p.y[p.n]));
    assert(sbDive(true)&&sbDive(false));featureColdContinue(50);trWait();
    assert(core->busRead8(core,symbol("sSwimming"))&&!core->busRead16(core,layerBreath));
    assert(sbDive(true)&&sbDive(false));
    for(unsigned i=p.n;i;i--)assert(wpStep(p.dir[i-1]^1,p.x[i-1],p.y[i-1]));
    int x,y,lx,ly;trPosition(&x,&y,&lx,&ly);
    assert(x==p.x[0]&&y==p.y[0]&&!core->busRead8(core,symbol("sSwimming")));
    cmScene(gen,6,"exact-dry-return",true);
    if(beachMode){
        if(sbSeed==2928217779u){
            cmDryRun("EEEEEE");trPosition(&x,&y,&lx,&ly);
            assert(x==11408753&&y==2340755);
            cmScene(gen,9,"inland-meadow",true);
            cmDryRun("WWWWWW");
        }else{
            cmDryRun("WWW");trPosition(&x,&y,&lx,&ly);
            assert(x==11107465&&y==2340757);
            cmScene(gen,9,"inland-meadow",true);
            cmDryRun("EEE");
        }
        trPosition(&x,&y,&lx,&ly);assert(x==p.x[0]&&y==p.y[0]);
    }
    if(sbSeed==2928217779u&&x==11408747&&y==2340755){
        // The screen-wide nonstraight shore above is a local
        // slanted coastal face. A nearby actual walk produces a
        // stronger same-coordinate bend/reversal witness as well.
        cmDryRun(gen==50?"NNNNNNNNNNWW":"EEENNNNNNNNENNWWWWWW");
        trPosition(&x,&y,&lx,&ly);assert(x==11408745&&y==2340745);
        struct CmScene bend=cmScene(gen,7,"coastal-bend",true);
        assert(bend.dry&&bend.sea);
        if(gen>=51)assert(bend.reversals&&bend.span>=2);
        else assert(!bend.turns);
    }
    printf("PASS Gen%u natural %s, shallow descent refused, actual native dive, automatic ascent, surface save/cold Continue/redive and exact dry return\n",gen,beachMode?"beach-to-inland transition":"coast morphology");
    return 0;
}
