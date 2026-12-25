/* Generation48 genuine highlands, read-only native observer. Historical47
 * and current48 use actual geographic inspector + D-pad; no custom
 * teleport/position fixture, landscape stamp or game memory writes. */
static unsigned mlGen,mlScenes,mlClimbs,mlTierCrosses,mlContacts,mlPassSteps,mlSignedPassSteps;
static unsigned mlCliffWords,mlLinkedGlyphs,mlNativeFaces,mlCrownCells,mlSouthFaces;
static void mlShot(unsigned visit,const char *phase)
{
    char path[144];snprintf(path,sizeof(path),"build/atlas-emulator/g%u-mountain-%u-%s.ppm",mlGen,visit,phase);
    shot(path);
}
static bool mlDry(unsigned e,unsigned s)
{
    return !(s&3)&&!(e&0xc00)&&!trWater(e);
}
static bool mlWall(unsigned e,unsigned s)
{
    return !(s&3)&&(e&0xc00)&&AtlasTiles_IsCliff(e&1023);
}
static bool mlRead(int x,int y,unsigned *e,unsigned *s)
{
    return trRing(x,y,e,s);
}
static unsigned mlHeight(unsigned s){return s>>8;}
static unsigned mlTier(unsigned s){return (s>>4)&7;}

/* Strict ordinary same-material pair. This independently reproduces the
 * signed grade on a clear native floor, avoiding ambiguous border/notch
 * pictures and unrelated cover/cave/water. */
static int mlGrade(unsigned a,unsigned b,unsigned sa,unsigned sb,int dy)
{
    return climbGrade(a,b,sa,sb,dy);
}

/* One exact genuine native stride. Observe actual sprite lift/landing in
 * both directions of a grade; never use a fabricated elevation/position. */
static bool mlStep(unsigned d,int gx,int gy,bool gradeProof)
{
    trWait();int x,y,lx,ly;trPosition(&x,&y,&lx,&ly);
    assert(d<4&&gx==x+ttDx[d]&&gy==y+ttDy[d]);
    unsigned e,s,ne,ns;
    assert(mlRead(x,y,&e,&s)&&mlRead(gx,gy,&ne,&ns)&&mlDry(e,s)&&mlDry(ne,ns));
    int grade=mlGrade(e,ne,s,ns,ttDy[d]);
    if(gradeProof)assert(grade&&mlHeight(s)!=mlHeight(ns));
    unsigned start=localPosition(trSave);
    uint32_t spr=spritesAddr+0x44*core->busRead8(core,trAvatar+4);
    int min=0,max=0;bool landed=false;
    for(unsigned f=0;f<100;f++){
        frames(localPosition(trSave)==start?ttKeys[d]:0,1);
        int off=(int16_t)core->busRead16(core,spr+0x26);
        if(localPosition(trSave)!=start&&core->busRead16(core,spr+0x38)==16&&core->busRead16(core,spr+0x36)==27)landed=true;
        if(off<min)min=off;if(off>max)max=off;
        if(f>=50&&localPosition(trSave)!=start&&!off)break;
    }
    trWait();trPosition(&x,&y,&lx,&ly);
    if(x!=gx||y!=gy){
        fprintf(stderr,"Mountain actual step not accepted d=%u expected=(%d,%d) actual=(%d,%d), entry=%04x->%04x sem=%04x->%04x grade=%d playerAction=%u tileTransition=%u\n",d,gx,gy,x,y,e,ne,s,ns,grade,core->busRead8(core,trPlayer()+0x1f),core->busRead8(core,trAvatar+3));
        struct ActorView actorsNow=actors();
        for(unsigned j=0;j<3;j++)if(actorsNow.mask&(1u<<j))fprintf(stderr,"  native resident%u world=(%d,%d)\n",j,huntX(actorsNow.x[j]),huntY(actorsNow.y[j]));
        return false;
    }
    assert(!core->busRead16(core,spr+0x26));
    if(gradeProof){
        assert(landed==(grade>0));
        if(grade>0)assert(min==-4&&max==1);
        else assert(min==-1&&max==3);
        printf("PASS native mountain %s actual sprite displacement %d..%d px, world=%d,%d -> %d,%d, tier %u->%u, height %u->%u\n",
            grade>0?"uphill":"downhill",min,max,gx-ttDx[d],gy-ttDy[d],gx,gy,mlTier(s),mlTier(ns),mlHeight(s),mlHeight(ns));
    }
    return true;
}

struct MlEdge { int x,y; unsigned d,score; };

/* Local bounded ready-map BFS, dry only. Choose an actually reachable
 * near solid cliff or signed reciprocal ramp rather than walking to a
 * cell separated by an impassable wall. Strong tier transitions outrank
 * incidental same-tier one-unit grade changes. */
static bool mlFind(bool cliff,struct MlEdge *out)
{
    int x,y,lx,ly;trPosition(&x,&y,&lx,&ly);
    unsigned entries[1190],sems[1190];
    bool open[1190],ready[1190];
    int queue[1190],seen[1190],dist[1190],head=0,tail=0,best=-1,bestScore=-100000;
    unsigned bestDir=0;uint32_t map=core->busRead32(core,trMap+8);
    for(int i=0;i<1190;i++){
        unsigned e=0,s=0;seen[i]=0;
        ready[i]=abs(i%35-lx)<=17&&abs(i/35-ly)<=16&&mlRead(huntX(i%35),huntY(i/35),&e,&s)&&
            e==core->busRead16(core,map+2*i);
        entries[i]=e;sems[i]=s;open[i]=ready[i]&&mlDry(e,s);
    }
    int start=ly*35+lx;queue[tail++]=start;seen[start]=1;dist[start]=0;
    while(head<tail){
        int at=queue[head++],px=at%35,py=at/35;
        for(unsigned d=0;d<4;d++){
            int xx=px+ttDx[d],yy=py+ttDy[d];
            if(xx<0||xx>=35||yy<0||yy>=34)continue;
            int next=yy*35+xx;if(!ready[next])continue;
            unsigned e=entries[at],s=sems[at],ne=entries[next],ns=sems[next];
            if(cliff&&mlWall(ne,ns)&&mlHeight(s)>=165&&mlHeight(ns)>=165){
                int score=(int)(mlTier(ns)*16+abs((int)mlHeight(ns)-(int)mlHeight(s)))-3*dist[at];
                if(score>bestScore){best=at;bestDir=d;bestScore=score;}
            }else if(!cliff&&open[next]&&mlHeight(s)>=165&&mlHeight(ns)>=165){
                int grade=mlGrade(e,ne,s,ns,ttDy[d]),reverse=mlGrade(ne,e,ns,s,-ttDy[d]);
                if(grade&&reverse==-grade&&mlHeight(s)!=mlHeight(ns)){
                    int score=80*abs((int)mlTier(s)-(int)mlTier(ns))+4*abs((int)mlHeight(s)-(int)mlHeight(ns))-2*dist[at];
                    if(score>bestScore){best=at;bestDir=d;bestScore=score;}
                }
            }
            if(!open[next]||seen[next]||dist[at]>=16)continue;
            if((e>>12)&&(ne>>12)&&(e>>12)!=(ne>>12))continue;
            seen[next]=1;dist[next]=dist[at]+1;queue[tail++]=next;
        }
    }
    if(best<0)return false;
    *out=(struct MlEdge){huntX(best%35),huntY(best/35),bestDir,(unsigned)(bestScore+100000)};
    return true;
}

static bool mlClimb(unsigned visit)
{
    int originX,originY,lx,ly;trPosition(&originX,&originY,&lx,&ly);
    struct MlEdge edge;
    if(!mlFind(false,&edge))return false;
    if(!trWalkTo(edge.x,edge.y,100))return false;
    int x,y;trPosition(&x,&y,&lx,&ly);assert(x==edge.x&&y==edge.y);
    unsigned d=edge.d,e,s,ne,ns;
    int gx=x+ttDx[d],gy=y+ttDy[d];
    assert(mlRead(x,y,&e,&s)&&mlRead(gx,gy,&ne,&ns)&&mlDry(e,s)&&mlDry(ne,ns));
    int grade=mlGrade(e,ne,s,ns,ttDy[d]);assert(grade&&mlGrade(ne,e,ns,s,-ttDy[d])==-grade);
    mlTierCrosses+=mlTier(s)!=mlTier(ns);
    mlShot(visit,grade>0?"03-low-before-climb":"03-high-before-descent");
    if(!mlStep(d,gx,gy,true))return false;
    mlShot(visit,grade>0?"04-high-after-climb":"04-low-after-descent");
    assert(mlStep(d^1,x,y,true));mlClimbs++;
    assert(trWalkTo(originX,originY,100));
    trPosition(&x,&y,&lx,&ly);assert(x==originX&&y==originY);
    return true;
}

static bool mlContact(unsigned visit)
{
    int originX,originY,lx,ly;trPosition(&originX,&originY,&lx,&ly);
    struct MlEdge edge;if(!mlFind(true,&edge)||!trWalkTo(edge.x,edge.y,100))return false;
    int x,y;trPosition(&x,&y,&lx,&ly);assert(x==edge.x&&y==edge.y);
    unsigned d=edge.d,e,s;int gx=x+ttDx[d],gy=y+ttDy[d];
    assert(mlRead(gx,gy,&e,&s)&&mlWall(e,s));
    frames(ttKeys[d],48);frames(0,32);trWait();
    trPosition(&x,&y,&lx,&ly);assert(x==edge.x&&y==edge.y);
    mlShot(visit,"05-actual-blocked-cliff-contact");mlContacts++;
    printf("PASS native mountain collision: bright/solid cliff %u,%04x at (%d,%d); 48 frames held, no displacement\n",e&1023,s,gx,gy);
    assert(trWalkTo(originX,originY,100));
    return true;
}

/* Source-derived static General stone glyphs, not rendered screenshots.
 * Hashes of the 32-byte stock 4bpp tiles used by General 068–07D,
 * 091 and 0A9 metatiles (source palette3), unchanged by Gen48.
 * The actual hardware VRAM hash must match; camera layer words are
 * checked against the linked native metatile definition independently. */
static const struct {unsigned id;uint32_t hash;} mlSourceGlyphs[]={
    {0x062,0x0b3cbf37u},{0x063,0xa8aac00au},{0x072,0x865c5fc1u},{0x073,0xae19dfd4u},
    {0x041,0x9343cc12u},{0x042,0x89f80e36u},{0x043,0xaf529899u},{0x044,0x56fa010au},
    {0x050,0xc3e2ece5u},{0x051,0x2007fa15u},{0x052,0x865c5fc1u},{0x053,0xae19dfd4u},
    {0x054,0x9f20bddfu},{0x055,0xe73474f4u},{0x060,0x1e672fedu},{0x061,0x509f858cu},
    {0x064,0x0da9c5eeu},{0x065,0x9ebb8070u},{0x070,0x33e7ca21u},{0x071,0xfa0aefafu},
    {0x074,0x9f20bddfu},{0x075,0xd98ccf88u},{0x080,0x1e672fedu},{0x081,0x7acb640bu},
    {0x082,0x7df08b3fu},{0x083,0x9a977852u},{0x084,0xfcf560cbu},{0x085,0x3f31173eu},
    {0x086,0xefe3e886u},{0x08b,0x2c94cb6eu},{0x090,0xcfcf98adu},{0x091,0x991a4858u},
    {0x092,0xb0e241c8u},{0x093,0x16ba52c8u},{0x094,0x4b9c44f7u},{0x095,0xd40655aeu},
    {0x096,0x2cad9f59u},{0x097,0x694fc600u},{0x098,0xbc331540u},{0x099,0x694fc600u},
    {0x09a,0x49e5f13fu},{0x09b,0xec0b10ceu}
};
static bool mlSourceGlyph(unsigned id)
{
    for(unsigned i=0;i<sizeof(mlSourceGlyphs)/sizeof(*mlSourceGlyphs);i++)if(mlSourceGlyphs[i].id==id){
        uint32_t hash=2166136261u;
        for(unsigned b=0;b<32;b++)hash=(hash^core->busRead8(core,0x06000000+32*id+b))*16777619u;
        assert(hash==mlSourceGlyphs[i].hash);return true;
    }
    return false;
}
struct MlNeighbor {unsigned e,s,tag;bool ready;};
static struct MlNeighbor mlNeighbor(int x,int y)
{
    struct MlNeighbor n={0};n.ready=trRing(x,y,&n.e,&n.s);
    if(n.ready&&mlGen>=48){
        int localX=huntDelta(x,(int32_t)core->busRead32(core,trMapX));
        int localY=y-(int32_t)core->busRead32(core,trMapY);
        if(localX>=0&&localX<35&&localY>=0&&localY<34){
            uint32_t map=core->busRead32(core,trMap+8);
            if(core->busRead16(core,map+2*(localY*35+localX))!=n.e){n.ready=false;return n;}
        }
        int dx=x-((int32_t)core->busRead32(core,trCenterX)-24);
        int dy=y-((int32_t)core->busRead32(core,trCenterY)-24);
        assert(dx>=0&&dx<49&&dy>=0&&dy<49);
        unsigned at=((dy+core->busRead8(core,trRY))%49)*49+(dx+core->busRead8(core,trRX))%49;
        n.tag=(core->busRead8(core,symbol("sAccent")+(at>>2))>>((at&3)*2))&3;
    }
    return n;
}
static bool mlWall48(struct MlNeighbor a)
{
    return a.ready&&a.tag==1&&!(a.s&0x83)&&mlTier(a.s)>=1&&mlTier(a.s)<=3
        &&(a.e&0xfc00)==0x3400&&AtlasTiles_IsCliff(a.e&1023);
}
static bool mlConnected48(struct MlNeighbor a,struct MlNeighbor b)
{
    return mlWall48(a)&&mlWall48(b)&&abs((int)mlHeight(a.s)-(int)mlHeight(b.s))<=6
        &&abs((int)mlTier(a.s)-(int)mlTier(b.s))<=1;
}
static bool mlLower48(struct MlNeighbor a,struct MlNeighbor b)
{
    return b.ready&&!(b.s&3)&&!(b.e&0xc00)&&mlHeight(b.s)<mlHeight(a.s)&&mlTier(b.s)<mlTier(a.s);
}
static bool mlExpected48(int x,int y,unsigned out[8],unsigned *nativeId)
{
    if(mlGen<48)return false;
    struct MlNeighbor c=mlNeighbor(x,y);if(!mlWall48(c))return false;
    struct MlNeighbor n[]={mlNeighbor(x,y-1),mlNeighbor(x+1,y),mlNeighbor(x,y+1),mlNeighbor(x-1,y)};
    for(unsigned i=0;i<4;i++)if(!n[i].ready)return false;
    bool lowerN=mlLower48(c,n[0]),lowerE=mlLower48(c,n[1]),lowerS=mlLower48(c,n[2]),lowerW=mlLower48(c,n[3]);
    bool north=mlConnected48(c,n[0]),east=mlConnected48(c,n[1]),west=mlConnected48(c,n[3]);
    bool southTerminal=false;
    struct MlNeighbor prior=c;
    // A real lower end must be at most four physically connected cells
    // south, including the immediately adjacent lower surface.
    for(unsigned i=1;i<=4;i++){
        struct MlNeighbor next=mlNeighbor(x,y+i);if(!next.ready)break;
        if(mlLower48(prior,next)){southTerminal=true;break;}
        if(!mlConnected48(prior,next))break;prior=next;
    }
    unsigned native=0,floor=255;
    if(lowerS||southTerminal){
        if(lowerW&&!lowerE&&east){floor=(n[3].s>>2)&3;native=lowerS?0x78:0x70;}
        else if(lowerE&&!lowerW&&west){floor=(n[1].s>>2)&3;native=lowerS?0x7a:0x72;}
        else if(lowerS)native=north?0x91:0x79;
        else native=north?0xa9:0x7c;
    }else if(lowerN){
        floor=(n[0].s>>2)&3;native=lowerW&&!lowerE?0x68:lowerE&&!lowerW?0x6a:0x69;
    }else if(lowerW&&!lowerE&&east){floor=(n[3].s>>2)&3;native=0x70;}
    else if(lowerE&&!lowerW&&west){floor=(n[1].s>>2)&3;native=0x72;}
    if(!native)return false;
    unsigned material=(c.s>>2)&3,bank=material==2?8:material==3?9:3;
    uint32_t source=symbol("gMetatiles_General")+16*native,lower=source;
    if(floor<4){
        static const unsigned ids[]={888,892,431,896};
        unsigned id=ids[floor];
        lower=symbol(id<512?"gAtlasPrimaryMetatiles":"gAtlasNatureMetatiles")+16*(id%512);
    }
    for(unsigned q=0;q<8;q++){
        unsigned w=core->busRead16(core,(q<4?lower:source)+2*q);
        if((q>=4||lower==source)&&(w>>12)==3)w=(w&0xfff)|(bank<<12);
        out[q]=w;
    }
    *nativeId=native;return true;
}

/* Independent receipt for open stock 071 summit glaze. A crown remains a
 * traversable highland cell: prove all four native lower words and their
 * actual source VRAM; the genuine grade/foliage stays on upper planes. */
static bool mlExpectedCrown48(int x,int y,unsigned out[4])
{
    if(mlGen<48)return false;
    struct MlNeighbor c=mlNeighbor(x,y);
    unsigned id=c.e&1023,tier=mlTier(c.s),material=(c.s>>2)&3;
    bool floor=(id>=431&&id<435)||(id>=896&&id<900);
    if(!c.ready||c.tag!=1||(c.s&3)||tier<2||tier>3||(c.e&0xc00)||!floor||material!=(id<512?2:3))return false;
    unsigned support=0;static const int dx[]={0,1,0,-1},dy[]={-1,0,1,0};
    for(unsigned d=0;d<4;d++){
        struct MlNeighbor n=mlNeighbor(x+dx[d],y+dy[d]);
        if(!n.ready)return false;
        int diff=(int)mlHeight(n.s)-(int)mlHeight(c.s);
        if(n.tag==1&&!(n.s&3)&&mlTier(n.s)>=tier&&mlTier(n.s)<=3&&diff>=-3&&diff<=6)support++;
    }
    if(support<2)return false;
    unsigned bank=material==2?8:9;
    uint32_t source=symbol("gMetatiles_General")+16*0x71;
    for(unsigned q=0;q<4;q++){
        unsigned w=core->busRead16(core,source+2*q);
        out[q]=(w>>12)==3?(w&0xfff)|(bank<<12):w;
    }
    return true;
}

static void mlScene(unsigned visit,const char *phase)
{
    trWait();ltWaitPopup();frames(0,3);trWait();
    int x,y,lx,ly;trPosition(&x,&y,&lx,&ly);
    mlShot(visit,phase); // Preserve actual diagnostic frame even on a strict assertion.
    uint32_t map=core->busRead32(core,trMap+8);
    unsigned heightLow=255,heightHigh=0,cliff=0,open=0,tiers[8]={0},nativeFaces=0,newFaces=0,crowns=0,sourceRoles[13]={0};
    unsigned char cells[117]={0},art[1024]={0};
    // Each visible cell corroborates its actual native ready-ring entry,
    // physical cliff mask and the real rendered hardware words.
    for(int dy=-4;dy<=4;dy++)for(int dx=-6;dx<=6;dx++){
        unsigned e,s;assert(mlRead(x+dx,y+dy,&e,&s));
        assert(e==core->busRead16(core,map+2*((ly+dy)*35+lx+dx)));
        if(!(s&3)){
            unsigned h=mlHeight(s);if(h<heightLow)heightLow=h;if(h>heightHigh)heightHigh=h;
            tiers[mlTier(s)]++;open+=mlDry(e,s);
        }
        if(mlDry(e,s)){
            unsigned expected[4];
            if(mlExpectedCrown48(x+dx,y+dy,expected)){
                unsigned lower[4];hyLayers(lx+dx,ly+dy,3,lower);
                for(unsigned q=0;q<4;q++){
                    assert(lower[q]==expected[q]);
                    unsigned id=lower[q]&1023;
                    if(!art[id]){assert(mlSourceGlyph(id));art[id]=1;mlLinkedGlyphs++;}
                }
                crowns++;
            }
        }
        if(!mlWall(e,s))continue;
        cliff++;cells[(dy+4)*13+dx+6]=2;
        unsigned lower[4],middle[4],upper[4];
        hyLayers(lx+dx,ly+dy,3,lower);hyLayers(lx+dx,ly+dy,2,middle);hyLayers(lx+dx,ly+dy,1,upper);
        unsigned expected[8],native;
        if(mlExpected48(x+dx,y+dy,expected,&native)){
            static const unsigned roles[]={0x68,0x69,0x6a,0x70,0x72,0x78,0x79,0x7a,0x7b,0x7c,0x7d,0x91,0xa9};
            bool matchedRole=false;for(unsigned q=0;q<13;q++)if(roles[q]==native){sourceRoles[q]++;matchedRole=true;break;}assert(matchedRole);
            for(unsigned q=0;q<4;q++){
                if(lower[q]!=expected[q]||middle[q]!=expected[q+4]||upper[q])
                    fprintf(stderr,"Gen48 native mountain word mismatch %d,%d role=%x q=%u lower=%x/%x middle=%x/%x top=%x\n",x+dx,y+dy,native,q,lower[q],expected[q],middle[q],expected[q+4],upper[q]);
                assert(lower[q]==expected[q]&&middle[q]==expected[q+4]&&!upper[q]);
                unsigned ids[]={lower[q]&1023,middle[q]&1023};
                for(unsigned l=0;l<2;l++)if(ids[l]&&!art[ids[l]]&&mlSourceGlyph(ids[l])){art[ids[l]]=1;mlLinkedGlyphs++;}
            }
            newFaces++;nativeFaces+=8;
        }
        for(unsigned q=0;q<4;q++){
            unsigned ids[]={lower[q]&1023,middle[q]&1023,upper[q]&1023};
            for(unsigned l=0;l<3;l++)if(ids[l]>=950&&ids[l]<=1012){
                nativeFaces++;
                if(art[ids[l]])continue;
                uint32_t linked=symbol("gAtlasNatureTiles")+32*(ids[l]-512);
                for(unsigned b=0;b<32;b++)assert(core->busRead8(core,0x06000000+32*ids[l]+b)==core->busRead8(core,linked+b));
                art[ids[l]]=1;mlLinkedGlyphs++;
            }
        }
    }
    unsigned connected=upComponent(cells,2);
    assert(open&&cliff&&connected>=2&&nativeFaces&&heightHigh>heightLow);
    mlCliffWords+=nativeFaces;mlNativeFaces+=newFaces;mlCrownCells+=crowns;
    mlSouthFaces+=sourceRoles[5]+sourceRoles[6]+sourceRoles[7]+sourceRoles[9]+sourceRoles[11]+sourceRoles[12];
    if(crowns)printf("PASS Gen48 native 071 open rocky/snow crown: %u true highland cells, all lower words and stock VRAM exact\n",crowns);
    if(newFaces)printf("PASS actual Gen48 source General face/side/crown roles exact native BG/VRAM, 8 words each: cells=%u NW/N/NE=%u/%u/%u W/E=%u/%u heel/single/heel=%u/%u/%u crest/body/foot=%u/%u/%u\n",
        newFaces,sourceRoles[0],sourceRoles[1],sourceRoles[2],sourceRoles[3],sourceRoles[4],sourceRoles[5],sourceRoles[6],sourceRoles[7],sourceRoles[9],sourceRoles[12],sourceRoles[11]);
    unsigned macro=sbFloor(x,y);
    printf("NATIVE mountain g%u site%u %s world=(%d,%d) macro=%u dry sampled heights=%u..%u relief-range=%u open=%u cliff=%u largest-connected-cliff=%u tones/tiers=%u/%u/%u/%u floor=%u/%u/%u/%u cliff-native-words=%u\n",
        mlGen,visit,phase,x,y,macro,heightLow,heightHigh,heightHigh-heightLow,open,cliff,connected,
        tiers[0],tiers[1],tiers[2],tiers[3],tiers[4],tiers[5],tiers[6],tiers[7],nativeFaces);
}

/* If the shared highland view only shows north crowns, find a real
 * lower viewpoint of a south-facing physically owned escarpment in
 * the currently ready native map. Candidate height and complete front
 * both come from the same terrain; the camera follows actual D-pad. */
static bool mlSouthView(unsigned visit)
{
    if(mlGen<48)return false;
    int wx,wy,lx,ly;trPosition(&wx,&wy,&lx,&ly);
    unsigned entries[1190],sems[1190],roles[1190];
    bool open[1190];int queue[1190],seen[1190],dist[1190],head=0,tail=0,best=-1,bestScore=-100000;
    for(int i=0;i<1190;i++){
        struct MlNeighbor n=mlNeighbor(huntX(i%35),huntY(i/35));
        entries[i]=n.e;sems[i]=n.s;roles[i]=0;seen[i]=0;open[i]=n.ready&&mlDry(n.e,n.s);
        if(mlWall48(n)){unsigned words[8],role;if(mlExpected48(huntX(i%35),huntY(i/35),words,&role))roles[i]=role;}
    }
    int start=ly*35+lx;queue[tail++]=start;seen[start]=1;dist[start]=0;
    while(head<tail){
        int at=queue[head++],px=at%35,py=at/35;
        if(px>=6&&px<=28&&py>=4&&py<=29&&abs(px-lx)<=13&&abs(py-ly)<=12){
            unsigned front=0,body=0,lower=0;
            for(int dy=-4;dy<=4;dy++)for(int dx=-6;dx<=6;dx++){
                int n=(py+dy)*35+px+dx;
                unsigned role=roles[n];
                lower+=open[n]&&mlHeight(sems[n])<=mlHeight(sems[at])+1;
                if(mlHeight(sems[n])<=mlHeight(sems[at]))continue;
                if(role==0x79||role==0x78||role==0x7a||role==0x91)front++;
                if(role==0x7c||role==0xa9)body++;
            }
            int score=12*(int)front+18*(int)body+(int)lower-2*dist[at];
            if(front+body>=3&&score>bestScore){best=at;bestScore=score;}
        }
        if(dist[at]>=18)continue;
        for(unsigned d=0;d<4;d++){
            int xx=px+ttDx[d],yy=py+ttDy[d];
            if(xx<0||xx>=35||yy<0||yy>=34)continue;
            int n=yy*35+xx;
            if(seen[n]||!open[n])continue;
            if((entries[at]>>12)&&(entries[n]>>12)&&(entries[at]>>12)!=(entries[n]>>12))continue;
            seen[n]=1;dist[n]=dist[at]+1;queue[tail++]=n;
        }
    }
    if(best<0)return false;
    int gx=huntX(best%35),gy=huntY(best/35);
    if(!trWalkTo(gx,gy,100)){assert(trWalkTo(wx,wy,100));return false;}
    int x,y;trPosition(&x,&y,&lx,&ly);assert(x==gx&&y==gy);
    unsigned before=mlSouthFaces;
    mlScene(visit,"07-genuine-south-facing-lower-view");
    assert(mlSouthFaces>before);assert(trWalkTo(wx,wy,100));
    printf("PASS actual D-pad reached lower south-facing mountain viewpoint (%d,%d), genuine native front/body count=%u, returned exact\n",gx,gy,mlSouthFaces-before);
    return true;
}

/* Both generations start from genuine GEO inspection landings. The
 * terrain revision can change the location of a valid safe landing;
 * these independent mountain scenes record exact world coordinates. */
static void mlMountain(unsigned visit,unsigned type)
{
    bool found=false;
    for(unsigned attempt=0;attempt<4&&!found;attempt++){
        foodGeo(type);frames(0,360);trWait();
        found=core->busRead8(core,symbol("gAtlasGeoStatus"))==1;
    }
    assert(found);
    int x,y,lx,ly;trPosition(&x,&y,&lx,&ly);
    uint32_t result=symbol("gAtlasGeoResult");
    assert(core->busRead8(core,result+12)==type);
    assert((int32_t)core->busRead32(core,result)==x&&(int32_t)core->busRead32(core,result+4)==y);
    printf("NATIVE GEO mountain g%u type=%u node=%u landing=(%d,%d) macroheight=%u\n",
        mlGen,type,core->busRead16(core,result+10),x,y,sbFloor(x,y));
    // Do not pretend different qualified landings are identical sites.
    unsigned e,s;assert(mlRead(x,y,&e,&s)&&mlDry(e,s));mlScene(visit,"01-actual-mountain");
    assert(mlClimb(visit));assert(mlContact(visit));mlScenes++;
    if(mlGen>=48&&!mlSouthFaces)(void)mlSouthView(visit);
}

static void mlCrossing(unsigned visit)
{
    foodGeo(47);frames(0,360);trWait();
    assert(core->busRead8(core,symbol("gAtlasGeoStatus"))==1);
    int x,y,lx,ly;trPosition(&x,&y,&lx,&ly);
    int originX=x,originY=y;
    unsigned axis=core->busRead32(core,symbol("sDX"));assert(axis<=1);
    unsigned low=255,high=0;mlScene(visit,"01-native-crossing");
    for(unsigned step=0;step<16;step++){
        int sign=(step>=4&&step<12)?1:-1;
        unsigned d=axis?(sign>0?0:1):(sign>0?2:3);
        int gx=x+ttDx[d],gy=y+ttDy[d];
        unsigned a,s,b,ns;assert(mlRead(x,y,&a,&s)&&mlRead(gx,gy,&b,&ns)&&mlDry(a,s)&&mlDry(b,ns));
        int grade=mlGrade(a,b,s,ns,ttDy[d]);
        bool proof=grade&&mlHeight(s)!=mlHeight(ns);
        bool accepted=false;
        for(unsigned attempt=0;attempt<3&&!accepted;attempt++){
            accepted=mlStep(d,gx,gy,proof);
            if(!accepted){
                int ax,ay;trPosition(&ax,&ay,&lx,&ly);
                if(ax!=x||ay!=y)break;
                // Native residents may briefly occupy the pass. Use only
                // bounded ordinary idle frames and retry the same real
                // stride; never move or delete wildlife in the observer.
                frames(0,90);trWait();
            }
        }
        assert(accepted);mlPassSteps++;mlSignedPassSteps+=proof;
        x=gx;y=gy;if(mlHeight(ns)<low)low=mlHeight(ns);if(mlHeight(ns)>high)high=mlHeight(ns);
        if(step==3)mlShot(visit,"02-crossing-first-end");
        if(step==11)mlShot(visit,"03-crossing-second-end");
    }
    assert(x==originX&&y==originY&&high>low);mlShot(visit,"04-crossing-exact-return");
    if(mlGen>=48&&!mlSouthFaces)(void)mlSouthView(visit);
    trPosition(&x,&y,&lx,&ly);assert(x==originX&&y==originY);
    printf("PASS actual mountain crossing direction=%u, native height-range=%u..%u, 16 real reciprocal strides returned exact (%d,%d)\n",axis,low,high,x,y);
    featureColdContinue(47);trWait();trPosition(&x,&y,&lx,&ly);assert(x==originX&&y==originY);
    mlShot(visit,"06-cold-continue");
}

static int mountainLandformVisualTour(void)
{
    mlGen=core->busRead16(core,symbol("sAtlasGenerationVersion"));assert(mlGen==47||mlGen==48);
    assert(core->busRead32(core,symbol("gAtlasWorldSeed"))==2928217779u);
    assert(!core->busRead8(core,symbol("sAtlasHabitatFixtureMode")));trInit();frames(0,180);
    mlMountain(0,1);mlMountain(1,1);
    // The two paired vistas may look north or sit on a broad summit.
    // Seek a bounded additional naturally generated mountain if no genuine
    // downhill front is visible/reachable yet, before the final pass/save.
    if(mlGen>=48&&!mlSouthFaces)for(unsigned k=0;k<3&&!mlSouthFaces;k++){
        foodGeo(1);frames(0,180);trWait();
        if(core->busRead8(core,symbol("gAtlasGeoStatus"))==1){
            int wx,wy,lx,ly;trPosition(&wx,&wy,&lx,&ly);
            // Fixed host-qualified natural landform: actual bounded dry
            // path around the corner to lower foreground, never a warp.
            if(wx==15862900&&wy==1489309){
                const char *steps="ESSSSWSS";
                int x=wx,y=wy;
                for(const char *c=steps;*c;c++){
                    unsigned d=*c=='E'?0:*c=='W'?1:*c=='S'?2:3;
                    x+=ttDx[d];y+=ttDy[d];assert(mlStep(d,x,y,false));
                }
                assert(x==15862900&&y==1489315);
                unsigned before=mlSouthFaces;
                mlScene(3+k,"07-genuine-south-facing-lower-view");
                assert(mlSouthFaces>before);
                printf("PASS actual 8-stride dry lower front route (15862900,1489315), genuine south roles=%u\n",mlSouthFaces-before);
            }else (void)mlSouthView(3+k);
        }
    }
    mlCrossing(2);
    assert(mlScenes==2&&mlClimbs>=2&&mlContacts>=2&&mlPassSteps==16&&mlLinkedGlyphs&&mlCliffWords);
    if(mlGen>=48){
        assert(mlNativeFaces&&mlSouthFaces);
        printf("NATIVE Gen48 aggregate exact authored face cells=%u, open crowns=%u, actual south/front roles=%u\n",mlNativeFaces,mlCrownCells,mlSouthFaces);
    }
    printf("PASS g%u natural mountain tour: %u mountain scenes, %u reciprocal native climbs (%u distinct tier crossings), %u solid cliff contacts, %u pass strides (%u signed animation), %u linked glyph checks, cold Continue\n",
        mlGen,mlScenes,mlClimbs,mlTierCrosses,mlContacts,mlPassSteps,mlSignedPassSteps,mlLinkedGlyphs);
    return 0;
}

/* Same-coordinate comparison: both generations locate the same genuine
 * natural GEO mountain and reach the same lower vantage by five genuine
 * D-pad strides. Shared passability was independently host-qualified. */
static int mountainLandformPairTour(void)
{
    mlGen=core->busRead16(core,symbol("sAtlasGenerationVersion"));assert(mlGen==47||mlGen==48);
    assert(core->busRead32(core,symbol("gAtlasWorldSeed"))==2928217779u);
    assert(!core->busRead8(core,symbol("sAtlasHabitatFixtureMode")));trInit();frames(0,180);
    for(unsigned visit=1;visit<=10;visit++){
        foodGeo(1);frames(0,180);trWait();
        assert(core->busRead8(core,symbol("gAtlasGeoStatus"))==1);
        int wx,wy,lx,ly;trPosition(&wx,&wy,&lx,&ly);
        printf("NATIVE paired GEO g%u visit%u (%d,%d)\n",mlGen,visit,wx,wy);
        if(visit!=10)continue;
        assert(wx==13775533&&wy==2340499);
        const char *steps="WWWWW";
        int x=wx,y=wy;
        for(const char *c=steps;*c;c++){
            unsigned d=1;
            int gx=x+ttDx[d],gy=y+ttDy[d];unsigned a,b,s,ns;
            assert(mlRead(x,y,&a,&s)&&mlRead(gx,gy,&b,&ns)&&mlDry(a,s)&&mlDry(b,ns));
            assert(mlStep(d,gx,gy,false));x=gx;y=gy;
        }
        assert(x==13775528&&y==2340499);
        mlScene(10,"08-exact-paired-lower-view");
        assert(mlGen==47||mlSouthFaces);
        printf("PASS natural same-coordinate mountain pair g%u world=(%d,%d), controller route=%s, south-facing authored cells=%u\n",mlGen,x,y,steps,mlSouthFaces);
    }
    return 0;
}
