/* Native cave-mouth survey. Ordinary GEO travel, D-pad and cartridge
 * saves only; the observer never builds a cave or injects game state. */
static void cfShot(const char *suffix)
{
    char path[160];snprintf(path,sizeof path,"build/atlas-emulator/g%u-cave-landform-%u-%s.ppm",
        core->busRead16(core,symbol("sAtlasGenerationVersion")),core->busRead32(core,symbol("gAtlasWorldSeed")),suffix);
    shot(path);
}

static void cfProfile(int mouthX,int mouthY)
{
    for(int dy=-4;dy<=3;dy++){
        printf("NATIVE cave cross-section %d:",dy);
        for(int dx=-4;dx<=4;dx++){
            unsigned e,s;
            if(wfRead(mouthX+dx,mouthY+dy,&e,&s))printf(" %03x/%02x/%u%s",e&1023,s&255,s>>8,(e&0xc00)?"#":".");
            else printf(" ?");
        }
        puts("");
    }
}

static void cfPhysical45(int x,int y)
{
    unsigned e,s,approach,meaning;
    assert(wfRead(x,y,&e,&s)&&((e&1023)==175)&&(e&0x3c00)==0x3400&&!(s&3));
    assert(wfRead(x,y+1,&approach,&meaning)&&!(approach&0xc00)&&!(meaning&3));
    unsigned tier=(s>>4)&7,low=(meaning>>4)&7;
    assert(tier>low);
    for(int side=-1;side<=1;side++){
        unsigned back,backSem;assert(wfRead(x+side,y-1,&back,&backSem));
        assert(!(backSem&0x83)&&((backSem>>4)&7)>=tier);
        if(side){
            assert(wfRead(x+side,y,&e,&s)&&!(s&3)&&(e&0x3c00)==0x3400
                &&AtlasTiles_IsCliff(e&1023)&&((s>>4)&7)>=tier);
        }
    }
    for(int dy=1;dy<=3;dy++)for(int dx=-1;dx<=1;dx++){
        assert(wfRead(x+dx,y+dy,&e,&s)&&!(s&3)&&!(e&0xc00));
    }
    printf("PASS Gen45 native loaded cave: solid immediate shoulders, naturally high back tier>=%u, clear 3x3 approach tier=%u\n",tier,low);
}
/* Independent comparison against the linked original General metatile
 * data. All three actual hardware tile maps must agree with the renderer
 * buffers (hyLayers). Palette substitutions are the four real exposed
 * terrain materials, not new fake scenery. */
static bool cfNativeWords(int lx,int ly,unsigned native,unsigned palette,
                          int floorMaterial,bool compact)
{
    unsigned b[4],m[4],t[4];hyLayers(lx,ly,3,b);hyLayers(lx,ly,2,m);hyLayers(lx,ly,1,t);
    uint32_t reference=symbol("gMetatiles_General")+native*16;
    uint32_t floor=0;
    if(floorMaterial==0)floor=symbol("gAtlasNatureMetatiles")+16*(ATLAS_NATURE_GRASS_FIRST-512);
    if(floorMaterial==1)floor=symbol("gAtlasNatureMetatiles")+16*(ATLAS_NATURE_SAND_FIRST-512);
    if(floorMaterial==2)floor=symbol("gAtlasPrimaryMetatiles")+16*ATLAS_ROCK_FLOOR_FIRST;
    if(floorMaterial==3)floor=symbol("gAtlasNatureMetatiles")+16*(ATLAS_NATURE_SNOW_FIRST-512);
    for(unsigned q=0;q<8;q++){
        unsigned word=core->busRead16(core,reference+2*q);
        if(compact&&q<2)word=core->busRead16(core,symbol("gMetatiles_General")+0x09f*16+4+2*q);
        if(floor&&q<4)word=core->busRead16(core,floor+2*q);
        else if((word>>12)==3)word=(word&0xfff)|(palette<<12);
        if((q<4?b[q]:m[q-4])!=word||t[q&3])return false;
    }
    return true;
}

static void cfRoundedCrown45(int x,int y,int lx,int ly,unsigned palette)
{
    // y denotes the physically blocked upper crown, not the door sill.
    unsigned e,s;
    assert(wfRead(x,y-1,&e,&s));
    bool northSolid=(e&0xc00)&&AtlasTiles_IsCliff(e&1023);
    bool northDry=!(e&0xc00)&&!(s&3);
    unsigned native=northSolid?0x09f:0x064,round=0;
    unsigned lower[4],upper[4],top[4];hyLayers(lx,ly,3,lower);hyLayers(lx,ly,2,upper);hyLayers(lx,ly,1,top);
    uint32_t general=symbol("gMetatiles_General");
    for(unsigned q=0;q<4;q++){
        unsigned b=core->busRead16(core,general+native*16+2*q);
        unsigned m=core->busRead16(core,general+native*16+8+2*q);
        if((b>>12)==3)b=(b&0xfff)|(palette<<12);
        if((m>>12)==3)m=(m&0xfff)|(palette<<12);
        if(q<2&&northDry){
            int dx=q?1:-1;
            assert(wfRead(x+dx,y,&e,&s));
            if(!(e&0xc00)&&!(s&3)){
                unsigned mat=(s>>2)&3;uint32_t floor;
                if(mat==2)floor=symbol("gAtlasPrimaryMetatiles")+16*ATLAS_ROCK_FLOOR_FIRST;
                else floor=symbol("gAtlasNatureMetatiles")+16*((mat==0?ATLAS_NATURE_GRASS_FIRST:mat==1?ATLAS_NATURE_SAND_FIRST:ATLAS_NATURE_SNOW_FIRST)-512);
                b=core->busRead16(core,floor+2*q);
                m=(core->busRead16(core,general+0xe0*16+8+2*q)&0xfff)|(palette<<12);
                round|=1u<<q;
            }
        }
        if(lower[q]!=b||upper[q]!=m||top[q])
            fprintf(stderr,"NATIVE crown art mismatch world %d,%d q%u: actual %04x/%04x/%04x expected %04x/%04x/0000\n",x,y,q,lower[q],upper[q],top[q],b,m);
        assert(lower[q]==b&&upper[q]==m&&!top[q]);
    }
    if((x==2087191&&y==3191945)||(x==2922085&&y==3617561))assert(round);
    printf("PASS native two-row crown source %03x, actually exposed rounded original quarters mask=%u\n",native,round);
}

static bool cfFacade45(int x,int y,unsigned material)
{
    int px,py,lx,ly;trPosition(&px,&py,&lx,&ly);
    lx+=huntDelta(x,px);ly+=y-py;
    const unsigned palettes[]={3,3,8,8};
    unsigned palette=palettes[material],e,s;
    assert(wfRead(x,y-1,&e,&s));
    bool northSolid=(e&0xc00)&&AtlasTiles_IsCliff(e&1023);
    assert(ggVisibleCell(lx,ly)&&ggVisibleCell(lx,ly-1)
        &&ggVisibleCell(lx-1,ly)&&ggVisibleCell(lx+1,ly));
    bool compact=cfNativeWords(lx,ly,0x0a7,palette,-1,true);
    if(!compact){
        assert(northSolid&&cfNativeWords(lx,ly,0x0a7,palette,-1,false));
        cfRoundedCrown45(x,y-1,lx,ly-1,palette);
    }else if(!northSolid){
        // An ordinary raised floor does not become a painted doorway.
        assert(!cfNativeWords(lx,ly-1,0x09f,palette,-1,false)
            &&!cfNativeWords(lx,ly-1,0x064,palette,-1,false));
    }
    static const unsigned sideIDs[]={0x079,0x07c,0x0a9,0x091,0x070,0x072,0x078,0x07a,0x07b,0x07d};
    unsigned matched=0;
    for(int side=-1;side<=1;side+=2)
    for(int dist=1;dist<=6;dist++){
        int wx=x+dist*side,ax=lx+dist*side;
        if(!wfRead(wx,y,&e,&s)||!(e&0xc00)||!AtlasTiles_IsCliff(e&1023)||(s&3))break;
        // Only actual fully displayed cells are a native artwork receipt.
        if(!ggVisibleCell(ax,ly))continue;
        unsigned sidePalette=dist>2?palettes[(s>>2)&3]:palette;
        int floor=-1;unsigned neighbor,sem;
        if(wfRead(wx+side,y,&neighbor,&sem)&&!(neighbor&0xc00)&&!(sem&3))floor=(sem>>2)&3;
        bool match=false;
        for(unsigned i=0;i<sizeof(sideIDs)/sizeof(*sideIDs)&&!match;i++){
            match=cfNativeWords(ax,ly,sideIDs[i],sidePalette,-1,false);
            if(!match&&floor>=0)match=cfNativeWords(ax,ly,sideIDs[i],sidePalette,floor,false);
        }
        if(!match)fprintf(stderr,"Native cave facade side mismatch: world %d,%d local %d,%d\n",wx,y,ax,ly);
        assert(match);
        matched++;
    }
    unsigned upperMatched=0;
    if(!compact){
        for(int side=-1;side<=1;side+=2)for(int dist=1;dist<=2;dist++){
            int wx=x+side*dist,ax=lx+side*dist,ay=ly-1;
            if(!wfRead(wx,y-1,&e,&s)||!(e&0xc00)||!AtlasTiles_IsCliff(e&1023)||(s&3))continue;
            unsigned lower,lowerSem,inner,innerSem;
            // Only a genuine connected upper shoulder can be rendered;
            // a disconnected north cliff is not cosmetic cave padding.
            bool connected=(wfRead(wx,y,&lower,&lowerSem)&&(lower&0xc00)&&AtlasTiles_IsCliff(lower&1023))
                ||(wfRead(wx-side,y-1,&inner,&innerSem)&&(inner&0xc00)&&AtlasTiles_IsCliff(inner&1023));
            if(!connected||!ggVisibleCell(ax,ay))continue;
            bool match=false;
            for(unsigned i=0;i<sizeof(sideIDs)/sizeof(*sideIDs)&&!match;i++)
                match=cfNativeWords(ax,ay,sideIDs[i],palette,-1,false);
            assert(match);upperMatched++;
        }
    }
    assert(matched>=2);
    printf("PASS Gen45 native General aperture, palette=%u, compact=%u, real visible shoulder faces=%u, connected upper faces=%u\n",palette,compact,matched,upperMatched);
    return !compact;
}

/* Read-only predicted dry route; every stride is a real native key
 * press and its exact arrival is checked. This is also used for the
 * historical comparison walk. */
static bool cfDryStep(unsigned d)
{
    assert(d<4);
    int x,y,lx,ly;trPosition(&x,&y,&lx,&ly);
    unsigned e,s;int nx=x+ttDx[d],ny=y+ttDy[d];
    if(!wfRead(nx,ny,&e,&s)||(e&0xc00)||(s&3))return false;
    for(unsigned retry=0;retry<4;retry++){
        if(hyStep(d,nx,ny)){
            assert(!caveAnchor(trSave)&&!core->busRead8(core,symbol("sSwimming")));
            return true;
        }
        frames(0,64);
    }
    return false;
}
static bool cfDryPath(const char *path,int gx,int gy,struct GgRoute *route)
{
    unsigned steps=0;
    if(route)*route=(struct GgRoute){0};
    while(*path){
        int dir=-1;
        switch(*path++){case 'E':dir=0;break;case 'W':dir=1;break;case 'S':dir=2;break;case 'N':dir=3;break;}
        if(dir<0)return false;
        char *end;unsigned n=(unsigned)strtoul(path,&end,10);
        if(end==path||!n||n>64||steps+n>160)return false;
        path=end;
        for(unsigned k=0;k<n;k++){
            if(!cfDryStep((unsigned)dir))return false;
            if(route)route->directions[route->steps++]=(unsigned)dir;
            steps++;
        }
    }
    int x,y,lx,ly;trPosition(&x,&y,&lx,&ly);
    printf("NATIVE verified dry comparison or crown access walk: %u physical steps to %d,%d\n",steps,x,y);
    return x==gx&&y==gy;
}
static bool cfReversePath(const struct GgRoute *route,int gx,int gy)
{
    for(unsigned i=route->steps;i;i--)if(!cfDryStep(route->directions[i-1]^1u))return false;
    int x,y,lx,ly;trPosition(&x,&y,&lx,&ly);
    return x==gx&&y==gy;
}

/* A taller cave crown is allowed only where its loaded physical blocker
 * preserves access across the upper plateau. Reconstruct its old open
 * cardinal access from the actual surrounding native cells, then prove
 * a ring detour with controller input whenever the upper land is
 * reachable from the current lower-side streamed view. */
static void cfCrownDetour(int x,int y)
{
    unsigned center,sem;
    assert(wfRead(x,y-1,&center,&sem)&&(center&0x3c00)==0x3400&&AtlasTiles_IsCliff(center&1023));
    unsigned tier=(sem>>4)&7,open=0,heights[8],entries[8];
    static const int dx[]={0,1,1,1,0,-1,-1,-1},dy[]={-1,-1,0,1,1,1,0,-1};
    for(unsigned i=0;i<8;i++){
        unsigned e,s;
        assert(wfRead(x+dx[i],y-1+dy[i],&e,&s));
        heights[i]=s>>8;entries[i]=e;
        if(!(e&0xc00)&&!(s&0x83)&&((s>>4)&7)==tier)open|=1u<<i;
    }
    unsigned routes=open&0x45u,connected=open&1u;
    for(unsigned pass=0;pass<8;pass++)
        for(unsigned i=0;i<8;i++)if(connected&(1u<<i)){
            unsigned adjacent[2]={(i+1)%8,(i+7)%8};
            for(unsigned k=0;k<2;k++){
                unsigned j=adjacent[k];
                if((open&(1u<<j))&&abs((int)heights[i]-(int)heights[j])<=4
                    &&(entries[i]>>12)==(entries[j]>>12))
                    connected|=1u<<j;
            }
        }
    printf("NATIVE physical cave crown entry=%04x sem=%04x, ring=%02x cardinal routes=%02x connected=%02x\n",
        center,sem,open,routes,connected);
    // A naturally pre-existing blocked roof need not be on a plateau
    // detour. For the two historical formerly-open crown cells, this
    // is a new blocker and the exact previously available paths must
    // still have a dry alternate route.
    bool added=(x==2087191&&y==3191946)||(x==2922085&&y==3617562);
    if(added)assert((routes&1)&&(routes&~1u)&&((connected&routes)==routes));
    if(!(routes&1)||!(routes&~1u)||((connected&routes)!=routes))return;
    struct GgGrid g;ggLoad(&g);
    unsigned next;int here=g.ly*GG_W+g.lx,north=ggWorldIndex(&g,x,y-2);
    // The two exact native cave destinations have a bounded true-world
    // walking route around the actual raised cliff. One extends beyond
    // the current 35×34 view; do not pretend that a local failed search
    // would mean the upper plateau is unreachable.
    const char *documented=NULL;
    if(g.x==x&&g.y==y+2){
        if(x==2087191&&y==3191946)documented="N1E16N3W16";
        if(x==2922085&&y==3617562)documented="S9W20N11E1N2E19";
    }
    if(!documented&&!ggDryKey(&g,here,north,&next,true)){
        printf("NATIVE crown detour is connected in the actual loaded map; upper plateau not reachable from this local lower-bank view\n");
        return;
    }
    int startX=g.x,startY=g.y;
    struct GgRoute access,returnPath;
    bool reached=documented?cfDryPath(documented,x,y-2,&access):ggDryRoute(x,y-2,&access,false);
    if(!reached){
        assert(!documented); // Fixed exact native witness is mandatory.
        assert(ggReverse(&access,&returnPath,startX,startY));
        printf("NATIVE crown detour loaded-cell proof passed; upper route blocked by live movement\n");
        return;
    }
    assert(ggHeldWall(x,y-2,2));
    cfShot("09-crown-contact");
    // A corner supplies a two-step bypass of the new center. North
    // and at least one side must be connected through the open ring;
    // since south is the blocked portal, that route is the corresponding
    // northern diagonal in this 3x3.
    int side=(connected&4)?1:-1;
    unsigned corner=side>0?1u:7u,sideBit=side>0?2u:6u;
    assert((open&(1u<<corner))&&(open&(1u<<sideBit)));
    assert(hyStep(side>0?0:1,x+side,y-2));
    assert(hyStep(2,x+side,y-1));
    assert(ggHeldWall(x+side,y-1,side>0?1:0));
    cfShot("10-crown-bypass");
    assert(hyStep(3,x+side,y-2)&&hyStep(side>0?1:0,x,y-2));
    assert(documented?cfReversePath(&access,startX,startY):ggReverse(&access,&returnPath,startX,startY));
    printf("PASS native held crown contact and real two-step walking bypass, exact return via %u-step access path\n",access.steps);
}

static bool cfContact(int mouthX,int mouthY,int side,int maxDistance)
{
    for(int dist=1;dist<=maxDistance;dist++){
        int tx=mouthX+dist*side;
        unsigned e,s;
        if(!wfRead(tx,mouthY,&e,&s)||!(e&0xc00)||!AtlasTiles_IsCliff(e&1023)||(s&3))continue;
        unsigned below,meaning;
        if(!wfRead(tx,mouthY+1,&below,&meaning)||(meaning&3)||(below&0xc00))continue;
        if(!trWalkTo(tx,mouthY+1,24))continue;
        if(ggHeldWall(tx,mouthY+1,3)){
            cfShot(side<0?"02-west-wall":"03-east-wall");return true;
        }
    }
    return false;
}

/* An optional documented historical footpath can detour around a high
 * cliff to reach the identical comparison cave in an older world.
 * Every step still traverses the ready dry/native collision map and
 * uses hardware direction keys, with no coordinate assignment. */
static bool cfHistoricalWalk(const char *path,int gx,int gy)
{
    return cfDryPath(path,gx,gy,NULL);
}

static int caveLandformVisualTour(void)
{
    unsigned generation=core->busRead16(core,symbol("sAtlasGenerationVersion"));
    assert(generation>=44&&generation<=ATLAS_GENERATION_VERSION);
    assert(!core->busRead8(core,symbol("sAtlasHabitatFixtureMode")));trInit();
    unsigned hour=core->busRead8(core,symbol("gLocalTime")+2);assert(hour<24);
    core->rtc.value+=(int64_t)((12+24-hour)%24)*3600000;
    // Optional historical comparison target restricts which naturally
    // visited result is photographed; no direct location or RAM writes.
    const char *target=getenv("ATLAS_CAVE_LANDFORM_TARGET");
    const char *path=getenv("ATLAS_CAVE_LANDFORM_WALK");
    assert(!path||target);
    int targetX=0,targetY=0;char extra;
    if(target){assert(generation==44&&sscanf(target,"%d,%d%c",&targetX,&targetY,&extra)==2);}
    for(unsigned visit=0;visit<(target?22u:8u);visit++){
        foodGeo(48);frames(0,180);trWait();ltWaitPopup();
        if(core->busRead8(core,symbol("gAtlasGeoStatus"))!=1)continue;
        int x,y,lx,ly;trPosition(&x,&y,&lx,&ly);
        unsigned e,s;
        if(!wfRead(x,y-2,&e,&s)||(e&1023)!=175)continue;
        int mouthX=x,mouthY=y-2;
        if(target&&(mouthX!=targetX||mouthY!=targetY)){
            if(abs(huntDelta(targetX,mouthX))<=48&&abs(targetY-mouthY)<=48
                &&(path?cfHistoricalWalk(path,targetX,targetY+2):trWalkTo(targetX,targetY+2,180))){
                trPosition(&x,&y,&lx,&ly);
                assert(x==targetX&&y==targetY+2);
                assert(wfRead(x,y-2,&e,&s)&&(e&1023)==175);
                mouthX=x;mouthY=y-2;
                printf("NATIVE historical comparison site reached on foot after normal GEO\n");
            }else{
                printf("NATIVE comparison GEO result %u=(%d,%d), continue normal search\n",visit,mouthX,mouthY);
                continue;
            }
        }
        unsigned material=(s>>2)&3;
        printf("NATIVE Gen%u cave mouth seed=%u visit=%u mouth=(%d,%d) landing=(%d,%d) material=%u height=%u\n",
            generation,core->busRead32(core,symbol("gAtlasWorldSeed")),visit,mouthX,mouthY,x,y,material,s>>8);
        cfProfile(mouthX,mouthY);
        cfShot("01-mouth");
        if(generation==44)(void)ltCave39(mouthX,mouthY,lx,ly-2,material);
        else {
            cfPhysical45(mouthX,mouthY);
            bool crown=cfFacade45(mouthX,mouthY,material);
            // These two verified historical surfaces have an open
            // upper plateau. The new safe crown should be visible as a
            // complete real two-row doorway, never a compact fallback.
            if((mouthX==2087191&&mouthY==3191946)||(mouthX==2922085&&mouthY==3617562))assert(crown);
            if(crown)cfCrownDetour(mouthX,mouthY);
        }
        int contactReach=generation>=45?1:3;
        bool west=cfContact(mouthX,mouthY,-1,contactReach),east=cfContact(mouthX,mouthY,1,contactReach);
        printf("NATIVE cave solid flank contact west=%u east=%u\n",west,east);
        if(generation>=45)assert(west&&east);
        assert(trWalkTo(mouthX,mouthY+1,40));
        assert(!caveAnchor(trSave));
        unsigned terrain[400],surface=localPosition(trSave);
        int sx,sy;trPosition(&sx,&sy,&lx,&ly);
        assert(sx==mouthX&&sy==mouthY+1);
        for(unsigned i=0;i<400;i++)terrain[i]=caveTile(i);
        cfShot("04-approach");
        caveNorth(trSave,true);
        assert(caveAnchor(trSave)&&localPosition(trSave)==50&&(caveTile(30)&1023)==176&&!actors().mask);
        s32 ax,ay;nativeWorldPosition(&ax,&ay,TRUE);assert(ax==sx&&ay==sy);
        cfShot("05-inside");
        caveStep(trSave,20);
        featureColdContinue(48);
        assert(caveAnchor(trSave)&&localPosition(trSave)==70);
        nativeWorldPosition(&ax,&ay,TRUE);assert(ax==sx&&ay==sy);
        cfShot("06-cold-inside");
        caveStep(trSave,-20);
        caveNorth(trSave,false);
        assert(!caveAnchor(trSave)&&localPosition(trSave)==surface);
        trPosition(&x,&y,&lx,&ly);assert(x==sx&&y==sy);
        for(unsigned i=0;i<400;i++)assert(terrain[i]==caveTile(i));
        cfShot("07-return");
        featureColdContinue(48);trWait();
        assert(!caveAnchor(trSave)&&localPosition(trSave)==surface);
        trPosition(&x,&y,&lx,&ly);assert(x==sx&&y==sy);
        for(unsigned i=0;i<400;i++)assert(terrain[i]==caveTile(i));
        cfShot("08-cold-outside");
        printf("PASS native g%u cave entrance: all 400 surface entries restored by walk-out and cold Continue, inside anchor exact\n",generation);
        return 0;
    }
    fprintf(stderr,"No native cave mouth witnessed in bounded ordinary GEO attempts\n");return 3;
}
