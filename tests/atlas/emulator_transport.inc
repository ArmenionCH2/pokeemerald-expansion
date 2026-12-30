/* Native ground-ride acceptance uses normal key input in a new production
 * world. The chosen individual is a natural host-qualified Stantler, not a
 * substituted pool or injected game state. RTC 1744718405000; seed
 * 2928217779; fifth normal GEO Plateau destination (4591863,3617476).
 * Exact birth (4591862,3617472) is the second naturally selected Stantler.
 * Every interaction and position change below is ordinary controller input.
 * Runtime reads are assertions/route observations, never state writes. */
static struct LayerKey sMountTestKey={4591862,3617472,SPECIES_STANTLER,0};
static uint32_t mtSave,mtAvatar,mtBrain;
static bool mtReady;
static const int mtDx[]={0,0,0,-1,1},mtDy[]={0,1,-1,0,0};
static const unsigned mtDirKey[]={0,128,64,32,16};
static uint32_t mountTestPlayer(void)
{
    return objectsAddr+36*core->busRead8(core,mtAvatar+5);
}
static void mountTestWorld(int *x,int *y)
{
    uint32_t p=mountTestPlayer();
    *x=huntX(core->busRead16(core,p+0x10));*y=huntY(core->busRead16(core,p+0x12));
}
static bool mountTestBusy(void)
{
    return core->busRead8(core,layerUpdating) || core->busRead8(core,layerCamera);
}
static bool mountTestRead(struct LayerView *view,struct ActorView *actorsOut)
{
    *view=observeLayers();
    if(incompleteSince)return false;
    assert(view->layer==sMountTestKey.layer);
    *actorsOut=actors();return true;
}
static int mountTestTarget(const struct LayerView *view)
{
    for(unsigned i=0;i<3;i++)
        if((view->mask&(1u<<i)) && layerEqual(view->native[i],sMountTestKey))return i;
    return -1;
}
static void mountTestWalk(int gx,int gy)
{
    if(mountTestBusy()){frames(0,8);return;}
    unsigned key=huntRouteKey(core->busRead32(core,mtSave),gx,gy);
    frames(key,8);frames(0,12);
}
static unsigned mountTestDistance(int x,int y,int ax,int ay)
{
    return abs(huntDelta(x,ax))+abs(y-ay);
}
static bool mountTestDry(int x,int y)
{
    if(x<0||x>=35||y<0||y>=34)return false;
    uint32_t map=core->busRead32(core,layerMap+8);
    unsigned entry=core->busRead16(core,map+2*(35*y+x));
    return !(entry&0xc00) && (entry&1023)!=558;
}
static int mountTestFacing(int ax,int ay)
{
    int px,py;mountTestWorld(&px,&py);
    for(int d=1;d<=4;d++)
        if(huntDelta(ax,px)==mtDx[d] && ay-py==mtDy[d])return d;
    return 0;
}
/* Target must be within the native admission neighborhood. Approach behind
 * its actual current facing direction so unearned trust never bypasses
 * natural fear, and avoid dashing. */
static int mountTestApproach(unsigned maxSteps,bool greeting)
{
    for(unsigned attempt=0;attempt<maxSteps;attempt++)
    {
        struct LayerView v;struct ActorView av;
        if(!mountTestRead(&v,&av)){frames(0,1);continue;}
        int slot=mountTestTarget(&v),px,py;mountTestWorld(&px,&py);
        if(slot<0)
        {
            if(attempt%32==0)printf("Mount target waiting player %d,%d residents=%u mask=%u\n",px,py,v.count,v.mask);
            mountTestWalk(4591863,3617475);continue;
        }
        int ax=huntX(av.x[slot]),ay=huntY(av.y[slot]);
        unsigned face=actorDirection(slot);
        assert(face>=1 && face<=4);
        int d=mountTestFacing(ax,ay);
        unsigned fear=core->busRead8(core,mtBrain+28*slot+22);
        uint32_t p=mountTestPlayer();
        unsigned playerFace=core->busRead8(core,p+0x18)&15;
        if(attempt%16==0)printf("Approach %u player=%d,%d actor=%d,%d face=%u playerFace=%u fear/noise=%u/%u adjacent=%d avatar=%u\n",attempt,px,py,ax,ay,face,playerFace,core->busRead8(core,mtBrain+28*slot+22),core->busRead8(core,mtBrain+28*slot+20),d,core->busRead8(core,mtAvatar+3));
        if(d && (!fear||greeting))
        {
            if(playerFace!=(unsigned)d){frames(mtDirKey[d],2);frames(0,4);continue;}
            // Do not insist on a held position while a native actor is
            // actually moving. The ordinary greet/request handler enforces
            // the remaining movement/health/encounter conditions.
            uint32_t o=objectsAddr+36*core->busRead8(core,rosterAddr+28*slot+20);
            if((!mtReady || !core->busRead8(core,mtBrain+28*slot+20)) &&
               !(core->busRead8(core,o)&0x42) && !(core->busRead8(core,o+1)&1) &&
               core->busRead16(core,o+0x10)==core->busRead16(core,o+0x14) &&
               core->busRead16(core,o+0x12)==core->busRead16(core,o+0x16) &&
               core->busRead8(core,mtAvatar+3)!=1 &&
               !(core->busRead8(core,p)&2) &&
               core->busRead16(core,p+0x10)==core->busRead16(core,p+0x14) &&
               core->busRead16(core,p+0x12)==core->busRead16(core,p+0x16) &&
               ((core->busRead8(core,mtBrain+28*slot+27)>>1)&15)<=4)
                return slot;
            frames(0,1);continue;
        }
        if(d && fear && !mtReady){frames(0,1);continue;}
        // Prefer the tile behind the actor, then a perpendicular side.
        // Choose only native passable cells, not the creature's occupied tile.
        int desired=-1;unsigned best=~0u;
        for(int k=1;k<=4;k++)
        {
            int gx=av.x[slot]-mtDx[k],gy=av.y[slot]-mtDy[k];
            if(!mountTestDry(gx,gy))continue;
            unsigned distance=mountTestDistance(px,py,huntX(gx),huntY(gy));
            unsigned score=2*distance+(k==face?0:1);
            if(score<best){best=score;desired=k;}
        }
        if(desired>=1)
            mountTestWalk(huntX(av.x[slot]-mtDx[desired]),huntY(av.y[slot]-mtDy[desired]));
        else frames(0,16);
    }
    return -1;
}

static void mountTestWithdraw(void)
{
    for(unsigned attempt=0;attempt<110;attempt++)
    {
        struct LayerView v;struct ActorView av;
        if(!mountTestRead(&v,&av)){frames(0,1);continue;}
        int slot=mountTestTarget(&v),px,py;mountTestWorld(&px,&py);
        if(slot<0){frames(0,120);return;}
        int ax=huntX(av.x[slot]),ay=huntY(av.y[slot]);
        if(mountTestDistance(px,py,ax,ay)>=5)
        {
            frames(0,112);
            return;
        }
        // Withdraw toward the open east of the known plateau.
        mountTestWalk(ax+6,ay);
    }
    assert(!"Natural greeting separation not achieved");
}
static uint32_t mtTrustEntry(void)
{
    uint32_t base=symbol("sRideTrust");
    for(unsigned i=0;i<4;i++){
        uint32_t e=base+i*20;
        if((core->busRead32(core,e+4)&0x7ffffff)==sMountTestKey.x &&
            ((core->busRead32(core,e+4)>>27)&3)==sMountTestKey.layer &&
            core->busRead32(core,e+8)==sMountTestKey.y &&
            core->busRead16(core,e+12)==sMountTestKey.species)return e;
    }
    return 0;
}
static unsigned mtPoints(void)
{
    uint32_t e=mtTrustEntry();
    return e?core->busRead8(core,e+16):0;
}
static void mtWaitCooldown(void)
{
    for(unsigned i=0;i<300;i++){
        uint32_t e=mtTrustEntry();if(!e||!core->busRead8(core,e+17))return;
        frames(0,1);
    }
    assert(!"Ride cooldown did not expire");
}
/* Read-only settled step receipt. The observer never changes native save,
 * object, map, trust or transport state. */
static bool mountTestSettled(void)
{
    if(mountTestBusy() || core->busRead8(core,mtAvatar+3)==1)return false;
    uint32_t p=mountTestPlayer();
    return !(core->busRead8(core,p)&2) &&
        core->busRead16(core,p+0x10)==core->busRead16(core,p+0x14) &&
        core->busRead16(core,p+0x12)==core->busRead16(core,p+0x16);
}
static void mountTestWaitSettled(void)
{
    for(unsigned f=0;f<160;f++){
        if(mountTestSettled())return;
        frames(0,1);
    }
    assert(!"Mounted native tile failed to settle");
}
static void mountTestChunk(s32 *cx,s32 *cy)
{
    uint32_t vars=core->busRead32(core,mtSave)+0x139c;
    *cx=(s32)(core->busRead16(core,vars+2*0xfb)|(u32)core->busRead16(core,vars+2*0xfc)<<16);
    *cy=(s32)(core->busRead16(core,vars+2*0xfd)|(u32)core->busRead16(core,vars+2*0xfe)<<16);
}
static uint32_t mountTestAnchor(unsigned resident)
{
    uint32_t found=0;
    for(unsigned i=0;i<4;i++){
        uint32_t a=layerRoam+1212+12*i;
        if(core->busRead8(core,a+9)&&core->busRead8(core,a+8)==resident){
            assert(!found);
            found=a;
        }
    }
    assert(found);
    return found;
}
static void mountTestRideReceiptOffsets(uint32_t mount,uint32_t pin,unsigned resident,unsigned sid,int px,int py,int carrierY,int riderY)
{
    assert(mountTestSettled());
    s32 sx,sy;nativeWorldPosition(&sx,&sy,FALSE);
    assert(sx==px&&sy==py);
    assert(core->busRead8(core,mount+17)&&core->busRead8(core,pin)==resident);
    assert(core->busRead8(core,mount+16)==sid);
    assert((core->busRead32(core,mount+4)&0x7ffffff)==sMountTestKey.x &&
           ((core->busRead32(core,mount+4)>>27)&3)==sMountTestKey.layer &&
           core->busRead32(core,mount+8)==sMountTestKey.y &&
           core->busRead16(core,mount+12)==sMountTestKey.species);
    const unsigned count=core->busRead8(core,layerRoam+1201);
    assert(resident&&resident<=count&&count<=50);
    unsigned copies=0;
    for(unsigned i=0;i<count;i++){
        uint32_t r=layerRoam+24*i;
        if(core->busRead32(core,r)==sMountTestKey.x&&core->busRead32(core,r+4)==sMountTestKey.y&&
           core->busRead16(core,r+16)==sMountTestKey.species&&((core->busRead8(core,r+19)>>3)&3)==sMountTestKey.layer){
            copies++;
            assert(i+1==resident && core->busRead8(core,r+22));
            assert(core->busRead32(core,r+8)==(uint32_t)px&&core->busRead32(core,r+12)==(uint32_t)py);
        }
    }
    assert(copies==1);
    uint32_t anchor=mountTestAnchor(resident);
    assert(core->busRead8(core,anchor+9)==4);
    assert(core->busRead32(core,anchor)==(uint32_t)px && core->busRead32(core,anchor+4)==(uint32_t)py);
    struct ActorView av=actors();
    for(unsigned i=0;i<3;i++)if(av.mask&(1u<<i)){
        uint32_t slot=rosterAddr+28*i;
        assert((core->busRead32(core,slot+4)&0x7ffffff)!=sMountTestKey.x ||
            ((core->busRead32(core,slot+4)>>27)&3)!=sMountTestKey.layer ||
            core->busRead32(core,slot+8)!=sMountTestKey.y ||
            core->busRead16(core,slot+12)!=sMountTestKey.species);
    }
    uint32_t sprite=spritesAddr+sid*0x44;
    uint32_t rider=spritesAddr+0x44*core->busRead8(core,mountTestPlayer()+0x23);
    assert((core->busRead32(core,sprite+0x1c)&~1u)==symbol("MountSpriteCallback"));
    assert((core->busRead8(core,sprite+0x3e)&5)==1);
    assert(core->busRead16(core,paletteTags+2*(core->busRead16(core,sprite+4)>>12))==(0x4000|sMountTestKey.species));
    assert(core->busRead16(core,sprite+0x20)==core->busRead16(core,rider+0x20));
    assert(core->busRead16(core,sprite+0x22)==core->busRead16(core,rider+0x22));
    assert((int16_t)core->busRead16(core,sprite+0x26)==carrierY);
    assert((int16_t)core->busRead16(core,rider+0x26)==riderY);
    assert(presentationOam(sprite,symbol("sOamTables_32x32"),core->busRead16(core,sprite),core->busRead16(core,sprite+2),core->busRead16(core,sprite+4)));
}
static void mountTestRideReceipt(uint32_t mount,uint32_t pin,unsigned resident,unsigned sid,int px,int py)
{
    mountTestRideReceiptOffsets(mount,pin,resident,sid,px,py,0,-12);
}
/* Send one exact cardinal D-pad step. Drop the button as soon as the native
 * logical tile changes, then await real movement and camera settlement.
 * A transient camera/reconcile frame is not a completed movement receipt. */
static bool mountTestRideStep(int direction,int px,int py)
{
    int x,y;mountTestWaitSettled();mountTestWorld(&x,&y);
    assert(x==px&&y==py);
    for(unsigned retry=0;retry<3;retry++){
        for(unsigned f=0;f<100;f++){
            frames(mtDirKey[direction],1);
            if(mountTestBusy())break;
            mountTestWorld(&x,&y);
            if(x!=px||y!=py)break;
        }
        frames(0,2);mountTestWaitSettled();mountTestWorld(&x,&y);
        if(x!=px||y!=py){
            frames(0,2);mountTestWaitSettled();
            mountTestWorld(&x,&y);
            assert(huntDelta(x,px)==mtDx[direction]&&y-py==mtDy[direction]);
            return true;
        }
        frames(0,30);
    }
    return false;
}
/* Sustain one D-pad direction across four distinct native strides.
 * The pin/anchor must acknowledge each committed cardinal move without
 * losing the carrier or skipping a tile while player input is held. */
static unsigned mountTestHoldSouth(uint32_t mount,uint32_t pin,unsigned resident,unsigned sid,int px,int py)
{
    int lastY=py;unsigned commits=0,partial=0;
    bool endpoint=false;
    uint32_t r=layerRoam+24*(resident-1);
    mountTestRideReceipt(mount,pin,resident,sid,px,py);
    for(unsigned f=0;f<240;f++){
        frames(128,1);
        if(mountTestBusy())continue;
        assert(core->busRead8(core,mount+17)&&core->busRead8(core,pin)==resident&&core->busRead8(core,mount+16)==sid);
        int cy=(int32_t)core->busRead32(core,r+12);
        assert(core->busRead32(core,r+8)==(uint32_t)px);
        uint32_t anchor=mountTestAnchor(resident);
        assert(core->busRead8(core,anchor+9)==4&&core->busRead32(core,anchor)==(uint32_t)px);
        // A VBlank probe may interrupt the few stores in the native
        // commit. Require coherence next frame, rather than count a
        // half-written resident/anchor as a completed receipt.
        if(core->busRead32(core,anchor+4)!=(uint32_t)cy){assert(++partial<=2);continue;}
        partial=0;
        if(cy!=lastY){
            assert(cy==lastY+1);
            lastY=cy;commits++;
        }
        int x,y;mountTestWorld(&x,&y);
        assert(x==px&&y>=py&&y<=py+4);
        if(y==py+4){endpoint=true;break;}
    }
    frames(0,2);mountTestWaitSettled();frames(0,2);
    if(!endpoint)return 0;
    int cy=(int32_t)core->busRead32(core,r+12);
    if(cy!=lastY){
        assert(cy==lastY+1);
        lastY=cy;commits++;
    }
    assert(lastY==py+4&&commits==4);
    mountTestRideReceipt(mount,pin,resident,sid,px,py+4);
    printf("PASS sustained SOUTH D-pad: four consecutive native strides, four exact pin receipts, no duplication\n");
    return commits;
}

/* Independent natural plateau witness in Generation 54. The host stream
 * survey established exact rock-floor grade and adjacent cliff words.
 * This observer merely reads terrain and uses real native keys. */
static bool mtRampRing(int wx,int wy,unsigned *entry,unsigned *sem)
{
    int dx=wx-((int32_t)core->busRead32(core,symbol("sCenterX"))-24);
    int dy=wy-((int32_t)core->busRead32(core,symbol("sCenterY"))-24);
    if(dx<0||dx>=49||dy<0||dy>=49)return false;
    unsigned at=((dy+core->busRead8(core,symbol("sPY")))%49)*49+
                (dx+core->busRead8(core,symbol("sPX")))%49;
    unsigned e=core->busRead16(core,symbol("sEntries")+2*at);
    if(!(e&0x8000))return false;
    *entry=e&0x3fff;*sem=core->busRead16(core,symbol("sSemantics")+2*at);
    int lx=huntDelta(wx,(int32_t)core->busRead32(core,rivalryMapX));
    int ly=wy-(int32_t)core->busRead32(core,rivalryMapY);
    if(lx<0||lx>=35||ly<0||ly>=34)return false;
    return *entry==core->busRead16(core,core->busRead32(core,layerMap+8)+2*(ly*35+lx));
}
/* This route occupies plain rock floors of the same tier. The actual
 * signed four-height grade is independently observable from semantics. */
static bool mtRampEdge(int x,int y,int d,int *grade)
{
    unsigned a,b,s,t;
    if(!mtRampRing(x,y,&a,&s)||!mtRampRing(x+mtDx[d],y+mtDy[d],&b,&t))return false;
    if(((a|b)&0xc00)||((s|t)&3))return false;
    *grade=0;
    if(!((s^t)&0xff70))return true;
    if((a&1023)<431||(a&1023)>434||(b&1023)<431||(b&1023)>434
       ||(s&12)!=8||(t&12)!=8||((s^t)&0x70))return false;
    *grade=(int)(t>>10)-(int)(s>>10);
    return *grade>=-1&&*grade<=1;
}
/* Bounded pathfinding in actual ready loaded terrain. No actor or player
 * memory writes. Replan after each exact committed native stride. */
static int mtRampRoute(int gx,int gy)
{
    int px,py;mountTestWorld(&px,&py);
    int sx=(int16_t)core->busRead16(core,mountTestPlayer()+0x10);
    int sy=(int16_t)core->busRead16(core,mountTestPlayer()+0x12);
    int q[1190],seen[1190],first[1190],head=0,tail=0;
    for(int i=0;i<1190;i++)seen[i]=-1;
    int start=sy*35+sx,best=start,score=mountTestDistance(px,py,gx,gy);
    assert(sx>=0&&sx<35&&sy>=0&&sy<34);
    q[tail++]=start;seen[start]=0;first[start]=0;
    struct ActorView av=actors();
    while(head<tail){
        int at=q[head++],x=at%35,y=at/35;
        int wx=huntX(x),wy=huntY(y);
        int cost=mountTestDistance(wx,wy,gx,gy);
        if(cost<score){score=cost;best=at;}
        if(!cost)break;
        for(int d=1;d<=4;d++){
            int nx=x+mtDx[d],ny=y+mtDy[d],grade;
            if(nx<1||nx>=34||ny<1||ny>=33||seen[ny*35+nx]>=0||
               abs(nx-sx)>14||abs(ny-sy)>14||
               !mtRampEdge(wx,wy,d,&grade))continue;
            if(at==start){
                bool occupied=false;for(unsigned i=0;i<3;i++)
                    if((av.mask&(1u<<i))&&av.x[i]==nx&&av.y[i]==ny)occupied=true;
                if(occupied)continue;
            }
            int next=ny*35+nx;
            seen[next]=seen[at]+1;first[next]=at==start?d:first[at];
            q[tail++]=next;
        }
    }
    return first[best];
}
static void mtRampTo(uint32_t mount,uint32_t pin,unsigned resident,unsigned sid,int gx,int gy)
{
    for(unsigned n=0;n<60;n++){
        mountTestWaitSettled();
        int px,py;mountTestWorld(&px,&py);
        if(px==gx&&py==gy)return;
        int d=mtRampRoute(gx,gy);
        if(!d){frames(0,12);continue;}
        if(!mountTestRideStep(d,px,py))continue;
        mountTestRideReceipt(mount,pin,resident,sid,px+mtDx[d],py+mtDy[d]);
    }
    assert(!"Natural mounted ramp route was not reached");
}
/* Observe the actual movement action, signed grade and both sprite
 * displacements, including the intermediate hardware-visible lift. */
static void mtRampStride(uint32_t mount,uint32_t pin,unsigned resident,unsigned sid,
                         int d,int px,int py,int grade)
{
    assert(grade==1||grade==-1);
    int expectedGrade;
    assert(mtRampEdge(px,py,d,&expectedGrade)&&expectedGrade==grade);
    const int16_t rise[]={0,0,1,1,0,-1,-2,-3,-4,-4,-4,-3,-2,-1,-1,0,0};
    const int16_t fall[]={0,0,-1,-1,-1,0,0,1,2,3,3,2,1,0,-1,0,0};
    unsigned seen=0,active=0,lastTick=0,maxPixel=0;
    int min=0,max=0,x=px,y=py;
    bool began=false,visible=false;
    unsigned start=elapsedFrames;
    for(unsigned f=0;f<120;f++){
        frames(began?0:mtDirKey[d],1);
        // Observe the entire native field presentation transaction,
        // not a partial AnimateSprites/CameraUpdate/BuildOamBuffer state.
        // A long field update may span VBlanks. Natural CPU execution
        // reaches marker clear; no registers, keys or game data are written.
        if(mountTestBusy()){
            uint32_t frame=core->frameCounter(core);
            unsigned count=0;
            // Instruction density varies with the exact linked field path;
            // keep the stricter two-display-frame guard as well as a finite
            // CPU instruction ceiling. No movement or alignment assertions
            // are relaxed.
            while(mountTestBusy()&&count<500000){
                core->step(core);count++;
                assert(core->frameCounter(core)-frame<=2);
            }
            assert(!mountTestBusy()&&count<500000);
            elapsedFrames+=core->frameCounter(core)-frame;
            printf("Ramp observer waited %u native instructions/%u display frames for full field presentation\n",
                   count,core->frameCounter(core)-frame);
        }
        uint32_t p=mountTestPlayer();
        mountTestWorld(&x,&y);
        if(x!=px||y!=py)began=true;
        assert(core->busRead8(core,mount+17)&&core->busRead8(core,mount+16)==sid&&core->busRead8(core,pin)==resident);
        uint32_t carrier=spritesAddr+sid*0x44,rider=spritesAddr+0x44*core->busRead8(core,p+0x23);
        unsigned action=core->busRead8(core,p+0x1c);
        unsigned phase=core->busRead16(core,rider+0x32),pixels=core->busRead16(core,rider+0x38);
        int sg=(int16_t)core->busRead16(core,rider+0x3c);
        if(action==0xA5+d&&phase==1&&sg==grade&&pixels<16){
            int co=(int16_t)core->busRead16(core,carrier+0x26),ro=(int16_t)core->busRead16(core,rider+0x26);
            int off=(grade>0?rise:fall)[pixels];
            if(co!=off||ro!=off-12)
                fprintf(stderr,"Committed ramp presentation mismatch: action=%02x pixel=%u grade=%d carrier=%d rider=%d expected=%d\n",
                    action,pixels,sg,co,ro,off);
            assert(co==off&&ro==off-12);
            assert(core->busRead16(core,carrier+0x20)==core->busRead16(core,rider+0x20));
            assert(core->busRead16(core,carrier+0x22)==core->busRead16(core,rider+0x22));
            seen|=1u<<pixels;
            if(pixels>maxPixel)maxPixel=pixels;
            active++;
            if(grade>0){
                unsigned tick=core->busRead16(core,rider+0x36);
                assert(tick>=lastTick&&tick<=27);lastTick=tick;
            }
            if(co<min)min=co;if(co>max)max=co;
            if(!visible && ((grade>0&&co==-4)||(grade<0&&co==3))&&
               presentationOam(carrier,symbol("sOamTables_32x32"),core->busRead16(core,carrier),core->busRead16(core,carrier+2),core->busRead16(core,carrier+4))){
                visible=true;shot(grade>0?"build/atlas-emulator/transport-ramp-ascent.ppm":"build/atlas-emulator/transport-ramp-descent.ppm");
            }
        }
        if(began&&mountTestSettled())break;
    }
    frames(0,2);mountTestWaitSettled();
    assert(began&&huntDelta(x,px)==mtDx[d]&&y-py==mtDy[d]);
    assert(visible&&maxPixel==15&&seen==0xfffeu);
    assert(grade>0?(min==-4&&max==1&&lastTick==26):(min==-1&&max==3));
    uint32_t rider=spritesAddr+0x44*core->busRead8(core,mountTestPlayer()+0x23);
    assert(core->busRead16(core,rider+0x38)==16);
    if(grade>0)assert(core->busRead16(core,rider+0x36)==27);
    assert(!core->busRead16(core,rider+0x3c));
    mountTestRideReceipt(mount,pin,resident,sid,x,y);
    assert(!core->busRead16(core,spritesAddr+sid*0x44+0x26));
    printf("PASS native mounted %s (%d,%d)->(%d,%d) exact %d..%d rise/fall, %u active samples, pixel mask=%04x, elapsed=%u\n",
        grade>0?"ascent":"descent",px,py,x,y,min,max,active,seen,elapsedFrames-start);
}
static int transportRampFinish(uint32_t mount,uint32_t pin,unsigned resident,unsigned sid)
{
    const int rx=4591858,ry=3617476,cx=4591840,cy=3617476;
    mtRampTo(mount,pin,resident,sid,rx,ry);
    unsigned a,b,s,t;
    assert(mtRampRing(rx,ry,&a,&s)&&mtRampRing(rx-1,ry,&b,&t));
    assert(a==0x31b2&&b==0x31af&&s==0xb708&&t==0xb808);
    printf("Natural ramp receipt (%d,%d) %04x/%04x -> (%d,%d) %04x/%04x\n",rx,ry,a,s,rx-1,ry,b,t);
    mtRampStride(mount,pin,resident,sid,3,rx,ry,1);
    mtRampStride(mount,pin,resident,sid,4,rx-1,ry,-1);
    // Route to the independently sampled solid cliff, with native keys
    // only. The held direction cannot skip or dismount at the obstacle.
    mtRampTo(mount,pin,resident,sid,cx,cy);
    assert(mtRampRing(cx,cy,&a,&s)&&mtRampRing(cx-1,cy,&b,&t));
    assert(a==0x31b2&&b==0x359a&&s==0xc008&&t==0xc118);
    frames(32,48);frames(0,4);mountTestWaitSettled();
    mountTestRideReceipt(mount,pin,resident,sid,cx,cy);
    shot("build/atlas-emulator/transport-ramp-cliff-refusal.ppm");
    printf("PASS solid cliff refusal held for 48 frames at (%d,%d), unchanged mounted identity\n",cx,cy);
    // Return to the original ramp's lower flat landing, then release.
    mtRampTo(mount,pin,resident,sid,rx,ry);
    frames(1,2);frames(0,24);
    assert(!core->busRead8(core,mount+17)&&!core->busRead8(core,pin));
    struct LayerView v;struct ActorView av;
    assert(mountTestRead(&v,&av)&&mountTestTarget(&v)>=0&&layerFind(&v,sMountTestKey)==resident);
    uint32_t rider=spritesAddr+0x44*core->busRead8(core,mountTestPlayer()+0x23);
    assert(!core->busRead16(core,rider+0x26));
    shot("build/atlas-emulator/transport-ramp-release.ppm");
    int px,py;mountTestWorld(&px,&py);assert(px==rx&&py==ry);
    printf("PASS safe A release, same Stantler birth identity, native neutral rider offset\n");
    featureColdContinue(16);
    mountTestWorld(&px,&py);assert(px==rx&&py==ry);
    assert(!core->busRead8(core,mount+17)&&!core->busRead8(core,pin)&&!mtPoints());
    printf("PASS native save and cold Continue after mounted ramp and cliff route\n");
    return 0;
}

static void trInit(void);
static bool gvGeo(unsigned type);
/* Native ordinary dry-to-water expedition. Host forecast gives the
 * actual natural broad-bodied carrier birth and a real reachable bank;
 * no fixture, state write or artificial actor admission. */
static bool skWalk(int gx,int gy);
static void skWithdraw(void);
static bool shoreGroundEdge(int x,int y,int d,bool boarding)
{
    int nx=x+mtDx[d],ny=y+mtDy[d],grade;
    if(!mtRampEdge(x,y,d,&grade)||(boarding&&grade))return false;
    unsigned a,b,c,e;
    int dx=mtDy[d],dy=-mtDx[d];
    if(!mtRampRing(nx-dx,ny-dy,&a,&b)||!mtRampRing(nx+dx,ny+dy,&c,&e))return false;
    // Host-reviewed 14dm Ursaluna requires two tiles of lateral width
    // (the real loaded-grid approximation is one metre per tile).
    return (!(a&0xc00)&&!(b&3))||(!(c&0xc00)&&!(e&3));
}
static int shoreGroundRoute(int gx,int gy,bool mounted)
{
    int px,py;mountTestWorld(&px,&py);
    int sx=(int16_t)core->busRead16(core,mountTestPlayer()+0x10);
    int sy=(int16_t)core->busRead16(core,mountTestPlayer()+0x12);
    int q[1190],seen[1190],first[1190],head=0,tail=0;
    assert(sx>=0&&sx<35&&sy>=0&&sy<34);
    for(int i=0;i<1190;i++)seen[i]=-1;
    int start=sy*35+sx,best=start,score=mountTestDistance(px,py,gx,gy);
    q[tail++]=start;seen[start]=0;first[start]=0;
    struct ActorView av=actors();
    while(head<tail){
        int at=q[head++],x=at%35,y=at/35;
        int wx=huntX(x),wy=huntY(y);
        int cost=mountTestDistance(wx,wy,gx,gy);
        if(cost<score){score=cost;best=at;}
        if(!cost)break;
        for(int d=1;d<=4;d++){
            int nx=x+mtDx[d],ny=y+mtDy[d],n=ny*35+nx;
            if(nx<2||nx>=33||ny<2||ny>=32||seen[n]>=0||abs(nx-sx)>13||abs(ny-sy)>13)continue;
            if(mounted&&!shoreGroundEdge(wx,wy,d,false))continue;
            if(!mounted&&!mountTestDry(nx,ny))continue;
            if(at==start){
                bool occupied=false;
                for(unsigned i=0;i<3;i++)if((av.mask&(1u<<i))&&av.x[i]==nx&&av.y[i]==ny)occupied=true;
                if(occupied)continue;
            }
            seen[n]=seen[at]+1;first[n]=at==start?d:first[at];q[tail++]=n;
        }
    }
    return first[best];
}
static int shoreApproach(unsigned maxSteps,bool greeting)
{
    for(unsigned attempt=0;attempt<maxSteps;attempt++){
        mountTestWaitSettled();
        struct LayerView v;struct ActorView av;
        if(!mountTestRead(&v,&av)){frames(0,1);continue;}
        int slot=mountTestTarget(&v),px,py;mountTestWorld(&px,&py);
        if(slot<0){
            unsigned id=layerFind(&v,sMountTestKey);
            int tx=sMountTestKey.x,ty=sMountTestKey.y;
            if(id){
                uint32_t rr=layerRoam+24*(id-1);
                tx=(int32_t)core->busRead32(core,rr+8);ty=(int32_t)core->busRead32(core,rr+12);
            }
            if(attempt%20==0)printf("Ground shore awaits natural resident %u at %d,%d player=%d,%d count=%u mask=%u\n",id,tx,ty,px,py,v.count,v.mask);
            if(mountTestDistance(px,py,tx,ty)>5)skWalk(tx,ty-2);
            else {
                static const int ax[]={-4,0,4,0},ay[]={-2,-5,-2,3};
                unsigned phase=(attempt/12)%4;
                if(attempt%12<9)skWalk(tx+ax[phase],ty+ay[phase]);else frames(0,16);
            }
            continue;
        }
        int ax=huntX(av.x[slot]),ay=huntY(av.y[slot]);
        unsigned f=actorDirection(slot),fear=core->busRead8(core,mtBrain+28*slot+22);
        unsigned noise=core->busRead8(core,mtBrain+28*slot+20);
        int dir=mountTestFacing(ax,ay);
        if(attempt%16==0)printf("Ground shore approach %u P=%d,%d C=%d,%d fear=%u noise=%u face=%u direction=%d\n",attempt,px,py,ax,ay,fear,noise,f,dir);
        if(dir&&(!fear||greeting)&&(greeting||shoreGroundEdge(ax,ay,dir==1?2:dir==2?1:dir==3?4:3,true))){
            if((core->busRead8(core,mountTestPlayer()+0x18)&15)!=(unsigned)dir){
                frames(mtDirKey[dir],2);frames(0,4);continue;
            }
            uint32_t o=objectsAddr+36*core->busRead8(core,rosterAddr+28*slot+20);
            if((greeting||!noise)&&!(core->busRead8(core,o)&0x42)&&!(core->busRead8(core,o+1)&1)
               &&core->busRead16(core,o+0x10)==core->busRead16(core,o+0x14)
               &&core->busRead16(core,o+0x12)==core->busRead16(core,o+0x16)
               &&((core->busRead8(core,mtBrain+28*slot+27)>>1)&15)<=4)
                return slot;
            frames(0,1);continue;
        }
        if(fear&&mountTestDistance(px,py,ax,ay)<=4&&attempt%5!=4){frames(0,8);continue;}
        if(noise&&mountTestDistance(px,py,ax,ay)<=3&&attempt%5!=4){frames(0,8);continue;}
        unsigned best=~0u;int gx=0,gy=0;
        for(int d=1;d<=4;d++){
            int bx=ax-mtDx[d],by=ay-mtDy[d],xx=av.x[slot]-mtDx[d],yy=av.y[slot]-mtDy[d];
            if(!mountTestDry(xx,yy))continue;
            if(!greeting&&!shoreGroundEdge(ax,ay,d==1?2:d==2?1:d==3?4:3,true))continue;
            unsigned score=2*mountTestDistance(px,py,bx,by)+(d==(int)f?0:4);
            if(score<best){best=score;gx=bx;gy=by;}
        }
        if(best!=~0u)skWalk(gx,gy);else frames(0,12);
    }
    return -1;
}
static int transportGroundShoreTour(void)
{
    assert(core->busRead32(core,symbol("gAtlasWorldSeed"))==2928217779u);
    assert(!core->busRead8(core,symbol("sAtlasHabitatFixtureMode")));
    assert(core->busRead16(core,symbol("sAtlasGenerationVersion"))==54);
    sMountTestKey=(struct LayerKey){22751114,3175777,SPECIES_URSALUNA,0};
    layerRoam=symbol("sRoam");layerAttached=symbol("sAttached");layerBreath=symbol("sBreath");layerFault=symbol("sLayerFault");
    layerMap=symbol("gBackupMapLayout");layerUpdating=symbol("sWildlifeUpdating");layerCamera=symbol("sAtlasCameraUpdating");
    rivalryMapX=symbol("sMapX");rivalryMapY=symbol("sMapY");
    mtSave=symbol("gSaveBlock1Ptr");mtAvatar=symbol("gPlayerAvatar");mtBrain=symbol("sWild");
    uint32_t mount=symbol("sMount"),pin=symbol("sMountedResident"),geo=symbol("gAtlasGeoResult");
    trInit();for(unsigned i=0;i<13;i++)assert(gvGeo(11));
    assert(core->busRead32(core,geo)==22751103u&&core->busRead32(core,geo+4)==3175775u);
    int slot=shoreApproach(360,true);
    if(slot<0){fprintf(stderr,"Natural Ursaluna approach unobserved\n");return 3;}
    assert(!mtPoints()&&!core->busRead8(core,mount+17));frames(257,2);frames(0,15);
    assert(!mtPoints()&&!core->busRead8(core,mount+17)&&!core->busRead8(core,pin));
    shot("build/atlas-emulator/ground-shore-unearned.ppm");
    puts("PASS ordinary unearned broad carrier request refused");
    for(unsigned g=1;g<=3;g++){
        bool earned=false;
        for(unsigned attempt=0;attempt<8;attempt++){
            skWithdraw();mtWaitCooldown();
            slot=shoreApproach(360,true);if(slot<0)continue;
            assert(mtPoints()==g-1);
            frames(1,2);frames(0,12);
            printf("Ground shore greeting %u attempt %u trust=%u\n",g,attempt,mtPoints());
            if(mtPoints()==g){earned=true;break;}
        }
        if(!earned){fprintf(stderr,"Natural Ursaluna greeting %u unobserved\n",g);return 3;}
    }
    mtWaitCooldown();mtReady=true;
    bool boarded=false;
    for(unsigned n=0;n<6&&!boarded;n++){
        slot=shoreApproach(360,false);
        if(slot>=0){assert(mtPoints()==3);frames(257,2);frames(0,24);}
        boarded=!!core->busRead8(core,mount+17);
        if(!boarded){skWithdraw();mtWaitCooldown();}
    }
    if(!boarded){fprintf(stderr,"Native consenting broad carrier board unobserved\n");return 3;}
    unsigned sid=core->busRead8(core,mount+16),resident=core->busRead8(core,pin);
    int px,py;mountTestWaitSettled();mountTestWorld(&px,&py);mountTestRideReceipt(mount,pin,resident,sid,px,py);
    printf("PASS actual voluntary broad ground carriage at %d,%d resident=%u sprite=%u\n",px,py,resident,sid);
    shot("build/atlas-emulator/ground-shore-mounted.ppm");
    const int gx=22751114,gy=3175777;
    for(unsigned n=0;n<45;n++){
        mountTestWorld(&px,&py);if(px==gx&&py==gy)break;
        int d=shoreGroundRoute(gx,gy,true);
        if(!d){frames(0,8);continue;}
        if(mountTestRideStep(d,px,py))mountTestRideReceipt(mount,pin,resident,sid,px+mtDx[d],py+mtDy[d]);
    }
    mountTestWorld(&px,&py);assert(px==gx&&py==gy);
    unsigned e,s;assert(mtRampRing(px,py+1,&e,&s)&&(s&3));
    printf("Actual native dry shore boundary (%d,%d) entry=%04x semantics=%04x\n",px,py,e,s);
    shot("build/atlas-emulator/ground-shore-before.ppm");
    const char *proof=getenv("ATLAS_GROUND_BANK_PROOF");
    bool candidate=proof&&!strcmp(proof,"candidate");
    assert(!proof||candidate||!strcmp(proof,"baseline"));
    int min=0,max=0,lastPhase=0;unsigned samples=0,starts=0,visible=0;
    bool peak=false;
    uint32_t carrier=spritesAddr+sid*0x44,rider=spritesAddr+core->busRead8(core,mountTestPlayer()+0x23)*0x44;
    for(unsigned f=0;f<48;f++){
        frames(128,1);
        if(mountTestBusy()||!mountTestSettled())continue;
        int x,y;mountTestWorld(&x,&y);assert(x==gx&&y==gy);
        assert(core->busRead8(core,mount+17)&&core->busRead8(core,pin)==resident);
        assert(!core->busRead8(core,symbol("sSwimming"))&&!core->busRead16(core,layerBreath));
        int off=(int16_t)core->busRead16(core,carrier+0x26);
        int phase=(int16_t)core->busRead16(core,carrier+0x2e),latch=(int16_t)core->busRead16(core,carrier+0x30);
        assert((int16_t)core->busRead16(core,rider+0x26)==off-12);
        assert(phase>=-12&&phase<=0&&off>=-3&&off<=0);
        if(phase&&!lastPhase)starts++;
        if(phase&&lastPhase)assert(phase>=lastPhase);
        if(phase)assert(latch==1);
        if(!candidate)assert(!phase&&!latch&&!off);
        lastPhase=phase;
        if(off<min)min=off;if(off>max)max=off;samples++;
        bool drawn=presentationOam(carrier,symbol("sOamTables_32x32"),core->busRead16(core,carrier),core->busRead16(core,carrier+2),core->busRead16(core,carrier+4))
            && oamMatch(core->busRead16(core,rider),core->busRead16(core,rider+2),core->busRead16(core,rider+4));
        if(drawn){visible++;if(!peak&&(candidate?off==-3:f>=6)){
            peak=true;shot("build/atlas-emulator/ground-shore-peak.ppm");}}
        printf("Ground shore held %u phase=%d latch=%d offset=%d rendered=%u\n",f,phase,latch,off,drawn);
    }
    assert(samples>=20&&visible>=12&&peak);
    assert(!core->busRead16(core,carrier+0x2e));
    assert((int16_t)core->busRead16(core,carrier+0x30)==(candidate?1:0));
    if(candidate)assert(starts==1&&min==-3&&max==0);else assert(!starts&&!min&&!max);
    shot("build/atlas-emulator/ground-shore-after.ppm");
    frames(0,24);mountTestWaitSettled();mountTestRideReceipt(mount,pin,resident,sid,gx,gy);
    assert(!core->busRead16(core,carrier+0x30));
    printf("PASS held ground-water refusal: %u committed/%u rendered samples, offset %d..%d, starts=%u stable tile and identity\n",samples,visible,min,max,starts);
    // Release and retry deliberately, not a hidden timer or forced rescue.
    // Beginning at the same verified dry border, the reverse direction is
    // ordinary ground. Capture first committed movement to distinguish
    // actual cancellation from eventual expiration of the gesture.
    assert(shoreGroundEdge(gx,gy,2,true));
    int phase=0;
    for(unsigned f=0;f<16;f++){
        frames(128,1);phase=(int16_t)core->busRead16(core,carrier+0x2e);
        if(phase)break;
    }
    assert(candidate?phase!=0:phase==0);
    if(candidate)assert(core->busRead16(core,carrier+0x30)==1);
    bool retreated=false;
    for(unsigned f=0;f<32;f++){
        int before=(int16_t)core->busRead16(core,carrier+0x2e);
        frames(64,1);
        if(mountTestBusy()){
            uint32_t frame=core->frameCounter(core);unsigned count=0;
            while(mountTestBusy()&&count++<500000){
                core->step(core);assert(core->frameCounter(core)-frame<=2);
            }
            assert(!mountTestBusy());elapsedFrames+=core->frameCounter(core)-frame;
        }
        int x,y;mountTestWorld(&x,&y);if(x==gx&&y==gy)continue;
        assert(x==gx&&y==gy-1);
        assert(!core->busRead16(core,carrier+0x2e)&&!core->busRead16(core,carrier+0x30));
        assert((int16_t)core->busRead16(core,carrier+0x26)==0);
        assert(candidate?before!=0:before==0);
        printf("PASS first valid dry retreat before phase=%d, input frames=%u; no residual gesture\n",before,f+1);
        frames(0,2);mountTestWaitSettled();frames(0,4);mountTestRideReceipt(mount,pin,resident,sid,gx,gy-1);
        retreated=true;break;
    }
    assert(retreated&&mountTestRideStep(1,gx,gy-1));
    frames(0,4);mountTestWaitSettled();mountTestRideReceipt(mount,pin,resident,sid,gx,gy);
    // A genuine release during an active gesture must free only this
    // carrier and restore rider display immediately, with no forced move.
    phase=0;
    for(unsigned f=0;f<16;f++){
        frames(128,1);phase=(int16_t)core->busRead16(core,carrier+0x2e);if(phase)break;
    }
    assert(candidate?phase!=0:phase==0);
    frames(0,1);
    int releasePhase=(int16_t)core->busRead16(core,carrier+0x2e);
    if(candidate)assert(releasePhase!=0);
    frames(1,2);frames(0,24);mountTestWaitSettled();
    assert(!core->busRead8(core,mount+17)&&!core->busRead8(core,pin));
    assert((int16_t)core->busRead16(core,rider+0x26)==0);
    printf("PASS deliberate safe release following refusal, prior phase=%d\n",releasePhase);
    struct LayerView v;struct ActorView av;
    assert(mountTestRead(&v,&av)&&mountTestTarget(&v)>=0&&layerFind(&v,sMountTestKey)==resident);
    shot("build/atlas-emulator/ground-shore-released.ppm");
    mountTestWorld(&px,&py);assert(px==gx&&py==gy);
    assert(mountTestRideStep(1,px,py));mountTestWorld(&px,&py);assert(px==gx&&py==gy+1);
    assert(core->busRead8(core,symbol("sSwimming"))&&!core->busRead8(core,mount+17));
    assert(mountTestRideStep(1,px,py));mountTestWorld(&px,&py);assert(px==gx&&py==gy+2);
    shot("build/atlas-emulator/ground-shore-swimming.ppm");
    for(unsigned n=0;n<2;n++){
        assert(mountTestRideStep(2,px,py));mountTestWorld(&px,&py);
    }
    assert(px==gx&&py==gy&&!core->busRead8(core,symbol("sSwimming")));
    puts("PASS ordinary safe Ursaluna release, player alone enters actual river and returns to same dry bank");
    featureColdContinue(0);
    mountTestWorld(&px,&py);assert(px==gx&&py==gy&&!core->busRead8(core,mount+17)&&!core->busRead8(core,pin));
    puts("PASS ordinary ground-to-water expedition and cold Continue exact dry bank");
    return 0;
}
#include "emulator_hill_expedition.inc"
static int transportGroundTour(bool ramp)
{
    if(getenv("ATLAS_HILL_CHOICE"))return hillChoiceTour();
    if(getenv("ATLAS_GROUND_SHORE"))return transportGroundShoreTour();
    assert(core->busRead32(core,symbol("gAtlasWorldSeed"))==2928217779u);
    assert(core->busRead8(core,symbol("sAtlasHabitatFixtureMode"))==0);
    layerRoam=symbol("sRoam");layerAttached=symbol("sAttached");
    layerBreath=symbol("sBreath");layerFault=symbol("sLayerFault");
    layerMap=symbol("gBackupMapLayout");layerUpdating=symbol("sWildlifeUpdating");
    layerCamera=symbol("sAtlasCameraUpdating");
    rivalryMapX=symbol("sMapX");rivalryMapY=symbol("sMapY");
    mtSave=symbol("gSaveBlock1Ptr");mtAvatar=symbol("gPlayerAvatar");
    mtBrain=symbol("sWild");
    uint32_t mount=symbol("sMount"),pin=symbol("sMountedResident");
    uint32_t geo=symbol("gAtlasGeoResult");
    if(ramp){
        const unsigned landings[]={1669727,3339519,3756967,4174415,4591871};
        trInit();
        for(unsigned i=0;i<5;i++){
            assert(gvGeo(16));
            assert(core->busRead32(core,geo)==landings[i]&&core->busRead32(core,geo+4)==3617476);
            printf("Current natural plateau visit %u: %u,%u\n",i+1,landings[i],3617476);
        }
    }else{
        for(unsigned i=0;i<5;i++)foodGeo(16);
        assert(core->busRead32(core,geo)==4591863&&core->busRead32(core,geo+4)==3617476);
    }
    int slot=mountTestApproach(220,false);
    if(slot<0){fprintf(stderr,"Stantler approach unobserved\n");return 3;}
    printf("Natural Stantler adjacent after ordinary approach: slot=%d frame=%u\n",slot,elapsedFrames);
    assert(mtPoints()==0 && !core->busRead8(core,mount+17));
    unsigned generation=core->busRead32(core,rosterAddr+28*slot+16);
    frames(257,2);
    unsigned refusalVisible=0,refusalMood=0;
    for(unsigned f=0;f<60&&!refusalVisible;f++){
        frames(0,1);
        for(unsigned i=0;i<64;i++){
            uint32_t s=spritesAddr+0x44*i;
            if((core->busRead8(core,s+0x3e)&5)!=1 ||
               (core->busRead32(core,s+0x1c)&~1u)!=symbol("SpriteCB_AtlasEmote") ||
               core->busRead16(core,s+0x2e)!=(unsigned)slot ||
               core->busRead32(core,s+0x30)!=generation)continue;
            unsigned mood=core->busRead8(core,s+0x2a);
            if(mood!=2&&mood!=3&&mood!=5&&mood!=7&&mood!=8)continue;
            refusalMood=mood;
            refusalVisible=oamMatch(core->busRead16(core,s),core->busRead16(core,s+2),core->busRead16(core,s+4));
            if(refusalVisible)break;
        }
    }
    assert(mtTrustEntry() && !core->busRead8(core,mount+17) && !mtPoints());
    assert(refusalVisible);
    printf("PASS unearned ride refused with native emotion %u OAM: no trust gain or mount\n",refusalMood);
    shot("build/atlas-emulator/transport-refusal.ppm");
    for(unsigned g=1;g<=3;g++){
        bool earned=false;
        for(unsigned attempt=0;attempt<8;attempt++){
            mountTestWithdraw();mtWaitCooldown();
            slot=mountTestApproach(260,true);
            if(slot<0)continue;
            assert(mtPoints()==g-1);
            frames(1,2);frames(0,12);
            printf("Greeting %u attempt %u: points=%u\n",g,attempt,mtPoints());
            if(mtPoints()==g){earned=true;break;}
        }
        if(!earned){fprintf(stderr,"Natural greeting %u unobserved\n",g);return 3;}
    }
    mtWaitCooldown();assert(mtPoints()==3);mtReady=true;
    bool rode=false;
    unsigned mountedGeneration=0;
    int mountedSlot=-1;
    for(unsigned attempt=0;attempt<5;attempt++){
        slot=mountTestApproach(240,false);
        if(slot>=0){
            int x,y;mountTestWorld(&x,&y);
            mountedSlot=slot;
            mountedGeneration=core->busRead32(core,rosterAddr+28*slot+16);
            printf("MOUNT attempt %u at %d,%d fear=%u noise=%u\n",attempt,x,y,core->busRead8(core,mtBrain+28*slot+22),core->busRead8(core,mtBrain+28*slot+20));
            frames(257,2);frames(0,12);
        }
        if(core->busRead8(core,mount+17)){rode=true;break;}
        mountTestWithdraw();mtWaitCooldown();
    }
    if(!rode){fprintf(stderr,"Natural consenting mount unobserved\n");return 3;}
    assert(core->busRead8(core,pin));
    assert((core->busRead32(core,mount+4)&0x7ffffff)==sMountTestKey.x &&
           ((core->busRead32(core,mount+4)>>27)&3)==sMountTestKey.layer &&
           core->busRead32(core,mount+8)==sMountTestKey.y &&
           core->busRead16(core,mount+12)==SPECIES_STANTLER);
    unsigned mountedCount=core->busRead8(core,layerRoam+1201),copies=0;
    for(unsigned i=0;i<mountedCount;i++){
        uint32_t r=layerRoam+24*i;
        if(core->busRead32(core,r)==sMountTestKey.x&&core->busRead32(core,r+4)==sMountTestKey.y&&
           core->busRead16(core,r+16)==SPECIES_STANTLER){
            copies++;
            assert(i+1==core->busRead8(core,pin) && core->busRead8(core,r+22));
        }
    }
    assert(copies==1);
    struct ActorView live=actors();
    for(unsigned i=0;i<3;i++)if(live.mask&(1u<<i))
        assert((core->busRead32(core,rosterAddr+28*i+4)&0x7ffffff)!=sMountTestKey.x ||
            core->busRead32(core,rosterAddr+28*i+8)!=sMountTestKey.y ||
            core->busRead16(core,rosterAddr+28*i+12)!=SPECIES_STANTLER);
    unsigned sid=core->busRead8(core,mount+16);assert(sid<64);
    uint32_t sprite=spritesAddr+0x44*sid;
    assert((core->busRead32(core,sprite+0x1c)&~1u)==symbol("MountSpriteCallback"));
    assert((core->busRead8(core,sprite+0x3e)&5)==1);
    uint32_t rider=spritesAddr+0x44*core->busRead8(core,mountTestPlayer()+0x23);
    assert(core->busRead16(core,paletteTags+2*(core->busRead16(core,sprite+4)>>12))==(0x4000|SPECIES_STANTLER));
    assert(core->busRead16(core,sprite+0x20)==core->busRead16(core,rider+0x20));
    assert(core->busRead16(core,sprite+0x22)==core->busRead16(core,rider+0x22));
    assert((int16_t)core->busRead16(core,rider+0x26)==-12);
    assert(presentationOam(sprite,symbol("sOamTables_32x32"),core->busRead16(core,sprite),core->busRead16(core,sprite+2),core->busRead16(core,sprite+4)));
    printf("PASS natural mount after three deliberate greetings: carrier sprite=%u resident=%u\n",sid,core->busRead8(core,pin));
    shot("build/atlas-emulator/transport-mounted.ppm");
    int px,py;mountTestWaitSettled();mountTestWorld(&px,&py);
    if(ramp)return transportRampFinish(mount,pin,core->busRead8(core,pin),sid);
    // The observed natural approaches have different
    // boarding positions because native wildlife schedules can change.
    // All are in the independently qualified flat plateau component.
    // The immutable boarding origin must match the actual mounted start.
    assert(core->busRead32(core,mount+20)==(uint32_t)px&&core->busRead32(core,mount+24)==(uint32_t)py);
    // Free residents no longer freeze in front of a quiet trainer. A
    // consented Stantler may board one or two cells south of either
    // western staging lane. Walk back to that lane using real, separately
    // verified native strides; never overwrite the origin or the pin.
    if((px==4591857 || px==4591859) && py>3617475 && py<=3617477){
        unsigned id=core->busRead8(core,pin);
        int expectedX=px;
        while(py>3617475){
            int lastY=py;
            mountTestRideReceipt(mount,pin,id,sid,px,py);
            assert(mountTestRideStep(2,px,py));
            mountTestWorld(&px,&py);assert(px==expectedX && py==lastY-1);
            mountTestRideReceipt(mount,pin,id,sid,px,py);
        }
        puts("PASS natural south boarding joins the plateau route by verified mounted strides");
    }
    bool westernBoarding=px==4591857&&py==3617475;
    bool easternBoarding=px==4591863&&py==3617473;
    bool farEasternBoarding=px==4591865&&py==3617473;
    bool centralBoarding=px==4591859&&py==3617475;
    bool eastLowerBoarding=px==4591864&&py==3617474;
    assert(westernBoarding||easternBoarding||farEasternBoarding||centralBoarding||eastLowerBoarding||(px==4591860&&py==3617474));
    unsigned resident=core->busRead8(core,pin);
    mountTestRideReceipt(mount,pin,resident,sid,px,py);
    // Independent host terrain witness found this dry, constant-floor and
    // terrace routes across the actual X and Y chunk seams. All path cells
    // had normal passable terrain; no test teleport or map mutations.
    static const int oldBoardDirections[]={1,3,3,3,1,1,1,1,4,1,4,1};
    static const int westBoardDirections[]={4,4,4,3,3,3,1,1,1,1,4,1,4,1};
    static const int eastBoardDirections[]={1,3,3,3,1,3,3,3,1,1,1,1,4,1,4,1};
    // Gen34 natural schedule on the final terrain ROM reached the same
    // resident from two tiles farther east. Both added west tiles have
    // independently sampled dry rock floor/terrace semantics 0xC518.
    static const int farEastBoardDirections[]={3,3,1,3,3,3,1,3,3,3,1,1,1,1,4,1,4,1};
    // Full field-publication observation yields a fifth legitimate boarding
    // tile in the same historical component. Independent Gen34 ready stream
    // confirms x=4591857..4591860 at y=3617475 all entry31af/semanticc618.
    static const int centralBoardDirections[]={4,3,3,3,1,1,1,1,4,1,4,1};
    // Water transport changes native scheduling, so the same historical
    // Stantler consented one tile southeast of the earlier eastern start.
    // Independent Gen34 stream sampling confirmed all 16 flat steps.
    static const int eastLowerBoardDirections[]={3,3,3,3,1,3,3,3,1,1,1,1,4,1,4,1};
    const int *directions=westernBoarding?westBoardDirections:easternBoarding?eastBoardDirections:
                          farEasternBoarding?farEastBoardDirections:centralBoarding?centralBoardDirections:
                          eastLowerBoarding?eastLowerBoardDirections:oldBoardDirections;
    unsigned routeLen=westernBoarding?sizeof(westBoardDirections)/sizeof(*westBoardDirections):
                     easternBoarding?sizeof(eastBoardDirections)/sizeof(*eastBoardDirections):
                     farEasternBoarding?sizeof(farEastBoardDirections)/sizeof(*farEastBoardDirections):
                     centralBoarding?sizeof(centralBoardDirections)/sizeof(*centralBoardDirections):
                     eastLowerBoarding?sizeof(eastLowerBoardDirections)/sizeof(*eastLowerBoardDirections):sizeof(oldBoardDirections)/sizeof(*oldBoardDirections);
    s32 cx0,cy0;mountTestChunk(&cx0,&cy0);
    int moved=0,crossedX=0,crossedY=0;
    for(unsigned i=0;i<routeLen;i++){
        int d=directions[i],nx=px+mtDx[d],ny=py+mtDy[d];
        if(d==1 && px==4591857&&py==3617475 && i+3<routeLen &&
           directions[i+1]==1&&directions[i+2]==1&&directions[i+3]==1){
            assert(px==4591857&&py==3617475);
            unsigned commits=mountTestHoldSouth(mount,pin,resident,sid,px,py);
            if(commits!=4){fprintf(stderr,"Natural sustained south hold did not reach endpoint\n");return 3;}
            ny=py+4;i+=3;moved+=4;
        }else{
            if(!mountTestRideStep(d,px,py)){
                fprintf(stderr,"Long natural ride step %u blocked at (%d,%d), direction=%d active=%u\n",
                        i+1,px,py,d,core->busRead8(core,mount+17));
                return 3;
            }
            moved++;
        }
        px=nx;py=ny;
        mountTestRideReceipt(mount,pin,resident,sid,px,py);
        s32 cx,cy;mountTestChunk(&cx,&cy);
        assert(cx==px/20&&cy==py/20);
        if(cx!=cx0&&!crossedX){
            assert(cx==cx0+((westernBoarding||centralBoarding)?1:-1));
            crossedX=1;shot("build/atlas-emulator/transport-chunk-x.ppm");
        }
        if(cy!=cy0&&!crossedY){
            assert(cy==cy0+1);
            crossedY=1;shot("build/atlas-emulator/transport-chunk-south.ppm");
        }
        printf("Long ride step %u: world=(%d,%d) chunk=(%d,%d) home distance=%u pin=%u sprite=%u\n",
               i+1,px,py,cx,cy,mountTestDistance(px,py,sMountTestKey.x,sMountTestKey.y),resident,sid);
    }
    assert(moved==routeLen&&px==4591859&&py==3617481&&crossedX&&crossedY);
    assert(mountTestDistance(px,py,sMountTestKey.x,sMountTestKey.y)==12);
    int birthLocalX=huntDelta(sMountTestKey.x,(int32_t)core->busRead32(core,rivalryMapX));
    int birthLocalY=(int32_t)sMountTestKey.y-(int32_t)core->busRead32(core,rivalryMapY);
    assert(birthLocalX<0||birthLocalX>=35||birthLocalY<0||birthLocalY>=34);
    printf("PASS natural long ride beyond old radius5, actual chunk rebases on both axes, origin outside loaded map, one live identity with unchanged native sprite\n");
    shot("build/atlas-emulator/transport-movement.ppm");
    int nx,ny;
    frames(1,2);frames(0,24);
    assert(!core->busRead8(core,mount+17)&&!core->busRead8(core,pin));
    struct LayerView v;struct ActorView av;
    assert(mountTestRead(&v,&av) && mountTestTarget(&v)>=0);
    assert(v.generation[mountTestTarget(&v)] &&
           (mountTestTarget(&v)!=mountedSlot || v.generation[mountTestTarget(&v)]!=mountedGeneration));
    uint32_t anchor=mountTestAnchor(resident);
    assert(core->busRead8(core,anchor+9)==1);
    int ax=core->busRead32(core,anchor),ay=core->busRead32(core,anchor+4);
    assert(mountTestDistance(ax,ay,px,py)==1);
    assert(mountTestDistance(ax,ay,sMountTestKey.x,sMountTestKey.y)>6);
    assert(layerFind(&v,sMountTestKey)==resident);
    printf("PASS ordinary A dismount restores same immutable native Stantler; retained territory (%d,%d)\n",ax,ay);
    shot("build/atlas-emulator/transport-dismount.ppm");
    mountTestWorld(&px,&py);
    for(unsigned i=0;i<12;i++){
        mountTestWalk(4591860,3617481);
        mountTestWorld(&nx,&ny);
        if(nx!=px||ny!=py)break;
    }
    assert((nx!=px||ny!=py)&&!core->busRead8(core,mount+17));
    mapOpen(ATLAS_DISCOVERY_SURFACE);mapClose();
    featureColdContinue(16);
    assert(!core->busRead8(core,mount+17)&&!core->busRead8(core,pin));
    for(unsigned i=0;i<4;i++)assert(!core->busRead8(core,layerRoam+1212+12*i+9));
    assert(!mtPoints());
    printf("PASS map, save and cold Continue after natural long ride; session anchor/consent cleared\n");
    return 0;
}
