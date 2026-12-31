/* Optional native read-only cave excursion. The host planner reads the loaded
 * geometry only to choose reproducible route targets; the game receives
 * ordinary D-pad, start-map-Remember/Guide and north-step input. */
static int clWalkable[400];
static unsigned char clMap[100][224],clText[13][224];

static int clBfs(int start,int dist[400],int prev[400])
{
    int q[400],n=1;const int step[]={-20,20,-1,1};
    assert(start>=0&&start<400&&clWalkable[start]);
    for(unsigned i=0;i<400;i++)dist[i]=prev[i]=-1;
    q[0]=start;dist[start]=0;prev[start]=start;
    for(int i=0;i<n;i++){
        int p=q[i];assert(p%20>0&&p%20<19&&p>=20&&p<380);
        for(int d=0;d<4;d++){
            int v=p+step[d];assert(v>=0&&v<400);
            if(clWalkable[v]&&dist[v]<0){dist[v]=dist[p]+1;prev[v]=p;q[n++]=v;}
        }
    }
    return n;
}
static bool clBroad(int i)
{
    int x=i%20,y=i/20;if(x<1||x>18||y<1||y>18)return false;
    for(int dy=-1;dy<=1;dy++)for(int dx=-1;dx<=1;dx++)if(!clWalkable[i+dy*20+dx])return false;
    return true;
}
static void clFollow(uint32_t save,int goal)
{
    int start=localPosition(save),dist[400],prev[400],path[400],n=0;
    clBfs(start,dist,prev);assert(dist[goal]>=0);
    for(int p=goal;p!=start;p=prev[p])path[n++]=p-prev[p];
    assert(n==dist[goal]);unsigned begin=elapsedFrames;
    for(int i=n-1;i>=0;i--)caveStep(save,path[i]);
    assert(localPosition(save)==goal);
    printf("ACTUAL cave foot route (%d,%d)->(%d,%d): committed %d steps, %u native displays\n",start%20,start/20,goal%20,goal/20,n,elapsedFrames-begin);
}
static void clBits(const struct AtlasSaveState *state,u8 bits[50])
{
    struct CaveObserverRecord records[ATLAS_DISCOVERY_MAX_CHUNKS];unsigned idx;
    caveObserverRecords(state,records,&idx);caveObserverBits(state,&records[idx],bits);
}
static bool clSeen(const u8 bits[50],int at){return !!(bits[at/8]&(1u<<(at%8)));}
static void clRect(int x,int y,int w,int h,unsigned color)
{
    for(int j=y;j<y+h;j++)for(int i=x;i<x+w;i++)
        if(i>=0&&i<224&&j>=0&&j<100)clMap[j][i]=color;
}
static unsigned clWindowPixel(uint32_t data,unsigned x,unsigned y)
{
    unsigned off=32*(y/8*28+x/8)+(y%8)*4+(x%8)/2;
    return (core->busRead8(core,data+off)>>(4*(x&1)))&15;
}
static uint32_t clWindow(void)
{
    uint32_t w=symbol("gWindows");
    assert(core->busRead8(core,w+1)==1&&core->busRead8(core,w+2)==0
        && core->busRead8(core,w+3)==28&&core->busRead8(core,w+4)==20&&core->busRead8(core,w+5)==15);
    return core->busRead32(core,w+8);
}
static unsigned clGlyph(char c)
{
    if(c>='A'&&c<='Z')return 0xbb+c-'A';
    if(c>='a'&&c<='z')return 0xd5+c-'a';
    if(c>='0'&&c<='9')return 0xa1+c-'0';
    if(c==':')return 0xf0;
    if(c=='-')return 0xae;
    assert(c==' ');return 0;
}
static void clCheckText(const char *text,unsigned y0,unsigned skip)
{
    uint32_t font=symbol("gFontSmallLatinGlyphs"),widths=symbol("gFontSmallLatinGlyphWidths"),lookup=symbol("sFontHalfRowLookupTable"),data=clWindow();
    memset(clText,0,sizeof clText);unsigned x=0;
    for(const char *p=text;*p;p++){
        unsigned g=clGlyph(*p),w=core->busRead8(core,widths+g);assert(w&&w<=8&&x+w<=224);
        for(unsigned y=0;y<13;y++){
            unsigned raw=core->busRead16(core,font+64*g+2*(y<8?y:0x10+y-8));
            uint32_t glyph=(uint32_t)core->busRead16(core,lookup+2*(raw&255))<<16|core->busRead16(core,lookup+2*(raw>>8));
            for(unsigned xx=0;xx<w;xx++)clText[y][x+xx]=(glyph>>(4*xx))&15;
        }
        x+=w;
    }
    unsigned misses=0;
    for(unsigned y=skip;y<12;y++)for(unsigned xx=0;xx<224;xx++){
        unsigned pix=clWindowPixel(data,xx,y0+y),expect=clText[y][xx];
        if(pix!=expect){if(misses<8)fprintf(stderr,"Text '%s' differs x%u y%u expected%u actual%u\n",text,xx,y,expect,pix);misses++;}
    }
    assert(!misses);
    for(unsigned y=skip;y<12;y++)for(unsigned xx=0;xx<224;xx++)
        assert(spFrameColor(8+xx,y0+y)==core->busRead16(core,0x05000000+32*15+2*clText[y][xx]));
    printf("PASS native exact readable '%s' (%u pixels wide)\n",text,x);
}
static bool clLocalMap(uint32_t save,bool active,const char *footer,const char *path)
{
    mapWait();assert(core->busRead8(core,symbol("sDiscoveryLayer"))==ATLAS_DISCOVERY_CAVE
        && !core->busRead8(core,symbol("sCaveOverview"))&&!core->busRead8(core,symbol("sAtlasMapZoom")));
    assert((s32)core->busRead32(core,symbol("sCaveX"))==caveObservedX
        && (s32)core->busRead32(core,symbol("sCaveY"))==caveObservedY);
    int cx=(s32)core->busRead32(core,symbol("sAtlasMapCursorX")),cy=(s32)core->busRead32(core,symbol("sAtlasMapCursorY"));
    struct AtlasSaveState state;mapSnapshot(&state);u8 bits[50];clBits(&state,bits);
    bool former=getenv("ATLAS_CAVE_LADDER_BASELINE")!=NULL;
    bool marker=active&&clSeen(bits,50)&&!former;
    memset(clMap,0,sizeof clMap);
    for(int i=0;i<400;i++)if(clSeen(bits,i))
        clRect((i%20-cx+28)*4,(i/20-cy+12)*4,4,4,clWalkable[i]?6:11);
    int x=(10-cx+28)*4,y=(2-cy+12)*4;
    if(marker){clRect(x,y,1,4,5);clRect(x+3,y,1,4,5);clRect(x+1,y+1,2,1,5);}
    unsigned dest=state.journal[ATLAS_DESTINATION_OFFSET];
    for(unsigned slot=0;slot<ATLAS_MAP_PIN_COUNT;slot++){
        const u8 *p=state.journal+ATLAS_PIN_OFFSET+slot*ATLAS_PIN_BYTES;
        unsigned m=readJournal16(p+8);
        if((m&3)!=3||(s32)readJournal32(p)!=caveObservedX||(s32)readJournal32(p+4)!=caveObservedY)continue;
        unsigned at=m>>2;assert(at<400);
        int px=((int)(at%20)-cx+28)*4,py=((int)(at/20)-cy+12)*4;
        clRect(px+1,py+1,2,2,10);
        if(dest==slot+1){clRect(px,py,1,1,10);clRect(px+3,py,1,1,10);clRect(px,py+3,1,1,10);clRect(px+3,py+3,1,1,10);}
    }
    if(active){
        int at=localPosition(save);
        clRect((at%20-cx+28)*4+1,(at/20-cy+12)*4+1,2,2,8);
    }
    clRect(112,50,1,3,1); // preexisting cursor is always last
    uint32_t data=clWindow();unsigned n=0;
    for(unsigned yy=0;yy<100;yy++)for(unsigned xx=0;xx<224;xx++){
        unsigned pix=clWindowPixel(data,xx,28+yy),expect=clMap[yy][xx];
        if(pix!=expect){if(n<10)fprintf(stderr,"Local cave raster x%u y%u expected%u actual%u\n",xx,yy,expect,pix);n++;}
    }
    assert(!n);
    for(unsigned yy=0;yy<100;yy++)for(unsigned xx=0;xx<224;xx++)
        assert(spFrameColor(8+xx,28+yy)==core->busRead16(core,0x05000000+32*15+2*clMap[yy][xx]));
    bool on=marker&&cx==10&&cy==2;
    clCheckText(on?"Ladder approach":"Discovered cave",12,1);
    if(!footer)footer=marker?"Gold: you  Cream: pins  Rails: exit":"Gold: you  Cream: pins  Gray: archive";
    clCheckText(footer,132,0);shot(path);
    printf("PASS actual cave-local map 22400 window/hardware pixels: marker=%u active=%u cursor=(%d,%d) Guide=%u\n",marker,active,cx,cy,dest);
    return marker;
}
// A pin on the actual surface stays selected while the player walks through
// a cave. Debug's existing cave site selection is setup only; no game writes,
// route injection or pin edits. The same controller tour also replays the
// pre-change ROM so the missing leg is observed, not inferred from code.
static void clReturnTour(uint32_t save)
{
    const bool old=getenv("ATLAS_CAVE_RETURN_BASELINE")!=NULL;
    struct AtlasSaveState marked,before,after;
    s32 sx,sy;int start=localPosition(save);
    frames(0,240);nativeWorldPosition(&sx,&sy,FALSE);
    mapOpen(ATLAS_DISCOVERY_SURFACE);mapRecenter();
    mapPinMenu(ATLAS_MAP_PIN_GUIDE);mapSnapshot(&marked);mapClose();
    assert(marked.journal[ATLAS_DESTINATION_OFFSET]==1
        &&(s32)readJournal32(marked.journal+ATLAS_PIN_OFFSET)==sx
        &&(s32)readJournal32(marked.journal+ATLAS_PIN_OFFSET+4)==sy
        &&readJournal16(marked.journal+ATLAS_PIN_OFFSET+8)==1);
    caveStep(save,-20);caveNorth(save,true);assert(localPosition(save)==50);
    nativeWorldPosition(&caveObservedX,&caveObservedY,TRUE);
    assert(caveObservedX==sx&&caveObservedY==sy-1);
    for(int i=0;i<400;i++)clWalkable[i]=!(caveTile(i)&0xc00);
    clFollow(save,296);mapSnapshot(&before);
    u8 bits[50];clBits(&before,bits);assert(clSeen(bits,50)&&clSeen(bits,296));
    frames(4,2);frames(0,2);cueWait(3);
    pinCueText(old?"Pin: change layer":"Exit NW 13 tiles","build/atlas-emulator/return-room-field.ppm");
    mapOpen(ATLAS_DISCOVERY_CAVE);
    clLocalMap(save,true,old?"Guide: change layer - Field SEL":"Exit NW 13 tiles - Field SEL",
        "build/atlas-emulator/return-room-map.ppm");
    mapSnapshot(&after);mapCheckDiscovery(&before,&after);mapClose();
    clFollow(save,50);
    if(old){frames(4,2);frames(0,2);}
    cueWait(3);pinCueText(old?"Pin: change layer":"Ladder: walk up","build/atlas-emulator/return-approach.ppm");
    mapOpen(ATLAS_DISCOVERY_CAVE);
    clLocalMap(save,true,old?"Guide: change layer - Field SEL":"Ladder: walk up - Field SEL",
        "build/atlas-emulator/return-approach-map.ppm");
    mapClose();
    featureColdContinue(48);assert(localPosition(save)==50);
    mapSnapshot(&after);
    assert(!memcmp(marked.journal+ATLAS_PIN_OFFSET,after.journal+ATLAS_PIN_OFFSET,
        ATLAS_JOURNAL_BYTES-ATLAS_PIN_OFFSET));
    frames(4,2);frames(0,2);cueWait(3);
    pinCueText(old?"Pin: change layer":"Ladder: walk up","build/atlas-emulator/return-cold-field.ppm");
    caveNorth(save,false);assert(localPosition(save)==start-20);
    frames(4,2);frames(0,2);cueWait(3);
    pinCueText(old?"Pin S 1 tiles":"Pin S 1 tile","build/atlas-emulator/return-surface.ppm");
    caveStep(save,20);assert(localPosition(save)==start);cueWait(4);
    pinCueText("Pin reached!","build/atlas-emulator/return-pin.ppm");
    mapSnapshot(&after);
    assert(!memcmp(marked.journal+ATLAS_PIN_OFFSET,after.journal+ATLAS_PIN_OFFSET,
        ATLAS_JOURNAL_BYTES-ATLAS_PIN_OFFSET));
    printf("PASS %s: 40 native cave strides, field SELECT and Start map, Save/Continue, north-step exit, original surface-pin arrival; no pin changes\n",old?"pre-change control":"known exit leg");
}
static void caveLadderTour(uint32_t save)
{
    if(getenv("ATLAS_CAVE_RETURN")){clReturnTour(save);return;}
    bool former=getenv("ATLAS_CAVE_LADDER_BASELINE")!=NULL;
    frames(0,240);caveStep(save,-20);int surface=localPosition(save);
    unsigned tiles[400];for(int i=0;i<400;i++)tiles[i]=caveTile(i);
    caveNorth(save,true);assert(localPosition(save)==50&&!actors().mask);
    nativeWorldPosition(&caveObservedX,&caveObservedY,TRUE);
    assert(caveObservedX==2087175&&caveObservedY==3191961);
    struct AtlasSaveState entry,now,after;mapSnapshot(&entry);u8 bits[50];clBits(&entry,bits);
    assert(entry.seed==2928217779&&clSeen(bits,50));
    for(int i=0;i<400;i++)clWalkable[i]=!(caveTile(i)&0xc00);
    int d[400],p[400],n=clBfs(50,d,p),deep=0,broad=0;
    for(int i=0;i<400;i++){if(d[i]>deep)deep=d[i];if(d[i]>=10&&clBroad(i))broad++;}
    assert(n==129&&deep==22&&broad==15);
    const int a=84,b=296;assert(clBroad(a)&&clBroad(b)&&d[a]==18&&d[b]==20);
    int bt[400],bp[400];clBfs(a,bt,bp);assert(bt[b]==22);
    printf("PASS actual cave anchor (%d,%d) seed %u open=%d deepest=%d broad inner centers=%d exact native room A(4,4) B(16,14)\n",caveObservedX,caveObservedY,entry.seed,n,deep,broad);
    mapOpen(ATLAS_DISCOVERY_CAVE);
    assert(clLocalMap(save,true,NULL,"build/atlas-emulator/ladder-entry-overlap.ppm")==!former);
    mapSnapshot(&now);mapCheckDiscovery(&entry,&now);mapClose();
    clFollow(save,a);assert(!actors().mask);shot("build/atlas-emulator/ladder-room-a.ppm");
    mapSnapshot(&now);clBits(&now,bits);assert(clSeen(bits,50)&&clSeen(bits,a));
    mapOpen(ATLAS_DISCOVERY_CAVE);
    assert(clLocalMap(save,true,NULL,"build/atlas-emulator/ladder-a-map.ppm")==!former);
    mapSnapshot(&after);mapCheckDiscovery(&now,&after);
    mapRememberExpected(0,caveObservedX,caveObservedY,3|(a<<2),NULL,"build/atlas-emulator/ladder-remember-a.ppm");
    mapClose();clFollow(save,b);assert(!actors().mask);shot("build/atlas-emulator/ladder-room-b.ppm");
    mapSnapshot(&now);clBits(&now,bits);assert(clSeen(bits,50)&&clSeen(bits,a)&&clSeen(bits,b)&&!now.journal[ATLAS_DESTINATION_OFFSET]);
    mapOpen(ATLAS_DISCOVERY_CAVE);mapZoom(0);mapRecenter();
    assert(clLocalMap(save,true,NULL,"build/atlas-emulator/ladder-b-map.ppm")==!former);
    spGuideCursor(10,2);mapSnapshot(&after);mapCheckDiscovery(&now,&after);
    assert(clLocalMap(save,true,NULL,"build/atlas-emulator/ladder-exact-cursor.ppm")==!former);
    mapPinMenu(ATLAS_MAP_PIN_GUIDE);mapSnapshot(&after);
    const u8 *r=after.journal+ATLAS_PIN_OFFSET+ATLAS_PIN_BYTES;
    assert(after.journal[ATLAS_DESTINATION_OFFSET]==2&&(s32)readJournal32(r)==caveObservedX
        &&(s32)readJournal32(r+4)==caveObservedY&&readJournal16(r+8)==(3|(50<<2)));
    struct AtlasSaveState expected=now;
    memcpy(expected.journal+ATLAS_PIN_OFFSET+ATLAS_PIN_BYTES,r,ATLAS_PIN_BYTES);expected.journal[ATLAS_DESTINATION_OFFSET]=2;
    assert(now.count==after.count&&now.version==after.version&&now.seed==after.seed
        &&!memcmp(expected.journal,after.journal,sizeof after.journal));
    assert(clLocalMap(save,true,"Guide NW 13 tiles - Field SEL","build/atlas-emulator/ladder-selected-overlap.ppm")==!former);
    mapClose();cueWait(3);pinCueText("Pin NW 13 tiles","build/atlas-emulator/ladder-field-guide.ppm");
    clFollow(save,50);cueWait(4);pinCueText("Pin reached!","build/atlas-emulator/ladder-arrival.ppm");
    mapOpen(ATLAS_DISCOVERY_CAVE);
    assert(clLocalMap(save,true,"Guide Here 0 tiles - Field SEL","build/atlas-emulator/ladder-all-overlap.ppm")==!former);
    mapSnapshot(&now);assert(!memcmp(after.journal+ATLAS_PIN_OFFSET,now.journal+ATLAS_PIN_OFFSET,ATLAS_JOURNAL_BYTES-ATLAS_PIN_OFFSET));
    mapClose();
    // Actual ordinary cave Save and cold Continue retain both pins and
    // the discovered approach; the landmark is recomputed, never saved.
    featureColdContinue(48);mapSnapshot(&now);
    assert(localPosition(save)==50&&!memcmp(after.journal+ATLAS_PIN_OFFSET,now.journal+ATLAS_PIN_OFFSET,ATLAS_JOURNAL_BYTES-ATLAS_PIN_OFFSET));
    mapOpen(ATLAS_DISCOVERY_CAVE);
    assert(clLocalMap(save,true,"Guide Here 0 tiles - Field SEL","build/atlas-emulator/ladder-cold-continue.ppm")==!former);
    mapClose();caveNorth(save,false);assert(localPosition(save)==surface);
    for(int i=0;i<400;i++)assert(tiles[i]==caveTile(i));
    mapSnapshot(&now);assert(!memcmp(after.journal+ATLAS_PIN_OFFSET,now.journal+ATLAS_PIN_OFFSET,ATLAS_JOURNAL_BYTES-ATLAS_PIN_OFFSET));
    mapOpen(ATLAS_DISCOVERY_SURFACE);mapSnapshot(&now);
    shot("build/atlas-emulator/ladder-surface-control.ppm");
    press(4);mapWait();assert(core->busRead8(core,symbol("sDiscoveryLayer"))==ATLAS_DISCOVERY_UNDERWATER);
    shot("build/atlas-emulator/ladder-underwater-control.ppm");
    press(4);mapWait();assert(core->busRead8(core,symbol("sDiscoveryLayer"))==ATLAS_DISCOVERY_CAVE&&core->busRead8(core,symbol("sCaveOverview")));
    shot("build/atlas-emulator/ladder-archive-overview.ppm");press(1);mapWait();
    assert(!core->busRead8(core,symbol("sCaveOverview")));
    // Known archived exact cave map remains unannotated from the surface.
    assert(!clLocalMap(save,false,"Entrance Here 0 tiles - Field SEL","build/atlas-emulator/ladder-archived-control.ppm"));
    spGuideCursor(10,2);
    assert(!clLocalMap(save,false,"Entrance Here 0 tiles - Field SEL","build/atlas-emulator/ladder-archived-cursor.ppm"));
    mapSnapshot(&after);mapCheckDiscovery(&now,&after);mapRecenter();mapClose();
    puts("PASS ordinary cave two-room exploration, remembered chamber, exact ladder Guide, cold Continue, preserved surface tiles and archive/layer/fog controls");
}
