/* Actual native physical pace, hardware OAM and remembered-threat witness.
 * No actor placement, state writes or forced fear. */
static unsigned fleeOwnDuel(uint32_t duel,unsigned slot,unsigned generation)
{
    for(unsigned n=0;n<1;n++){
        uint32_t d=duel+96*n;
        if(!core->busRead8(core,d+20))continue;
        for(unsigned k=0;k<2;k++)
            if(core->busRead32(core,d+8*k)==generation &&
               core->busRead8(core,d+8*k+4)==slot)return 1;
        if(core->busRead32(core,d+60)==generation &&
           core->busRead8(core,d+82) && core->busRead8(core,d+64)==slot)return 1;
    }
    return 0;
}
static bool fleeRender(uint32_t ss, int *x, int *y, unsigned *hash)
{
    if(core->busRead8(core,ss+0x3e)&4)return false;
    unsigned req=core->busRead16(core,ss+4),sx=core->busRead16(core,ss+2)&511,sy=core->busRead8(core,ss);
    unsigned start=req&1023,span=16;
    if(core->busRead8(core,ss+0x3f)&0x40){
        start=core->busRead16(core,ss+0x40);
        unsigned k=0;
        for(;k<64;k++)if(core->busRead16(core,tileTags+2*k)!=0xffff
          && core->busRead16(core,tileRanges+4*k)==start){
            span=core->busRead16(core,tileRanges+4*k+2);break;
        }
        if(k==64)return false;
    }
    unsigned best=17,tile=1024,flip=0;
    for(unsigned o=0;o<128;o++){
        uint32_t p=0x07000000+8*o;
        unsigned a=core->busRead16(core,p),b=core->busRead16(core,p+2),c=core->busRead16(core,p+4),t=c&1023;
        if((a&0x0300)==0x0200 || a>>14 || b>>14!=2 || (c&0xfc00)!=(req&0xfc00) ||
            t<start||t+16>start+span)continue;
        int dx=((int)(b&511)-(int)sx+256)&511,dy=((int)(a&255)-(int)sy+128)&255;
        unsigned gap=abs(dx-256)+abs(dy-128);
        int tx=b&511,ty=a&255;if(tx>=256)tx-=512;if(ty>=160)ty-=256;
        if(tx<=-24||tx>=232||ty<=-24||ty>=152||gap>best)continue;
        if(gap==best){tile=1024;continue;}
        best=gap;tile=t;flip=b&0x3000;*x=tx;*y=ty;
    }
    if(tile==1024||best>8)return false;
    *hash=(2166136261u^flip)*16777619u;
    for(unsigned j=0;j<512;j+=4)
        *hash=(*hash^core->busRead32(core,0x06010000+32*tile+j))*16777619u;
    return true;
}
static int fleeDist(int x,int y,int tx,int ty)
{
    int dx=x-tx;
    while(dx>20037500)dx-=40075000;
    while(dx< -20037500)dx+=40075000;
    return abs(dx)+abs(y-ty);
}
/* Separate controlled guard: choose a real native legal tile only after a
 * naturally frightened Sobble has landed. Native script movement must retain
 * the normal 16-update schedule despite the remaining fear. */
static uint32_t fixtureCall(const char *name,const uint32_t *args,unsigned count);
static bool escapePaceHeld(uint32_t actor,uint32_t sprite,unsigned generation,unsigned fear)
{
    if(core->busRead8(core,actor)&0x42)return false;
    for(unsigned dir=1;dir<=4;dir++){
        if(!fixtureCall("AtlasField_Legal",(const uint32_t[]){actor,dir},2))continue;
        if(fixtureCall("ObjectEventSetHeldMovement",(const uint32_t[]){actor,7+dir},2))continue;
        int bx=(int16_t)core->busRead16(core,sprite+0x20),by=(int16_t)core->busRead16(core,sprite+0x22);
        unsigned ages=0,seen=0;bool began=false;
        for(unsigned t=0;t<80;t++){
            frames(0,1);
            unsigned age=core->busRead16(core,sprite+0x38),flags=core->busRead8(core,actor);
            if((flags&0x40)&&age>0&&age<=2)began=true;
            if(began && (flags&0x40) && age>0 && age<=16){
                assert(core->busRead16(core,sprite+0x36)==0);
                ages|=1u<<(age-1);seen++;
            }
            if(flags&0x80)break;
        }
        assert(seen>=12 && (ages&0x8000u));
        assert(core->busRead32(core,actor+0x10)==core->busRead32(core,actor+0x14));
        assert(abs((int16_t)core->busRead16(core,sprite+0x20)-bx)
              +abs((int16_t)core->busRead16(core,sprite+0x22)-by)==16);
        (void)fixtureCall("ObjectEventClearHeldMovementIfFinished",(const uint32_t[]){actor},1);
        printf("PASS controlled held Sobble natural fear=%u exact generation=%u stock16 ageMask=%x samples=%u\n",
               fear,generation,ages,seen);
        return true;
    }
    return false;
}
struct EscapePaceReading {
    unsigned gen,age,speed,action,walking,mode,t0,hp,visual,hash,shown;
    int wx,wy,ox,oy,bx,by,startBX,startBY,sx,sy;
};
static void escapePaceTour(void)
{
    const bool verify=!strcmp(getenv("ATLAS_ESCAPE_PACE"),"verify"),heldProof=getenv("ATLAS_ESCAPE_HELD")!=NULL;
    unsigned target=getenv("ATLAS_ESCAPE_WINGULL")?SPECIES_WINGULL:SPECIES_SOBBLE;
    const unsigned fast=verify && target==SPECIES_SOBBLE;
    const unsigned path[]={16,128,32,64,128,16,16,64,32,32,128,64};
    uint32_t wild=symbol("sWild"),duel=symbol("sDuel"),mx=symbol("sMapX"),my=symbol("sMapY");
    uint32_t avatar=symbol("gPlayerAvatar");
    protectionWounds=symbol("sWounds");
    struct EscapePaceReading old[3]={{0}};
    unsigned starts[2]={0},full[2]={0},paired[2]={0},visible[2]={0};
    unsigned epoch=0,epochSlot=3,epochGen=0,epochComplete=0,epochVisual=0,epochEnded=0,post=0,windows=0,firstVisible=0;
    int ax=0,ay=0,initial=0,lastX=0,lastY=0;
    unsigned stop=target==SPECIES_WINGULL?1500:12000;
    for(unsigned t=0;t<stop;t++){
        unsigned cycle=t/480,phase=t%480,key=cycle && phase<(cycle%3 ? 78u:120u)?path[(cycle-1)%12]:0;
        if(key&&cycle%3==0)key|=2;
        if(epochSlot<3&&t<=epoch+35)key=0; // Let the same natural escape play out without pursuing it.
        frames(key,1);
        struct ActorView v=actors();
        uint32_t p=objectsAddr+36*core->busRead8(core,avatar+5);
        int px=core->busRead16(core,p+0x10),py=core->busRead16(core,p+0x12);
        if(epochSlot<3&&t<=epoch+35){assert((v.mask&(1u<<epochSlot)) && v.generation[epochSlot]==epochGen);}
        for(unsigned i=0;i<3;i++){
            uint32_t r=rosterAddr+28*i,b=wild+28*i;
            if(!(v.mask&(1u<<i)) || core->busRead16(core,r+12)!=target){
                old[i]=(struct EscapePaceReading){0};continue;
            }
            uint32_t ob=objectsAddr+36*core->busRead8(core,r+20),ss=spritesAddr+68*core->busRead8(core,r+21);
            struct EscapePaceReading *a=&old[i],n={
                .gen=v.generation[i],.age=core->busRead16(core,ss+0x38),
                .speed=core->busRead16(core,ss+0x36),.action=core->busRead8(core,ob+0x1c),
                .walking=!!(core->busRead8(core,ob)&2),.hp=livingHP(i),
                .ox=(int32_t)core->busRead32(core,mx),.oy=(int32_t)core->busRead32(core,my),
                .bx=(int16_t)core->busRead16(core,ss+0x20),.by=(int16_t)core->busRead16(core,ss+0x22)};
            n.wx=n.ox+v.x[i];n.wy=n.oy+v.y[i];
            n.visual=fleeRender(ss,&n.sx,&n.sy,&n.hash);
            bool valid=core->busRead32(core,b)==n.gen && !fleeOwnDuel(duel,i,n.gen)
                && !(core->busRead8(core,ob)&0x40) && !(core->busRead8(core,ob+1)&1)
                && ((core->busRead32(core,r+4)>>27)&3)==0 && n.hp>=10;
            unsigned fear=core->busRead8(core,b+22),sight=core->busRead8(core,b+21);
            int tx=(int32_t)core->busRead32(core,b+12),ty=(int32_t)core->busRead32(core,b+16);
            bool begun=valid && a->gen==n.gen && n.age==1 && n.walking
                && fleeDist(a->wx,a->wy,n.wx,n.wy)==1
                && ((n.action>=8 && n.action<=11)||(n.action>=21&&n.action<=24));
            if(begun){
                /* The published current tile is still reserved against the
                 * actual previous native tile until landing. No same-layer
                 * resident or player can share its destination. */
                assert(fleeDist(n.ox+core->busRead16(core,ob+0x14),n.oy+core->busRead16(core,ob+0x16),a->wx,a->wy)==0);
                assert(v.x[i]!=px || v.y[i]!=py);
                for(unsigned j=0;j<3;j++)if(j!=i && (v.mask&(1u<<j)) &&
                    ((core->busRead32(core,rosterAddr+28*j+4)>>27)&3)==0)
                {
                    uint32_t other=objectsAddr+36*core->busRead8(core,rosterAddr+28*j+20);
                    assert(v.x[i]!=v.x[j] || v.y[i]!=v.y[j]);
                    if(core->busRead8(core,other)&0x42)
                        assert(v.x[i]!=core->busRead16(core,other+0x14)||v.y[i]!=core->busRead16(core,other+0x16));
                }
                n.mode=!fear?1:fear&&sight&&fleeDist(n.wx,n.wy,tx,ty)==fleeDist(a->wx,a->wy,tx,ty)+1?2:0;
                n.t0=t;n.startBX=a->bx;n.startBY=a->by;n.shown=n.visual;
                if(n.mode){
                    unsigned expect=n.mode==2?fast:0;
                    assert(n.speed==expect);
                    assert((expect && n.action>=21&&n.action<=24)||(!expect && n.action>=8&&n.action<=11));
                    starts[n.mode-1]++;
                    printf("PACE START frame=%u slot=%u gen=%u species=%u birth=%u,%d mode=%u speed=%u action=%u hp=%u fear=%u sight=%u origin=%d,%d dest=%d,%d anchor=%d,%d key=%u visible=%u\n",
                        t,i,n.gen,target,core->busRead32(core,r+4)&0x7ffffff,
                        (int32_t)core->busRead32(core,r+8),n.mode,n.speed,n.action,n.hp,fear,sight,
                        a->wx,a->wy,n.wx,n.wy,tx,ty,key,n.visual);
                    if(n.mode==2 && epochSlot==3){
                        ax=tx;ay=ty;lastX=a->wx;lastY=a->wy;initial=fleeDist(lastX,lastY,ax,ay);
                        epoch=t;epochSlot=i;epochGen=n.gen;
                        shot("build/atlas-emulator/escape-01-native-start.ppm");
                    }
                }
            }else if(valid && a->gen==n.gen && a->mode && a->wx==n.wx && a->wy==n.wy
                  && n.speed==a->speed && n.age>=a->age && n.age<= (n.speed?8:16)){
                n.mode=a->mode;n.t0=a->t0;n.startBX=a->startBX;n.startBY=a->startBY;
                n.shown=a->shown+n.visual;
                if(n.age>a->age && a->ox==n.ox&&a->oy==n.oy){
                    unsigned delta=abs(n.bx-a->bx)+abs(n.by-a->by);
                    assert(delta==(n.age-a->age)*(n.speed?2:1));
                    paired[n.mode-1]++;
                }
            }
            bool member=epochSlot==i&&epochGen==n.gen&&t>=epoch&&t<=epoch+35;
            if(heldProof && valid && target==SPECIES_SOBBLE && fear && sight && !n.walking
                && n.age==(n.speed?8:16) && a->walking && n.mode==2 && escapePaceHeld(ob,ss,n.gen,fear))return;
            if(n.mode==2 && n.visual && !firstVisible){
                firstVisible=t+1;
                printf("PACE FIRST RENDERED escape frame=%u slot=%u gen=%u screen=%d,%d age=%u speed=%u\n",
                       t,i,n.gen,n.sx,n.sy,n.age,n.speed);
                shot("build/atlas-emulator/escape-visible.ppm");
            }
            if(n.mode && n.age==(n.speed?8:16) && !n.walking && a->walking){
                assert(core->busRead32(core,ob+0x10)==core->busRead32(core,ob+0x14));
                /* The native previous/current event coordinates have now
                 * converged; actual base-pixel endpoints must be one tile
                 * apart. Discard a camera/map rebase instead of claiming it. */
                if(n.ox==a->ox&&n.oy==a->oy && abs(n.bx-n.startBX)+abs(n.by-n.startBY)==16){
                    full[n.mode-1]++;
                    visible[n.mode-1]+=n.shown!=0;
                    if(member && n.mode==2){
                        epochComplete++;epochVisual+=n.shown!=0;lastX=n.wx;lastY=n.wy;
                    }
                    if(epochSlot==i && epochGen==n.gen && !fear && n.mode==1 && t>epoch)
                        post++;
                    printf("PACE LAND frame=%u began=%u slot=%u gen=%u mode=%u schedule=%u nativeUpdates=%u dx=%d dy=%d visibleSamples=%u\n",
                        t,n.t0,i,n.gen,n.mode,n.speed,n.age,n.bx-n.startBX,n.by-n.startBY,n.shown);
                }
                n.mode=0;
            }
            if(member && n.visual && (t==epoch+7 || t==epoch+11 || t==epoch+23 || t==epoch+35)){
                char file[100];snprintf(file,sizeof file,"build/atlas-emulator/escape-%02u-actual.ppm",t-epoch+2);shot(file);
            }
            *a=n;
        }
        if(epochSlot<3 && t>=epoch && t<=epoch+35 && (t==epoch+11 || t==epoch+23 || t==epoch+35)){
            printf("PACE WINDOW target=%u frame=%u elapsed=%u complete=%u visible=%u awayGain=%d origin=%d,%d last=%d,%d\n",
                target,t,t-epoch+1,epochComplete,epochVisual,
                fleeDist(lastX,lastY,ax,ay)-initial,ax,ay,lastX,lastY);
            windows++;
            if(t==epoch+35)epochEnded=1;
        }
        if(epochEnded&&post&&full[0]&&full[1]&&visible[0]&&visible[1])break;
    }
    assert(!heldProof && epochSlot<3 && windows==3 && epochComplete && firstVisible && full[0] && full[1] && post && paired[0] && paired[1]);
    if(fast)assert(epochComplete>=2 && fleeDist(lastX,lastY,ax,ay)-initial>=2);
    printf("PASS natural escape pace target=%u fast=%u complete calm/fear=%u/%u visible=%u/%u paired=%u/%u postFearNormal=%u windowComplete=%u awayGain=%d\n",
           target,fast,full[0],full[1],visible[0],visible[1],paired[0],paired[1],post,epochComplete,
           fleeDist(lastX,lastY,ax,ay)-initial);
}
