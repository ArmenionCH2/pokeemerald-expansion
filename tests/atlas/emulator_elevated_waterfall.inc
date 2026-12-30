#include "../../include/atlas_lily.h"
/* Current generation: an actual outlet on a raised landform, not a
 * historical compact waterfall photographed alone. All movement, GEO,
 * save and Continue use the native controls. Never writes game RAM. */
static void ewWaterArt(int lx,int ly,unsigned e)
{
    const unsigned blue[]={0x170,0x190,0x192,0x188,0x189,0x18a,0x198,0x19a};
    if(wfMatchNative(lx,ly,blue,core->busRead16(core,symbol("sAtlasGenerationVersion"))>=44?8:3)!=0xffff)return;
    // At a bend the native water plane is composited UNDER the real
    // Atlas bank, not a straight stock square painted over the shore.
    unsigned b[4],m[4],t[4];hyLayers(lx,ly,3,b);hyLayers(lx,ly,2,m);hyLayers(lx,ly,1,t);
    unsigned id=e&1023;
    assert(id>=512);
    uint32_t src=symbol("gMetatiles_General")+16*0x170;
    uint32_t bank=symbol("gAtlasNatureMetatiles")+16*(id-512);
    for(unsigned q=0;q<4;q++){
        if(b[q]!=core->busRead16(core,src+2*q)||t[q]){
            fprintf(stderr,"Native water plane mismatch local=(%d,%d) world=(%d,%d) id=%u q=%u word=%04x expected=%04x top=%04x\n",lx,ly,huntX(lx),huntY(ly),id,q,b[q],core->busRead16(core,src+2*q),t[q]);
            for(int dy=-1;dy<=1;dy++){
                for(int dx=-1;dx<=1;dx++){
                    unsigned e,s;bool ready=wfRead(huntX(lx+dx),huntY(ly+dy),&e,&s);
                    if(ready)fprintf(stderr," %04x:%04x",e,s);else fprintf(stderr," unready");
                }
                fputc('\n',stderr);
            }
        }
        assert(b[q]==core->busRead16(core,src+2*q)&&!t[q]);
        if(id!=ATLAS_LILY_WATER)assert(m[q]==core->busRead16(core,bank+8+2*q));
    }
}
static void ewArt(const struct WfScene *w)
{
    int x,y,lx,ly;trPosition(&x,&y,&lx,&ly);wfPixelsVisible(w);
    for(int row=-1;row<=w->rows+1;row++)
    for(int lane=0;lane<w->width;lane++){
        int wx=w->left+lane,wy=w->y+row,ax=lx+huntDelta(wx,x),ay=ly+wy-y;
        assert(ggVisibleCell(ax,ay));unsigned e,s;assert(wfRead(wx,wy,&e,&s));
        if(row<0||row>w->rows){
            if(wfWater(e,s))ewWaterArt(ax,ay,e);
            continue;
        }
        // The toe may widen into the lower pool. Only an actually dry
        // neighbor gets a stock left/right shore, even for an outside lane.
        unsigned id=0xb9;
        if(!row)id=!lane?0xbb:lane==w->width-1?0xbc:0xb3;
        else if(row==w->rows){
            unsigned west,east;
            assert(wfRead(wx-1,wy,&e,&west)&&wfRead(wx+1,wy,&e,&east));
            id=!(west&3)?0x02c:!(east&3)?0x03c:0x034;
        }
        wfNativeMeta(ax,ay,&id,1);
    }
    for(int side=0;side<2;side++)for(int row=0;row<w->rows;row++){
        unsigned ids[2]={row==0?0x07c:row==w->rows-1?0x091:0x0a9,side?0x089:0x074};
        int ax=lx+huntDelta(w->left+(side?w->width:-1),x),ay=ly+w->y+row-y;
        wfNativeMeta(ax,ay,ids,row==w->rows-1?2:1);
    }
}
/* Actual native face words across each connected D8 arm. The Gen43
 * regression counted only its immediate water edge, allowing a second
 * gray-block fallback tier behind that pretty edge. Observe the entire
 * visible contiguous curtain arm, including composed rock/snow floors.
 * Never include a distant, disconnected cliff or a passable bench. */
static void ewArmArt(const struct WfScene *w,unsigned generation)
{
    struct GgGrid g;ggLoad(&g);unsigned seen=0,native=0,outer=0;
    static const unsigned ids[]={0x070,0x072,0x073,0x075,0x078,0x07a,
        0x079,0x07b,0x07d,0x07c,0x091,0x0a9,0x074,0x089,0x088,0x08a,0x090,0x092};
    for(int side=0;side<2;side++)
    for(int row=0;row<w->rows;row++)
    for(int d=1;d<=7;d++){
        int x=w->left+(side?w->width-1+d:-d),y=w->y+row;
        int i=ggWorldIndex(&g,x,y);
        if(!ggGorgeWall(&g,i))break;
        int lx=i%GG_W,ly=i/GG_W;
        if(!ggVisibleCell(lx,ly))continue;
        seen++;outer+=d>1;
        bool match=wfMatchNative(lx,ly,ids,sizeof(ids)/sizeof(*ids))!=0xffff;
        for(unsigned d=0;d<4&&!match;d++){
            int low=ggIndex(lx+ttDx[d],ly+ttDy[d]);
            if(!ggDry(&g,low))continue;
            unsigned mat=(g.cells[low].s>>2)&3;
            if(mat<2)continue;
            for(unsigned axis=0;axis<2&&!match;axis++)
            for(unsigned hand=0;hand<2&&!match;hand++)
                match=ggNativeReturn(lx,ly,hand,mat,axis);
        }
        if(match)native++;
        else printf("NATIVE cliff arm fallback: side=%d row=%d distance=%d\n",side,row,d);
    }
    printf("NATIVE full connected curtain-arm artwork: native=%u/%u outer=%u\n",native,seen,outer);
    assert(seen==(unsigned)w->rows*2+outer);
    if(generation>=44){assert(outer>0);assert(native==seen);}
}
static bool ewLandscape(const struct WfScene *w)
{
    struct GgGrid g;ggLoad(&g);
    int center=w->left+w->width/2;
    int feeder=ggWorldIndex(&g,center,w->y-1),receiver=ggWorldIndex(&g,center,w->y+w->rows+1);
    if(!ggWet(&g,feeder)||!ggWet(&g,receiver))return false;
    unsigned upperRiver=ggRiverSpan(&g,feeder,0),lowerRiver=ggRiverSpan(&g,receiver,0);
    printf("NATIVE ordinary connected river spans before/after the drop: %u/%u rows\n",upperRiver,lowerRiver);
    if(upperRiver<3||lowerRiver<3)return false;
    // Both native collision walls must connect beyond the one-cell
    // decorative strip. Each must touch genuine higher dry terrain.
    for(int side=0;side<2;side++){
        int ax=w->left+(side?w->width:-1),i=ggWorldIndex(&g,ax,w->y);
        int downstream=ggWorldIndex(&g,ax,w->y+w->rows-1);
        if(!ggGorgeWall(&g,i)||!ggGorgeWall(&g,downstream)
            ||ggHeight(&g,i)<ggHeight(&g,downstream)+2)return false;
        unsigned count,span;ggComponent(&g,i,1,&count,&span);
        unsigned mass=0;
        for(int dy=-6;dy<=1;dy++)for(int dx=0;dx<=7;dx++){
            int t=ggWorldIndex(&g,ax+(side?dx:-dx),w->y+dy);
            if(!ggDry(&g,t)||ggHeight(&g,t)<w->high||ggHeight(&g,t)<w->low+4)continue;
            unsigned n=ggUpperMass(&g,t,w->high);
            if(n>mass)mass=n;
        }
        printf("NATIVE elevated %s: connected solid walls=%u width=%u, rock crest/foot heights=%u/%u, upper ground=%u tiles\n",
            side?"east":"west",count,span,ggHeight(&g,i),ggHeight(&g,downstream),mass);
        if(count<=(unsigned)w->rows||span<2||mass<9)return false;
    }
    return true;
}
/* Visual topography evidence: native ready/collision cells, not generator
 * requests. Record row-wise water width and the first physical cliff offset
 * after the near shore; this distinguishes a curving landform from a fixed
 * rectangular bank even if both have a valid falling curtain.
 * The row can contain a ford or a bend; do not mistake absent/streaming cells
 * for a dry bench. The original shape, paths and art checks remain strict. */
static void ewSections(const struct WfScene *w)
{
    struct GgGrid g;ggLoad(&g);
    for(int row=-5;row<=w->rows+7;row++){
        int center=w->left+w->width/2,y=w->y+row;
        int west=center,east=center,near=999;
        for(int dx=-9;dx<=9;dx++){
            int i=ggWorldIndex(&g,center+dx,y);
            if(i<0||!g.cells[i].ready||!trWater(g.cells[i].e)
                ||(g.cells[i].s&3)!=2)continue;
            if(abs(dx)<near){near=abs(dx);west=east=center+dx;}
        }
        if(near==999){printf("NATIVE profile %+d: no ready contiguous river\n",row);continue;}
        for(int side=0;side<2;side++){
            int sign=side?1:-1,*edge=side?&east:&west;
            for(int n=0;n<18;n++){
                int i=ggWorldIndex(&g,*edge+sign,y);
                if(i<0||!g.cells[i].ready||!trWater(g.cells[i].e)
                    ||(g.cells[i].s&3)!=2)break;
                *edge+=sign;
            }
        }
        int cliffOffset[2]={-1,-1},walls[2]={0,0};
        for(int side=0;side<2;side++){
            int sign=side?1:-1,edge=side?east:west;
            for(int d=1;d<=12;d++){
                int i=ggWorldIndex(&g,edge+d*sign,y);
                if(i<0||!g.cells[i].ready)break;
                if(ggGorgeWall(&g,i)){
                    if(cliffOffset[side]<0)cliffOffset[side]=d;
                    walls[side]++;
                }
            }
        }
        printf("NATIVE profile %+d: river=[%+d,%+d] width=%d cliff-offsets=%d/%d D8=%d/%d\n",
            row,west-center,east-center,east-west+1,cliffOffset[0],cliffOffset[1],walls[0],walls[1]);
    }
}
static bool ewContact(const struct WfScene *w,int side)
{
    int cx=w->left+(side?w->width:-1);
    for(int row=w->rows-1;row>=0;row--){
        unsigned e,s;
        int wx=cx,wy=w->y+row;
        for(unsigned d=0;d<4;d++){
            int bx=wx-ttDx[d],by=wy-ttDy[d];unsigned first;
            if(!wfRead(bx,by,&e,&s)||(s&3)||(e&0xc00)||!wfRouteKey(bx,by,&first))continue;
            if(wfRoute(bx,by)&&ggHeldWall(bx,by,d)){
                wfShot(side?"05-east-wall":"04-west-wall");return true;
            }
        }
    }
    return false;
}
static bool ewSwim(const struct WfScene *w)
{
    int y=w->y+w->rows;
    for(int k=0;k<w->width;k++){
        int x=w->left+(k+w->width/2)%w->width;
        unsigned e,s;
        if(!wfRead(x,y+1,&e,&s)||!wfWater(e,s)||wfCode(s))continue;
        if(!wfRoute(x,y+1)||!core->busRead8(core,symbol("sSwimming")))continue;
        if(!hyStep(3,x,y)||!core->busRead8(core,symbol("sSwimming")))continue;
        assert(wfBlocked(x,y,3,true));wfShot("06-lower-pool");
        assert(hyStep(2,x,y+1)&&core->busRead8(core,symbol("sSwimming")));
        return true;
    }
    return false;
}
/* Read visible pool art from native tilemap words. Water wider than the
 * falling curtain needs the same blue native plane, including its true
 * bends and the blended final row. Do not accept ordinary pale water
 * merely because movement considers it swimmable. */
static unsigned ewBasinArt(const struct WfScene *w)
{
    struct GgGrid g;ggLoad(&g);
    unsigned seen=0,outer=0,tailCount=0;
    for(int i=0;i<GG_N;i++){
        unsigned e=g.cells[i].e,s=g.cells[i].s;
        if(!g.cells[i].ready||(s&3)!=2||(s&0xf0)!=0x80)continue;
        int lx=i%GG_W,ly=i/GG_W;
        if(!ggVisibleCell(lx,ly))continue;
        int wx=huntX(lx),wy=huntY(ly),south=ggIndex(lx,ly+1);
        bool tail=ggWet(&g,south)&&!(g.cells[south].s&0xf0);
        if(tail){
            unsigned lower[4],middle[4],top[4];hyLayers(lx,ly,3,lower);hyLayers(lx,ly,2,middle);hyLayers(lx,ly,1,top);
            unsigned first=core->busRead16(core,symbol("gAtlasSurfaceDepthFirst"));
            assert((lower[0]&1023)==454 && (lower[1]&1023)==455);
            assert(lower[2]==(first|0x4800) && lower[3]==(first|0x4c00));
            unsigned id=e&1023;
            assert(id>=512);
            uint32_t bank=symbol("gAtlasNatureMetatiles")+16*(id-512);
            for(unsigned q=0;q<4;q++){
                assert(!top[q]);
                if(id!=ATLAS_LILY_WATER)assert(middle[q]==core->busRead16(core,bank+8+2*q));
            }
            tailCount++;
        }else ewWaterArt(lx,ly,e);
        seen++;outer+=wx<w->left||wx>=w->left+w->width;
        assert(wy>w->y+w->rows);
    }
    printf("NATIVE receiving basin artwork: %u visible native-blue cells, %u outside curtain, %u blended tail cells\n",seen,outer,tailCount);
    assert(seen>=(unsigned)w->width+2&&outer>0);
    return tailCount;
}
/* The final pool-to-river contact is visited by ordinary gameplay,
 * not approximated by a fixture or by moving the camera. Prove the
 * real feathered water joins its physically contiguous lower river. */
static bool ewBasinTail(const struct WfScene *w)
{
    int y=w->y+w->rows+10,center=w->left+w->width/2;
    for(int k=0;k<=12;k++){
        int x=center+(k%2?-(k+1)/2:k/2);
        unsigned e,s,nextE,nextS;
        if(!wfRead(x,y,&e,&s)||!wfRead(x,y+1,&nextE,&nextS)
            ||!wfWater(e,s)||(s&0xf0)!=0x80||!wfWater(nextE,nextS)||(nextS&0xf0))continue;
        if(!wfRoute(x,y)||!core->busRead8(core,symbol("sSwimming")))continue;
        frames(0,16);trWait();
        assert(ewBasinArt(w)>0);
        wfShot("09-basin-outflow");
        printf("NATIVE physical receiving basin taper joins ordinary river at %d,%d\n",x,y+1);
        return true;
    }
    return false;
}
/* Generation44 receiving basin is real water, not a decorative stamp:
 * require a broad contiguous marked row and swim with the native controller
 * across both center and an outer lane of the expanded bed. A real pool
 * must have at least two cells beyond the unchanged falling curtain. */
static bool ewBasin(const struct WfScene *w)
{
    int center=w->left+w->width/2,base=w->y+w->rows;
    int bx=0,by=0,left=0,right=0,best=0;
    for(int row=1;row<=10;row++){
        int y=base+row,start=0,len=0;
        for(int x=center-12;x<=center+13;x++){
            unsigned e,s;
            if(wfRead(x,y,&e,&s)&&wfWater(e,s)
                &&(s&0xf0)==0x80){
                if(!len)start=x;
                len++;
            }else{
                if(len>best){best=len;left=start;right=start+len-1;by=y;}
                len=0;
            }
        }
    }
    printf("NATIVE receiving basin: widest continuously marked physical row=%d at y=%d\n",best,by);
    if(best<w->width+2)return false;
    // Opposite off-curtain lane: try either reachable wing, not an
    // invented coordinate. The controller must actually enter the pool
    // and not walk on a ford masquerading as water.
    int mid=left+best/2;
    if(!wfRoute(mid,by)||!core->busRead8(core,symbol("sSwimming")))return false;
    wfShot("08-expanded-basin");ewBasinArt(w);
    for(int side=0;side<2;side++){
        bx=side?right:left;
        if(bx>=w->left&&bx<w->left+w->width)continue;
        if(wfRoute(bx,by)&&core->busRead8(core,symbol("sSwimming"))){
            printf("NATIVE swam center and extended receiving-pool edge: %d,%d -> %d,%d\n",mid,by,bx,by);
            return ewBasinTail(w);
        }
    }
    return false;
}
// Walk along the originating bank to the side passage. Reacquire the
// local physical river edge at each waypoint instead of assuming a
// rectangular river or using private generator descriptor addresses.
static bool ewFollowShelf(const struct WfScene *w,int side,int y)
{
    int center=w->left+w->width/2;
    struct GgGrid g;ggLoad(&g);
    int best=-1,rank=999;
    for(int xx=center-17;xx<=center+17;xx++){
        int i=ggWorldIndex(&g,xx,y);
        if(!ggWet(&g,i)||ggWet(&g,ggWorldIndex(&g,xx+side,y)))continue;
        for(int d=1;d<=3;d++){
            int n=ggWorldIndex(&g,xx+side*d,y);
            unsigned move;
            if(!ggDry(&g,n)||!ggDryKey(&g,g.ly*GG_W+g.lx,n,&move,false))continue;
            int score=2*abs(xx-center)+abs(d-2);
            if(score<rank){rank=score;best=n;}
        }
    }
    if(best<0)return false;
    int bx=huntX(best%GG_W),by=huntY(best/GG_W);
    struct GgRoute path;
    return ggDryRoute(bx,by,&path,false);
}
static bool ewClimb(const struct WfScene *w,int side)
{
    int rampY=w->y+w->rows+12;
    if(!ewFollowShelf(w,side,rampY-7)||!ewFollowShelf(w,side,rampY))return false;
    struct GgGrid g;ggLoad(&g);
    int lower=g.ly*GG_W+g.lx,lowerX=g.x,lowerY=g.y,best=-1;
    for(int across=2;across<=20&&best<0;across++){
        int i=ggWorldIndex(&g,g.x+across*side,g.y);unsigned d;
        if(!ggDry(&g,i)||ggHeight(&g,i)<ggHeight(&g,lower)+7||ggUpperMass(&g,i,ggHeight(&g,i))<9)continue;
        if(ggDryKey(&g,lower,i,&d,false))best=i;
    }
    if(best<0)return false;
    struct GgRoute up,down;
    int gx=huntX(best%GG_W),gy=huntY(best/GG_W);
    if(!ggDryRoute(gx,gy,&up,false))return false;
    printf("NATIVE elevated ramp ascent %d,%d -> %d,%d: %d -> %d, real climbs=%u, steps=%u\n",
        lowerX,lowerY,gx,gy,up.initial,up.final,up.up,up.steps);
    if(up.final<up.initial+7||!up.up)return false;
    wfShot("07-upper-land");
    if(!ggReverse(&up,&down,lowerX,lowerY)||!down.down||down.final!=up.initial)return false;
    printf("PASS real elevated waterfall route: %u uphill actions, %u downhill on the exact reverse route, %d->%d->%d\n",
        up.up,down.down,up.initial,up.final,down.final);
    return true;
}
/* An optional read-only observer of ordinary current-generation gameplay.
 * Compare the same waypoints, sampling budget and RTC on a parent ROM with "before"; the
 * two immutable coordinates come from the independent six-world host survey.
 * No species substitution, guest write, teleport injection or actor creation. */
static int ewPoolEncounter(const char *mode)
{
    const unsigned seed=core->busRead32(core,symbol("gAtlasWorldSeed"));
    int wx,wy;unsigned species;
    if(seed==2928217779u){wx=27546587;wy=-124454;species=SPECIES_GOLDEEN;}
    else if(seed==1571784640u){wx=4183146;wy=1128346;species=SPECIES_CARVANHA;}
    else {fprintf(stderr,"Unsupported receiving-pool evidence seed %u\n",seed);return 3;}
    assert(!strcmp(mode,"before")||!strcmp(mode,"after"));
    layerRoam=symbol("sRoam");layerAttached=symbol("sAttached");
    layerBreath=symbol("sBreath");layerFault=symbol("sLayerFault");
    layerUpdating=symbol("sWildlifeUpdating");layerCamera=symbol("sAtlasCameraUpdating");
    static const int dx[]={0,-2,2,0},dy[]={-2,0,0,2};
    unsigned receipted=0,near=0,examined=0;
    for(unsigned j=0;j<4;j++)
    {
        int px,py,lx,ly;trPosition(&px,&py,&lx,&ly);
        if(abs(wx-px)+abs(wy-py)>28){fprintf(stderr,"Wrong natural waterfall selected\n");return 3;}
        (void)wfRoute(wx+dx[j],wy+dy[j]);
        trPosition(&px,&py,&lx,&ly);
        if(abs(wx-px)>6 || abs(wy-py)>4)continue;
        near++;
        unsigned e,semantic;
        if(!wfRead(wx,wy,&e,&semantic)||((semantic>>4)&15)!=8||!trWater(e))continue;
        for(unsigned f=0;f<200;f++){
            frames(0,1);
            if(core->busRead8(core,layerUpdating)||core->busRead8(core,layerCamera))continue;
            struct LayerView view=observeLayers();
            examined++;
            for(unsigned i=0;i<3;i++)if(view.mask&(1u<<i)){
                struct LayerKey k=view.native[i];
                if(k.x!=(unsigned)wx||(int)k.y!=wy||k.layer||k.species!=species)continue;
                assert(view.generation[i] && layerFind(&view,k));
                struct ActorView a=actors();unsigned sprite=spritesAddr+0x44*core->busRead8(core,rosterAddr+28*i+21);
                int sx=(int)a.x[i]-lx,sy=(int)a.y[i]-ly;
                if(abs(sx)>7||abs(sy)>4||(core->busRead8(core,sprite+0x3e)&4)) continue;
                if(!receipted){
                    printf("RECEIVING live seed=%u species=%u birth=(%d,%d) surface role=8 slot=%u gen=%u relative=(%d,%d) frame=%u\n",
                            seed,k.species,wx,wy,i,view.generation[i],sx,sy,elapsedFrames);
                    shot("build/atlas-emulator/receiving-water.ppm");
                }
                receipted=1;
            }
        }
    }
    if(!near || examined<80 || receipted!=(!strcmp(mode,"after"))){
        fprintf(stderr,"Receiving-water proof failed near=%u ready frames=%u visible=%u mode=%s\n",near,examined,receipted,mode);return 3;
    }
    printf("PASS matched receiving-water route %s seed=%u, approaches=%u, ready frames=%u, resident seen=%u\n",mode,seed,near,examined,receipted);
    return 0;
}
#include "emulator_river_outing.inc"

static int elevatedWaterfallTour(void)
{
    unsigned generation=core->busRead16(core,symbol("sAtlasGenerationVersion"));
    assert(generation>=43 && generation<=ATLAS_GENERATION_VERSION);
    assert(!core->busRead8(core,symbol("sAtlasHabitatFixtureMode")));
    trInit();
    if(getenv("ATLAS_BANK_PROOF")||getenv("ATLAS_RIVER_OUTING")||getenv("ATLAS_CROP_CARE"))return outRiverTour();
    unsigned hour=core->busRead8(core,symbol("gLocalTime")+2);assert(hour<24);
    core->rtc.value+=(int64_t)((12+24-hour)%24)*3600000;
    for(unsigned visit=0;visit<6;visit++){
        foodGeo(54);
        if(core->busRead8(core,symbol("gAtlasGeoStatus"))!=1)continue;
        trWait();ltWaitPopup();
        int bx,by,lx,ly;trPosition(&bx,&by,&lx,&ly);
        wfShot("01-landing");
        struct WfScene w;
        if(!wfFind(&w,true)){fprintf(stderr,"Elevated waterfall incomplete near landing %d,%d\n",bx,by);continue;}
        const char *poolMode=getenv("ATLAS_POOL_ENCOUNTER");
        if(poolMode)return ewPoolEncounter(poolMode);
        printf("NATURAL elevated waterfall seed=%u visit=%u, landing=(%d,%d) lip=(%d,%d) width=%d rows=%d water heights %u -> %u\n",
            core->busRead32(core,symbol("gAtlasWorldSeed")),visit,bx,by,w.left,w.y,w.width,w.rows,w.high,w.low);
        // The GEO landing can sit at a streamed-map seam; walk to the
        // actual camera position before measuring connected landscape.
        if(!wfViewpoint(&w)||!ewLandscape(&w)){fprintf(stderr,"No qualifying full elevated waterfall viewpoint and landmass\n");return 3;}
        frames(0,64);ltWaitPopup();wfShot("02-full");ewArt(&w);ewArmArt(&w,generation);ewSections(&w);wfAnimation();
        if(!ewSwim(&w)){fprintf(stderr,"Lower water or upstream hazard contact not reached\n");return 3;}
        if(generation>=44 && !ewBasin(&w)){fprintf(stderr,"Expanded receiving basin was not genuinely swimmable\n");return 3;}
        if(!ewContact(&w,0)||!ewContact(&w,1)){fprintf(stderr,"Could not walk against both actual cliff returns\n");return 3;}
        if(!wfRoute(bx,by)||!ewClimb(&w,huntDelta(bx,w.left)<0?-1:1)){
            fprintf(stderr,"Native elevated waterfall climb/return not witnessed\n");return 3;
        }
        assert(wfRoute(bx,by));
        featureColdContinue(54);trWait();
        struct WfScene restored;
        assert(wfFind(&restored,true)&&restored.left==w.left&&restored.y==w.y
            &&restored.width==w.width&&restored.rows==w.rows&&restored.high==w.high&&restored.low==w.low);
        printf("PASS elevated waterfall: real river, two connected cliff returns, native animated art, physical swim and climb, cold Continue\n");
        return 0;
    }
    fprintf(stderr,"No natural elevated waterfall playtest passed; no fixture or legacy fallback.\n");return 3;
}
