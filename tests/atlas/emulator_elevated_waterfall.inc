#include "../../include/atlas_lily.h"
/* Current generation: an actual outlet on a raised landform, not a
 * historical compact waterfall photographed alone. All movement, GEO,
 * save and Continue use the native controls. Never writes game RAM. */
static void ewWaterArt(int lx,int ly,unsigned e)
{
    const unsigned blue[]={0x170,0x190,0x192};
    if(wfMatchNative(lx,ly,blue,3)!=0xffff)return;
    // At a bend the native water plane is composited UNDER the real
    // Atlas bank, not a straight stock square painted over the shore.
    unsigned b[4],m[4],t[4];hyLayers(lx,ly,3,b);hyLayers(lx,ly,2,m);hyLayers(lx,ly,1,t);
    unsigned id=e&1023;
    assert(id>=512);
    uint32_t src=symbol("gMetatiles_General")+16*0x170;
    uint32_t bank=symbol("gAtlasNatureMetatiles")+16*(id-512);
    for(unsigned q=0;q<4;q++){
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
static int elevatedWaterfallTour(void)
{
    assert(core->busRead16(core,symbol("sAtlasGenerationVersion"))==43);
    assert(!core->busRead8(core,symbol("sAtlasHabitatFixtureMode")));
    trInit();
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
        printf("NATURAL elevated waterfall seed=%u visit=%u, landing=(%d,%d) lip=(%d,%d) width=%d rows=%d water heights %u -> %u\n",
            core->busRead32(core,symbol("gAtlasWorldSeed")),visit,bx,by,w.left,w.y,w.width,w.rows,w.high,w.low);
        // The GEO landing can sit at a streamed-map seam; walk to the
        // actual camera position before measuring connected landscape.
        if(!wfViewpoint(&w)||!ewLandscape(&w)){fprintf(stderr,"No qualifying full elevated waterfall viewpoint and landmass\n");return 3;}
        frames(0,64);ltWaitPopup();wfShot("02-full");ewArt(&w);wfAnimation();
        if(!ewSwim(&w)){fprintf(stderr,"Lower water or upstream hazard contact not reached\n");return 3;}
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
