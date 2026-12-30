/* Real ordinary controller care opportunity. Resource/actor/native OBJ state
 * is read only; no placement, appetite, stock, fixture, or world writes. */
static bool cropFlower(int x,int y)
{
    unsigned e,s;if(!wfRead(x,y,&e,&s)||(e&0xc00)||(s&3))return false;unsigned id=e&1023;
    return (id>=ATLAS_WARM_FLOWER_FIRST&&id<ATLAS_WARM_FLOWER_FIRST+ATLAS_WARM_FLOWER_COUNT)
        ||(id>=ATLAS_NATURE_FLOWER_FIRST&&id<ATLAS_NATURE_FLOWER_FIRST+ATLAS_NATURE_FLOWER_COUNT);
}
static unsigned cropImage(unsigned bed)
{
    uint32_t callback=symbol("SpriteCB_AtlasCrop");
    for(unsigned i=0;i<64;i++){
        uint32_t p=spritesAddr+0x44*i;unsigned flags=core->busRead8(core,p+0x3e);
        if((flags&1)&&!(flags&4)&&(core->busRead32(core,p+0x1c)&~1u)==callback&&core->busRead16(core,p+0x2e)==bed)
            return core->busRead16(core,p+0x34);
    }return 0;
}
static bool cropFree(int x,int y)
{
    // Both actual native positions and detached resident positions are clear
    // of a potential natural tending action. The paired A receipt still
    // requires exactly the same source coordinates and countdown.
    int px,py,lx,ly;trPosition(&px,&py,&lx,&ly);struct ActorView a=actors();
    for(unsigned i=0;i<3;i++)if(a.mask&(1u<<i)){
        int wx=px+(int)a.x[i]-lx,wy=py+(int)a.y[i]-ly;
        if(abs(huntDelta(wx,x))+abs(wy-y)<=2)return false;
    }
    uint32_t roam=symbol("sRoam");unsigned n=core->busRead8(core,roam+1201);assert(n<=50);
    for(unsigned i=0;i<n;i++){
        uint32_t p=roam+24*i;if((core->busRead8(core,p+19)>>3)&3)continue;
        if(abs(huntDelta((int32_t)core->busRead32(core,p+8),x))+abs((int32_t)core->busRead32(core,p+12)-y)<=2)return false;
    }return true;
}
static bool cropSame(uint32_t bed,int x,int y)
{
    return (int32_t)core->busRead32(core,bed)==x&&(int32_t)core->busRead32(core,bed+4)==y;
}
static int cropLastX[16],cropLastY[16];static unsigned cropTried[16],cropEligibleSeen;
static int cropTry(const char *mode)
{
    static const unsigned facing[]={4,3,1,2};
    int px,py,lx,ly;trPosition(&px,&py,&lx,&ly);
    uint32_t stock=symbol("sOrchard");
    for(unsigned b=0;b<16;b++){
        uint32_t bed=stock+12*b;unsigned rem=core->busRead16(core,bed+8);
        if(rem<=330||rem>600||core->busRead8(core,bed+10)||cropImage(b)!=28)continue;
        int x=(int32_t)core->busRead32(core,bed),y=(int32_t)core->busRead32(core,bed+4);
        int xd=huntDelta(x,px),yd=y-py;
        if(abs(xd)>6||abs(yd)>3||!cropFlower(x,y))continue;
        if(cropTried[b]&&cropLastX[b]==x&&cropLastY[b]==y)continue;
        cropTried[b]=1;cropLastX[b]=x;cropLastY[b]=y;cropEligibleSeen++;
        printf("CROP visible sprout new opportunity bed=%u source=%d,%d rem=%u nearbyPresent=%d\n",b,x,y,rem,!cropFree(x,y));
        int goal=-1,best=99;unsigned e,s;
        for(unsigned d=0;d<4;d++){
            int gx=x-ttDx[d],gy=y-ttDy[d];int dist=abs(huntDelta(gx,px))+abs(gy-py);
            if(dist>3||dist>=best||!wfRead(gx,gy,&e,&s)||(e&0xc00)||(s&3))continue;
            goal=(int)d;best=dist;
        }
        if(goal<0)continue;
        int gx=x-ttDx[goal],gy=y-ttDy[goal];
        printf("CROP candidate natural bed=%u source=%d,%d rem=%u visibleSprout=28 distance=%d\n",b,x,y,rem,best);
        if(!trWalkTo(gx,gy,5))continue;
        trWait();trPosition(&px,&py,&lx,&ly);
        if(px!=gx||py!=gy||!cropSame(bed,x,y)||!cropFlower(x,y))continue;
        if((core->busRead8(core,trPlayer()+0x18)&15)!=facing[goal]){frames(ttKeys[goal],1);frames(0,1);trWait();}
        trPosition(&px,&py,&lx,&ly);
        if(px!=gx||py!=gy||(core->busRead8(core,trPlayer()+0x18)&15)!=facing[goal])continue;
        // Wait only if naturally harvested but slightly early; no injected
        // timer or artificially toggling the plant's state.
        for(unsigned f=0;f<260 && cropSame(bed,x,y)&&core->busRead16(core,bed+8)>300&&!core->busRead8(core,bed+10);f++){
            if(core->busRead16(core,bed+8)<=480&&cropFree(x,y))break;frames(0,1);
        }
        trWait();rem=core->busRead16(core,bed+8);
        if(rem<=300||rem>480||core->busRead8(core,bed+10)||cropImage(b)!=28||!cropSame(bed,x,y)||!cropFree(x,y)||!cropFlower(x,y)){printf("CROP approached but not eligible rem=%u tended=%u image=%u free=%d\n",rem,core->busRead8(core,bed+10),cropImage(b),cropFree(x,y));continue;}
        if(core->busRead8(core,symbol("sLockFieldControls"))||core->busRead8(core,symbol("sSwimming")))continue;
        if(getenv("ATLAS_CROP_NEGATIVE")){
            int other=-1;
            for(unsigned d=0;d<4;d++)if((int)d!=goal){
                int nx=gx+ttDx[d],ny=gy+ttDy[d];
                if(wfRead(nx,ny,&e,&s)&&!(e&0xc00)&&!(s&3)&&!cropFlower(nx,ny)&&cropFree(nx,ny)){other=(int)d;break;}
            }
            assert(other>=0);
            frames(ttKeys[other],1);frames(0,1);trWait();trPosition(&px,&py,&lx,&ly);
            assert(px==gx&&py==gy&&(core->busRead8(core,trPlayer()+0x18)&15)==facing[other]);
            unsigned r=core->busRead16(core,bed+8),f=elapsedFrames;
            frames(1,1);frames(0,1);trWait();unsigned changed=core->busRead16(core,bed+8);
            assert(cropSame(bed,x,y)&&!core->busRead8(core,bed+10)&&changed<=r&&r-changed<=elapsedFrames-f+2);
            printf("PASS ordinary A facing ready non-flower did not tend the neighboring crop %u->%u\n",r,changed);
            // This is a separate negative route. Do not force the player
            // back into the old facing/animation state for a positive result.
            return 1;
        }
        unsigned began=elapsedFrames;
        printf("CROP actual ready flower source=%d,%d player=%d,%d bed=%u remaining=%u sprout=%u no nearby resident face=%u frame=%u\n",x,y,px,py,b,rem,cropImage(b),facing[goal],began);
        shot("build/atlas-emulator/crop-before-a.ppm");
        frames(1,1);frames(0,1);trWait();
        unsigned elapsed=elapsedFrames-began,after=core->busRead16(core,bed+8),tended=core->busRead8(core,bed+10);
        if(!cropSame(bed,x,y)||!cropFree(x,y)||core->busRead8(core,symbol("sLockFieldControls")))return -1;
        printf("CROP A result mode=%s same=%u before=%u after=%u tended=%u frames=%u sprite=%u\n",mode,cropSame(bed,x,y),rem,after,tended,elapsed,cropImage(b));
        if(!strcmp(mode,"before")){
            assert(!tended && after<=rem && rem-after<=elapsed+2);
            shot("build/atlas-emulator/crop-after-a.ppm");puts("PASS baseline actual ordinary A does not tend growing visible crop");return 1;
        }
        assert(!strcmp(mode,"after"));assert(tended&&rem-after>=150&&rem-after<=150+elapsed+2);
        frames(0,2);assert(cropImage(b)==29);shot("build/atlas-emulator/crop-after-a.ppm");
        unsigned repeat=core->busRead16(core,bed+8),rf=elapsedFrames;
        frames(1,1);frames(0,1);frames(1,1);frames(0,1);trWait();
        assert(cropSame(bed,x,y)&&core->busRead8(core,bed+10));unsigned now=core->busRead16(core,bed+8);
        assert(now<=repeat&&repeat-now<=elapsedFrames-rf+2);
        printf("PASS repeated A refused additional acceleration %u->%u; bud OBJ=%u\n",repeat,now,cropImage(b));
        unsigned start=elapsedFrames;
        while(elapsedFrames-start<=now+12 && cropSame(bed,x,y)&&core->busRead16(core,bed+8))frames(0,1);
        assert(cropSame(bed,x,y)&&!core->busRead16(core,bed+8));
        // No invented fruit: the existing ready bed has a bonus due to
        // the one tending transaction. Wait until actual ripe OBJ frame.
        unsigned ripe=0;
        for(unsigned f=0;f<12&&!ripe;f++){if(cropImage(b)==30)ripe=1;else frames(0,1);}
        assert(ripe&&core->busRead8(core,bed+10));
        shot("build/atlas-emulator/crop-ripe.ppm");printf("PASS actual crop grew ripe bonus after player care, %u field frames, exact source retained\n",elapsedFrames-start);
        if(getenv("ATLAS_CROP_SAVE")){
            featureColdContinue(17);trWait();
            for(unsigned i=0;i<16;i++){
                uint32_t check=stock+12*i;
                if(cropSame(check,x,y))assert(!core->busRead8(core,check+10)&&!core->busRead8(core,check+11));
            }
            puts("PASS crop care remains session-only across exact native cold Continue");
        }
        return 1;
    }return 0;
}
