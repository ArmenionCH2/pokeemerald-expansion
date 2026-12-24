/* Native generation37 reference / generation38 rocky hydraulic frames.
 * GEO menu and ordinary D-pad only. Independently read matching physical
 * map, ready stream semantics, and live hardware background words/art. */
static bool rfRock(unsigned e,unsigned s)
{
    unsigned id=e&1023;
    return !(s&3) && !!(e&0xc00) &&
        ((id>=384&&id<431)||id==255);
}
static bool rfWall(unsigned e,unsigned s)
{
    return rfRock(e,s) && ((s&255)==0x68||(s&255)==0xE8) && (e&0x3c00)==0x3400;
}
static bool rfNear(unsigned gen,unsigned type,int x,int y)
{
    for(int dy=-2;dy<=2;dy++)for(int dx=-2;dx<=2;dx++){
        unsigned e,s;if(abs(dx)+abs(dy)>2||!trRing(x+dx,y+dy,&e,&s))continue;
        unsigned r=hyRole(gen,e,s);
        if(type==45?(r>=1&&r<=3):r==4)return true;
    }
    return false;
}
static void rfStoneArt(unsigned e,int lx,int ly)
{
    unsigned id=e&1023;
    uint32_t def=symbol(id<512?"gAtlasPrimaryMetatiles":"gAtlasNatureMetatiles")+16*(id%512);
    unsigned here,semantic;
    if(core->busRead16(core,symbol("sAtlasGenerationVersion"))>=39
        && trRing(huntX(lx),huntY(ly),&here,&semantic) && here==e && (semantic&255)==0xe8){
        // Independently determine whether the actual blocked neighboring
        // tile joins this escarpment or hydraulic lip/face/rapid. Native
        // metatile ears close horizontal ends; otherwise crest/body/base.
        unsigned joined=0;
        static const int dx[]={0,1,0,-1},dy[]={-1,0,1,0};
        for(unsigned d=0;d<4;d++){
            unsigned n,t;assert(trRing(huntX(lx)+dx[d],huntY(ly)+dy[d],&n,&t));
            unsigned r=hyRole(39,n,t);
            if((n&0xc00)&&((t&255)==0xe8||r==1||r==2||r==4))joined|=1u<<d;
        }
        unsigned native=!(joined&8)?0x7b:!(joined&2)?0x7d:!(joined&1)?0x7c:!(joined&4)?0x91:0xa9;
        def=symbol("gMetatiles_General")+16*native;
    }
    for(unsigned bg=2;bg<=3;bg++){
        unsigned words[4];hyLayers(lx,ly,bg,words);
        for(unsigned q=0;q<4;q++){
            assert(words[q]==core->busRead16(core,def+8*(3-bg)+2*q));
            unsigned art=words[q]&1023;
            if(art>=512)for(unsigned b=0;b<32;b++)
                assert(core->busRead8(core,0x06000000+32*art+b)==
                    core->busRead8(core,symbol("gAtlasNatureTiles")+32*(art-512)+b));
        }
    }
}
static unsigned rfFlowScene(unsigned gen,unsigned type,unsigned visit)
{
    trWait();frames(0,3);trWait();
    int x,y,lx,ly;trPosition(&x,&y,&lx,&ly);
    unsigned rock=0,wall=0,roles=0,chains=0,fallback=0,bank=0;
    uint32_t map=core->busRead32(core,trMap+8);
    for(int dy=-4;dy<=4;dy++)for(int dx=-6;dx<=6;dx++){
        unsigned e,s;assert(trRing(x+dx,y+dy,&e,&s));
        assert(e==core->busRead16(core,map+2*((ly+dy)*35+lx+dx)));
        if(!rfRock(e,s)||!rfNear(gen,type,x+dx,y+dy))continue;
        rock++;wall+=rfWall(e,s);
        if(rfWall(e,s))rfStoneArt(e,lx+dx,ly+dy);
    }
    roles=hyScene(gen,type,visit,&fallback,&bank,&chains);
    // The safe lower-pool viewpoint can crop the upstream water. Verify
    // full connected column using the same ready physical native map,
    // without falsely claiming every cell is on the screen.
    unsigned complete=0;
    for(int dx=-8;dx<=8;dx++)for(int dy=-9;dy<=5;dy++){
        bool good=true;unsigned e,s,firstHeight=0,lastHeight=0,n=type==45?5:3;
        for(int row=-1;row<=(int)n;row++){
            int yy=ly+dy+row,xx=lx+dx;
            if(xx<0||xx>=35||yy<0||yy>=34||!trRing(x+dx,y+dy+row,&e,&s)||
               e!=core->busRead16(core,map+2*(yy*35+xx))){good=false;break;}
            unsigned r=hyRole(gen,e,s),h=s>>8;
            if(row<0){if(!hyOrdinary(gen,e,s)){good=false;break;}firstHeight=h;lastHeight=h;}
            else if(row==(int)n){if(!hyOrdinary(gen,e,s)||h!=lastHeight){good=false;break;}}
            else {
                unsigned need=type==46?4:row==0?1:row+1==(int)n?3:2;
                if(r!=need||(!row?h!=firstHeight:h+1!=lastHeight)){good=false;break;}
                lastHeight=h;
            }
        }
        complete+=good;
    }
    printf("ROCK_FRAME_FLOW g%u type=%u visit=%u world=%d,%d rock=%u authoredWall=%u visibleChains=%u readyChains=%u roles=%x\n",gen,type,visit,x,y,rock,wall,chains,complete,roles);
    char path[128];snprintf(path,sizeof(path),"build/atlas-emulator/g%u-rock-%u-%u.ppm",gen,type,visit);shot(path);
    if(!visit && (roles&(type==45?2:8)))hyFrames(gen,type==45?2:4);
    return (gen==37 || wall) && complete && ((roles&(type==45?6:8))==(type==45?6:8));
}
static bool rfWallContact(unsigned gen,unsigned type)
{
    int x,y,lx,ly;trPosition(&x,&y,&lx,&ly);
    int seen[1190]={0},dist[1190]={0},queue[1190],head=0,tail=0;
    unsigned maps[1190]={0},sems[1190]={0};
    uint32_t map=core->busRead32(core,trMap+8);
    for(int i=0;i<1190;i++){
        unsigned e,s;
        if(abs(i%35-lx)>12||abs(i/35-ly)>12||!trRing(huntX(i%35),huntY(i/35),&e,&s)
           ||e!=core->busRead16(core,map+2*i)){maps[i]=0xc00;continue;}
        maps[i]=e;sems[i]=s;
    }
    int start=ly*35+lx;seen[start]=1;queue[tail++]=start;
    while(head<tail){
        int at=queue[head++],px=at%35,py=at/35;
        for(unsigned d=0;d<4;d++){
            int xx=px+ttDx[d],yy=py+ttDy[d];
            if(xx<0||xx>=35||yy<0||yy>=34)continue;
            int n=yy*35+xx;
            if(rfWall(maps[n],sems[n])&&rfNear(gen,type,huntX(xx),huntY(yy))){
                int wx=huntX(px),wy=huntY(py);unsigned e,s;
                if(!trWalkTo(wx,wy,80))return false;
                trPosition(&x,&y,&lx,&ly);assert(x==wx&&y==wy);
                assert(trRing(x+ttDx[d],y+ttDy[d],&e,&s)&&e==maps[n]&&s==sems[n]);
                rfStoneArt(e,lx+ttDx[d],ly+ttDy[d]);
                frames(ttKeys[d],60);frames(0,32);trWait();
                trPosition(&x,&y,&lx,&ly);assert(x==wx&&y==wy&&!core->busRead8(core,symbol("sSwimming")));
                printf("PASS actual g%u type=%u rock wall D-pad contact at %d,%d entry=%04x sem=%04x\n",gen,type,x+ttDx[d],y+ttDy[d],e,s);
                char path[128];snprintf(path,sizeof(path),"build/atlas-emulator/g%u-rock-contact-%u.ppm",gen,type);shot(path);
                return true;
            }
            if(!seen[n]&&!(maps[n]&0xc00)&&!((sems[n]|sems[at])&3)
               &&(maps[n]>>12)==(maps[at]>>12)&&dist[at]<12){
                seen[n]=1;dist[n]=dist[at]+1;queue[tail++]=n;
            }
        }
    }
    return false;
}
static bool rfCaveArt(unsigned gen,int x,int y,int lx,int ly,unsigned material)
{
    unsigned cell[9],e,mask=0;
    for(unsigned q=0;q<9;q++)assert(trRing(x+(int)(q%3)-1,y+(int)(q/3)-1,&e,&cell[q]));
    unsigned tier=(cell[4]>>4)&7;
    static const unsigned neighbors[]={1,5,7,3,2,8,6,0};
    for(unsigned i=0;i<8;i++)if(((cell[neighbors[i]]>>4)&7)>=tier)mask|=1u<<i;
    unsigned base=(gen==38||material==2?384:material==3?971:924)+core->busRead8(core,symbol("gAtlasNatureMaskIndex")+mask);
    rfStoneArt(base,lx,ly);
    unsigned words[4];hyLayers(lx,ly,1,words);
    uint32_t glyph=symbol(gen==38?"gAtlasCaveFrameWords":"gAtlasCaveMouthWords");
    for(unsigned q=0;q<4;q++){
        assert(words[q]==core->busRead16(core,glyph+2*q));
        unsigned id=words[q]&1023;assert(id>=512);
        unsigned nonzero=0;
        for(unsigned b=0;b<32;b++){
            unsigned actual=core->busRead8(core,0x06000000+32*id+b);
            assert(actual==core->busRead8(core,symbol("gAtlasNatureTiles")+32*(id-512)+b));
            nonzero|=actual;
        }
        assert(nonzero);
    }
    unsigned shoulders=0,ordinary=0;
    for(int dy=-1;dy<=0;dy++)for(int dx=-1;dx<=1;dx++){
        if(!dx&&!dy)continue;
        unsigned s;assert(trRing(x+dx,y+dy,&e,&s));
        if((e&0x3c00)!=0x3400||(s&0x83)||!(s&0x70)||((s>>4)&7)>3)continue;
        unsigned id=e&1023;
        shoulders+=id>=384&&id<431;ordinary+=id>=924&&id<1018;
        if(gen==38 && id>=384&&id<431)rfStoneArt(e,lx+dx,ly+dy);
    }
    if(gen==38)assert(!ordinary);
    unsigned northEntry,northSem;assert(trRing(x,y-1,&northEntry,&northSem));
    bool cap=gen==38 && northEntry==(255|0x3400);
    if(cap){
        uint32_t map=core->busRead32(core,trMap+8);
        assert(!(northSem&3)&&core->busRead16(core,map+2*((ly-1)*35+lx))==northEntry);
        rfStoneArt(431,lx,ly-1);
        unsigned liveCap[4];hyLayers(lx,ly-1,1,liveCap);
        uint32_t capGlyph=symbol("gAtlasCaveCapWords");
        for(unsigned q=0;q<4;q++){
            assert(liveCap[q]==core->busRead16(core,capGlyph+2*q));
            unsigned id=liveCap[q]&1023;assert(id>=512);
            unsigned nonzero=0;
            for(unsigned b=0;b<32;b++){
                unsigned actual=core->busRead8(core,0x06000000+32*id+b);
                assert(actual==core->busRead8(core,symbol("gAtlasNatureTiles")+32*(id-512)+b));nonzero|=actual;
            }
            assert(nonzero);
        }
        printf("PASS g38 actual solid cave crown at %d,%d, native collision and live BG1 glyph art\n",x,y-1);
    }
    printf("ROCK_FRAME_CAVE g%u world=%d,%d material=%u base=%u stoneShoulders=%u ordinaryShoulders=%u hardwareGlyph=4 cap=%u\n",gen,x,y,material,base,shoulders,ordinary,cap);
    return cap;
}
static int rockFramesVisualTour(void)
{
    unsigned gen=core->busRead16(core,symbol("sAtlasGenerationVersion"));
    assert(gen==37||gen==38);
    assert(core->busRead32(core,symbol("gAtlasWorldSeed"))==2928217779u);
    assert(!core->busRead8(core,symbol("sAtlasHabitatFixtureMode")));trInit();
    for(unsigned type=45;type<=46;type++){
        bool visible=false,contact=false;
        for(unsigned visit=0;visit<5;visit++){
            foodGeo(type);frames(0,180);
            if(core->busRead8(core,symbol("gAtlasGeoStatus"))!=1)continue;
            /* The generation38 inspector chooses a safe lower-pool viewpoint
             * for falls, one tile farther bankward for rapids. Use ordinary
             * movement to the same framing coordinates on the old reference. */
            if(gen==37 && !visit) (void)trWalkTo(type==45?33412339:15042142,type==45?-4255965:3404742,20);
            visible|=rfFlowScene(gen,type,visit);
            if(gen==37)break;
            if(!contact)contact=rfWallContact(gen,type);
            if(visible&&contact)break;
        }
        assert(visible);
        if(gen==38)assert(contact);
    }
    unsigned materials=0,caps=0;
    for(unsigned visit=0;visit<22 && (__builtin_popcount(materials)<2 || (gen==38&&!caps));visit++){
        foodGeo(48);frames(0,180);trWait();
        if(core->busRead8(core,symbol("gAtlasGeoStatus"))!=1)continue;
        int x,y,lx,ly;trPosition(&x,&y,&lx,&ly);
        unsigned e,s;
        if(!trRing(x,y-2,&e,&s)||(e&1023)!=175)continue;
        unsigned material=(s>>2)&3;
        unsigned north,northS;assert(trRing(x,y-3,&north,&northS));
        bool newMaterial=!(materials&(1u<<material));
        bool crownReference=(gen==37 && visit==1);
        if(!newMaterial && !crownReference && (gen!=38 || caps || north!=(255|0x3400)))continue;
        frames(0,600);trWait();
        trPosition(&x,&y,&lx,&ly);
        bool cap=rfCaveArt(gen,x,y-2,lx,ly-2,material);
        char path[128];snprintf(path,sizeof(path),"build/atlas-emulator/g%u-rock-cave-%u.ppm",gen,material);
        if(newMaterial)shot(path);
        if(cap || crownReference){snprintf(path,sizeof(path),"build/atlas-emulator/g%u-rock-crown-%u.ppm",gen,visit);shot(path);
            printf("ROCK_CROWN_SHOT g%u visit=%u world=%d,%d cap=%u\n",gen,visit,x,y-2,cap);}
        if(!trWalkTo(x,y-1,32))continue;
        unsigned terrain[400],surface=localPosition(trSave);
        int sx,sy;trPosition(&sx,&sy,&lx,&ly);
        assert(sx==x&&sy==y-1);
        for(unsigned i=0;i<400;i++)terrain[i]=caveTile(i);
        caveNorth(trSave,true);
        assert(localPosition(trSave)==50&&(caveTile(30)&1023)==176&&!actors().mask);
        s32 ax,ay;nativeWorldPosition(&ax,&ay,TRUE);assert(ax==sx&&ay==sy);
        snprintf(path,sizeof(path),"build/atlas-emulator/g%u-rock-inside-%u.ppm",gen,material);shot(path);
        caveNorth(trSave,false);assert(localPosition(trSave)==surface);
        trPosition(&x,&y,&lx,&ly);assert(x==sx&&y==sy);
        for(unsigned i=0;i<400;i++)assert(terrain[i]==caveTile(i));
        materials|=1u<<material;caps+=cap;
        printf("PASS actual g%u material=%u exact cave anchor, walk-in/exit and 400-cell surface restoration\n",gen,material);
    }
    assert(__builtin_popcount(materials)>=2);
    if(gen==38)assert(caps);
    printf("PASS rock frame native generation%u cave materials=%x solid crowns=%u\n",gen,materials,caps);
    return 0;
}
