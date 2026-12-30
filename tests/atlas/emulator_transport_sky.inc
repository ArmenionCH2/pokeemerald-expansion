/* Real procedural birth, ordinary GEO and controller input. No fixture,
 * save patch, actor manipulation, native-call injection or game-state writes.
 * Read-only routing uses actual committed ring/map agreement; every move,
 * trust exchange, ownership transfer and release remains native. */
static uint32_t skMount,skPin;
static unsigned skGeoType=49,skGeoVisits=11;
static int skLandingX=18367660,skLandingY=7022244;
static struct LayerKey skBirth={18367660,7022245,SPECIES_CORVIKNIGHT,0};

static bool skCell(int x,int y,unsigned *e,unsigned *s)
{
    if(!mtRampRing(x,y,e,s))return false;
    unsigned id=*e&1023;
    return id>=2 && !(id>=64&&id<117) && !(id>=175&&id<=185);
}
static bool skDry(int x,int y,unsigned *height)
{
    unsigned e,s;
    if(!skCell(x,y,&e,&s) || (e&0xc00) || (s&3))return false;
    unsigned id=e&1023;
    if((id>=ATLAS_ALT_TREE_FIRST&&id<ATLAS_ALT_TREE_FIRST+9)||
       (id>=ATLAS_NATURE_TREE_FIRST&&id<ATLAS_NATURE_TREE_FIRST+9)||
       id==255||id==287||id==ATLAS_ICE_LAKE||id==ATLAS_ICE_SEA||
       AtlasTiles_IsCliff(id))return false;
    if(height)*height=s&0xff70;
    return true;
}
static bool skPadEdge(int x,int y,int d)
{
    int nx=x+mtDx[d],ny=y+mtDy[d],ax=mtDy[d],ay=-mtDx[d];
    unsigned a,b,ls,ld,rs,rd;
    if(!skDry(x,y,&a)||!skDry(nx,ny,&b)||a!=b)return false;
    bool left=skDry(x-ax,y-ay,&ls)&&skDry(nx-ax,ny-ay,&ld)&&a==ls&&a==ld;
    bool right=skDry(x+ax,y+ay,&rs)&&skDry(nx+ax,ny+ay,&rd)&&a==rs&&a==rd;
    return left||right;
}
static bool skOccupied(int x,int y)
{
    struct ActorView a=actors();
    for(unsigned i=0;i<3;i++)
        if((a.mask&(1u<<i))&&huntX(a.x[i])==x&&huntY(a.y[i])==y)return true;
    return false;
}
static bool skLandHere(int x,int y)
{
    for(int d=1;d<=4;d++)
        if(skPadEdge(x,y,d)&&!skOccupied(x+mtDx[d],y+mtDy[d]))return true;
    return false;
}
static bool skAirEdge(int x,int y,int d)
{
    int nx=x+mtDx[d],ny=y+mtDy[d],ax=mtDy[d],ay=-mtDx[d];
    unsigned e,s;
    if(!skCell(x,y,&e,&s)||!skCell(nx,ny,&e,&s))return false;
    bool left=skCell(x-ax,y-ay,&e,&s)&&skCell(nx-ax,ny-ay,&e,&s);
    bool right=skCell(x+ax,y+ay,&e,&s)&&skCell(nx+ax,ny+ay,&e,&s);
    return left||right;
}
static bool skWalk(int gx,int gy)
{
    mountTestWaitSettled();int px,py;mountTestWorld(&px,&py);
    unsigned key=huntRouteKey(core->busRead32(core,mtSave),gx,gy);
    if(!key){frames(0,8);return false;}
    for(int d=1;d<=4;d++)if(key==mtDirKey[d]){
        unsigned e,s;
        if(!skCell(px+mtDx[d],py+mtDy[d],&e,&s)||(e&0xc00)||(s&3)){frames(0,8);return false;}
        return mountTestRideStep(d,px,py);
    }
    return false;
}
/* A calm cardinal greeting may reach three verified dry cells; a
 * mounting request still requires the actor's exact adjacent native tile. */
static int skFacing(int px,int py,int ax,int ay,unsigned maxRange)
{
    int dx=huntDelta(ax,px),dy=ay-py;
    if(dx&&dy)return 0;
    unsigned range=abs(dx)+abs(dy);
    if(!range||range>maxRange)return 0;
    int d=dx>0?4:dx<0?3:dy>0?1:2;
    for(unsigned i=1;i<=range;i++)
        if(!skDry(px+i*mtDx[d],py+i*mtDy[d],NULL))return 0;
    return d;
}
static int skApproach(unsigned maxSteps,bool greeting)
{
    // Before trust, avoid chasing frightened wild animals; let their
    // natural fear/noise clock decay. Boarding still demands adjacency.
    unsigned maxRange=greeting?3:1;
    for(unsigned attempt=0;attempt<maxSteps;attempt++){
        mountTestWaitSettled();
        struct LayerView v;struct ActorView a;
        if(!mountTestRead(&v,&a)){frames(0,1);continue;}
        int slot=mountTestTarget(&v),px,py;mountTestWorld(&px,&py);
        if(slot<0){
            if(skGeoType==11){
                unsigned id=layerFind(&v,skBirth);
                int tx=skBirth.x,ty=skBirth.y;
                if(id){
                    uint32_t a=layerRoam+24*(id-1);
                    tx=(int32_t)core->busRead32(core,a+8);ty=(int32_t)core->busRead32(core,a+12);
                }
                if(attempt%20==0){
                    printf("Sky carrier awaiting from %d,%d target resident=%u position=%d,%d count=%u mask=%u\n",px,py,id,tx,ty,v.count,v.mask);
                    for(unsigned s=0;s<3;s++)if(v.mask&(1u<<s))printf(" native %u species=%u home=%d,%d position=%d,%d\n",s,v.native[s].species,(int32_t)v.native[s].x,(int32_t)v.native[s].y,huntX(a.x[s]),huntY(a.y[s]));
                }
                static const int ringX[]={-6,0,6,0,-6,0,6,0};
                static const int ringY[]={3,6,3,-4,3,6,3,-4};
                unsigned phase=(attempt/20)%8;
                if(attempt%20>=15)frames(0,18);
                else skWalk(tx+ringX[phase],ty+ringY[phase]);
                continue;
            }
            if(attempt%20==0)printf("Sky carrier waiting at %d,%d count=%u mask=%u\n",px,py,v.count,v.mask);
            if(mountTestDistance(px,py,skBirth.x,skBirth.y)>5)skWalk(skBirth.x,skBirth.y-3);
            else{
                frames(0,28);
                if(attempt%5==4)skWalk(skBirth.x,(int32_t)skBirth.y+(py>=(int32_t)skBirth.y?6:-6));
            }
            continue;
        }
        int ax=huntX(a.x[slot]),ay=huntY(a.y[slot]);
        int d=skFacing(px,py,ax,ay,maxRange);
        unsigned fear=core->busRead8(core,mtBrain+28*slot+22);
        unsigned noise=core->busRead8(core,mtBrain+28*slot+20);
        unsigned face=actorDirection(slot),dist=mountTestDistance(px,py,ax,ay);
        if(attempt%8==0)printf("Sky approach %u P=%d,%d carrier=%d,%d fear/noise=%u/%u direction=%d range=%u\n",
            attempt,px,py,ax,ay,fear,noise,d,dist);
        if(d&&dist==maxRange&&(!fear||greeting)){
            bool occupied=false;
            for(unsigned peer=0;peer<3;peer++)if(peer!=(unsigned)slot&&(a.mask&(1u<<peer)))
                for(unsigned j=1;j<dist;j++)if(huntX(a.x[peer])==px+j*mtDx[d]&&huntY(a.y[peer])==py+j*mtDy[d])occupied=true;
            if(occupied){frames(0,8);continue;}
            if((core->busRead8(core,mountTestPlayer()+0x18)&15)!=(unsigned)d){
                frames(mtDirKey[d],2);frames(0,4);continue;
            }
            uint32_t o=objectsAddr+36*core->busRead8(core,rosterAddr+28*slot+20);
            if((greeting||!noise)&&!(core->busRead8(core,o)&0x42)&&!(core->busRead8(core,o+1)&1)&&
                core->busRead16(core,o+0x10)==core->busRead16(core,o+0x14)&&
                core->busRead16(core,o+0x12)==core->busRead16(core,o+0x16)&&
                ((core->busRead8(core,mtBrain+28*slot+27)>>1)&15)<=4&&
                (greeting||skPadEdge(px,py,d)))
                return slot;
            if(greeting||skPadEdge(px,py,d)){frames(0,1);continue;}
        }
        if(fear&&dist<=4&&attempt%5!=4){frames(0,8);continue;}
        if(!fear&&noise&&dist<=3){frames(0,8);continue;}
        int gxBest=0,gyBest=0;unsigned best=~0u;
        for(int k=1;k<=4;k++){
            unsigned r=maxRange;
            int gx=ax-r*mtDx[k],gy=ay-r*mtDy[k];
            if(!skDry(gx,gy,NULL)||!skFacing(gx,gy,ax,ay,r)||(!greeting&&!skPadEdge(gx,gy,k)))continue;
            unsigned score=2*mountTestDistance(px,py,gx,gy)+(k==(int)face?0:(fear?12:4))+(greeting?(3-r)*10:0);
            if(score<best){best=score;gxBest=gx;gyBest=gy;}
        }
        if(best!=~0u&&(!d||dist!=maxRange||!fear))skWalk(gxBest,gyBest);
        else frames(0,12);
    }
    return -1;
}
static void skWithdraw(void)
{
    for(unsigned i=0;i<100;i++){
        mountTestWaitSettled();struct LayerView v;struct ActorView a;
        if(!mountTestRead(&v,&a)){frames(0,1);continue;}
        int slot=mountTestTarget(&v),px,py;mountTestWorld(&px,&py);
        if(slot<0){frames(0,120);return;}
        int x=huntX(a.x[slot]),y=huntY(a.y[slot]);
        if(mountTestDistance(px,py,x,y)>=5){frames(0,112);return;}
        int gx=0,gy=0,best=100;
        for(int dy=-7;dy<=7;dy++)for(int dx=-7;dx<=7;dx++){
            if(abs(dx)+abs(dy)!=6||!skDry(x+dx,y+dy,NULL))continue;
            int score=mountTestDistance(px,py,x+dx,y+dy);
            if(score<best){best=score;gx=x+dx;gy=y+dy;}
        }
        if(best<100)skWalk(gx,gy);else frames(0,16);
    }
    assert(!"Natural sky greeting separation not achieved");
}
static void skReceipt(unsigned resident,unsigned sid,int x,int y)
{
    mountTestWaitSettled();
    assert(core->busRead8(core,skMount+19)==4&&!core->busRead8(core,symbol("sSwimming"))&&!core->busRead16(core,layerBreath));
    // Settled native motion and hardware OAM can publish in different
    // display frames. Keep the same strict physical receipt and bound
    // neutral waiting; the actual Yanmega route needed one frame once.
    unsigned waitOam=0;
    const uint32_t sp=spritesAddr+0x44*sid;
    while(!presentationOam(sp,symbol("sOamTables_32x32"),core->busRead16(core,sp),core->busRead16(core,sp+2),core->busRead16(core,sp+4)) && waitOam<3){
        frames(0,1);mountTestWaitSettled();waitOam++;
        int px,py;mountTestWorld(&px,&py);
        assert(px==x&&py==y&&core->busRead8(core,skMount+17)&&core->busRead8(core,skMount+16)==sid&&core->busRead8(core,skPin)==resident);
    }
    if(waitOam)printf("Sky OAM neutral wait %u at %d,%d attrs %04x/%04x/%04x pos=%d,%d invisibleFlags=%u mode=%u\n",waitOam,x,y,
        core->busRead16(core,sp),core->busRead16(core,sp+2),core->busRead16(core,sp+4),
        (int16_t)core->busRead16(core,sp+0x20),(int16_t)core->busRead16(core,sp+0x22),core->busRead8(core,sp+0x3e),core->busRead8(core,sp+0x42));
    mountTestRideReceiptOffsets(skMount,skPin,resident,sid,x,y,-16,-28);
    assert(((core->busRead16(core,spritesAddr+0x44*sid+4)>>10)&3)==0);
    uint32_t rider=mwRider();
    assert(((core->busRead16(core,rider+4)>>10)&3)==0);
    assert(oamMatch(core->busRead16(core,rider),core->busRead16(core,rider+2),core->busRead16(core,rider+4)));
    unsigned e,s;assert(skCell(x,y,&e,&s));
}
/* Optional native visual receipt for a refused unsafe sky landing.
 * Read only: observe actual live transferred sprites and OAM, plus the
 * native position/ownership invariants. Never write a gesture state. */
static bool skLandingProof(bool *candidate)
{
    const char *mode=getenv("ATLAS_SKY_LANDING_PROOF");
    if(!mode)return false;
    assert(!strcmp(mode,"baseline")||!strcmp(mode,"candidate"));
    *candidate=!strcmp(mode,"candidate");
    return true;
}
static void skLandingProbe(unsigned resident,unsigned sid,int x,int y,bool water)
{
    bool candidate=false;if(!skLandingProof(&candidate))return;
    skReceipt(resident,sid,x,y);
    const uint32_t sp=spritesAddr+0x44*sid,r=mwRider();
    const uint32_t main=symbol("gMain"),overworld=symbol("CB2_Overworld")|1u;
    unsigned saveCounter=core->busRead32(core,symbol("gSaveCounter"));
    unsigned starts=0,samples=0,visible=0,prev=0,lastActive=0;
    int min=0,max=0;bool peak=false;
    shot("build/atlas-emulator/landing-before.ppm");
    // Hold the first ordinary A, release, then press again while the
    // prospective presentation pulse is still active. The display
    // observer must never mistake a partial native camera update.
    for(unsigned f=0;f<40;f++){
        frames((f<4||(f>=6&&f<12))?1:0,1);
        if(mountTestBusy()||!mountTestSettled())continue;
        int px,py;mountTestWorld(&px,&py);assert(px==x&&py==y);
        assert(core->busRead8(core,skMount+17)&&core->busRead8(core,skMount+16)==sid&&core->busRead8(core,skPin)==resident);
        assert(core->busRead32(core,main+4)==overworld&&!startMenuReady());
        assert(core->busRead32(core,symbol("gSaveCounter"))==saveCounter);
        assert(!core->busRead8(core,symbol("sSwimming"))&&!core->busRead16(core,layerBreath));
        int co=(int16_t)core->busRead16(core,sp+0x26),ro=(int16_t)core->busRead16(core,r+0x26);
        int phase=(int16_t)core->busRead16(core,sp+0x2e);
        unsigned count=abs(phase);int off=co+16;
        assert(ro==co-12&&core->busRead16(core,sp+0x20)==core->busRead16(core,r+0x20)
            &&core->busRead16(core,sp+0x22)==core->busRead16(core,r+0x22));
        if(candidate){
            assert(water?(off>=0&&off<=4&&phase>=0):(off<=0&&off>=-4&&phase<=0));
            if(count&&!prev)starts++;
            if(count&&prev)assert(count<=prev); // second press cannot restart
            if(count)lastActive=f;
        }else assert(!off&&!phase);
        prev=count;samples++;
        if(off<min)min=off;if(off>max)max=off;
        if(presentationOam(sp,symbol("sOamTables_32x32"),core->busRead16(core,sp),core->busRead16(core,sp+2),core->busRead16(core,sp+4))
           &&oamMatch(core->busRead16(core,r),core->busRead16(core,r+2),core->busRead16(core,r+4))){
            visible++;
            if(!peak&&((candidate&&abs(off)==4)||(!candidate&&f>=6))){
                peak=true;shot("build/atlas-emulator/landing-peak.ppm");
            }
        }
        printf("Landing %s %u phase=%d offset=%d rider=%d rendered=%u\n",water?"water":"solid",f,phase,off,ro,visible);
    }
    assert(samples>=20&&visible>=12&&peak);
    if(candidate){assert(starts==1&&lastActive<24&&(water?(min==0&&max==4):(min==-4&&max==0)));}
    else assert(!starts&&min==0&&max==0);
    skReceipt(resident,sid,x,y);
    assert(!core->busRead16(core,sp+0x2e));
    shot("build/atlas-emulator/landing-after.ppm");
    printf("PASS actual %s unsafe landing: offset %d..%d, starts=%u, %u committed/%u rendered samples, stable tile/ownership/menu/save\n",water?"water":"solid",min,max,starts,samples,visible);
}
static void skLandingBeginCancel(unsigned sid)
{
    bool candidate=false;if(!skLandingProof(&candidate))return;
    frames(1,2);frames(0,2);
    s16 phase=(int16_t)core->busRead16(core,spritesAddr+0x44*sid+0x2e);
    assert(candidate?phase!=0:phase==0);
}
/* Check the first actual committed movement, not just an eventual
 * settled receipt after the short pulse would have expired by itself. */
static bool skLandingResume(unsigned sid,int direction,int px,int py)
{
    bool candidate=false;
    if(!skLandingProof(&candidate))return mountTestRideStep(direction,px,py);
    const uint32_t sp=spritesAddr+0x44*sid;
    for(unsigned f=0;f<32;f++){
        s16 before=(int16_t)core->busRead16(core,sp+0x2e);
        frames(mtDirKey[direction],1);
        if(mountTestBusy()){
            uint32_t frame=core->frameCounter(core);unsigned count=0;
            while(mountTestBusy()&&count++<500000){
                core->step(core);assert(core->frameCounter(core)-frame<=2);
            }
            assert(!mountTestBusy());
            elapsedFrames+=core->frameCounter(core)-frame;
        }
        int x,y;mountTestWorld(&x,&y);
        if(x==px&&y==py)continue;
        assert(huntDelta(x,px)==mtDx[direction]&&y-py==mtDy[direction]);
        // The pulse had not expired at admission; the first complete
        // moving transaction already removes it and restores hover.
        assert(candidate?before!=0:before==0);
        assert(!core->busRead16(core,sp+0x2e));
        assert((int16_t)core->busRead16(core,sp+0x26)==-16);
        assert((int16_t)core->busRead16(core,mwRider()+0x26)==-28);
        frames(0,2);mountTestWaitSettled();mountTestWorld(&x,&y);
        assert(huntDelta(x,px)==mtDx[direction]&&y-py==mtDy[direction]);
        printf("PASS ordinary valid movement canceled landing gesture at first committed stride, prior phase=%d, input frames=%u\n",before,f+1);
        return true;
    }
    return false;
}
/* Native six-update action, observed at actual ARM object/sprite offsets. */
static void skQuickStride(unsigned resident,unsigned sid,int d,int px,int py)
{
    bool began=false,saw=false;
    for(unsigned f=0;f<120;f++){
        frames(began?0:mtDirKey[d],1);
        if(mountTestBusy()){
            uint32_t frame=core->frameCounter(core);unsigned steps=0;
            unsigned wild=core->busRead8(core,layerUpdating),camera=core->busRead8(core,layerCamera);
            // The observed camera transaction needed 263287 CPU
            // instructions but only two physical display frames. Allow
            // sufficient instruction budget, retain the display bound.
            while(mountTestBusy()&&steps<1000000){
                core->step(core);steps++;assert(core->frameCounter(core)-frame<=2);
            }
            printf("Sky quick transaction markers=%u/%u steps=%u displays=%u final=%u/%u\n",wild,camera,steps,core->frameCounter(core)-frame,
                core->busRead8(core,layerUpdating),core->busRead8(core,layerCamera));
            assert(!mountTestBusy());
            elapsedFrames+=core->frameCounter(core)-frame;
        }
        int x,y;mountTestWorld(&x,&y);
        if(x!=px||y!=py)began=true;
        uint32_t r=mwRider();
        if(core->busRead8(core,mountTestPlayer()+0x1c)==(unsigned)(0x28+d)&&core->busRead16(core,r+0x32)==1){
            assert(core->busRead16(core,r+0x36)==2);
            unsigned tick=core->busRead16(core,r+0x38);assert(tick>=1&&tick<6);saw=true;
        }
        assert(core->busRead8(core,skMount+17)&&core->busRead8(core,skMount+16)==sid&&core->busRead8(core,skPin)==resident);
        if(began&&mountTestSettled())break;
    }
    assert(began&&saw&&core->busRead16(core,mwRider()+0x38)==6);
    skReceipt(resident,sid,px+mtDx[d],py+mtDy[d]);
    puts("PASS native sky stride used six-update action and one exact cardinal cell");
}
/* Route to the desired genuine terrain coordinate or nearest dry pad.
 * Restrict the projection to the actual ready local map and excursion. */
static int skRoute(int gx,int gy,bool landing)
{
    int px,py;mountTestWorld(&px,&py);
    uint32_t p=mountTestPlayer();
    int sx=(int16_t)core->busRead16(core,p+0x10),sy=(int16_t)core->busRead16(core,p+0x12);
    assert(sx>=0&&sx<35&&sy>=0&&sy<34);
    int start=sy*35+sx,q[1190],first[1190],head=0,tail=0;
    bool seen[1190]={0};
    q[tail++]=start;seen[start]=true;first[start]=0;
    int best=start,score=mountTestDistance(px,py,gx,gy);
    int ox=(int32_t)core->busRead32(core,skMount+20),oy=(int32_t)core->busRead32(core,skMount+24);
    while(head<tail){
        int at=q[head++],x=at%35,y=at/35,wx=huntX(x),wy=huntY(y);
        int dist=mountTestDistance(wx,wy,gx,gy);
        if(!landing&&dist<score){score=dist;best=at;}
        if((!landing&&!dist)||(landing&&skLandHere(wx,wy)))return first[at];
        for(int d=1;d<=4;d++){
            int nx=x+mtDx[d],ny=y+mtDy[d],na=ny*35+nx;
            if(nx<1||nx>=34||ny<1||ny>=33||seen[na]||
               abs(nx-sx)>14||abs(ny-sy)>14||
               mountTestDistance(huntX(nx),huntY(ny),ox,oy)>47||
               !skAirEdge(wx,wy,d)||skOccupied(huntX(nx),huntY(ny)))continue;
            seen[na]=true;first[na]=at==start?d:first[at];q[tail++]=na;
        }
    }
    return landing?0:first[best];
}
static bool skFly(unsigned resident,unsigned sid,int gx,int gy,bool landing,unsigned maxSteps)
{
    for(unsigned i=0;i<maxSteps;i++){
        mountTestWaitSettled();int x,y;mountTestWorld(&x,&y);
        if((!landing&&x==gx&&y==gy)||(landing&&skLandHere(x,y)))return true;
        int d=skRoute(gx,gy,landing);
        if(!d){frames(0,8);continue;}
        if(mountTestRideStep(d,x,y)){
            skReceipt(resident,sid,x+mtDx[d],y+mtDy[d]);
            printf("PASS sky cardinal step %d,%d carrier %u sprite %u\n",x+mtDx[d],y+mtDy[d],resident,sid);
        }else frames(0,12);
    }
    return false;
}
/* Optional apples-to-apples surface itinerary, on an existing natural
 * forest corridor rather than an injected obstacle. New Game plus ordinary
 * geographic inspection is explicitly assisted staging. Native terrain
 * reads choose directions; the actual trainer travels by ordinary keys. */
static bool skJourneyWalk(int gx,int gy,unsigned *commits)
{
    unsigned moves=0;
    for(unsigned i=0;i<64;i++){
        mountTestWaitSettled();
        int px,py;mountTestWorld(&px,&py);
        if(px==gx&&py==gy){*commits=moves;return true;}
        if(skWalk(gx,gy)){
            int x,y;mountTestWorld(&x,&y);
            assert(abs(huntDelta(x,px))+abs(y-py)==1);
            assert(!core->busRead8(core,skMount+17));
            assert(skDry(x,y,NULL));
            printf("WALK commit %u: (%d,%d)\n",++moves,x,y);
        }else frames(0,12);
    }
    return false;
}
/* Distinct wider natural water route. An initial 32-tile survey was
 * still entirely wet; further real travel found the opposite bank.
 * The fixed 40-cardinal-tile itinerary below reaches the same actual
 * dry position via unassisted swimming or a consenting sky carrier. */
static bool skJourneyPacedStep(int direction,int px,int py,bool strong)
{
    if(!strong)return mountTestRideStep(direction,px,py);
    int x,y;mountTestWaitSettled();mountTestWorld(&x,&y);assert(x==px&&y==py);
    for(unsigned retry=0;retry<3;retry++){
        for(unsigned f=0;f<100;f++){
            frames(mtDirKey[direction]|2,1);
            if(mountTestBusy())break;
            mountTestWorld(&x,&y);
            if(x!=px||y!=py)break;
        }
        frames(0,2);mountTestWaitSettled();mountTestWorld(&x,&y);
        if(x!=px||y!=py){
            frames(0,2);mountTestWaitSettled();mountTestWorld(&x,&y);
            assert(huntDelta(x,px)==mtDx[direction]&&y-py==mtDy[direction]);
            return true;
        }
        frames(0,30);
    }
    return false;
}
static int skJourneyRiverSwim(bool strong)
{
    const int sx=skBirth.x,sy=4897720,gy=4897680;
    unsigned n;
    assert(skJourneyWalk(sx,sy,&n));
    int px,py;mountTestWorld(&px,&py);
    assert(px==sx&&py==sy&&skDry(px,py,NULL));
    shot("build/atlas-emulator/river-south.ppm");
    unsigned start=elapsedFrames,swims=0,firstDry=0;
    for(unsigned i=1;i<=(unsigned)(sy-gy);i++){
        assert(mwCell(px,py-1));
        bool wetInput=core->busRead8(core,symbol("sSwimming"))||mwCell(px,py-1)==2;
        assert(skJourneyPacedStep(2,px,py,strong&&wetInput));py--;
        mountTestWorld(&px,&py);assert(px==sx&&py==sy-(int)i);
        bool wet=core->busRead8(core,symbol("sSwimming"));
        assert(!core->busRead16(core,layerBreath)&&!core->busRead8(core,skMount+17));
        if(wet){swims++;if(swims==20)shot("build/atlas-emulator/river-swimming.ppm");}
        else if(swims&&!firstDry)firstDry=i;
        printf("River %s step %u (%d,%d) wet=%u\n",strong?"strong":"easy",i,px,py,wet);
    }
    assert(swims>=30&&firstDry>32&&px==sx&&py==gy);
    assert(!core->busRead8(core,symbol("sSwimming"))&&skDry(px,py,NULL));
    printf("PASS surface river %s: 40 native tiles, %u swimming commits, first dry step %u, %u display frames to (%d,%d)\n",strong?"strong":"easy",swims,firstDry,elapsedFrames-start,px,py);
    shot("build/atlas-emulator/river-dry.ppm");
    featureColdContinue(0);
    int x,y;mountTestWorld(&x,&y);assert(x==sx&&y==gy&&!core->busRead8(core,symbol("sSwimming"))&&!core->busRead8(core,skMount+17));
    puts("PASS natural river swim cold Continue exact opposite dry destination");
    return 0;
}
static int skJourneyRiverAir(unsigned resident,unsigned sid,unsigned acquisitionStart)
{
    const int sx=skBirth.x,sy=4897720,gy=4897680;
    const int ox=(int32_t)core->busRead32(core,skMount+20),oy=(int32_t)core->busRead32(core,skMount+24);
    assert(skFly(resident,sid,sx,sy,false,40));
    int px,py;mountTestWorld(&px,&py);assert(px==sx&&py==sy&&skDry(px,py,NULL));
    printf("SKY river acquisition+approach %u display frames origin (%d,%d)\n",elapsedFrames-acquisitionStart,ox,oy);
    shot("build/atlas-emulator/river-south.ppm");
    unsigned start=elapsedFrames,moves=0,water=0;
    while(py>gy){
        assert(moves<40&&skAirEdge(px,py,2));
        assert(mountTestDistance(px,py-1,ox,oy)<=48);
        assert(mountTestRideStep(2,px,py));py--;moves++;
        skReceipt(resident,sid,px,py);
        unsigned e,s;assert(skCell(px,py,&e,&s));if(s&3)water++;
        const uint32_t sp=spritesAddr+0x44*sid,r=mwRider();
        /* Screenspace OAM must remain visible after multiple chunk rebases,
         * not just retain matching wrapped raw native world sprite positions. */
        for(unsigned i=0;i<2;i++){
            uint32_t obj=i?r:sp;
            unsigned a0=core->busRead16(core,obj),a1=core->busRead16(core,obj+2);
            assert((a0&0x300)!=0x200&&(a0&0xff)<160&&(a1&0x1ff)<240);
        }
        if(moves==20)shot("build/atlas-emulator/river-overflight.ppm");
        if(moves%10==0)printf("River sky north step %u (%d,%d) range=%u visible OAM\n",moves,px,py,mountTestDistance(px,py,ox,oy));
    }
    assert(px==sx&&py==gy&&moves==40&&water>=30&&skDry(px,py,NULL));
    unsigned wait=0;
    while(!skLandHere(px,py)&&wait++<120){frames(0,1);skReceipt(resident,sid,px,py);}
    assert(skLandHere(px,py));
    unsigned flight=elapsedFrames-start,range=mountTestDistance(px,py,ox,oy);
    frames(1,2);frames(0,24);mountTestWaitSettled();
    assert(!core->busRead8(core,skMount+17)&&!core->busRead8(core,skPin));
    int x,y;mountTestWorld(&x,&y);assert(x==sx&&y==gy);
    struct LayerView v;struct ActorView a;
    assert(mountTestRead(&v,&a)&&mountTestTarget(&v)>=0&&layerFind(&v,skBirth)==resident);
    assert((int16_t)core->busRead16(core,mwRider()+0x26)==0);
    printf("PASS surface river sky: %u native tiles, %u over water, %u flight display frames, %u incl safe landing, range=%u at (%d,%d)\n",moves,water,flight,elapsedFrames-start,range,x,y);
    shot("build/atlas-emulator/river-dry.ppm");
    featureColdContinue(0);
    mountTestWorld(&x,&y);assert(x==sx&&y==gy&&!core->busRead8(core,skMount+17)&&!core->busRead8(core,skPin)&&!mtPoints());
    puts("PASS natural river sky cold Continue exact unmounted opposite dry destination");
    return 0;
}
static int skJourneyFoot(void)
{
    const int sx=skBirth.x+2,sy=skBirth.y,gx=skBirth.x+6,gy=skBirth.y;
    unsigned n=0,e,s;
    assert(skJourneyWalk(sx,sy,&n));
    mountTestWaitSettled();assert(skDry(sx,sy,NULL)&&skDry(gx,gy,NULL));
    for(int i=1;i<=3;i++)assert(skCell(sx+i,sy,&e,&s)&&(e&0xc00)&&!(s&3));
    shot("build/atlas-emulator/journey-west.ppm");
    unsigned blockedStart=elapsedFrames;
    frames(16,48);frames(0,4);mountTestWaitSettled();
    int x,y;mountTestWorld(&x,&y);assert(x==sx&&y==sy);
    printf("WALK direct held east refusal: %u display frames, stayed (%d,%d)\n",elapsedFrames-blockedStart,x,y);
    shot("build/atlas-emulator/journey-blocked.ppm");
    unsigned start=elapsedFrames;
    assert(skJourneyWalk(gx,gy,&n));
    assert(n>4&&n<=24);
    printf("PASS journey walk: %u native commits, %u display frames, no mount, exact (%d,%d)\n",n,elapsedFrames-start,gx,gy);
    shot("build/atlas-emulator/journey-destination.ppm");
    featureColdContinue(0);
    mountTestWorld(&x,&y);assert(x==gx&&y==gy&&!core->busRead8(core,skMount+17)&&!core->busRead8(core,skPin));
    puts("PASS ordinary detour cold Continue exact unmounted destination");
    return 0;
}
static int skJourneyAir(unsigned resident,unsigned sid,unsigned acquisitionStart)
{
    const int sx=skBirth.x+2,sy=skBirth.y,gx=skBirth.x+6,gy=skBirth.y;
    int x,y;unsigned e,s;
    assert(skFly(resident,sid,sx,sy,false,40));
    mountTestWorld(&x,&y);assert(x==sx&&y==sy);
    assert(skDry(sx,sy,NULL)&&skDry(gx,gy,NULL));
    assert(skLandHere(gx,gy));
    printf("SKY voluntary acquisition+approach %u display frames, trust=%u\n",elapsedFrames-acquisitionStart,mtPoints());
    shot("build/atlas-emulator/journey-west.ppm");
    unsigned start=elapsedFrames;
    for(int i=1;i<=4;i++){
        assert(skCell(x+1,y,&e,&s)&&!(s&3));
        assert(i==4?!(e&0xc00):(e&0xc00)!=0);
        assert(mountTestRideStep(4,x,y));x++;skReceipt(resident,sid,x,y);
        if(i==2)shot("build/atlas-emulator/journey-overflight.ppm");
        printf("SKY commit %d: (%d,%d) entry %u\n",i,x,y,e&1023);
    }
    assert(x==gx&&y==gy);
    unsigned flight=elapsedFrames-start;
    frames(1,2);frames(0,24);mountTestWaitSettled();
    assert(!core->busRead8(core,skMount+17)&&!core->busRead8(core,skPin));
    mountTestWorld(&x,&y);assert(x==gx&&y==gy);
    struct LayerView v;struct ActorView a;
    assert(mountTestRead(&v,&a)&&mountTestTarget(&v)>=0&&layerFind(&v,skBirth)==resident);
    assert((int16_t)core->busRead16(core,mwRider()+0x26)==0);
    printf("PASS journey sky: 4 native commits, %u flight display frames, %u incl safe landing; exact (%d,%d)\n",flight,elapsedFrames-start,x,y);
    shot("build/atlas-emulator/journey-destination.ppm");
    featureColdContinue(0);
    mountTestWorld(&x,&y);assert(x==gx&&y==gy&&!core->busRead8(core,skMount+17)&&!core->busRead8(core,skPin)&&!mtPoints());
    puts("PASS voluntary overflight cold Continue exact unmounted destination");
    return 0;
}
static int transportSkyTour(bool waterRoute)
{
    if(waterRoute){
        skGeoType=11;skGeoVisits=19;skLandingX=11062481;skLandingY=4897722;
        skBirth=(struct LayerKey){11062491,4897729,SPECIES_YANMEGA,0};
    }
    assert(core->busRead32(core,symbol("gAtlasWorldSeed"))==(waterRoute?2928217779u:1704718496u));
    assert(!core->busRead8(core,symbol("sAtlasHabitatFixtureMode")));
    assert(core->busRead16(core,symbol("sAtlasGenerationVersion"))==54);
    sMountTestKey=skBirth;
    layerRoam=symbol("sRoam");layerAttached=symbol("sAttached");
    layerBreath=symbol("sBreath");layerFault=symbol("sLayerFault");
    layerMap=symbol("gBackupMapLayout");layerUpdating=symbol("sWildlifeUpdating");
    layerCamera=symbol("sAtlasCameraUpdating");
    rivalryMapX=symbol("sMapX");rivalryMapY=symbol("sMapY");
    mtSave=symbol("gSaveBlock1Ptr");mtAvatar=symbol("gPlayerAvatar");mtBrain=symbol("sWild");
    skMount=symbol("sMount");skPin=symbol("sMountedResident");
    uint32_t geo=symbol("gAtlasGeoResult");
    trInit();for(unsigned i=0;i<skGeoVisits;i++)assert(gvGeo(skGeoType));
    assert(core->busRead32(core,geo)==(uint32_t)skLandingX&&core->busRead32(core,geo+4)==(uint32_t)skLandingY);
    const char *journey=getenv("ATLAS_TRIP_CHOICE");
    assert(!journey||!getenv("ATLAS_SKY_LANDING_PROOF"));
    assert(!journey||(waterRoute?(!strcmp(journey,"river-swim")||!strcmp(journey,"river-fast")||!strcmp(journey,"river-fly")):(!strcmp(journey,"walk")||!strcmp(journey,"fly"))));
    unsigned acquisitionStart=elapsedFrames;
    if(journey&&(!strcmp(journey,"river-swim")||!strcmp(journey,"river-fast")))return skJourneyRiverSwim(!strcmp(journey,"river-fast"));
    if(journey&&!strcmp(journey,"walk"))return skJourneyFoot();
    // Corviknight birth is one tile south of GEO landing; avoid spawning
    // beside the player by ordinary north movement to the surveyed pad.
    if(!waterRoute){
        for(unsigned i=0;i<20;i++){
            int x,y;mountTestWaitSettled();mountTestWorld(&x,&y);
            if(x==(int32_t)skBirth.x&&y==(int32_t)skBirth.y-8)break;
            skWalk(skBirth.x,skBirth.y-8);
        }
        int ax,ay;mountTestWorld(&ax,&ay);
        assert(ax==(int32_t)skBirth.x&&ay==(int32_t)skBirth.y-8);
        frames(0,60);
    }
    int slot=skApproach(280,true);
    if(slot<0){fprintf(stderr,"Natural sky carrier not approached\n");return 3;}
    assert(!mtPoints()&&!core->busRead8(core,skMount+17));
    unsigned gen=core->busRead32(core,rosterAddr+28*slot+16);
    struct ActorView nearby=actors();int px,py;mountTestWorld(&px,&py);
    unsigned range=mountTestDistance(px,py,huntX(nearby.x[slot]),huntY(nearby.y[slot]));
    printf("Natural sky identity species=%u birth=%d,%d admitted slot=%d gen=%u range=%u\n",skBirth.species,(int32_t)skBirth.x,(int32_t)skBirth.y,slot,gen,range);
    assert(range==3);frames(257,2);frames(0,15);
    assert(!mtTrustEntry()&&!mtPoints()&&!core->busRead8(core,skMount+17)&&!core->busRead8(core,skPin));
    shot("build/atlas-emulator/transport-sky-refusal.ppm");
    printf("PASS native unearned R+A at range %u gives no trust or carrier ownership\n",range);
    for(unsigned g=1;g<=3;g++){
        bool earned=false;
        for(unsigned i=0;i<8&&!earned;i++){
            skWithdraw();mtWaitCooldown();slot=skApproach(220,true);
            if(slot<0)continue;
            assert(mtPoints()==g-1);
            struct ActorView near=actors();int gx,gy;mountTestWorld(&gx,&gy);
            unsigned distance=mountTestDistance(gx,gy,huntX(near.x[slot]),huntY(near.y[slot]));
            assert(distance==3);frames(1,2);frames(0,12);
            printf("Sky greeting %u attempt %u range=%u points=%u\n",g,i,distance,mtPoints());
            earned=mtPoints()==g;
        }
        if(!earned){fprintf(stderr,"Natural sky greeting %u unobserved\n",g);return 3;}
        // After one real greeting the bold animal may calmly accept a
        // close approach, but one point is still below ride consent.
        if(g==1){
            mtWaitCooldown();
            int unearned=skApproach(240,false);
            if(unearned<0){fprintf(stderr,"Natural pre-consent adjacent sky request unobserved\n");return 3;}
            assert(mtPoints()==1);
            struct ActorView near=actors();int gx,gy;mountTestWorld(&gx,&gy);
            assert(mountTestDistance(gx,gy,huntX(near.x[unearned]),huntY(near.y[unearned]))==1);
            frames(257,2);frames(0,15);
            assert(mtPoints()==1&&!core->busRead8(core,skMount+17)&&!core->busRead8(core,skPin));
            shot("build/atlas-emulator/transport-sky-adjacent-refusal.ppm");
            puts("PASS adjacent one-point sky request refused without consent, no trust gain");
        }
    }
    mtWaitCooldown();mtReady=true;
    bool boarded=false;
    for(unsigned i=0;i<6&&!boarded;i++){
        slot=skApproach(240,false);
        if(slot>=0){assert(mtPoints()==3);frames(257,2);frames(0,16);}
        boarded=!!core->busRead8(core,skMount+17);
        if(!boarded){skWithdraw();mtWaitCooldown();}
    }
    if(!boarded){fprintf(stderr,"Native sky takeoff unobserved\n");return 3;}
    unsigned sid=core->busRead8(core,skMount+16),resident=core->busRead8(core,skPin);
    int x,y;mountTestWorld(&x,&y);skReceipt(resident,sid,x,y);
    shot("build/atlas-emulator/transport-sky-takeoff.ppm");
    printf("PASS native voluntary takeoff at %d,%d resident=%u sprite=%u with elevated OBJ and original identity\n",x,y,resident,sid);

    if(journey&&!strcmp(journey,"fly"))return skJourneyAir(resident,sid,acquisitionStart);
    if(journey&&!strcmp(journey,"river-fly"))return skJourneyRiverAir(resident,sid,acquisitionStart);
    unsigned obstacle,sem;
    if(!waterRoute){
        // Host actual ready stream identified a connected 3x3 tree at
        // x=birth+3..+5, y=birth..+2, with ordinary pads on both sides.
        assert(skFly(resident,sid,skBirth.x+2,skBirth.y,false,40));
        mountTestWorld(&x,&y);
        for(unsigned i=0;i<2;i++){
            unsigned e,s;assert(skCell(x+1,y,&e,&s)&&(e&0xc00)&&!(s&3));
            if(!i)skQuickStride(resident,sid,4,x,y);
            else assert(mountTestRideStep(4,x,y));
            x++;skReceipt(resident,sid,x,y);
        }
        assert(skCell(x,y,&obstacle,&sem)&&(obstacle&0xc00)&&!(sem&3));
        skReceipt(resident,sid,x,y);
        shot("build/atlas-emulator/transport-sky-overflight.ppm");
        printf("PASS traversed actual blocked dry native tile %u at %d,%d\n",obstacle&1023,x,y);
        skLandingProbe(resident,sid,x,y,false);
        unsigned saveCounter=core->busRead32(core,symbol("gSaveCounter"));
        uint32_t main=symbol("gMain"),overworld=symbol("CB2_Overworld")|1u;
        const unsigned unsafe[]={1,8,4,264};
        for(unsigned i=0;i<sizeof(unsafe)/sizeof(unsafe[0]);i++){
            frames(unsafe[i],2);frames(0,15);skReceipt(resident,sid,x,y);
            assert(!startMenuReady()&&core->busRead32(core,main+4)==overworld);
            assert(core->busRead32(core,symbol("gSaveCounter"))==saveCounter);
        }
        shot("build/atlas-emulator/transport-sky-landing-refusal.ppm");
        puts("PASS A/START/SELECT/R+START cannot land, enter another screen, save or discard carrier above blocked terrain");
        // Continue east across the final raw-solid cell to the opposite side.
        skLandingBeginCancel(sid);
        assert(skCell(x+1,y,&obstacle,&sem)&&(obstacle&0xc00)&&!(sem&3));
        assert(skLandingResume(sid,4,x,y));x++;skReceipt(resident,sid,x,y);
        assert(skDry(x+1,y,NULL));
        assert(mountTestRideStep(4,x,y));x++;skReceipt(resident,sid,x,y);
        assert(x==(int32_t)skBirth.x+6&&y==(int32_t)skBirth.y);
        shot("build/atlas-emulator/transport-sky-opposite-bank.ppm");
        puts("PASS complete connected three-cell tree overflight reached opposite dry side");
    }else{
        // Exact ready tributary: dry pad at y4897720, real raw-blocked
        // river starts y4897718. Cross to water then retreat normally.
        assert(skFly(resident,sid,skBirth.x,4897720,false,40));
        mountTestWorld(&x,&y);
        assert(x==(int32_t)skBirth.x&&y==4897720);
        for(unsigned i=0;i<2;i++){
            assert(mountTestRideStep(2,x,y));y--;
            skReceipt(resident,sid,x,y);
        }
        assert(y==4897718&&skCell(x,y,&obstacle,&sem)&&(obstacle&0xc00)&&(sem&3));
        skLandingProbe(resident,sid,x,y,true);
        frames(1,2);frames(0,15);skReceipt(resident,sid,x,y);
        shot("build/atlas-emulator/transport-sky-water.ppm");
        puts("PASS true river flyover did not switch to swimming or permit unsafe landing");
        bool landingCandidate=false;
        unsigned returnSteps=2;
        if(skLandingProof(&landingCandidate)){
            // The reverse-direction control can consume the entire pulse
            // before claiming a new tile. Exercise an independently ready
            // forward air edge during the pulse, then retreat normally.
            assert(skAirEdge(x,y,2));
            skLandingBeginCancel(sid);
            assert(skLandingResume(sid,2,x,y));y--;
            skReceipt(resident,sid,x,y);
            returnSteps++;
        }
        for(unsigned i=0;i<returnSteps;i++){
            assert(mountTestRideStep(1,x,y));y++;
            skReceipt(resident,sid,x,y);
        }
        assert(y==4897720 && skLandHere(x,y));
        shot("build/atlas-emulator/transport-sky-dry-return.ppm");
    }

    assert(skFly(resident,sid,0,0,true,40));
    mountTestWorld(&x,&y);assert(skLandHere(x,y));
    frames(1,2);frames(0,24);
    assert(!core->busRead8(core,skMount+17)&&!core->busRead8(core,skPin));
    assert(!core->busRead8(core,symbol("sSwimming"))&&!core->busRead16(core,layerBreath));
    struct LayerView v;struct ActorView a;
    assert(mountTestRead(&v,&a)&&mountTestTarget(&v)>=0&&layerFind(&v,skBirth)==resident);
    assert((int16_t)core->busRead16(core,mwRider()+0x26)==0);
    assert(((core->busRead16(core,mwRider()+4)>>10)&3)==2);
    mwArtMatches(false);
    shot("build/atlas-emulator/transport-sky-landed.ppm");
    puts("PASS dry landing restores same native wildlife identity and ordinary trainer");
    int nx,ny;mountTestWorld(&nx,&ny);assert(nx==x&&ny==y);
    featureColdContinue(0);
    mountTestWorld(&nx,&ny);assert(nx==x&&ny==y&&!core->busRead8(core,skMount+17)&&!core->busRead8(core,skPin)&&!mtPoints());
    puts("PASS cold Continue after native sky transport, exact position and no transient ownership");
    return 0;
}
