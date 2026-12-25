/* Actual generation-47 deep ocean witness. Only native GEO choices, ordinary
 * D-pad/A input, field save/Continue and read-only observations of the linked
 * ROM and native structures. No actor placement or memory fixture. */

#include "../../include/atlas_geo.h"

static unsigned dpScenes,dpStrides,dpContacts,dpDistinctNodes;
static unsigned dpAbyssWords,dpWallWords,dpMidWords,dpDarkFaceWords,dpSedimentWords,dpNativeArtTests;
static int dpX[2],dpY[2];
static unsigned dpNode[2];

static void dpShot(unsigned visit,const char *label)
{
    char path[144];
    snprintf(path,sizeof(path),"build/atlas-emulator/g47-deep-ocean-%u-%s.ppm",visit,label);
    shot(path);
}
static bool dpWater(int x,int y)
{
    unsigned e,s;
    return trRing(x,y,&e,&s) && (s&3)==ATLAS_SEA && sbWet(x,y) &&
        sbDistance(x,y)==5 && sbFloor(x,y)+32<ATLAS_PLAN_SEA;
}
static bool dpOpen(int x,int y){return dpWater(x,y)&&!sbSolid(x,y);}

/* Exercise a genuine passable native stride, not simply an animation while
 * standing at a blocked ridge. Return exactly to the original point. */
static bool dpStride(unsigned visit)
{
    int x,y,lx,ly;trPosition(&x,&y,&lx,&ly);
    assert(dpOpen(x,y)&&core->busRead16(core,layerBreath));
    for(unsigned d=0;d<4;d++){
        int nx=x+ttDx[d],ny=y+ttDy[d];
        if(!dpOpen(nx,ny))continue;
        if(!sbNativeStep(d,nx,ny,true))continue;
        assert(core->busRead16(core,layerBreath));
        dpStrides++;dpShot(visit,"03-open-swim");
        assert(sbNativeStep(d^1,x,y,true)&&core->busRead16(core,layerBreath));
        dpStrides++;
        printf("PASS deep genuine D-pad stride (%d,%d)->(%d,%d) and exact return\n",x,y,nx,ny);
        return true;
    }
    return false;
}
/* Read actual linked native art and verify each rendered word using
 * physical cardinal support, not the production glyph helper. Dark
 * directional shoulder art is passable; only bright palette11 cliff
 * roles are obstacles. The second-ring trim cannot appear without
 * a real obstacle exactly two cells away through wet open ground. */
static unsigned dpIncoming(unsigned wall,unsigned q)
{
    unsigned vertical=(q&2)?2:0,horizontal=(q&1)?1:3;
    return (!!(wall&(1u<<vertical)))|((!!(wall&(1u<<horizontal)))<<1);
}
static unsigned dpFace(unsigned contact,unsigned q)
{
    assert(contact>=1&&contact<=3);
    return (contact==1?8:contact==2?12:16)+q;
}
static void dpExpected(int x,int y,struct AtlasBedCell cell,uint32_t table,unsigned words[8])
{
    if(AtlasBed_Solid(cell)){upExpected46(x,y,table,words);return;}
    static const int dx[]={0,1,0,-1},dy[]={-1,0,1,0};
    unsigned walls=0,far=0;
    if(cell.relief==1)for(unsigned i=0;i<4;i++)if(sbSolid(x+dx[i],y+dy[i]))walls|=1u<<i;
    if(!walls)for(unsigned i=0;i<4;i++){
        int sx=x+dx[i],sy=y+dy[i],tx=sx+dx[i],ty=sy+dy[i];
        if(sbWet(sx,sy)&&!sbSolid(sx,sy)&&sbWet(tx,ty)&&sbSolid(tx,ty))far|=1u<<i;
    }
    for(unsigned q=0;q<4;q++){
        unsigned incoming=dpIncoming(walls,q),opposite=dpIncoming(walls,q^3);
        unsigned base=4,palette=9;
        if(incoming){
            base=dpFace(incoming,q^((incoming&1)?2:0)^((incoming&2)?1:0));palette=10;
        }else if(opposite)base=dpFace(opposite,q);
        else if(dpIncoming(far,q))base=2+(q==1||q==2);
        words[q]=(core->busRead16(core,table+2*base)&1023)|(palette<<12);
        words[q+4]=0;
    }
}
static void dpArt(int x,int y,int lx,int ly)
{
    uint32_t table=symbol("gAtlasBedWords46"),art=symbol("gAtlasBedTiles46");
    unsigned first=core->busRead16(core,table)&1023;
    unsigned abyss=0,solidWords=0,mid=0,darkFace=0,sediment=0,overlay=0;
    for(unsigned i=0;i<36;i++)for(unsigned byte=0;byte<32;byte++)
        assert(core->busRead8(core,0x06000000+32*(first+i)+byte)==core->busRead8(core,art+32*i+byte));
    for(int dy=-4;dy<=4;dy++)for(int dx=-6;dx<=6;dx++){
        struct AtlasBedCell cell=sbClass(x+dx,y+dy);bool solid=AtlasBed_Solid(cell);
        unsigned b[4],m[4],t[4],expected[8];
        hyLayers(lx+dx,ly+dy,3,b);hyLayers(lx+dx,ly+dy,2,m);hyLayers(lx+dx,ly+dy,1,t);
        dpExpected(x+dx,y+dy,cell,table,expected);
        for(unsigned q=0;q<4;q++){
            if(b[q]!=expected[q]||m[q]!=expected[q+4])
                fprintf(stderr,"Deep actual render mismatch world=%d,%d q=%u role=%u relief=%u lower=%04x expected=%04x upper=%04x expected=%04x\n",x+dx,y+dy,q,cell.feature,cell.relief,b[q],expected[q],m[q],expected[q+4]);
            assert(!t[q]&&b[q]==expected[q]&&m[q]==expected[q+4]);
            unsigned id=b[q]&1023;assert(id>=first&&id<first+36);
            unsigned role=id-first,palette=b[q]>>12;
            bool face=role>=8&&role<20,wallArt=face||(role>=32&&role<36);
            if(solid){assert(wallArt&&palette==11);solidWords++;}
            else{
                assert(!m[q]);
                if(palette==10){assert(face&&cell.relief==1);mid++;}
                else {
                    assert(palette==9);
                    if(face){assert(cell.relief==1);darkFace++;}
                    else if(role==2||role==3)sediment++;
                    else{assert(role==4);abyss++;}
                }
            }
            if(m[q]){assert(solid&&(m[q]&1023)>=first+20&&(m[q]&1023)<first+24);overlay++;}
        }
    }
    assert(abyss&&solidWords&&mid&&darkFace&&sediment);
    assert(abyss+solidWords+mid+darkFace+sediment==117*4);
    dpAbyssWords+=abyss;dpWallWords+=solidWords;dpMidWords+=mid;dpDarkFaceWords+=darkFace;dpSedimentWords+=sediment;
    printf("PASS Gen47 all 36 linked native VRAM glyphs + 468 exact BG3 words / BG2 overlay: real bright wall=%u, passable mid face=%u, passable dark face=%u, dark sediment=%u, abyss=%u, boulder overlay=%u\n",solidWords,mid,darkFace,sediment,abyss,overlay);
    dpNativeArtTests++;
}
/* A native bubble schedule has offscreen spawn coordinates too. Wait
 * only for an actual visible OAM witness if none has been seen; all
 * scenes still require settled bubble weather and no rain/snow. */
static void dpVisibleBubble(void)
{
    if(upVisibleBubbleTests)return;
    unsigned bubble=symbol("UpdateBubbleSprite")&~1u;
    for(unsigned f=0;f<120&&core->busRead16(core,layerBreath)>250;f++){
        for(unsigned i=0;i<64;i++){
            uint32_t spr=spritesAddr+i*0x44;
            unsigned flags=core->busRead8(core,spr+0x3e);
            if(!(flags&1)||(flags&4)||(core->busRead32(core,spr+0x1c)&~1u)!=bubble)continue;
            unsigned a0=core->busRead16(core,spr),a1=core->busRead16(core,spr+2),a2=core->busRead16(core,spr+4);
            if((a0&255)<160&&(a1&511)<240&&oamMatch(a0,a1,a2)){
                upVisibleBubbleTests++;
                printf("PASS actual native bubble visibly present in deep hardware OAM after %u active frames\n",f);
                return;
            }
        }
        sbFrames(0,1);
    }
}
static void dpScene(unsigned visit,const char *shotName)
{
    trWait();upWeather(true);dpVisibleBubble();checkBedWithFrames(1,sbFrames);sbPalette(true);upReadableAvatar();
    int x,y,lx,ly;trPosition(&x,&y,&lx,&ly);
    assert(dpOpen(x,y));
    unsigned open=0,solid=0,apron=0,roles[6]={0};
    unsigned char cells[117]={0};
    unsigned minFloor=255,maxFloor=0;
    uint32_t map=core->busRead32(core,trMap+8);
    // All 117 fully visible native cells must be actual macro-deep sea,
    // not normal coast bank depth or a camera-only abyss art override.
    for(int dy=-4;dy<=4;dy++)for(int dx=-6;dx<=6;dx++){
        unsigned e,s;int wx=x+dx,wy=y+dy;
        assert(trRing(wx,wy,&e,&s)&&dpWater(wx,wy));
        assert(e==core->busRead16(core,map+2*((ly+dy)*35+lx+dx)));
        struct AtlasBedCell b=sbClass(wx,wy);
        assert(b.feature<6&&!sbPlant(b));roles[b.feature]++;
        unsigned floor=sbFloor(wx,wy);if(floor<minFloor)minFloor=floor;if(floor>maxFloor)maxFloor=floor;
        if(AtlasBed_Solid(b)){solid++;assert(b.feature==ATLAS_BED_ROCK);cells[(dy+4)*13+dx+6]=2;}
        else {open++;apron+=b.relief==1;}
    }
    assert(open+solid==117&&open&&solid&&upComponent(cells,2)>=2);
    printf("NATIVE deep g%u visit=%u coordinate=(%d,%d) macrofloor=%u band=%u..%u drop=%u, 117 deep cells: open=%u solid=%u apron=%u connected-rock=%u, flora=0, bare=%u rocky=%u\n",
        sbGen,visit,x,y,sbFloor(x,y),minFloor,maxFloor,ATLAS_PLAN_SEA-sbFloor(x,y),open,solid,apron,upComponent(cells,2),roles[ATLAS_BED_BARE],roles[ATLAS_BED_ROCK]);
    dpArt(x,y,lx,ly);
    dpShot(visit,shotName);
}
static bool dpVisit(unsigned visit)
{
    assert(visit<2);
    unsigned geo=ATLAS_GEO_DEEP_TRENCH;
    int x,y,lx,ly;trPosition(&x,&y,&lx,&ly);
    int oldX=x,oldY=y;
    // Navigate the genuine developer GEO menu; bounded attempts, no
    // unconditional teleport, patch, script injection or arbitrary coords.
    bool reached=false;
    for(unsigned i=0;i<4&&!reached;i++){
        foodGeo(geo);frames(0,180);trWait();
        reached=core->busRead8(core,symbol("gAtlasGeoStatus"))==1;
    }
    assert(reached);
    trPosition(&x,&y,&lx,&ly);dpX[visit]=x;dpY[visit]=y;
    // These two generated targets are independent host-qualified receipts
    // on the fixed seed, not positions assigned by the test.
    static const int expected[2][2]={{26716660,212790},{27134120,212790}};
    assert(x==expected[visit][0]&&y==expected[visit][1]);
    uint32_t result=symbol("gAtlasGeoResult");
    assert(core->busRead8(core,result+12)==geo);
    dpNode[visit]=core->busRead16(core,result+10);
    assert((int32_t)core->busRead32(core,result)==x&&(int32_t)core->busRead32(core,result+4)==y);
    unsigned entry=0,sem=0;bool ready=trRing(x,y,&entry,&sem);
    printf("Deep landing observation x=%d y=%d previous=%d,%d ready=%u entry=%04x semantic=%04x bank=%u floor=%u solid=%u sSwimming=%u breath=%u avatarFlags=%u\n",
        x,y,oldX,oldY,ready,entry,sem,sbDistance(x,y),sbFloor(x,y),sbSolid(x,y),core->busRead8(core,symbol("sSwimming")),core->busRead16(core,layerBreath),core->busRead8(core,trAvatar));
    dpShot(visit,"00-landing-observation");
    assert((x!=oldX||y!=oldY)&&dpOpen(x,y));
    // The broad-sea metatile is native Surf-compatible in stock Emerald;
    // Atlas must use its own on-foot swimming avatar on direct arrival.
    assert((core->busRead8(core,trAvatar)&1)&&!(core->busRead8(core,trAvatar)&8));
    assert(core->busRead8(core,symbol("sSwimming")));
    assert(!core->busRead16(core,layerBreath));
    if(visit){assert(dpNode[0]!=dpNode[1]&&(dpX[0]!=x||dpY[0]!=y));dpDistinctNodes++;}
    sbPopup();upSavedWeather=upRegionalWeather();upWeather(false);
    checkBedWithFrames(0,sbFrames);sbPalette(false);dpShot(visit,"01-native-surface-arrival");
    printf("PASS actual GEO deep entry id=%u node=%u coordinate=(%d,%d) floor=%u, depth=%u m, surfaced and safe\n",geo,dpNode[visit],x,y,sbFloor(x,y),6+(ATLAS_PLAN_SEA-sbFloor(x,y))*(ATLAS_PLAN_SEA-sbFloor(x,y))/2);
    assert(sbDive(true));dpScene(visit,"02-native-abyss");
    upResidents(ATLAS_SEA,visit);
    // Initial same-camera screenshot has been captured. Refresh breath
    // before testing open stride and collision independent of FX timings.
    if(core->busRead16(core,layerBreath)<400){assert(sbDive(false)&&sbDive(true));}
    assert(dpStride(visit));
    bool contact=false;
    for(unsigned attempt=0;attempt<3&&!contact;attempt++){
        contact=upContact(ATLAS_SEA,visit,0);
        if(!contact)sbFrames(0,40);
    }
    assert(contact);dpContacts++;
    assert(core->busRead16(core,layerBreath));
    // Read-only ownership proof: submerged residents keep their identity
    // detached after actual ascent, rather than appearing on the surface.
    struct LayerView submerged=observeLayers();assert(submerged.layer);
    assert(sbDive(false));trPosition(&x,&y,&lx,&ly);
    assert(x==dpX[visit]&&y==dpY[visit]);
    struct LayerView surface=observeLayers();assert(!surface.layer);
    for(unsigned j=0;j<3;j++)if(submerged.mask&(1u<<j))
        assert(layerFind(&surface,submerged.native[j])&&!nativeKey(&surface,submerged.native[j]));
    upWeather(false);checkBedWithFrames(0,sbFrames);sbPalette(false);dpShot(visit,"04-native-ascent");
    dpScenes++;
    // First site proves the actual Return entry reaches the original safe
    // location instead of stranding a developer in millions of sea tiles.
    if(!visit){
        foodGeo(ATLAS_GEO_RETURN);frames(0,120);trWait();trPosition(&x,&y,&lx,&ly);
        assert(x==oldX&&y==oldY&&!core->busRead16(core,layerBreath));
        printf("PASS native GEO Return from deep ocean to pre-inspection point (%d,%d)\n",x,y);
    }
    return true;
}

static void dpInit(void)
{
    sbGen=core->busRead16(core,symbol("sAtlasGenerationVersion"));assert(sbGen==47);
    sbSeed=core->busRead32(core,symbol("gAtlasWorldSeed"));assert(sbSeed==1571784640u);
    assert(!core->busRead8(core,symbol("sAtlasHabitatFixtureMode")));trInit();
    layerRoam=symbol("sRoam");layerAttached=symbol("sAttached");layerBreath=symbol("sBreath");
    layerFault=symbol("sLayerFault");layerMap=trMap;layerUpdating=symbol("sWildlifeUpdating");layerCamera=symbol("sAtlasCameraUpdating");
}
static int deepOceanVisualTour(void)
{
    dpInit();
    frames(0,240);trWait();
    assert(dpVisit(0)&&dpVisit(1));
    assert(dpScenes==2&&dpDistinctNodes==1&&dpStrides>=4&&dpContacts==2&&upRockContacts==2);
    // Save from the actual underwater field rather than surfacing before
    // saving. The game keeps the native journal and world position but
    // intentionally restores breathing/surface state on cold Continue.
    assert(sbDive(true));upWeather(true);assert(core->busRead16(core,layerBreath)>200);
    struct LayerView beforeSave=observeLayers();
    if(!beforeSave.mask){sbFrames(0,48);beforeSave=observeLayers();}
    assert(beforeSave.layer&&beforeSave.mask&&core->busRead16(core,layerBreath)>200);
    dpShot(1,"05-save-while-submerged");
    struct AtlasSaveState before,after;mapSnapshot(&before);
    assert(mapHistoryCount(&before,ATLAS_DISCOVERY_SURFACE)>0&&
           mapHistoryCount(&before,ATLAS_DISCOVERY_UNDERWATER)>0);
    assert(mapExactCount(&before,ATLAS_DISCOVERY_SURFACE)&&mapExactCount(&before,ATLAS_DISCOVERY_UNDERWATER));
    featureColdContinue(ATLAS_GEO_DEEP_TRENCH);trWait();mapSnapshot(&after);
    mapCheckHistoryLayer(&before,&after,ATLAS_DISCOVERY_SURFACE);
    mapCheckHistoryLayer(&before,&after,ATLAS_DISCOVERY_UNDERWATER);
    printf("PASS actual deep save while submerged: surface permanent history=%u, underwater=%u, original layer journals retained\n",
        mapHistoryCount(&after,ATLAS_DISCOVERY_SURFACE),mapHistoryCount(&after,ATLAS_DISCOVERY_UNDERWATER));
    int x,y,lx,ly;trPosition(&x,&y,&lx,&ly);
    assert(x==dpX[1]&&y==dpY[1]&&dpOpen(x,y));
    assert(core->busRead8(core,symbol("sSwimming"))&&!core->busRead16(core,layerBreath));
    struct LayerView restored=observeLayers();assert(!restored.layer);
    upWeather(false);checkBedWithFrames(0,sbFrames);sbPalette(false);dpShot(1,"06-cold-continue-surface");
    assert(sbDive(true));dpScene(1,"07-cold-redive");
    // A second actual descent in the restored deep sector, then wait for
    // genuine breath expiry and verify native weather/palette restoration.
    unsigned elapsed=0;
    while(core->busRead16(core,layerBreath)&&elapsed++<620)sbFrames(0,1);
    assert(elapsed<620&&!core->busRead16(core,layerBreath)&&core->busRead8(core,symbol("sSwimming")));
    sbFrames(0,24);upWeather(false);checkBedWithFrames(0,sbFrames);sbPalette(false);dpShot(1,"08-auto-ascent");
    trPosition(&x,&y,&lx,&ly);assert(x==dpX[1]&&y==dpY[1]);
    // After resetting the console the ephemeral Return bookmark is lost.
    // The existing Coast inspector must still safely leave deep water.
    foodGeo(ATLAS_GEO_COAST);frames(0,120);trWait();trPosition(&x,&y,&lx,&ly);
    assert(core->busRead8(core,symbol("gAtlasGeoStatus"))==1&&!core->busRead16(core,layerBreath)&&!dpWater(x,y));
    dpShot(1,"09-return-coast");
    assert(upWeatherTests>=3&&upWeatherRestore>=3&&upVisibleBubbleTests&&dpNativeArtTests>=3);
    printf("PASS aggregate native deep art: bright=%u mid=%u darkFace=%u darkSediment=%u flatAbyss=%u\n",dpWallWords,dpMidWords,dpDarkFaceWords,dpSedimentWords,dpAbyssWords);
    printf("PASS Gen47 real deep ocean: %u natural macro-deep sites, %u distinct nodes, %u genuine submerged strides, %u solid collision+descent refusals, %u resident encounters, %u same-life native moving witnesses; no marine plants; Return, cold Continue, redive, breath expiry and Coast exits\n",
        dpScenes,dpDistinctNodes+1,dpStrides,dpContacts,sbResidentTests,sbMovedResidents);
    return 0;
}

/* Explicit recovery audit on an actual copied previously generated save.
 * The Python wrapper read-only checks a saved transient actor exists and
 * supplies the source flash's exact v3 journal bytes. No save is edited. */
static int deepOceanRestoreTour(void)
{
    dpInit();trWait();
    int x,y,lx,ly;trPosition(&x,&y,&lx,&ly);
    assert(x==27134120&&y==212790&&dpOpen(x,y));
    assert((core->busRead8(core,trAvatar)&1)&&!(core->busRead8(core,trAvatar)&8));
    assert(!core->busRead16(core,layerBreath)&&core->busRead8(core,symbol("sSwimming")));
    struct AtlasSaveState original,recovered;mapSnapshot(&original);
    const char *hex=getenv("ATLAS_RESTORE_JOURNAL");
    assert(hex&&strlen(hex)==2*sizeof(original.journal));
    for(unsigned i=0;i<sizeof(original.journal);i++){
        char pair[]={hex[i*2],hex[i*2+1],0};char *end;
        unsigned v=strtoul(pair,&end,16);assert(*end==0&&v==original.journal[i]);
    }
    assert(mapHistoryCount(&original,ATLAS_DISCOVERY_SURFACE)&&mapHistoryCount(&original,ATLAS_DISCOVERY_UNDERWATER));
    // Let the native field run ordinary active frames. Any retained
    // localId100..102 without a valid live admission receipt remains a
    // hard failure; there is no special tolerance for this recovery audit.
    struct LayerView restored=observeLayers();assert(!restored.layer);
    sbFrames(0,60);
    upSavedWeather=upRegionalWeather();upWeather(false);checkBedWithFrames(0,sbFrames);sbPalette(false);
    dpShot(1,"restore-01-surface-from-old-save");
    assert(sbDive(true));dpScene(1,"restore-02-redive-from-old-save");
    assert(sbDive(false));upWeather(false);checkBedWithFrames(0,sbFrames);sbPalette(false);
    mapSnapshot(&recovered);mapCheckHistoryLayer(&original,&recovered,ATLAS_DISCOVERY_SURFACE);mapCheckHistoryLayer(&original,&recovered,ATLAS_DISCOVERY_UNDERWATER);
    puts("PASS actual earlier underwater save recovery: cold surface position exact, original flash journal byte-identical on Continue, native admission valid without restored orphan, redive and ascent");
    return 0;
}
