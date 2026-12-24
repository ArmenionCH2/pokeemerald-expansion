/* Generation 41 compact waterfall acceptance. Unlike the linked-terrain
 * historical witness, the complete hydraulic composition must occupy the
 * same physical camera viewport. Only normal GEO travel and controller
 * input are used; the observer never creates terrain or writes game RAM. */
struct WfScene { int left,y,width,rows; unsigned high,low; };

static unsigned wfCode(unsigned s)
{
    unsigned code=(s&3)==2?(s>>4)&15:0;
    // The Gen44 receiving-basin role is presentation on genuinely
    // swimmable river, just like ordinary water. Other reserved codes
    // are not silently masked away by the observer.
    if(code==8 && core->busRead16(core,symbol("sAtlasGenerationVersion"))>=44)return 0;
    return code;
}
static bool wfRead(int x,int y,unsigned *e,unsigned *s)
{
    int px,py,lx,ly;trPosition(&px,&py,&lx,&ly);
    lx+=huntDelta(x,px);ly+=y-py;
    return lx>=0 && lx<35 && ly>=0 && ly<34
        && trRing(x,y,e,s)
        && *e==core->busRead16(core,core->busRead32(core,trMap+8)+2*(ly*35+lx));
}
static bool wfWater(unsigned e,unsigned s)
{
    unsigned code=wfCode(s);
    return trWater(e) && (s&3)==2 && (code==0||code==7);
}
static bool wfWall(unsigned e,unsigned s)
{
    return (s&255)==0xe8 && ltWall(e,s);
}
static bool wfOpen(unsigned e,unsigned s){return wfWater(e,s)||(!(s&3)&&!(e&0xc00));}

// Measure actual connected water rows, rather than infer size from the
// generator's nominal width. All adjacent blocked side-wall cells and
// water continuity are verified against the ready ring AND native map.
static bool wfShoulder(unsigned e,unsigned s,bool elevated)
{
    return elevated ? (s&255)==0xd8 && (e&0xc00) && AtlasTiles_IsCliff(e&1023) : wfWall(e,s);
}
static bool wfShape(int left,int y,struct WfScene *scene,bool elevated)
{
    unsigned e,s;
    if(!wfRead(left,y,&e,&s)||wfCode(s)!=5)return false;
    if(!wfRead(left-1,y,&e,&s)||!wfShoulder(e,s,elevated))return false;
    int width=0;
    while(width<=5 && wfRead(left+width,y,&e,&s) && wfCode(s)==5)width++;
    if(width<3||width>4||!wfRead(left+width,y,&e,&s)||!wfShoulder(e,s,elevated))return false;
    int rows=1;
    while(rows<=4&&wfRead(left,y+rows,&e,&s)&&wfCode(s)==6)rows++;
    if(rows<3||rows>4)return false;
    if(!wfRead(left,y,&e,&s))return false;
    unsigned high=s>>8,low=high-(rows-1),receive=0;
    for(int row=-1;row<=rows+1;row++){
        if(row>=0&&row<rows){
            if(!wfRead(left-1,y+row,&e,&s)||!wfShoulder(e,s,elevated))return false;
            if(!wfRead(left+width,y+row,&e,&s)||!wfShoulder(e,s,elevated))return false;
        }
        for(int lane=0;lane<width;lane++){
            if(!wfRead(left+lane,y+row,&e,&s))return false;
            unsigned code=wfCode(s),h=s>>8;
            if(row>=0&&row<rows){
                if(code!=(row?6:5)||(e&0x3c00)!=0x3400||h+row!=high)return false;
            }else if(row==-1){
                if(!wfWater(e,s)||code||h<high)return false;
            }else if(row==rows){
                if(!wfWater(e,s)||code!=7||h!=low)return false;
            }else if(wfWater(e,s)&&!code&&h<=low)receive++;
        }
    }
    if(!receive)return false;
    *scene=(struct WfScene){left,y,width,rows,high,low};
    return true;
}

static bool wfFind(struct WfScene *scene,bool elevated)
{
    int x,y,lx,ly;trPosition(&x,&y,&lx,&ly);
    for(int dy=-9;dy<=7;dy++)for(int dx=-12;dx<=12;dx++)
        if(wfShape(x+dx,y+dy,scene,elevated))return true;
    printf("NATIVE compact search diagnostic player=(%d,%d)\n",x,y);
    for(int dy=-9;dy<=4;dy++){
        printf("%+3d ",dy);
        for(int dx=-12;dx<=12;dx++){
            unsigned e,s;
            if(!wfRead(x+dx,y+dy,&e,&s)){printf("? ");continue;}
            unsigned code=wfCode(s);
            char ch=code?'0'+code:wfWall(e,s)?'#':wfWater(e,s)?'~':(s&3)?'w':e&0xc00?'X':'.';
            printf("%c ",ch);
        }
        puts("");
    }
    return false;
}

// Both ordinary and receiving-shadow water are physically swimmable.
// Do not reuse the historical observer's "any hydraulic code blocks"
// shortcut; that would reject the new safe, non-hazardous toe.
static bool wfRouteKey(int gx,int gy,unsigned *nextDir)
{
    int x,y,lx,ly;trPosition(&x,&y,&lx,&ly);
    gx=lx+huntDelta(gx,x);gy=ly+gy-y;
    if(gx<0||gx>=35||gy<0||gy>=34)return false;
    unsigned maps[1190],sems[1190];
    int prev[1190],queue[1190],head=0,tail=0;
    unsigned dirs[1190];
    uint32_t map=core->busRead32(core,trMap+8);
    for(int i=0;i<1190;i++){
        maps[i]=0xc00;sems[i]=0;prev[i]=-1;
        unsigned e,s;
        if(trRing(huntX(i%35),huntY(i/35),&e,&s)&&e==core->busRead16(core,map+2*i))
        { maps[i]=e;sems[i]=s; }
    }
    int start=ly*35+lx,target=gy*35+gx;
    queue[tail++]=start;prev[start]=start;
    struct ActorView a=actors();
    while(head<tail){
        int at=queue[head++];
        if(at==target){
            if(at==start){*nextDir=4;return true;}
            while(prev[at]!=start)at=prev[at];
            *nextDir=dirs[at];return true;
        }
        for(unsigned d=0;d<4;d++){
            int nx=at%35+ttDx[d],ny=at/35+ttDy[d];
            if(nx<0||nx>=35||ny<0||ny>=34)continue;
            int n=ny*35+nx;
            if(prev[n]>=0||!wfOpen(maps[n],sems[n]))continue;
            if((maps[n]>>12)&&(maps[at]>>12)&&(maps[n]>>12)!=(maps[at]>>12))continue;
            if(at==start){
                bool occupied=false;
                for(unsigned k=0;k<3;k++)occupied|=(a.mask&(1u<<k))&&a.x[k]==nx&&a.y[k]==ny;
                if(occupied)continue;
            }
            prev[n]=at;dirs[n]=d;queue[tail++]=n;
        }
    }
    return false;
}
static bool wfRoute(int gx,int gy)
{
    unsigned stalled=0;
    for(unsigned attempt=0;attempt<80;attempt++){
        trWait();int x,y,lx,ly;trPosition(&x,&y,&lx,&ly);
        if(x==gx&&y==gy)return true;
        unsigned d;
        if(wfRouteKey(gx,gy,&d)&&d<4&&hyStep(d,x+ttDx[d],y+ttDy[d]))
            stalled=0;
        else { if(++stalled>8)return false;frames(0,45); }
    }
    return false;
}

static bool wfVisible(const struct WfScene *w,int x,int y)
{
    // Nominal settled camera: BG width exactly 15 metatiles, y pan 40
    // pixels leaves nine fully visible rows. wfPixelsVisible separately
    // proves the exact native camera offset at the photographed instant.
    return w->left-1>=x-7 && w->left+w->width<=x+7
        && w->y-1>=y-4 && w->y+w->rows+1<=y+4;
}
static void wfPixelsVisible(const struct WfScene *w)
{
    uint32_t save=core->busRead32(core,trSave),cam=symbol("sFieldCameraOffset");
    int x,y,lx,ly;trPosition(&x,&y,&lx,&ly);
    int px=core->busRead8(core,cam)+(int16_t)core->busRead16(core,symbol("sHorizontalCameraPan"));
    int py=core->busRead8(core,cam+1)+(int16_t)core->busRead16(core,symbol("sVerticalCameraPan"))+8;
    int tx=core->busRead8(core,cam+2)*8,ty=core->busRead8(core,cam+3)*8;
    int sx=(int16_t)core->busRead16(core,save),sy=(int16_t)core->busRead16(core,save+2);
    unsigned minX=240,maxX=0,minY=160,maxY=0;
    for(int row=-1;row<=w->rows+1;row++)
    for(int lane=-1;lane<=w->width;lane++){
        unsigned bx=((lx+w->left+lane-x-sx)*16+tx-px)&255;
        unsigned by=((ly+w->y+row-y-sy)*16+ty-py)&255;
        assert(bx+16<=240 && by+16<=160);
        if(bx<minX)minX=bx;if(bx+16>maxX)maxX=bx+16;
        if(by<minY)minY=by;if(by+16>maxY)maxY=by+16;
    }
    printf("NATIVE entire waterfall bounds [%u,%u)x[%u,%u) inside physical 240x160 display\n",minX,maxX,minY,maxY);
}

static bool wfViewpoint(const struct WfScene *w)
{
    int x,y,lx,ly;trPosition(&x,&y,&lx,&ly);
    int candidates[100][3],count=0;
    for(int cy=w->y+w->rows-3;cy<=w->y+3;cy++)
    for(int cx=w->left+w->width-7;cx<=w->left+6;cx++){
        unsigned e,s,d;
        if(!wfVisible(w,cx,cy)||!wfRead(cx,cy,&e,&s)||!wfOpen(e,s)
            ||!wfRouteKey(cx,cy,&d))continue;
        int score=abs(cx-(w->left+w->width/2))+abs(cy-(w->y+2));
        if(s&3)score+=15; // prefer a dry view with the entire pool unobscured
        assert(count<100);candidates[count][0]=cx;candidates[count][1]=cy;candidates[count++][2]=score;
    }
    for(int i=0;i<count;i++){
        int best=i;
        for(int j=i+1;j<count;j++)if(candidates[j][2]<candidates[best][2])best=j;
        for(int k=0;k<3;k++){int v=candidates[i][k];candidates[i][k]=candidates[best][k];candidates[best][k]=v;}
        if(wfRoute(candidates[i][0],candidates[i][1]))return true;
    }
    return false;
}

static unsigned wfMatchNative(int lx,int ly,const unsigned *ids,unsigned count)
{
    unsigned bottom[4],middle[4],top[4];hyLayers(lx,ly,3,bottom);hyLayers(lx,ly,2,middle);hyLayers(lx,ly,1,top);
    uint32_t native=symbol("gMetatiles_General");
    for(unsigned i=0;i<count;i++){
        bool match=true;
        for(unsigned q=0;q<4;q++){
            match&=bottom[q]==core->busRead16(core,native+16*ids[i]+2*q)
                &&middle[q]==core->busRead16(core,native+16*ids[i]+8+2*q)&&!top[q];
        }
        if(match)return ids[i];
    }
    return 0xffff;
}
static unsigned wfNativeMeta(int lx,int ly,const unsigned *ids,unsigned count)
{
    unsigned id=wfMatchNative(lx,ly,ids,count);if(id!=0xffff)return id;
    unsigned bottom[4],middle[4];hyLayers(lx,ly,3,bottom);hyLayers(lx,ly,2,middle);
    fprintf(stderr,"Compact waterfall non-native words at local %d,%d BG3=%04x/%04x/%04x/%04x BG2=%04x/%04x/%04x/%04x\n",
            lx,ly,bottom[0],bottom[1],bottom[2],bottom[3],middle[0],middle[1],middle[2],middle[3]);
    assert(!"Compact waterfall metatile did not match native General artwork");
    return 0xffff;
}

static void wfArt(const struct WfScene *w)
{
    int x,y,lx,ly;trPosition(&x,&y,&lx,&ly);
    assert(wfVisible(w,x,y));wfPixelsVisible(w);
    unsigned cornerMask=0;
    for(int row=-1;row<=w->rows+1;row++){
        for(int lane=0;lane<w->width;lane++){
            unsigned id;
            if(row==0)id=lane==0?0xbb:lane==w->width-1?0xbc:0xb3;
            else if(row<0||row>w->rows) {
                static const unsigned water[]={0x170,0x190,0x192};
                unsigned e,s;
                assert(wfRead(w->left+lane,w->y+row,&e,&s));
                if(row<0||wfWater(e,s))wfNativeMeta(lx+w->left+lane-x,ly+w->y+row-y,water,3);
                continue;
            }else if(row==w->rows)id=lane==0?0x02c:lane==w->width-1?0x03c:0x034;
            else id=0xb9;
            wfNativeMeta(lx+w->left+lane-x,ly+w->y+row-y,&id,1);
        }
        if(row<0||row>=w->rows)continue;
        unsigned cliff= row==0 ? 0x07c : row==w->rows-1 ? 0x091 : 0x0a9;
        for(int side=0;side<2;side++){
            int lane=side?w->width:-1;
            wfNativeMeta(lx+w->left+lane-x,ly+w->y+row-y,&cliff,1);
            cornerMask|=1u<<side;
        }
    }
    assert(cornerMask==3);
    printf("PASS full viewport natural compact waterfall: lip, both solid native flanks, %d face rows, ordinary shadowed toe, two surrounding blue pools at %d,%d, width=%d height=%d..%d\n",
        w->rows-1,w->left,w->y,w->width,w->low,w->high);
}

static void wfShot(const char *suffix)
{
    char path[128];
    unsigned gen=core->busRead16(core,symbol("sAtlasGenerationVersion"));
    snprintf(path,sizeof path,"build/atlas-emulator/g%u-%s-%u-%s.ppm",gen,
        gen>=43?"elevated-waterfall":"waterfall",core->busRead32(core,symbol("gAtlasWorldSeed")),suffix);
    shot(path);
}
static void wfAnimation(void)
{
    uint32_t linked[4];char name[72];
    for(unsigned i=0;i<4;i++){
        snprintf(name,sizeof(name),"gTilesetAnims_General_Waterfall_Frame%u",i);linked[i]=symbol(name);
    }
    uint32_t native=symbol("gTilesetPalettes_General"),unfaded=symbol("gPlttBufferUnfaded");
    unsigned exact=0;
    for(unsigned i=3*16;i<5*16;i++){
        unsigned v=core->busRead16(core,native+2*i);
        assert(core->busRead16(core,unfaded+2*i)==v);
        exact+=core->busRead16(core,0x05000000+2*i)==v;
    }
    unsigned tod=core->busRead8(core,symbol("gTimeOfDay")),hour=core->busRead8(core,symbol("gLocalTime")+2);
    int gamma=(int8_t)core->busRead8(core,symbol("gWeather")+512);
    printf("NATIVE daylight hour=%u timeOfDay=%u exact hardware palette=%u/32 weatherGamma=%d\n",hour,tod,exact,gamma);
    assert(tod==1); // daytime, not merely a wall-clock timestamp from the host
    if(!gamma)assert(exact==32); // original colors displayed in clear daylight
    unsigned mask=0;
    unsigned char actual[192],ref[192];
    for(unsigned t=0;t<100&&mask!=15;t++){
        frames(0,1);bytes(0x06000000+496*32,actual,sizeof actual);
        unsigned f;
        for(f=0;f<4;f++){
            bytes(linked[f],ref,sizeof ref);
            if(!memcmp(actual,ref,sizeof actual))break;
        }
        assert(f<4);
        if(!(mask&(1u<<f))){
            // Let a complete displayed frame use the matching live phase;
            // a last-instant VBlank DMA alone is not screenshot evidence.
            frames(0,2);bytes(0x06000000+496*32,actual,sizeof actual);
            if(!memcmp(actual,ref,sizeof actual)){
                snprintf(name,sizeof name,"phase-%u",f);wfShot(name);
                mask|=1u<<f;
            }
        }
    }
    assert(mask==15);
    printf("PASS all four original native waterfall animation phases photographed in real gameplay\n");
}

static bool wfBlocked(int x,int y,unsigned d,bool swimming)
{
    if(!wfRoute(x,y))return false;
    unsigned e,s;
    if(!wfRead(x+ttDx[d],y+ttDy[d],&e,&s)||(!wfWall(e,s)&&wfCode(s)!=6))return false;
    if(!!core->busRead8(core,symbol("sSwimming"))!=swimming)return false;
    frames(ttKeys[d],60);frames(0,32);trWait();
    int ax,ay,lx,ly;trPosition(&ax,&ay,&lx,&ly);
    assert(ax==x&&ay==y&&!!core->busRead8(core,symbol("sSwimming"))==swimming);
    return true;
}
static bool wfBankContact(const struct WfScene *w,int side)
{
    // Try actual dry walkable cells next to the appropriate real wall,
    // including its outer runs. Prefer foot contact to avoid clipping.
    for(int row=w->rows-1;row>=0;row--)for(int offset=1;offset<=7;offset++){
        int wx=side<0?w->left-offset:w->left+w->width-1+offset,wy=w->y+row;
        unsigned e,s;
        if(!wfRead(wx,wy,&e,&s)||!wfWall(e,s))continue;
        for(unsigned d=0;d<4;d++){
            int x=wx-ttDx[d],y=wy-ttDy[d];
            if(!wfRead(x,y,&e,&s)||(s&3)||(e&0xc00))continue;
            unsigned key;
            if(!wfRouteKey(x,y,&key))continue;
            if(wfBlocked(x,y,d,false)){
                ltWaitPopup();wfShot(side<0?"left-wall":"right-wall");
                printf("PASS physical controller cannot penetrate %s waterfall wall at %d,%d\n",side<0?"left":"right",wx,wy);
                return true;
            }
        }
    }
    return false;
}

static bool wfSwim(const struct WfScene *w)
{
    int center=w->left+w->width/2,toe=w->y+w->rows;
    if(!wfRoute(center,toe+1)||!core->busRead8(core,symbol("sSwimming")))return false;
    if(!hyStep(3,center,toe)||!core->busRead8(core,symbol("sSwimming")))return false;
    if(!wfBlocked(center,toe,3,true))return false;
    ltWaitPopup();wfShot("swimmer");
    assert(hyStep(2,center,toe+1)&&core->busRead8(core,symbol("sSwimming")));
    printf("PASS ordinary receiving water and shadowed toe are swimmable, real falling body blocks upstream stroke\n");
    return true;
}

static int waterfallVisualTour(void)
{
    assert(core->busRead16(core,symbol("sAtlasGenerationVersion"))==41);
    assert(!core->busRead8(core,symbol("sAtlasHabitatFixtureMode")));
    trInit();
    // The fixed RTC selects the deterministic New Game seed. mGBA's
    // virtual cartridge clock can reflect the host timezone (e.g. UTC+8),
    // so after creation advance that *external hardware clock* to local
    // noon. Normal native map load refreshes the clock and lighting;
    // never write a game palette, weather, save, or daylight variable.
    unsigned hour=core->busRead8(core,symbol("gLocalTime")+2);
    assert(hour<24);
    unsigned daylightAdvance=(12+24-hour)%24;
    core->rtc.value+=(int64_t)daylightAdvance*3600000;
    printf("NATIVE fixed seed retained, external RTC advanced %u hours from local hour %u for daytime capture\n",daylightAdvance,hour);
    for(unsigned visit=0;visit<12;visit++){
        foodGeo(45);
        if(core->busRead8(core,symbol("gAtlasGeoStatus"))!=1)continue;
        trWait();ltWaitPopup();
        struct WfScene w;
        if(!wfFind(&w,false)){
            printf("NOTE visit %u no complete compact fall in the ready native map\n",visit);
            continue;
        }
        printf("NATURAL compact waterfall visit=%u at %d,%d width=%d rows=%d\n",visit,w.left,w.y,w.width,w.rows);
        if(!wfViewpoint(&w)){
            printf("NOTE visit %u no reachable full viewport\n",visit);
            continue;
        }
        frames(0,64);ltWaitPopup();wfArt(&w);wfShot("full");
        wfAnimation();
        assert(wfBankContact(&w,-1) && wfBankContact(&w,1));
        assert(wfSwim(&w));
        printf("PASS g41 natural compact waterfall composition, native art, two actual blocked banks and receiving-pool swimming seed=%u\n",core->busRead32(core,symbol("gAtlasWorldSeed")));
        return 0;
    }
    fprintf(stderr,"No naturally reachable full compact-waterfall composition observed; not qualified.\n");
    return 3;
}
