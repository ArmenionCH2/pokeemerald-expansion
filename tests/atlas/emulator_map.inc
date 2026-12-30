#include "../../include/atlas_map_pin_menu.h"
#include "../../include/atlas_map_nav.h"
/* Key-driven map tests on the linked production ROM. No state injection.
 * Discovery data is snapshotted through the native SaveBlock3 pointer; UI
 * checks use palette colors sampled from the actual rendered framebuffer. */
static void mapSnapshot(struct AtlasSaveState *state)
{
    // mGBA may end a display frame inside the native journal's memmove.
    // Observe the completed field transaction, not partially copied bytes.
    // CPU stepping is ordinary game execution (no writes or fixture calls).
    // Do not silently burn additional display frames or accept corruption.
    uint32_t updating=symbol("sAtlasDiscoveryUpdating");
    if(core->busRead8(core,updating))
    {
        uint32_t display=core->frameCounter(core);
        unsigned steps=0;
        while(core->busRead8(core,updating) && steps<100000){core->step(core);steps++;}
        assert(!core->busRead8(core,updating) && core->frameCounter(core)==display);
        printf("Discovery observer waited %u native instructions for committed display frame %u\n",steps,elapsedFrames);
    }
    bytes(core->busRead32(core,symbol("gSaveBlock3Ptr")),state,sizeof(*state));
    assert(state->magic==ATLAS_STATE_MAGIC && state->version==ATLAS_STATE_VERSION);
}
static void nativeWorldPosition(s32 *x,s32 *y,bool8 caveAnchor)
{
    uint32_t save=core->busRead32(core,symbol("gSaveBlock1Ptr")),vars=save+0x139c;
    s32 cx=(s32)(core->busRead16(core,vars+2*0xfb)|(u32)core->busRead16(core,vars+2*0xfc)<<16);
    s32 cy=(s32)(core->busRead16(core,vars+2*0xfd)|(u32)core->busRead16(core,vars+2*0xfe)<<16);
    unsigned lx=core->busRead16(core,save),ly=core->busRead16(core,save+2);
    if(caveAnchor)
    {
        unsigned anchor=core->busRead16(core,vars+2*0xf7);
        assert(anchor>=1 && anchor<=400);
        lx=(anchor-1)%20;ly=(anchor-1)/20;
    }
    *x=(cx*20+(s32)lx)%ATLAS_WORLD_WIDTH;
    if(*x<0)*x+=ATLAS_WORLD_WIDTH;
    *y=cy*20+(s32)ly;
}
static unsigned countBits(const u8 *data,unsigned size)
{
    unsigned count=0;
    for(unsigned i=0;i<size;i++)for(unsigned b=0;b<8;b++)count+=(data[i]>>b)&1;
    return count;
}
static unsigned mapHistoryCount(const struct AtlasSaveState *state,unsigned layer)
{
    assert(layer<ATLAS_DISCOVERY_LAYER_COUNT);
    return countBits(state->journal+ATLAS_HISTORY_OFFSET+layer*ATLAS_HISTORY_BYTES,ATLAS_HISTORY_BYTES);
}
static void mapCheckHistoryLayer(const struct AtlasSaveState *a,const struct AtlasSaveState *b,unsigned layer)
{
    assert(!memcmp(a->journal+ATLAS_HISTORY_OFFSET+layer*ATLAS_HISTORY_BYTES,
                   b->journal+ATLAS_HISTORY_OFFSET+layer*ATLAS_HISTORY_BYTES,ATLAS_HISTORY_BYTES));
}
static unsigned readJournal16(const u8 *p) { return p[0] | (p[1]<<8); }
static unsigned readJournal24(const u8 *p) { return readJournal16(p) | (p[2]<<16); }
static uint32_t readJournal32(const u8 *p) { return readJournal24(p) | ((uint32_t)p[3]<<24); }

/* Read the actual completed cartridge write, not a later live field
 * snapshot. Expansion distributes SaveBlock3 in 116-byte logical chunks
 * across fourteen rotating 4KiB flash sectors in each save slot. */
static void mapSnapshotFlash(struct AtlasSaveState *state)
{
    void *clone=NULL;
    size_t length=core->savedataClone(core,&clone);
    assert(clone && length>=28*4096);
    unsigned counter=core->busRead32(core,symbol("gSaveCounter")),seen=0;
    const u8 *slot=(const u8 *)clone+(counter%2)*14*4096;
    memset(state,0,sizeof(*state));
    for(unsigned i=0;i<14;i++)
    {
        const u8 *sector=slot+i*4096;
        unsigned id=readJournal16(sector+4084);
        assert(id<14 && !(seen&(1u<<id)));
        assert(readJournal32(sector+4088)==0x08012025u && readJournal32(sector+4092)==counter);
        seen|=1u<<id;
        unsigned at=id*116;
        if(at<sizeof(*state))
        {
            unsigned size=sizeof(*state)-at;
            if(size>116)size=116;
            memcpy((u8 *)state+at,sector+3968,size);
        }
    }
    free(clone);
    assert(seen==0x3fff && state->magic==ATLAS_STATE_MAGIC && state->version==ATLAS_STATE_VERSION);
}

struct RestoreRecord {struct AtlasDiscoveryChunk key;unsigned offset,size;};
static unsigned restoreRecords(const struct AtlasSaveState *state,struct RestoreRecord *records)
{
    unsigned at=0;
    assert(state->count<=ATLAS_DISCOVERY_MAX_CHUNKS);
    for(unsigned i=0;i<state->count;i++)
    {
        assert(at+7<=ATLAS_DISCOVERY_BYTES);
        struct RestoreRecord *r=&records[i];
        struct AtlasDiscoveryChunk *k=&r->key;
        const u8 *p=state->journal+at;
        k->layer=readJournal24(p)>>22;
        assert(k->layer<ATLAS_DISCOVERY_LAYER_COUNT);
        unsigned h=k->layer==ATLAS_DISCOVERY_CAVE?8:7;
        assert(at+h<=ATLAS_DISCOVERY_BYTES);
        k->x=readJournal24(p)&0x3fffff;
        k->y=(s32)readJournal24(p+3)-ATLAS_WORLD_HALF_HEIGHT/20;
        if(h==8)
        {
            assert(!(p[6]&0xe0));
            k->x|=(u32)(p[6]&15)<<22;
            k->y=(s32)(readJournal24(p+3)|((u32)(p[6]&16)<<20))-ATLAS_WORLD_HALF_HEIGHT;
        }
        assert(k->x>=0 && k->x<(h==8?ATLAS_WORLD_WIDTH:ATLAS_WORLD_WIDTH/20));
        assert(k->y>=-(h==8?ATLAS_WORLD_HALF_HEIGHT:ATLAS_WORLD_HALF_HEIGHT/20)
            && k->y<(h==8?ATLAS_WORLD_HALF_HEIGHT:ATLAS_WORLD_HALF_HEIGHT/20));
        unsigned fmt=p[h-1],runs=fmt&127;
        r->offset=at;r->size=h+(runs?runs*4:50);
        assert(runs<=12 && fmt!=128 && at+r->size<=ATLAS_DISCOVERY_BYTES);
        memset(k->tiles,0,50);
        if(!fmt)memcpy(k->tiles,p+h,50);
        else
        {
            unsigned previous=0;
            for(unsigned j=0;j<runs;j++)
            {
                unsigned first=readJournal16(p+h+4*j),last=readJournal16(p+h+4*j+2);
                assert(first<=last && last<400 && (!j || first>previous+1));
                for(unsigned t=first;t<=last;t++)
                {
                    unsigned bit=(fmt&128)?(t%20)*20+t/20:t;
                    k->tiles[bit/8]|=1u<<(bit%8);
                }
                previous=last;
            }
        }
        assert(countBits(k->tiles,50));
        for(unsigned j=0;j<i;j++)
            assert(records[j].key.layer!=k->layer || records[j].key.x!=k->x || records[j].key.y!=k->y);
        at+=r->size;
    }
    return at;
}
static unsigned restoreHistoryBit(s32 x,s32 y)
{
    assert(x>=0 && x<ATLAS_WORLD_WIDTH && y>=-ATLAS_WORLD_HALF_HEIGHT && y<ATLAS_WORLD_HALF_HEIGHT);
    return ((u32)(y+ATLAS_WORLD_HALF_HEIGHT)*ATLAS_HISTORY_HEIGHT/(2u*ATLAS_WORLD_HALF_HEIGHT))*ATLAS_HISTORY_WIDTH
        +(u32)x*ATLAS_HISTORY_WIDTH/ATLAS_WORLD_WIDTH;
}

/* After exact flash restoration, normal field startup can discover more
 * local tiles and compact a full adaptive journal. Prove that only local
 * detail grows, survivors keep all their bits on these fixed, stationary
 * restore routes (not a universal guarantee after distant revisits), unchanged records preserve
 * their byte order, eviction is oldest-first under bounded pressure, and
 * permanent histories and pins are never lost or arbitrarily changed. */
static void mapCheckRestoreGrowth(const struct AtlasSaveState *before,const struct AtlasSaveState *after)
{
    assert(before->magic==after->magic && before->seed==after->seed && before->version==after->version);
    assert(!memcmp(before->journal+ATLAS_PIN_OFFSET,after->journal+ATLAS_PIN_OFFSET,
                   ATLAS_JOURNAL_BYTES-ATLAS_PIN_OFFSET));
    if(before->count==after->count && !memcmp(before->journal,after->journal,ATLAS_JOURNAL_BYTES))return;
    struct RestoreRecord old[ATLAS_DISCOVERY_MAX_CHUNKS],next[ATLAS_DISCOVERY_MAX_CHUNKS];
    unsigned oldUsed=restoreRecords(before,old),newUsed=restoreRecords(after,next);
    bool8 present[ATLAS_DISCOVERY_MAX_CHUNKS]={0},touched[ATLAS_DISCOVERY_MAX_CHUNKS]={0};
    u8 allowed[ATLAS_HISTORY_BYTES*ATLAS_DISCOVERY_LAYER_COUNT]={0};
    uint32_t pointer=symbol("gSaveBlock1Ptr"),save=core->busRead32(core,pointer);
    bool8 cave=!!caveAnchor(pointer);
    unsigned layer=cave?ATLAS_DISCOVERY_CAVE:core->busRead16(core,symbol("sBreath"))?ATLAS_DISCOVERY_UNDERWATER:ATLAS_DISCOVERY_SURFACE;
    s32 worldX,worldY;nativeWorldPosition(&worldX,&worldY,cave);
    unsigned localX=core->busRead16(core,save),localY=core->busRead16(core,save+2);
    unsigned gained=0,maxGrowth=0,unchangedOrder=0;bool8 newest=FALSE;
    for(unsigned i=0;i<after->count;i++)
    {
        const struct AtlasDiscoveryChunk *k=&next[i].key;
        unsigned match=before->count;
        for(unsigned j=0;j<before->count;j++)
            if(old[j].key.layer==k->layer && old[j].key.x==k->x && old[j].key.y==k->y){match=j;break;}
        unsigned changed=0;
        for(unsigned t=0;t<400;t++)
        {
            unsigned bit=1u<<(t%8),now=k->tiles[t/8]&bit;
            unsigned was=match<before->count?old[match].key.tiles[t/8]&bit:0;
            assert(!was || now);
            if(!now)continue;
            s32 x=k->layer==ATLAS_DISCOVERY_CAVE?k->x:k->x*20+(s32)(t%20);
            s32 y=k->layer==ATLAS_DISCOVERY_CAVE?k->y:k->y*20+(s32)(t/20);
            unsigned history=restoreHistoryBit(x,y);
            unsigned hi=ATLAS_HISTORY_BYTES*k->layer+history/8,mask=1u<<(history%8);
            assert(after->journal[ATLAS_HISTORY_OFFSET+hi]&mask);
            if(was)continue;
            assert(k->layer==layer);
            s32 dx,dy;
            if(cave)
            {
                assert(k->x==worldX && k->y==worldY);
                dx=(s32)(t%20)-(s32)localX;dy=(s32)(t/20)-(s32)localY;
            }
            else
            {
                dx=x-worldX;dy=y-worldY;
                if(dx>ATLAS_WORLD_WIDTH/2)dx-=ATLAS_WORLD_WIDTH;
                if(dx< -ATLAS_WORLD_WIDTH/2)dx+=ATLAS_WORLD_WIDTH;
            }
            assert(abs(dx)+abs(dy)<=ATLAS_DISCOVERY_RADIUS_MAX);
            allowed[hi]|=mask;changed++;gained++;
        }
        if(match<before->count)present[match]=TRUE;
        if(!changed)
        {
            assert(match<before->count && !newest && match>=unchangedOrder);
            unchangedOrder=match+1;
            assert(old[match].size==next[i].size
                && !memcmp(before->journal+old[match].offset,after->journal+next[i].offset,next[i].size));
        }
        else
        {
            newest=TRUE;
            if(match<before->count)touched[match]=TRUE;
            maxGrowth+=(k->layer==ATLAS_DISCOVERY_CAVE?58:57)-(match<before->count?old[match].size:0);
        }
    }
    bool8 survivor=FALSE;unsigned removed=0,dropBytes=0,lastDrop=0;
    for(unsigned i=0;i<before->count;i++)
    {
        if(touched[i])continue;
        if(present[i])survivor=TRUE;
        else {assert(!survivor);removed++;dropBytes+=old[i].size;lastDrop=old[i].size;}
    }
    if(removed)assert(gained && oldUsed+maxGrowth>ATLAS_DISCOVERY_BYTES+dropBytes-lastDrop);
    for(unsigned i=0;i<sizeof(allowed);i++)
    {
        unsigned a=before->journal[ATLAS_HISTORY_OFFSET+i],b=after->journal[ATLAS_HISTORY_OFFSET+i];
        assert((a&b)==a && !((b&~a)&~allowed[i]));
    }
    printf("PASS native restore local discovery: %u added exact tiles, oldest records demoted=%u, journal %u→%u bytes; permanent history and pins preserved\n",gained,removed,oldUsed,newUsed);
}
static unsigned mapExactCount(const struct AtlasSaveState *state,unsigned layer)
{
    unsigned at=0,count=0;
    for(unsigned i=0;i<state->count;i++)
    {
        assert(at+7<=ATLAS_DISCOVERY_BYTES);
        const u8 *p=state->journal+at;
        unsigned kind=readJournal24(p)>>22;
        assert(kind<ATLAS_DISCOVERY_LAYER_COUNT);
        unsigned h=kind==ATLAS_DISCOVERY_CAVE?8:7,fmt=p[h-1],runs=fmt&127,n=0;
        assert(runs<=12 && fmt!=128);
        unsigned size=h+(runs?runs*4:50);
        assert(at+size<=ATLAS_DISCOVERY_BYTES);
        if(runs)
        {
            for(unsigned j=0;j<runs;j++)
            {
                unsigned first=readJournal16(p+h+4*j),last=readJournal16(p+h+4*j+2);
                assert(first<=last && last<400);
                n+=last-first+1;
            }
        }
        else n=countBits(p+h,50);
        assert(n>0 && n<=400);
        if(kind==layer) count+=n;
        at+=size;
    }
    return count;
}
/* V3 has one shared adaptive journal and separate permanent histories.
 * For each native frame inside one known cave, independently reconstruct
 * the only legal write: grow this cave's exact record, evict the minimum
 * oldest prefix needed for its actual encoded size, preserve every other
 * surviving record byte-for-byte in original order. This proves pressure
 * eviction, not merely a weaker assertion that another layer lost tiles.
 * The field batches all visible cave marks into a single chunk per frame. */
struct CaveObserverRecord {unsigned offset,size,kind;};
static struct AtlasSaveState caveObservedPrevious;
static s32 caveObservedX,caveObservedY;
static unsigned caveObservedWrites,caveObservedEvictions[ATLAS_DISCOVERY_LAYER_COUNT],caveObservedBytes;

static unsigned caveObserverRecords(const struct AtlasSaveState *state,
    struct CaveObserverRecord records[ATLAS_DISCOVERY_MAX_CHUNKS],unsigned *anchor)
{
    unsigned at=0;
    *anchor=ATLAS_DISCOVERY_MAX_CHUNKS;
    assert(state->count<=ATLAS_DISCOVERY_MAX_CHUNKS);
    for(unsigned i=0;i<state->count;i++)
    {
        assert(at+7<=ATLAS_DISCOVERY_BYTES);
        const u8 *p=state->journal+at;
        unsigned kind=readJournal24(p)>>22;
        assert(kind<ATLAS_DISCOVERY_LAYER_COUNT);
        unsigned h=kind==ATLAS_DISCOVERY_CAVE?8:7;
        assert(at+h<=ATLAS_DISCOVERY_BYTES);
        unsigned fmt=p[h-1],runs=fmt&127,size=h+(runs?runs*4:50);
        assert(runs<=12 && fmt!=128 && at+size<=ATLAS_DISCOVERY_BYTES);
        records[i]=(struct CaveObserverRecord){at,size,kind};
        if(kind==ATLAS_DISCOVERY_CAVE)
        {
            assert(!(p[6]&0xE0));
            s32 x=(readJournal24(p)&0x3FFFFF)|((u32)(p[6]&15)<<22);
            s32 y=(s32)(readJournal24(p+3)|((u32)(p[6]&16)<<20))-ATLAS_WORLD_HALF_HEIGHT;
            if(x==caveObservedX && y==caveObservedY)
            {
                assert(*anchor==ATLAS_DISCOVERY_MAX_CHUNKS);
                *anchor=i;
            }
        }
        at+=size;
    }
    assert(*anchor<state->count);
    return at;
}
static void caveObserverBits(const struct AtlasSaveState *state,const struct CaveObserverRecord *r,u8 out[50])
{
    assert(r->kind==ATLAS_DISCOVERY_CAVE);
    const u8 *p=state->journal+r->offset;
    unsigned fmt=p[7],runs=fmt&127,previous=0;
    memset(out,0,50);
    if(!fmt){memcpy(out,p+8,50);return;}
    for(unsigned i=0;i<runs;i++)
    {
        unsigned first=readJournal16(p+8+4*i),last=readJournal16(p+10+4*i);
        assert(first<=last && last<400 && (!i || first>previous+1));
        for(unsigned t=first;t<=last;t++)
        {
            unsigned bit=fmt&128?(t%20)*20+t/20:t;
            out[bit/8]|=1u<<(bit%8);
        }
        previous=last;
    }
}
static void mapObserveCaveStart(const struct AtlasSaveState *initial)
{
    nativeWorldPosition(&caveObservedX,&caveObservedY,TRUE);
    caveObservedPrevious=*initial;
    caveObservedWrites=caveObservedBytes=0;
    memset(caveObservedEvictions,0,sizeof(caveObservedEvictions));
    caveDiscoveryObserved=TRUE;
}
static void mapObserveCaveFrame(void)
{
    struct AtlasSaveState current;
    const struct AtlasSaveState *before=&caveObservedPrevious;
    mapSnapshot(&current);
    assert(before->seed==current.seed);
    for(unsigned l=0;l<ATLAS_DISCOVERY_LAYER_COUNT;l++)mapCheckHistoryLayer(before,&current,l);
    if(before->count==current.count && !memcmp(before->journal,current.journal,ATLAS_DISCOVERY_BYTES))
    {
        // Explicit temporary pin actions during the map check are separately
        // verified by caveMapCheck; no exploration bytes may change there.
        caveObservedPrevious=current;return;
    }
    assert(!memcmp(before->journal+ATLAS_PIN_OFFSET,current.journal+ATLAS_PIN_OFFSET,
                   ATLAS_JOURNAL_BYTES-ATLAS_PIN_OFFSET));
    struct CaveObserverRecord old[ATLAS_DISCOVERY_MAX_CHUNKS],next[ATLAS_DISCOVERY_MAX_CHUNKS];
    unsigned oa,na;
    unsigned oldUsed=caveObserverRecords(before,old,&oa),newUsed=caveObserverRecords(&current,next,&na);
    assert(na==current.count-1u);
    u8 oldBits[50],newBits[50];caveObserverBits(before,&old[oa],oldBits);caveObserverBits(&current,&next[na],newBits);
    bool8 grew=FALSE;
    for(unsigned i=0;i<50;i++)
    {
        assert((oldBits[i]&newBits[i])==oldBits[i]);
        grew|=oldBits[i]!=newBits[i];
    }
    assert(grew && countBits(newBits,50)-countBits(oldBits,50)<=ATLAS_DISCOVERY_FRAME_BUDGET);
    unsigned remaining=oldUsed-old[oa].size,index=0,dropBytes=0;
    for(unsigned i=0;i<before->count;i++)
    {
        if(i==oa)continue;
        if(remaining+next[na].size>ATLAS_DISCOVERY_BYTES)
        {
            remaining-=old[i].size;
            caveObservedEvictions[old[i].kind]++;
            caveObservedBytes+=old[i].size;
            dropBytes+=old[i].size;
            continue;
        }
        assert(index<na && old[i].size==next[index].size);
        assert(!memcmp(before->journal+old[i].offset,current.journal+next[index].offset,old[i].size));
        index++;
    }
    assert(index==na && remaining+next[na].size==newUsed && newUsed<=ATLAS_DISCOVERY_BYTES);
    if(dropBytes)printf("Cave journal pressure at frame %u: %u used - %u old cave + %u grown cave > %u; drop %u oldest bytes, now %u used\n",
                       elapsedFrames,oldUsed,old[oa].size,next[na].size,ATLAS_DISCOVERY_BYTES,dropBytes,newUsed);
    caveObservedWrites++;
    caveObservedPrevious=current;
}
static void mapObserveCaveFinish(void)
{
    caveDiscoveryObserved=FALSE;
    assert(caveObservedWrites);
    printf("PASS cave discovery %u exact writes: capacity-necessary oldest evictions surface=%u underwater=%u cave=%u (%u bytes); all survivors and permanent histories intact\n",
           caveObservedWrites,caveObservedEvictions[0],caveObservedEvictions[1],caveObservedEvictions[2],caveObservedBytes);
}
static void mapCheckDiscovery(const struct AtlasSaveState *a,const struct AtlasSaveState *b)
{
    // The running field clock can advance on the frame entering the menu,
    // but neither the seed nor discovery/pins may change.
    assert(!memcmp(a,b,8) && a->version==b->version && a->count==b->count);
    assert(!memcmp(a->journal,b->journal,sizeof(a->journal)));
}
static void mapWait(void)
{
    uint32_t pass=symbol("sMapPass");
    unsigned f=0;
    while(core->busRead8(core,pass)!=3 && f++<1800)frames(0,1);
    if(f>=1800)
        fprintf(stderr,"Map renderer timeout: pass=%u zoom=%u\n",core->busRead8(core,pass),core->busRead8(core,symbol("sAtlasMapZoom")));
    assert(f<1800);
    frames(0,2);
}
static void mapOpen(unsigned expectedLayer)
{
    uint32_t active=symbol("gAtlasMapActive"),cursor=symbol("sStartMenuCursorPos");
    // Field transitions (notably cave exits) can leave a just-restored
    // avatar busy even after fade/field lock clear. Wait, then retry only
    // while the native field is actually unlocked, never toggle an open menu.
    settle();frames(0,30);
    for(unsigned attempt=0;!startMenuReady() && attempt<4;attempt++)
    {
        if(core->busRead32(core,symbol("gMain")+4)==(symbol("CB2_Overworld")|1)
           && !core->busRead8(core,symbol("sLockFieldControls")))press(8);
        for(unsigned f=0;f<120 && !startMenuReady();f++)frames(0,1);
    }
    waitForStartMenu();
    for(unsigned i=0;core->busRead8(core,cursor)!=0 && i<8;i++)press(64);
    assert(!core->busRead8(core,cursor));
    press(1);
    for(unsigned f=0;!core->busRead8(core,active) && f<600;f++)frames(0,1);
    assert(core->busRead8(core,active));
    assert(core->busRead8(core,symbol("sDiscoveryLayer"))==expectedLayer);
    mapWait();
}
static void mapClose(void)
{
    press(2);
    waitForStartMenu();
    assert(!core->busRead8(core,symbol("gAtlasMapActive")));
    press(2);settle();frames(0,30);
}
static unsigned mapColorCount(unsigned palIndex)
{
    /* mGBA 32-bit color expands each RGB555 component; compare upper bits.
     * Sample cell interiors, avoiding the center cursor's one-pixel line. */
    unsigned c=core->busRead16(core,symbol("sPlayerPalette")+palIndex*2),n=0;
    for(unsigned y=29;y<128;y+=4)
        for(unsigned x=9;x<232;x+=4)
        {
            unsigned p=pixels[y*240+x];
            unsigned native=((p>>3)&31)|((p>>6)&(31<<5))|((p>>9)&(31<<10));
            n+=native==c;
        }
    return n;
}
static unsigned mapExactColors(void)
{
    return mapColorCount(2)+mapColorCount(3)+mapColorCount(4)+mapColorCount(5)
           +mapColorCount(6)+mapColorCount(7)+mapColorCount(13)+mapColorCount(14);
}
static void mapRecenter(void)
{
    press(8);mapWait();
}
static void mapZoom(unsigned target)
{
    uint32_t zoom=symbol("sAtlasMapZoom");
    for(unsigned i=0;core->busRead8(core,zoom)!=target && i<8;i++)
    {
        unsigned start=elapsedFrames;
        press(core->busRead8(core,zoom)<target?256:512);
        mapWait();
        printf("Map zoom %u completed in %u GBA display frames from key input\n",core->busRead8(core,zoom),elapsedFrames-start);
    }
    assert(core->busRead8(core,zoom)==target);
}
static void mapPinMenu(unsigned action);
static void mapPinChoose(unsigned action);

struct MapGuideReceipt
{
    struct AtlasMapCueTracker tracker;
    u8 requested,popup;
};
static void mapReadGuide(struct MapGuideReceipt *receipt)
{
    memset(receipt,0,sizeof(*receipt));
    bytes(symbol("sGuideTracker"),&receipt->tracker,sizeof(receipt->tracker));
    receipt->requested=core->busRead8(core,symbol("sGuideRequested"));
    receipt->popup=core->busRead8(core,symbol("sGuidePopup"));
}
static void mapGuideUnchanged(const struct MapGuideReceipt *before)
{
    struct MapGuideReceipt after;
    mapReadGuide(&after);
    assert(!memcmp(before,&after,sizeof after));
}
static void mapDecode(uint32_t address,char *text,unsigned capacity)
{
    studyDecode(address,text,capacity);
    for(unsigned i=0;text[i];i++){
        unsigned c=core->busRead8(core,address+i);
        if(c==0x5c)text[i]='(';
        if(c==0x5d)text[i]=')';
        if(c==0xba)text[i]='/';
    }
}
static void mapActionMessage(const char *expected)
{
    uint32_t message=core->busRead32(core,symbol("sActionMsg"));
    if(!expected){assert(!message);return;}
    char actual[80];
    assert(message);mapDecode(message,actual,sizeof actual);
    assert(!strcmp(actual,expected));
}
static unsigned mapFirstFree(const struct AtlasSaveState *state)
{
    for(unsigned i=0;i<ATLAS_MAP_PIN_COUNT;i++)
        if(!readJournal16(state->journal+ATLAS_PIN_OFFSET+i*ATLAS_PIN_BYTES+8))return i;
    return ATLAS_MAP_PIN_COUNT;
}
// Only the ten bytes of the explicitly remembered free slot may differ.
// The selected destination and exact transient guide receipt are untouched.
static void mapRememberExpected(unsigned slot,s32 x,s32 y,unsigned meta,const char *menuShot,const char *receiptShot)
{
    struct AtlasSaveState before,after,expected;
    struct MapGuideReceipt guide;
    mapSnapshot(&before);mapReadGuide(&guide);
    assert(slot<ATLAS_MAP_PIN_COUNT && mapFirstFree(&before)==slot);
    mapPinChoose(ATLAS_MAP_PIN_REMEMBER);
    if(menuShot)shot(menuShot);
    press(1);mapWait();
    assert(!core->busRead8(core,symbol("sPinPanel")));
    mapActionMessage("Pin remembered - guide unchanged");
    mapSnapshot(&after);
    const u8 *pin=after.journal+ATLAS_PIN_OFFSET+slot*ATLAS_PIN_BYTES;
    assert((s32)readJournal32(pin)==x && (s32)readJournal32(pin+4)==y && readJournal16(pin+8)==meta);
    expected=before;
    memcpy(expected.journal+ATLAS_PIN_OFFSET+slot*ATLAS_PIN_BYTES,pin,ATLAS_PIN_BYTES);
    assert(!memcmp(&expected,&after,sizeof after));
    mapGuideUnchanged(&guide);
    if(receiptShot)shot(receiptShot);
    printf("PASS native Remember slot %u at (%d,%d) meta=%04x, destination byte %u, exact guide and all other save bytes unchanged\n",
        slot,x,y,meta,after.journal[ATLAS_DESTINATION_OFFSET]);
}
static void mapPinNoMutation(unsigned action,const char *message)
{
    struct AtlasSaveState before,after;struct MapGuideReceipt guide;
    mapSnapshot(&before);mapReadGuide(&guide);
    mapPinMenu(action);mapSnapshot(&after);
    assert(!memcmp(&before,&after,sizeof before));mapGuideUnchanged(&guide);
    mapActionMessage(message);
}
static void mapPinBackCancel(void)
{
    struct AtlasSaveState before,after;struct MapGuideReceipt guide;
    mapSnapshot(&before);mapReadGuide(&guide);
    mapPinChoose(ATLAS_MAP_PIN_REMEMBER);press(2);mapWait();
    assert(!core->busRead8(core,symbol("sPinPanel")));mapActionMessage(NULL);
    mapSnapshot(&after);assert(!memcmp(&before,&after,sizeof before));mapGuideUnchanged(&guide);
}
static u8 caveRememberPin[ATLAS_PIN_BYTES]; // host observation only
static bool8 caveRememberObserved;
#include "emulator_cave_survey.inc"
static void caveMapCheck(const char *path)
{
    if(strstr(path,"entry")&&(getenv("ATLAS_CAVE_SURVEY_BASELINE")||getenv("ATLAS_CAVE_SURVEY_PROOF")))
        caveSurveyEntryProof(getenv("ATLAS_CAVE_SURVEY_BASELINE")!=NULL);
    if(getenv("ATLAS_SIGHTINGS_LAYER_PROOF")&&strstr(path,"entry"))
    {
        struct StudyDex seen;studyReadDex(&seen);
        sightingsNativeProbe(&seen,"build/atlas-emulator/sightings-cave.ppm");
        puts("PASS native cave Sightings open/cancel preserves cave position and exploration journal");
    }
    if(getenv("ATLAS_CROP_FEEDBACK_NEGATIVE") && strstr(path,"entry")){
        // Actual ordinary A in the live cave, not an injected negative state.
        frames(1,1);frames(0,8);
        assert(!cropAnyCaptionShown()&&!studyFieldCaptionShown("Gave first aid!"));
        assert(!core->busRead8(core,symbol("sLockFieldControls")));
        puts("PASS ordinary cave A produces no crop or first-aid receipt");
    }
    struct AtlasSaveState before,after;
    mapSnapshot(&before);
    assert(mapHistoryCount(&before,ATLAS_DISCOVERY_CAVE));
    assert(mapExactCount(&before,ATLAS_DISCOVERY_CAVE)>1);
    mapOpen(ATLAS_DISCOVERY_CAVE);
    shot(path);
    assert(mapExactColors()>0 && mapColorCount(0)>0);
    mapSnapshot(&after);mapCheckDiscovery(&before,&after);
    // Cave pins retain entrance identity plus local tile, not a fabricated world point.
    s32 anchorX,anchorY;nativeWorldPosition(&anchorX,&anchorY,TRUE);
    u32 cx=anchorX,cy=anchorY;
    uint32_t save=core->busRead32(core,symbol("gSaveBlock1Ptr"));
    unsigned lx=core->busRead16(core,save),ly=core->busRead16(core,save+2);
    assert(lx<20 && ly<20);
    assert(core->busRead32(core,symbol("sAtlasMapCursorX"))==lx && core->busRead32(core,symbol("sAtlasMapCursorY"))==ly);
    // Remember the actual cave cursor independently before routing to it.
    // This proves the stored anchor and local tile and that no active guide
    // is silently created simply by recording the landmark.
    bool8 keep=getenv("ATLAS_PIN_REMEMBER_CAVE")!=NULL;
    if(keep && caveRememberObserved)
    {
        assert(!after.journal[ATLAS_DESTINATION_OFFSET]);
        assert(!memcmp(caveRememberPin,after.journal+ATLAS_PIN_OFFSET,ATLAS_PIN_BYTES));
        if(strstr(path,"continue"))
            puts("PASS previously remembered cave entrance pin, exact anchor/local tile and no selected destination survived cold Continue");
    }
    unsigned freeSlot=mapFirstFree(&after);
    mapRememberExpected(freeSlot,cx,cy,3|((lx+ly*20)<<2),NULL,NULL);
    if(keep && !caveRememberObserved)
    {
        assert(freeSlot==0 && !after.journal[ATLAS_DESTINATION_OFFSET] && strstr(path,"entry"));
        mapSnapshot(&after);
        memcpy(caveRememberPin,after.journal+ATLAS_PIN_OFFSET,ATLAS_PIN_BYTES);
        caveRememberObserved=TRUE;
        mapClose();
        return; // retain this detached cave marker across walk and saving
    }
    mapPinMenu(ATLAS_MAP_PIN_GUIDE);mapSnapshot(&after);
    unsigned selected=after.journal[ATLAS_DESTINATION_OFFSET];
    assert(selected>=1 && selected<=ATLAS_MAP_PIN_COUNT);
    const u8 *p=after.journal+ATLAS_PIN_OFFSET+(selected-1)*ATLAS_PIN_BYTES;
    assert(readJournal32(p)==cx && readJournal32(p+4)==cy && readJournal16(p+8)==(3|((lx+ly*20)<<2)));
    assert(!memcmp(before.journal,after.journal,ATLAS_PIN_OFFSET));
    mapPinMenu(ATLAS_MAP_PIN_REMOVE);mapSnapshot(&after);mapCheckDiscovery(&before,&after);
    mapClose();
    puts("PASS cave player map opens on cave layer, shows visited terrain and unseen fog without changing journal");
}
static void mapCaveArchiveCheck(void)
{
    struct AtlasSaveState before,after;
    shot("build/atlas-emulator/map-cave-archive-field.ppm");
    mapOpen(ATLAS_DISCOVERY_SURFACE);mapSnapshot(&before);
    press(4);mapWait();
    assert(core->busRead8(core,symbol("sDiscoveryLayer"))==ATLAS_DISCOVERY_UNDERWATER);
    press(4);mapWait();
    assert(core->busRead8(core,symbol("sDiscoveryLayer"))==ATLAS_DISCOVERY_CAVE);
    assert(core->busRead8(core,symbol("sCaveOverview")));
    shot("build/atlas-emulator/map-cave-archive.ppm");
    press(1);mapWait(); // cursor is centered on the entrance just exited
    assert(core->busRead8(core,symbol("sDiscoveryLayer"))==ATLAS_DISCOVERY_CAVE);
    assert(!core->busRead8(core,symbol("sCaveOverview")) && mapExactColors());
    shot("build/atlas-emulator/map-cave-archive-local.ppm");
    mapSnapshot(&after);assert(!memcmp(&before,&after,sizeof(before)));
    mapRecenter();assert(core->busRead8(core,symbol("sDiscoveryLayer"))==ATLAS_DISCOVERY_SURFACE);
    mapClose();
    puts("PASS surface player opens known cave from separate archive without revealing any terrain");
}
static void mapPinChoose(unsigned action)
{
    press(1);
    assert(core->busRead8(core,symbol("sPinPanel")));
    for(unsigned i=0;core->busRead8(core,symbol("sPinAction"))!=action && i<ATLAS_MAP_PIN_ACTION_COUNT;i++)press(128);
    assert(core->busRead8(core,symbol("sPinAction"))==action);
    uint32_t text=core->busRead32(core,symbol("sPinActions")+action*4);
    static const char *const expected[]={
        [ATLAS_MAP_PIN_GUIDE]="Set / guide pin",
        [ATLAS_MAP_PIN_REMEMBER]="Remember pin only",
        [ATLAS_MAP_PIN_REMOVE]="Remove pin",
        [ATLAS_MAP_PIN_CLEAR]="Clear destination",
        [ATLAS_MAP_PIN_CANCEL]="Cancel"
    };
    char actual[40];mapDecode(text,actual,sizeof actual);
    assert(!strcmp(actual,expected[action]));
}
static void mapPinMenu(unsigned action)
{
    mapPinChoose(action);press(1);mapWait();
    assert(!core->busRead8(core,symbol("sPinPanel")));
}
static unsigned mapExactSurfaceAt(const struct AtlasSaveState *state,s32 x,s32 y);
static struct {s32 x,y;} heldPath[256];
static unsigned heldCount,heldMax,heldPrevious;
static void mapHeldTravel(unsigned keys,unsigned duration)
{
    uint32_t avatar=symbol("gPlayerAvatar");
    for(unsigned i=0;i<duration;i++)
    {
        frames(keys,1);
        s32 x,y;nativeWorldPosition(&x,&y,FALSE);
        unsigned id=core->busRead8(core,avatar+5);assert(id<16);
        uint32_t obj=objectsAddr+id*0x24;
        uint32_t save=core->busRead32(core,symbol("gSaveBlock1Ptr"));
        // Native previousCoords remains the last completed tile during a
        // stride; save position can already name the target of that stride.
        x+=(s16)core->busRead16(core,obj+0x14)-(s16)core->busRead16(core,save)-7;
        y+=(s16)core->busRead16(core,obj+0x16)-(s16)core->busRead16(core,save+2)-7;
        if(x<0)x+=ATLAS_WORLD_WIDTH;
        if(x>=ATLAS_WORLD_WIDTH)x-=ATLAS_WORLD_WIDTH;
        unsigned n=0;
        while(n<heldCount && (heldPath[n].x!=x || heldPath[n].y!=y))n++;
        if(n==heldCount)
        {
            assert(heldCount<256);
            heldPath[n].x=x;heldPath[n].y=y;heldCount++;
        }
        struct AtlasSaveState sample;mapSnapshot(&sample);
        unsigned total=mapExactCount(&sample,ATLAS_DISCOVERY_SURFACE);
        if(heldPrevious && total>=heldPrevious && total-heldPrevious>heldMax)
            heldMax=total-heldPrevious;
        heldPrevious=total;
    }
}
#include "emulator_pin_cue.inc"
static void mapRevampTour(uint32_t savePointer)
{
    if (getenv("ATLAS_PIN_CUE")) { fieldPinCueTour(); return; }
    struct AtlasSaveState initial,view,afterWalk,beforeDive,afterDive,afterSurface;
    mapSnapshot(&initial);
    assert(mapHistoryCount(&initial,ATLAS_DISCOVERY_SURFACE)>0);
    unsigned initialTiles=mapExactCount(&initial,ATLAS_DISCOVERY_SURFACE);
    assert(initialTiles>1 && initialTiles<=85);
    assert(!mapHistoryCount(&initial,ATLAS_DISCOVERY_UNDERWATER));
    assert(!mapHistoryCount(&initial,ATLAS_DISCOVERY_CAVE));
    mapOpen(ATLAS_DISCOVERY_SURFACE);
    mapSnapshot(&view);
    mapCheckDiscovery(&initial,&view);
    initial=view; // freeze the exact clock at map entry for subsequent read-only checks
    assert(mapExactColors()>0 && mapColorCount(0)>0);
    shot("build/atlas-emulator/map-local.ppm");
    /* Move the cursor, not the player. Distance exceeds the allowed sight
     * radius and the local window. No fine terrain may appear remotely. */
    s32 playerX,playerY;nativeWorldPosition(&playerX,&playerY,FALSE);
    // At zoom1 (4 tiles/cell) each discrete right tap pans eight cells.
    // Three taps move 96 tiles; zooming back must not recenter or uncover.
    mapZoom(1);for(unsigned i=0;i<3;i++)press(16);mapZoom(0);mapWait();
    assert(core->busRead32(core,symbol("sAtlasMapCursorX"))==(u32)(playerX+96)%ATLAS_WORLD_WIDTH);
    assert((s32)core->busRead32(core,symbol("sAtlasMapCursorY"))==playerY);
    assert(mapExactColors()==0 && mapColorCount(0)>0);
    shot("build/atlas-emulator/map-unknown-region.ppm");
    mapSnapshot(&view);assert(!memcmp(&initial,&view,sizeof(initial)));
    mapPinMenu(ATLAS_MAP_PIN_GUIDE);mapSnapshot(&view);
    assert(view.journal[ATLAS_DESTINATION_OFFSET]==1);
    const u8 *remotePin=view.journal+ATLAS_PIN_OFFSET;
    assert(readJournal32(remotePin)==(u32)(playerX+96)%ATLAS_WORLD_WIDTH && (s32)readJournal32(remotePin+4)==playerY);
    assert(!memcmp(initial.journal,view.journal,ATLAS_PIN_OFFSET));
    assert(!mapExactColors()); // pinning an unknown region does not reveal it
    shot("build/atlas-emulator/map-pin-in-fog.ppm");
    mapPinMenu(ATLAS_MAP_PIN_REMOVE);
    mapSnapshot(&view);assert(!memcmp(&initial,&view,sizeof(initial)));
    mapRecenter();
    for(unsigned z=1;z<=7;z++)
    {
        mapZoom(z);
        char path[80];snprintf(path,sizeof(path),"build/atlas-emulator/map-zoom-%u.ppm",z);
        shot(path);
    }
    assert(mapColorCount(12)>0); // public coarse continent outline
    mapSnapshot(&view);assert(!memcmp(&initial,&view,sizeof(initial)));
    puts("PASS eight native zoom levels, unknown local terrain stays black, world outline visible, map viewing read-only");
    mapZoom(0);mapRecenter();
    // Set, clear selection, reselect and remove a pin using only UI actions.
    press(16);mapWait();
    uint32_t pinX=(playerX+1)%ATLAS_WORLD_WIDTH,pinY=(u32)playerY;
    mapPinMenu(ATLAS_MAP_PIN_GUIDE);
    mapSnapshot(&view);
    assert(view.journal[ATLAS_DESTINATION_OFFSET]==1);
    const u8 *p=view.journal+ATLAS_PIN_OFFSET;
    assert(readJournal32(p)==pinX && readJournal32(p+4)==pinY && readJournal16(p+8)==1);
    assert(!memcmp(initial.journal,view.journal,ATLAS_PIN_OFFSET));
    mapPinMenu(ATLAS_MAP_PIN_CLEAR);
    mapSnapshot(&view);
    assert(!view.journal[ATLAS_DESTINATION_OFFSET]);
    assert(readJournal16(view.journal+ATLAS_PIN_OFFSET+8)==1);
    mapPinMenu(ATLAS_MAP_PIN_GUIDE);mapPinMenu(ATLAS_MAP_PIN_REMOVE);
    mapSnapshot(&view);
    assert(!view.journal[ATLAS_DESTINATION_OFFSET]);
    assert(!readJournal16(view.journal+ATLAS_PIN_OFFSET+8));
    mapPinMenu(ATLAS_MAP_PIN_GUIDE);mapRecenter();
    mapSnapshot(&view);assert(view.journal[ATLAS_DESTINATION_OFFSET]==1);
    unsigned char selected[ATLAS_MAP_PIN_COUNT*ATLAS_PIN_BYTES+1];
    memcpy(selected,view.journal+ATLAS_PIN_OFFSET,sizeof(selected));
    assert(!memcmp(initial.journal,view.journal,ATLAS_PIN_OFFSET));
    initial=view; // subsequent viewing must preserve the user's pin, too.
    shot("build/atlas-emulator/map-pin-guide.ppm");
    puts("PASS native cursor pins add/select, clear selection, remove, reselect and guide without exploration mutation");
    /* The player opens a different layer via SELECT. Viewing it cannot
     * fabricate underwater history or render actual underwater terrain. */
    press(4);mapWait();
    assert(core->busRead8(core,symbol("sDiscoveryLayer"))==ATLAS_DISCOVERY_UNDERWATER);
    assert(!mapExactColors());
    shot("build/atlas-emulator/map-undiscovered-underwater.ppm");
    mapSnapshot(&view);assert(!memcmp(&initial,&view,sizeof(initial)));
    mapClose();
    /* Natural walking path of the fixed riverbank start; no GEO TP. */
    int start=localPosition(savePointer);
    for(unsigned step=0;step<8;step++)
    {
        int pos=localPosition(savePointer);
        for(unsigned f=0;localPosition(savePointer)==pos && f<100;f++)frames(16,1);
        frames(0,32);
        assert(localPosition(savePointer)==pos/20*20+(pos%20+1)%20);
    }
    assert(localPosition(savePointer)!=start);
    mapSnapshot(&afterWalk);
    assert(mapExactCount(&afterWalk,ATLAS_DISCOVERY_SURFACE)>initialTiles);
    assert(!mapExactCount(&afterWalk,ATLAS_DISCOVERY_UNDERWATER) && !mapExactCount(&afterWalk,ATLAS_DISCOVERY_CAVE));
    mapCheckHistoryLayer(&initial,&afterWalk,ATLAS_DISCOVERY_UNDERWATER);
    mapCheckHistoryLayer(&initial,&afterWalk,ATLAS_DISCOVERY_CAVE);
    puts("PASS genuine field movement records discovery, unlike map panning");
    /* Return eastward walk to known spawn via matching west steps, then
     * use the already qualified river dive route. */
    // Actual route is supplied by fixed RTC. Move back to exact spawn first.
    for(unsigned step=0;step<8;step++)
    {
        int pos=localPosition(savePointer);
        for(unsigned f=0;localPosition(savePointer)==pos && f<100;f++)frames(32,1);
        frames(0,32);
        assert(localPosition(savePointer)==pos/20*20+(pos%20+19)%20);
    }
    frames(0,60);assert(localPosition(savePointer)==start);
    mapHeldTravel(34,100);mapHeldTravel(130,140);mapHeldTravel(34,130);mapHeldTravel(0,60);
    struct AtlasSaveState held;mapSnapshot(&held);
    unsigned occupiedExact=0;
    for(unsigned i=0;i<heldCount;i++)
        occupiedExact+=mapExactSurfaceAt(&held,heldPath[i].x,heldPath[i].y);
    printf("Held travel: %u/%u completed positions exact, peak %u new tiles/frame\n",occupiedExact,heldCount,heldMax);
    assert(heldCount>=10 && occupiedExact==heldCount && heldMax<=8);

    assert(core->busRead8(core,symbol("sSwimming")));
    mapSnapshot(&beforeDive);
    assert(!mapHistoryCount(&beforeDive,ATLAS_DISCOVERY_UNDERWATER));
    frames(1,4);frames(0,60);
    assert(core->busRead16(core,symbol("sBreath"))>400);
    mapSnapshot(&afterDive);
    assert(mapHistoryCount(&afterDive,ATLAS_DISCOVERY_UNDERWATER)>0);
    mapCheckHistoryLayer(&beforeDive,&afterDive,ATLAS_DISCOVERY_SURFACE);
    assert(mapExactCount(&beforeDive,ATLAS_DISCOVERY_SURFACE)==mapExactCount(&afterDive,ATLAS_DISCOVERY_SURFACE));
    assert(mapExactCount(&afterDive,ATLAS_DISCOVERY_UNDERWATER)>1);
    mapCheckHistoryLayer(&beforeDive,&afterDive,ATLAS_DISCOVERY_CAVE);
    mapOpen(ATLAS_DISCOVERY_UNDERWATER);
    assert(mapExactColors()>0);
    shot("build/atlas-emulator/map-underwater.ppm");
    mapSnapshot(&view);assert(!memcmp(view.journal,afterDive.journal,sizeof(view.journal)));
    mapClose();
    frames(1,4);frames(0,60);
    assert(!core->busRead16(core,symbol("sBreath")));
    mapSnapshot(&afterSurface);
    mapCheckHistoryLayer(&afterDive,&afterSurface,ATLAS_DISCOVERY_UNDERWATER);
    mapOpen(ATLAS_DISCOVERY_SURFACE);
    mapClose();
    puts("PASS natural dive opens independent underwater discovery map; surfacing retains underwater history");
    /* Test save/Continue with native flash, without introducing a test
     * journal, modified seed, or teleport. */
    featureColdContinue(50);
    mapSnapshot(&view);
    mapCheckHistoryLayer(&afterSurface,&view,ATLAS_DISCOVERY_UNDERWATER);
    assert(!memcmp(selected,view.journal+ATLAS_PIN_OFFSET,sizeof(selected)));
    mapOpen(ATLAS_DISCOVERY_SURFACE);shot("build/atlas-emulator/map-pins-continue.ppm");mapClose();
    puts("PASS map revamp: separate surface/underwater discovery retained by native save and Continue");
}

static unsigned mapExactSurfaceAt(const struct AtlasSaveState *state,s32 x,s32 y)
{
    assert(x>=0 && x<ATLAS_WORLD_WIDTH && y>=-ATLAS_WORLD_HALF_HEIGHT && y<ATLAS_WORLD_HALF_HEIGHT);
    s32 cx=x/20,cy=y>=0?y/20:(y-19)/20;
    unsigned tile=(y-cy*20)*20+x%20;
    unsigned at=0;
    for(unsigned i=0;i<state->count;i++)
    {
        const u8 *p=state->journal+at;
        assert(at+7<=ATLAS_DISCOVERY_BYTES);
        unsigned packed=readJournal24(p),kind=packed>>22;
        assert(kind<ATLAS_DISCOVERY_LAYER_COUNT);
        unsigned h=kind==ATLAS_DISCOVERY_CAVE?8:7,fmt=p[h-1],runs=fmt&127;
        unsigned size=h+(runs?runs*4:50);
        assert(runs<=12 && at+size<=ATLAS_DISCOVERY_BYTES);
        if(kind==ATLAS_DISCOVERY_SURFACE && (s32)(packed&0x3fffff)==cx
          && (s32)readJournal24(p+3)-ATLAS_WORLD_HALF_HEIGHT/20==cy)
        {
            if(!runs)return (p[h+tile/8]>>(tile%8))&1;
            unsigned t=fmt&128?(tile%20)*20+tile/20:tile;
            for(unsigned j=0;j<runs;j++)
                if(t>=readJournal16(p+h+4*j) && t<=readJournal16(p+h+4*j+2))return 1;
            return 0;
        }
        at+=size;
    }
    return 0;
}
static unsigned mapHistoryAt(const struct AtlasSaveState *state,unsigned layer,s32 x,s32 y)
{
    unsigned col=(u64)(u32)x*ATLAS_HISTORY_WIDTH/ATLAS_WORLD_WIDTH;
    unsigned row=(u64)(u32)(y+ATLAS_WORLD_HALF_HEIGHT)*ATLAS_HISTORY_HEIGHT/(2u*ATLAS_WORLD_HALF_HEIGHT);
    unsigned bit=row*ATLAS_HISTORY_WIDTH+col;
    return (state->journal[ATLAS_HISTORY_OFFSET+layer*ATLAS_HISTORY_BYTES+bit/8]>>(bit%8))&1;
}
static void journalWrite24(u8 *p,unsigned value)
{
    p[0]=value;p[1]=value>>8;p[2]=value>>16;
}
static void legacyTileEntry(u8 *p,s32 x,s32 y)
{
    s32 cy=y>=0?y/20:(y-19)/20;
    unsigned tile=(y-cy*20)*20+x%20;
    journalWrite24(p,x/20);journalWrite24(p+3,cy+ATLAS_WORLD_HALF_HEIGHT/20);
    p[6]=1; // v2 one row-major inclusive interval
    p[7]=p[9]=tile;p[8]=p[10]=tile>>8;
}
static void mapV2ContinueFixture(uint32_t savePointer)
{
    /* Explicit controlled fixture, not natural exploration evidence: use a
     * disposable new game, replace only its journal with valid v2 bytes,
     * use the real Save menu to produce valid native sectors, then cold
     * Continue through the actual migration path. No supplied player save. */
    struct AtlasSaveState legacy,after;
    mapSnapshot(&legacy);
    (void)savePointer;
    s32 x,y;nativeWorldPosition(&x,&y,FALSE);
    const s32 rx=ATLAS_WORLD_WIDTH-1,ry=-ATLAS_WORLD_HALF_HEIGHT;
    assert(x/20!=rx/20 || y/20!=ry/20);
    legacy.version=2;legacy.count=2;
    memset(legacy.journal,0,sizeof(legacy.journal));
    legacyTileEntry(legacy.journal,x,y);legacyTileEntry(legacy.journal+11,rx,ry);
    uint32_t address=core->busRead32(core,symbol("gSaveBlock3Ptr"));
    for(unsigned i=0;i<sizeof(legacy);i++)core->busWrite8(core,address+i,((const u8*)&legacy)[i]);
    puts("CONTROLLED V2 migration fixture: two exact historical tiles, one at the current position and one seam/polar boundary. Disposable save only.");
    saveGame(1);
    bytes(core->busRead32(core,symbol("gSaveBlock3Ptr")),&legacy,sizeof(legacy));
    assert(legacy.version==2 && legacy.count==2);
    unsigned savedGeneration=core->busRead16(core,symbol("sAtlasGenerationVersion"));
    core->reset(core);
    unsigned began=0,f;
    for(f=0;f<18000;f++)
    {
        unsigned keys=f<1200 && f%60<2?((f%120<60)?8:1):0;
        frames(keys,1);
        if(!began && core->busRead8(core,creationStateAddr)==1)began=elapsedFrames;
        if(f>120 && core->busRead8(core,creationStateAddr)==3)break;
    }
    assert(f<18000 && began);settle();frames(0,60);
    assert(core->busRead16(core,symbol("sAtlasGenerationVersion"))==savedGeneration);
    mapSnapshot(&after);
    assert(after.seed==legacy.seed && after.seconds>=legacy.seconds);
    assert(mapExactSurfaceAt(&after,x,y) && mapExactSurfaceAt(&after,rx,ry));
    assert(mapHistoryAt(&after,ATLAS_DISCOVERY_SURFACE,x,y));
    assert(mapHistoryAt(&after,ATLAS_DISCOVERY_SURFACE,rx,ry));
    assert(!mapHistoryCount(&after,ATLAS_DISCOVERY_UNDERWATER) && !mapHistoryCount(&after,ATLAS_DISCOVERY_CAVE));
    assert(!after.journal[ATLAS_DESTINATION_OFFSET]);
    for(unsigned i=0;i<ATLAS_MAP_PIN_COUNT*ATLAS_PIN_BYTES;i++)assert(!after.journal[ATLAS_PIN_OFFSET+i]);
    mapOpen(ATLAS_DISCOVERY_SURFACE);mapZoom(7);
    shot("build/atlas-emulator/map-migrated-v2.ppm");mapClose();
    puts("PASS controlled v2 native Save/reset/Continue: seed/time, exact tiles, coarse history preserved; independent layers and pins empty");
}
