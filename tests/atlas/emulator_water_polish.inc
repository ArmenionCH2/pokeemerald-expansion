/* Actual Gen49/50 water polish witnesses. Use unchanged physical terrain
 * and solely GEO menu and normal movement controls. Native actor motion
 * is never overridden. BG and ready-ring assertions use linked runtime
 * state, not generated preview imagery. */
#include "../../include/atlas_surface_depth50.h"
#include "../../include/atlas_shore_art50.h"
static unsigned wpGen,wpRapidWords,wpRapidTerminals,wpNativeDepthWords,wpNativeShoreWords,wpMixedBanks;
static unsigned wpDepth(int x,int y)
{
    if(!sbWet(x,y))return 0;
    for(int r=1;r<6;r++)for(int d=-r;d<r;d++)
        if(!sbWet(x+d,y-r)||!sbWet(x+r,y+d)||!sbWet(x-d,y+r)||!sbWet(x-r,y-d))return r;
    return 6;
}
static void wpFlowArt(int x,int y,unsigned e,unsigned s,const unsigned lower[4],const unsigned middle[4])
{
    assert((e&0xfc00)==0x3400);
    unsigned first=core->busRead16(core,symbol("gAtlasFlowFirst")),terminal=0;
    unsigned a,as,b,bs;
    if(wpGen==50&&trRing(x,y-1,&a,&as)&&trRing(x,y+1,&b,&bs)){
        unsigned high=as>>8,mid=s>>8,low=bs>>8;
        bool inlet=(as&0xf3)==ATLAS_RIVER&&sbWet(x,y-1)&&(a&0xfc00)==0x3400&&high>=mid&&high-mid<=1
            &&hyRole(wpGen,b,bs)==4&&(b&0xfc00)==0x3400&&low+1==mid;
        bool outlet=(bs&0xf3)==ATLAS_RIVER&&sbWet(x,y+1)&&(b&0xfc00)==0x3400&&low<=mid&&mid-low<=1
            &&hyRole(wpGen,a,as)==4&&(a&0xfc00)==0x3400&&mid+1==high;
        terminal=inlet?1:outlet?2:0;
    }
    unsigned id=e&1023;uint32_t base=symbol(id<512?"gAtlasPrimaryMetatiles":"gAtlasNatureMetatiles")+16*(id%512);
    for(unsigned q=0;q<4;q++){
        unsigned expected=0x1000|(first+12+q);
        if(wpGen==50){
            expected=0x4000|(first+12+((q^(q>>1))&1));
            if(terminal&&q/2==terminal-1)expected=0x4000|((q&1)?0x400:0)|(first+13+terminal);
        }
        assert(lower[q]==expected&&middle[q]==core->busRead16(core,base+8+2*q));
        wpRapidWords++;
    }
    wpRapidTerminals+=!!terminal;
}
static void wpFlowFrames(void)
{
    unsigned first=core->busRead16(core,symbol("gAtlasFlowFirst")),mask=0;
    uint32_t glyphs=0x06000000+first*32,source=symbol(wpGen==50?"gAtlasFlowFrames50":"gAtlasFlowFrames37");
    unsigned char a[512],b[512];
    for(unsigned i=0;i<48;i++){
        frames(0,1);bytes(glyphs,a,sizeof(a));
        unsigned f=0;for(;f<4;f++){bytes(source+512*f,b,sizeof(b));if(!memcmp(a,b,sizeof(a)))break;}
        assert(f<4);mask|=1u<<f;
    }
    assert(mask==15);printf("PASS g%u all four actual linked native flow VRAM frames\n",wpGen);
}
static void wpWaterArt(int x,int y,unsigned e,unsigned s,const unsigned lower[4],const unsigned middle[4],const unsigned top[4])
{
    unsigned form=s&3,id=e&1023;
    // Sea/lake-only to avoid the separate passable ford and compact
    // receiving pool. No guessing at cells owned by dedicated renderers.
    if(form!=ATLAS_SEA&&form!=ATLAS_LAKE)return;
    unsigned depth=wpDepth(x,y);if(!depth)return;
    unsigned tier=depth<3?1:depth<6?2:3,mask=0;
    static const int dx[]={0,1,0,-1,1,1,-1,-1};
    static const int dy[]={-1,0,1,0,-1,1,1,-1};
    if(tier>1){
        unsigned radius=tier==2?3:6;
        for(unsigned i=0;i<8;i++)if(wpDepth(x+dx[i],y+dy[i])<radius)mask|=1u<<i;
    }
    unsigned first=core->busRead16(core,symbol("gAtlasSurfaceDepthFirst"));u16 expected[4];
    assert((wpGen==50?AtlasSurfaceDepth50_Words(tier,mask,first,expected):AtlasSurfaceDepth_Words(tier,mask,first,expected)));
    // Native expected words exactly compared against live BG3 hardware.
    for(unsigned q=0;q<4;q++) {
        if(lower[q]!=expected[q])fprintf(stderr,"water BG mismatch g%u (%d,%d) id%u tier%u mask%02x q%u actual=%04x expected=%04x\n",wpGen,x,y,id,tier,mask,q,lower[q],expected[q]);
        assert(lower[q]==expected[q]);
    }
    if(wpGen==50&&AtlasSurfaceDepth50_Shape(tier,mask)){
        unsigned stock=0,card=mask&15,diag=mask&240;
        if(tier==2){
            switch(card){
            case 1:stock=0x1be;break;case 2:stock=0x1b5;break;
            case 4:stock=0x1ae;break;case 8:stock=0x1b7;break;
            case 3:stock=0x1a3;break;case 6:stock=0x19b;break;
            case 12:stock=0x19c;break;case 9:stock=0x1a4;break;
            case 0:switch(diag){case 128:stock=0x1bf;break;case 16:stock=0x1bd;break;
                case 64:stock=0x1af;break;case 32:stock=0x1ad;break;}break;
            }
        }else switch(card){case 1:stock=0x199;break;case 2:stock=0x179;break;
            case 4:stock=0x034;break;case 8:stock=0x178;break;}
        assert(stock);
        uint32_t native=symbol("gMetatiles_General")+16*stock;
        for(unsigned q=0;q<4;q++)assert(lower[q]==core->busRead16(core,native+2*q));
        wpNativeDepthWords+=4;
    }
    if(!AtlasShoreArt50_Candidate(id)||(s&0xf0))return;
    u16 sem[9];
    for(int yy=-1;yy<=1;yy++)for(int xx=-1;xx<=1;xx++){
        unsigned e2,s2;assert(trRing(x+xx,y+yy,&e2,&s2));sem[(yy+1)*3+xx+1]=s2;
    }
    u8 waterMask,material=AtlasShore_Material(sem,wpGen,&waterMask);
    if(waterMask==255)return;
    unsigned start=512+(form==ATLAS_SEA?188:0);
    unsigned shape=core->busRead8(core,symbol("gAtlasNatureMaskIndex")+waterMask);
    if(id!=start+material*47+shape)return;
    uint32_t base=symbol("gAtlasNatureMetatiles");unsigned changed=0;
    unsigned fg[4];
    unsigned native=wpGen==50&&form==ATLAS_SEA?AtlasShoreArt50_NativeRole(waterMask):0;
    uint32_t general=symbol("gMetatiles_General");
    if(native)for(unsigned q=0;q<4;q++){
        unsigned old=core->busRead16(core,base+16*(id-512)+8+2*q);
        unsigned stock=core->busRead16(core,general+16*native+8+2*q);
        if(!!old!=!!stock||(stock&&((stock>>12)!=5||(stock&1023)<464||(stock&1023)>=474||
                                AtlasShoreArt50_QuarterMaterial(sem,q,material)!=1))){native=0;break;}
    }
    for(unsigned q=0;q<4;q++){
        unsigned word=core->busRead16(core,base+16*(id-512)+8+2*q);
        fg[q]=word;
        if(native&&word){
            fg[q]=core->busRead16(core,general+16*native+8+2*q);
            wpNativeShoreWords++;
            continue;
        }
        unsigned candidate=start+AtlasShoreArt50_QuarterMaterial(sem,q,material)*47+shape;
        if(wpGen==50&&word&&candidate!=id){
            if(!AtlasShoreArt50_Candidate(candidate))return;
            unsigned replacement=core->busRead16(core,base+16*(candidate-512)+8+2*q);
            if(!replacement)return;
            fg[q]=replacement;changed+=replacement!=word;
        }
    }
    // Surface ordinary covered water banks normally use middle. Split
    // native attributes use top instead, never different material.
    for(unsigned q=0;q<4;q++)assert((middle[q]==fg[q]&&!top[q])||(top[q]==fg[q]&&!middle[q]));
    wpMixedBanks+=changed>0;
}
static void wpShot(unsigned scene,const char *phase)
{
    char path[144];
    snprintf(path,sizeof(path),"build/atlas-emulator/g%u-water-polish-%02u-%s.ppm",wpGen,scene,phase);
    shot(path);
}
struct WpScene {unsigned sea,river,shallow,deep,rapid,edge,physical,semantic,art;};
static struct WpScene wpScene(unsigned scene,const char *phase)
{
    trWait();ltWaitPopup();frames(0,3);trWait();
    int x,y,lx,ly;trPosition(&x,&y,&lx,&ly);
    struct WpScene v={0};v.physical=v.semantic=v.art=2166136261u;
    uint32_t map=core->busRead32(core,trMap+8);
    for(int dy=-4;dy<=4;dy++)for(int dx=-6;dx<=6;dx++){
        unsigned e,s;assert(trRing(x+dx,y+dy,&e,&s));
        assert(e==core->busRead16(core,map+2*((ly+dy)*35+lx+dx)));
        unsigned form=s&3,role=hyRole(wpGen,e,s);
        v.sea+=form==ATLAS_SEA;v.river+=form==ATLAS_RIVER;
        if(role==4){assert(e&0xc00);v.rapid++;}
        unsigned depth=sbDistance(x+dx,y+dy);
        v.shallow+=depth&&depth<3;v.deep+=depth>=3;
        if(depth==1)v.edge++;
        v.physical=trHash(v.physical,(e&0x3c00)|((unsigned)sbWet(x+dx,y+dy)<<14)|(depth<<16));
        v.semantic=trHash(v.semantic,s);
        unsigned lower[4],middle[4],upper[4];
        hyLayers(lx+dx,ly+dy,3,lower);hyLayers(lx+dx,ly+dy,2,middle);hyLayers(lx+dx,ly+dy,1,upper);
        for(unsigned q=0;q<4;q++){
            v.art=trHash(v.art,lower[q]);v.art=trHash(v.art,middle[q]);v.art=trHash(v.art,upper[q]);
        }
        if(role==4)wpFlowArt(x+dx,y+dy,e,s,lower,middle);
        else wpWaterArt(x+dx,y+dy,e,s,lower,middle,upper);
    }
    printf("NATIVE WATER g%u scene%02u %s world=(%d,%d) swim=%u submerged=%u actual depth=%u sea=%u river=%u shallow=%u deep=%u rapid=%u edge=%u phys=%08x sem=%08x art=%08x\n",
        wpGen,scene,phase,x,y,core->busRead8(core,symbol("sSwimming")),!!core->busRead16(core,layerBreath),sbDistance(x,y),v.sea,v.river,v.shallow,v.deep,v.rapid,v.edge,v.physical,v.semantic,v.art);
    printf("NATIVE WATER art receipt cumulative rapidWords=%u terminals=%u nativeDepthWords=%u stockShoreWords=%u mixedBankCells=%u\n",wpRapidWords,wpRapidTerminals,wpNativeDepthWords,wpNativeShoreWords,wpMixedBanks);
    wpShot(scene,phase);
    return v;
}
static bool wpStep(unsigned d,int gx,int gy)
{
    for(unsigned i=0;i<4;i++){
        int x,y,lx,ly;trPosition(&x,&y,&lx,&ly);
        if(sbNativeStep(d,gx,gy,false))return true;
        int xx,yy;trPosition(&xx,&yy,&lx,&ly);
        if(xx!=x||yy!=y)return false;
        frames(0,80);trWait();
    }
    return false;
}
/* Pick a nearby naturally reachable dry step, then a shallow coast
 * tile and a physically diveable tile. The route choice uses physical
 * semantics only so both generations can replay the same exact site.
 * A shallow/deep contact at the endpoint is required for forced ascent. */
struct WpPath {unsigned n,dir[32];int x[33],y[33];};
static bool wpCoastPath(struct WpPath *p)
{
    int x,y,lx,ly;trPosition(&x,&y,&lx,&ly);
    unsigned e[1190]={0},s[1190]={0},dep[1190]={0};
    int parent[1190],dist[1190],queue[1190],head=0,tail=0,chosen=-1;
    unsigned key[1190],start=ly*35+lx;
    uint32_t map=core->busRead32(core,trMap+8);
    for(unsigned i=0;i<1190;i++){
        parent[i]=-1;e[i]=0xc00;
        if(abs((int)(i%35)-lx)>12||abs((int)(i/35)-ly)>11)continue;
        unsigned a,b;int gx=huntX(i%35),gy=huntY(i/35);
        if(trRing(gx,gy,&a,&b)&&a==core->busRead16(core,map+2*i)){
            e[i]=a;s[i]=b;dep[i]=sbDistance(gx,gy);
        }
    }
    assert(!(s[start]&3));parent[start]=start;dist[start]=0;queue[tail++]=start;
    while(head<tail){
        int at=queue[head++],xx=at%35,yy=at/35;
        if(dep[at]==3&&(s[at]&3)==ATLAS_SEA&&dep[parent[at]]==2&&!sbSolid(huntX(xx),huntY(yy))){chosen=at;break;}
        if(dist[at]>=24)continue;
        for(unsigned d=0;d<4;d++){
            int nx=xx+ttDx[d],ny=yy+ttDy[d];if(nx<0||nx>=35||ny<0||ny>=34)continue;
            int n=ny*35+nx;if(parent[n]>=0)continue;
            bool wet=dep[n]&&(s[n]&3)==ATLAS_SEA;
            bool dry=!(s[n]&3)&&!(e[n]&0xc00);
            if(!wet&&!dry)continue;
            if(dep[at]&&!wet)continue; // monotone walk -> swim route
            if(wet&&dep[n]>3)continue;
            if((e[n]>>12)&&(e[at]>>12)&&(e[n]>>12)!=(e[at]>>12))continue;
            parent[n]=at;dist[n]=dist[at]+1;key[n]=d;queue[tail++]=n;
        }
    }
    if(chosen<0)return false;
    p->n=dist[chosen];assert(p->n>=3&&p->n<32);
    for(int at=chosen,i=p->n;;at=parent[at],i--){
        p->x[i]=huntX(at%35);p->y[i]=huntY(at/35);
        if(!i)break;p->dir[i-1]=key[at];
    }
    assert(!dep[start]&&sbDistance(p->x[p->n-1],p->y[p->n-1])==2);
    return true;
}
/* Mixed ordinary dry/wet BFS to a genuine blocked rapid neighbor.
 * Candidate geometry is read-only and the exact path must be traversed
 * with controller inputs. A wet contact is valid, dry contact not required
 * if the native riverbank layout only offers upstream/downstream water. */
static bool wpRapidPath(struct WpPath *p,unsigned *contact)
{
    int x,y,lx,ly;trPosition(&x,&y,&lx,&ly);
    unsigned e[1190]={0},s[1190]={0},key[1190],start=ly*35+lx;
    bool open[1190]={0};int par[1190],dist[1190],queue[1190],head=0,tail=0,chosen=-1;
    uint32_t map=core->busRead32(core,trMap+8);
    unsigned nativeRapids=0;
    for(unsigned i=0;i<1190;i++){
        par[i]=-1;e[i]=0xc00;
        unsigned a,b;int gx=huntX(i%35),gy=huntY(i/35);
        if(!trRing(gx,gy,&a,&b)||a!=core->busRead16(core,map+2*i))continue;
        e[i]=a;s[i]=b;
        nativeRapids+=hyRole(wpGen,a,b)==4;
        open[i]=sbWet(gx,gy)||(!(b&3)&&!(a&0xc00));
    }
    par[start]=start;dist[start]=0;queue[tail++]=start;
    while(head<tail){
        int at=queue[head++],xx=at%35,yy=at/35;
        if(dist[at]>=24)continue;
        for(unsigned d=0;d<4;d++){
            int nx=xx+ttDx[d],ny=yy+ttDy[d];if(nx<0||nx>=35||ny<0||ny>=34)continue;
            int n=ny*35+nx;
            if(hyRole(wpGen,e[n],s[n])==4&&(e[n]&0xc00)){
                chosen=at;*contact=d;break;
            }
        }
        if(chosen>=0)break;
        for(unsigned d=0;d<4;d++){
            int nx=xx+ttDx[d],ny=yy+ttDy[d];if(nx<0||nx>=35||ny<0||ny>=34)continue;
            int n=ny*35+nx;if(par[n]>=0||!open[n])continue;
            if((e[n]>>12)&&(e[at]>>12)&&(e[n]>>12)!=(e[at]>>12))continue;
            par[n]=at;dist[n]=dist[at]+1;key[n]=d;queue[tail++]=n;
        }
    }
    printf("NATIVE WATER rapid-ready cells=%u reachable ordinary cells=%d path=%d\n",nativeRapids,tail,chosen>=0?dist[chosen]:-1);
    if(chosen<0)return false;
    p->n=dist[chosen];assert(p->n<32);
    for(int at=chosen,i=p->n;;at=par[at],i--){
        p->x[i]=huntX(at%35);p->y[i]=huntY(at/35);if(!i)break;
        p->dir[i-1]=key[at];
    }
    return true;
}
static bool wpRapid(void)
{
    for(unsigned visit=1;visit<=6;visit++){
        foodGeo(46);frames(0,240);trWait();
        if(core->busRead8(core,symbol("gAtlasGeoStatus"))!=1)continue;
        int x,y,lx,ly;trPosition(&x,&y,&lx,&ly);
        printf("NATIVE WATER rapid visit=%u landing=(%d,%d)\n",visit,x,y);
        struct WpPath p;unsigned d;
        if(!wpRapidPath(&p,&d))continue;
        struct WpScene landing=wpScene(1,"rapid-natural-landing");
        assert(landing.rapid&&landing.river);
        printf("NATIVE WATER rapid exact native path");
        for(unsigned i=0;i<=p.n;i++)printf(" (%d,%d)",p.x[i],p.y[i]);puts("");
        unsigned swum=0;
        for(unsigned i=1;i<=p.n;i++){
            assert(wpStep(p.dir[i-1],p.x[i],p.y[i]));
            swum+=!!core->busRead8(core,symbol("sSwimming"));
        }
        trPosition(&x,&y,&lx,&ly);assert(x==p.x[p.n]&&y==p.y[p.n]);
        bool swimming=!!core->busRead8(core,symbol("sSwimming"));
        unsigned e,s;assert(trRing(x+ttDx[d],y+ttDy[d],&e,&s));
        assert(hyRole(wpGen,e,s)==4&&(e&0xc00));
        struct WpScene scene=wpScene(2,swimming?"rapid-swim-stop":"rapid-dry-stop");
        assert(scene.rapid&&scene.river);wpFlowFrames();
        frames(ttKeys[d],60);frames(0,32);trWait();
        trPosition(&x,&y,&lx,&ly);
        assert(x==p.x[p.n]&&y==p.y[p.n]&&!!core->busRead8(core,symbol("sSwimming"))==swimming);
        printf("PASS g%u genuine blocked rapid held native %s at (%d,%d), solid rapid (%d,%d) entry=%04x semantic=%04x, route %u strides %u swimming\n",
               wpGen,swimming?"swimming":"walking",x,y,x+ttDx[d],y+ttDy[d],e,s,p.n,swum);
        for(unsigned i=p.n;i;i--)assert(wpStep(p.dir[i-1]^1,p.x[i-1],p.y[i-1]));
        assert(!core->busRead8(core,symbol("sSwimming")));
        if(!swum){
            // If pure dry approach was available, still prove actual
            // nearby ordinary river swimming using existing native test.
            assert(hySwim(wpGen,HY_ORDINARY));
        }
        return true;
    }
    return false;
}
static int waterPolishVisualTour(void)
{
    wpGen=core->busRead16(core,symbol("sAtlasGenerationVersion"));assert(wpGen==49||wpGen==50);
    sbGen=wpGen;sbSeed=core->busRead32(core,symbol("gAtlasWorldSeed"));
    assert(!core->busRead8(core,symbol("sAtlasHabitatFixtureMode")));trInit();
    layerRoam=symbol("sRoam");layerAttached=symbol("sAttached");layerBreath=symbol("sBreath");
    layerFault=symbol("sLayerFault");layerMap=trMap;layerUpdating=symbol("sWildlifeUpdating");layerCamera=symbol("sAtlasCameraUpdating");
    const char *part=getenv("ATLAS_WATER_POLISH_PART");
    bool rapid=part&&!strcmp(part,"rapid");
    assert(!part||rapid||!strcmp(part,"coast"));
    if(rapid){
        assert(sbSeed==1571784640u);
        assert(wpRapid());
        if(wpGen==50)assert(wpRapidWords&&wpRapidTerminals);
        printf("PASS Gen%u actual GEO rapid, native animated current, blocked held contact and ordinary river movement\n",wpGen);
        return 0;
    }
    struct WpPath p={0};bool found=false;
    for(unsigned visit=1;visit<=6;visit++){
        foodGeo(4);frames(0,240);trWait();
        if(core->busRead8(core,symbol("gAtlasGeoStatus"))!=1)continue;
        if(sbSeed==2928217779u){
            // Fixed explicit same-landmass route, independently sampled
            // on both generations: first two banks are not sandy; third
            // has stock sand edges and fourth permits full native dive.
            if(visit==3){
                int x,y,lx,ly;trPosition(&x,&y,&lx,&ly);
                assert(x==21524786&&y==1915160);
                wpScene(3,"coast-original-bank");continue;
            }
            if(visit<4)continue;
            assert(visit==4);
            int x,y,lx,ly;trPosition(&x,&y,&lx,&ly);
            assert(x==11408747&&y==2340755);
            p.n=7;
            for(unsigned i=0;i<=p.n;i++){
                p.x[i]=x-i;p.y[i]=y;
                if(i<p.n)p.dir[i]=1;
                assert(sbDistance(p.x[i],p.y[i])==(i<=4?0:i-4));
            }
            assert(!sbSolid(p.x[p.n],p.y[p.n]));
        }else{
            if(visit==1){wpScene(3,"coast-original-bank");continue;}
            if(!wpCoastPath(&p))continue;
        }
        printf("NATIVE WATER coast visit=%u seed=%u exact native route",visit,sbSeed);
        for(unsigned k=0;k<=p.n;k++)printf(" (%d,%d)",p.x[k],p.y[k]);puts("");
        found=true;break;
    }
    assert(found);
    struct WpScene dry=wpScene(4,"coast-dry");assert(dry.sea&&dry.edge);
    bool shallow=false;
    for(unsigned i=1;i<=p.n;i++){
        assert(wpStep(p.dir[i-1],p.x[i],p.y[i]));
        unsigned dep=sbDistance(p.x[i],p.y[i]);
        assert(!!core->busRead8(core,symbol("sSwimming"))==!!dep);
        if(dep==1&&!shallow){wpScene(5,"shallow-bank");assert(!sbDive(true));shallow=true;}
    }
    assert(shallow&&sbDistance(p.x[p.n],p.y[p.n])==3);
    struct WpScene deep=wpScene(6,"deep-boundary");assert(deep.shallow&&deep.deep);
    assert(sbDive(true));wpShot(7,"native-dive");
    unsigned d=p.dir[p.n-1]^1;assert(wpStep(d,p.x[p.n-1],p.y[p.n-1]));
    assert(!core->busRead16(core,layerBreath)&&core->busRead8(core,symbol("sSwimming")));
    assert(!sbDive(true));wpScene(8,"automatic-ascent");
    assert(wpStep(d^1,p.x[p.n],p.y[p.n]));
    assert(sbDive(true)&&sbDive(false));featureColdContinue(50);trWait();
    assert(core->busRead8(core,symbol("sSwimming"))&&!core->busRead16(core,layerBreath));
    wpScene(9,"cold-continue");assert(sbDive(true)&&sbDive(false));
    for(unsigned i=p.n;i;i--)assert(wpStep(p.dir[i-1]^1,p.x[i-1],p.y[i-1]));
    assert(!core->busRead8(core,symbol("sSwimming")));
    wpScene(10,"exact-dry-return");
    if(wpGen==50)assert(wpNativeDepthWords&&wpNativeShoreWords);
    printf("PASS Gen%u actual GEO coast, shallow descent refused, depth3 dive, forced ascent, native surface save/cold Continue/redive and exact dry return\n",wpGen);
    return 0;
}
