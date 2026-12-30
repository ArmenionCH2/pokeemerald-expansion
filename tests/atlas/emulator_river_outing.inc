// Read-only field experiment: gentle frontier and bank-seeking expedition.
// Decisions use the ordinary settled visible tile rectangle, not world
// coordinates beyond it, hidden actors, planned geography or a locator.
enum { RW=13,RH=7, RN=RW*RH, RC=RN/2, RV=30000 };
struct OutTile {int x,y;unsigned visits,seen;};
static struct OutTile outTiles[RV];static unsigned outCount;
static struct OutTile *outTile(int x,int y)
{
    if((unsigned)x>=40075000u){if(x<0)x+=40075000;else x-=40075000;}
    for(unsigned i=0;i<outCount;i++)if(outTiles[i].x==x&&outTiles[i].y==y)return &outTiles[i];
    assert(outCount<RV);outTiles[outCount]=(struct OutTile){.x=x,.y=y};return &outTiles[outCount++];
}
static struct LayerKey outWild[256];static unsigned outWildCount,outRiverCount;
static bool outFishShot;
static int bankX,bankY;static unsigned bankSpecies,bankOld,bankEvidence;
static const char *bankMode,*cropMode;
static int outDistance(int x,int y,int gx,int gy){return abs(x-gx)+abs(y-gy);}
static bool NativeBank(int x,int y)
{
    unsigned e,s;
    if(!wfRead(x,y,&e,&s)||(e&0xc00)||(s&3))return false;
    for(unsigned i=0;i<4;i++)if(wfRead(x+ttDx[i],y+ttDy[i],&e,&s)){
        unsigned role=(s>>4)&15;
        if(trWater(e) && ((s&3)==2?role==0||role==7||role==8:(s&3)==3))return true;
    }
    return false;
}
static unsigned outAppMin[256],outAppMax[256],outAppLast[256],outAppSamples[256],outAppDrops[256];
static unsigned outLastGeneration[256];
static void outObserve(int px,int py,int plx,int ply)
{
    if(core->busRead8(core,layerUpdating)||core->busRead8(core,layerCamera))return;
    struct LayerView v=observeLayers();struct ActorView a=actors();
    for(unsigned i=0;i<3;i++)if(v.mask&(1u<<i)){
        unsigned spr=spritesAddr+0x44*core->busRead8(core,rosterAddr+28*i+21);
        int dx=(int)a.x[i]-plx,dy=(int)a.y[i]-ply;
        if(abs(dx)>6 || abs(dy)>3 || (core->busRead8(core,spr+0x3e)&4))continue;
        struct LayerKey k=v.native[i];assert(!k.layer&&v.generation[i]);
        unsigned e=0,s=0;bool river=wfRead(px+dx,py+dy,&e,&s)&&wfWater(e,s);
        bool known=false;
        unsigned id=outWildCount;
        for(unsigned j=0;j<outWildCount;j++)if(layerEqual(k,outWild[j])){known=true;id=j;break;}
        if(!known){
            assert(outWildCount<256);outWild[outWildCount++]=k;
            if(river)outRiverCount++;
            printf("OUTING sight species=%u birth=%u,%d current=%d,%d relative=%d,%d river=%d frame=%u\n",
                k.species,k.x,(int)k.y,px+dx,py+dy,dx,dy,river,elapsedFrames);
        }
        if(bankMode && k.x==(unsigned)bankX && (int)k.y==bankY && NativeBank(bankX,bankY)){
            unsigned expected=!strcmp(bankMode,"after")?bankSpecies:bankOld;
            if(k.species==expected && !bankEvidence){
                printf("NATIVE targeted bank seed=%u mode=%s birth=(%d,%d) species=%u gen=%u native relative=%d,%d frame=%u\n",core->busRead32(core,symbol("gAtlasWorldSeed")),bankMode,bankX,bankY,k.species,v.generation[i],dx,dy,elapsedFrames);
                shot("build/atlas-emulator/freshwater-bank-proof.ppm");
                bankEvidence=1;
            }
        }
        if(river && core->busRead32(core,symbol("sWild")+28*i)==v.generation[i]){
            // Native Forager's reviewed eight-byte ARM ABI, first halfword appetite.
            unsigned hunger=core->busRead16(core,symbol("sForage")+8*i);
            assert(hunger<=1200);
            if(!outAppSamples[id] || hunger<outAppMin[id])outAppMin[id]=hunger;
            if(hunger>outAppMax[id])outAppMax[id]=hunger;
            if(outAppSamples[id] && outLastGeneration[id]==v.generation[i] && hunger<outAppLast[id])outAppDrops[id]++;
            outAppSamples[id]++;outLastGeneration[id]=v.generation[i];outAppLast[id]=hunger;
        }
        if(river&&!outFishShot){shot("build/atlas-emulator/ordinary-river-sighting.ppm");outFishShot=true;}
    }
}
static int outDirection(unsigned step)
{
    int px,py,lx,ly;trPosition(&px,&py,&lx,&ly);
    struct ActorView a=actors();struct OutTile *tiles[RN];
    unsigned entries[RN]={0},semantics[RN]={0};bool legal[RN]={0},river[RN]={0};
    for(int y=-3;y<=3;y++)for(int x=-6;x<=6;x++)
    {
        int n=(y+3)*RW+x+6;tiles[n]=outTile(px+x,py+y);
        unsigned e,s;
        if(!wfRead(px+x,py+y,&e,&s))continue;
        entries[n]=e;semantics[n]=s;
        legal[n]=(!(s&3)&&!(e&0xc00)) || (bankMode && wfWater(e,s));
        river[n]=wfWater(e,s);
        tiles[n]->seen=1;
    }
    tiles[RC]->visits++;
    int queue[RN],first[RN],dist[RN],head=0,tail=0,best=-1,score=-2147483647;
    for(int i=0;i<RN;i++)dist[i]=-1;
    queue[tail++]=RC;dist[RC]=0;
    while(head<tail){
        int n=queue[head++],x=n%RW,y=n/RW;
        for(unsigned ix=0;ix<4;ix++){
            unsigned d=(ix+step/32)%4;
            int nx=x+ttDx[d],ny=y+ttDy[d],k=ny*RW+nx;
            if(nx<0||nx>=RW||ny<0||ny>=RH||dist[k]>=0||!legal[k])continue;
            if((entries[n]>>12)&&(entries[k]>>12)&&(entries[n]>>12)!=(entries[k]>>12))continue;
            if(n==RC){
                bool occupied=false;
                for(unsigned i=0;i<3;i++)if((a.mask&(1u<<i))&&a.x[i]==lx+ttDx[d]&&a.y[i]==ly+ttDy[d])occupied=true;
                if(occupied)continue;
            }
            first[k]=n==RC?(int)d:first[n];dist[k]=dist[n]+1;queue[tail++]=k;
        }
        if(n==RC)continue;
        unsigned novelty=0,shore=0;
        for(int dy=-3;dy<=3;dy++)for(int dx=-6;dx<=6;dx++){
            if(!outTile(tiles[n]->x+dx,tiles[n]->y+dy)->seen)novelty++;
        }
        for(int i=0;i<RN;i++)if(river[i]&&abs(x-i%RW)<=2&&abs(y-i/RW)<=2)shore++;
        int value=5*(int)novelty-30*(int)tiles[n]->visits-dist[n]*2+(tiles[n]->visits||cropMode?0:shore?60:0);
        if(bankMode) {
            int delta=outDistance(px,py,bankX,bankY)-outDistance(tiles[n]->x,tiles[n]->y,bankX,bankY);
            if(delta>0)value+=80*delta;
            else value+=20*delta;
        }
        int direction=first[n],next=RC+ttDx[direction]+RW*ttDy[direction];
        value-=35*(int)tiles[next]->visits;
        if(value>score){score=value;best=n;}
    }
    return best<0?-1:first[best];
}

#include "emulator_crop_care.inc"
static int outRiverTour(void)
{
    layerRoam=symbol("sRoam");layerAttached=symbol("sAttached");layerBreath=symbol("sBreath");
    layerFault=symbol("sLayerFault");layerUpdating=symbol("sWildlifeUpdating");layerCamera=symbol("sAtlasCameraUpdating");
    cropMode=getenv("ATLAS_CROP_CARE");
    if(cropMode){
        assert(!strcmp(cropMode,"before")||!strcmp(cropMode,"after"));
        if(!getenv("ATLAS_CROP_UNASSISTED")){foodGeo(12);assert(core->busRead8(core,symbol("gAtlasGeoStatus"))==1);trWait();puts("CROP GEO-assisted forest entry; subsequent ordinary input only");}
    }
    ltWaitPopup();int startX,startY,lx,ly;trPosition(&startX,&startY,&lx,&ly);
    const unsigned seed=core->busRead32(core,symbol("gAtlasWorldSeed"));
    bankMode=getenv("ATLAS_BANK_PROOF");
    if(bankMode){
        assert(!strcmp(bankMode,"before")||!strcmp(bankMode,"after")||!strcmp(bankMode,"retained"));
        if(seed==2928217779u){assert(!strcmp(bankMode,"retained"));bankX=10838299;bankY=-5958348;bankOld=SPECIES_SOBBLE;}
        else if(seed==1736181888u){assert(!strcmp(bankMode,"retained"));bankX=29222361;bankY=-2553637;bankOld=SPECIES_AZURILL;}
        else if(seed==1704718496u){assert(strcmp(bankMode,"retained"));bankX=17099824;bankY=-2127919;bankSpecies=SPECIES_SLOWPOKE;bankOld=SPECIES_EXEGGCUTE;}
        else return 3;
        printf("DIRECTED ordinary route to predeclared host bank witness %d,%d\n",bankX,bankY);
    }
    printf("OUTING start=%d,%d seed=%u\n",startX,startY,seed);
    unsigned attempts=0,moves=0,blocked=0,riverFrames=0,bankSteps=0,sites=0,unknown=0;bool wasRiver=false;
    unsigned max=200;const char *steps=getenv("ATLAS_OUTING_STEPS");if(steps)max=atoi(steps);
    for(unsigned i=0;i<max;i++){
        trWait();int x,y;trPosition(&x,&y,&lx,&ly);assert((bankMode||!core->busRead8(core,symbol("sSwimming")))&&!core->busRead8(core,symbol("sAtlasHabitatFixtureMode")));
        outObserve(x,y,lx,ly);
        if(cropMode){int care=cropTry(cropMode);if(care)return care==1?0:3;trWait();trPosition(&x,&y,&lx,&ly);}
        if(bankMode && abs(x-bankX)<=5 && abs(y-bankY)<=3 && NativeBank(bankX,bankY)){
            for(unsigned f=0;f<650&&!bankEvidence;f+=13){frames(0,13);outObserve(x,y,lx,ly);}
        }
        if(bankMode&&bankEvidence){
            printf("PASS targeted ground-input bank route %s seed=%u after %u moves\n",bankMode,seed,moves);
            return 0;
        }
        unsigned cells=0;bool bank=false;
        for(int dy=-3;dy<=3;dy++)for(int dx=-6;dx<=6;dx++){
            unsigned e,s; if(!wfRead(x+dx,y+dy,&e,&s)){unknown++;continue;}
            if(wfWater(e,s)){cells++;if(abs(dx)+abs(dy)<=2)bank=true;}
        }
        if(cells){riverFrames++;if(bank)bankSteps++;if(!wasRiver){sites++;printf("OUTING river first screen entry at %d,%d after %u moves\n",x,y,moves);if(sites==1)shot("build/atlas-emulator/ordinary-river-bank.ppm");}}
        wasRiver=cells!=0;
        int d=outDirection(i);if(d<0){frames(0,45);blocked++;continue;}
        attempts++;
        int pos=localPosition(trSave);
        for(unsigned f=0;f<90&&localPosition(trSave)==pos;f++)frames(ttKeys[d],1);
        frames(0,1);trWait();
        int nx,ny;trPosition(&nx,&ny,&lx,&ly);
        if(nx==x+ttDx[d]&&ny==y+ttDy[d])moves++;else if(nx==x&&ny==y)blocked++;else {fprintf(stderr,"Unexpected route step\n");return 3;}
        if(i%40==39)printf("OUTING checkpoint dpad=%u moved=%u pos=%d,%d riverScreens=%u sightings=%u\n",i+1,moves,nx,ny,riverFrames,outWildCount);
    }
    unsigned distinct=0,seen=0;
    for(unsigned i=0;i<outCount;i++){if(outTiles[i].visits)distinct++;if(outTiles[i].seen)seen++;}
    printf("OUTING SUMMARY seed=%u steps=%u attempted=%u blocked=%u distinct=%u revealed=%u riverScreens=%u bankSteps=%u riverEntries=%u sightings=%u riverSightings=%u unknown=%u frame=%u\n",
        seed,moves,attempts,blocked,distinct,seen,riverFrames,bankSteps,sites,outWildCount,outRiverCount,unknown,elapsedFrames);
    for(unsigned i=0;i<outWildCount;i++)if(outAppSamples[i]){
        struct LayerKey k=outWild[i];
        printf("OUTING WATER APPETITE species=%u birth=%u,%d samples=%u min=%u max=%u hungerDrops=%u\n",
             k.species,k.x,(int)k.y,outAppSamples[i],outAppMin[i],outAppMax[i],outAppDrops[i]);
    }
    assert(moves+blocked==max);
    if(cropMode){printf("CROP natural route exhausted without valid care opportunity (%u visible candidate sprouts)\n",cropEligibleSeen);return 3;}
    if(bankMode && !bankEvidence){fprintf(stderr,"Directed bank route exhausted without native specimen\n");return 3;}
    return 0;
}
