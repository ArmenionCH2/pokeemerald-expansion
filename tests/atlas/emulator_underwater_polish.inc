/* Real natural Generation 45/46 seabed comparison using fixed RTC,
 * controller-only surface routes, dive/ascent, and read-only geometry and
 * native BG/VRAM probes. Both versions walk the same frozen naturally
 * selected centers, so appearance comparisons remain position-identical. */
static unsigned upRooms,upRockContacts,upPlantContacts,upSwimMoves,upExpiryTests,upShallowTransitions;
static unsigned upSunlitMarine,upDeepMarine,upFreshScenes,upMarineScenes;
static unsigned upWeatherTests,upWeatherRestore,upWetWeatherProofs,upVisibleBubbleTests;
static unsigned upSavedWeather;
static int upSiteX[5],upSiteY[5];
static bool upPassable(unsigned gen,int x,int y)
{
    return sbDistance(x,y)>=3 && !AtlasBed_Solid(sbClassAs(gen,x,y));
}
static unsigned upComponent(const unsigned char cells[117],unsigned value)
{
    unsigned char seen[117]={0};unsigned best=0;
    for(unsigned i=0;i<117;i++){
        if(seen[i] || cells[i]!=value)continue;
        unsigned q[117],head=0,tail=0;q[tail++]=i;seen[i]=1;
        while(head<tail){
            unsigned p=q[head++];
            for(unsigned d=0;d<4;d++){
                int x=(int)(p%13)+ttDx[d],y=(int)(p/13)+ttDy[d];
                if(x<0||x>=13||y<0||y>=9)continue;
                unsigned n=13*y+x;
                if(!seen[n]&&cells[n]==value){seen[n]=1;q[tail++]=n;}
            }
        }
        if(tail>best)best=tail;
    }
    return best;
}
static void upShot(unsigned form,unsigned visit,const char *label)
{
    char path[160];snprintf(path,sizeof(path),
        "build/atlas-emulator/g%u-underwater-polish-%u-%u-%s.ppm",sbGen,form,visit,label);
    shot(path);
}
static unsigned upRole(struct AtlasBedCell b)
{
    if(AtlasBed_Solid(b))return 2;
    if(sbPlant(b))return 1;
    return 0;
}
/* Frozen same-camera natural sites selected by paired old/current host
 * geometry and verified controller-only native search. Keeping exact
 * world locations prevents a new plant classifier from accidentally
 * selecting a more favorable new scene instead of proving a true
 * before/after comparison. Four sites were witnessed in real mGBA,
 * the cold shelf is an additional paired natural GEO witness. */
static const int upSites[5][2]={
    {22114231,-5532747}, // opening river
    {31899716,1915169}, // fourth warm coast destination
    {32714670,1915157}, // fifth warm coast destination
    {24908273,-6171138}, // fourth lake destination
    {3339597,9065772}, // second Ice Shore destination, cold kelp shelf
};
/* Recover expected oriented native words from independent visible-ring
 * geometry and linked art table. Render words are observed, never written. */
static void upExpected46(int x,int y,uint32_t table,unsigned out[8])
{
    unsigned e,s;assert(trRing(x,y,&e,&s));
    bool wet=sbWet(x,y);
    struct AtlasBedCell bed=wet?sbClass(x,y):(struct AtlasBedCell){ATLAS_BED_STONE,ATLAS_BED_BARE,0,0};
    bool solid=!wet||AtlasBed_Solid(bed);
    unsigned walls=0;
    if(solid||bed.relief==1){
        static const int dx[]={0,1,0,-1},dy[]={-1,0,1,0};
        for(unsigned i=0;i<4;i++)if(!sbWet(x+dx[i],y+dy[i])||sbSolid(x+dx[i],y+dy[i]))walls|=1u<<i;
    }
    bool dark=wet&&!solid&&(s&3)==ATLAS_SEA&&bed.tone==1;
    bool abyss=dark&&sbFloor(x,y)+32<ATLAS_PLAN_SEA;
    unsigned palette=abyss?9:dark?10:11;
    for(unsigned q=0;q<4;q++){
        unsigned vertical=(q&2)?2:0,horizontal=(q&1)?1:3;
        unsigned a=!!(walls&(1u<<vertical)),b=!!(walls&(1u<<horizontal));
        unsigned exposed=(!a)|((!b)<<1),covered=a|(b<<1);
        unsigned base,flags=0,overlay=0,opalette=11;
        if(solid){
            base=(exposed==1?8:exposed==2?12:exposed==3?16:32)+q;
            out[q]=core->busRead16(core,table+2*base);
            if(wet&&bed.feature==ATLAS_BED_ROCK&&!walls){overlay=20+q;opalette=7;}
        }else{
            base=abyss?4:((bed.substrate?2:0)+(q==1||q==2));
            if(!dark&&bed.relief==1&&covered){
                base=4+covered;
                flags=covered==1?(q&2)<<10:covered==2?((q&1)^1)<<10:q<<10;
            }
            out[q]=(core->busRead16(core,table+2*base)&1023)|flags|(palette<<12);
            if(!dark&&(bed.feature==ATLAS_BED_EELGRASS||bed.feature==ATLAS_BED_KELP)){
                overlay=24+q;opalette=bed.feature==ATLAS_BED_KELP?6:8;
            }else if(!dark&&bed.feature==ATLAS_BED_CORAL)overlay=28+q;
        }
        out[q+4]=overlay?(core->busRead16(core,table+2*overlay)&1023)|(opalette<<12):0;
    }
}
/* Gen46 requests the genuine Emerald underwater bubbles weather without
 * overwriting the player's saved regional weather. Verify weather cleanup,
 * sprite callback identity, on-screen hardware OAM and native restoration.
 * No weather or sprite state is modified by this observer. */
static unsigned upRegionalWeather(void)
{
    return core->busRead8(core,core->busRead32(core,symbol("gSaveBlock1Ptr"))+0x2e);
}
static void upWeather(bool submerged)
{
    if(sbGen<46)return;
    uint32_t weather=symbol("gWeather");
    unsigned bubble=symbol("UpdateBubbleSprite")&~1u;
    unsigned rain=symbol("UpdateRainSprite")&~1u,waitRain=symbol("WaitRainSprite")&~1u;
    unsigned snow=symbol("UpdateSnowflakeSprite")&~1u;
    unsigned target=submerged?14:upSavedWeather;
    unsigned elapsed=0,wet=0,live=0,visible=0;
    for(;elapsed<=220;elapsed++){
        live=wet=visible=0;
        for(unsigned i=0;i<64;i++){
            uint32_t spr=spritesAddr+i*0x44;
            unsigned flags=core->busRead8(core,spr+0x3e);
            if(!(flags&1))continue;
            unsigned cb=core->busRead32(core,spr+0x1c)&~1u;
            wet+=cb==rain||cb==waitRain||cb==snow;
            if(cb!=bubble)continue;
            live++;
            unsigned a0=core->busRead16(core,spr),a1=core->busRead16(core,spr+2),a2=core->busRead16(core,spr+4);
            if(!(flags&4) && (a0&255)<160 && (a1&511)<240 && oamMatch(a0,a1,a2))visible++;
        }
        assert(upRegionalWeather()==upSavedWeather);
        bool settled=core->busRead8(core,weather+528)==target&&core->busRead8(core,weather+529)==target
            &&(!submerged||core->busRead8(core,weather+530))&&core->busRead8(core,weather+531)
            &&core->busRead8(core,weather+512)==core->busRead8(core,weather+513)
            &&(!submerged||!core->busRead8(core,weather+512));
        // Native bubble spawners also choose off-camera coordinates. Keep
        // live callback and complete surface weather cleanup strict at
        // every site; actual on-screen hardware is required in the suite,
        // not for every natural position.
        if(settled&&(submerged?(!wet&&live&&(visible||upVisibleBubbleTests||sbGen>=47)):!live))break;
        assert(!!core->busRead16(core,layerBreath)==submerged);
        sbFrames(0,1);
    }
    if(elapsed>220)fprintf(stderr,"Underwater weather timeout: submerged=%u current/next=%u/%u complete=%u saved=%u wet=%u bubbles=%u visible=%u\n",submerged,core->busRead8(core,weather+528),core->busRead8(core,weather+529),core->busRead8(core,weather+531),upRegionalWeather(),wet,live,visible);
    assert(elapsed<=220);
    if(submerged){upWeatherTests++;upVisibleBubbleTests+=visible>0;upWetWeatherProofs+=upSavedWeather==3||upSavedWeather==4;}
    else upWeatherRestore++;
    printf("PASS g46 native weather: submerged=%u current=%u saved=%u live bubbles=%u visible hardware=%u rain/snow sprites=%u transition frames=%u\n",submerged,target,upSavedWeather,live,visible,wet,elapsed);
}
static unsigned upSpriteRow(unsigned y){return (y/8)*16+y%8;}
static void upReadableAvatar(void)
{
    if(sbGen<46)return;
    uint32_t spr=spritesAddr+0x44*core->busRead8(core,trPlayer()+0x23);
    assert(core->busRead8(core,spr+0x3e)&1);
    unsigned a0=core->busRead16(core,spr),a1=core->busRead16(core,spr+2),a2=core->busRead16(core,spr+4);
    assert(oamMatch(a0,a1,a2));
    uint32_t image=core->busRead32(core,spr+0x0c);
    assert(core->busRead16(core,image+4)==256&&core->busRead8(core,image+6));
    uint32_t avatar=core->busRead32(core,image),obj=0x06010000+32*(a2&1023),frame=symbol("sSwimFrame");
    bool matched=false;unsigned inks=0,used=0;
    for(unsigned pose=0;pose<3;pose++){
        bool equal=true;
        unsigned pixelsNonzero=0,colors=0;
        for(unsigned y=9;y<=25;y++)for(unsigned half=0;half<2;half++){
            unsigned src=4*(upSpriteRow(y)+half*8),dst=4*(upSpriteRow(y+4)+half*8);
            unsigned word=core->busRead32(core,obj+dst);
            equal&=word==core->busRead32(core,avatar+pose*256+src)&&word==core->busRead32(core,frame+dst);
            for(unsigned n=0;n<8;n++)if((word>>(4*n))&15){pixelsNonzero++;colors|=1u<<((word>>(4*n))&15);}
        }
        if(equal){matched=true;inks=pixelsNonzero;used=colors;break;}
    }
    assert(matched&&inks>=30&&used&&(used&(used-1)));
    unsigned colors=0,minL=93,maxL=0;
    for(unsigned i=1;i<16;i++)if(used&(1u<<i)){
        unsigned index=256+16*(a2>>12)+i;
        unsigned c=core->busRead16(core,0x05000000+2*index);
        unsigned expected=core->busRead16(core,symbol("gPlttBufferUnfaded")+2*index);
        assert(c==expected);
        unsigned l=(c&31)+((c>>5)&31)+((c>>10)&31);
        if(l<minL)minL=l;if(l>maxL)maxL=l;colors++;
    }
    assert(colors>=3&&maxL-minL>=16);
    printf("PASS Gen46 readable avatar native OBJ hardware/source rows: %u opaque own-avatar pixels, %u native colors, contrast range=%u..%u\n",inks,colors,minL,maxL);
}
static void upScene(unsigned form,unsigned visit,const char *name)
{
    trWait();upWeather(true);checkBedWithFrames(1,sbFrames);sbPalette(true);upReadableAvatar();
    int x,y,lx,ly;trPosition(&x,&y,&lx,&ly);
    assert(upPassable(sbGen,x,y));
    unsigned roleCounts[6]={0},wet=0,open=0,solid=0,deep=0,substrates[3]={0};
    unsigned char cells[117]={0};
    unsigned valid=0;
    uint32_t map=core->busRead32(core,trMap+8);
    for(int dy=-4;dy<=4;dy++)for(int dx=-6;dx<=6;dx++){
        unsigned e,s;
        assert(trRing(x+dx,y+dy,&e,&s));
        assert(e==core->busRead16(core,map+2*((ly+dy)*35+lx+dx)));
        if(!sbWet(x+dx,y+dy))continue;
        struct AtlasBedCell b=sbClass(x+dx,y+dy);
        assert(b.feature<6&&b.substrate<3);
        roleCounts[b.feature]++;substrates[b.substrate]++;
        wet++;open+=!AtlasBed_Solid(b);solid+=AtlasBed_Solid(b);
        deep+=sbDistance(x+dx,y+dy)>=3;
        cells[(dy+4)*13+dx+6]=upRole(b);
        valid++;
    }
    assert(valid&&open&&deep);
    unsigned floor=form==ATLAS_SEA?sbFloor(x,y):ATLAS_PLAN_SEA;
    unsigned drop=floor<ATLAS_PLAN_SEA?ATLAS_PLAN_SEA-floor:0;
    printf("NATIVE underwater g%u form=%u visit=%u coordinate=(%d,%d) actual dive depth-bank=%u macro floor=%u drop=%u wet=%u deep=%u open=%u solid=%u largest connected rock=%u plants=%u substrate=%u/%u/%u features=%u/%u/%u/%u/%u/%u\n",
           sbGen,form,visit,x,y,sbDistance(x,y),floor,drop,wet,deep,open,solid,
           upComponent(cells,2),upComponent(cells,1),substrates[0],substrates[1],substrates[2],
           roleCounts[0],roleCounts[1],roleCounts[2],roleCounts[3],roleCounts[4],roleCounts[5]);
    // Preserve frozen historical art; for current art, verify every
    // native VRAM glyph directly against the newly linked art and exact
    // semantic distinction of floor, solid wall, and passable overlays.
    if(sbGen<=45)sbArtScene(form,visit);
    else {
        uint32_t table=symbol("gAtlasBedWords46"),art=symbol("gAtlasBedTiles46");
        unsigned first=core->busRead16(core,table)&1023;
        unsigned floorWords=0,detailWords=0,visibleSolid=0,normalFloors=0,deepFloors=0;
        for(unsigned i=0;i<36;i++)for(unsigned byte=0;byte<32;byte++)
            assert(core->busRead8(core,0x06000000+32*(first+i)+byte)==core->busRead8(core,art+32*i+byte));
        for(int dy=-4;dy<=4;dy++)for(int dx=-6;dx<=6;dx++){
            unsigned e,s;assert(trRing(x+dx,y+dy,&e,&s));
            bool wet=sbWet(x+dx,y+dy);
            struct AtlasBedCell bed=sbClass(x+dx,y+dy);
            bool blocked=!wet||AtlasBed_Solid(bed);
            unsigned b[4],m[4],t[4];
            hyLayers(lx+dx,ly+dy,3,b);hyLayers(lx+dx,ly+dy,2,m);hyLayers(lx+dx,ly+dy,1,t);
            bool stone=false;
            unsigned expected[8];upExpected46(x+dx,y+dy,table,expected);
            for(unsigned q=0;q<4;q++){
                unsigned id=(b[q]&1023),overlay=m[q]&1023;
                assert(id>=first&&id<first+36);
                unsigned offset=id-first;
                bool solidArt=(offset>=8&&offset<20)||(offset>=32&&offset<36);
                assert(solidArt==blocked);stone|=solidArt;
                assert(!t[q]);floorWords++;
                if(blocked)assert((b[q]>>12)==11);
                else {
                    assert(offset<8);
                    unsigned bank=b[q]>>12;
                    assert(bank>=9&&bank<=11);
                    assert(offset!=4||((s&3)==ATLAS_SEA&&sbDistance(x+dx,y+dy)>=5&&sbFloor(x+dx,y+dy)+32<ATLAS_PLAN_SEA));
                    normalFloors+=bank==11;deepFloors+=bank==9;
                }
                if(overlay){
                    assert(overlay>=first+20&&overlay<first+32);
                    detailWords++;
                }
                if(wet&&sbPlant(bed))assert(overlay>=first+24&&overlay<first+32);
                else if(!blocked)assert(!overlay);
                // Match complete oriented native word (palette, flips, tile).
                // River fords use the older separate native escape layer.
                if((s&3)!=ATLAS_RIVER||sbDistance(x+dx,y+dy)>=3){
                    assert(b[q]==expected[q]&&m[q]==expected[q+4]);
                }
            }
            visibleSolid+=stone&&wet;
        }
        assert(floorWords==117*4&&visibleSolid==solid);
        printf("PASS g46 all 36 new VRAM glyphs byte-identical linked art; native BG3 %u floor words, BG2 %u details, %u visible physical solid cells, normal=%u deep=%u\n",
            floorWords,detailWords,visibleSolid,normalFloors,deepFloors);
    }
    upShot(form,visit,name);
}
/* Bounded underwater search from the actual center to a neighboring
 * solid wall or a contiguous passable plant patch. Recompute no path
 * through dry, shallow or blocking seabed. Test both sides by real
 * controller strides, preserving the comparison center. */
static bool upContact(unsigned form,unsigned visit,unsigned kind)
{
    bool plant=kind==1,shallow=kind==2;
    int x,y,lx,ly;trPosition(&x,&y,&lx,&ly);
    int parent[81],dist[81],queue[81],head=0,tail=0,chosen=-1;
    unsigned key[81],contact=4;
    for(unsigned i=0;i<81;i++)parent[i]=-1;
    parent[40]=40;dist[40]=0;queue[tail++]=40;
    while(head<tail&&chosen<0){
        int at=queue[head++],cx=x+at%9-4,cy=y+at/9-4;
        if(dist[at]>4)continue;
        for(unsigned d=0;d<4;d++){
            int nx=cx+ttDx[d],ny=cy+ttDy[d];
            if(!sbWet(nx,ny))continue;
            unsigned depth=sbDistance(nx,ny);
            if(shallow){if(depth>0&&depth<3){chosen=at;contact=d;break;}continue;}
            if(depth<3)continue;
            struct AtlasBedCell b=sbClass(nx,ny);
            if((plant&&sbPlant(b)&&!AtlasBed_Solid(b))||(!plant&&AtlasBed_Solid(b))){
                chosen=at;contact=d;break;
            }
        }
        if(chosen>=0)break;
        for(unsigned d=0;d<4;d++){
            int xx=at%9+ttDx[d],yy=at/9+ttDy[d],n=yy*9+xx;
            if(xx<0||xx>=9||yy<0||yy>=9||parent[n]>=0||!upPassable(sbGen,x+xx-4,y+yy-4))continue;
            parent[n]=at;key[n]=d;dist[n]=dist[at]+1;queue[tail++]=n;
        }
    }
    if(chosen<0)return false;
    unsigned directions[8],n=0;
    for(int at=chosen;at!=40;at=parent[at]){assert(n<8);directions[n++]=key[at];}
    // Follow this exact route in both directions, leaving generous breath
    // for contact and photos. No forced pause/reposition of a resident.
    unsigned breath=core->busRead16(core,layerBreath);
    if(breath<300&&!sbDive(false))return false;
    if(!core->busRead16(core,layerBreath)&&!sbDive(true))return false;
    int cx=x,cy=y;
    for(unsigned k=n;k;k--){
        unsigned d=directions[k-1];int nx=cx+ttDx[d],ny=cy+ttDy[d];
        if(!sbNativeStep(d,nx,ny,true)){
            // Surface route allows safe recovery without moving native
            // residents; a missing natural witness is not counted.
            assert(sbDive(false));
            assert(sbRoute(x,y)&&sbDive(true));return false;
        }
        cx=nx;cy=ny;upSwimMoves++;
        assert(core->busRead16(core,layerBreath)&&!sbSolid(cx,cy));
    }
    int tx=cx+ttDx[contact],ty=cy+ttDy[contact];
    if(shallow){
        if(!sbNativeStep(contact,tx,ty,true)){
            assert(sbDive(false));assert(sbRoute(x,y)&&sbDive(true));return false;
        }
        assert(!core->busRead16(core,layerBreath)&&core->busRead8(core,symbol("sSwimming")));
        checkBedWithFrames(0,sbFrames);sbPalette(false);assert(!sbDive(true));
        assert(sbNativeStep(contact^1,cx,cy,true)&&sbDive(true));
        upShallowTransitions++;
        printf("PASS actual D-pad shallow bank forces ascent and refuses descent; returned and redove from (%d,%d)\n",cx,cy);
    }else if(plant){
        if(!sbNativeStep(contact,tx,ty,true)){
            assert(sbDive(false));assert(sbRoute(x,y)&&sbDive(true));return false;
        }
        upSwimMoves++;assert(core->busRead16(core,layerBreath)&&sbPlant(sbClass(tx,ty)));
        upShot(form,visit,"04-through-plants");
        assert(sbNativeStep(contact^1,cx,cy,true));upSwimMoves++;upPlantContacts++;
        printf("PASS actual D-pad swimming through passable plant=%u tile=(%d,%d) exact return\n",sbClass(tx,ty).feature,tx,ty);
    }else{
        assert(sbSolid(tx,ty));
        sbFrames(ttKeys[contact]|2,48);sbFrames(0,20);trWait();
        int ax,ay;trPosition(&ax,&ay,&lx,&ly);
        assert(ax==cx&&ay==cy&&core->busRead16(core,layerBreath));
        if(sbGen>=47 && form==ATLAS_SEA && sbFloor(cx,cy)+32<ATLAS_PLAN_SEA){
            // The player's actual last accepted tile is the passable low
            // shoulder, directly before the blocked bright core.
            assert(sbClass(cx,cy).relief==1&&!sbSolid(cx,cy));
            unsigned lower[4];hyLayers(lx,ly,3,lower);unsigned middle=0;
            for(unsigned q=0;q<4;q++)middle+=(lower[q]>>12)==10;
            assert(middle);
            printf("PASS real submerged shoulder traversal at (%d,%d) native bank10=%u quarters before collision\n",cx,cy,middle);
        }
        upShot(form,visit,"03-solid-contact");
        assert(sbDive(false));checkBedWithFrames(0,sbFrames);sbPalette(false);
        assert(sbNativeStep(contact,tx,ty,true)&&!core->busRead16(core,layerBreath));
        assert(!sbDive(true)); // Same placed rock cannot be entered through dive.
        assert(sbNativeStep(contact^1,cx,cy,true)&&sbDive(true));
        upRockContacts++;
        printf("PASS actual solid seabed blocks D-pad and descent at (%d,%d), surface can cross and safely return\n",tx,ty);
    }
    for(unsigned k=0;k<n;k++){
        unsigned d=directions[k]^1;cx+=ttDx[d];cy+=ttDy[d];
        assert(sbNativeStep(d,cx,cy,true)&&core->busRead16(core,layerBreath));upSwimMoves++;
    }
    assert(cx==x&&cy==y);
    return true;
}
static void upResidents(unsigned form,unsigned visit)
{
    struct LayerView deep=observeLayers();
    if(!deep.mask){sbFrames(0,80);deep=observeLayers();}
    if(!deep.mask)return;
    sbResidentTests++;
    struct ActorView before=actors();struct LayerView previous=deep;
    for(unsigned t=0;t<90;t++){
        sbFrames(0,1);
        struct LayerView now=observeLayers();struct ActorView after=actors();
        for(unsigned i=0;i<3;i++)if((before.mask&after.mask&previous.mask&now.mask&(1u<<i))
           &&before.generation[i]==after.generation[i]&&layerEqual(previous.native[i],now.native[i])
           &&(before.x[i]!=after.x[i]||before.y[i]!=after.y[i])){
            sbMovedResidents++;
            printf("PASS actual independent same-life resident movement underwater species=%u\n",now.native[i].species);
            upShot(form,visit,"02-native-resident");return;
        }
        previous=now;before=after;
    }
}
static bool upSite(unsigned form,unsigned visit)
{
    int gx,gy,x,y,lx,ly;trPosition(&x,&y,&lx,&ly);
    assert(visit<5);gx=upSites[visit][0];gy=upSites[visit][1];
    if(abs(huntDelta(x,gx))+abs(y-gy)>32)return false;
    if(!sbRoute(gx,gy))return false;
    printf("NATIVE frozen shared comparison site %u form=%u world=(%d,%d)\n",visit,form,gx,gy);
    trPosition(&x,&y,&lx,&ly);assert(x==gx&&y==gy);
    assert(core->busRead8(core,symbol("sSwimming"))&&upPassable(45,x,y)&&upPassable(46,x,y));
    sbPopup();upSavedWeather=upRegionalWeather();upWeather(false);
    checkBedWithFrames(0,sbFrames);sbPalette(false);upShot(form,visit,"00-surface");
    assert(sbDive(true));upScene(form,visit,"01-underwater");
    for(unsigned i=0;i<upRooms;i++)assert(upSiteX[i]!=x||upSiteY[i]!=y);
    assert(upRooms<5);upSiteX[upRooms]=x;upSiteY[upRooms++]=y;
    upMarineScenes+=form==ATLAS_SEA;upFreshScenes+=form!=ATLAS_SEA;
    upSunlitMarine+=form==ATLAS_SEA&&sbFloor(x,y)+10>=ATLAS_PLAN_SEA;
    upDeepMarine+=form==ATLAS_SEA&&sbFloor(x,y)+32<ATLAS_PLAN_SEA;
    upResidents(form,visit);
    if(!upRockContacts)upContact(form,visit,0);
    if(!upPlantContacts)upContact(form,visit,1);
    if(!upShallowTransitions)upContact(form,visit,2);
    struct LayerView deep=observeLayers();assert(deep.layer);
    assert(sbDive(false));trPosition(&x,&y,&lx,&ly);assert(x==gx&&y==gy);
    struct LayerView surface=observeLayers();assert(!surface.layer);
    for(unsigned i=0;i<3;i++)if(deep.mask&(1u<<i))
        assert(layerFind(&surface,deep.native[i])&&!nativeKey(&surface,deep.native[i]));
    upWeather(false);checkBedWithFrames(0,sbFrames);sbPalette(false);upShot(form,visit,"05-manual-ascent");
    // Breath state is transient; automatic expiry restores the same
    // surface map/palette. Test actual rather than injecting timer state.
    if(visit==0&&form==ATLAS_RIVER){
        assert(sbDive(true));
        unsigned elapsed=0;while(core->busRead16(core,layerBreath)&&elapsed++<620)sbFrames(0,1);
        assert(elapsed<620&&!core->busRead16(core,layerBreath)&&core->busRead8(core,symbol("sSwimming")));
        sbFrames(0,24);upWeather(false);checkBedWithFrames(0,sbFrames);sbPalette(false);
        printf("PASS actual breath expiry at same safe surface point after %u active frames\n",elapsed);
        upShot(form,visit,"06-expiry");upExpiryTests++;
    }
    return true;
}
static int underwaterPolishVisualTour(void)
{
    sbGen=core->busRead16(core,symbol("sAtlasGenerationVersion"));assert(sbGen==45||sbGen==46);
    sbSeed=core->busRead32(core,symbol("gAtlasWorldSeed"));assert(sbSeed==1571784640u);
    assert(!core->busRead8(core,symbol("sAtlasHabitatFixtureMode")));trInit();
    layerRoam=symbol("sRoam");layerAttached=symbol("sAttached");layerBreath=symbol("sBreath");
    layerFault=symbol("sLayerFault");layerMap=trMap;layerUpdating=symbol("sWildlifeUpdating");layerCamera=symbol("sAtlasCameraUpdating");
    // Real previously qualified opening river route first.
    sbFrames(0,240);sbFrames(34,100);sbFrames(130,140);sbFrames(34,130);sbFrames(0,60);trWait();
    assert(upSite(ATLAS_RIVER,0));
    // Explicit natural GEO coast and lake visits use ordinary controls.
    // Separate warm coast and cold Ice Shore visits show genuinely
    // different marine formations; the final lake also qualifies cold
    // Continue and redive.
    static const unsigned forms[]={ATLAS_SEA,ATLAS_SEA,ATLAS_SEA,ATLAS_LAKE};
    static const unsigned geo[]={4,4,39,2},visit[]={1,2,4,3};
    for(unsigned k=0;k<4;k++){
        bool done=false;
        for(unsigned attempt=0;attempt<4&&!done;attempt++){
            foodGeo(geo[k]);frames(0,180);trWait();
            if(core->busRead8(core,symbol("gAtlasGeoStatus"))!=1)continue;
            done=upSite(forms[k],visit[k]);
        }
        assert(done);
    }
    assert(upRooms==5&&upMarineScenes==3&&upFreshScenes==2&&upSunlitMarine);
    assert(upRockContacts&&upPlantContacts&&upSwimMoves&&sbResidentTests&&sbMovedResidents&&upShallowTransitions&&upExpiryTests);
    featureColdContinue(50);trWait();
    assert(core->busRead8(core,symbol("sSwimming"))&&!core->busRead16(core,layerBreath));
    upWeather(false);checkBedWithFrames(0,sbFrames);sbPalette(false);upShot(ATLAS_LAKE,3,"07-cold-surface-return");
    assert(sbDive(true));upScene(ATLAS_LAKE,3,"08-cold-redive");
    assert(sbDive(false));upWeather(false);checkBedWithFrames(0,sbFrames);
    if(sbGen>=46)assert(upWeatherTests==upRooms+1&&upWeatherRestore>=upRooms&&upWetWeatherProofs&&upVisibleBubbleTests);
    printf("PASS g%u real underwater polish tour: %u native scenes, marine=%u fresh=%u, sunlit marine=%u deep marine=%u, %u solid contacts, %u passable plants, %u actual submerged strides, %u resident scenes, %u moving same-life observations; surface Continue and redive\n",
        sbGen,upRooms,upMarineScenes,upFreshScenes,upSunlitMarine,upDeepMarine,upRockContacts,upPlantContacts,upSwimMoves,sbResidentTests,sbMovedResidents);
    return 0;
}
