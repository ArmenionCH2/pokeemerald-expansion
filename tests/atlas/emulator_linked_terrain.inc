/* Generation38 released reference versus 39 native linked terrain.
 * Only the stock geographic inspector and physical controller are used.
 * Actual map entries, stream semantics, live BG and VRAM prove geometry/art. */
static void ltWaitPopup(void)
{
    uint32_t tasks=symbol("gTasks"),popupFn=symbol("Task_MapNamePopUpWindow");
    unsigned clear=0;
    for(unsigned t=0;t<1800;t++){
        bool active=false;
        for(unsigned q=0;q<16;q++){
            uint32_t entry=tasks+40*q;
            if(core->busRead8(core,entry+4)&&core->busRead32(core,entry)==(popupFn|1)){active=true;break;}
        }
        clear=active?0:clear+1;
        if(clear>=24){trWait();return;}
        frames(0,1);
    }
    assert(!"Natural map name popup did not clear");
}
static void ltNativeFrames(void)
{
    uint32_t addr=0x06000000+496*32;
    uint32_t linked[4];char name[80];
    for(unsigned f=0;f<4;f++){
        snprintf(name,sizeof(name),"gTilesetAnims_General_Waterfall_Frame%u",f);
        linked[f]=symbol(name);
    }
    uint32_t atlas=symbol("gAtlasNaturePalettes"),original=symbol("gTilesetPalettes_General");
    for(unsigned i=3*16;i<5*16;i++)assert(core->busRead16(core,atlas+2*i)==core->busRead16(core,original+2*i));
    unsigned blue=0,usedBlue=0,untintedCliff=0,untintedWater=0;
    for(unsigned i=1;i<16;i++){
        untintedCliff+=core->busRead16(core,0x05000000+3*32+2*i)==core->busRead16(core,original+3*32+2*i);
        untintedWater+=core->busRead16(core,0x05000000+4*32+2*i)==core->busRead16(core,original+4*32+2*i);
    }
    for(unsigned i=1;i<16;i++){
        unsigned rgb=core->busRead16(core,0x05000000+4*32+2*i);
        bool dominant=((rgb>>10)&31)>(rgb&31);
        blue+=dominant;
        if((0x7904u>>i)&1)usedBlue+=dominant;
    }
    printf("NATIVE g39 General palette3 cliff and4 water linked exact; live blue-dominant entries=%u/15 (used waterfall indices %u/6), untinted cliff=%u/15 water=%u/15 (weather may tint)\n",blue,usedBlue,untintedCliff,untintedWater);
    unsigned mask=0,changes=0;unsigned char actual[192],ref[192],prior[192]={0};
    for(unsigned t=0;t<80;t++){
        frames(0,1);bytes(addr,actual,sizeof(actual));
        unsigned f;
        for(f=0;f<4;f++){
            bytes(linked[f],ref,sizeof(ref));if(!memcmp(actual,ref,sizeof(ref)))break;
        }
        assert(f<4);mask|=1u<<f;
        if(t&&memcmp(actual,prior,sizeof(prior)))changes++;
        memcpy(prior,actual,sizeof(prior));
    }
    assert(mask==15&&changes>=3);
    printf("PASS g39 actual native original General waterfall VRAM slots496..501, four linked animation frames mask=%x changes=%u\n",mask,changes);
}
static void ltFlowArt(unsigned gen,unsigned e,unsigned r,int lx,int ly)
{
    if(gen==38||r==4){hyArt(gen,e,r,lx,ly);return;}
    unsigned bottom[4],middle[4],top[4];
    hyLayers(lx,ly,3,bottom);hyLayers(lx,ly,2,middle);hyLayers(lx,ly,1,top);
    unsigned id=e&1023;
    uint32_t def=symbol(id<512?"gAtlasPrimaryMetatiles":"gAtlasNatureMetatiles")+16*(id%512);
    for(unsigned q=0;q<4;q++){
        unsigned expected=0x4000|(496+(r-1)*2+q/2)|((q&1)?0x400:0);
        assert(bottom[q]==expected);
        assert(middle[q]==core->busRead16(core,def+8+2*q)&&!top[q]);
    }
}
static bool ltWall(unsigned e,unsigned s)
{
    return !(s&3) && ((s&255)==0x68||(s&255)==0xE8) && (e&0x3c00)==0x3400 &&
        ((e&1023)>=384&&(e&1023)<431);
}
static bool ltScene(unsigned gen,unsigned type,unsigned visit)
{
    trWait();ltWaitPopup();int x,y,lx,ly;trPosition(&x,&y,&lx,&ly);
    uint32_t map=core->busRead32(core,trMap+8);
    unsigned roles=0,wall=0,edge=0,edgeWall=0,longBank=0,chains=0,foam=0;
    for(int dy=-4;dy<=4;dy++)for(int dx=-6;dx<=6;dx++){
        unsigned e,s;assert(trRing(x+dx,y+dy,&e,&s));
        assert(e==core->busRead16(core,map+2*((ly+dy)*35+lx+dx)));
        if(ltWall(e,s))wall++;
        unsigned r=hyRole(gen,e,s);
        if(!r||(type==45?r>3:r!=4))continue;
        roles|=1u<<(r-1);assert((e&0x3c00)==0x3400);
        ltFlowArt(gen,e,r,lx+dx,ly+dy);
        if(r==3)foam++;
        if(r==3)continue;
        for(int d=-1;d<=1;d+=2){
            unsigned n,t;if(!trRing(x+dx+d,y+dy,&n,&t)||(t&3))continue;
            edge++;
            if(!ltWall(n,t))continue;
            edgeWall++;
            unsigned length=0;
            for(int k=1;k<=12;k++){
                int xx=lx+dx+d*k,yy=ly+dy;
                if(xx<0||xx>=35||!trRing(x+dx+d*k,y+dy,&n,&t)||
                    n!=core->busRead16(core,map+2*(yy*35+xx))||!ltWall(n,t))break;
                length++;
                if(abs(dx+d*k)<=6)rfStoneArt(n,xx,yy);
            }
            if(length>longBank)longBank=length;
        }
    }
    // Full actual map chain may extend beyond the viewport. Check actual
    // connected water heights, role sequence, and ordinary top/bottom pools.
    for(int dx=-8;dx<=8;dx++)for(int dy=-9;dy<=5;dy++){
        bool good=true;unsigned e,s,first=0,last=0,n=type==45?5:3;
        for(int row=-1;row<=(int)n;row++){
            int xx=lx+dx,yy=ly+dy+row;
            if(xx<0||xx>=35||yy<0||yy>=34||!trRing(x+dx,y+dy+row,&e,&s)||
                e!=core->busRead16(core,map+2*(yy*35+xx))){good=false;break;}
            unsigned r=hyRole(gen,e,s),h=s>>8;
            if(row<0){if(!hyOrdinary(gen,e,s)){good=false;break;}first=h;last=h;}
            else if(row==(int)n){if(!hyOrdinary(gen,e,s)||h!=last){good=false;break;}}
            else{
                unsigned need=type==46?4:row==0?1:row+1==(int)n?3:2;
                if(r!=need||(!row?h!=first:h+1!=last)){good=false;break;}
                last=h;
            }
        }
        chains+=good;
    }
    printf("LINKED_FLOW g%u type=%u visit=%u world=%d,%d roles=%x foam=%u wall=%u edge=%u directWall=%u bankRun=%u chains=%u\n",gen,type,visit,x,y,roles,foam,wall,edge,edgeWall,longBank,chains);
    char path[128];snprintf(path,sizeof(path),"build/atlas-emulator/g%u-linked-%u-%u.ppm",gen,type,visit);shot(path);
    if(type==45 && (roles&2)){
        if(gen==39)ltNativeFrames();else hyFrames(gen,2);
    }else if(type==46 && (roles&8))hyFrames(gen,4);
    bool rendered=chains && ((roles&(type==45?6:8))==(type==45?6:8));
    if(gen==38)return rendered;
    return rendered && edgeWall && edgeWall==edge && longBank >= (type==45?5:3);
}
static bool ltCave39(int x,int y,int lx,int ly,unsigned material)
{
    unsigned cell[9],e,mask=0;
    for(unsigned q=0;q<9;q++)assert(trRing(x+(int)(q%3)-1,y+(int)(q/3)-1,&e,&cell[q]));
    unsigned tier=(cell[4]>>4)&7;
    static const unsigned neighbors[]={1,5,7,3,2,8,6,0};
    for(unsigned i=0;i<8;i++)if(((cell[neighbors[i]]>>4)&7)>=tier)mask|=1u<<i;
    unsigned base=384+core->busRead8(core,symbol("gAtlasNatureMaskIndex")+mask);
    rfStoneArt(base,lx,ly);
    unsigned words[4];hyLayers(lx,ly,1,words);
    uint32_t glyph=symbol("gAtlasCaveWallRimWords");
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
    unsigned stone=0,ordinary=0,north,s;assert(trRing(x,y-1,&north,&s));
    uint32_t map=core->busRead32(core,trMap+8);
    assert(north==core->busRead16(core,map+2*((ly-1)*35+lx)));
    // The former injected physical boulder above the second fixed portal is
    // gone. A pre-existing natural boulder elsewhere is not forbidden.
    if(x==2087191&&y==3191946)assert(!(north&0xc00));
    for(int dy=-1;dy<=0;dy++)for(int dx=-2;dx<=2;dx++){
        if(!dx&&!dy)continue;
        assert(trRing(x+dx,y+dy,&e,&s));
        if((e&0x3c00)!=0x3400||(s&0x83)||!(s&0x70)||((s>>4)&7)>3)continue;
        unsigned id=e&1023;
        if(id>=384&&id<431){stone++;rfStoneArt(e,lx+dx,ly+dy);}
        ordinary+=id>=924&&id<1018;
    }
    printf("LINKED_CAVE g39 world=%d,%d material=%u base=%u linkedStone=%u otherCliffs=%u north=%04x\n",x,y,material,base,stone,ordinary,north);
    return stone!=0;
}
static int linkedTerrainVisualTour(void)
{
    unsigned gen=core->busRead16(core,symbol("sAtlasGenerationVersion"));
    assert(gen==38||gen==39);assert(core->busRead32(core,symbol("gAtlasWorldSeed"))==2928217779u);
    assert(!core->busRead8(core,symbol("sAtlasHabitatFixtureMode")));trInit();
    for(unsigned type=45;type<=46;type++){
        bool visible=false,contact=false;
        for(unsigned visit=0;visit<5;visit++){
            foodGeo(type);frames(0,180);
            if(core->busRead8(core,symbol("gAtlasGeoStatus"))!=1)continue;
            if(gen==38&&type==46&&!visit)assert(trWalkTo(15042141,3404745,40));
            frames(0,600);trWait();
            if(!visit){
                int x,y,lx,ly;trPosition(&x,&y,&lx,&ly);
                assert(x==(type==45?33412339:15042141) && y==(type==45?-4255965:3404745));
            }
            visible|=ltScene(gen,type,visit);
            if(gen==38)break;
            if(!contact)contact=rfWallContact(gen,type);
            if(visible&&contact)break;
        }
        assert(visible);if(gen==39)assert(contact);
    }
    unsigned materials=0;bool formerCap=false;
    for(unsigned visit=0;visit<22&&(__builtin_popcount(materials)<2||!formerCap);visit++){
        foodGeo(48);frames(0,180);trWait();
        if(core->busRead8(core,symbol("gAtlasGeoStatus"))!=1)continue;
        int x,y,lx,ly;trPosition(&x,&y,&lx,&ly);
        unsigned e,s;
        if(!trRing(x,y-2,&e,&s)||(e&1023)!=175)continue;
        unsigned material=(s>>2)&3;
        bool match=x==2087191&&y-2==3191946;
        if((materials&(1u<<material))&&!match)continue;
        frames(0,600);ltWaitPopup();trPosition(&x,&y,&lx,&ly);
        if(gen==38){bool cap=rfCaveArt(gen,x,y-2,lx,ly-2,material);if(match)assert(cap);}
        else assert(ltCave39(x,y-2,lx,ly-2,material));
        char path[128];
        snprintf(path,sizeof(path),"build/atlas-emulator/g%u-linked-cave-%u.ppm",gen,material);
        if(!(materials&(1u<<material)))shot(path);
        if(match){snprintf(path,sizeof(path),"build/atlas-emulator/g%u-linked-former-cap.ppm",gen);shot(path);}
        printf("LINKED_CAVE_SHOT g%u visit=%u world=%d,%d material=%u formerCap=%u\n",gen,visit,x,y-2,material,match);
        if(!trWalkTo(x,y-1,32))continue;
        unsigned terrain[400],surface=localPosition(trSave);
        int sx,sy;trPosition(&sx,&sy,&lx,&ly);assert(sx==x&&sy==y-1);
        for(unsigned i=0;i<400;i++)terrain[i]=caveTile(i);
        caveNorth(trSave,true);assert(localPosition(trSave)==50&&(caveTile(30)&1023)==176&&!actors().mask);
        s32 ax,ay;nativeWorldPosition(&ax,&ay,TRUE);assert(ax==sx&&ay==sy);
        caveNorth(trSave,false);assert(localPosition(trSave)==surface);
        trPosition(&x,&y,&lx,&ly);assert(x==sx&&y==sy);
        for(unsigned i=0;i<400;i++)assert(terrain[i]==caveTile(i));
        materials|=1u<<material;formerCap|=match;
        printf("PASS g%u exact portal anchor and 400 surface entries restored, material=%u\n",gen,material);
    }
    assert(__builtin_popcount(materials)>=2&&formerCap);
    printf("PASS linked terrain visual g%u caves=%x formerCapSite=%u\n",gen,materials,formerCap);
    return 0;
}
