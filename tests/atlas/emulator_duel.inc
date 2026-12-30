#include "../../include/constants/moves.h"
#include "../../include/atlas_dodge_motion.h"
/* Deterministic debugger-controlled native combat lifecycle qualification.
 *
 * Keep the historical real-key duelTour unchanged: its old exact species/slot,
 * dodge/counter/interrupt schedule is a stronger and distinct contract. This
 * controlled tour chooses actual admitted Geodude and a real, visible flower,
 * arranges the participants using the existing object-movement functions,
 * requests one native AtlasCombat_Begin, and then OBSERVES ordinary field
 * frames. It cannot fabricate windups, attacks, wounds, retreat or healing.
 * The wrapper substitutes only the disposable ROM's habitat pools. No player
 * save, actor identity, friendship, HP, combat phase or result is written.
 */
struct DuelFixtureSpot { int x, y, sx, sy, thirdX, thirdY, swap; };
static const uint8_t duelFace[4]={4,1,3,2};
static uint32_t duelFixtureMap(void)
{
    uint32_t layout=symbol("gBackupMapLayout");
    assert(core->busRead32(core,layout)==35 && core->busRead32(core,layout+4)==34);
    return core->busRead32(core,layout+8);
}
static unsigned duelFixtureTile(uint32_t map,int x,int y)
{
    assert(x>=0 && x<35 && y>=0 && y<34);
    return core->busRead16(core,map+2*(35*y+x));
}
static int duelFixtureDry(uint32_t map,int x,int y)
{
    if(x<0 || x>=35 || y<0 || y>=34)return 0;
    unsigned entry=duelFixtureTile(map,x,y),id=entry&1023;
    return !(entry&0x0c00) && !(id>=512 && id<887) && !(id>=288 && id<=291)
        && id!=382 && id!=383 && (entry>>12)==3;
}
static int duelFixtureFlower(unsigned entry)
{
    unsigned id=entry&1023;
    return !(entry&0x0c00) && ((id>=378 && id<382) || id==1022 || id==1023);
}
static int duelFixtureInRange(uint32_t obj,int x,int y)
{
    int ix=(int16_t)core->busRead16(core,obj+0x0c),iy=(int16_t)core->busRead16(core,obj+0x0e);
    unsigned range=core->busRead8(core,obj+0x19),rx=range&15,ry=range>>4;
    return (!rx || abs(x-ix)<=(int)rx) && (!ry || abs(y-iy)<=(int)ry);
}
static int duelFixtureRangeMargin(uint32_t obj,int x,int y)
{
    return duelFixtureInRange(obj,x,y) && duelFixtureInRange(obj,x+1,y)
        && duelFixtureInRange(obj,x-1,y) && duelFixtureInRange(obj,x,y+1)
        && duelFixtureInRange(obj,x,y-1);
}
static int duelFixtureSpot(struct DuelFixtureSpot *spot,const struct ActorView *v,const unsigned pair[2])
{
    uint32_t save=core->busRead32(core,symbol("gSaveBlock1Ptr")),map=duelFixtureMap();
    int px=(int16_t)core->busRead16(core,save)+7,py=(int16_t)core->busRead16(core,save+2)+7;
    int best=-10000;
    uint32_t obj[2]={fixtureObject(pair[0]),fixtureObject(pair[1])},third=0;
    for(unsigned i=0;i<3;i++)if((v->mask&(1u<<i)) && i!=pair[0] && i!=pair[1])third=fixtureObject(i);
    for(int y=py-4;y<=py+4;y++)for(int x=px-5;x<=px+5;x++)
    {
        if(x<3 || x>=32 || y<3 || y>=31 || !duelFixtureDry(map,x,y)
           || !duelFixtureFlower(duelFixtureTile(map,x,y))) continue;
        for(unsigned axis=0;axis<2;axis++)
        {
            int sx=axis?0:1,sy=axis?1:0,rx=3*sx+2*sy,ry=2*sx+3*sy;
            if(abs(px-x)<=rx && abs(py-y)<=ry)continue; // never obstruct active lanes
            // Both participants, their initial sidesteps and normal withdrawal
            // must fit within the actual native collision/map window.
            if(abs(x-px)+rx>8 || abs(y-py)+ry>6)continue;
            unsigned clear=1,room=0;
            // Require a five-tile cardinal lane and room for a dodge on
            // either side of each starting actor. Favor more adjacent open
            // terrain without demanding an entirely bare rectangle.
            for(int d=-2;d<=2;d++)
                clear &= duelFixtureDry(map,x+d*sx,y+d*sy);
            for(int side=-1;side<=1;side+=2)
            {
                clear &= duelFixtureDry(map,x+3*side*sx,y+3*side*sy);
                clear &= duelFixtureDry(map,x+side*sx+sy,y+side*sy+sx);
                clear &= duelFixtureDry(map,x+side*sx-sy,y+side*sy-sx);
            }
            if(!clear)continue;
            // A native actor is restricted by its immutable spawn origin
            // plus movement range (not merely current tile collision).
            // Try both role assignments without editing those limits.
            int swap=-1;
            for(unsigned reverse=0;reverse<2;reverse++)
                if(duelFixtureRangeMargin(obj[reverse],x-sx,y-sy)
                   && duelFixtureRangeMargin(obj[reverse^1],x+sx,y+sy))
                    {swap=reverse;break;}
            if(swap<0)continue;
            for(int j=-ry;j<=ry;j++)for(int i=-rx;i<=rx;i++)
                room+=duelFixtureDry(map,x+i,y+j);
            int thirdX=-1,thirdY=-1,far=0;
            for(int ty=py-4;ty<=py+4;ty++)for(int tx=px-6;tx<=px+6;tx++)
            {
                int d=abs(tx-x)+abs(ty-y);
                // Optional comparison framing only; both versions get the
                // same legal staging. Never write the witness's reaction.
                if(getenv("ATLAS_BYSTANDER_SCENE") && (ty<py || ty>py+2 || tx>=px))continue;
                if(getenv("ATLAS_CLASH_FEED_PROOF")) {
                    // A healthy natural timid bystander approaches the
                    // real flower from a perpendicular clear lane.
                    if (!third || d<2 || d>4 || (tx-x)*sx+(ty-y)*sy || d<=far
                        || abs(tx-px)+abs(ty-py)<4 || !duelFixtureDry(map,tx,ty)
                        || !duelFixtureRangeMargin(third,tx,ty)) continue;
                    int ux=(tx>x)-(tx<x),uy=(ty>y)-(ty<y);
                    int clear=duelFixtureDry(map,tx+ux,ty+uy);
                    for(int r=1;r<d;r++) clear &= duelFixtureDry(map,tx-ux*r,ty-uy*r);
                    if(!clear)continue;
                    thirdX=tx;thirdY=ty;far=d;continue;
                }
                if(d<=5 || d<=far || (tx==px && ty==py)
                   || abs(tx-px)+abs(ty-py)<3 || !duelFixtureDry(map,tx,ty)
                   || (third&&!duelFixtureInRange(third,tx,ty)))continue;
                thirdX=tx;thirdY=ty;far=d;
            }
            if(third && thirdX<0)continue;
            int score=3*room-abs(x-px)-2*abs(y-py)+far;
            if(score<=best)continue;
            *spot=(struct DuelFixtureSpot){x,y,sx,sy,thirdX,thirdY,swap};best=score;
        }
    }
    return best>-10000;
}
static unsigned duelFixtureHP(uint32_t wounds,const uint8_t key[16])
{
    for(unsigned n=0;n<6;n++)
    {
        uint8_t actual[16];uint32_t w=wounds+24*n;
        bytes(w,actual,sizeof actual);
        if(!memcmp(key,actual,sizeof actual))return core->busRead8(core,w+16);
    }
    return ATLAS_FIELD_MAX_HP;
}
static int duelFixturePairs(const struct ActorView *v,unsigned pair[2],uint32_t brains,uint32_t wounds,int mixed,unsigned shooter)
{
    unsigned eligible[3],count=0;
    unsigned opponent=getenv("ATLAS_LEARNED_MOVE")?SPECIES_BIDOOF:SPECIES_ZIGZAGOON;
    if((mixed || getenv("ATLAS_CLASH_FEED_PROOF")) && v->mask!=7)return 0;
    for(unsigned slot=0;slot<3;slot++)
    {
        unsigned species=core->busRead16(core,rosterAddr+28*slot+12);
        if(!(v->mask&(1u<<slot)) || (species!=shooter && !(mixed && species==opponent)))
            continue;
        uint32_t obj=fixtureObject(slot);
        if((core->busRead8(core,obj)&0x42) || (core->busRead8(core,obj+1)&1)
           || core->busRead32(core,brains+28*slot)!=v->generation[slot]
           || core->busRead8(core,brains+28*slot+22))continue;
        uint8_t key[16];bytes(rosterAddr+28*slot,key,sizeof key);
        if(duelFixtureHP(wounds,key)!=ATLAS_FIELD_MAX_HP)continue;
        eligible[count++]=slot;
    }
    if(count<2)return 0;
    // Prefer two native non-bold temperaments: this makes an ordinary
    // conscious injury/withdrawal more likely than a committed gray hit.
    // Neither temperament nor any HP is edited.
    unsigned best=0;
    for(unsigned i=0;i<count;i++)for(unsigned j=i+1;j<count;j++)
    {
        unsigned a=eligible[i],b=eligible[j];
        if(mixed && !getenv("ATLAS_FIELD_MIRROR") && core->busRead16(core,rosterAddr+28*a+12)==core->busRead16(core,rosterAddr+28*b+12))continue;
        if(getenv("ATLAS_CLASH_FEED_PROOF")) {
            unsigned w=3-a-b;uint8_t key[16];bytes(rosterAddr+28*w,key,16);
            if(core->busRead8(core,brains+28*w+23)!=0 ||
               core->busRead8(core,brains+28*w+22) || duelFixtureHP(wounds,key)!=ATLAS_FIELD_MAX_HP)continue;
        }
        unsigned t=core->busRead8(core,brains+28*a+23),u=core->busRead8(core,brains+28*b+23);
        assert(t<=2 && u<=2);
        unsigned score=1+2*(t!=2)+2*(u!=2)+(t==1)+(u==1);
        if(score>best){best=score;pair[0]=a;pair[1]=b;}
    }
    if(!best)return 0;
    // Only relocate a third actor at an actually stationary native boundary.
    for(unsigned i=0;i<3;i++)if((v->mask&(1u<<i)) && i!=pair[0] && i!=pair[1])
    {
        uint32_t obj=fixtureObject(i);
        if((core->busRead8(core,obj)&0x42) || (core->busRead8(core,obj+1)&1))return 0;
    }
    return 1;
}
static void duelFixtureWalkTo(uint32_t savePointer,int tx,int ty)
{
    layerMap=symbol("gBackupMapLayout");rivalryMapX=symbol("sMapX");rivalryMapY=symbol("sMapY");
    for(unsigned attempt=0;attempt<160;attempt++)
    {
        uint32_t save=core->busRead32(core,savePointer);
        int x=huntX((int16_t)core->busRead16(core,save)+7);
        int y=huntY((int16_t)core->busRead16(core,save+2)+7);
        int d=abs(huntDelta(x,tx))+abs(y-ty);
        if(d<=1)break;
        unsigned key=huntRouteKey(save,tx,ty);
        if(!key)break;
        frames(d>20?key|2:key,d>20?8:16);frames(0,24);
    }
    frames(0,60);
}
static void arenaCapture(const char *dir,unsigned frame)
{
    if(dir && frame<640) {
        char path[512];int n=snprintf(path,sizeof path,"%s/f%04u.ppm",dir,frame);
        assert(n>0 && (unsigned)n<sizeof path);shot(path);
    }
}
/* Require actual, visible hardware OBJ and both 4bpp tiles in VRAM; a
 * software callback or a queued tile number is not evidence of rendering. */
static int duelRendered(uint32_t sprite,unsigned image,uint32_t pixelsAddr)
{
    if(core->busRead8(core,sprite+0x3e)&4)return 0;
    unsigned attr=core->busRead16(core,sprite+4),tile=attr&1023;
    int present=0;
    for(unsigned n=0;n<128;n++) {
        uint32_t oam=0x07000000+8*n;
        unsigned a0=core->busRead16(core,oam),a1=core->busRead16(core,oam+2);
        if(!(a0&0x0200) && (a0>>14)==1 && (a1>>14)==0
            && core->busRead16(core,oam+4)==attr) {present=1;break;}
    }
    if(!present)return 0;
    for(unsigned n=0;n<64;n+=4)
        if(core->busRead32(core,0x06010000+32*tile+n)!=core->busRead32(core,pixelsAddr+64*image+n))return 0;
    return 1;
}
/* Return the actual cel in the OBJ engine, not the desired bank pointer.
 * Match an enabled 32x32 OAM entry and all 512 bytes in character VRAM. */
static int livingCel(uint32_t sprite,uint32_t artwork,int *x,int *y,int *flip)
{
    unsigned tag=core->busRead16(core,sprite+4),tile=tag&1023;
    for(unsigned o=0;o<128;o++) {
        uint32_t ent=0x07000000+8*o;
        unsigned a=core->busRead16(core,ent),b=core->busRead16(core,ent+2);
        if((a&0x0300)==0x0200 || (a>>14)!=0 || (b>>14)!=2 || core->busRead16(core,ent+4)!=tag)continue;
        *x=b&511;if(*x>=256)*x-=512;
        *y=a&255;if(*y>=160)*y-=256;
        if(*x>=240 || *x<=-32 || *y<=-32)continue;
        *flip=(b>>12)&1;
        uint32_t vram=0x06010000+32*tile;
        for(unsigned cel=0;cel<18;cel++) {
            unsigned n=0;
            for(;n<512;n+=4) if(core->busRead32(core,vram+n)!=core->busRead32(core,artwork+cel*512+n))break;
            if(n==512)return (int)cel;
        }
    }
    return -1;
}
// A cold, post-gameplay lookup audit on the configured native ROM. Compare
// the bounded policy against each FULL actual learnset, including every form
// on the active roster. Counts are eligibility, not playtest witnesses.
static void duelLearnsetCensus(const char *ids)
{
    unsigned speciesCount=0,kinds[3]={0},any=0,maxCycles=0;
    while(ids && *ids) {
        char *end;unsigned sp=strtoul(ids,&end,10);
        assert(end!=ids && sp && (*end==',' || !*end));
        ids=*end?end+1:end;
        uint32_t arg[]={sp};
        unsigned mask=fixtureCall("AtlasField_LearnedMoves",arg,1);
        if(fixtureLastCycles>maxCycles)maxCycles=fixtureLastCycles;
        uint32_t ptr=fixtureCall("GetSpeciesLevelUpLearnset",arg,1);
        assert(ptr>=0x08000000 && ptr<0x0a000000);
        unsigned all=0,n=0;
        for(;n<128;n++) {
            unsigned m=core->busRead16(core,ptr+4*n),level=core->busRead16(core,ptr+4*n+2);
            if(m==0xffff)break;
            if(level<=12)all|=m==MOVE_THUNDER_SHOCK?KNOWS_SPARK:m==MOVE_EMBER?KNOWS_EMBER:
                m==MOVE_RAZOR_LEAF?KNOWS_LEAF:0;
        }
        assert(n<128 && mask==all);
        if(mask)any++;
        for(unsigned bit=0;bit<3;bit++)if(mask&(1u<<bit))kinds[bit]++;
        speciesCount++;
    }
    assert(speciesCount==500 && kinds[0] && kinds[1] && kinds[2]);
    printf("PASS native learnset census: %u/%u residents eligible; Thunder Shock %u, Ember %u, Razor Leaf %u; no truncated early eligibility; worst sampled cold lookup %u ARM cycles\n",
           any,speciesCount,kinds[0],kinds[1],kinds[2],maxCycles);
}
// Optional read-only cycle samples of normal, uninterrupted field ticks.
// mGBA's Thumb PC runs ahead of the executing instruction. Use the same PC
// window for entry and return; do not disable IRQs or inject a tick.
static void exitProfileFrame(unsigned frame)
{
    static uint32_t entry,ret;
    static uint64_t start;
    if(!entry)entry=symbol("AtlasBehavior_Tick");
    core->setKeys(core,0);
    unsigned begin=core->frameCounter(core),steps=0;
    while(core->frameCounter(core)==begin) {
        assert(++steps<400000);
        uint32_t pc=fixtureReadReg("pc");
        if(!ret && pc>=entry && pc<=entry+4) {
            ret=fixtureReadReg("lr")&~1u;start=mTimingGlobalTime(core->timing);
        } else if(ret && pc>=ret && pc<=ret+4) {
            uint64_t cycles=mTimingGlobalTime(core->timing)-start;
            printf("DANGER field tick f=%u cycles=%llu\n",frame,(unsigned long long)cycles);ret=0;
        }
        core->step(core);
    }
    elapsedFrames++;
}
static int firstAidControlledAfterInjury(const uint8_t key[16],unsigned generation);
#include "emulator_health_bar_queue.inc"
static int duelControlledTour(void)
{
    uint32_t duel=symbol("sDuel"),brains=symbol("sWild"),wounds=symbol("sWounds");
    /* ARM apcs-gnu private Retreat (u8,u8) record stride is four bytes. */
    uint32_t patch=symbol("sForage"),retreat=symbol("sRetreat"),bar=symbol("SpriteCB_AtlasHealth");
    uint32_t projectile=symbol("SpriteCB_AtlasShot"),savePointer=symbol("gSaveBlock1Ptr");
    uint32_t updating=symbol("sWildlifeUpdating"),camera=symbol("sAtlasCameraUpdating");
    int watchDanger=getenv("ATLAS_DANGER_PROOF")!=NULL;
    int water=getenv("ATLAS_WATER_MOTION")!=NULL;
    int closePair=getenv("ATLAS_CLOSE_FOOTWORK")!=NULL;
    unsigned wanted=getenv("ATLAS_LEARNED_MOVE")?strtoul(getenv("ATLAS_LEARNED_MOVE"),NULL,10):0;
    unsigned shooter=wanted==FIELD_THUNDER_SHOCK?SPECIES_MAREEP:wanted==FIELD_EMBER?SPECIES_TORKOAL:
        wanted==FIELD_RAZOR_LEAF?SPECIES_CHIKORITA:water?SPECIES_WINGULL:closePair?SPECIES_PIKACHU:SPECIES_GEODUDE;
    int mixed=getenv("ATLAS_TACTICS_FIXTURE")!=NULL;
    int corridor=getenv("ATLAS_DODGE_CORRIDOR")!=NULL;
    if(corridor)assert(mixed && !closePair && !water && (!wanted || getenv("ATLAS_FIELD_MIRROR")));
    struct DuelFixtureSpot spot={0};
    struct ActorView first={0};
    unsigned pair[2]={0},ready=0;
    printf("CONTROLLED NATIVE DUEL: disposable %s habitat pools; real flower, stationary native relocation and one existing combat-begin call; no combat outcomes injected\n",mixed?"mixed":"Geodude");
    static const unsigned site[]={38,36,37,17};
    static const unsigned keys[]={16,32,128,64};
    for(unsigned visit=0;visit<5 && !ready;visit++)
    {
        if(visit)foodGeo(site[visit-1]);
        if(visit==1 && core->busRead32(core,symbol("gAtlasWorldSeed"))==2928217779)
            duelFixtureWalkTo(savePointer,15445483,2766425);
        for(unsigned batch=0;batch<12 && !ready;batch++)
        {
            if(batch){frames(keys[(batch-1)%4],48);frames(0,30);}
            for(unsigned t=0;t<360;t++)
            {
                frames(0,1);
                if((core->busRead8(core,updating) || core->busRead8(core,camera)) || core->busRead8(core,duel+20))continue;
                first=actors();
                if(!duelFixturePairs(&first,pair,brains,wounds,mixed,shooter))continue;
                if(duelFixtureSpot(&spot,&first,pair)){ready=1;break;}
                // Terrain is unchanged until the player moves; no need to
                // repeat this expensive search on each stationary frame.
                break;
            }
        }
    }
    if(!ready){puts("CONTROLLED DUEL not qualified: no legal live-actor/flower setup");return 3;}
    assert(pair[0]!=pair[1]);
    if(spot.swap){unsigned swap=pair[0];pair[0]=pair[1];pair[1]=swap;}
    uint32_t save=core->busRead32(core,savePointer);
    unsigned sideA=pair[0],sideB=pair[1];
    // Native placement only, both participants at the same range and looking
    // at one another; keep any already admitted third actor outside the arena.
    for(unsigned i=0;i<3;i++)if((first.mask&(1u<<i)) && i!=sideA && i!=sideB)
    {
        unsigned face=1;
        if(getenv("ATLAS_CLASH_FEED_PROOF"))
            face=spot.x>spot.thirdX?4:spot.x<spot.thirdX?3:spot.y>spot.thirdY?1:2;
        fixtureRelocate(i,spot.thirdX,spot.thirdY,face);
    }
    fixtureRelocate(sideA,spot.x-spot.sx,spot.y-spot.sy,duelFace[spot.sy]);
    fixtureRelocate(sideB,spot.x+spot.sx,spot.y+spot.sy,duelFace[2+spot.sy]);
    first=actors();
    uint32_t objA=fixtureObject(sideA),objB=fixtureObject(sideB);
    int ax=spot.x-spot.sx,ay=spot.y-spot.sy,dx=2*spot.sx,dy=2*spot.sy;
    assert(fixtureCall("AtlasField_ClearLane",(const uint32_t[]){ax,ay,dx,dy,objA,objB},6));
    if(!fixtureCall("AtlasCombat_CanWithdraw",(const uint32_t[]){objA,spot.sx,spot.sy},3))
    {
        printf("CONTROLLED DUEL withdrawal geometry rejected A slot=%u pos=%d,%d initial=%u,%u range=%02x elevations=%02x patch=%d,%d axis=%d,%d\n",
               sideA,ax,ay,core->busRead16(core,objA+12),core->busRead16(core,objA+14),core->busRead8(core,objA+25),core->busRead8(core,objA+11),spot.x,spot.y,spot.sx,spot.sy);
        static const int nx[]={0,0,0,-1,1},ny[]={0,1,-1,0,0};
        for(unsigned dir=1;dir<=4;dir++)
            printf(" dir=%u legal=%u collision=%u habitable=%u grade=%u tile=%04x\n",dir,
               fixtureCall("AtlasField_Legal",(const uint32_t[]){objA,dir},2),
               fixtureCall("GetCollisionInDirection",(const uint32_t[]){objA,dir},2),
               fixtureCall("AtlasField_Habitable",(const uint32_t[]){objA,ax+nx[dir],ay+ny[dir]},3),
               fixtureCall("AtlasStream_Grade",(const uint32_t[]){duelFixtureMap(),ax,ay,ax+nx[dir],ay+ny[dir]},5),
               duelFixtureTile(duelFixtureMap(),ax+nx[dir],ay+ny[dir]));
        return 3;
    }
    assert(fixtureCall("AtlasCombat_CanWithdraw",(const uint32_t[]){objB,-spot.sx,-spot.sy},3));
    if(mixed && core->busRead16(core,rosterAddr+28*sideA+12)!=shooter)
        {unsigned swap=sideA;sideA=pair[0]=sideB;sideB=pair[1]=swap;}
    unsigned third=3-sideA-sideB;
    uint8_t thirdKey[16];bytes(rosterAddr+28*third,thirdKey,16);
    unsigned thirdHP=duelFixtureHP(wounds,thirdKey);
    uint8_t identity[2][16];
    for(unsigned k=0;k<2;k++)bytes(rosterAddr+28*pair[k],identity[k],16);
    int wx=(int32_t)core->busRead32(core,symbol("sMapX"))+spot.x;
    int wy=(int32_t)core->busRead32(core,symbol("sMapY"))+spot.y;
    wx=(wx%40075000+40075000)%40075000;
    assert(duelFixtureFlower(duelFixtureTile(duelFixtureMap(),spot.x,spot.y)));
    // sForage ARM layout: 3 * eight-byte Forager; x24, y28, seed32,
    // idle36:u16, active38:u8. Only the contested patch descriptor is setup.
    // Request actual engine initialization; ordinary field TickEncounter then
    // observes the real flower and runs all native action decisions.
    assert(core->busRead32(core,patch+32)==core->busRead32(core,symbol("gAtlasWorldSeed")));
    core->busWrite32(core,patch+24,(uint32_t)wx);
    core->busWrite32(core,patch+28,(uint32_t)wy);
    core->busWrite16(core,patch+36,240);
    core->busWrite8(core,patch+38,1);
    assert(!core->busRead8(core,duel+20));
    const char *exitCase=getenv("ATLAS_DANGER_EXIT");
    if(exitCase) assert(!strcmp(exitCase,"flank") || !strcmp(exitCase,"parent") || !strcmp(exitCase,"pocket"));
    unsigned stagedEdge=0;
    uint32_t dangerState=exitCase?symbol("sDanger"):0;
    if(corridor) {
        // Negative control: narrow this disposable test lane BEFORE combat
        // begins. Keep the shot line clear; do not edit actors, clocks, HP,
        // movement intents, aim or outcomes. No further writes in the duel.
        int sx=spot.sx,sy=spot.sy;
        for(int along=-3;along<=3;along++) for(int side=-1;side<=1;side+=2) {
            int xx=spot.x+sx*along+sy*side, yy=spot.y+sy*along+sx*side;
            uint32_t cell=duelFixtureMap()+2*(35*yy+xx);
            core->busWrite16(core,cell,core->busRead16(core,cell)|0x0c00);
        }
        uint32_t defender=fixtureObject(sideB);
        unsigned dirs[2]={sx?1:3,sx?2:4};
        for(unsigned n=0;n<2;n++)
            assert(!fixtureCall("AtlasField_Legal",(const uint32_t[]){defender,dirs[n]},2));
        puts("CONTROLLED walls: defender has no legal sidestep; native lane along shot axis stays open");
    }
    fixtureCall("AtlasCombat_Begin",(const uint32_t[]){duel,sideA,sideB,spot.x,spot.y},5);
    assert(core->busRead8(core,duel+20));
    assert(core->busRead8(core,duel+24)==DUEL_WARNING && core->busRead8(core,duel+36)==DUEL_WARNING);
    assert(core->busRead8(core,duel+25)==ATLAS_WARNING);
    unsigned challengerWarning=core->busRead8(core,duel+37);
    assert(challengerWarning==72 || challengerWarning==84);
    printf("CONTROLLED DUEL begin flower=(%d,%d) native=(%d,%d) slot=%u,%u gen=%u,%u warning=60,%u temper=%u,%u player=(%d,%d)\n",
           wx,wy,spot.x,spot.y,sideA,sideB,first.generation[sideA],first.generation[sideB],challengerWarning,
           core->busRead8(core,brains+28*sideA+23),core->busRead8(core,brains+28*sideB+23),
           (int16_t)core->busRead16(core,save)+7,(int16_t)core->busRead16(core,save+2)+7);

    const char *clashMeal=getenv("ATLAS_CLASH_FEED_PROOF");
    if(clashMeal) {
        // Controlled hunger input only (matched fixed appetite). Actors,
        // individual temperament and HP come from normal native admission;
        // warning, movement, cue and any resulting meal are real decisions.
        assert(!strcmp(clashMeal,"hungry") || !strcmp(clashMeal,"sated"));
        unsigned hungry=!strcmp(clashMeal,"hungry");
        uint32_t witness=fixtureObject(third),mind=symbol("sNearMind")+5*third,brain=brains+28*third;
        assert(thirdHP==ATLAS_FIELD_MAX_HP && !core->busRead8(core,brain+22) && !core->busRead8(core,brain+23));
        unsigned actualAppetite=core->busRead16(core,patch+8*third);
        unsigned noticeBefore=core->busRead8(core,mind+2);
        assert(noticeBefore<=1);
        unsigned toward=spot.x>spot.thirdX?4:spot.x<spot.thirdX?3:spot.y>spot.thirdY?1:2;
        unsigned away=toward==4?3:toward==3?4:toward==1?2:1;
        int ix=spot.thirdX,iy=spot.thirdY,d=abs(ix-spot.x)+abs(iy-spot.y);
        assert(d>=2 && d<=4);
        assert(fixtureCall("AtlasField_Legal",(const uint32_t[]){witness,toward},2));
        assert(fixtureCall("AtlasField_Legal",(const uint32_t[]){witness,away},2));
        assert(fixtureCall("AtlasField_Sees",(const uint32_t[]){witness,spot.x-ix,spot.y-iy},3));
        unsigned stock=fixtureCall("AtlasOrchard_Stock",(const uint32_t[]){symbol("sOrchard"),wx,wy},3);
        assert(stock);
        core->busWrite16(core,patch+8*third,hungry?900:0);
        uint32_t body=spritesAddr+0x44*core->busRead8(core,rosterAddr+28*third+21);
        int ox=(int16_t)core->busRead16(core,body+0x20),oy=(int16_t)core->busRead16(core,body+0x22);
        printf("CLASH FOOD controlled witness slot=%u life=%u temper=0 HP=%u actual prior appetite=%u control appetite=%u at=%d,%d flower=%d,%d toward=%u away=%u prior notice=%u\n",
            third,first.generation[third],thirdHP,actualAppetite,hungry?900:0,ix,iy,spot.x,spot.y,toward,away,noticeBefore);
        unsigned noticed=0,step=0;
        for(unsigned t=1;t<=100;t++) {
            frames(0,1);
            if(core->busRead8(core,updating)||core->busRead8(core,camera))continue;
            struct ActorView v=actors();
            if(!(v.mask&(1u<<third))||v.generation[third]!=first.generation[third])return 3;
            unsigned kind=core->busRead8(core,mind+2),ttl=core->busRead8(core,mind+1);
            unsigned dir=core->busRead8(core,mind+3),range=core->busRead8(core,mind+4);
            unsigned appetite=core->busRead16(core,patch+8*third),hp=duelFixtureHP(wounds,thirdKey);
            unsigned face=core->busRead8(core,witness+0x18)&15;
            unsigned fear=core->busRead8(core,brain+22);
            unsigned phase=core->busRead8(core,duel+24),joined=core->busRead8(core,duel+82);
            if(!noticed&&kind==3&&ttl&&range) {
                noticed=t;
                printf("CLASH FOOD cue t=%u kind=%u ttl=%u bearing=%u range=%u face=%u appetite=%u hp=%u phase=%u fear=%u joined=%u\n",
                    t,kind,ttl,dir,range,face,appetite,hp,phase,fear,joined);
                if(dir!=toward || range>5 || fear || joined || hp!=12 || phase!=DUEL_WARNING)return 3;
            }
            if(noticed && (v.x[third]!=ix || v.y[third]!=iy)) {
                int delta=abs(v.x[third]-spot.x)+abs(v.y[third]-spot.y)-d;
                if(!step)printf("CLASH FOOD reservation t=%u native=%d,%d flower distance delta=%d appetite=%u\n",
                    t,v.x[third],v.y[third],delta,appetite);
                step=1;
                int sx=(int16_t)core->busRead16(core,body+0x20)-ox,sy=(int16_t)core->busRead16(core,body+0x22)-oy;
                if(abs(sx)+abs(sy)>=16) {
                    unsigned remaining=fixtureCall("AtlasOrchard_Stock",(const uint32_t[]){symbol("sOrchard"),wx,wy},3);
                    printf("CLASH FOOD completed t=%u native=%d,%d pixels=%d,%d distance delta=%d appetite=%u hp=%u fear=%u joined=%u phase=%u stock=%u->%u\n",
                        t,v.x[third],v.y[third],sx,sy,delta,appetite,hp,fear,joined,phase,stock,remaining);
                    if(delta!=1 || hp!=12 || fear || joined || appetite<(hungry?900:0) || stock!=remaining)return 3;
                    // Observe a bounded continuation without steering the
                    // witness. A later independent move is useful evidence,
                    // but not a requirement to manufacture another event.
                    int lx=v.x[third],ly=v.y[third],lpx=ox+sx,lpy=oy+sy;
                    int startX=lpx,startY=lpy;unsigned subsequent=0;
                    uint32_t danger=symbol("sDanger");
                    for(unsigned more=1;more<=240;more++) {
                        frames(0,1);
                        if(core->busRead8(core,updating)||core->busRead8(core,camera))continue;
                        struct ActorView later=actors();
                        if(!(later.mask&(1u<<third))||later.generation[third]!=first.generation[third])break;
                        int xx=later.x[third],yy=later.y[third];
                        int px2=(int16_t)core->busRead16(core,body+0x20),py2=(int16_t)core->busRead16(core,body+0x22);
                        int clear=!core->busRead8(core,brain+22) && !core->busRead8(core,duel+82)
                          && !core->busRead8(core,danger+53) && core->busRead8(core,duel+24)!=DUEL_WARNING
                          && core->busRead8(core,duel+36)!=DUEL_WARNING && core->busRead8(core,mind+1)<149;
                        if(xx!=lx || yy!=ly) {
                            subsequent=clear && abs(xx-lx)+abs(yy-ly)==1?more:0;
                            startX=lpx;startY=lpy;
                        }
                        if(!clear)subsequent=0;
                        if(subsequent && abs(px2-startX)+abs(py2-startY)==16) {
                            printf("CLASH FOOD subsequent uncommanded complete stride t=%u..%u native=%d,%d pixels=%d,%d appetite=%u no player fear/support/injury cue\n",
                                t+subsequent,t+more,xx,yy,px2-startX,py2-startY,core->busRead16(core,patch+8*third));
                            return 0;
                        }
                        lx=xx;ly=yy;lpx=px2;lpy=py2;
                    }
                    puts("CLASH FOOD subsequent motion not qualified within bounded observation");return 0;
                }
            }
        }
        puts("CLASH FOOD unqualified: no complete witness step");return 3;
    }

    if(wanted) {
        // No edits: ask the actual linked native table, not the host mock.
        unsigned bit=1u<<(wanted-FIELD_THUNDER_SHOCK);
        assert((core->busRead8(core,duel+49)&7)&bit);
        unsigned right=core->busRead8(core,duel+49)>>4;
        if(getenv("ATLAS_FIELD_MIRROR"))assert(right&bit);else assert(!right); // Bidoof
    }
    unsigned wantedStarts=0,wantedHits=0,wantedMisses=0,prevShooterMove=0,corridorHits=0;
    unsigned windups=0,hits=0,barSeen=0,ring=0,flight=0,recover=0,misses=0,counters=0,stagger=0;
    unsigned previous[2]={DUEL_WARNING,DUEL_WARNING},previousTicks[2]={ATLAS_WARNING,challengerWarning};
    unsigned oldHP[2]={ATLAS_FIELD_MAX_HP,ATLAS_FIELD_MAX_HP},previousElapsed=0,supportSeen=0;
    unsigned ended=0,retreated=0,healed=0,endedFrame=0,withdrawn=2,withdrawalKind=0,minimum=ATLAS_FIELD_MAX_HP;
    int retreatX=0,retreatY=0;
    unsigned restLevels=0,postEnd=0,closeFrame=0,closeImage=0;
    unsigned watched=0,held=0,holdRun=0,closedRange=0,evaded=0,evadeMiss=0,woundInRing=0;
    const char *capture=getenv("ATLAS_ARENA_FRAMES");
    uint32_t land=symbol("SpriteCB_AtlasLanding"),art=symbol("sPixels");
    unsigned rendered=0,evadeSamples=0,evadeSampleMask=0,evadePixels=0,evadeCels=0,peak=0;
    int evadeMinY=0,evadeMaxY=0;
    uint32_t zigArt=mixed && !wanted ? symbol("sZigzagoon") : 0;
    int lastSX=0,lastSY=0;
    unsigned lastSpriteFrame=0;
    // Read-only camera-stationary observer. x/y are native reserved tile;
    // px/py are base sprite coordinates, NOT attack/recoil x2/y2 offsets.
    const char *tracePath=getenv("ATLAS_FOOTWORK_TRACE");
    FILE *motionTrace=tracePath?fopen(tracePath,"w"):NULL;
    if (tracePath)assert(motionTrace);
    if (motionTrace)fputs("frame,actor,phase,remaining,move,x,y,px,py,hp,aimx,aimy,face,walkdir,speed,age,bodyx,bodyy\n",motionTrace);
    const char *posePath = getenv("ATLAS_POSE_TRACE");
    FILE *poseTrace = posePath ? fopen(posePath,"w") : NULL;
    uint32_t pilotArt[2]={0}; unsigned poseMask[2]={0},poseObserved[2]={0};
    if(posePath) {
        assert(poseTrace && closePair);
        pilotArt[0]=symbol("sPikachu");pilotArt[1]=symbol("sZigzagoon");
        fputs("frame,actor,cel,oamx,oamy,flip,phase,remaining,step,face,travel,hp\n",poseTrace);
    }
    const char *peerPath=getenv("ATLAS_PEER_TRACE");
    FILE *peerLog=peerPath?fopen(peerPath,"w"):NULL;
    uint32_t peerAddr=peerLog ? symbol("sNearMind")+5*third : 0;
    unsigned peerHeard=0,peerSaw=0,peerAligned=0;
    if(peerPath) {
        assert(peerLog);
        fputs("frame,kind,ttl,bearing,range,face,x,y,pixelX,pixelY,firstX,firstY,secondX,secondY,hp,joined,active\n",peerLog);
    }
    unsigned runups=0,shortStrikes=0;
    unsigned lastCd[2]={0},evadeHP=0;
    int lastX[2],lastY[2],rangeX=0,rangeY=0,aimX=0,aimY=0,evadeBy=-1,shotFrame=0;
    for(unsigned k=0;k<2;k++){lastX[k]=first.x[pair[k]];lastY[k]=first.y[pair[k]];}

    // Bounded field frames, no further writes unless the optional terrain-only
    // exit fixture stages its edge at the start of an injury. The actual native
    // scheduler moves/turns the combatants, locks and releases attacks, shows
    // overlays, applies wound records, withdraws and advances health.
    for(unsigned t=0;t<3600;t++)
    {
        if(exitCase && t>=405 && t<=430) exitProfileFrame(t);else frames(0,1);
        if(exitCase && t==422)shot("build/atlas-emulator/danger-exit-mid.ppm");
        if(exitCase && t==430) {
            struct ActorView now=actors();
            assert(stagedEdge && (now.mask&(1u<<third)) && now.generation[third]==first.generation[third]);
            assert(now.x[third]==spot.x+4+(!strcmp(exitCase,"flank")) && now.y[third]==spot.y-5);
            assert(duelFixtureHP(wounds,thirdKey)==ATLAS_FIELD_MAX_HP);
            shot("build/atlas-emulator/danger-exit-settled.ppm");
        }
        arenaCapture(capture,t);
        if((core->busRead8(core,updating) || core->busRead8(core,camera)))continue;
        struct ActorView v=actors();
        if(exitCase && !stagedEdge && core->busRead8(core,dangerState+53)) {
            // Stage this one change of surroundings at the start of a genuine
            // injury. Doing it before the match changes the witness's ordinary
            // pre-injury wandering, so the two conditions would not be matched.
            // Never write a movement/decision, temperament, HP or encounter.
            assert(watchDanger && !mixed && (v.mask&(1u<<third)));
            printf("DANGER witness at onset %d,%d f=%u; patient %d,%d\n",v.x[third],v.y[third],t,
                v.x[core->busRead8(core,dangerState+52)],v.y[core->busRead8(core,dangerState+52)]);
            int x=spot.x+4,y=spot.y-5;
            assert(v.x[third]==x && v.y[third]==y);
            for(unsigned i=0;i<1u+(!strcmp(exitCase,"pocket"));i++) {
                int nx=x+(i!=0),ny=y-(i==0);
                unsigned tile=duelFixtureTile(duelFixtureMap(),nx,ny);
                // Mark the temporary field cell and repaint it with a single
                // stock rock-wall base. No source asset or save is altered.
                fixtureCall("MapGridSetMetatileEntryAt",(const uint32_t[]){nx,ny,(tile&0xf000)|0xc00|0x79},3);
                fixtureCall("CurrentMapDrawMetatileAt",(const uint32_t[]){nx,ny},2);
                assert(duelFixtureTile(duelFixtureMap(),nx,ny)&0xc00);
                printf("DANGER staged solid edge at %d,%d\n",nx,ny);
            }
            if(getenv("ATLAS_DANGER_FRAME_PAN")) {
                // Optional photograph framing only, identical for the two
                // builds. Standard qualification and timings do not need it.
                fixtureCall("SetCameraPanningCallback",(const uint32_t[]){0},1);
                fixtureCall("SetCameraPanning",(const uint32_t[]){24,(uint32_t)-8},2);
            }
            stagedEdge=1;
        }
        if(watchDanger) dangerObserve(t);
        unsigned active=core->busRead8(core,duel+20),nowElapsed=core->busRead16(core,duel+50);
        unsigned priorPhase[2]={previous[0],previous[1]},priorTicks[2]={previousTicks[0],previousTicks[1]};
        if(peerLog && (v.mask&(1u<<third)) && v.generation[third]==first.generation[third]) {
            uint32_t body=spritesAddr+0x44*core->busRead8(core,rosterAddr+28*third+21);
            unsigned ttl=core->busRead8(core,peerAddr+1),kind=core->busRead8(core,peerAddr+2);
            unsigned bearing=core->busRead8(core,peerAddr+3),range=core->busRead8(core,peerAddr+4);
            unsigned face=core->busRead8(core,fixtureObject(third)+0x18)&15;
            unsigned joined=core->busRead8(core,duel+82);
            fprintf(peerLog,"%u,%u,%u,%u,%u,%u,%u,%u,%d,%d,%u,%u,%u,%u,%u,%u,%u\n",
                t,kind,ttl,bearing,range,face,v.x[third],v.y[third],
                (int16_t)core->busRead16(core,body+0x20),(int16_t)core->busRead16(core,body+0x22),
                v.x[sideA],v.y[sideA],v.x[sideB],v.y[sideB],duelFixtureHP(wounds,thirdKey),joined,active);
            if(active && ttl && kind==2){assert(!range);peerHeard++;}
            if(active && ttl && kind==3){assert(range);peerSaw++;}
            if(active && ttl && kind>=2 && face==bearing)peerAligned++;
        }
        if(poseTrace)for(unsigned k=0;k<2;k++) {
            unsigned slot=pair[k];
            if(!(v.mask&(1u<<slot)) || v.generation[slot]!=first.generation[slot])continue;
            uint32_t a=duel+24+12*k, obj=fixtureObject(slot);
            uint32_t body=spritesAddr+0x44*core->busRead8(core,rosterAddr+28*slot+21);
            unsigned facing=core->busRead8(core,obj+0x18);
            int x=0,y=0,flip=0,cel=livingCel(body,pilotArt[k],&x,&y,&flip);
            if(cel>=0){poseMask[k]|=1u<<cel;poseObserved[k]++;}
            fprintf(poseTrace,"%u,%u,%d,%d,%d,%d,%u,%u,%d,%u,%u,%u\n",t,k,cel,x,y,flip,
                    active?core->busRead8(core,a):0,active?core->busRead8(core,a+1):0,
                    (int16_t)core->busRead16(core,body + 0x2e + 2*5),facing&15,facing>>4,
                    duelFixtureHP(wounds,identity[k]));
        }
        // Coordinates are reserved at the start of a native step. Let the
        // sprite actually traverse the tile before capturing its approach.
        if(mixed && closeFrame && !closeImage && t>=closeFrame+14)
        {
            assert((v.mask&(1u<<sideB)) && v.generation[sideB]==first.generation[sideB]);
            shot("build/atlas-emulator/tactics-03-closing.ppm");closeImage=1;
        }
        if(mixed && ended)
        {
            assert(!active); // No repeat escalation after this flower exchange.
            postEnd++;
        }
        if(active && !ended)
        {
            if(motionTrace)for(unsigned k=0;k<2;k++)
            {
                const unsigned slot=pair[k];
                uint32_t a=duel+24+12*k;
                uint32_t body=spritesAddr+0x44*core->busRead8(core,rosterAddr+28*slot+21);
                unsigned facing=core->busRead8(core,fixtureObject(slot)+0x18);
                fprintf(motionTrace,"%u,%u,%u,%u,%u,%u,%u,%d,%d,%u,%d,%d,%u,%u,%u,%u,%d,%d\n",t,k,
                    core->busRead8(core,a),core->busRead8(core,a+1),core->busRead8(core,a+2),
                    v.x[slot],v.y[slot],(int16_t)core->busRead16(core,body+0x20),
                    (int16_t)core->busRead16(core,body+0x22),duelFixtureHP(wounds,identity[k]),
                    (int8_t)core->busRead8(core,a+7),(int8_t)core->busRead8(core,a+8),facing&15,facing>>4,
                    core->busRead16(core,body+0x36),core->busRead16(core,body+0x38),
                    (int16_t)core->busRead16(core,body+0x24),(int16_t)core->busRead16(core,body+0x26));
            }
            supportSeen|=core->busRead8(core,duel+82)!=0;
            if(mixed)
            {
                unsigned distance=abs((int)v.x[sideA]-v.x[sideB])+abs((int)v.y[sideA]-v.y[sideB]);
                unsigned p0=core->busRead8(core,duel+24),m0=core->busRead8(core,duel+26);
                if(closePair)for(unsigned k=0;k<2;k++) if(v.x[pair[k]]!=lastX[k] || v.y[pair[k]]!=lastY[k])runups++;
                assert((v.mask&(1u<<third)) && v.generation[third]==first.generation[third]);
                assert(duelFixtureHP(wounds,thirdKey)==thirdHP);watched++;
                if(p0==DUEL_WINDUP && m0==(unsigned)(wanted?wanted:water?FIELD_WATER_GUN:FIELD_ROCK_THROW) && distance>=2 && distance<=3
                   && v.x[sideA]==lastX[0] && v.y[sideA]==lastY[0])
                {
                    holdRun++;
                    if(holdRun==12 && held<12)
                        shot("build/atlas-emulator/tactics-01-holding-range.ppm");
                    if(holdRun>held)held=holdRun;
                }else holdRun=0;
                if(core->busRead8(core,duel+36)==DUEL_POSITION && core->busRead8(core,duel+40)>0 &&
                   (v.x[sideB]!=lastX[1] || v.y[sideB]!=lastY[1]) &&
                   (int)distance<abs((int)v.x[sideA]-lastX[1])+abs((int)v.y[sideA]-lastY[1]))
                {if(!closedRange)closeFrame=t;closedRange++;}
                for(unsigned k=0;k<2;k++)
                {
                    unsigned cd=core->busRead16(core,duel+52+2*k);
                    if(cd&&!lastCd[k])
                    {
                        unsigned other=duel+24+12*(k^1);
                        assert(core->busRead8(core,other)==DUEL_WINDUP && core->busRead8(core,other+2)!=FIELD_TACKLE);
                        evadeBy=k;rangeX=lastX[k];rangeY=lastY[k];shotFrame=t;
                        aimX=(int8_t)core->busRead8(core,other+7);
                        aimY=(int8_t)core->busRead8(core,other+8);
                        assert(rangeX==v.x[pair[k^1]]+aimX && rangeY==v.y[pair[k^1]]+aimY);
                        evadeHP=duelFixtureHP(wounds,identity[k]);evaded++;
                    }
                    if((int)k==evadeBy && (int)t>shotFrame)
                    {
                        unsigned other=duel+24+12*(k^1);
                        unsigned phase=core->busRead8(core,other);
                        if(phase==DUEL_RECOVERY && priorPhase[k^1]==DUEL_WINDUP)
                        {
                            int mx=(int)v.x[pair[k]]-rangeX,my=(int)v.y[pair[k]]-rangeY;
                            if(cd && abs(mx)+abs(my)==1 && mx*aimX+my*aimY==0 &&
                               core->busRead8(core,other+5) && duelFixtureHP(wounds,identity[k])==evadeHP)
                            {
                                evadeMiss++;
                                shot("build/atlas-emulator/tactics-02-evading.ppm");
                                printf("TACTICS sidestep locked=(%d,%d) release=(%u,%u) hp=%u at %u\n",
                                       rangeX,rangeY,v.x[pair[k]],v.y[pair[k]],evadeHP,t);
                            }
                            if(!core->busRead8(core,other+5))woundInRing++;
                        }
                        if(phase!=DUEL_WINDUP)evadeBy=-1;
                    }
                    lastCd[k]=cd;
                    lastX[k]=v.x[pair[k]];lastY[k]=v.y[pair[k]];
                }
            }
            for(unsigned k=0;k<2;k++)
            {
                unsigned slot=pair[k];
                assert((v.mask&(1u<<slot)) && v.generation[slot]==first.generation[slot]);
                assert(core->busRead32(core,duel+8*k)==v.generation[slot]
                       && core->busRead16(core,duel+8*k+4)==slot);
                uint8_t same[16];bytes(rosterAddr+28*slot,same,sizeof same);
                assert(!memcmp(same,identity[k],sizeof same));
                uint32_t a=duel+24+12*k;
                unsigned phase=core->busRead8(core,a),ticks=core->busRead8(core,a+1),move=core->busRead8(core,a+2);
                assert(phase>DUEL_IDLE && phase<=DUEL_STAGGER && ticks);
                if(phase==DUEL_WINDUP && previous[k]!=DUEL_WINDUP)
                {
                    windups++;
                    if(wanted && !k && move==wanted) {
                        unsigned ax=abs((int8_t)core->busRead8(core,a+7)),ay=abs((int8_t)core->busRead8(core,a+8));
                        unsigned lead=core->busRead8(core,a+3)!=0;
                        assert(ax+ay>=2 && ax+ay<=(wanted==FIELD_THUNDER_SHOCK?2u:3u)+lead);
                        wantedStarts++;
                    }
                    if(closePair && move==FIELD_TACKLE && (ticks==20 || ticks==24))shortStrikes++;
                    printf("CONTROLLED DUEL windup slot=%u generation=%u move=%u ticks=%u\n",slot,v.generation[slot],move,ticks);
                    if(windups==1)shot("build/atlas-emulator/duel-controlled-windup.ppm");
                    if(ticks==40)counters++;
                }
                if(phase==DUEL_RECOVERY && previous[k]==DUEL_WINDUP) {
                    recover++;
                    if(corridor && move==(unsigned)(wanted?wanted:FIELD_ROCK_THROW) && !core->busRead8(core,a+5)
                       && duelFixtureHP(wounds,identity[k^1])<oldHP[k^1])corridorHits++;
                    if(core->busRead8(core,a+5)) {
                        misses++;
                        if(wanted && !k && move==wanted) {
                            wantedMisses++;
                            assert(duelFixtureHP(wounds,identity[1])==oldHP[1]);
                        }
                    }
                }
                if(phase==DUEL_STAGGER && previous[k]!=DUEL_STAGGER)stagger++;
                previous[k]=phase;previousTicks[k]=ticks;
            }
        }
        if(mixed && (v.mask&(1u<<sideB))) {
            uint32_t body=spritesAddr+0x44*core->busRead8(core,rosterAddr+28*sideB+21);
            int sx=(int16_t)core->busRead16(core,body+0x20),sy=(int16_t)core->busRead16(core,body+0x22);
            // Read actual native motion during the accepted reaction, not
            // arbitrary 2px strides from the subsequent circle/approach.
            unsigned speed=core->busRead16(core,body+0x36),age=core->busRead16(core,body+0x38);
            unsigned count=AtlasDodge_Duration(speed);
            if(evaded && count && age && age<=count && lastSpriteFrame+1==t
               && t>=(unsigned)shotFrame && t<=(unsigned)shotFrame+count+2 && !(evadeSampleMask & (1u<<(age-1)))) {
                int delta=abs(sx-lastSX)+abs(sy-lastSY);
                assert(delta==(int)AtlasDodge_Pixels(speed,age-1));
                evadeSamples++;evadeSampleMask|=1u<<(age-1);evadePixels+=delta;
                int lift=(int16_t)core->busRead16(core,body+0x26);
                if(lift<evadeMinY)evadeMinY=lift;
                if(lift>evadeMaxY)evadeMaxY=lift;
                if(zigArt) {
                    int ox,oy,flip;
                    int cel=livingCel(body,zigArt,&ox,&oy,&flip);
                    if(cel>=0)evadeCels|=1u<<cel;
                }
            }
            lastSX=sx;lastSY=sy;lastSpriteFrame=t;
        }
        for(unsigned n=0;n<64;n++)
        {
            uint32_t s=spritesAddr+0x44*n;
            if(!(core->busRead8(core,s+0x3e)&1))continue;
            unsigned cb=core->busRead32(core,s+0x1c)&~1u;
            if(cb!=projectile && cb!=bar && cb!=land)continue;
            if(ended && cb!=land)continue;
            unsigned slot=core->busRead16(core,s+0x2e)&255;
            if(slot!=sideA && slot!=sideB)continue;
            unsigned generation=core->busRead32(core,s+0x30);
            // A late overlay from a previous binding is not evidence.
            assert((v.mask&(1u<<slot)) && generation==first.generation[slot]);
            unsigned img=core->busRead16(core,s+0x34);
            if(cb!=bar && img>=25 && img<=52 && duelRendered(s,img,art))
            {
                unsigned flag=1u<<(img-25);
                if(!(rendered&flag))
                    printf("ARENA rendered frame=%u art=%u actor=%u at=(%d,%d) HP=%u,%u\n",
                      t,img,slot,(int16_t)core->busRead16(core,s+0x20),(int16_t)core->busRead16(core,s+0x22),
                      duelFixtureHP(wounds,identity[0]),duelFixtureHP(wounds,identity[1]));
                if(wanted && cb==projectile && !(rendered&flag) && img>=41 && img<=46) {
                    char path[120];snprintf(path,sizeof path,"build/atlas-emulator/repertoire-%u-%u.ppm",wanted,img);shot(path);
                }
                rendered|=flag;
                if(img==27 && spot.sy==0 && slot==sideA)
                {
                    uint32_t body=spritesAddr+0x44*core->busRead8(core,rosterAddr+28*slot+21);
                    int height=(int16_t)core->busRead16(core,body+0x22)
                       -(int8_t)core->busRead8(core,body+0x29)-8-(int16_t)core->busRead16(core,s+0x22);
                    if(height>0 && (unsigned)height>peak)peak=height;
                }
            }
            if(cb==land)continue;
            if(cb==bar)barSeen|=1u<<(slot==sideB);
            else
            {
                unsigned f=core->busRead16(core,s+0x34);
                ring|=f==25;flight|=f==27;
            }
        }
        for(unsigned k=0;k<2;k++)
        {
            unsigned hp=duelFixtureHP(wounds,identity[k]);
            assert(hp<=ATLAS_FIELD_MAX_HP);
            if(!ended && hp<oldHP[k])
            {
                assert(windups && hp<ATLAS_FIELD_MAX_HP);
                // The wound must correspond to an observed opponent windup
                // whose release was due by this completed native tick.
                if(!supportSeen)
                {
                    assert(nowElapsed>=previousElapsed);
                    assert(priorPhase[k^1]==DUEL_WINDUP && priorTicks[k^1]<=nowElapsed-previousElapsed);
                }
                hits++;
                if(wanted && k==1 && prevShooterMove==wanted && !supportSeen)wantedHits++;
                printf("CONTROLLED DUEL applied wound slot=%u generation=%u HP=%u->%u\n",
                       pair[k],first.generation[pair[k]],oldHP[k],hp);
                if(hits==1)shot("build/atlas-emulator/duel-controlled-impact.ppm");
            }
            unsigned slot=pair[k];
            unsigned retreatTicks=core->busRead8(core,retreat+4*slot);
            unsigned avoid=core->busRead8(core,patch+8*slot+3);
            if(withdrawn==2 && hp && retreatTicks && !active
               && (v.mask&(1u<<slot)) && v.generation[slot]==first.generation[slot])
            {
                unsigned otherHP=duelFixtureHP(wounds,identity[k^1]);
                unsigned temper=core->busRead8(core,brains+28*slot+23);
                if(hp<=ATLAS_FIELD_INJURY && retreatTicks>=118 && retreatTicks<=120)
                    withdrawalKind=2; // native conscious injury
                if(hp>ATLAS_FIELD_INJURY && hp<=8 && otherHP>=hp+3 && temper==1
                   && retreatTicks>=58 && retreatTicks<=60 && avoid>=178 && avoid<=180)
                    withdrawalKind=1; // native voluntary surrender, not injury
                if(withdrawalKind)
                {
                    withdrawn=k;minimum=hp;retreatX=v.x[slot];retreatY=v.y[slot];
                    printf("CONTROLLED DUEL %s slot=%u gen=%u hp=%u rival=%u timer=%u avoid=%u tile=%d,%d\n",
                           withdrawalKind==2?"injury withdrawal":"voluntary surrender",slot,first.generation[slot],hp,otherHP,
                           retreatTicks,avoid,retreatX,retreatY);
                    if(withdrawalKind==2 && getenv("ATLAS_HEALTH_BAR_QUEUE"))
                        return healthBarQueueAfterInjury(slot,identity[k],first.generation[slot],oldHP[k],hp);
                    if(withdrawalKind==2 && getenv("ATLAS_FIRST_AID_CONTROLLED"))
                        return firstAidControlledAfterInjury(identity[k],first.generation[slot]);
                }
            }
            if(withdrawn==k && !retreated && (v.mask&(1u<<slot)) && v.generation[slot]==first.generation[slot]
               && (retreatX!=v.x[slot] || retreatY!=v.y[slot]) && retreatTicks)
            {
                retreated=1;
                shot("build/atlas-emulator/duel-controlled-retreat.ppm");
                printf("CONTROLLED DUEL same-life native withdrawal slot=%u tile %d,%d->%u,%u\n",
                       slot,retreatX,retreatY,v.x[slot],v.y[slot]);
            }
            if(withdrawn==k && hp==minimum)
            {
                for(unsigned n=0;n<6;n++)
                {
                    uint8_t actual[16];uint32_t w=wounds+24*n;bytes(w,actual,16);
                    if(memcmp(actual,identity[k],16)==0)
                    {
                        unsigned progress=core->busRead8(core,w+17);
                        if(progress<ATLAS_HP_SECONDS)restLevels|=1u<<progress;
                        break;
                    }
                }
            }
            if(ended && withdrawn==k && retreated && hp>minimum && (v.mask&(1u<<slot))
               && v.generation[slot]==first.generation[slot])
            {
                assert(restLevels==(1u<<ATLAS_HP_SECONDS)-1);
                healed=1;printf("CONTROLLED DUEL same-life recovery HP=%u->%u frame=%u rest-level-mask=%u\n",
                               minimum,hp,t,restLevels);
                shot("build/atlas-emulator/duel-controlled-recovery.ppm");
            }
            oldHP[k]=hp;
        }
        if(!active && !ended)
        {
            ended=1;endedFrame=t;
            printf("CONTROLLED DUEL ended frame=%u windups=%u hits=%u recovery actions=%u withdrawal_kind=%u\n",t,windups,hits,recover,withdrawalKind);
        }
        prevShooterMove=core->busRead8(core,duel+26);
        previousElapsed=nowElapsed;
        if(healed || (ended && withdrawn==2 && t>endedFrame+60 && (!mixed || postEnd>=60))) break;
    }
    if(exitCase) {
        printf("DANGER controlled exit: %s\n",exitCase);
        dangerReport(0);
        if(!stagedEdge || !dangerProof.events || !dangerProof.expired || dangerProof.nativeMask!=(1u<<third)
           || !(dangerProof.kindMask&(1u<<3))) return 3;
        if(!strcmp(exitCase,"flank")) {
            if (!dangerProof.landed || dangerProof.stepX[third]!=1 || dangerProof.stepY[third]!=0) return 3;
        } else if (dangerProof.actionMask!=(1u<<3) || dangerProof.moves) return 3;
    } else if(watchDanger && !dangerReport(1))return 3;
    if(peerLog) {
        fclose(peerLog);
        printf("PEER WITNESS: species=%u heard=%u seen=%u faced=%u, HP %u, supported=%u\n",
               core->busRead16(core,rosterAddr+28*third+12),peerHeard,peerSaw,peerAligned,thirdHP,supportSeen);
        if(!peerAligned || !(peerHeard||peerSaw) || supportSeen || thirdHP!=ATLAS_FIELD_MAX_HP)return 3;
        // Post-gameplay microbenchmark. Fresh ordinary terrain callback, real
        // ARM7 timing; this is not a whole-frame or physical hardware claim.
        uint32_t cb=symbol("OpaqueToObserver")|1,cost[3]={0},covered[3]={0},maxClear=0;
        static const int vx[]={1,-1,0,0},vy[]={0,0,1,-1};
        for(unsigned i=0;i<3;i++)if(actors().mask&(1u<<i))
        for(unsigned dir=0;dir<4;dir++)for(unsigned d=1;d<=31;d++) {
            unsigned ok=fixtureCall("AtlasSight_Evidence",(const uint32_t[]){d*vx[dir],d*vy[dir],vx[dir],vy[dir],0,0,cb,fixtureObject(i)},8);
            unsigned bucket=ok?0:d==31?2:1;
            if(ok && d>maxClear)maxClear=d;
            covered[bucket]++;
            if(fixtureLastCycles>cost[bucket])cost[bucket]=fixtureLastCycles;
        }
        printf("ARM optics microbench maximum sampled cycles, clear / blocked / out-of-range: %u / %u / %u (%u / %u / %u calls; longest proven clear ray %u tiles)\n",
               cost[0],cost[1],cost[2],covered[0],covered[1],covered[2],maxClear);
    }
    if(motionTrace)fclose(motionTrace);
    if(poseTrace) {
        fclose(poseTrace);
        printf("LIVING CEL in hardware: Pikachu mask=%05x samples=%u; Zigzagoon mask=%05x samples=%u\n",
                poseMask[0],poseObserved[0],poseMask[1],poseObserved[1]);
        // The challenger gets interrupted before extending; do not demand a
        // successful release from a creature that actually took a hit.
        for(unsigned k=0;k<2;k++)
            if(!(poseMask[k]&63) || !(poseMask[k]&(7u<<6)) ||
               (k==0 && !(poseMask[k]&(7u<<9))) || !(poseMask[k]&(7u<<12)))return 3;
        /* Isolated lifecycle check AFTER all gameplay evidence: verify the
         * native retirement frees precisely this resident's 16 tiles while
         * the other body and its exact allocation remain unchanged. */
        struct ActorView current=actors();
        unsigned slot=pair[0],other=pair[1];
        if((current.mask&((1u<<slot)|(1u<<other)))!=((1u<<slot)|(1u<<other)))return 3;
        unsigned tiles[2];
        for(unsigned k=0;k<2;k++) {
            uint32_t body=spritesAddr+0x44*core->busRead8(core,rosterAddr+28*pair[k]+21);
            tiles[k]=core->busRead16(core,body+4)&1023;
        }
        uint8_t intact[512];bytes(0x06010000+32*tiles[1],intact,512);
        assert(fixtureCall("AtlasActorSpawn_TryRetireBound",
                (const uint32_t[]){rosterAddr,current.generation[slot],slot},3)==4);
        for(unsigned i=0;i<16;i++) {
            unsigned t=tiles[0]+i;assert(!(core->busRead8(core,tileBitmap+t/8)&(1u<<(t&7))));
            t=tiles[1]+i;assert(core->busRead8(core,tileBitmap+t/8)&(1u<<(t&7)));
        }
        uint8_t check[512];bytes(0x06010000+32*tiles[1],check,512);assert(!memcmp(intact,check,512));
        printf("PASS native private-frame retirement: released exactly 16 checked tiles at %u; peer retained 16, same 512 bytes\n",tiles[0]);
    }
    printf("CONTROLLED DUEL evidence windups=%u hits=%u recovery=%u misses=%u counters=%u stagger=%u bars=%u ring=%u flight=%u ended=%u withdrawal_kind=%u moved=%u healed=%u support=%u\n",
           windups,hits,recover,misses,counters,stagger,barSeen,ring,flight,ended,withdrawalKind,retreated,healed,supportSeen);
    printf("ARENA hardware art=%x apex=%u evade updates=%u ageMask=%x travel=%u bodyY=%d..%d OBJ-cels=%x\n",rendered,peak,evadeSamples,evadeSampleMask,evadePixels,evadeMinY,evadeMaxY,evadeCels);
    unsigned focus=1u<<(31-25), grit=(1u<<(35-25))|(1u<<(36-25)),hit=(1u<<(39-25))|(1u<<(40-25));
    if(corridor) {
        printf("CORRIDOR native shot HP drops=%u, accepted dodges=%u, bystanderHP=%u over %u observations\n",
               corridorHits,evaded,thirdHP,watched);
        if(evaded || !held || !watched || !ended || (rendered&hit)!=hit)return 3;
        // Fast contact challenger can still break the marked line by closing
        // normally. Facing casters which stay to exchange fire take real hits.
        if(wanted && !corridorHits)return 3;
        if(!wanted && (!misses || !hits))return 3;
        puts("PASS blocked sidesteps confer no artificial dodge; true shot/contact outcomes and untouched bystander");return 0;
    }
    if(wanted)
    {
        unsigned firstArt=41+2*(wanted-FIELD_THUNDER_SHOCK);
        unsigned bolts=3u<<(firstArt-25),marks=3u<<(firstArt+6-25);
        printf("LEARNED native move=%u species=%u starts=%u confirmed hits=%u misses=%u "
               "flight=%u landing=%u contact=%u bystanderHP=%u observations=%u\n",
               wanted,shooter,wantedStarts,wantedHits,wantedMisses,(rendered&bolts)==bolts,
               (rendered&marks)==marks,(rendered&hit)==hit,thirdHP,watched);
        if(!wantedStarts || !held || !watched || !ended || supportSeen || !postEnd
           || (rendered&bolts)!=bolts || !(wantedHits || wantedMisses)
           || (wantedMisses && (rendered&marks)!=marks) || (wantedHits && (rendered&hit)!=hit))return 3;
        if(getenv("ATLAS_REPERTOIRE_CENSUS"))duelLearnsetCensus(getenv("ATLAS_REPERTOIRE_CENSUS"));
        puts("PASS native learned attack with visible hardware frames, resolved outcome and unaffected bystander");return 0;
    }
    if(closePair)
    {
        printf("CLOSE native: %u real steps, %u running Tackles, %u hits, %u misses, %u bystander observations\n",
               runups,shortStrikes,hits,misses,watched);
        if(runups<3 || !shortStrikes || !hits || !ended || supportSeen || postEnd<60 || !watched)return 3;
        puts("PASS controlled native contact fighters reposition, run into Tackle and resolve a hit without touching bystander");return 0;
    }
    if(water)
    {
        unsigned jet=(1u<<(32-25))|(1u<<(33-25))|(1u<<(34-25));
        unsigned splash=(1u<<(37-25))|(1u<<(38-25));
        if(!(rendered&focus) || !(rendered&jet) || !(rendered&(1u<<(26-25)))
           || ((rendered&splash)!=splash && (rendered&hit)!=hit) || !recover || !watched)return 3;
        if(!hits && (rendered&hit))return 3;
        puts("PASS native Water Gun bead / directed jet / bead and true resolved landing with unaffected bystander");return 0;
    }
    if((rendered&focus)!=focus || (rendered&grit)!=grit)return 3;
    if(mixed)
    {
        if((!spot.sy && peak<10) || evadeSampleMask!=255 || evadePixels!=16 || evadeMinY> -2 || evadeMaxY<1
           || __builtin_popcount(evadeCels)<3 || (!hits && (rendered&hit)))return 3;
        printf("TACTICS controlled native: range-hold=%u frames, closing moves=%u, sidestep=%u confirmed-miss=%u lead-hit=%u, counters=%u, bystander-observations=%u healthy=%u post-end=%u\n",
               held,closedRange,evaded,evadeMiss,woundInRing,counters,watched,thirdHP,postEnd);
        if(held<12 || !closedRange || !closeImage || !evaded || !evadeMiss || !watched || !ended || postEnd<60 || supportSeen)return 3;
        puts("PASS controlled mixed native tactics: live actors held a firing range, dodged a real shot, closed distance and left the bystander unharmed");
        return 0;
    }
    if((rendered&hit)!=hit)return 3;
    if(!windups || !hits || !recover || barSeen!=3 || !ring || !flight || !ended || !withdrawalKind || withdrawn==2 || !retreated || !healed || supportSeen)
        return 3;
    printf("PASS controlled native combat warning, real ranged windup/flight, exact-life wound, %s movement and recovery\n",withdrawalKind==2?"injury retreat":"voluntary surrender");
    return 0;
}
