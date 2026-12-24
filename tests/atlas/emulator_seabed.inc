/* Natural seabed layer qualification. Only ordinary field keys, GEO
 * destinations and read-only ready-ring/VRAM probes; no fixture state. */
#include "../../include/atlas_bed_geometry.h"

static unsigned sbSeed,sbGen,sbRockTests,sbPlantTests,sbResidentTests,sbMovedResidents,sbShallowTests,sbPaletteTests,sbClearPaletteTests;
static bool sbWet(int x,int y)
{
    unsigned e,s;
    return trRing(x,y,&e,&s) && trWater(e) && (s&3)
        && ((s&3)!=ATLAS_RIVER || !(s&0xf0));
}
static unsigned sbDistance(int x,int y)
{
    if(!sbWet(x,y))return 0;
    for(int r=1;r<5;r++)for(int d=-r;d<r;d++){
        if(!sbWet(x+d,y-r)||!sbWet(x+r,y+d)||!sbWet(x-d,y+r)||!sbWet(x-r,y-d))return r;
    }
    return 5;
}
/* Exact macro floor interpolation. Read the linked heap plan rather
 * than mistaking fitted sea surface semantic height for ocean floor. */
static unsigned sbFloor(int x,int y)
{
    x%=ATLAS_WORLD_WIDTH;if(x<0)x+=ATLAS_WORLD_WIDTH;
    unsigned sx=(unsigned)x*ATLAS_PLAN_WIDTH,sy=(unsigned)(y+ATLAS_WORLD_HALF_HEIGHT)*(ATLAS_PLAN_HEIGHT-1);
    unsigned col=sx/ATLAS_WORLD_WIDTH,row=sy/(2*ATLAS_WORLD_HALF_HEIGHT),
        fx=(sx%ATLAS_WORLD_WIDTH)/(ATLAS_WORLD_WIDTH/256),fy=(sy%(2*ATLAS_WORLD_HALF_HEIGHT))/(2*ATLAS_WORLD_HALF_HEIGHT/256);
    unsigned next=(col+1)%ATLAS_PLAN_WIDTH,lower=row+1<ATLAS_PLAN_HEIGHT?row+1:row;
    if(fx>255)fx=255;if(fy>255)fy=255;
    unsigned ids[]={row*ATLAS_PLAN_WIDTH+col,row*ATLAS_PLAN_WIDTH+next,lower*ATLAS_PLAN_WIDTH+col,lower*ATLAS_PLAN_WIDTH+next};
    uint32_t plan=symbol("gHeap")+60672;
    unsigned h[4];
    for(unsigned k=0;k<4;k++)h[k]=core->busRead8(core,plan+12*ids[k]+8);
    unsigned height=((h[0]*(256-fx)+h[1]*fx)*(256-fy)+(h[2]*(256-fx)+h[3]*fx)*fy)>>16;
    // Fit the native lake apron exactly when the four macro corners
    // contain a lake basin adjacent to the ocean sample.
    unsigned nearest=0xffffffffu;int lakeFloor=255;bool lake=false;
    for(unsigned k=0;k<4;k++){
        uint32_t node=plan+12*ids[k];
        if(!(core->busRead16(core,node+6)&ATLAS_LAKE_FLAG))continue;
        int dx=(int)fx-(k%2?256:0),dy=(int)fy-(k/2?256:0);
        unsigned water=core->busRead8(core,node+11);
        int depth=(int)water-(int)h[k],radius=64+depth*3;if(radius>112)radius=112;
        int rx=radius,ry=radius;
        unsigned nx=ids[k]%ATLAS_PLAN_WIDTH,ny=ids[k]/ATLAS_PLAN_WIDTH;
        unsigned other=ny*ATLAS_PLAN_WIDTH+(nx+(dx<0?ATLAS_PLAN_WIDTH-1:1))%ATLAS_PLAN_WIDTH;
        if((core->busRead16(core,plan+12*other+6)&ATLAS_LAKE_FLAG)&&core->busRead8(core,plan+12*other+11)==water)rx=144;
        other=(dy<0?(ny?ny-1:0):(ny+1<ATLAS_PLAN_HEIGHT?ny+1:ny))*ATLAS_PLAN_WIDTH+nx;
        if((core->busRead16(core,plan+12*other+6)&ATLAS_LAKE_FLAG)&&core->busRead8(core,plan+12*other+11)==water)ry=144;
        if(dx>rx*5/4||dx<-rx*5/4||dy>ry*5/4||dy<-ry*5/4)continue;
        unsigned distance=(unsigned)(dx*dx)*65536/(rx*rx)+(unsigned)(dy*dy)*65536/(ry*ry);
        if(distance>98304)continue;
        if(distance<65536){
            int floor=water-depth+(unsigned)depth*distance/65536;
            if(!lake||floor<lakeFloor)lakeFloor=floor;
            if(!lake||distance<nearest)nearest=distance;
            lake=true;
        }else if(!lake){
            int floor=((water+1)*(98304-distance)+height*(distance-65536))/32768;
            if(distance<nearest){lakeFloor=floor;nearest=distance;}
        }
    }
    if(lakeFloor<255&&lakeFloor>(int)height)height=lakeFloor;
    return height;
}
static struct AtlasBedCell sbClassAs(unsigned generation,int x,int y)
{
    unsigned e,s;
    if(!trRing(x,y,&e,&s))return (struct AtlasBedCell){0};
    unsigned distance=sbDistance(x,y),floor=(s&3)==ATLAS_SEA?sbFloor(x,y):ATLAS_PLAN_SEA;
    if(generation>=46)return AtlasBed_Classify46(sbSeed,x,y,s&3,distance,floor);
    return AtlasBed_Classify(sbSeed,x,y,s&3,distance,floor);
}
static struct AtlasBedCell sbClass(int x,int y){return sbClassAs(sbGen,x,y);}
static bool sbSolid(int x,int y){return AtlasBed_Solid(sbClass(x,y));}
static bool sbPlant(struct AtlasBedCell c)
{
    return c.feature==ATLAS_BED_EELGRASS||c.feature==ATLAS_BED_KELP||c.feature==ATLAS_BED_CORAL;
}
static void sbCheckResidents(void)
{
    struct LayerView v=observeLayers();
    if(sbGen<40||!v.layer||!v.mask)return;
    struct ActorView a=actors();
    for(unsigned i=0;i<3;i++)if(v.mask&(1u<<i)){
        int x=huntX(a.x[i]),y=huntY(a.y[i]);
        assert(!sbSolid(x,y));
    }
}
static void sbFrames(unsigned key,unsigned n)
{
    for(unsigned i=0;i<n;i++){frames(key,1);sbCheckResidents();}
}
static void sbPopup(void){ltWaitPopup();}
static bool sbNativeStep(unsigned d,int gx,int gy,bool monitor)
{
    trWait();int old=localPosition(trSave);
    for(unsigned f=0;f<100 && localPosition(trSave)==old;f++){
        if(monitor)sbFrames(ttKeys[d]|2,1);else frames(ttKeys[d]|2,1);
    }
    if(monitor)sbFrames(0,24);else frames(0,24);
    trWait();int x,y,lx,ly;trPosition(&x,&y,&lx,&ly);return x==gx&&y==gy;
}
static bool sbDryOrWet(int i,unsigned e,unsigned s)
{
    return sbWet(huntX(i%35),huntY(i/35)) || (!(s&3)&&!(e&0xc00));
}
/* Bounded current-map BFS for natural surface walking/swimming. Target
 * choice is geometry-only to match historical/current captures; ordinary
 * actors may delay an actual route but are never displaced or injected. */
static bool sbSearch(unsigned form,int targetX,int targetY,bool select,bool preferRock,int *outX,int *outY,unsigned *outDir)
{
    int x,y,lx,ly;trPosition(&x,&y,&lx,&ly);
    unsigned maps[1190],sems[1190];bool open[1190];
    int queue[1190],parent[1190],dist[1190],head=0,tail=0,best=-1,backup=-1;
    unsigned key[1190];
    int bestDistance=abs(huntDelta(x,targetX))+abs(y-targetY);
    uint32_t map=core->busRead32(core,trMap+8);
    for(int i=0;i<1190;i++){
        unsigned e,s;parent[i]=-1;open[i]=false;maps[i]=0xc00;sems[i]=0;
        if(abs(i%35-lx)>13||abs(i/35-ly)>12||!trRing(huntX(i%35),huntY(i/35),&e,&s)
            ||e!=core->busRead16(core,map+2*i))continue;
        maps[i]=e;sems[i]=s;open[i]=sbDryOrWet(i,e,s);
    }
    int start=ly*35+lx;queue[tail++]=start;parent[start]=start;dist[start]=0;
    struct ActorView a=actors();
    while(head<tail){
        int at=queue[head++],px=at%35,py=at/35,wx=huntX(px),wy=huntY(py);
        if(select){
            if((sems[at]&3)==form&&sbDistance(wx,wy)>=3&&!sbSolid(wx,wy)){
                bool rock=false;
                for(unsigned d=0;d<4;d++)rock|=sbSolid(wx+ttDx[d],wy+ttDy[d]);
                if(backup<0)backup=at;
                if(!preferRock||rock){best=at;break;}
            }
        }else{
            int distance=abs(huntDelta(wx,targetX))+abs(wy-targetY);
            if(distance<bestDistance){best=at;bestDistance=distance;}
            if(!distance)break;
        }
        if(dist[at]>=24)continue;
        for(unsigned d=0;d<4;d++){
            int xx=px+ttDx[d],yy=py+ttDy[d];
            if(xx<0||xx>=35||yy<0||yy>=34)continue;
            int n=yy*35+xx;
            if(parent[n]>=0||!open[n])continue;
            if((maps[n]>>12)&&(maps[at]>>12)&&(maps[n]>>12)!=(maps[at]>>12))continue;
            if(!select&&at==start){
                bool blocked=false;
                for(unsigned k=0;k<3;k++)blocked|=(a.mask&(1u<<k))&&a.x[k]==xx&&a.y[k]==yy;
                if(blocked)continue;
            }
            parent[n]=at;key[n]=d;dist[n]=dist[at]+1;queue[tail++]=n;
        }
    }
    if(select && best<0)best=backup;
    if(best<0)return false;
    *outX=huntX(best%35);*outY=huntY(best/35);
    if(outDir){
        if(best==start)*outDir=4;
        else{while(parent[best]!=start)best=parent[best];*outDir=key[best];}
    }
    return true;
}
static bool sbRoute(int gx,int gy)
{
    unsigned stalled=0;
    for(unsigned step=0;step<160;step++){
        int x,y,lx,ly;trPosition(&x,&y,&lx,&ly);
        if(x==gx&&y==gy)return true;
        int dx,dy;unsigned d;
        if(!sbSearch(0,gx,gy,false,false,&dx,&dy,&d)||d>=4){
            if(++stalled>12)return false;frames(0,60);continue;
        }
        if(!sbNativeStep(d,x+ttDx[d],y+ttDy[d],false)){if(++stalled>12)return false;frames(0,60);}
        else stalled=0;
    }
    return false;
}
/* The 96 underwater bank colors must come from the original linked
 * Underwater tileset, not land palettes or visually similar recoloring.
 * Weather may gamma-shift faded colors; clear native weather must preserve
 * the exact source even with surface day/night tint enabled. */
static void sbPalette(bool submerged)
{
    if(sbGen<40)return;
    uint32_t original=symbol("gTilesetPalettes_Underwater")+6*32;
    uint32_t native=symbol("gAtlasUnderwaterPalettes40");
    uint32_t surface=symbol("gAtlasNaturePalettes")+6*32;
    uint32_t unfaded=symbol("gPlttBufferUnfaded")+6*32;
    uint32_t faded=symbol("gPlttBufferFaded")+6*32;
    uint32_t hardware=0x05000000+6*32;
    for(unsigned i=0;i<96;i++)
        assert(core->busRead16(core,original+2*i)==core->busRead16(core,native+2*i));
    unsigned lag=0;
    for(;;){
        unsigned mismatch=0;
        for(unsigned i=0;i<96;i++)
            mismatch+=core->busRead16(core,faded+2*i)!=core->busRead16(core,hardware+2*i);
        if(!mismatch)break;
        assert(lag++<4);sbFrames(0,1);
    }
    int colorMap=(int8_t)core->busRead8(core,symbol("gWeather")+512);
    unsigned exact=0;
    uint32_t source=submerged?native:surface;
    for(unsigned i=0;i<96;i++){
        unsigned expected=core->busRead16(core,source+2*i);
        assert(core->busRead16(core,unfaded+2*i)==expected);
        exact+=core->busRead16(core,hardware+2*i)==expected;
    }
    if(submerged&&!colorMap){assert(exact==96);sbClearPaletteTests++;}
    sbPaletteTests++;
    printf("PASS g40 %s native palette unfaded=96 hardware/faded=96 exact-source=%u weatherGamma=%d DMAwait=%u\n",
           submerged?"underwater":"surface",exact,colorMap,lag);
}
static bool sbDive(bool want)
{
    bool under=!!core->busRead16(core,layerBreath);
    if(under==want)return true;
    // Do not press A while the physical layer's camera publication or
    // prior input transition is still completing. Ordinary key release,
    // not a forced state reset, makes the next deliberate gesture valid.
    sbFrames(0,24);trWait();
    checkBedWithFrames(under,sbFrames);sbPalette(under);
    sbFrames(1,4);sbFrames(0,32);trWait();
    if(!!core->busRead16(core,layerBreath)==want)return true;
    if(!want){sbFrames(0,30);sbFrames(1,4);sbFrames(0,32);trWait();}
    return !!core->busRead16(core,layerBreath)==want;
}
/* Exact native lower/upper words from the independent read-only ready
 * geometry witness, including orientation of contour quadrants. */
static unsigned sbCorner(unsigned mask,unsigned q)
{
    static const unsigned a[]={0,0,2,2},b[]={3,1,3,1},diagonal[]={7,4,6,5};
    unsigned edge=(!(mask&(1u<<a[q])))|((!(mask&(1u<<b[q])))<<1);
    return !edge&&!(mask&(1u<<diagonal[q]))?4:edge;
}
static void sbExpected40(int x,int y,uint32_t table,unsigned words[8])
{
    bool wet=sbWet(x,y);
    struct AtlasBedCell c=wet?sbClass(x,y):(struct AtlasBedCell){ATLAS_BED_STONE,ATLAS_BED_BARE,0,0};
    bool solid=!wet||AtlasBed_Solid(c);
    unsigned walls=0;
    if(solid||c.relief||c.tone==3){
        static const int dx[]={0,1,0,-1,1,1,-1,-1},dy[]={-1,0,1,0,-1,1,1,-1};
        for(unsigned i=0;i<8;i++){
            int xx=x+dx[i],yy=y+dy[i];
            bool wall=!sbWet(xx,yy);
            if(solid||c.relief)wall|=sbSolid(xx,yy);
            walls|=(unsigned)wall<<i;
        }
    }
    for(unsigned q=0;q<4;q++){
        unsigned lower=c.substrate*4+q,flip=0,overlay=0;
        if(solid){
            unsigned e=sbCorner(walls,q);
            lower=e?15+e:32+q;flip=e?q<<10:0;
            if(wet&&c.feature==ATLAS_BED_ROCK&&!(walls&15))overlay=20+q;
        }else{
            unsigned e=sbCorner(walls^255,q);
            if(e&&(c.relief||c.tone==3)){lower=11+e;flip=q<<10;}
            if(c.feature==ATLAS_BED_EELGRASS||c.feature==ATLAS_BED_KELP)overlay=24+q;
            if(c.feature==ATLAS_BED_CORAL)overlay=28+q;
        }
        words[q]=core->busRead16(core,table+2*lower)^flip;
        static const unsigned palettes[4]={10,9,10,11};
        if(!solid)words[q]=(words[q]&0xfff)|(palettes[c.tone]<<12);
        words[q+4]=overlay?core->busRead16(core,table+2*overlay):0;
    }
}
static void sbArtScene(unsigned form,unsigned visit)
{
    checkBedWithFrames(1,sbFrames);sbPalette(true);
    int x,y,lx,ly;trPosition(&x,&y,&lx,&ly);
    uint32_t map=core->busRead32(core,trMap+8),table=symbol(sbGen>=40?"gAtlasBedWords40":"gAtlasBedWords");
    unsigned first=core->busRead16(core,table)&1023;
    unsigned art=symbol(sbGen>=40?"gAtlasBedTiles40":"gAtlasNatureTiles");
    for(unsigned i=0;i<36;i++){
        unsigned id=first+i;
        uint32_t linked=art+32*(sbGen>=40?i:id-512);
        for(unsigned b=0;b<32;b++)
            assert(core->busRead8(core,0x06000000+32*id+b)==core->busRead8(core,linked+b));
    }
    unsigned classes[6]={0},solid=0,depth=0,bgFloor=0,bgDetail=0,visibleSolid=0;
    for(int dy=-4;dy<=4;dy++)for(int dx=-6;dx<=6;dx++){
        unsigned e,s;assert(trRing(x+dx,y+dy,&e,&s));
        assert(e==core->busRead16(core,map+2*((ly+dy)*35+lx+dx)));
        struct AtlasBedCell c=sbClass(x+dx,y+dy);
        assert(c.feature<6);classes[c.feature]++;
        solid+=AtlasBed_Solid(c);depth+=sbDistance(x+dx,y+dy)>=3;
        unsigned lower[4],upper[4],top[4];hyLayers(lx+dx,ly+dy,3,lower);hyLayers(lx+dx,ly+dy,2,upper);hyLayers(lx+dx,ly+dy,1,top);
        bool stone=false;
        for(unsigned q=0;q<4;q++){
            unsigned id=lower[q]&1023;
            assert(id>=first&&id<first+36);
            if(sbGen<40)assert((lower[q]&0xf000)==(core->busRead16(core,table+2*(id-first))&0xf000));bgFloor++;
            unsigned o=upper[q]&1023;
            if(o){
                assert(o>=first&&o<first+36);
                assert((upper[q]&0xf000)==(core->busRead16(core,table+2*(o-first))&0xf000));bgDetail++;
            }
            assert(!top[q]);
            if(sbGen>=40){
                stone|=(id>=first+16&&id<first+20)||(id>=first+32&&id<first+36)||(o>=first+20&&o<first+24);
                if(sbPlant(c))assert(o>=first+24&&o<first+32);
            }
        }
        if(sbGen>=40){
            assert(stone==(!sbWet(x+dx,y+dy)||AtlasBed_Solid(c)));visibleSolid+=stone&&sbWet(x+dx,y+dy);
            // River fords remain a separate native physical escape layer;
            // shallow ford optics are verified by existing legacy tests.
            if((s&3)!=ATLAS_RIVER || sbDistance(x+dx,y+dy)>=3){
                unsigned expected[8];sbExpected40(x+dx,y+dy,table,expected);
                for(unsigned q=0;q<4;q++)assert(lower[q]==expected[q]&&upper[q]==expected[q+4]);
            }
        }
    }
    printf("SEABED_SCENE g%u form=%u visit=%u world=%d,%d bank=%u deep=%u classifiedRoles=%u/%u/%u/%u/%u/%u classifierSolid=%u BGsolid=%u BGfloor=%u detail=%u\n",sbGen,form,visit,x,y,sbDistance(x,y),depth,classes[0],classes[1],classes[2],classes[3],classes[4],classes[5],solid,visibleSolid,bgFloor,bgDetail);
    char path[128];snprintf(path,sizeof(path),"build/atlas-emulator/g%u-bed-%u-%u.ppm",sbGen,form,visit);shot(path);
}
static bool sbEnterAt(unsigned form,unsigned visit)
{
    int x,y,lx,ly,gx,gy;trPosition(&x,&y,&lx,&ly);
    if(form==ATLAS_RIVER && !visit){gx=22114217;gy=-5532737;}
    else if(form==ATLAS_LAKE && !visit){gx=7931497;gy=1607618;}
    else if(form==ATLAS_SEA && !visit){gx=10580542;gy=638362;}
    else if(!sbSearch(form,0,0,true,form==ATLAS_RIVER,&gx,&gy,NULL))return false;
    if(!sbRoute(gx,gy))return false;
    assert(core->busRead8(core,symbol("sSwimming"))&&!sbSolid(gx,gy));
    sbPopup();trPosition(&x,&y,&lx,&ly);assert(x==gx&&y==gy);
    checkBedWithFrames(0,sbFrames);sbPalette(false);
    char path[128];snprintf(path,sizeof(path),"build/atlas-emulator/g%u-bed-surface-%u-%u.ppm",sbGen,form,visit);shot(path);
    if(!sbDive(true))return false;
    assert(core->busRead16(core,layerBreath)>500);
    sbArtScene(form,visit);
    return true;
}
static void sbExercise(unsigned form)
{
    int x,y,lx,ly;trPosition(&x,&y,&lx,&ly);
    struct LayerView resident=observeLayers();
    if(!resident.mask){sbFrames(0,160);resident=observeLayers();}
    if(resident.mask){
        sbResidentTests++;assert(resident.layer);
        struct ActorView before=actors();
        struct LayerView previous=resident;
        for(unsigned t=0;t<100;t++){
            sbFrames(0,1);
            struct LayerView after=observeLayers();
            struct ActorView now=actors();
            bool moved=false;
            for(unsigned i=0;i<3;i++)if((before.mask&now.mask&previous.mask&after.mask&(1u<<i))
                && before.generation[i]==now.generation[i]&&layerEqual(previous.native[i],after.native[i])
                && (before.x[i]!=now.x[i]||before.y[i]!=now.y[i]))moved=true;
            if(moved){sbMovedResidents++;printf("PASS g%u underwater same-life native resident moved on legal bed, form=%u\n",sbGen,form);break;}
            before=now;previous=after;
        }
    }
    if(sbGen==39){
        for(unsigned d=0;d<4;d++){
            int gx=x+ttDx[d],gy=y+ttDy[d];
            if(!sbSolid(gx,gy))continue;
            if(!sbNativeStep(d,gx,gy,true))continue;
            assert(core->busRead16(core,layerBreath)&&sbNativeStep(d^1,x,y,true));
            printf("PASS historical g39 submerged traversal of future rock cell %d,%d and exact return\n",gx,gy);sbRockTests++;break;
        }
    }
    if(sbGen>=40){
        for(unsigned d=0;d<4;d++){
            int gx=x+ttDx[d],gy=y+ttDy[d];
            if(!sbSolid(gx,gy))continue;
            unsigned e,s;assert(trRing(gx,gy,&e,&s)&&sbWet(gx,gy));
            sbFrames(ttKeys[d]|2,48);sbFrames(0,20);trWait();
            int ax,ay;trPosition(&ax,&ay,&lx,&ly);
            assert(ax==x&&ay==y&&core->busRead16(core,layerBreath));
            assert(sbDive(false));checkBedWithFrames(0,sbFrames);sbPalette(false);
            assert(sbNativeStep(d,gx,gy,true)&&!core->busRead16(core,layerBreath));
            assert(!sbDive(true)); // Same horizontal position cannot dive into rock.
            assert(sbNativeStep(d^1,x,y,true)&&sbDive(true));
            printf("PASS g40 submerged rock blocked at %d,%d; surface crossing same tile%u allowed, A descent refused, exact safe redive\n",gx,gy,e&1023);sbRockTests++;break;
        }
        for(unsigned d=0;d<4;d++){
            int gx=x+ttDx[d],gy=y+ttDy[d];
            struct AtlasBedCell c=sbClass(gx,gy);
            if(!sbPlant(c)||sbDistance(gx,gy)<3||sbPlantTests)continue;
            if(!sbNativeStep(d,gx,gy,true))continue;
            assert(core->busRead16(core,layerBreath));
            assert(sbNativeStep(d^1,x,y,true)&&core->busRead16(core,layerBreath));
            printf("PASS g40 actual passable underwater flora=%u at %d,%d crossed and returned\n",c.feature,gx,gy);sbPlantTests++;break;
        }
    }
    assert(sbDive(false));checkBedWithFrames(0,sbFrames);sbPalette(false);
    struct LayerView surface=observeLayers();
    for(unsigned i=0;i<3;i++)if(resident.mask&(1u<<i)){
        assert(layerFind(&surface,resident.native[i])&&!nativeKey(&surface,resident.native[i]));
    }
    assert(sbDive(true));checkBedWithFrames(1,sbFrames);
    unsigned air=0;
    while(core->busRead16(core,layerBreath)&&air++<620)sbFrames(0,1);
    assert(air<620&&!core->busRead16(core,layerBreath)&&core->busRead8(core,symbol("sSwimming")));
    sbFrames(0,24);checkBedWithFrames(0,sbFrames);sbPalette(false);
    printf("PASS g%u form=%u manual ascent, detached resident retention, redive and breath expiry on original surface grid\n",sbGen,form);
    if(!sbShallowTests)for(unsigned d=0;d<4;d++){
        int gx=x+ttDx[d],gy=y+ttDy[d];unsigned depth=sbDistance(gx,gy);
        if(!depth||depth>=3)continue;
        assert(sbDive(true));
        if(!sbNativeStep(d,gx,gy,true)){assert(sbDive(false));continue;}
        assert(!core->busRead16(core,layerBreath)&&core->busRead8(core,symbol("sSwimming")));
        checkBedWithFrames(0,sbFrames);sbPalette(false);assert(!sbDive(true));
        assert(sbNativeStep(d^1,x,y,true));
        printf("PASS g%u actual shallow bank=%u automatically surfaced on movement; rejected A at %d,%d and exact return\n",sbGen,depth,gx,gy);sbShallowTests++;break;
    }
}
/* If the chosen solid flank has no adjacent foliage, visit a known
 * naturally sampled broad eelgrass bed using only surface swimming, then
 * dive into it and physically cross another passable plant tile. */
static void sbFloraExercise(void)
{
    if(sbPlantTests)return;
    assert(sbRoute(22114209,-5532743));
    assert(sbDive(true));int x,y,lx,ly;trPosition(&x,&y,&lx,&ly);
    assert(sbPlant(sbClass(x,y)));
    for(unsigned d=0;d<4;d++){
        int gx=x+ttDx[d],gy=y+ttDy[d];
        struct AtlasBedCell c=sbClass(gx,gy);
        if(!sbPlant(c)||sbDistance(gx,gy)<3)continue;
        if(!sbNativeStep(d,gx,gy,true))continue;
        assert(core->busRead16(core,layerBreath));
        assert(sbNativeStep(d^1,x,y,true)&&core->busRead16(core,layerBreath));
        printf("PASS g%u actual eelgrass patch movement at %d,%d and exact return\n",sbGen,gx,gy);sbPlantTests++;break;
    }
    assert(sbPlantTests);
    sbArtScene(ATLAS_RIVER,1);
    assert(sbDive(false));checkBedWithFrames(0,sbFrames);sbPalette(false);
}
static int seabedVisualTour(void)
{
    sbGen=core->busRead16(core,symbol("sAtlasGenerationVersion"));assert(sbGen==39||sbGen==40);
    sbSeed=core->busRead32(core,symbol("gAtlasWorldSeed"));assert(sbSeed==1571784640u);
    assert(!core->busRead8(core,symbol("sAtlasHabitatFixtureMode")));trInit();
    layerRoam=symbol("sRoam");layerAttached=symbol("sAttached");layerBreath=symbol("sBreath");
    layerFault=symbol("sLayerFault");layerMap=trMap;layerUpdating=symbol("sWildlifeUpdating");layerCamera=symbol("sAtlasCameraUpdating");
    // Proven natural opening river route; ordinary surface same in both versions.
    sbFrames(0,240);sbFrames(34,100);sbFrames(130,140);sbFrames(34,130);sbFrames(0,60);trWait();
    assert(sbEnterAt(ATLAS_RIVER,0));sbExercise(ATLAS_RIVER);
    if(sbGen>=40)sbFloraExercise();
    static const unsigned forms[]={ATLAS_LAKE,ATLAS_SEA},geo[]={2,4};
    for(unsigned k=0;k<2;k++){
        bool done=false;
        for(unsigned visit=0;visit<5&&!done;visit++){
            foodGeo(geo[k]);frames(0,180);trWait();
            if(core->busRead8(core,symbol("gAtlasGeoStatus"))!=1)continue;
            if(sbEnterAt(forms[k],visit)){sbExercise(forms[k]);done=true;}
        }
        assert(done);
    }
    assert(sbResidentTests&&sbMovedResidents&&sbShallowTests&&sbRockTests);
    if(sbGen>=40)assert(sbRockTests&&sbPlantTests&&sbPaletteTests&&sbClearPaletteTests);
    printf("PASS seabed visual g%u rock contacts=%u passable flora=%u natural resident scenes=%u same-life moving=%u\n",sbGen,sbRockTests,sbPlantTests,sbResidentTests,sbMovedResidents);
    return 0;
}
