#include "global.h"
#include "atlas_world.h"
#include "atlas_state.h"
#include "atlas_cave_survey.h"

/* Surface/underwater: old 6-coordinate-byte + 1-format-byte encoding;
 * the upper two X bits now carry the layer. Cave: a seventh coordinate byte
 * carries the upper four bits of absolute X and the upper bit of biased Y.
 * Runs are inclusive u16 tile intervals; transpose compresses vertical
 * paths. Fragmented coverage falls back to an exact 50-byte bitmap. */
#define X_LOW22 0x3FFFFFu
#define Y_LOW24 0xFFFFFFu
#define FORMAT_LIMIT 12

static u32 Read24(const u8 *p) { return p[0] | ((u32)p[1]<<8) | ((u32)p[2]<<16); }
static void Write24(u8 *p, u32 n) {p[0]=n;p[1]=n>>8;p[2]=n>>16;}
static u16 Read16(const u8 *p) {return p[0] | ((u16)p[1]<<8);}
static void Write16(u8 *p, u16 n) {p[0]=n;p[1]=n>>8;}
static u32 Read32(const u8 *p) {return Read24(p)|((u32)p[3]<<24);}
static void Write32(u8 *p,u32 n) {Write24(p,n);p[3]=n>>24;}
static u16 Transpose(u16 n) {return (n%20)*20+n/20;}
/* A transposed sequence walks 0,20,...,380,1,21,...; avoid a
 * Thumb software divide for every bit in the codec's hot loops. */
static inline u16 NextTranspose(u16 n) {n+=20;return n>=400?n-399:n;}
static bool8 Bit(const u8 *bits, u16 n) {return !!(bits[n/8] & (1<<(n%8)));}
static void SetBit(u8 *bits,u16 n) {bits[n/8]|=1<<(n%8);}
static bool8 Coordinates(s32 *x, s32 y)
{
    if (y < -ATLAS_WORLD_HALF_HEIGHT || y >= ATLAS_WORLD_HALF_HEIGHT) return FALSE;
    *x %= ATLAS_WORLD_WIDTH; if (*x < 0) *x += ATLAS_WORLD_WIDTH;
    return TRUE;
}
static bool8 WorldValid(s32 x,s32 y)
{
    return x>=0 && x<ATLAS_WORLD_WIDTH && y>=-ATLAS_WORLD_HALF_HEIGHT && y<ATLAS_WORLD_HALF_HEIGHT;
}
static s32 ChunkY(s32 y) {return y >= 0 ? y/20 : (y-19)/20;}
static u16 TileIndex(s32 x,s32 y) {return (y-ChunkY(y)*20)*20+x%20;}
static u16 HistoryIndex(s32 x,s32 y)
{
    // Both products fit u32; avoid 64-bit arithmetic on ARM7.
    u32 col=((u32)x*ATLAS_HISTORY_WIDTH)/ATLAS_WORLD_WIDTH;
    u32 row=((u32)(y+ATLAS_WORLD_HALF_HEIGHT)*ATLAS_HISTORY_HEIGHT)/(2u*ATLAS_WORLD_HALF_HEIGHT);
    return row*ATLAS_HISTORY_WIDTH+col;
}
static u8 *HistoryBits(struct AtlasSaveState *state,u8 layer)
{
    return state->journal+ATLAS_HISTORY_OFFSET+ATLAS_HISTORY_BYTES*layer;
}
static const u8 *ReadHistoryBits(const struct AtlasSaveState *state,u8 layer)
{
    return state->journal+ATLAS_HISTORY_OFFSET+ATLAS_HISTORY_BYTES*layer;
}
static bool8 Current(const struct AtlasSaveState *state)
{
    return state && state->magic==ATLAS_STATE_MAGIC && state->version==ATLAS_STATE_VERSION
        && state->count<=ATLAS_DISCOVERY_MAX_CHUNKS;
}
bool8 AtlasState_HistoryCell(const struct AtlasSaveState *state,u8 layer,u8 col,u8 row)
{
    return Current(state) && layer<ATLAS_DISCOVERY_LAYER_COUNT
        && col<ATLAS_HISTORY_WIDTH && row<ATLAS_HISTORY_HEIGHT
        && Bit(ReadHistoryBits(state,layer),row*ATLAS_HISTORY_WIDTH+col);
}
bool8 AtlasState_History(const struct AtlasSaveState *state,u8 layer,s32 worldX,s32 worldY)
{
    return Current(state) && layer<ATLAS_DISCOVERY_LAYER_COUNT && Coordinates(&worldX,worldY)
        && Bit(ReadHistoryBits(state,layer),HistoryIndex(worldX,worldY));
}

/* Parse a bounded record header without touching the pixel payload. v2
 * strictly accepts surface headers only. No malformed value can reach a
 * coordinate conversion or a bit-array lookup. */
static u16 Header(const u8 *data,u16 at,u16 limit,bool8 legacy,struct AtlasDiscoveryChunk *out,u8 *header)
{
    u8 format,runs,layer,h;
    u32 a,b;
    u16 size;
    if (at+7>limit) return 0;
    a=Read24(data+at);b=Read24(data+at+3);
    layer=a>>22;
    if (layer>=ATLAS_DISCOVERY_LAYER_COUNT || (legacy && layer!=ATLAS_DISCOVERY_SURFACE)) return 0;
    h=layer==ATLAS_DISCOVERY_CAVE?8:7;
    if (at+h>limit) return 0;
    out->layer=layer;
    if (layer==ATLAS_DISCOVERY_CAVE)
    {
        u8 high=data[at+6];
        if (high&0xE0) return 0;
        out->x=(a&X_LOW22)|((u32)(high&15)<<22);
        out->y=(s32)(b|((u32)(high&16)<<20))-ATLAS_WORLD_HALF_HEIGHT;
        if (!WorldValid(out->x,out->y)) return 0;
    }
    else
    {
        out->x=a&X_LOW22;
        out->y=(s32)b-ATLAS_WORLD_HALF_HEIGHT/20;
        if (out->x>=ATLAS_WORLD_WIDTH/20 || out->y < -ATLAS_WORLD_HALF_HEIGHT/20
         || out->y>=ATLAS_WORLD_HALF_HEIGHT/20) return 0;
    }
    format=data[at+h-1];runs=format&127;
    if (runs>FORMAT_LIMIT || format==128) return 0;
    size=h+(runs?runs*4:ATLAS_VISIT_BYTES);
    if (at+size>limit) return 0;
    *header=h;
    return size;
}
static bool8 Decode(const u8 *data,u16 at,u16 limit,bool8 legacy,struct AtlasDiscoveryChunk *out)
{
    unsigned i,j;
    u16 previous=0;
    u8 format,h;
    if (!Header(data,at,limit,legacy,out,&h)) return FALSE;
    memset(out->tiles,0,sizeof(out->tiles));
    format=data[at+h-1];
    if (!format) memcpy(out->tiles,data+at+h,ATLAS_VISIT_BYTES);
    else for (i=0;i<(format&127);i++)
    {
        u16 start=Read16(data+at+h+i*4),end=Read16(data+at+h+2+i*4);
        if (start>end || end>=400 || (i && start<=previous+1)) return FALSE;
        u16 bit=format&128?Transpose(start):start;
        for (j=start;j<=end;j++)
        {
            SetBit(out->tiles,bit);
            bit=format&128?NextTranspose(bit):bit+1;
        }
        previous=end;
    }
    for (i=0;i<ATLAS_VISIT_BYTES;i++) if (out->tiles[i]) return TRUE;
    return FALSE;
}
static u8 Runs(const u8 *bits,bool8 transpose)
{
    u16 i,bit=0;
    u8 count=0;
    bool8 last=FALSE;
    for (i=0;i<400;i++)
    {
        bool8 current=Bit(bits,bit);
        if (current && !last && ++count>FORMAT_LIMIT) return FORMAT_LIMIT+1;
        last=current;bit=transpose?NextTranspose(bit):bit+1;
    }
    return count;
}
static u16 Encode(const struct AtlasDiscoveryChunk *chunk,u8 out[58])
{
    u8 row=Runs(chunk->tiles,FALSE),col=Runs(chunk->tiles,TRUE),runs,h=7;
    bool8 transpose=col<row,last=FALSE;
    u16 i,start=0,at,bit=0;
    runs=transpose?col:row;
    if (chunk->layer==ATLAS_DISCOVERY_CAVE)
    {
        u32 y=chunk->y+ATLAS_WORLD_HALF_HEIGHT;
        Write24(out,(chunk->x&X_LOW22)|((u32)chunk->layer<<22));
        Write24(out+3,y&Y_LOW24);
        out[6]=((u32)chunk->x>>22)|((y>>24)<<4);
        h=8;
    }
    else
    {
        Write24(out,chunk->x|((u32)chunk->layer<<22));
        Write24(out+3,chunk->y+ATLAS_WORLD_HALF_HEIGHT/20);
    }
    if (runs>FORMAT_LIMIT)
    {
        out[h-1]=0;memcpy(out+h,chunk->tiles,ATLAS_VISIT_BYTES);return h+ATLAS_VISIT_BYTES;
    }
    out[h-1]=runs|(transpose?128:0);at=h;
    for (i=0;i<=400;i++)
    {
        bool8 current=i<400 && Bit(chunk->tiles,bit);
        if (current && !last) start=i;
        if (!current && last) {Write16(out+at,start);Write16(out+at+2,i-1);at+=4;}
        last=current;bit=transpose?NextTranspose(bit):bit+1;
    }
    return at;
}
static bool8 Same(const struct AtlasDiscoveryChunk *a,const struct AtlasDiscoveryChunk *b)
{
    return a->layer==b->layer && a->x==b->x && a->y==b->y;
}
static bool8 KeyFor(u8 layer,s32 x,s32 y,s32 caveX,s32 caveY,struct AtlasDiscoveryChunk *key,u16 *tile)
{
    if (layer>=ATLAS_DISCOVERY_LAYER_COUNT) return FALSE;
    key->layer=layer;
    if (layer==ATLAS_DISCOVERY_CAVE)
    {
        if (x<0 || x>=20 || y<0 || y>=20 || !Coordinates(&caveX,caveY)) return FALSE;
        key->x=caveX;key->y=caveY;*tile=y*20+x;
    }
    else
    {
        if (!Coordinates(&x,y)) return FALSE;
        key->x=x/20;key->y=ChunkY(y);*tile=TileIndex(x,y);
    }
    return TRUE;
}
static u16 RecordHistoryIndex(const struct AtlasDiscoveryChunk *key,u16 tile)
{
    if (key->layer==ATLAS_DISCOVERY_CAVE) return HistoryIndex(key->x,key->y);
    return HistoryIndex(key->x*20+tile%20,key->y*20+tile/20);
}

/* v3 pin metadata: low two bits = layer+1 (0 empty), upper 9 bits
 * contain the cave-local tile only for cave pins. Stored X/Y always
 * canonical absolute coordinates; cave pins store their entrance instead. */
static bool8 DecodePin(const u8 *data,struct AtlasMapPin *out)
{
    u16 meta=Read16(data+8),tile=meta>>2;
    u8 kind=meta&3;
    s32 x=(s32)Read32(data),y=(s32)Read32(data+4);
    if (!kind || !WorldValid(x,y)) return FALSE;
    out->layer=kind-1;
    if (out->layer==ATLAS_DISCOVERY_CAVE)
    {
        if (tile>=400) return FALSE;
        out->x=tile%20;out->y=tile/20;out->caveX=x;out->caveY=y;
    }
    else
    {
        if (tile) return FALSE;
        out->x=x;out->y=y;out->caveX=out->caveY=0;
    }
    return TRUE;
}
bool8 AtlasState_GetPin(const struct AtlasSaveState *state,u8 slot,struct AtlasMapPin *out)
{
    return Current(state) && slot<ATLAS_MAP_PIN_COUNT && out
        && DecodePin(state->journal+ATLAS_PIN_OFFSET+slot*ATLAS_PIN_BYTES,out);
}
bool8 AtlasState_SetPin(struct AtlasSaveState *state,u8 slot,const struct AtlasMapPin *pin)
{
    s32 x,y;
    u16 meta;
    u8 *p;
    if (!Current(state) || slot>=ATLAS_MAP_PIN_COUNT || !pin || pin->layer>=ATLAS_DISCOVERY_LAYER_COUNT) return FALSE;
    meta=pin->layer+1;
    if (pin->layer==ATLAS_DISCOVERY_CAVE)
    {
        if (pin->x<0 || pin->x>=20 || pin->y<0 || pin->y>=20) return FALSE;
        meta|=(pin->y*20+pin->x)<<2;x=pin->caveX;y=pin->caveY;
    }
    else {x=pin->x;y=pin->y;}
    if (!Coordinates(&x,y)) return FALSE;
    p=state->journal+ATLAS_PIN_OFFSET+slot*ATLAS_PIN_BYTES;
    Write32(p,x);Write32(p+4,y);Write16(p+8,meta);
    return TRUE;
}
bool8 AtlasState_ClearPin(struct AtlasSaveState *state,u8 slot)
{
    if (!Current(state) || slot>=ATLAS_MAP_PIN_COUNT) return FALSE;
    memset(state->journal+ATLAS_PIN_OFFSET+slot*ATLAS_PIN_BYTES,0,ATLAS_PIN_BYTES);
    if (state->journal[ATLAS_DESTINATION_OFFSET]==slot+1) state->journal[ATLAS_DESTINATION_OFFSET]=0;
    return TRUE;
}
u8 AtlasState_GetDestination(const struct AtlasSaveState *state)
{
    struct AtlasMapPin pin;
    u8 slot;
    if (!Current(state) || !state->journal[ATLAS_DESTINATION_OFFSET]) return ATLAS_PIN_NONE;
    slot=state->journal[ATLAS_DESTINATION_OFFSET]-1;
    return AtlasState_GetPin(state,slot,&pin)?slot:ATLAS_PIN_NONE;
}
bool8 AtlasState_SetDestination(struct AtlasSaveState *state,u8 slot)
{
    struct AtlasMapPin pin;
    if (!Current(state)) return FALSE;
    if (slot!=ATLAS_PIN_NONE && !AtlasState_GetPin(state,slot,&pin)) return FALSE;
    state->journal[ATLAS_DESTINATION_OFFSET]=slot==ATLAS_PIN_NONE?0:slot+1;
    return TRUE;
}
void AtlasState_Init(struct AtlasSaveState *state,u32 seed)
{
    memset(state,0,sizeof(*state));state->magic=ATLAS_STATE_MAGIC;
    state->version=ATLAS_STATE_VERSION;state->seed=seed;
}
u16 AtlasState_UsedBytes(const struct AtlasSaveState *state)
{
    u16 at=0,size,limit;
    unsigned i;
    struct AtlasDiscoveryChunk key;
    u8 h;
    if (!state) return ATLAS_JOURNAL_BYTES;
    if (state->version==1) return state->count<=ATLAS_JOURNAL_CHUNKS?state->count*sizeof(state->visited[0]):ATLAS_JOURNAL_BYTES;
    if (state->version!=2 && state->version!=ATLAS_STATE_VERSION) return ATLAS_JOURNAL_BYTES;
    limit=state->version==2?ATLAS_JOURNAL_BYTES:ATLAS_DISCOVERY_BYTES;
    if (state->count>limit/11) return limit;
    for (i=0;i<state->count;i++)
    {
        size=Header(state->journal,at,limit,state->version==2,&key,&h);
        if (!size) return limit;
        at+=size;
    }
    return at;
}
bool8 AtlasState_GetDiscoveryChunk(const struct AtlasSaveState *state,u8 index,struct AtlasDiscoveryChunk *out)
{
    u16 at=0,size,limit;
    unsigned i;
    u8 h;
    if (!state || !out || index>=state->count) return FALSE;
    if (state->version==1)
    {
        if (state->count>ATLAS_JOURNAL_CHUNKS) return FALSE;
        out->x=state->visited[index].x;out->y=state->visited[index].y;out->layer=ATLAS_DISCOVERY_SURFACE;
        memcpy(out->tiles,state->visited[index].tiles,ATLAS_VISIT_BYTES);
        return TRUE;
    }
    if (state->version!=2 && state->version!=ATLAS_STATE_VERSION) return FALSE;
    limit=state->version==2?ATLAS_JOURNAL_BYTES:ATLAS_DISCOVERY_BYTES;
    if (state->count>limit/11) return FALSE;
    for (i=0;i<index;i++) {size=Header(state->journal,at,limit,state->version==2,out,&h);if (!size) return FALSE;at+=size;}
    return Decode(state->journal,at,limit,state->version==2,out);
}
bool8 AtlasState_GetChunk(const struct AtlasSaveState *state,u8 index,struct AtlasVisitedChunk *out)
{
    struct AtlasDiscoveryChunk chunk;
    unsigned i;
    if (!state || !out) return FALSE;
    for (i=0;i<state->count;i++)
    {
        if (!AtlasState_GetDiscoveryChunk(state,i,&chunk)) return FALSE;
        if (chunk.layer!=ATLAS_DISCOVERY_SURFACE) continue;
        if (index--) continue;
        out->x=chunk.x;out->y=chunk.y;memcpy(out->tiles,chunk.tiles,ATLAS_VISIT_BYTES);
        return TRUE;
    }
    return FALSE;
}

bool8 AtlasState_Valid(const struct AtlasSaveState *state,u32 seed)
{
    unsigned i,j;
    u16 at=0,limit=ATLAS_JOURNAL_BYTES;
    if (!state || state->magic!=ATLAS_STATE_MAGIC || state->seed!=seed || state->frames>=60
     || (state->version!=1 && state->version!=2 && state->version!=ATLAS_STATE_VERSION)
     || state->count>(state->version==1?ATLAS_JOURNAL_CHUNKS:state->version==2?ATLAS_JOURNAL_MAX_CHUNKS:ATLAS_DISCOVERY_MAX_CHUNKS)) return FALSE;
    if (state->version==ATLAS_STATE_VERSION) limit=ATLAS_DISCOVERY_BYTES;
    for (i=0;i<state->count;i++)
    {
        struct AtlasDiscoveryChunk a,b;
        bool8 nonempty=FALSE;
        u16 other=0,size;
        u8 h;
        if (state->version==1)
        {
            if (!AtlasState_GetDiscoveryChunk(state,i,&a) || a.x<0 || a.x>=ATLAS_WORLD_WIDTH/20
             || a.y< -ATLAS_WORLD_HALF_HEIGHT/20 || a.y>=ATLAS_WORLD_HALF_HEIGHT/20) return FALSE;
            for (j=0;j<ATLAS_VISIT_BYTES;j++) if (a.tiles[j]) nonempty=TRUE;
            if (!nonempty) return FALSE;
        }
        else
        {
            size=Header(state->journal,at,limit,state->version==2,&a,&h);
            if (!size || !Decode(state->journal,at,limit,state->version==2,&a)) return FALSE;
            at+=size;
            // Every exact tile must have matching history; otherwise compaction
            // could turn an established visit into unknown.
            if (state->version==ATLAS_STATE_VERSION)
            {
                const u8 *bits=ReadHistoryBits(state,a.layer);
                u16 first=RecordHistoryIndex(&a,0);
                if (a.layer==ATLAS_DISCOVERY_CAVE || first==RecordHistoryIndex(&a,399))
                {
                    if (!Bit(bits,first)) return FALSE;
                }
                else for (j=0;j<400;j++)
                    if (Bit(a.tiles,j) && !Bit(bits,RecordHistoryIndex(&a,j))) return FALSE;
            }
        }
        for (j=0;j<i;j++)
        {
            if (state->version==1)
            {
                b.layer=ATLAS_DISCOVERY_SURFACE;b.x=state->visited[j].x;b.y=state->visited[j].y;
            }
            else
            {
                size=Header(state->journal,other,limit,state->version==2,&b,&h);
                if (!size) return FALSE;
                other+=size;
            }
            if (Same(&a,&b)) return FALSE;
        }
    }
    if (state->version==ATLAS_STATE_VERSION)
    {
        struct AtlasMapPin pin;
        for (i=0;i<ATLAS_MAP_PIN_COUNT;i++)
        {
            const u8 *p=state->journal+ATLAS_PIN_OFFSET+i*ATLAS_PIN_BYTES;
            if (Read16(p+8)==0)
            {
                if (Read32(p)||Read32(p+4)) return FALSE;
            }
            else if (!DecodePin(p,&pin)) return FALSE;
        }
        if (state->journal[ATLAS_DESTINATION_OFFSET] && AtlasState_GetDestination(state)==ATLAS_PIN_NONE) return FALSE;
    }
    return TRUE;
}
bool8 AtlasState_Upgrade(struct AtlasSaveState *state)
{
    unsigned i,t,remove=0;
    u16 at=0,size,used,drop=0;
    u8 history[ATLAS_HISTORY_BYTES]={0},h;
    struct AtlasDiscoveryChunk chunk;
    if (!state || !AtlasState_Valid(state,state->seed)) return FALSE;
    if (state->version==ATLAS_STATE_VERSION) return TRUE;
    if (state->version==1)
    {
        for (i=0;i<state->count;i++)
        {
            u8 encoded[58];
            AtlasState_GetDiscoveryChunk(state,i,&chunk);
            // v2 surface encoding is at most 57B vs old 60B, so conversion
            // compacts in-place without overwriting any unread entry.
            size=Encode(&chunk,encoded);
            memcpy(state->journal+at,encoded,size);at+=size;
        }
        state->version=2;
    }
    // Build history before moving or discarding any old journal bytes.
    // A single 144-byte temporary bitmap suffices: all legacy visits surface.
    at=0;
    for (i=0;i<state->count;i++)
    {
        size=Header(state->journal,at,ATLAS_JOURNAL_BYTES,TRUE,&chunk,&h);
        Decode(state->journal,at,ATLAS_JOURNAL_BYTES,TRUE,&chunk);
        u16 first=RecordHistoryIndex(&chunk,0);
        if (first==RecordHistoryIndex(&chunk,399)) SetBit(history,first);
        else for (t=0;t<400;t++) if (Bit(chunk.tiles,t)) SetBit(history,RecordHistoryIndex(&chunk,t));
        at+=size;
    }
    used=at;
    while (used-drop>ATLAS_DISCOVERY_BYTES)
    {
        size=Header(state->journal,drop,ATLAS_JOURNAL_BYTES,TRUE,&chunk,&h);
        drop+=size;remove++;
    }
    memmove(state->journal,state->journal+drop,used-drop);
    memset(state->journal+used-drop,0,ATLAS_JOURNAL_BYTES-(used-drop));
    memcpy(state->journal+ATLAS_HISTORY_OFFSET,history,sizeof(history));
    state->count-=remove;state->version=ATLAS_STATE_VERSION;
    return TRUE;
}
enum AtlasDiscoveryStatus AtlasState_Query(const struct AtlasSaveState *state,u8 layer,s32 x,s32 y,s32 caveX,s32 caveY)
{
    unsigned i;
    struct AtlasDiscoveryChunk key,chunk;
    u16 at=0,size,limit,tile;
    u8 h;
    if (!state || state->magic!=ATLAS_STATE_MAGIC || !KeyFor(layer,x,y,caveX,caveY,&key,&tile)) return ATLAS_DISCOVERY_UNKNOWN;
    if (!Current(state))
    {
        // Read-only compatibility before migration; old data is surface only.
        if (layer!=ATLAS_DISCOVERY_SURFACE || (state->version!=1 && state->version!=2)) return ATLAS_DISCOVERY_UNKNOWN;
        if (state->version==1)
        {
            for (i=0;i<state->count && i<ATLAS_JOURNAL_CHUNKS;i++)
                if (state->visited[i].x==key.x && state->visited[i].y==key.y)
                    return Bit(state->visited[i].tiles,tile)?ATLAS_DISCOVERY_EXACT:ATLAS_DISCOVERY_UNKNOWN;
            return ATLAS_DISCOVERY_UNKNOWN;
        }
        if (state->count>ATLAS_JOURNAL_MAX_CHUNKS) return ATLAS_DISCOVERY_UNKNOWN;
    }
    limit=state->version==2?ATLAS_JOURNAL_BYTES:ATLAS_DISCOVERY_BYTES;
    for (i=0;i<state->count;i++)
    {
        size=Header(state->journal,at,limit,state->version==2,&chunk,&h);
        if (!size) return ATLAS_DISCOVERY_UNKNOWN;
        if (Same(&key,&chunk))
        {
            if (!Decode(state->journal,at,limit,state->version==2,&chunk)) return ATLAS_DISCOVERY_UNKNOWN;
            if (Bit(chunk.tiles,tile)) return ATLAS_DISCOVERY_EXACT;
            break;
        }
        at+=size;
    }
    // A macro cave visit cannot establish that any other entrance/local tile
    // was seen. Keep cave-local detail dark unless exact.
    if (Current(state) && layer!=ATLAS_DISCOVERY_CAVE
     && Bit(ReadHistoryBits(state,layer),RecordHistoryIndex(&key,tile))) return ATLAS_DISCOVERY_COARSE;
    return ATLAS_DISCOVERY_UNKNOWN;
}
bool8 AtlasState_Explored(const struct AtlasSaveState *state,s32 x,s32 y)
{
    return AtlasState_Query(state,ATLAS_DISCOVERY_SURFACE,x,y,0,0)==ATLAS_DISCOVERY_EXACT;
}
/* Most 20x20 chunks are wholly inside one 48x24 history cell. For the
 * rare crossing sample only indicated bits, not whole cells. */
static void AddHistory(struct AtlasSaveState *state,const struct AtlasDiscoveryChunk *marked)
{
    u8 *bits=HistoryBits(state,marked->layer);
    u16 first=RecordHistoryIndex(marked,0);
    if (marked->layer==ATLAS_DISCOVERY_CAVE || first==RecordHistoryIndex(marked,399))
        SetBit(bits,first);
    else
        for (unsigned i=0;i<400;i++)
            if (Bit(marked->tiles,i)) SetBit(bits,RecordHistoryIndex(marked,i));
}
bool8 AtlasState_MarkChunk(struct AtlasSaveState *state,const struct AtlasDiscoveryChunk *marked)
{
    struct AtlasDiscoveryChunk chunk,header;
    u8 encoded[58],h;
    u16 at=0,size,used,hit=0,old=0,drop=0;
    unsigned i,remove=0;
    bool8 nonempty=FALSE,changed=FALSE;
    if (!Current(state) || !marked || marked->layer>=ATLAS_DISCOVERY_LAYER_COUNT) return FALSE;
    if (marked->layer==ATLAS_DISCOVERY_CAVE)
    {
        if (!WorldValid(marked->x,marked->y)) return FALSE;
    }
    else if (marked->x<0 || marked->x>=ATLAS_WORLD_WIDTH/20 || marked->y< -ATLAS_WORLD_HALF_HEIGHT/20
          || marked->y>=ATLAS_WORLD_HALF_HEIGHT/20) return FALSE;
    for (i=0;i<ATLAS_VISIT_BYTES;i++) if (marked->tiles[i]) {nonempty=TRUE;break;}
    if (!nonempty) return FALSE;
    for (i=0;i<state->count;i++)
    {
        size=Header(state->journal,at,ATLAS_DISCOVERY_BYTES,FALSE,&header,&h);
        if (!size) return FALSE;
        if (Same(marked,&header))
        {
            if (!Decode(state->journal,at,ATLAS_DISCOVERY_BYTES,FALSE,&chunk)) return FALSE;
            for (unsigned j=0;j<ATLAS_VISIT_BYTES;j++)
            {
                u8 combined=chunk.tiles[j]|marked->tiles[j];
                if (combined!=chunk.tiles[j]) changed=TRUE;
                chunk.tiles[j]=combined;
            }
            if (!changed) return TRUE;
            if (old) return FALSE; // invalid duplicate target
            hit=at;old=size;
        }
        at+=size;
    }
    used=at;
    if (!old) chunk=*marked;
    size=Encode(&chunk,encoded);
    // The complete record header chain has been checked. Move newly
    // discovered detail to the newest end, evict only the oldest exact
    // records, and leave the permanent history untouched.
    if (old)
    {
        memmove(state->journal+hit,state->journal+hit+old,used-hit-old);
        used-=old;state->count--;
    }
    while (used-drop+size>ATLAS_DISCOVERY_BYTES)
    {
        u16 n=Header(state->journal,drop,ATLAS_DISCOVERY_BYTES,FALSE,&header,&h);
        drop+=n;remove++;
    }
    memmove(state->journal,state->journal+drop,used-drop);
    used-=drop;state->count-=remove;
    memcpy(state->journal+used,encoded,size);
    used+=size;state->count++;
    memset(state->journal+used,0,ATLAS_DISCOVERY_BYTES-used);
    AddHistory(state,marked);
    return TRUE;
}
// Optional deliberate surveys must not evict any already recorded detail.
// Preview ONLY this existing cave record using the same decoder and encoder
// as MarkChunk. The ordinary streaming transaction stays untouched; no
// journal copy, alternate write path, or partial multi-layer expansion.
bool8 AtlasState_MarkCaveSurvey(struct AtlasSaveState *state,const struct AtlasDiscoveryChunk *marked)
{
    struct AtlasDiscoveryChunk header,merged;
    u8 encoded[58],h;
    u16 at=0,old=0,size;
    if(!Current(state)||!marked||marked->layer!=ATLAS_DISCOVERY_CAVE||!WorldValid(marked->x,marked->y))
        return FALSE;
    for(unsigned i=0;i<state->count;i++)
    {
        size=Header(state->journal,at,ATLAS_DISCOVERY_BYTES,FALSE,&header,&h);
        if(!size)return FALSE;
        if(Same(marked,&header))
        {
            if(old||!Decode(state->journal,at,ATLAS_DISCOVERY_BYTES,FALSE,&merged))return FALSE;
            old=size;
            for(unsigned j=0;j<ATLAS_VISIT_BYTES;j++)merged.tiles[j]|=marked->tiles[j];
        }
        at+=size;
    }
    if(!old || at-old+Encode(&merged,encoded)>ATLAS_DISCOVERY_BYTES)return FALSE;
    return AtlasState_MarkChunk(state,marked);
}

bool8 AtlasState_Mark(struct AtlasSaveState *state,u8 layer,s32 x,s32 y,s32 caveX,s32 caveY)
{
    struct AtlasDiscoveryChunk key;
    u16 tile;
    if (!Current(state) || !KeyFor(layer,x,y,caveX,caveY,&key,&tile)) return FALSE;
    memset(key.tiles,0,sizeof(key.tiles));SetBit(key.tiles,tile);
    return AtlasState_MarkChunk(state,&key);
}
bool8 AtlasState_Visit(struct AtlasSaveState *state,s32 x,s32 y)
{
    return AtlasState_Mark(state,ATLAS_DISCOVERY_SURFACE,x,y,0,0);
}
void AtlasState_Tick(struct AtlasSaveState *state)
{
    if (++state->frames == 60)
    {
        state->frames = 0;
        if (state->seconds != 0xFFFFFFFFu) state->seconds++;
    }
}
