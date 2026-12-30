/* Natural Xatu spatial transport witness. Gen54 seed1704718496, RTC
 * 1744718479000, fifth ordinary GEO Low Hills destination. The sampler
 * observes actual settled native individual positions and its exact
 * remembered coordinates. All state changes use controller inputs. */
static const struct LayerKey spBirth={25464309,3617522,SPECIES_XATU,0};
static const struct LayerKey spPeer={25464301,3617526,SPECIES_XATU,0};
struct SpPlace { int32_t x,y; unsigned strength,visits,index; };
static uint32_t spMemory,spFootprint,spMain,spOverworld;
struct SpFootCell { int32_t x,y; unsigned terrain,strength,visits,index; };
static struct SpFootCell spFootInitial[48];
static unsigned spFootInitialCount;
static const struct SpPlace spPlayerOnly={.x=25464320,.y=3617516};
static struct SpPlace spInitial[4],spVisited[256],spNew[64],spArrivalTarget;
static unsigned spInitialCount,spVisitedCount,spNewCount,spMemorySamples;
static unsigned char spVisitedTerrain[256];
static bool spObserveArrival,spArrived,spResetPhase,spResetSeen;
static unsigned spArrivalResident,spArrivalGeneration;
static int spLastX,spLastY;static bool spLastSeen;
/* Additional ordinary guided travel observation. Native state is never
 * modified by these host-only receipts. */
static bool spGuideMode,spTrackWalk,spHaveGuide,spGuideArrival;
static unsigned spWalkSteps;
static int spWalkLastX,spWalkLastY,spGuideX,spGuideY;
static struct SpPlace spPlayerVisited[512];static unsigned spPlayerVisitedCount;


static bool spSame(struct SpPlace a,struct SpPlace b){return a.x==b.x&&a.y==b.y;}
static bool spContains(const struct SpPlace *places,unsigned count,struct SpPlace p)
{
    for(unsigned i=0;i<count;i++)if(spSame(places[i],p))return true;
    return false;
}
static bool spKey(uint32_t addr,struct LayerKey k)
{
    uint32_t packed=core->busRead32(core,addr+4);
    return core->busRead32(core,addr)==core->busRead32(core,symbol("gAtlasWorldSeed"))
      &&(packed&0x7ffffff)==k.x&&((packed>>27)&3)==k.layer
      &&core->busRead32(core,addr+8)==k.y
      &&core->busRead16(core,addr+12)==k.species
      &&core->busRead16(core,addr+14)==54;
}
/* Exactly read the fixed 396-byte live ARM memory contract. No native
 * function calls, and no observer-owned shadow memory grants permission. */
static unsigned spReadMemory(struct LayerKey key,struct SpPlace out[4])
{
    if(core->busRead32(core,spMemory+384)!=1704718496u ||
       core->busRead16(core,spMemory+392)!=54)return 0;
    for(unsigned k=0;k<4;k++){
        uint32_t a=spMemory+96*k;
        if(!spKey(a,key))continue;
        unsigned n=0;
        for(unsigned p=0;p<4;p++){
            uint32_t r=a+16+16*p;
            unsigned strength=core->busRead8(core,r+12),visits=core->busRead8(core,r+13);
            if(!strength)continue;
            assert(strength<=15&&visits&&visits<=15);
            struct SpPlace place={(int32_t)core->busRead32(core,r),(int32_t)core->busRead32(core,r+4),strength,visits,p};
            for(unsigned j=0;j<n;j++)assert(mountTestDistance(place.x,place.y,out[j].x,out[j].y)>=4);
            out[n++]=place;
        }
        return n;
    }
    return 0;
}
/* Independent exact individual footprint ABI: 4 keys, 48 nibble-
 * packed cells per key. Coordinate origin is the immutable birthplace,
 * not the player's discovered map or current mutable actor location. */
static unsigned spReadFootprint(struct LayerKey key,struct SpFootCell out[48])
{
    if(core->busRead32(core,spFootprint+848)!=1704718496u ||
       core->busRead16(core,spFootprint+852)!=54)return 0;
    for(unsigned k=0;k<4;k++){
        uint32_t a=spFootprint+212*k;
        if(!spKey(a,key))continue;
        unsigned n=0;
        for(unsigned p=0;p<48;p++){
            uint32_t r=a+16+4*p;
            unsigned packed=core->busRead8(core,r+2),terrain=packed&15,strength=packed>>4;
            unsigned visits=core->busRead8(core,r+3)&15;
            if(!strength)continue;
            assert(terrain>=2&&terrain<=6&&visits);
            int32_t x=(int32_t)key.x+(int8_t)core->busRead8(core,r),y=(int32_t)key.y+(int8_t)core->busRead8(core,r+1);
            if(x<0)x+=ATLAS_WORLD_WIDTH;
            if(x>=ATLAS_WORLD_WIDTH)x-=ATLAS_WORLD_WIDTH;
            struct SpFootCell c={x,y,terrain,strength,visits,p};
            for(unsigned j=0;j<n;j++)assert(out[j].x!=c.x||out[j].y!=c.y);
            out[n++]=c;
        }
        return n;
    }
    return 0;
}
// Decode the runtime ABI independently; no calls back into the game.
struct SpArea {int x,y,side;unsigned power,visits;};
static unsigned sp24(uint32_t a) {
    return core->busRead8(core,a)|(core->busRead8(core,a+1)<<8)|(core->busRead8(core,a+2)<<16);
}
static unsigned spReadAreas(unsigned tier,struct SpArea out[6])
{
    assert(tier<3);
    for(unsigned k=0;k<4;k++)if(spKey(spFootprint+212*k,spBirth)) {
        unsigned n=0;
        for(unsigned i=0;i<6;i++) {
            uint32_t r=spFootprint+856+140*k+7*(6*tier+i);
            unsigned sv=core->busRead8(core,r+6);if(!(sv&15))continue;
            int side=16<<(3*tier);
            struct SpArea a={ (int)(sp24(r)&0x3fffff)*side,((int)(sp24(r+3)&0x1fffff)-0x100000)*side,side,sv&15,sv>>4};
            assert(a.visits && a.x>=0 && a.x<ATLAS_WORLD_WIDTH && a.y<ATLAS_WORLD_HALF_HEIGHT && a.y+side>-ATLAS_WORLD_HALF_HEIGHT);
            for(unsigned j=0;j<n;j++)assert(a.x!=out[j].x||a.y!=out[j].y);
            out[n++]=a;
        }
        return n;
    }
    return 0;
}
static bool spAreaContains(struct SpArea a,int x,int y){return x>=a.x&&x<a.x+a.side&&y>=a.y&&y<a.y+a.side;}
static void spAreaWitnesses(void)
{
    for(unsigned t=0;t<3;t++) {
        struct SpArea areas[6];unsigned n=spReadAreas(t,areas);assert(n);
        for(unsigned i=0;i<n;i++) {
            bool observed=false;
            for(unsigned j=0;j<spVisitedCount;j++)observed|=spAreaContains(areas[i],spVisited[j].x,spVisited[j].y);
            for(unsigned j=0;j<spFootInitialCount;j++)observed|=spAreaContains(areas[i],spFootInitial[j].x,spFootInitial[j].y);
            assert(observed);
        }
        printf("PASS %u personally witnessed %d-tile areas, no interpolated neighbors\n",n,16<<(3*t));
    }
}
static int spFootFind(const struct SpFootCell *cells,unsigned count,int32_t x,int32_t y)
{
    for(unsigned i=0;i<count;i++)if(cells[i].x==x&&cells[i].y==y)return i;
    return -1;
}
static unsigned spObservedTerrain(int x,int y)
{
    unsigned entry,s;
    if(!mtRampRing(x,y,&entry,&s)||(entry&0xc00)||(s&3))return 0;
    unsigned material=(s>>2)&3,id=entry&1023;
    if(material==3)return 4; // snow
    if(material==1)return 3; // sand
    if(material==2||AtlasTiles_IsCliff(id))return 5; // rock
    if((id>=ATLAS_ALT_TREE_FIRST&&id<ATLAS_ALT_TREE_FIRST+9)||
       (id>=ATLAS_NATURE_TREE_FIRST&&id<ATLAS_NATURE_TREE_FIRST+9)||
       id==ATLAS_NATURE_MARSH_GRASS||id==ATLAS_MARSH_ROOT||
       (id>=ATLAS_UNDERGROWTH_FIRST&&id<ATLAS_UNDERGROWTH_FIRST+ATLAS_UNDERGROWTH_COUNT))return 6;
    return 2; // ordinary green surface
}
static unsigned spFootWitnesses(void)
{
    struct SpFootCell cells[48];unsigned n=spReadFootprint(spBirth,cells),w=0;
    for(unsigned i=0;i<n;i++){
        struct SpPlace p={.x=cells[i].x,.y=cells[i].y};
        bool seen=false;
        for(unsigned j=0;j<spVisitedCount;j++)if(spSame(spVisited[j],p)){
            assert(spVisitedTerrain[j]==cells[i].terrain);
            seen=true;break;
        }
        if(seen||spFootFind(spFootInitial,spFootInitialCount,p.x,p.y)>=0)w++;
    }
    assert(spFootFind(cells,n,spPlayerOnly.x,spPlayerOnly.y)<0);
    printf("Individual Xatu footprint: %u cells, %u actual settled/previously existing observations\n",n,w);
    assert(n>=2&&w==n);
    return n;
}
static bool spDeparted(struct LayerKey key,unsigned index)
{
    assert(index<4);
    for(unsigned k=0;k<4;k++){
        uint32_t a=spMemory+96*k;
        if(spKey(a,key))return !!core->busRead8(core,a+16+16*index+14);
    }
    return false;
}
static int spNativeKey(struct LayerKey key,unsigned *resident,unsigned *generation,int *x,int *y,bool settled)
{
    if(core->busRead32(core,spMain+4)!=spOverworld || mountTestBusy())return -1;
    for(unsigned i=0;i<3;i++){
        uint32_t slot=rosterAddr+28*i;
        if(core->busRead8(core,slot+25)!=2||!spKey(slot,key))continue;
        unsigned id=core->busRead8(core,slot+20),rid=core->busRead8(core,layerAttached+i);
        if(id>=16||!rid||rid>50)continue;
        uint32_t o=objectsAddr+36*id;
        if(!(core->busRead8(core,o)&1)||(core->busRead8(core,o+2)&1))continue;
        int cx=(int16_t)core->busRead16(core,o+0x10),cy=(int16_t)core->busRead16(core,o+0x12);
        int ox=(int16_t)core->busRead16(core,o+0x14),oy=(int16_t)core->busRead16(core,o+0x16);
        if(settled&&((core->busRead8(core,o)&0x42)||cx!=ox||cy!=oy))continue;
        *x=huntX(cx);*y=huntY(cy);*resident=rid;*generation=core->busRead32(core,slot+16);
        return i;
    }
    return -1;
}
static void spatialObserveFrame(void)
{
    if(spResetPhase){
        if(core->busRead32(core,spMemory+384)!=1704718496u&&core->busRead32(core,spFootprint+848)!=1704718496u)spResetSeen=true;
        return;
    }
    if(core->busRead32(core,spMain+4)!=spOverworld||mountTestBusy())return;
    if(spGuideMode&&mountTestSettled()&&!core->busRead8(core,symbol("sLockFieldControls"))){
        int px,py;mountTestWorld(&px,&py);struct SpPlace p={.x=px,.y=py};
        if(!spContains(spPlayerVisited,spPlayerVisitedCount,p)&&spPlayerVisitedCount<512)spPlayerVisited[spPlayerVisitedCount++]=p;
        if(spTrackWalk&&(px!=spWalkLastX||py!=spWalkLastY)){
            assert(mountTestDistance(px,py,spWalkLastX,spWalkLastY)==1);
            spWalkSteps++;spWalkLastX=px;spWalkLastY=py;
        }
        if(spHaveGuide&&pinCueKind()==ATLAS_MAP_CUE_ARRIVAL){
            struct MapGuideReceipt receipt;mapReadGuide(&receipt);
            // Arrival banner may finish after walking away. Its original
            // event is verified when the tracker first marks the target.
            if(receipt.tracker.atPoint){assert(px==spGuideX&&py==spGuideY);spGuideArrival=true;}
        }
    }
    int x,y;unsigned id,gen;
    if(spNativeKey(spBirth,&id,&gen,&x,&y,true)>=0){
        struct SpPlace p={.x=x,.y=y};
        spLastX=x;spLastY=y;spLastSeen=true;
        if(skDry(x,y,NULL)&&!spContains(spVisited,spVisitedCount,p)){
            assert(spVisitedCount<sizeof(spVisited)/sizeof(spVisited[0]));
            unsigned terrain=spObservedTerrain(x,y);
            assert(terrain);
            spVisitedTerrain[spVisitedCount]=terrain;spVisited[spVisitedCount++]=p;
        }
        if(spObserveArrival&&!spArrived&&spSame(p,spArrivalTarget)){
            spArrived=true;spArrivalResident=id;spArrivalGeneration=gen;
        }
    }
    if(spObserveArrival)return;
    struct SpPlace known[4];
    unsigned n=spReadMemory(spBirth,known);
    spMemorySamples++;
    for(unsigned i=0;i<n;i++){
        if(spContains(spInitial,spInitialCount,known[i])||spContains(spNew,spNewCount,known[i]))continue;
        assert(spNewCount<sizeof(spNew)/sizeof(spNew[0]));
        spNew[spNewCount++]=known[i];
        printf("NPC memory observed new destination %d,%d strength=%u visits=%u frame=%u, native settled witness=%u\n",
            known[i].x,known[i].y,known[i].strength,known[i].visits,elapsedFrames,
            spContains(spVisited,spVisitedCount,known[i]));
    }
}
static unsigned spWitnessedCurrent(void)
{
    struct SpPlace known[4];unsigned n=spReadMemory(spBirth,known),count=0;
    for(unsigned i=0;i<n;i++)
        if(spContains(spNew,spNewCount,known[i])&&spContains(spVisited,spVisitedCount,known[i]))count++;
    return count;
}
/* A real nearby animal can walk autonomously only while the player does
 * not chase its immediate position. Ordinary walking to a dry out-of-
 * sight spot restarts observations when actor admission shifts. */
static void spWaitMemory(void)
{
    for(unsigned i=0;i<3600;i++){
        frames(0,1);
        if(spMemorySamples&&spWitnessedCurrent()&&spVisitedCount>=2){
            struct SpPlace known[4];if(spReadMemory(spBirth,known)>=2)return;
        }
        if(i%180!=179||mountTestBusy())continue;
        int px,py;mountTestWorld(&px,&py);
        int ax=(int32_t)spBirth.x,ay=(int32_t)spBirth.y;
        unsigned resident=0,gen=0;
        int slot=spNativeKey(spBirth,&resident,&gen,&ax,&ay,false);
        // Wait behind its actual facing when it is present. When culled,
        // visit different birth-neighborhood standpoints through real keys.
        int dir=slot>=0?(int)actorDirection(slot):1+(i/180)%4;
        assert(dir>=1&&dir<=4);
        int gx=ax-5*mtDx[dir],gy=ay-5*mtDy[dir];
        if(!skDry(gx,gy,NULL)){gx=(int32_t)spBirth.x;gy=(int32_t)spBirth.y+5;}
        if(px!=gx||py!=gy)skWalk(gx,gy);
        printf("Spatial memory watch frame=%u target=%d,%d resident=%u native=%d places=%u witnessed=%u\n",
            i,ax,ay,resident,slot,spNewCount,spWitnessedCurrent());
    }
    assert(!"Natural Xatu did not establish distinct witnessed destinations");
}

static uint32_t spMenu;
struct SpChoice { struct SpPlace companion; int32_t playerX,playerY; };
static bool spMenuActive(void){return !!core->busRead8(core,spMenu+114);}
static struct SpChoice spChoice(unsigned i)
{
    assert(i<core->busRead8(core,spMenu+112)&&i<4);
    uint32_t r=spMenu+32+20*i;
    return (struct SpChoice){
        {(int32_t)core->busRead32(core,r),(int32_t)core->busRead32(core,r+4),
            core->busRead8(core,r+16),core->busRead8(core,r+17),core->busRead8(core,r+18)},
        (int32_t)core->busRead32(core,r+8),(int32_t)core->busRead32(core,r+12)};
}
static unsigned spCheckMenu(void)
{
    assert(spMenuActive()&&spKey(spMenu,spBirth));
    unsigned n=core->busRead8(core,spMenu+112),cursor=core->busRead8(core,spMenu+113);
    assert(n>=1&&n<=4&&cursor<n);
    int px,py;mountTestWorld(&px,&py);
    assert((int32_t)core->busRead32(core,spMenu+24)==px&&(int32_t)core->busRead32(core,spMenu+28)==py);
    struct SpPlace known[4];unsigned count=spReadMemory(spBirth,known);
    struct SpFootCell cells[48];unsigned footprintCount=spReadFootprint(spBirth,cells);
    for(unsigned i=0;i<n;i++){
        struct SpChoice c=spChoice(i);bool found=false;
        for(unsigned j=0;j<count;j++)
            if(spSame(c.companion,known[j])){
                assert(c.companion.index==known[j].index&&
                    c.companion.strength==known[j].strength&&c.companion.visits==known[j].visits);
                found=true;
            }
        int fi=spFootFind(cells,footprintCount,c.companion.x,c.companion.y);
        assert(found&&fi>=0&&c.companion.strength>=2&&cells[fi].strength>=2&&
            mountTestDistance(c.companion.x,c.companion.y,c.playerX,c.playerY)==1);
        unsigned ca,pa;
        assert(skDry(c.companion.x,c.companion.y,&ca)&&skDry(c.playerX,c.playerY,&pa)&&ca==pa);
        assert(!skOccupied(c.companion.x,c.companion.y)&&!skOccupied(c.playerX,c.playerY));
        assert(mountTestDistance(px,py,c.playerX,c.playerY)>=3);
        for(unsigned j=0;j<i;j++)assert(!spSame(c.companion,spChoice(j).companion));
        printf("Spatial UI row %u exact individual memory (%d,%d) player (%d,%d) strength=%u visits=%u index=%u native witnessed=%u\n",
            i,c.companion.x,c.companion.y,c.playerX,c.playerY,c.companion.strength,c.companion.visits,
            c.companion.index,spContains(spVisited,spVisitedCount,c.companion));
    }
    return n;
}
/* Independently rasterize exact individual records and learned hollow areas with the
 * published transform. Compare every viewport pixel in the actual native
 * BG0 window and visible framebuffer. Unknown cells must be opaque black;
 * actor/pin glyphs are allowed only at their exact native coordinates. */
enum {
    SP_MAP_X=4, SP_MAP_Y=14, SP_MAP_W=200, SP_MAP_H=72,
    SP_MAP_CX=104, SP_MAP_CY=50, SP_MAP_BANK=13
};
struct SpView { int32_t cx,cy; unsigned stride,size,zoom; };
static unsigned char spExpected[SP_MAP_H*SP_MAP_W];
static uint32_t spViewAddr;
static bool spBlackWitness,spFadedWitness,spFullWitness,spGrayWitness;
static unsigned spMapColor(unsigned terrain,unsigned strength,bool alternate)
{
    assert(terrain>=2&&terrain<=6);
    if(strength>=4)return 3+terrain-2;
    if(strength==3||(strength==2&&!alternate))return 8+terrain-2;
    return strength?13:1;
}
static unsigned spPhase(unsigned strength){return strength>=4?4:strength;}
static int spViewOffset(int delta,const struct SpView *v)
{
    if(v->stride==1)return delta*(int)v->size;
    int stride=v->stride;
    return delta<0?-((-delta+stride-1)/stride):delta/stride;
}
static bool spProject(const struct SpView *v,int x,int y,int *px,int *py)
{
    *px=SP_MAP_CX+spViewOffset(huntDelta(x,v->cx),v);
    *py=SP_MAP_CY+spViewOffset(y-v->cy,v);
    return *px>=SP_MAP_X&&*px<SP_MAP_X+SP_MAP_W&&*py>=SP_MAP_Y&&*py<SP_MAP_Y+SP_MAP_H;
}
static void spRect(int x,int y,int w,int h,unsigned color)
{
    for(int j=0;j<h;j++)for(int i=0;i<w;i++){
        int sx=x+i-SP_MAP_X,sy=y+j-SP_MAP_Y;
        if(sx>=0&&sx<SP_MAP_W&&sy>=0&&sy<SP_MAP_H)spExpected[sy*SP_MAP_W+sx]=color;
    }
}
static unsigned spWindowPixel(uint32_t data,int x,int y)
{
    unsigned i=(y/8*26+x/8)*32+(y%8)*4+(x%8)/2;
    return (core->busRead8(core,data+i)>>(4*(x&1)))&15;
}
static unsigned spFrameColor(int sx,int sy)
{
    unsigned p=pixels[sy*240+sx];
    return ((p>>3)&31)|((p>>6)&(31<<5))|((p>>9)&(31<<10));
}
static void spCheckMap(void)
{
    assert(spMenuActive()&&spKey(spMenu,spBirth));
    for(unsigned w=0;w<10&&!core->busRead8(core,spMenu+119);w++)frames(0,1);
    assert(core->busRead8(core,spMenu+119));
    unsigned windowId=core->busRead8(core,spMenu+115);
    assert(windowId<32);
    uint32_t window=symbol("gWindows")+12*windowId;
    assert(core->busRead8(core,window)==0&&core->busRead8(core,window+1)==2&&core->busRead8(core,window+2)==2);
    assert(core->busRead8(core,window+3)==26&&core->busRead8(core,window+4)==15&&core->busRead8(core,window+5)==SP_MAP_BANK);
    uint32_t data=core->busRead32(core,window+8);
    assert(data>=0x02000000&&data<0x02040000);
    struct SpView v={(int32_t)core->busRead32(core,spViewAddr),(int32_t)core->busRead32(core,spViewAddr+4),
        core->busRead32(core,spViewAddr+8),core->busRead8(core,spViewAddr+12),core->busRead8(core,spViewAddr+13)};
    assert(v.zoom==core->busRead8(core,spMenu+118)&&v.zoom<=2&&v.stride>=1&&
        (v.size==1||v.size==2||v.size==4||v.size==8));
    assert(v.stride==1||v.size==1);
    unsigned resident,generation;int actorX,actorY;
    assert(spNativeKey(spBirth,&resident,&generation,&actorX,&actorY,false)>=0);
    struct SpFootCell cells[48];unsigned n=spReadFootprint(spBirth,cells);
    unsigned choices=core->busRead8(core,spMenu+112),cursor=core->busRead8(core,spMenu+113);
    assert(choices<=4&&(!choices||cursor<choices));
    if(v.zoom){
        assert(v.stride==(v.zoom==1?4u:1u)&&v.size==(v.zoom==1?1u:4u));
        if(choices){struct SpChoice c=spChoice(cursor);assert(v.cx==c.companion.x&&v.cy==c.companion.y);}
        else assert(v.cx==actorX&&v.cy==actorY);
    }else{
        assert(v.stride>=32&&v.size==1);
        int px0,py0;assert(spProject(&v,actorX,actorY,&px0,&py0));
        for(unsigned i=0;i<n;i++)assert(spProject(&v,cells[i].x,cells[i].y,&px0,&py0));
    }
    memset(spExpected,1,sizeof(spExpected));
    struct SpArea areas[6];unsigned acount=spReadAreas(2-v.zoom,areas);assert(acount);
    for(unsigned phase=1;phase<=4;phase++)for(unsigned i=0;i<acount;i++){
        struct SpArea area=areas[i];if(spPhase(area.power)!=phase)continue;
        int x=area.x,y=area.y,right=x+area.side-1,bottom=y+area.side-1;
        if(right>=ATLAS_WORLD_WIDTH)right=ATLAS_WORLD_WIDTH-1;
        if(y< -ATLAS_WORLD_HALF_HEIGHT)y=-ATLAS_WORLD_HALF_HEIGHT;
        if(bottom>=ATLAS_WORLD_HALF_HEIGHT)bottom=ATLAS_WORLD_HALF_HEIGHT-1;
        int dx=huntDelta(x,v.cx);
        int x0=SP_MAP_CX+spViewOffset(dx,&v),x1=SP_MAP_CX+spViewOffset(dx+right-x,&v);
        int y0=SP_MAP_CY+spViewOffset(y-v.cy,&v),y1=SP_MAP_CY+spViewOffset(bottom-v.cy,&v);
        for(int j=SP_MAP_Y;j<SP_MAP_Y+SP_MAP_H;j++)for(int k=SP_MAP_X;k<SP_MAP_X+SP_MAP_W;k++){
            if(k>=x0&&k<=x1&&j>=y0&&j<=y1&&(k==x0||k==x1||j==y0||j==y1))
                spRect(k,j,1,1,spMapColor(2,area.power,(k^j)&1));
        }
    }
    if(v.zoom==2)
    for(unsigned phase=1;phase<=4;phase++)
        for(unsigned i=0;i<n;i++){
            struct SpFootCell c=cells[i];int px,py;
            if(spPhase(c.strength)!=phase||!spProject(&v,c.x,c.y,&px,&py))continue;
            unsigned side=v.size;int x=px-side/2,y=py-side/2;
            unsigned color=spMapColor(c.terrain,c.strength,side==1&&(((unsigned)c.x^(unsigned)c.y)&1));
            spRect(x,y,side,side,color);
            if(c.strength==2&&side>1){
                unsigned block=side>=4?2:1;
                for(unsigned j=0;j<side;j+=block)for(unsigned k=0;k<side;k+=block)
                    if(((j/block)^(k/block))&1)spRect(x+k,y+j,block,block,13);
            }
        }
    int ax,ay;
    if(spProject(&v,actorX,actorY,&ax,&ay)){spRect(ax-2,ay,5,1,14);spRect(ax,ay-2,1,5,14);}
    for(unsigned i=0;i<choices;i++)if(i!=cursor){
        struct SpChoice c=spChoice(i);int px,py;
        if(spProject(&v,c.companion.x,c.companion.y,&px,&py)){spRect(px-1,py,3,1,15);spRect(px,py-1,1,3,15);}
    }
    if(choices){
        struct SpChoice c=spChoice(cursor);int px,py;
        if(spProject(&v,c.companion.x,c.companion.y,&px,&py)){
            spRect(px-3,py-3,7,1,15);spRect(px-3,py+3,7,1,15);
            spRect(px-3,py-2,1,5,15);spRect(px+3,py-2,1,5,15);
            spRect(px,py,1,1,2);
        }
    }
    unsigned colors[16]={0};
    for(unsigned y=0;y<SP_MAP_H;y++)for(unsigned x=0;x<SP_MAP_W;x++){
        unsigned expect=spExpected[y*SP_MAP_W+x],actual=spWindowPixel(data,x+SP_MAP_X,y+SP_MAP_Y);
        if(expect!=actual)fprintf(stderr,"Spatial map pixel mismatch zoom=%u local=%u,%u expected=%u actual=%u\n",v.zoom,x+SP_MAP_X,y+SP_MAP_Y,expect,actual);
        assert(actual==expect&&actual!=0);colors[actual]++;
    }
    static const unsigned char rgb[16][3]={
        {0,0,0},{0,0,0},{31,31,31},{13,20,8},{24,21,10},{23,26,28},{17,16,13},{6,14,7},
        {9,13,7},{15,13,8},{14,15,16},{11,10,9},{6,9,6},{8,8,8},{4,22,25},{31,18,3}};
    bool displayed=false;
    for(unsigned f=0;f<8&&!displayed;f++){
        displayed=true;
        for(unsigned i=1;i<16;i++){
            unsigned color=rgb[i][0]|(rgb[i][1]<<5)|(rgb[i][2]<<10);
            if(core->busRead16(core,0x05000000+32*SP_MAP_BANK+2*i)!=color)displayed=false;
        }
        if(displayed)for(unsigned y=0;y<SP_MAP_H&&displayed;y++)for(unsigned x=0;x<SP_MAP_W;x++){
            unsigned expect=spExpected[y*SP_MAP_W+x],c=rgb[expect][0]|(rgb[expect][1]<<5)|(rgb[expect][2]<<10);
            if(spFrameColor(16+SP_MAP_X+x,16+SP_MAP_Y+y)!=c){displayed=false;break;}
        }
        if(!displayed)frames(0,1);
    }
    assert(displayed);
    const unsigned legend[]={3,8,13,1};
    for(unsigned i=0;i<4;i++){
        int x=6+51*i,y=91;
        unsigned c=rgb[legend[i]][0]|(rgb[legend[i]][1]<<5)|(rgb[legend[i]][2]<<10);
        assert(spWindowPixel(data,x,y)==legend[i]&&spFrameColor(16+x,16+y)==c);
    }
    assert(spWindowPixel(data,3+51*3,88)==2); // outlined opaque-black lost swatch
    unsigned full=0,faded=0;
    for(unsigned i=3;i<=7;i++)full+=colors[i];
    for(unsigned i=8;i<=12;i++)faded+=colors[i];
    assert(colors[1]>0);
    spFullWitness|=full>0;spFadedWitness|=faded>0;spGrayWitness|=colors[13]>0;
    int px,py;
    if(v.stride==1&&spProject(&v,spPlayerOnly.x,spPlayerOnly.y,&px,&py)){
        assert(spWindowPixel(data,px,py)==1&&spFrameColor(16+px,16+py)==0);
        spBlackWitness=true;
    }
    printf("PASS actual personal memory map zoom=%u size=%u stride=%u: exact %u viewport pixels, full=%u faded=%u gray=%u opaque-black=%u pins=%u, player-only black=%u\n",
        v.zoom,v.size,v.stride,SP_MAP_W*SP_MAP_H,full,faded,colors[13],colors[1],choices,spBlackWitness);
}
static void spMapZoom(unsigned target)
{
    assert(target<=2);
    for(unsigned i=0;core->busRead8(core,spMenu+118)!=target&&i<3;i++){
        unsigned old=core->busRead8(core,spMenu+118);
        frames(old<target?256:512,2);frames(0,5);
        assert(spMenuActive()&&core->busRead8(core,spMenu+118)!=(unsigned)old);
    }
    assert(core->busRead8(core,spMenu+118)==target);
    spCheckMap();
}
/* Native same-key actor binding is first committed before an OBJ refresh.
 * Capture presentation only after its actual hardware OAM appears, without
 * changing player controls or substituting art. */
static void spWaitVisual(unsigned resident,int px,int py)
{
    for(unsigned f=0;f<90;f++){
        if(!mountTestBusy()&&core->busRead32(core,spMain+4)==spOverworld){
            unsigned id,gen;int x,y;
            int slot=spNativeKey(spBirth,&id,&gen,&x,&y,false);
            if(slot>=0&&id==resident&&mountTestDistance(px,py,x,y)<=6){
                unsigned sid=core->busRead8(core,rosterAddr+28*slot+21);
                assert(sid<64);
                uint32_t spr=spritesAddr+0x44*sid;
                if((core->busRead8(core,spr+0x3e)&5)==1&&
                   presentationOam(spr,symbol("sOamTables_32x32"),core->busRead16(core,spr),core->busRead16(core,spr+2),core->busRead16(core,spr+4))){
                    printf("PASS Xatu original resident %u native hardware OAM visible at %d,%d after %u neutral frames\n",resident,x,y,f);
                    return;
                }
            }
        }
        frames(0,1);
        int bx,by;mountTestWorld(&bx,&by);assert(px==bx&&py==by);
    }
    assert(!"Xatu exact native presentation not visible after settled spatial menu/arrival");
}
static bool spWalkTo(int gx,int gy,unsigned limit)
{
    for(unsigned i=0;i<limit;i++){
        mountTestWaitSettled();int x,y;mountTestWorld(&x,&y);
        if(x==gx&&y==gy)return true;
        skWalk(gx,gy);
    }
    return false;
}
static bool spOpenMenu(bool needSafePin)
{
    for(unsigned attempt=0;attempt<6;attempt++){
        mtWaitCooldown();int slot=skApproach(240,false);
        if(slot<0)continue;
        assert(mtPoints()==3);
        frames(257,2);frames(0,6);
        for(unsigned w=0;w<30&&!spMenuActive();w++)frames(0,1);
        if(spMenuActive()&&(!needSafePin||core->busRead8(core,spMenu+112)))return true;
        if(spMenuActive()){
            puts("Spatial selector had no safe currently remembered pair; cancel and let native actor move");
            frames(2,2);frames(0,12);assert(!spMenuActive());
        }
        skWithdraw();
    }
    return false;
}
/* Independently read the linked native FONT_SMALL Latin glyph data and
 * current color lookup. Compare the actual window and hardware framebuffer
 * top ten footer rows, before the separate controls line begins at y106.
 * This is a raster receipt, not inspection of a production text string. */
static unsigned spFooterGlyph(char c)
{
    if(c>='A'&&c<='Z')return 0xbb+c-'A';
    if(c>='a'&&c<='z')return 0xd5+c-'a';
    if(c>='0'&&c<='9')return 0xa1+c-'0';
    if(c=='/')return 0xba;
    assert(c==' ');return 0;
}
static unsigned spFooterRaster(unsigned char image[10][208],const char *str,unsigned x,int startY)
{
    uint32_t font=symbol("gFontSmallLatinGlyphs"),widths=symbol("gFontSmallLatinGlyphWidths"),lookup=symbol("sFontHalfRowLookupTable");
    for(;*str;str++){
        unsigned g=spFooterGlyph(*str),w=core->busRead8(core,widths+g);assert(w&&w<=8&&x+w<=208);
        for(unsigned y=0;y<13;y++){
            int yy=startY+(int)y;if(yy<0||yy>=10)continue;
            unsigned raw=core->busRead16(core,font+64*g+2*(y<8?y:0x10+y-8));
            uint32_t pixels=(uint32_t)core->busRead16(core,lookup+2*(raw&255))<<16|core->busRead16(core,lookup+2*(raw>>8));
            for(unsigned dx=0;dx<w;dx++){unsigned c=(pixels>>(4*dx))&15;if(c)image[yy][x+dx]=c;}
        }
        x+=w;
    }
    return x;
}
static bool spFooterExact(void)
{
    unsigned cursor=core->busRead8(core,spMenu+113),n=core->busRead8(core,spMenu+112);
    struct SpChoice row=spChoice(cursor);struct AtlasSaveState state;mapSnapshot(&state);
    unsigned dest=state.journal[ATLAS_DESTINATION_OFFSET];bool exact=false;
    if(dest&&dest<=ATLAS_MAP_PIN_COUNT){const u8 *pin=state.journal+ATLAS_PIN_OFFSET+(dest-1)*ATLAS_PIN_BYTES;
        exact=readJournal16(pin+8)==1&&(int32_t)readJournal32(pin)==row.playerX&&(int32_t)readJournal32(pin+4)==row.playerY;}
    bool baseline=getenv("ATLAS_SPATIAL_FOOTER_BASELINE")!=NULL;
    int px,py;mountTestWorld(&px,&py);char text[48];
    unsigned tiles=0;
    if(baseline)tiles=mountTestDistance(px,py,row.companion.x,row.companion.y);
    else {
        // Small local safe pads: a separate exact integer reference,
        // rather than sharing the implementation being tested.
        int dx=huntDelta(row.playerX,px),dy=row.playerY-py;
        assert(abs(dx)+abs(dy)<100);
        unsigned squared=dx*dx+dy*dy;
        while((tiles+1)*(tiles+1)<=squared)tiles++;
    }
    const char *strength=row.companion.strength>=10?"Strong":row.companion.strength>=4?"Clear":"Fading";
    snprintf(text,sizeof text,baseline?"Pin %u/%u   %u steps  %s":"Pin %u/%u  %u tiles  %s",cursor+1,n,tiles,strength);
    unsigned char expected[10][208];memset(expected,1,sizeof expected);
    // Native small text has 13-pixel glyphs. The existing legend at y86
    // contributes descenders at footer y96/y97; render those first, exactly
    // as the native draw does, instead of treating the region as blank.
    static const char *const legend[]={"Fresh","Fade","Gray","Lost"};
    for(unsigned i=0;i<4;i++)spFooterRaster(expected,legend[i],13+51*i,-10);
    unsigned end=spFooterRaster(expected,text,3,0);assert(end<141);
    bool badge=exact&&!baseline;if(badge)assert(spFooterRaster(expected,"To guide",146,0)<208);
    unsigned windowId=core->busRead8(core,spMenu+115);assert(windowId<32);
    uint32_t data=core->busRead32(core,symbol("gWindows")+12*windowId+8);
    unsigned mismatch=0;
    for(unsigned y=0;y<10;y++)for(unsigned x=0;x<208;x++)if(spWindowPixel(data,x,96+y)!=expected[y][x]){
        if(mismatch<32)fprintf(stderr,"Footer mismatch pixel x=%u y=%u expected=%u actual=%u\n",x,y,expected[y][x],spWindowPixel(data,x,96+y));
        mismatch++;
    }
    if(mismatch)fprintf(stderr,"Native spatial footer mismatch: expected '%s' badge=%u differing pixels=%u\n",text,badge,mismatch);
    assert(!mismatch);
    bool shown=false;
    for(unsigned f=0;f<8&&!shown;f++){
        shown=true;
        for(unsigned y=0;y<10&&shown;y++)for(unsigned x=0;x<208;x++)if(spFrameColor(16+x,16+96+y)!=core->busRead16(core,0x05000000+32*SP_MAP_BANK+2*expected[y][x])){shown=false;break;}
        if(!shown)frames(0,1);
    }
    assert(shown);
    printf("PASS actual 2080 footer window/hardware pixels: '%s'; exact surface guide=%u badge=%u selected slot=%u\n",text,exact,badge,dest);
    return exact;
}
static unsigned spFooterAll(const char *mode)
{
    unsigned n=spCheckMenu(),start=core->busRead8(core,spMenu+113),matches=0;assert(n>=2);
    for(unsigned i=0;i<n;i++){
        spCheckMap();bool match=spFooterExact();matches+=match;
        char path[96];snprintf(path,sizeof path,"build/atlas-emulator/spatial-footer-%s-%u.ppm",mode,core->busRead8(core,spMenu+113)+1);shot(path);
        frames(16,2);frames(0,5);
    }
    assert(core->busRead8(core,spMenu+113)==start);
    return matches;
}
static void spGuideCursor(int x,int y)
{
    mapZoom(0);
    for(unsigned n=0;n<80;n++){
        int cx=(int32_t)core->busRead32(core,symbol("sAtlasMapCursorX")),cy=(int32_t)core->busRead32(core,symbol("sAtlasMapCursorY"));
        if(cx==x&&cy==y)return;
        int dx=huntDelta(x,cx),dy=y-cy;
        assert(abs(dx)+abs(dy)<80);
        press(dx?dx>0?16:32:dy>0?128:64);mapWait();
    }
    assert(!"Native player map cursor did not reach requested exact coordinate");
}
static void spGuideSnapshot(char *text,unsigned cap)
{
    for(unsigned f=0;f<160&&pinCueKind()!=ATLAS_MAP_CUE_SNAPSHOT;f++)frames(0,1);
    assert(pinCueKind()==ATLAS_MAP_CUE_SNAPSHOT);
    frames(0,28);assert(pinCueKind()==ATLAS_MAP_CUE_SNAPSHOT);
    mapDecode(symbol("sAtlasLocationPopup"),text,cap);
    assert(!strncmp(text,"Pin ",4));
}
static void spGuidePins(const struct AtlasSaveState *before)
{
    struct AtlasSaveState after;mapSnapshot(&after);
    assert(!memcmp(before->journal+ATLAS_PIN_OFFSET,after.journal+ATLAS_PIN_OFFSET,ATLAS_JOURNAL_BYTES-ATLAS_PIN_OFFSET));
    assert(after.journal[ATLAS_DESTINATION_OFFSET]==1);
    const u8 *pin=after.journal+ATLAS_PIN_OFFSET;
    assert((int32_t)readJournal32(pin)==spGuideX&&(int32_t)readJournal32(pin+4)==spGuideY&&readJournal16(pin+8)==1);
    assert(mapExactSurfaceAt(&after,spPlayerOnly.x,spPlayerOnly.y));
    assert(!mapHistoryCount(&after,ATLAS_DISCOVERY_UNDERWATER));
}
static int spGuidedExpedition(void)
{
    unsigned n=spCheckMenu();spFootWitnesses();spAreaWitnesses();spCheckMap();
    assert(spFooterAll("no-guide")==0);
    struct AtlasSaveState mapOriginal;mapSnapshot(&mapOriginal);
    int px,py;mountTestWorld(&px,&py);int choice=-1,score=-1;
    for(unsigned i=0;i<n;i++){
        struct SpChoice c=spChoice(i);struct SpPlace pad={.x=c.playerX,.y=c.playerY};
        if(!spContains(spVisited,spVisitedCount,c.companion)||!mapExactSurfaceAt(&mapOriginal,c.playerX,c.playerY))continue;
        int s=mountTestDistance(px,py,c.playerX,c.playerY)+(spContains(spPlayerVisited,spPlayerVisitedCount,pad)?32:0);
        if(s>score){choice=i;score=s;}
    }
    if(choice<0){puts("No safe Xatu row with independently discovered player pad on this natural encounter");return 3;}
    struct SpChoice planned=spChoice(choice);spGuideX=planned.playerX;spGuideY=planned.playerY;
    struct SpPlace pad={.x=planned.playerX,.y=planned.playerY};
    printf("Natural practical return plan: source=%d,%d actual witnessed Xatu tile=%d,%d player guide pad=%d,%d previously occupied=%u discovered=%u\n",px,py,planned.companion.x,planned.companion.y,spGuideX,spGuideY,spContains(spPlayerVisited,spPlayerVisitedCount,pad),!!mapExactSurfaceAt(&mapOriginal,spGuideX,spGuideY));
    spMapZoom(2);shot("build/atlas-emulator/spatial-guide-personal-before.ppm");
    frames(2,2);frames(0,15);settle();assert(!spMenuActive()&&mtPoints()==3);
    int bx,by;mountTestWorld(&bx,&by);assert(px==bx&&py==by);
    mapOpen(ATLAS_DISCOVERY_SURFACE);mapRecenter();spGuideCursor(spGuideX,spGuideY);
    struct AtlasSaveState before,selected;mapSnapshot(&before);
    assert(!before.journal[ATLAS_DESTINATION_OFFSET]&&mapFirstFree(&before)==0);
    mapPinMenu(ATLAS_MAP_PIN_GUIDE);mapSnapshot(&selected);assert(selected.journal[ATLAS_DESTINATION_OFFSET]==1);
    const u8 *pin=selected.journal+ATLAS_PIN_OFFSET;
    assert((int32_t)readJournal32(pin)==spGuideX&&(int32_t)readJournal32(pin+4)==spGuideY&&readJournal16(pin+8)==1);
    assert(!memcmp(before.journal,selected.journal,ATLAS_PIN_OFFSET));
    shot("build/atlas-emulator/spatial-guide-world-target.ppm");
    // Store an ordinary player-only observation separately, then an unknown
    // underwater marker at the same geographic coordinate. Neither is a
    // learned Xatu destination, nor allowed to change selected guidance.
    spGuideCursor(spPlayerOnly.x,spPlayerOnly.y);
    mapRememberExpected(1,spPlayerOnly.x,spPlayerOnly.y,1,NULL,"build/atlas-emulator/spatial-guide-remember.ppm");
    press(4);mapWait();assert(core->busRead8(core,symbol("sDiscoveryLayer"))==ATLAS_DISCOVERY_UNDERWATER);
    assert(!mapExactColors());
    // Actual same-horizontal-coordinate wrong-layer control, selected via
    // ordinary map input while that lower layer has no discovered terrain.
    spGuideCursor(spGuideX,spGuideY);
    mapRememberExpected(2,spGuideX,spGuideY,2,NULL,"build/atlas-emulator/spatial-guide-underwater-pin.ppm");
    mapSnapshot(&selected);assert(!mapHistoryCount(&selected,ATLAS_DISCOVERY_UNDERWATER));
    if(getenv("ATLAS_SPATIAL_LAYER_CONTROL")){
        mapPinMenu(ATLAS_MAP_PIN_GUIDE);struct AtlasSaveState wrong;mapSnapshot(&wrong);
        assert(wrong.journal[ATLAS_DESTINATION_OFFSET]==3&&!mapHistoryCount(&wrong,ATLAS_DISCOVERY_UNDERWATER));
        mapClose();cueWait(ATLAS_MAP_CUE_SNAPSHOT);pinCueText("Pin: change layer","build/atlas-emulator/spatial-guide-wrong-layer.ppm");
        if(!spOpenMenu(true)){puts("Natural wrong-layer control Xatu approach unobserved");return 3;}
        unsigned wrongCount=spCheckMenu();bool sameHorizontal=false;
        for(unsigned i=0;i<wrongCount;i++){struct SpChoice c=spChoice(i);sameHorizontal|=c.playerX==spGuideX&&c.playerY==spGuideY;}
        if(!sameHorizontal){puts("Wrong-layer control lost the exact horizontal player pad naturally");return 3;}
        assert(spFooterAll("other-layer")==0);
        struct AtlasSaveState after;mapSnapshot(&after);
        assert(after.journal[ATLAS_DESTINATION_OFFSET]==3&&!memcmp(wrong.journal+ATLAS_PIN_OFFSET,after.journal+ATLAS_PIN_OFFSET,ATLAS_JOURNAL_BYTES-ATLAS_PIN_OFFSET));
        int x,y;mountTestWorld(&x,&y);frames(2,2);frames(0,15);settle();assert(!spMenuActive()&&mtPoints()==3);
        mountTestWorld(&bx,&by);assert(bx==x&&by==y);
        mapSnapshot(&after);assert(!memcmp(wrong.journal+ATLAS_PIN_OFFSET,after.journal+ATLAS_PIN_OFFSET,ATLAS_JOURNAL_BYTES-ATLAS_PIN_OFFSET));
        puts("PASS actual same-coordinate underwater Guide cannot label a surface Xatu arrival; cancel preserves player position, trust and all pins");return 0;
    }
    // Independent surface-positive route: keep the original actual Guide
    // active. Re-approaching once for a separate negative case would allow
    // native actor occupancy to legitimately remove a selectable row.
    assert(selected.journal[ATLAS_DESTINATION_OFFSET]==1&&!mapHistoryCount(&selected,ATLAS_DISCOVERY_UNDERWATER));
    mapClose();spHaveGuide=true;
    char cue[40];spGuideSnapshot(cue,sizeof(cue));
    struct MapGuideReceipt rr;mapReadGuide(&rr);assert(rr.tracker.valid&&rr.tracker.slot==0&&!rr.tracker.atPoint&&rr.tracker.target.x==spGuideX&&rr.tracker.target.y==spGuideY);
    printf("PASS ordinary active guide before Xatu trip: %s; both other pins independent, no underwater discovery\n",cue);
    shot("build/atlas-emulator/spatial-guide-field-before.ppm");spGuidePins(&selected);
    if(!spOpenMenu(true)){puts("Known natural Xatu declined the later ready trip; guide preserved");return 3;}
    n=spCheckMenu();spCheckMap();spMapZoom(2);spCheckMap();
    assert(spFooterAll("surface-guide")==1);
    choice=-1;int best=10000;
    for(unsigned i=0;i<n;i++){
        struct SpChoice c=spChoice(i);
        int dist=mountTestDistance(c.playerX,c.playerY,spGuideX,spGuideY);
        if(!spContains(spVisited,spVisitedCount,c.companion))continue;
        if(dist<best){best=dist;choice=i;}
        assert(!spSame(c.companion,spPlayerOnly));
    }
    assert(choice>=0&&best==0);
    unsigned cursor=core->busRead8(core,spMenu+113);
    for(unsigned i=0;i<n&&cursor!=(unsigned)choice;i++){frames(128,2);frames(0,5);cursor=core->busRead8(core,spMenu+113);}
    assert(cursor==(unsigned)choice&&spMenuActive());struct SpChoice chosen=spChoice(cursor);
    struct SpFootCell personal[48];unsigned count=spReadFootprint(spBirth,personal);
    assert(spFootFind(personal,count,spPlayerOnly.x,spPlayerOnly.y)<0);
    spGuidePins(&selected);shot("build/atlas-emulator/spatial-guide-personal-after.ppm");
    unsigned resident=0,gen=0;int ax,ay;assert(spNativeKey(spBirth,&resident,&gen,&ax,&ay,true)>=0);
    int sourceX,sourceY;mountTestWorld(&sourceX,&sourceY);assert(mtPoints()==3);
    unsigned departure=elapsedFrames;
    spArrivalTarget=chosen.companion;spObserveArrival=true;spGuideArrival=false;
    frames(1,2);frames(0,2);settle();
    for(unsigned w=0;w<260&&!spArrived;w++)frames(0,1);
    assert(!spMenuActive()&&spArrived&&spArrivalResident==resident&&spArrivalGeneration!=gen);
    mountTestWorld(&bx,&by);assert(bx==chosen.playerX&&by==chosen.playerY&&skDry(bx,by,NULL));
    unsigned transportFrames=elapsedFrames-departure;
    assert(!core->busRead8(core,skMount+17)&&!core->busRead8(core,skPin)&&!core->busRead16(core,layerBreath));
    spGuidePins(&selected);assert(!mapHistoryCount(&selected,ATLAS_DISCOVERY_UNDERWATER));
    spWaitVisual(resident,bx,by);
    if(bx==spGuideX&&by==spGuideY){
        cueWait(ATLAS_MAP_CUE_ARRIVAL);pinCueText("Pin reached!","build/atlas-emulator/spatial-guide-arrival.ppm");assert(spGuideArrival);
    }else{
        assert(!spGuideArrival);frames(4,2);frames(0,2);spGuideSnapshot(cue,sizeof cue);
        printf("PASS Xatu safely arrived adjacent/off-guide: residual field cue %s\n",cue);
        shot("build/atlas-emulator/spatial-guide-arrival.ppm");
    }
    printf("PASS same original Xatu transported to witnessed plan, source=%d,%d player arrival=%d,%d guide=%d,%d remaining tiles=%u native transition=%u display frames\n",sourceX,sourceY,bx,by,spGuideX,spGuideY,mountTestDistance(bx,by,spGuideX,spGuideY),transportFrames);
    // Compare one authentic local alternative after arriving: ordinary
    // segmented steps back to departure, then to the exact same arrival
    // cell. NPC traffic, rests and turns vary; not a matched speed claim.
    spTrackWalk=true;spWalkLastX=bx;spWalkLastY=by;spWalkSteps=0;unsigned start=elapsedFrames;
    assert(spWalkTo(sourceX,sourceY,75));unsigned back=elapsedFrames-start,backSteps=spWalkSteps;
    mountTestWorld(&px,&py);assert(px==sourceX&&py==sourceY);
    spWalkSteps=0;start=elapsedFrames;spGuideArrival=false;
    assert(spWalkTo(bx,by,75));unsigned forward=elapsedFrames-start,forwardSteps=spWalkSteps;
    spTrackWalk=false;mountTestWorld(&px,&py);assert(px==bx&&py==by);spGuidePins(&selected);
    printf("PASS actual dry walking alternative, same endpoints: return=%u steps/%u display, forward=%u steps/%u display (segmented controller, not optimal speed); teleport=%u display\n",backSteps,back,forwardSteps,forward,transportFrames);
    if(bx!=spGuideX||by!=spGuideY){assert(spWalkTo(spGuideX,spGuideY,40));mountTestWorld(&bx,&by);assert(bx==spGuideX&&by==spGuideY);}
    if(pinCueKind()!=ATLAS_MAP_CUE_ARRIVAL){frames(4,2);frames(0,2);}
    cueWait(ATLAS_MAP_CUE_ARRIVAL);pinCueText("Pin reached!","build/atlas-emulator/spatial-guide-walked-arrival.ppm");
    spGuidePins(&selected);spResetPhase=true;featureColdContinue(0);spatialObserveFrames=false;
    spGuidePins(&selected);mountTestWorld(&px,&py);assert(px==spGuideX&&py==spGuideY&&spResetSeen&&!mtPoints());
    cueWait(ATLAS_MAP_CUE_ARRIVAL);pinCueText("Pin reached!","build/atlas-emulator/spatial-guide-continue.ppm");
    puts("PASS personal Xatu memory resets cold while permanent Guide/Remember/layer pins and actual arrival survive");return 0;
}
static int transportSpatialTour(void)
{
    spGuideMode=getenv("ATLAS_SPATIAL_GUIDE")!=NULL;
    assert(core->busRead32(core,symbol("gAtlasWorldSeed"))==1704718496u);
    assert(!core->busRead8(core,symbol("sAtlasHabitatFixtureMode")));
    assert(core->busRead16(core,symbol("sAtlasGenerationVersion"))==54);
    skBirth=spBirth;sMountTestKey=spBirth;
    layerRoam=symbol("sRoam");layerAttached=symbol("sAttached");
    layerBreath=symbol("sBreath");layerFault=symbol("sLayerFault");
    layerMap=symbol("gBackupMapLayout");layerUpdating=symbol("sWildlifeUpdating");
    layerCamera=symbol("sAtlasCameraUpdating");
    rivalryMapX=symbol("sMapX");rivalryMapY=symbol("sMapY");
    mtSave=symbol("gSaveBlock1Ptr");mtAvatar=symbol("gPlayerAvatar");mtBrain=symbol("sWild");
    skMount=symbol("sMount");skPin=symbol("sMountedResident");
    spMemory=symbol("sSpatialMemory");spFootprint=symbol("sSpatialFootprint");spMenu=symbol("sSpatial");spViewAddr=symbol("sSpatialView");
    spMain=symbol("gMain");spOverworld=symbol("CB2_Overworld")|1u;
    uint32_t geo=symbol("gAtlasGeoResult");
    trInit();for(unsigned i=0;i<5;i++)assert(gvGeo(43));
    assert(core->busRead32(core,geo)==25464308u&&core->busRead32(core,geo+4)==3617524u);
    spInitialCount=spReadMemory(spBirth,spInitial);
    spFootInitialCount=spReadFootprint(spBirth,spFootInitial);
    spatialObserveFrames=true;
    // The admission scan is relative to the trainer. Approach the real birth
    // from its east shoulder, rather than relying on a particular idle-frame
    // ordering to hand the third native actor slot to this individual.
    assert(spWalkTo(25464315,3617517,60));
    spWaitMemory();
    assert(spWitnessedCurrent()&&spMemorySamples);
    printf("PASS actual Xatu walked to new personally remembered dry destination; initial=%u settled positions=%u new memory slots=%u witnessed retained=%u\n",
        spInitialCount,spVisitedCount,spNewCount,spWitnessedCurrent());
    shot("build/atlas-emulator/transport-spatial-witness.ppm");

    // A deliberately visited player-only coordinate, outside all three
    // forecast Xatu natal neighborhoods, is not granted as Xatu memory.
    const struct SpPlace playerOnly=spPlayerOnly;
    assert(spWalkTo(playerOnly.x,playerOnly.y,65));
    struct SpPlace check[4];unsigned checked=spReadMemory(spBirth,check);
    assert(checked>0&&!spContains(check,checked,playerOnly)&&!spContains(spVisited,spVisitedCount,playerOnly));
    struct AtlasSaveState explore;mapSnapshot(&explore);
    assert(mapExactSurfaceAt(&explore,playerOnly.x,playerOnly.y));
    spFootWitnesses();
    printf("PASS player-only explored exact journal tile %d,%d did not grant Xatu destination or footprint memory\n",playerOnly.x,playerOnly.y);

    // The journal-only detour leaves the actor beyond the loaded edge on
    // some native schedules. Walk back into its actual neighborhood first.
    assert(spWalkTo(25464314,3617518,40));
    int slot=skApproach(280,true);
    if(slot<0){fprintf(stderr,"Natural Xatu quiet approach unobserved\n");return 3;}
    assert(!mtPoints()&&!spMenuActive());
    struct ActorView native=actors();int px,py;mountTestWorld(&px,&py);
    assert(mountTestDistance(px,py,huntX(native.x[slot]),huntY(native.y[slot]))==3);
    frames(257,2);frames(0,15);
    assert(!mtTrustEntry()&&!mtPoints()&&!spMenuActive()&&!core->busRead8(core,skMount+17));
    puts("PASS Xatu R+A from three tiles cannot authorize spatial transport");
    for(unsigned g=1;g<=3;g++){
        bool earned=false;
        for(unsigned attempt=0;attempt<8&&!earned;attempt++){
            skWithdraw();mtWaitCooldown();slot=skApproach(250,true);
            if(slot<0)continue;
            assert(mtPoints()==g-1);
            native=actors();mountTestWorld(&px,&py);
            assert(mountTestDistance(px,py,huntX(native.x[slot]),huntY(native.y[slot]))==3);
            frames(1,2);frames(0,12);
            printf("Xatu quiet greeting %u attempt %u points=%u\n",g,attempt,mtPoints());
            earned=mtPoints()==g;
        }
        if(!earned){fprintf(stderr,"Natural Xatu greeting %u unobserved\n",g);return 3;}
        if(g==1){
            mtWaitCooldown();slot=skApproach(240,false);
            if(slot<0){fprintf(stderr,"Natural untrusted Xatu adjacent approach unobserved\n");return 3;}
            native=actors();mountTestWorld(&px,&py);
            assert(mountTestDistance(px,py,huntX(native.x[slot]),huntY(native.y[slot]))==1);
            frames(257,2);frames(0,15);
            assert(mtPoints()==1&&!spMenuActive()&&!core->busRead8(core,skMount+17));
            puts("PASS adjacent one-point Xatu refuses spatial selector and does not earn consent");
        }
    }
    if(!spOpenMenu(true)){fprintf(stderr,"Natural Xatu did not open safe menu\n");return 3;}
    if(spGuideMode)return spGuidedExpedition();
    unsigned n=spCheckMenu(),cursor=core->busRead8(core,spMenu+113);
    spFootWitnesses();spAreaWitnesses();spCheckMap();
    shot("build/atlas-emulator/transport-spatial-map-overview.ppm");
    struct AtlasSaveState mapBefore,mapAfter;mapSnapshot(&mapBefore);
    unsigned char frozenMemory[396],frozenFootprint[1424],afterMemory[396],afterFootprint[1424];
    bytes(spMemory,frozenMemory,sizeof(frozenMemory));bytes(spFootprint,frozenFootprint,sizeof(frozenFootprint));
    spMapZoom(1);shot("build/atlas-emulator/transport-spatial-map-local.ppm");
    spMapZoom(2);
    frames(16,2);frames(0,5);assert(core->busRead8(core,spMenu+113)==(cursor+1)%n);
    spCheckMenu();spCheckMap();
    shot("build/atlas-emulator/transport-spatial-map-detail.ppm");
    frames(32,2);frames(0,5);assert(core->busRead8(core,spMenu+113)==cursor);
    spMapZoom(0);
    mapSnapshot(&mapAfter);bytes(spMemory,afterMemory,sizeof(afterMemory));bytes(spFootprint,afterFootprint,sizeof(afterFootprint));
    assert(!memcmp(&mapBefore,&mapAfter,sizeof(mapBefore))&&!memcmp(frozenMemory,afterMemory,sizeof(frozenMemory))&&!memcmp(frozenFootprint,afterFootprint,sizeof(frozenFootprint)));
    assert(spBlackWitness&&spFadedWitness);
    printf("PASS native overview/local/detail zoom, D-pad safe pin selection (%u available), exact player journal and personal memory read-only\n",n);
    struct LayerView live=observeLayers();
    unsigned resident=layerFind(&live,spBirth);
    assert(resident&&mountTestTarget(&live)>=0&&mtPoints()==3);
    unsigned other=layerFind(&live,spPeer);
    if(other){
        assert(other!=resident);
        struct SpPlace peerMem[4];unsigned peerCount=spReadMemory(spPeer,peerMem);
        for(unsigned i=0;i<n;i++)assert(!spContains(peerMem,peerCount,spChoice(i).companion));
        sMountTestKey=spPeer;assert(!mtPoints());sMountTestKey=spBirth;
        printf("PASS independent same-species tracks %u/%u: other memory records=%u, no menu destination or consent leakage\n",resident,other,peerCount);
    }
    mountTestWorld(&px,&py);
    shot("build/atlas-emulator/transport-spatial-menu.ppm");
    // B is a genuine cancel; UI never mutates source position or trust.
    frames(2,2);frames(0,15);assert(!spMenuActive());
    settle();int bx,by;mountTestWorld(&bx,&by);
    assert(px==bx&&py==by&&mtPoints()==3&&!core->busRead8(core,skMount+17));
    live=observeLayers();assert(layerFind(&live,spBirth)==resident);
    spWaitVisual(resident,bx,by);shot("build/atlas-emulator/transport-spatial-cancel.ppm");
    puts("PASS B cancels individual transport selector without moving player or consuming trust");
    uint32_t pb=symbol("sSpatialPaletteBackup"),pu=symbol("gPlttBufferUnfaded")+13*32,pf=symbol("gPlttBufferFaded")+13*32;
    for(unsigned i=0;i<16;i++){
        assert(core->busRead16(core,pb+2*i)==core->busRead16(core,pu+2*i));
        assert(core->busRead16(core,pb+32+2*i)==core->busRead16(core,pf+2*i));
        assert(core->busRead16(core,pf+2*i)==core->busRead16(core,0x05000000+13*32+2*i));
    }
    puts("PASS exact prior palette bank13 restored to unfaded, faded and physical palette RAM after native B cancel");


    assert(spOpenMenu(true));n=spCheckMenu();cursor=core->busRead8(core,spMenu+113);
    spCheckMap();
    int selected=-1;
    for(unsigned i=0;i<n;i++){
        struct SpChoice c=spChoice(i);
        if(!spContains(spVisited,spVisitedCount,c.companion))continue;
        if(selected<0||spContains(spNew,spNewCount,c.companion))selected=i;
    }
    assert(selected>=0);
    // Explicit D-pad selection only; menu records may not be mutated by test.
    for(unsigned i=0;i<n&&cursor!=(unsigned)selected;i++){
        frames(128,2);frames(0,5);cursor=core->busRead8(core,spMenu+113);
    }
    assert(cursor==(unsigned)selected&&spMenuActive());
    spMapZoom(2);
    struct SpChoice chosen=spChoice(cursor);
    assert(spContains(spVisited,spVisitedCount,chosen.companion));
    bool wasNew=spContains(spNew,spNewCount,chosen.companion);
    bool decayed=false;
    for(unsigned i=0;i<spNewCount;i++)if(spSame(spNew[i],chosen.companion)&&spNew[i].visits==chosen.companion.visits){
        decayed=chosen.companion.strength<spNew[i].strength;
        if(decayed)printf("PASS actual memory strength decayed %u to %u over ordinary active field ticks without extra visits\n",
            spNew[i].strength,chosen.companion.strength);
    }
    assert(decayed);
    mountTestWorld(&px,&py);
    assert(px!=chosen.playerX||py!=chosen.playerY);
    unsigned oldResid=0,oldGeneration=0;int ax,ay;
    assert(spNativeKey(spBirth,&oldResid,&oldGeneration,&ax,&ay,true)>=0&&oldResid==resident);
    assert(mountTestDistance(ax,ay,chosen.companion.x,chosen.companion.y)>2);
    assert(spDeparted(spBirth,chosen.companion.index));
    struct SpFootCell beforeFoot[48];unsigned beforeCount=spReadFootprint(spBirth,beforeFoot);
    int beforeIndex=spFootFind(beforeFoot,beforeCount,chosen.companion.x,chosen.companion.y);
    assert(beforeIndex>=0&&beforeFoot[beforeIndex].strength>=2);
    struct SpFootCell chosenFoot=beforeFoot[beforeIndex];
    shot("build/atlas-emulator/transport-spatial-destination.ppm");

    // Capture exact same-key admission at the remembered companion tile.
    // The player's adjacent pad comes directly from the published UI row.
    spArrivalTarget=chosen.companion;spObserveArrival=true;
    frames(1,2);frames(0,2);
    settle();
    for(unsigned w=0;w<160&&!spArrived;w++)frames(0,1);
    assert(!spMenuActive()&&spArrived&&spArrivalResident==resident&&spArrivalGeneration!=oldGeneration);
    mountTestWorld(&bx,&by);
    assert(bx==chosen.playerX&&by==chosen.playerY&&mountTestDistance(bx,by,chosen.companion.x,chosen.companion.y)==1);
    assert(skDry(bx,by,NULL)&&skDry(chosen.companion.x,chosen.companion.y,NULL));
    assert(!core->busRead8(core,skMount+17)&&!core->busRead8(core,skPin)&&!core->busRead16(core,layerBreath));
    live=observeLayers();assert(layerFind(&live,spBirth)==resident&&mountTestTarget(&live)>=0);
    spWaitVisual(resident,bx,by);
    bool reinforced=false;
    for(unsigned f=0;f<16&&!reinforced;f++){
        struct SpPlace returned[4];unsigned returnedCount=spReadMemory(spBirth,returned);
        for(unsigned i=0;i<returnedCount;i++)if(spSame(returned[i],chosen.companion)&&returned[i].visits!=chosen.companion.visits){
            unsigned strength=chosen.companion.strength+4;
            if(strength>15)strength=15;
            assert(returned[i].visits==chosen.companion.visits+1&&returned[i].strength==strength);
            assert(!spDeparted(spBirth,returned[i].index));
            printf("PASS native return reinforces genuinely departed place strength %u→%u visits %u→%u after %u neutral frames\n",
                chosen.companion.strength,returned[i].strength,chosen.companion.visits,returned[i].visits,f);
            reinforced=true;
        }
        if(!reinforced){frames(0,1);int x,y;mountTestWorld(&x,&y);assert(x==bx&&y==by);}
    }
    assert(reinforced);
    struct SpFootCell afterFoot[48];unsigned afterCount=spReadFootprint(spBirth,afterFoot);
    int afterIndex=spFootFind(afterFoot,afterCount,chosen.companion.x,chosen.companion.y);
    assert(afterIndex>=0);
    unsigned expectedFootStrength=chosenFoot.strength+4;
    if(expectedFootStrength>15)expectedFootStrength=15;
    assert(afterFoot[afterIndex].strength==expectedFootStrength&&
        afterFoot[afterIndex].visits==chosenFoot.visits+1);
    printf("PASS native return also reinforces exact faded footprint cell strength %u→%u visits %u→%u\n",
        chosenFoot.strength,afterFoot[afterIndex].strength,chosenFoot.visits,afterFoot[afterIndex].visits);
    shot("build/atlas-emulator/transport-spatial-arrival.ppm");
    printf("PASS native spatial transport landed at shown player pad %d,%d; exact Xatu resident %u on observed remembered tile %d,%d, new witness=%u, generations %u→%u\n",
        bx,by,resident,chosen.companion.x,chosen.companion.y,wasNew,oldGeneration,spArrivalGeneration);
    // Native reload may still own the field for a few displays even after
    // the settled same-key publication. Allow ordinary neutral recovery,
    // then one real adjacent request. A roaming animal may subsequently
    // decline; the independently observed exact +4 return remains proven.
    frames(0,45);mtWaitCooldown();
    int returnSlot=skApproach(60,false);
    if(returnSlot>=0){
        frames(257,2);frames(0,12);
        if(spMenuActive()){
            spCheckMap();spMapZoom(2);
            assert(spFullWitness);
            shot("build/atlas-emulator/transport-spatial-map-reinforced.ppm");
            mountTestWorld(&px,&py);frames(2,2);frames(0,15);settle();mountTestWorld(&bx,&by);
            assert(!spMenuActive()&&bx==px&&by==py&&mtPoints()==3);
            puts("PASS actual return-reinforced bright personal memory remains visible in reopened map");
        }else puts("NOTE same Xatu declined optional post-arrival map request after exact reinforcement");
    }else puts("NOTE optional post-arrival approach did not reach calm adjacency in 60 attempts");
    mountTestWorld(&bx,&by);
    // Ordinary D-pad is restored, not trapped in menu or a mount state.
    bool walked=false;
    for(int d=1;d<=4&&!walked;d++){
        int nx=bx+mtDx[d],ny=by+mtDy[d];
        if(skDry(nx,ny,NULL)&&!skOccupied(nx,ny))walked=mountTestRideStep(d,bx,by);
    }
    assert(walked);mountTestWorld(&bx,&by);
    assert(!spMenuActive()&&!core->busRead8(core,skMount+17));
    // One ordinary step separates the adjacent sprites so the actual
    // same-key partner can be seen rather than hidden behind the trainer.
    spWaitVisual(resident,bx,by);
    shot("build/atlas-emulator/transport-spatial-arrival-visible.ppm");
    struct AtlasSaveState playerMap;mapSnapshot(&playerMap);
    assert(mapExactSurfaceAt(&playerMap,playerOnly.x,playerOnly.y));
    mapOpen(ATLAS_DISCOVERY_SURFACE);mapZoom(0);
    assert(mapExactColors()>0);
    shot("build/atlas-emulator/transport-spatial-player-map.ppm");
    mapSnapshot(&playerMap);assert(mapExactSurfaceAt(&playerMap,playerOnly.x,playerOnly.y));
    mapClose();mountTestWorld(&px,&py);assert(px==bx&&py==by);
    puts("PASS ordinary permanent player atlas independently retains player-only exploration");
    // Walk beyond the personal-journal landmark: at its boundary this actor
    // can still legitimately remain alive on the same native roster.
    const int cullX=25464326,cullY=3617515;
    assert(spWalkTo(playerOnly.x,playerOnly.y,65)&&spWalkTo(cullX,cullY,45));
    unsigned aid,agen;int ax2,ay2;
    for(unsigned f=0;f<180&&spNativeKey(spBirth,&aid,&agen,&ax2,&ay2,false)>=0;f++)frames(0,1);
    assert(spNativeKey(spBirth,&aid,&agen,&ax2,&ay2,false)<0);
    struct SpFootCell decay[48];unsigned dn=spReadFootprint(spBirth,decay);int weak=-1;
    for(unsigned i=0;i<dn;i++)if(decay[i].strength==3){weak=i;break;}
    assert(weak>=0);struct SpFootCell old=decay[weak];unsigned stage=3;
    printf("Actual cull aging start %d,%d strength=%u visits=%u clock=%u\n",old.x,old.y,old.strength,old.visits,core->busRead16(core,spFootprint+854));
    struct SpArea anchors[3];unsigned initial[3],rolls[3]={0},last[3];
    for(unsigned t=0;t<3;t++){
        struct SpArea aa[6];assert(spReadAreas(t,aa)>0);
        anchors[t]=aa[0];initial[t]=aa[0].power;last[t]=core->busRead16(core,spFootprint+1416+2*t);
    }
    // Follow each real regional clock all the way to zero. The intervals
    // are active field ticks, not host time or artificial clock advances.
    const unsigned limit=16u*28800u+1200u;
    for(unsigned f=0;f<limit&&(stage||rolls[0]<initial[0]||rolls[1]<initial[1]||rolls[2]<initial[2]);f++){
        frames(0,1);assert(spNativeKey(spBirth,&aid,&agen,&ax2,&ay2,false)<0);
        for(unsigned t=0;t<3;t++) {
            unsigned clock=core->busRead16(core,spFootprint+1416+2*t);
            if(clock<last[t]){
                rolls[t]++;unsigned expected=initial[t]>rolls[t]?initial[t]-rolls[t]:0;
                struct SpArea aa[6];unsigned count=spReadAreas(t,aa),got=0;
                for(unsigned i=0;i<count;i++)if(aa[i].x==anchors[t].x&&aa[i].y==anchors[t].y){
                    got=aa[i].power;assert(aa[i].visits==anchors[t].visits);
                }
                assert(got==expected);
                if(rolls[t]<=initial[t])printf("PASS natural %d-area decay at field frame %u, strength=%u\n",anchors[t].side,f+1,got);
            }
            last[t]=clock;
        }
        if(!stage)continue;
        dn=spReadFootprint(spBirth,decay);weak=spFootFind(decay,dn,old.x,old.y);
        unsigned current=weak<0?0:decay[weak].strength;
        if(current!=stage){
            assert(current+1==stage&&(weak<0||decay[weak].visits==old.visits));
            printf("PASS actual cull memory decay %u->%u after %u ordinary field frames, clock=%u\n",stage,current,f+1,core->busRead16(core,spFootprint+854));
            stage=current;
        }
    }
    for(unsigned t=0;t<3;t++)assert(initial[t]&&rolls[t]>=initial[t]);
    puts("PASS all three personally remembered area outlines faded to gray then disappeared on their independent ordinary clocks");
    assert(!stage);mountTestWorld(&bx,&by);assert(bx==cullX&&by==cullY);
    puts("PASS exact Xatu footprint gray to forgotten under ordinary active field ticks while native actor culled");

    spResetPhase=true;
    featureColdContinue(0);
    spatialObserveFrames=false;
    mountTestWorld(&px,&py);
    assert(px==bx&&py==by&&spResetSeen&&!spMenuActive()&&!core->busRead8(core,skMount+17)&&!mtPoints());
    puts("PASS normal walking, native save/cold Continue, transient Xatu memory and consent reset");
    return 0;
}
