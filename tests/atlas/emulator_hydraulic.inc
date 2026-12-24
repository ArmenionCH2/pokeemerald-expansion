/* Real GEO travel and native held movement, read-only map/semantic/VRAM
 * probes. Generation36 is the exact historical baseline; generation37
 * qualifies the authoritative hydraulic bits even when a bank's original
 * native metatile is ordinary water. No fixture writes or teleport hacks. */
static unsigned hyLegacyRole(unsigned e)
{
    unsigned id=e&1023;
    if(id>=288&&id<=291)return id-287;
    if(id>=292&&id<=321)return (id-292)%3+1;
    return 0;
}
static unsigned hyRole(unsigned gen,unsigned e,unsigned s)
{
    if((s&3)!=2)return 0;
    return gen>=37 ? (s>>4)&7 : hyLegacyRole(e);
}
static bool hyOrdinary(unsigned gen,unsigned e,unsigned s)
{
    return (s&3) && trWater(e) && !hyRole(gen,e,s);
}
static void hyLayers(int lx,int ly,unsigned bg,unsigned out[4])
{
    uint32_t save=core->busRead32(core,trSave),offset=symbol("sFieldCameraOffset");
    int xx=(lx-(int16_t)core->busRead16(core,save))*2;
    int yy=(ly-(int16_t)core->busRead16(core,save+2))*2;
    assert(xx>=0&&xx<32&&yy>=0&&yy<32);
    xx=(xx+core->busRead8(core,offset+2))%32;
    yy=(yy+core->busRead8(core,offset+3))%32;
    uint32_t ctrl=core->busRead16(core,0x04000008+2*bg);
    uint32_t hardware=0x06000000+((ctrl>>8)&31)*0x800;
    uint32_t buffer=core->busRead32(core,symbol(bg==1?"gOverworldTilemapBuffer_Bg1":bg==2?"gOverworldTilemapBuffer_Bg2":"gOverworldTilemapBuffer_Bg3"));
    for(unsigned q=0;q<4;q++){
        unsigned at=((yy+q/2)%32)*32+(xx+q%2)%32;
        out[q]=core->busRead16(core,hardware+2*at);
        assert(out[q]==core->busRead16(core,buffer+2*at));
    }
}
static unsigned hyArt(unsigned gen,unsigned e,unsigned role,int lx,int ly)
{
    unsigned id=e&1023, first=core->busRead16(core,symbol("gAtlasFlowFirst"));
    uint32_t definition=symbol(id<512?"gAtlasPrimaryMetatiles":"gAtlasNatureMetatiles")+(id%512)*16;
    unsigned bottom[4],middle[4],top[4];hyLayers(lx,ly,3,bottom);hyLayers(lx,ly,2,middle);hyLayers(lx,ly,1,top);
    unsigned bank=0;
    for(unsigned q=0;q<4;q++){
        unsigned lower=gen>=37?0x1000|(first+4*(role-1)+q):core->busRead16(core,definition+2*q);
        unsigned upper=core->busRead16(core,definition+8+2*q);
        assert(bottom[q]==lower && middle[q]==upper && !top[q]);
        assert((lower&1023)>=first&&(lower&1023)<first+16);
        bank+=upper!=0;
    }
    return bank;
}
static void hyFrames(unsigned gen,unsigned role)
{
    unsigned first=core->busRead16(core,symbol("gAtlasFlowFirst"));
    uint32_t glyphs=0x06000000+first*32;
    uint32_t linked=symbol(gen>=37?"gAtlasFlowFrames37":"gAtlasFlowFrames");
    unsigned mask=0,changes=0,previous=4;
    unsigned char actual[512],expected[512],prior[128]={0};
    for(unsigned i=0;i<48;i++){
        frames(0,1);bytes(glyphs,actual,sizeof(actual));
        unsigned match=4;
        for(unsigned f=0;f<4;f++){bytes(linked+512*f,expected,sizeof(expected));if(!memcmp(actual,expected,sizeof(actual))){match=f;break;}}
        assert(match<4);mask|=1u<<match;
        unsigned char *phase=actual+128*(role-1);
        if(previous!=4&&memcmp(prior,phase,128))changes++;
        memcpy(prior,phase,128);previous=match;
    }
    assert(mask==15&&changes>=2);
    printf("PASS actual native g%u hydraulic VRAM frames role=%u mask=%x changes=%u, every 512-byte live frame equals linked ROM\n",gen,role,mask,changes);
}
struct HyContact { int x,y,d; unsigned entry,semantic,role; int wetDirection; };
enum HyTarget {HY_BLOCKED,HY_FALLBACK,HY_ORDINARY,HY_OLD_RAPID_BANK,HY_WET_CONTACT};
static bool hyFind(unsigned gen,enum HyTarget target,struct HyContact *w)
{
    int x,y,lx,ly;trPosition(&x,&y,&lx,&ly);
    unsigned maps[1190]={0},sems[1190]={0};
    int seen[1190],dist[1190],queue[1190],head=0,tail=0;
    uint32_t map=core->busRead32(core,trMap+8);
    for(int i=0;i<1190;i++){
        int xx=i%35,yy=i/35;unsigned e,s;seen[i]=0;
        if(abs(xx-lx)>14 || abs(yy-ly)>14 || !trRing(huntX(xx),huntY(yy),&e,&s)
           ||e!=core->busRead16(core,map+2*i)){maps[i]=0xc00;continue;}
        maps[i]=e;sems[i]=s;
    }
    int start=ly*35+lx;seen[start]=1;dist[start]=0;queue[tail++]=start;
    while(head<tail){
        int at=queue[head++],px=at%35,py=at/35;
        unsigned e=maps[at],s=sems[at];
        for(unsigned d=0;d<4;d++){
            int xx=px+ttDx[d],yy=py+ttDy[d];if(xx<0||xx>=35||yy<0||yy>=34)continue;
            int next=yy*35+xx;unsigned n=maps[next],t=sems[next],r=hyRole(gen,n,t);
            bool match=target==HY_ORDINARY?hyOrdinary(gen,n,t):r!=0;
            if(target==HY_FALLBACK)match=match&&trWater(n)&&r==4;
            if(target==HY_BLOCKED)match=match&&!trWater(n);
            if(target==HY_OLD_RAPID_BANK){
                // Historical semantics had no hydraulic phase. Locate an
                // ordinary bank in the same contiguous river row as an
                // explicitly animated rapid. Source receipt records exact
                // geographic role independently of this native inference.
                match=false;
                if(hyOrdinary(gen,n,t) && (t&3)==2){
                    for(int sign=-1;sign<=1;sign+=2)for(int k=1;k<=6;k++){
                        int cx=xx+sign*k;if(cx<0||cx>=35)break;
                        int a=yy*35+cx;
                        if((sems[a]&3)!=2)break;
                        if(hyLegacyRole(maps[a])==4){match=true;break;}
                    }
                }
            }
            int wetDirection=-1;
            if(target==HY_WET_CONTACT){
                match=false;
                if(hyOrdinary(gen,n,t))for(int q=0;q<4;q++){
                    int ax=xx+ttDx[q],ay=yy+ttDy[q];
                    if(ax<0||ax>=35||ay<0||ay>=34)continue;
                    if(hyRole(gen,maps[ay*35+ax],sems[ay*35+ax])){match=true;wetDirection=q;break;}
                }
            }
            if(match){*w=(struct HyContact){huntX(px),huntY(py),(int)d,n,t,r,wetDirection};return true;}
            bool pass=!(n&0xc00)&&!((s|t)&3)&&(e>>12)==(n>>12);
            if(!pass||seen[next]||dist[at]>=12)continue;
            seen[next]=1;dist[next]=dist[at]+1;queue[tail++]=next;
        }
    }
    return false;
}
static bool hyReach(unsigned gen,enum HyTarget type,struct HyContact *w)
{
    if(!hyFind(gen,type,w)||!trWalkTo(w->x,w->y,80))return false;
    unsigned n,s;assert(trRing(w->x+ttDx[w->d],w->y+ttDy[w->d],&n,&s));
    assert(n==w->entry&&s==w->semantic);
    return !core->busRead8(core,symbol("sSwimming"));
}
static bool hyBlock(unsigned gen,enum HyTarget type,unsigned *bank)
{
    struct HyContact w;if(!hyReach(gen,type,&w))return false;
    int x,y,lx,ly;trPosition(&x,&y,&lx,&ly);assert(x==w.x&&y==w.y);
    *bank+=hyArt(gen,w.entry,w.role,lx+ttDx[w.d],ly+ttDy[w.d]);
    frames(ttKeys[w.d],60);frames(0,32);trWait();trPosition(&x,&y,&lx,&ly);
    assert(x==w.x&&y==w.y&&!core->busRead8(core,symbol("sSwimming")));
    char path[128];snprintf(path,sizeof(path),"build/atlas-emulator/g%u-hydraulic-blocked-%u.ppm",gen,w.role);shot(path);
    printf("PASS actual g%u held D-pad blocked hydraulic role=%u tile=%u ordinary-art=%u world=%d,%d flags=%04x\n",gen,w.role,w.entry&1023,trWater(w.entry),x+ttDx[w.d],y+ttDy[w.d],w.entry&0x3c00);
    return true;
}
static bool hyStep(unsigned d,int gx,int gy)
{
    trWait();
    int pos=localPosition(trSave);
    for(unsigned f=0;f<150 && localPosition(trSave)==pos;f++)frames(ttKeys[d],1);
    frames(0,44);trWait();int x,y,lx,ly;trPosition(&x,&y,&lx,&ly);
    return x==gx&&y==gy;
}
static bool hySwim(unsigned gen,enum HyTarget target)
{
    struct HyContact w;if(!hyReach(gen,target,&w))return false;
    if(!hyStep(w.d,w.x+ttDx[w.d],w.y+ttDy[w.d]))return false;
    bool wet=core->busRead8(core,symbol("sSwimming"));
    if(wet){char path[128];snprintf(path,sizeof(path),"build/atlas-emulator/g%u-hydraulic-ordinary-swim.ppm",gen);shot(path);}
    assert(hyStep(w.d^1,w.x,w.y)&&!core->busRead8(core,symbol("sSwimming")));
    if(wet)printf("PASS native g%u ordinary river bank entry swimming and exact dry return, role0 tile=%u world=%d,%d same-rapid-row=%u\n",gen,w.entry&1023,w.x+ttDx[w.d],w.y+ttDy[w.d],target==HY_OLD_RAPID_BANK);
    if(wet&&target==HY_OLD_RAPID_BANK)assert(w.x+ttDx[w.d]==15042096&&w.y+ttDy[w.d]==3404742&&w.entry%1024==536);
    return wet;
}
static bool hyWetBlock(unsigned gen)
{
    struct HyContact w;if(!hyReach(gen,HY_WET_CONTACT,&w))return false;
    int wx=w.x+ttDx[w.d],wy=w.y+ttDy[w.d],d=w.wetDirection;
    if(!hyStep(w.d,wx,wy))return false;
    bool wet=core->busRead8(core,symbol("sSwimming"));
    if(!wet){assert(hyStep(w.d^1,w.x,w.y));return false;}
    unsigned e,s;assert(trRing(wx+ttDx[d],wy+ttDy[d],&e,&s));assert(hyRole(gen,e,s));
    frames(ttKeys[d],60);frames(0,32);trWait();
    int x,y,lx,ly;trPosition(&x,&y,&lx,&ly);
    assert(x==wx&&y==wy&&core->busRead8(core,symbol("sSwimming")));
    char path[128];snprintf(path,sizeof(path),"build/atlas-emulator/g%u-hydraulic-wet-contact.ppm",gen);shot(path);
    assert(hyStep(w.d^1,w.x,w.y)&&!core->busRead8(core,symbol("sSwimming")));
    printf("PASS native g%u swimming against hydraulic role=%u tile=%u held stationary, exact dry return\n",gen,hyRole(gen,e,s),e&1023);
    return true;
}
/* Same physical old bank: from the new east-bank GEO landing, use ordinary
 * player keys across a verified safe upstream river row, then approach
 * the exact old rapid tile. This traverses native streaming boundaries
 * and proves that the same ordinary metatile ID is no longer swimmable. */
static bool hyMatchedOldBank(void)
{
    int x,y,lx,ly;
    if(!trWalkTo(15042141,3404742,80))return false;
    static const unsigned directions[]={3,1,2},steps[]={2,46,2};
    unsigned moved=0,swum=0;
    for(unsigned segment=0;segment<3;segment++)for(unsigned i=0;i<steps[segment];i++){
        unsigned d=directions[segment];trPosition(&x,&y,&lx,&ly);
        int gx=x+ttDx[d],gy=y+ttDy[d];
        bool reached=false;
        for(unsigned retry=0;retry<3;retry++){
            if(hyStep(d,gx,gy)){reached=true;break;}
            int ax,ay;trPosition(&ax,&ay,&lx,&ly);if(ax!=x||ay!=y)return false;
            frames(0,120);trWait();
        }
        if(!reached)return false;
        moved++;swum+=!!core->busRead8(core,symbol("sSwimming"));
    }
    trPosition(&x,&y,&lx,&ly);
    assert(x==15042095&&y==3404742&&moved==50&&swum&& !core->busRead8(core,symbol("sSwimming")));
    unsigned e,s;assert(trRing(x+1,y,&e,&s));
    assert(e%1024==536&&hyRole(37,e,s)==4&&((e&0x3c00)==0x3400));
    assert(hyArt(37,e,4,lx+1,ly));
    frames(ttKeys[0],60);frames(0,32);trWait();trPosition(&x,&y,&lx,&ly);
    assert(x==15042095&&y==3404742&&!core->busRead8(core,symbol("sSwimming")));
    shot("build/atlas-emulator/g37-hydraulic-matched-old-bank.ppm");
    printf("PASS actual matched g37 old ordinary-art tile536, world=15042096,3404742 semantic=%04x, held blocked after %u native travel steps (%u swimming)\n",s,moved,swum);
    return true;
}
static unsigned hyScene(unsigned gen,unsigned type,unsigned visit,unsigned *fallback,unsigned *bank,unsigned *chains)
{
    trWait();int x,y,lx,ly;trPosition(&x,&y,&lx,&ly);
    unsigned mask=0,phase[5]={0},min=255,max=0,normal=0,water=0,native=0;
    uint32_t map=core->busRead32(core,trMap+8);
    // Only wholly visible screen metatiles; camera buffer next strip is not
    // a proof of visible native art. The same map source must agree with ring.
    for(int dy=-4;dy<=4;dy++)for(int dx=-6;dx<=6;dx++){
        unsigned e,s;assert(trRing(x+dx,y+dy,&e,&s));
        assert(e==core->busRead16(core,map+2*((ly+dy)*35+lx+dx)));
        water+=!!(s&3);normal+=hyOrdinary(gen,e,s);
        unsigned r=hyRole(gen,e,s);if(!r)continue;
        assert((e&0xc00)&&r<=4);
        mask|=1u<<(r-1);phase[r]++;native++;
        *fallback+=trWater(e);*bank+=hyArt(gen,e,r,lx+dx,ly+dy);
        unsigned h=s>>8;if(h<min)min=h;if(h>max)max=h;
    }
    // Search ready visible columns for a connecting physical cascade chain.
    for(int dx=-6;dx<=6;dx++)for(int dy=-4;dy<=4;dy++){
        unsigned n=type==45?(gen>=37?5:3):(gen>=37?3:1),old=256,good=1,top=0,bottom=0;
        for(unsigned i=0;i<n;i++){
            if(dy+(int)i>4){good=0;break;}
            unsigned e,s;assert(trRing(x+dx,y+dy+i,&e,&s));
            unsigned r=hyRole(gen,e,s),height=s>>8;
            unsigned need=type==46?4:i==0?1:i+1==n?3:2;
            if(r!=need || height>old || (gen>=37&&i&&old!=height+1)){good=0;break;}
            if(!i)top=height;bottom=height;old=height;
        }
        if(good && gen>=37){
            unsigned e,s;
            if(dy-1<-4||dy+(int)n>4||!trRing(x+dx,y+dy-1,&e,&s)||!hyOrdinary(gen,e,s)||s>>8!=top)good=0;
            if(good && (!trRing(x+dx,y+dy+n,&e,&s)||!hyOrdinary(gen,e,s)||s>>8!=bottom))good=0;
        }
        if(good){(*chains)++;printf("NATIVE g%u %s connected column world=%d,%d rows=%u height=%u->%u\n",gen,type==45?"waterfall":"rapid",x+dx,y+dy,n,top,bottom);}
    }
    char path[128];snprintf(path,sizeof(path),"build/atlas-emulator/g%u-hydraulic-%u-%u.ppm",gen,type,visit);shot(path);
    printf("NATIVE g%u %s visit=%u world=%d,%d roles=%x phase=%u/%u/%u/%u height=%u..%u visible=%u water=%u ordinary=%u fallback cumulative=%u bank words cumulative=%u\n",gen,type==45?"waterfall":"rapid",visit,x,y,mask,phase[1],phase[2],phase[3],phase[4],min,max,native,water,normal,*fallback,*bank);
    return mask;
}
static int hydraulicVisualTour(void)
{
    unsigned gen=core->busRead16(core,symbol("sAtlasGenerationVersion"));
    assert(gen==36||gen==37);
    assert(core->busRead32(core,symbol("gAtlasWorldSeed"))==2928217779u);
    trInit();
    unsigned bank=0,fallback=0,fallChains=0,rapidChains=0,mask=0;
    bool solid=false,bankBlocked=false,swim=false,oldRapid=false,wetBlock=false;
    for(unsigned type=45;type<=46;type++){
        for(unsigned visit=0;visit<4;visit++){
            foodGeo(type);frames(0,180);
            if(core->busRead8(core,symbol("gAtlasGeoStatus"))!=1)continue;
            unsigned roles=hyScene(gen,type,visit,&fallback,&bank,type==45?&fallChains:&rapidChains);mask|=roles;
            if(roles&(type==45?2:8))hyFrames(gen,type==45?2:4);
            if(!solid)solid=hyBlock(gen,HY_BLOCKED,&bank);
            if(gen>=37&&!bankBlocked)bankBlocked=hyBlock(gen,HY_FALLBACK,&bank);
            if(!swim)swim=hySwim(gen,HY_ORDINARY);
            if(!wetBlock)wetBlock=hyWetBlock(gen);
            if(gen==36&&type==46&&!oldRapid)oldRapid=hySwim(gen,HY_OLD_RAPID_BANK);
            if((type==45?fallChains:rapidChains)&&solid&&swim&&wetBlock&&(gen<37||bankBlocked))break;
        }
    }
    assert(mask==15&&fallChains&&rapidChains&&solid&&swim&&bank&&wetBlock);
    if(gen>=37)assert(fallback&&bankBlocked);
    printf("PASS generation%u native hydraulic mask=%x waterfalls=%u rapids=%u animated bank words=%u ordinary-art hydraulic=%u blocked=%u bank blocked=%u valid ordinary swim=%u\n",gen,mask,fallChains,rapidChains,bank,fallback,solid,bankBlocked,swim);
    if(gen==37)assert(hyMatchedOldBank());
    if(gen==36){assert(oldRapid);printf("Historical ordinary rapid row bank entry observed=%u\n",oldRapid);}
    return 0;
}
