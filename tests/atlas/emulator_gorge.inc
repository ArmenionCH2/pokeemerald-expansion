/* Terrain-first generation42 witness. Ordinary GEO travel and physical
 * controller input only. The old compact waterfall screenshot is not
 * evidence for a genuine valley: qualify the larger dry terrain, its
 * actual native walls and an uphill/downhill route before water art. */
#define GG_W 35
#define GG_H 34
#define GG_N (GG_W*GG_H)
struct GgCell { unsigned e,s;bool ready; };
struct GgGrid { struct GgCell cells[GG_N];int lx,ly,x,y; };
struct GgSide { int bench,wall,upper;unsigned low,high,component,span,upperMass; };
struct GgSection { int left,right,row;unsigned axis;struct GgSide side[2]; };
struct GgRoute { unsigned steps,up,down,tierChanges,maxStep;int initial,final;u8 directions[160]; };

static void ggLoad(struct GgGrid *g)
{
    trWait();trPosition(&g->x,&g->y,&g->lx,&g->ly);
    uint32_t map=core->busRead32(core,trMap+8);
    for(int i=0;i<GG_N;i++){
        unsigned e,s;
        bool ready=trRing(huntX(i%GG_W),huntY(i/GG_W),&e,&s)&&e==core->busRead16(core,map+2*i);
        g->cells[i]=(struct GgCell){ready?e:0xc00,ready?s:0,ready};
    }
}
static int ggIndex(int x,int y){return x<0||x>=GG_W||y<0||y>=GG_H?-1:y*GG_W+x;}
static int ggAcross(unsigned axis,int across,int along){return axis?ggIndex(along,across):ggIndex(across,along);}
static int ggAlong(unsigned axis,int i){return axis?i%GG_W:i/GG_W;}
static int ggWorldIndex(const struct GgGrid *g,int x,int y){return ggIndex(g->lx+huntDelta(x,g->x),g->ly+y-g->y);}
static bool ggDry(const struct GgGrid *g,int i)
{
    return i>=0&&g->cells[i].ready&&!(g->cells[i].s&3)&&!(g->cells[i].e&0xc00);
}
static bool ggWet(const struct GgGrid *g,int i)
{
    return i>=0&&g->cells[i].ready&&wfWater(g->cells[i].e,g->cells[i].s)&&!wfCode(g->cells[i].s);
}
static bool ggWall(const struct GgGrid *g,int i)
{
    return i>=0&&g->cells[i].ready&&!(g->cells[i].s&3)&&(g->cells[i].e&0xc00)
        &&AtlasTiles_IsCliff(g->cells[i].e&1023);
}
static bool ggGorgeWall(const struct GgGrid *g,int i)
{
    return ggWall(g,i)&&(g->cells[i].s&255)==0xd8;
}
static unsigned ggHeight(const struct GgGrid *g,int i){assert(i>=0);return g->cells[i].s>>8;}

/* Independent connected physical cliff proof, not a camera-only outline.
 * Follow actual native blocked tiles beyond one falling-face footprint. */
static void ggComponent(const struct GgGrid *g,int start,unsigned axis,unsigned *count,unsigned *span)
{
    bool seen[GG_N]={0};int q[GG_N],head=0,tail=0,low=GG_H,high=0;
    assert(ggGorgeWall(g,start));q[tail++]=start;seen[start]=true;
    while(head<tail){
        int at=q[head++],x=at%GG_W,y=at/GG_W;
        int longitudinal=ggAlong(axis,at);
        if(longitudinal<low)low=longitudinal;if(longitudinal>high)high=longitudinal;
        for(unsigned d=0;d<4;d++){
            int n=ggIndex(x+ttDx[d],y+ttDy[d]);if(n<0||seen[n]||!ggGorgeWall(g,n))continue;
            seen[n]=true;q[tail++]=n;
        }
    }
    *count=tail;*span=high-low+1;
}

static unsigned ggUpperMass(const struct GgGrid *g,int start,unsigned minimum)
{
    bool seen[GG_N]={0};int queue[GG_N],head=0,tail=0;
    int minX=GG_W,maxX=0,minY=GG_H,maxY=0;
    queue[tail++]=start;seen[start]=true;
    while(head<tail){
        int at=queue[head++],x=at%GG_W,y=at/GG_W;
        if(x<minX)minX=x;if(x>maxX)maxX=x;if(y<minY)minY=y;if(y>maxY)maxY=y;
        for(unsigned d=0;d<4;d++){
            int n=ggIndex(x+ttDx[d],y+ttDy[d]);
            if(n<0||seen[n]||!g->cells[n].ready||(g->cells[n].s&3)||ggGorgeWall(g,n)
                ||ggHeight(g,n)<minimum)continue;
            seen[n]=true;queue[tail++]=n;
        }
    }
    // Connected high dry landscape, including physically present cover,
    // but excluding the engineered solid valley-contact wall itself.
    return maxX-minX>=2&&maxY-minY>=2?(unsigned)tail:0;
}
static unsigned ggRiverSpan(const struct GgGrid *g,int start,unsigned axis)
{
    bool seen[GG_N]={0};int queue[GG_N],head=0,tail=0,low=GG_H,high=0;
    queue[tail++]=start;seen[start]=true;
    while(head<tail){
        int at=queue[head++],x=at%GG_W,y=at/GG_W;
        int longitudinal=ggAlong(axis,at);
        if(longitudinal<low)low=longitudinal;if(longitudinal>high)high=longitudinal;
        for(unsigned d=0;d<4;d++){
            int n=ggIndex(x+ttDx[d],y+ttDy[d]);
            if(n<0||seen[n]||!ggWet(g,n))continue;
            seen[n]=true;queue[tail++]=n;
        }
    }
    return high-low+1;
}

static bool ggSection(const struct GgGrid *g,int x,int row,unsigned axis,struct GgSection *w)
{
    if(!ggWet(g,ggAcross(axis,x,row)))return false;
    int left=x,right=x;while(ggWet(g,ggAcross(axis,left-1,row)))left--;
    while(ggWet(g,ggAcross(axis,right+1,row)))right++;
    if(right-left+1<2||right-left+1>6||ggRiverSpan(g,ggAcross(axis,x,row),axis)<12)return false;
    *w=(struct GgSection){.left=left,.right=right,.row=row,.axis=axis};
    for(unsigned side=0;side<2;side++){
        int sign=side?1:-1,edge=side?right:left,bank=edge+sign;
        int bench=ggAcross(axis,bank,row);
        // Physical dry bench must actually touch the water. Its lower
        // elevation, rather than the grass/moisture art, establishes it.
        if(!ggDry(g,bench))return false;
        int n=bench,we=ggAcross(axis,bank+sign,row);
        unsigned count=1;
        while(count<5&&ggDry(g,we)){
            n=we;bank+=sign;we=ggAcross(axis,bank+sign,row);count++;
        }
        if(!ggGorgeWall(g,we))return false;
        unsigned low=ggHeight(g,n),wetHeight=ggHeight(g,ggAcross(axis,edge,row));
        if(low<wetHeight||low>wetHeight+5)return false;
        if(ggHeight(g,we)<low+5)return false;
        int upper=-1;
        for(int distance=2;distance<=12;distance++){
            int p=ggAcross(axis,bank+sign*distance,row);
            if(p<0||!g->cells[p].ready)break;
            if(ggWet(g,p))break;
            if(ggDry(g,p)&&ggHeight(g,p)>=low+7){upper=p;break;}
        }
        if(upper<0)return false;
        unsigned component,span;ggComponent(g,we,axis,&component,&span);
        // Unlike a 3–4-row curtain stamp, each wall extends at least
        // six longitudinal rows as one continuous physical component.
        unsigned mass=ggUpperMass(g,upper,low+6);
        if(component<8||span<6||mass<20)return false;
        w->side[side]=(struct GgSide){n,we,upper,low,ggHeight(g,upper),component,span,mass};
    }
    return true;
}

/* Forecast a dry route with the same native collision/elevation gate as
 * actual walking. Never use geographic travel to jump to the upper shelf. */
static bool ggDryKey(const struct GgGrid *g,int start,int target,unsigned *direction,bool actorGate)
{
    if(!ggDry(g,start)||!ggDry(g,target))return false;
    int prev[GG_N],queue[GG_N],head=0,tail=0;unsigned dir[GG_N];
    for(int i=0;i<GG_N;i++)prev[i]=-1;
    prev[start]=start;queue[tail++]=start;
    struct ActorView a=actors();
    while(head<tail){
        int at=queue[head++];
        if(at==target){
            if(at==start){*direction=4;return true;}
            while(prev[at]!=start)at=prev[at];
            *direction=dir[at];return true;
        }
        int x=at%GG_W,y=at/GG_W;
        for(unsigned d=0;d<4;d++){
            int xx=x+ttDx[d],yy=y+ttDy[d],n=ggIndex(xx,yy);
            if(n<0||prev[n]>=0||!ggDry(g,n))continue;
            // Legitimate walkable steps should use the gorge's bounded
            // three-ordinal-unit ramp, not an implausible cliff shortcut.
            if(abs((int)ggHeight(g,n)-(int)ggHeight(g,at))>3)continue;
            unsigned e=g->cells[at].e,f=g->cells[n].e;
            if((e>>12)&&(f>>12)&&(e>>12)!=(f>>12))continue;
            if(actorGate&&at==start){
                bool blocked=false;
                for(unsigned k=0;k<3;k++)blocked|=(a.mask&(1u<<k))&&a.x[k]==xx&&a.y[k]==yy;
                if(blocked)continue;
            }
            prev[n]=at;dir[n]=d;queue[tail++]=n;
        }
    }
    return false;
}

static bool ggChoose(const struct GgGrid *g,struct GgSection *chosen,unsigned *chosenSide)
{
    int best=999,start=g->ly*GG_W+g->lx;
    // Look throughout the actual ready native map, not outside or below it.
    // Prefer the cross-section nearest the safe GEO landing and whose real
    // dry lower/upper cells are linked by a passable same-scene route.
    for(unsigned axis=0;axis<2;axis++)
    for(int y=3;y<(axis?GG_W:GG_H)-3;y++)for(int x=2;x<(axis?GG_H:GG_W)-2;x++){
        if(!ggWet(g,ggAcross(axis,x,y))||ggWet(g,ggAcross(axis,x-1,y)))continue;
        struct GgSection w;if(!ggSection(g,x,y,axis,&w))continue;
        unsigned d;
        for(unsigned side=0;side<2;side++){
            if(!ggDryKey(g,start,w.side[side].bench,&d,false)
                ||!ggDryKey(g,w.side[side].bench,w.side[side].upper,&d,false))continue;
            int score=abs(w.side[side].bench%GG_W-g->lx)+abs(w.side[side].bench/GG_W-g->ly)+axis*2;
            if(score<best){best=score;*chosen=w;*chosenSide=side;}
        }
    }
    return best!=999;
}

static void ggShot(const char *suffix)
{
    ltWaitPopup();
    assert(core->busRead8(core,symbol("gTimeOfDay"))==1);
    char path[128];
    snprintf(path,sizeof path,"build/atlas-emulator/g42-gorge-%u-%s.ppm",core->busRead32(core,symbol("gAtlasWorldSeed")),suffix);
    shot(path);
}

static bool ggWitnessStep(const struct GgGrid *g,unsigned d,struct GgRoute *r,bool captureRamp)
{
    int here=g->ly*GG_W+g->lx,dest=ggIndex(g->lx+ttDx[d],g->ly+ttDy[d]);
    if(!ggDry(g,here)||!ggDry(g,dest))return false;
    unsigned prior=g->cells[here].s,next=g->cells[dest].s;
    int delta=(int)(next>>8)-(int)(prior>>8);
    if(abs(delta)>3)return false;
    struct TtMotion m;
    if(!ttStep(d,&m)){
        int x,y,lx,ly;trPosition(&x,&y,&lx,&ly);
        // Never record a route containing an unobserved displacement.
        assert(x==g->x&&y==g->y);
        return false;
    }
    unsigned movedEntry,movedSemantic;
    assert(wfRead(g->x+ttDx[d],g->y+ttDy[d],&movedEntry,&movedSemantic)
        &&movedEntry==g->cells[dest].e&&movedSemantic==next);
    assert(r->steps<sizeof r->directions);r->directions[r->steps++]=d;
    r->tierChanges+=!!((prior^next)&0x70);
    if((unsigned)abs(delta)>r->maxStep)r->maxStep=abs(delta);
    // As in the existing native dune observer, only ascent owns the
    // 27-tick timer; descending strides are normal-speed but have the
    // real distinct downward sprite dip. Neither is an inferred grade.
    bool ascent=m.climbFinished&&m.minimum==-4&&m.maximum==1;
    bool descent=!m.climbFinished&&m.minimum==-1&&m.maximum==3;
    if(m.climbFinished)assert(ascent);
    if(ascent||descent){
        assert(ascent?delta>=0:delta<=0);
        if(ascent&&delta>0){
            r->up++;if(captureRamp&&r->up==1)ggShot("ramp");
        }
        if(descent&&delta<0)r->down++;
        printf("NATIVE gorge %s %u height %u->%u tiers %u->%u sprite=%d..%d ascentTimer=%u\n",
            ascent?"uphill":"downhill",r->steps,prior>>8,next>>8,(prior>>4)&7,(next>>4)&7,m.minimum,m.maximum,m.climbFinished);
    }
    return true;
}

static bool ggDryRoute(int gx,int gy,struct GgRoute *r,bool captureRamp)
{
    unsigned stalled=0;struct GgGrid g;ggLoad(&g);
    int here=g.ly*GG_W+g.lx;
    if(!ggDry(&g,here)||core->busRead8(core,symbol("sSwimming")))return false;
    *r=(struct GgRoute){.initial=(int)ggHeight(&g,here)};
    for(unsigned n=0;n<160;n++){
        ggLoad(&g);here=g.ly*GG_W+g.lx;
        if(g.x==gx&&g.y==gy){r->final=(int)ggHeight(&g,here);return true;}
        int target=ggWorldIndex(&g,gx,gy);unsigned d;
        if(ggDryKey(&g,here,target,&d,true)&&d<4&&ggWitnessStep(&g,d,r,captureRamp))stalled=0;
        else {if(++stalled>8)return false;frames(0,60);}
    }
    return false;
}

/* Revisit the exact successful ascent path in reverse. A second newly
 * planned shortcut can hit a different contour, and would not establish
 * that the real demonstrated passage works in both directions. */
static bool ggReverse(const struct GgRoute *up,struct GgRoute *down,int gx,int gy)
{
    struct GgGrid g;ggLoad(&g);
    *down=(struct GgRoute){.initial=(int)ggHeight(&g,g.ly*GG_W+g.lx)};
    for(unsigned n=up->steps;n;n--){
        unsigned d=up->directions[n-1]^1;
        bool moved=false;
        for(unsigned retry=0;retry<4&&!moved;retry++){
            ggLoad(&g);moved=ggWitnessStep(&g,d,down,false);
            if(!moved)frames(0,60);
        }
        if(!moved){
            printf("NATIVE reverse failed step %u at (%d,%d) direction=%u\n",down->steps,g.x,g.y,d);
            return false;
        }
    }
    ggLoad(&g);down->final=(int)ggHeight(&g,g.ly*GG_W+g.lx);
    printf("NATIVE exact reverse finished at %d,%d expected %d,%d steps=%u climbUp=%u climbDown=%u height=%d->%d\n",
           g.x,g.y,gx,gy,down->steps,down->up,down->down,down->initial,down->final);
    return g.x==gx&&g.y==gy;
}

static bool ggSwimNear(int wx,int wy)
{
    // Ford water is physically traversable without the swim silhouette.
    // A true river witness may contain one; find a nearby actual ordinary
    // water position and verify the native swimming state, not the ID.
    for(int radius=0;radius<=4;radius++)for(int dy=-radius;dy<=radius;dy++)
    for(int dx=-radius;dx<=radius;dx++){
        if(abs(dx)+abs(dy)!=radius)continue;
        unsigned e,s;
        if(!wfRead(wx+dx,wy+dy,&e,&s)||!wfWater(e,s)||wfCode(s))continue;
        if(wfRoute(wx+dx,wy+dy)&&core->busRead8(core,symbol("sSwimming"))){
            printf("NATIVE ordinary gorge river swimming at %d,%d, offset from section center=%d,%d\n",wx+dx,wy+dy,dx,dy);
            return true;
        }
    }
    return false;
}

/* Strict hardware-screen proof for the longitudinal cliff return tiles.
 * The physical cliff entries stay in the Atlas catalog; the renderer
 * composes General's native face words on the proper lower floor. */
static bool ggVisibleCell(int lx,int ly)
{
    uint32_t save=core->busRead32(core,trSave),cam=symbol("sFieldCameraOffset");
    int px=core->busRead8(core,cam)+(int16_t)core->busRead16(core,symbol("sHorizontalCameraPan"));
    int py=core->busRead8(core,cam+1)+(int16_t)core->busRead16(core,symbol("sVerticalCameraPan"))+8;
    int tx=core->busRead8(core,cam+2)*8,ty=core->busRead8(core,cam+3)*8;
    int sx=(int16_t)core->busRead16(core,save),sy=(int16_t)core->busRead16(core,save+2);
    // Modulo is only valid for the currently drawn 16×16 metatile
    // block. An offscreen local entry must not alias an onscreen glyph.
    if(lx-sx<0||lx-sx>=16||ly-sy<0||ly-sy>=16)return false;
    unsigned bx=((lx-sx)*16+tx-px)&255,by=((ly-sy)*16+ty-py)&255;
    return bx+16<=240&&by+16<=160;
}
static bool ggNativeReturn(int lx,int ly,unsigned side,unsigned material,unsigned axis)
{
    // East/west longitudinal returns, and ordinary south/front/corners
    // for a gorge whose retained carrier flows primarily east/west.
    static const unsigned ids[2][2][7]={
        {{0x072,0x075,0x07a,0x07d,0x08a,0x092,0x074},{0x070,0x073,0x078,0x07b,0x088,0x090,0x089}},
        {{0x079,0x07c,0x0a9,0x091,0x074,0x089,0x07d},{0x079,0x07c,0x0a9,0x091,0x074,0x089,0x07b}}
    };
    uint32_t native=symbol("gMetatiles_General");
    unsigned lower[4],middle[4],top[4];
    hyLayers(lx,ly,3,lower);hyLayers(lx,ly,2,middle);hyLayers(lx,ly,1,top);
    for(unsigned i=0;i<7;i++){
        unsigned id=ids[axis][side][i];bool stock=true,composed=material>=2;
        uint32_t floor=material==2?symbol("gAtlasPrimaryMetatiles")+16*ATLAS_ROCK_FLOOR_FIRST:
            material==3?symbol("gAtlasNatureMetatiles")+16*(ATLAS_NATURE_SNOW_FIRST-512):0;
        for(unsigned q=0;q<4;q++){
            bool same=middle[q]==core->busRead16(core,native+16*id+8+2*q)&&!top[q];
            stock&=same&&lower[q]==core->busRead16(core,native+16*id+2*q);
            composed&=same&&floor&&lower[q]==core->busRead16(core,floor+2*q);
        }
        if(stock||composed)return true;
    }
    return false;
}
static bool ggPhysicalArt(int lx,int ly,unsigned e)
{
    unsigned id=e&1023;
    uint32_t def=symbol(id<512?"gAtlasPrimaryMetatiles":"gAtlasNatureMetatiles")+16*(id%512);
    unsigned b[4],m[4],t[4];hyLayers(lx,ly,3,b);hyLayers(lx,ly,2,m);hyLayers(lx,ly,1,t);
    for(unsigned q=0;q<4;q++)if(b[q]!=core->busRead16(core,def+2*q)||m[q]!=core->busRead16(core,def+8+2*q)||t[q])return false;
    return true;
}
struct GgArtReceipt { unsigned seen[2],matched[2],back[2]; };
static void ggArtProof(unsigned axis,struct GgArtReceipt *receipt)
{
    struct GgGrid g;ggLoad(&g);unsigned seen[2]={0},matched[2]={0},back[2]={0};
    for(int y=0;y<GG_H;y++)for(int x=0;x<GG_W;x++){
        int i=ggIndex(x,y);
        if(!ggGorgeWall(&g,i)||!ggVisibleCell(x,y))continue;
        unsigned h=ggHeight(&g,i);
        for(unsigned side=0;side<2;side++){
            int n=axis?ggIndex(x,y+(side?-1:1)):ggIndex(x+(side?-1:1),y);
            if(!ggDry(&g,n)||ggHeight(&g,n)+2>h)continue;
            seen[side]++;
            bool native=ggNativeReturn(x,y,side,(g.cells[n].s>>2)&3,axis);
            if(axis&&!native){
                // A diagonal long gorge has staircase turns. Check each
                // actual lower side adjacency rather than assume the
                // south/north cross-section fully defines the face.
                for(unsigned k=0;k<2;k++){
                    int adjacent=ggIndex(x+(k?-1:1),y);
                    if(ggDry(&g,adjacent)&&ggHeight(&g,adjacent)+2<=h
                        &&ggNativeReturn(x,y,k,(g.cells[adjacent].s>>2)&3,0))native=true;
                }
            }
            if(native)matched[side]++;
            // A genuinely north-facing back wall has no stock exposed
            // south-facing picture. Keep its real physical Atlas words.
            else if(axis&&side&&ggPhysicalArt(x,y,g.cells[i].e))back[side]++;
        }
    }
    printf("NATIVE gorge visible walls exact native side/front words %u/%u,%u/%u (physical north backface=%u)\n",matched[0],seen[0],matched[1],seen[1],back[1]);
    for(unsigned side=0;side<2;side++){
        receipt->seen[side]+=seen[side];receipt->matched[side]+=matched[side];receipt->back[side]+=back[side];
    }
    unsigned exact=0;uint32_t source=symbol("gTilesetPalettes_General");
    for(unsigned i=3*16;i<4*16;i++)exact+=core->busRead16(core,0x05000000+2*i)==core->busRead16(core,source+2*i);
    int gamma=(int8_t)core->busRead8(core,symbol("gWeather")+512);
    printf("NATIVE gorge daylight native rock palette exact=%u/16 weatherGamma=%d\n",exact,gamma);
    if(!gamma)assert(exact==16);
}

static bool ggHeldWall(int bx,int by,unsigned direction)
{
    unsigned e,s;
    if(!wfRead(bx+ttDx[direction],by+ttDy[direction],&e,&s)||!(e&0xc00)||!AtlasTiles_IsCliff(e&1023)||(s&3))return false;
    frames(ttKeys[direction],64);frames(0,32);trWait();
    int x,y,lx,ly;trPosition(&x,&y,&lx,&ly);
    assert(x==bx&&y==by&&!core->busRead8(core,symbol("sSwimming")));
    return true;
}

static int gorgeVisualTour(void)
{
    assert(core->busRead16(core,symbol("sAtlasGenerationVersion"))==42);
    assert(!core->busRead8(core,symbol("sAtlasHabitatFixtureMode")));
    trInit();
    unsigned hour=core->busRead8(core,symbol("gLocalTime")+2);assert(hour<24);
    // The deterministic seed is already chosen. Adjust only the external
    // emulated RTC to local noon; normal GEO reload owns the palette.
    core->rtc.value+=(int64_t)((12+24-hour)%24)*3600000;
    for(unsigned visit=0;visit<12;visit++){
        foodGeo(53);
        if(core->busRead8(core,symbol("gAtlasGeoStatus"))!=1)continue;
        trWait();ltWaitPopup();
        struct GgGrid g;ggLoad(&g);
        struct GgSection w;unsigned side;
        if(!ggChoose(&g,&w,&side)){
            printf("NOTE gorge visit=%u at %d,%d lacked a complete reachable terrain cross-section in actual native ready map\n",visit,g.x,g.y);
            continue;
        }
        int wi=ggAcross(w.axis,(w.left+w.right)/2,w.row);
        int wx=huntX(wi%GG_W),wy=huntY(wi/GG_W);
        int bx=huntX(w.side[side].bench%GG_W),by=huntY(w.side[side].bench/GG_W);
        int ox=huntX(w.side[side^1].bench%GG_W),oy=huntY(w.side[side^1].bench/GG_W);
        int ux=huntX(w.side[side].upper%GG_W),uy=huntY(w.side[side].upper/GG_W);
        unsigned wallDir=w.axis?(side?2:3):(side?0:1);
        printf("NATIVE gorge actual section water=(%d,%d) width=%d crossAxis=%s side1=%u→%u height/cliff cells%u span%u upper landmass%u side2=%u→%u height/cliff cells%u span%u upper landmass%u\n",
            wx,wy,w.right-w.left+1,w.axis?"y":"x",w.side[0].low,w.side[0].high,w.side[0].component,w.side[0].span,w.side[0].upperMass,
            w.side[1].low,w.side[1].high,w.side[1].component,w.side[1].span,w.side[1].upperMass);
        struct GgRoute route,up,down;
        if(!ggDryRoute(bx,by,&route,false))continue;
        struct GgArtReceipt art={0};
        ggShot("side");ggArtProof(w.axis,&art);
        assert(ggHeldWall(bx,by,wallDir));ggShot("wall-contact");
        // The lower traversable river is not a falling-water hazard. A
        // normal swimming viewpoint is complementary evidence from inside.
        if(!ggSwimNear(wx,wy)){fprintf(stderr,"Gorge lower swim not reached\n");return 3;}
        ggShot("lower");ggArtProof(w.axis,&art);
        // A long horizontal gorge can be taller than the 160-pixel
        // viewport. Capture the second real bank, not a stitched or
        // artificially panned scene, and prove its visible native art.
        assert(wfRoute(ox,oy)&&!core->busRead8(core,symbol("sSwimming")));
        ggShot("opposite-side");ggArtProof(w.axis,&art);
        assert(ggHeldWall(ox,oy,wallDir^1));ggShot("opposite-wall");
        assert(art.seen[0]&&art.seen[1]&&art.matched[0]
            &&(art.matched[1]||(w.axis&&art.back[1])));
        assert(wfRoute(bx,by)&&!core->busRead8(core,symbol("sSwimming")));
        if(!ggDryRoute(ux,uy,&up,true)){printf("NOTE real uphill path not traversed for visit %u\n",visit);continue;}
        if(up.final<up.initial+7||!up.up){
            fprintf(stderr,"Gorge ascent reached encoded height %d→%d but lacked native climb: up=%u down=%u steps=%u\n",up.initial,up.final,up.up,up.down,up.steps);
            return 3;
        }
        ggShot("upper");
        assert(ggReverse(&up,&down,bx,by)&&down.down&&down.final==up.initial&&down.initial==up.final);
        printf("PASS natural dry gorge route lower→upper %u moves height %d→%d native climbs %u tierChanges %u maxOrdinalStep %u; reverse %u moves with %u descending grades maxOrdinalStep %u, exact dry return\n",
               up.steps,up.initial,up.final,up.up,up.tierChanges,up.maxStep,down.steps,down.down,down.maxStep);
        ggShot("lower-return");
        unsigned fall=0;
        ggLoad(&g);
        for(int i=0;i<GG_N;i++)if(g.cells[i].ready&&wfCode(g.cells[i].s)>=5&&wfCode(g.cells[i].s)<=6)fall++;
        // Separate any genuinely admitted natural water outlet from the
        // independent elevated-valley witness. A dry terrain scene alone
        // never becomes a claimed successful waterfall.
        if(fall){
            printf("NATIVE same scene contains %u natural compact falling-water cells; separate outlet qualification required\n",fall);
        }else printf("NATIVE independent elevated gorge only: no compact falling-water outlet observed in actual ready native map\n");
        printf("PASS gen42 natural terrain-first gorge, real long collision-bearing cliff banks, dry lower/upper grades and native ordinary river swimming seed=%u\n",core->busRead32(core,symbol("gAtlasWorldSeed")));
        return 0;
    }
    fprintf(stderr,"No naturally reachable gorge with both physical banks, lower bench and verified uphill/downhill route; not qualified.\n");
    return 3;
}
