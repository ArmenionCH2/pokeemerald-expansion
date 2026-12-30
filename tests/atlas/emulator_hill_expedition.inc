/* Audit two choices in the same native loaded hill, no state writes.
 * All paths selected from ordinary ready map entries and grade semantics. */
#define TRIP_HILL_SIDE 25
#define TRIP_HILL_N (TRIP_HILL_SIDE*TRIP_HILL_SIDE)
#define TRIP_HILL_CENTER (TRIP_HILL_N/2)
struct HillPlan {unsigned len,climbs,cost;int path[80];};
static unsigned hillEntry[TRIP_HILL_N],hillSem[TRIP_HILL_N];
static int hillRootX,hillRootY;
static unsigned hillLongTransactions,hillMaxBusyFrames,hillMaxBusyInstructions,hillBusyCount;
static int hillEdge(int i,int d,int *grade){
 int x=i%TRIP_HILL_SIDE,y=i/TRIP_HILL_SIDE,nx=x+mtDx[d],ny=y+mtDy[d];
 if(nx<0||nx>=TRIP_HILL_SIDE||ny<0||ny>=TRIP_HILL_SIDE)return -1;
 int j=ny*TRIP_HILL_SIDE+nx;unsigned a=hillEntry[i],b=hillEntry[j],s=hillSem[i],t=hillSem[j];
 if(((a|b)&0xC00)||((s|t)&3)||(a&1023)==175||(b&1023)==175)return -1;
 // Use only the independently recognized ordinary same-material floor
 // pairs for benchmark grade, rather than assume new notch/ice behavior.
 static const unsigned first[]={888,892,431,896};
 if((s^t)&12)return -1;
 unsigned f=first[(s>>2)&3];
 if((a&1023)<f||(a&1023)>=f+4||(b&1023)<f||(b&1023)>=f+4)return -1;
 *grade=climbGrade(a,b,s,t,mtDy[d]);return j;
}
static bool hillGraph(int x,int y){
 hillRootX=x;hillRootY=y;const int r=TRIP_HILL_SIDE/2;
 unsigned open=0,edges=0,grades=0;
 for(int i=0;i<TRIP_HILL_N;i++){
  int wx=x+i%TRIP_HILL_SIDE-r,wy=y+i/TRIP_HILL_SIDE-r;
  unsigned e,s;if(!mtRampRing(wx,wy,&e,&s)){e=0xC00;s=0;}
  hillEntry[i]=e;hillSem[i]=s;if(!(e&0xC00)&&!(s&3))open++;
 }
 for(int i=0;i<TRIP_HILL_N;i++)for(int d=1;d<=4;d++){
  int g;if(hillEdge(i,d,&g)>=0){edges++;grades+=!!g;}
 }
 printf("Hill window world=%d,%d open=%u qualifying edges=%u graded=%u\n",x,y,open,edges,grades);
 return grades>0;
}
static void hillRoutes(int *cost,int *parent,int *steps,int *climbs,bool weighted){
 bool done[TRIP_HILL_N]={0};
 for(int i=0;i<TRIP_HILL_N;i++)cost[i]=100000,parent[i]=-1,steps[i]=climbs[i]=0;
 int start=TRIP_HILL_CENTER;cost[start]=0;parent[start]=start;
 for(unsigned n=0;n<TRIP_HILL_N;n++){
  int p=-1;for(int i=0;i<TRIP_HILL_N;i++)if(!done[i]&&cost[i]<100000&&(p<0||cost[i]<cost[p]))p=i;
  if(p<0)break;done[p]=true;
  for(int d=1;d<=4;d++){
   int g,j=hillEdge(p,d,&g);if(j<0||done[j])continue;
   int k=cost[p]+(weighted?(g>0?27:g<0?16:8):1);
   // On equal-length routes prefer fewer grade steps, so the witness
   // cannot manufacture a needlessly steep shortest path.
   if(k<cost[j]||(k==cost[j]&&climbs[p]+!!g<climbs[j])){
    cost[j]=k;parent[j]=p;steps[j]=steps[p]+1;climbs[j]=climbs[p]+!!g;
   }
  }
 }
}
static struct HillPlan hillExtract(int target,int *parent,int *steps,int *climbs,int *cost){
 struct HillPlan p={.len=steps[target],.climbs=climbs[target],.cost=cost[target]};assert(p.len<80);
 unsigned n=p.len;int prev=target;
 while(prev!=TRIP_HILL_CENTER){int src=parent[prev],dir=0;assert(src>=0&&n);
  for(int d=1;d<=4;d++){int g;if(hillEdge(src,d,&g)==prev){dir=d;break;}}
  assert(dir);p.path[--n]=dir;prev=src;
 }
 assert(!n);return p;
}
static int hillTravelCost(int target,int *parent){
 int result=0;while(target!=TRIP_HILL_CENTER){int src=parent[target],grade=0,d;
  for(d=1;d<=4;d++)if(hillEdge(src,d,&grade)==target)break;
  assert(d<=4);result+=grade>0?27:grade<0?16:8;target=src;
 }return result;
}
static int hillChoose(struct HillPlan *shortest,struct HillPlan *fastest){
 int sc[TRIP_HILL_N],sp[TRIP_HILL_N],ss[TRIP_HILL_N],sg[TRIP_HILL_N];
 int fc[TRIP_HILL_N],fp[TRIP_HILL_N],fs[TRIP_HILL_N],fg[TRIP_HILL_N];
 hillRoutes(sc,sp,ss,sg,false);hillRoutes(fc,fp,fs,fg,true);
 int target=-1,score=-1;
 for(int i=0;i<TRIP_HILL_N;i++)if(ss[i]>=6&&ss[i]<=24&&fs[i]<=36&&fs[i]>=ss[i]+2&&sg[i]>=fg[i]+2){
  int gain=hillTravelCost(i,sp)-fc[i];
  if(gain>score){score=gain;target=i;}
 }
 if(target<0)return -1;
 *shortest=hillExtract(target,sp,ss,sg,sc);*fastest=hillExtract(target,fp,fs,fg,fc);
 printf("Natural hill route target %d,%d shortest %u incl %u grades estimated %u; flatter %u incl %u grades estimated %u; predicted gain=%d\n",hillRootX+target%TRIP_HILL_SIDE-TRIP_HILL_SIDE/2,hillRootY+target/TRIP_HILL_SIDE-TRIP_HILL_SIDE/2,shortest->len,shortest->climbs,hillTravelCost(target,sp),fastest->len,fastest->climbs,fastest->cost,score);
 for(unsigned r=0;r<2;r++){struct HillPlan *p=r?fastest:shortest;printf("HILL PATH %s",r?"flat":"short");for(unsigned s=0;s<p->len;s++)printf(" %d",p->path[s]);puts("");}
 return target;
}
struct HillSighting {uint32_t x,y;uint16_t species;};
static void hillSeen(struct HillSighting *list,unsigned *count){
 struct ActorView av=actors();
 for(unsigned i=0;i<3;i++)if(av.mask&(1u<<i)){
  uint32_t slot=rosterAddr+i*28,sprite=spritesAddr+0x44*core->busRead8(core,slot+21);
  if((core->busRead8(core,sprite+0x3e)&5)!=1)continue;
  unsigned a0=core->busRead16(core,sprite),a1=core->busRead16(core,sprite+2),a2=core->busRead16(core,sprite+4);
  int x=a1&511,y=a0&255;if(x>=480)x-=512;if(y>=224)y-=256;
  if(x<-31||x>=240||y<-31||y>=160||!presentationOam(sprite,symbol("sOamTables_32x32"),a0,a1,a2))continue;
  struct HillSighting seen={core->busRead32(core,slot+4),core->busRead32(core,slot+8),core->busRead16(core,slot+12)};
  bool found=false;for(unsigned j=0;j<*count;j++)if(list[j].x==seen.x&&list[j].y==seen.y&&list[j].species==seen.species)found=true;
  if(!found){assert(*count<64);list[(*count)++]=seen;}
 }
}
static unsigned hillWalk(struct HillPlan *plan,bool reverse,bool run,unsigned *grades,unsigned *actionFrames){
 unsigned start=elapsedFrames;*grades=0;*actionFrames=0;
 struct HillSighting seenList[64];unsigned sightings=0;
 // Count only settled, actual on-screen OAM matches. No claim about all
 // animals visible during intermediate frames or a player's recognition.
 if(!reverse)hillSeen(seenList,&sightings);
 for(unsigned n=0;n<plan->len;n++){
  int d=plan->path[reverse?plan->len-1-n:n];if(reverse)d=d==1?2:d==2?1:d==3?4:3;
  int x,y;mountTestWaitSettled();mountTestWorld(&x,&y);
  int lx=x-hillRootX+TRIP_HILL_SIDE/2,ly=y-hillRootY+TRIP_HILL_SIDE/2;
  int g;assert(lx>=0&&lx<TRIP_HILL_SIDE&&ly>=0&&ly<TRIP_HILL_SIDE&&hillEdge(ly*TRIP_HILL_SIDE+lx,d,&g)>=0);
  unsigned f,startStep=elapsedFrames;bool moved=false,seen=false;int min=0,max=0;unsigned action=0;
  for(f=0;f<150;f++){
   frames(moved?0:(mtDirKey[d]|(run?2:0)),1);
   if(mountTestBusy()){
    uint32_t old=core->frameCounter(core);unsigned count=0,wm=core->busRead8(core,layerUpdating),cm=core->busRead8(core,layerCamera);
    // Keep a bounded observation, and explicitly report when the previous
    // strict two-display-frame performance qualification is exceeded.
    // This is not an exemption from the preexisting observer contract.
    bool profile=getenv("ATLAS_HILL_PROFILE")&&reverse&&x==25046859&&y==-212832&&d==1;
    FILE *samples=profile?fopen("build/atlas-emulator/hill-edge-pc.tsv","a"):NULL;
    if(profile)assert(samples);
    unsigned cacheHit=core->busRead32(core,symbol("gAtlasCacheHits")),cacheMiss=core->busRead32(core,symbol("gAtlasCacheMisses")),cacheWait=core->busRead32(core,symbol("gAtlasStreamWaits"));
    while(mountTestBusy()&&count++<2000000&&core->frameCounter(core)-old<8){
     if(samples&&!(count&255)){
      uint32_t pc,lr;assert(core->readRegister(core,"pc",&pc)&&core->readRegister(core,"lr",&lr));
      fprintf(samples,"%u\t%u\t%08x\t%08x\t%u\t%u\n",plan->len,count,pc,lr,core->busRead8(core,layerUpdating),core->busRead8(core,layerCamera));
     }
     core->step(core);
    }
    if(samples){fclose(samples);printf("HILL PROFILE edge routeLen=%u instructions=%u displays=%u cache delta hits=%u misses=%u waits=%u\n",plan->len,count,core->frameCounter(core)-old,core->busRead32(core,symbol("gAtlasCacheHits"))-cacheHit,core->busRead32(core,symbol("gAtlasCacheMisses"))-cacheMiss,core->busRead32(core,symbol("gAtlasStreamWaits"))-cacheWait);}
    unsigned span=core->frameCounter(core)-old;hillBusyCount++;
    if(span>hillMaxBusyFrames)hillMaxBusyFrames=span;if(count>hillMaxBusyInstructions)hillMaxBusyInstructions=count;
    if(span>2){hillLongTransactions++;printf("HILL LATENCY ANOMALY step=%u start=%d,%d dir=%d markers=%u/%u instructions=%u displays=%u end=%u/%u\n",n,x,y,d,wm,cm,count,span,core->busRead8(core,layerUpdating),core->busRead8(core,layerCamera));}
    assert(!mountTestBusy()&&span<8&&count<2000000);elapsedFrames+=span;
   }
   int a,b;mountTestWorld(&a,&b);if(a!=x||b!=y){assert(a==x+mtDx[d]&&b==y+mtDy[d]);moved=true;}
   uint32_t p=mountTestPlayer(),r=spritesAddr+0x44*core->busRead8(core,p+0x23);unsigned act=core->busRead8(core,p+0x1c);
   if(moved&&!mountTestSettled()){
    (*actionFrames)++;action=act;
    int off=(int16_t)core->busRead16(core,r+0x26);if(off<min)min=off;if(off>max)max=off;
    if(act==0xA5+d&&core->busRead16(core,r+0x32)==1&&core->busRead16(core,r+0x38)<16){
     int sg=(int16_t)core->busRead16(core,r+0x3c);
     if(sg!=g)fprintf(stderr,"Grade discrepancy start=%d,%d d=%d predicted=%d actual=%d phase=%u pixels=%u off=%d\n",x,y,d,g,sg,core->busRead16(core,r+0x32),core->busRead16(core,r+0x38),off);
     seen=true;assert(sg==g);
     if(!reverse&&(off==-4||off==3)&&!*grades){shot("build/atlas-emulator/hill-first-graded.ppm");}
    }
   }
   if(moved&&mountTestSettled())break;
  }
  if(!moved||!mountTestSettled()){fprintf(stderr,"ordinary route step did not settle at %d,%d direction %d after %u; predicted grade=%d\n",x,y,d,f,g);return 0;}
  assert(!core->busRead8(core,symbol("sSwimming"))&&!core->busRead8(core,symbol("sMount")+17));
  printf("HILL STEP %u direction=%d grade=%d native=%d action=%02x offsets=%d..%d frames=%u start=%d,%d\n",n,d,g,seen,action,min,max,elapsedFrames-startStep,x,y);
  assert(seen==!!g);*grades+=seen;
  // The native committed post-stride receipt already owns the position;
  // one neutral input confirms the next stride is a separate request.
  frames(0,1);
  if(!reverse&&!mountTestBusy()&&mountTestSettled())hillSeen(seenList,&sightings);
 }
 if(!reverse){printf("HILL SIGHTINGS routeLen=%u distinct native individuals=%u species IDs",plan->len,sightings);for(unsigned i=0;i<sightings;i++)printf(" %u",seenList[i].species);puts("");}
 return elapsedFrames-start;
}
static int hillChoiceTour(void){
 assert(core->busRead16(core,symbol("sAtlasGenerationVersion"))==54&&!core->busRead8(core,symbol("sAtlasHabitatFixtureMode")));
 assert(core->busRead32(core,symbol("gAtlasWorldSeed"))==2928217779u);
 layerUpdating=symbol("sWildlifeUpdating");layerCamera=symbol("sAtlasCameraUpdating");layerMap=symbol("gBackupMapLayout");rivalryMapX=symbol("sMapX");rivalryMapY=symbol("sMapY");mtSave=symbol("gSaveBlock1Ptr");mtAvatar=symbol("gPlayerAvatar");trInit();
 struct HillPlan shortPath,flatPath;int target=-1;
 unsigned types[]={43,44,7,47,16};
 for(unsigned t=0;t<5&&target<0;t++)for(unsigned v=0;v<4&&target<0;v++){
  if(!gvGeo(types[t]))continue;mountTestWaitSettled();int x,y;mountTestWorld(&x,&y);
  printf("HILL GEO type=%u visit=%u world=%d,%d\n",types[t],v+1,x,y);
  if(hillGraph(x,y))target=hillChoose(&shortPath,&flatPath);
 }
 if(target<0){puts("No usable natural hill comparison in bounded GEO windows");return 3;}
 shot("build/atlas-emulator/hill-start.ppm");
 FILE *map=fopen("build/atlas-emulator/hill-map.tsv","w");assert(map);fprintf(map,"%d\t%d\t%d\n",hillRootX,hillRootY,target);for(int i=0;i<TRIP_HILL_N;i++)fprintf(map,"%d\t%u\t%u\n",i,hillEntry[i],hillSem[i]);fclose(map);
 if(getenv("ATLAS_HILL_SURVEY"))return 0;
 assert(hillRootX==25046859&&hillRootY==-212831&&shortPath.len==18&&shortPath.climbs==2&&flatPath.len==20&&!flatPath.climbs);
 unsigned g,af;int x,y;unsigned a=hillWalk(&shortPath,false,true,&g,&af);assert(a&&g==shortPath.climbs);mountTestWorld(&x,&y);
 int gx=hillRootX+target%TRIP_HILL_SIDE-TRIP_HILL_SIDE/2,gy=hillRootY+target/TRIP_HILL_SIDE-TRIP_HILL_SIDE/2;
 assert(x==gx&&y==gy);shot("build/atlas-emulator/hill-short-arrival.ppm");printf("PASS shortest natural grade route %u cells, %u grades, %u display, %u moving samples\n",shortPath.len,g,a,af);
 assert(hillWalk(&shortPath,true,false,&g,&af));mountTestWorld(&x,&y);assert(x==hillRootX&&y==hillRootY);
 unsigned b=hillWalk(&flatPath,false,true,&g,&af);assert(b&&g==flatPath.climbs);mountTestWorld(&x,&y);assert(x==gx&&y==gy);shot("build/atlas-emulator/hill-flat-arrival.ppm");
 printf("PASS flatter natural detour %u cells, %u grades, %u display, %u moving samples; same endpoint\n",flatPath.len,g,b,af);
 assert(hillWalk(&flatPath,true,false,&g,&af));mountTestWorld(&x,&y);assert(x==hillRootX&&y==hillRootY);
 printf("HILL NATIVE TRANSACTIONS count=%u max-display=%u max-instructions=%u over-2-display=%u\n",hillBusyCount,hillMaxBusyFrames,hillMaxBusyInstructions,hillLongTransactions);
 // Baseline mode is a deliberate counterexample replay, never a relaxed
 // acceptance gate. Normal route qualification must pass the original
 // strict two-display-frame committed presentation bound.
 if(getenv("ATLAS_HILL_BASELINE")){
    assert(hillLongTransactions==2&&hillMaxBusyFrames>=3);
    puts("OBSERVED known parent latency failures (baseline diagnostic only)");
 }else{
    assert(!hillLongTransactions&&hillMaxBusyFrames<=2);
    puts("PASS all interrupted hill transactions within two display frames");
 }
 featureColdContinue(0);mountTestWorld(&x,&y);assert(x==hillRootX&&y==hillRootY);puts("PASS actual reversible hill choices and cold Continue");return 0;
}
