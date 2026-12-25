#include "global.h"
#include "atlas_spatial_footprint.h"

enum {
    TERRAIN_MASK=15, STRENGTH_SHIFT=4,
    VISITS_MASK=15, DEPARTED=16, AGE_SHIFT=5, MAX_CELL_AGE=7
};

static unsigned Strength(const struct AtlasSpatialFootprintRecord *r){return r->terrainStrength>>STRENGTH_SHIFT;}
static unsigned Visits(const struct AtlasSpatialFootprintRecord *r){return r->visitsDepartureAge&VISITS_MASK;}
static unsigned Age(const struct AtlasSpatialFootprintRecord *r){return r->visitsDepartureAge>>AGE_SHIFT;}
static bool8 TerrainValid(unsigned t){return t>ATLAS_FOOTPRINT_WATER && t<ATLAS_FOOTPRINT_TERRAIN_COUNT;}

static bool8 KeyMatchesWorld(const struct AtlasSpatialFootprint *pool,const struct AtlasActorSpawnKey *key)
{
    return pool && pool->version && AtlasActor_SpawnKeyValid(key)
        && key->layer==ATLAS_LAYER_SURFACE && key->worldSeed==pool->seed
        && key->generationVersion==pool->version;
}

static s32 Wrap(s32 x)
{
    if((u32)x<ATLAS_WORLD_WIDTH)return x;
    x%=ATLAS_WORLD_WIDTH;
    return x<0?x+ATLAS_WORLD_WIDTH:x;
}

static bool8 Offsets(const struct AtlasActorSpawnKey *key,s32 x,s32 y,s8 *dx,s8 *dy)
{
    if(y < -ATLAS_WORLD_HALF_HEIGHT || y>=ATLAS_WORLD_HALF_HEIGHT)return FALSE;
    x=Wrap(x)-key->worldX;
    if(x>ATLAS_WORLD_WIDTH/2)x-=ATLAS_WORLD_WIDTH;
    else if(x < -ATLAS_WORLD_WIDTH/2)x+=ATLAS_WORLD_WIDTH;
    y-=key->worldY;
    if(x < -ATLAS_SPATIAL_FOOTPRINT_OFFSET || x>ATLAS_SPATIAL_FOOTPRINT_OFFSET
     || y < -ATLAS_SPATIAL_FOOTPRINT_OFFSET || y>ATLAS_SPATIAL_FOOTPRINT_OFFSET)return FALSE;
    *dx=x;*dy=y;
    return TRUE;
}

static unsigned Distance(s8 ax,s8 ay,s8 bx,s8 by)
{
    // All offsets are local signed tiles, so differences cannot overflow.
    return (ax>bx?ax-bx:bx-ax)+(ay>by?ay-by:by-ay);
}

/* Bounds fit a 22-bit column and a biased 21-bit signed row, even at
 * the smallest grain. Five spare high bits encode slot recency. */
enum { COL_MASK=(1u<<22)-1, ROW_MASK=(1u<<21)-1, ROW_BIAS=1u<<20 };
static const u8 areaShift[ATLAS_AREA_TIERS]={4,7,10};
static const u16 areaPeriod[ATLAS_AREA_TIERS]={7200,14400,28800};
_Static_assert((ATLAS_WORLD_WIDTH-1)/16<=COL_MASK && (ATLAS_WORLD_HALF_HEIGHT+15)/16<ROW_BIAS,"Packed area coordinate range");
static unsigned Read24(const u8 *p){return p[0]|((unsigned)p[1]<<8)|((unsigned)p[2]<<16);}
static void Write24(u8 *p,unsigned v){p[0]=v;p[1]=v>>8;p[2]=v>>16;}
static s32 GridRow(s32 y,unsigned shift){return y>=0?(y>>shift):-(s32)(((u32)-y+((1u<<shift)-1))>>shift);}
static unsigned AreaAge(const struct AtlasAreaRecord *r){return (r->col[2]>>6)|((r->row[2]>>5)<<2);}
static unsigned AreaPower(const struct AtlasAreaRecord *r){return r->strengthVisits&15;}
static void BumpAge(struct AtlasAreaRecord *r){
    unsigned age=AreaAge(r);if(age>=31)return;age++;
    r->col[2]=(r->col[2]&63)|((age&3)<<6);
    r->row[2]=(r->row[2]&31)|((age>>2)<<5);
}
static bool8 DecodeArea(const struct AtlasAreaRecord *r,unsigned tier,struct AtlasSpatialArea *a){
    unsigned shift=areaShift[tier],side=1u<<shift,col=Read24(r->col)&COL_MASK;
    s32 row=(s32)(Read24(r->row)&ROW_MASK)-(s32)ROW_BIAS;
    if(!AreaPower(r)||!(r->strengthVisits>>4)||col>((ATLAS_WORLD_WIDTH-1u)>>shift)||
       row<GridRow(-ATLAS_WORLD_HALF_HEIGHT,shift)||row>GridRow(ATLAS_WORLD_HALF_HEIGHT-1,shift))return FALSE;
    a->x=(s32)(col<<shift);a->y=row*(s32)side;a->side=side;
    a->strength=AreaPower(r);a->visits=r->strengthVisits>>4;return TRUE;
}
static unsigned WrapDistance(s32 a,s32 b){
    unsigned d=a>b?a-b:b-a;return d>ATLAS_WORLD_WIDTH-d?ATLAS_WORLD_WIDTH-d:d;
}
static bool8 LeftArea(const struct AtlasSpatialArea *a,s32 x,s32 y){
    s32 endX=a->x+a->side-1,endY=a->y+a->side-1;
    if(endX>=ATLAS_WORLD_WIDTH)endX=ATLAS_WORLD_WIDTH-1;
    unsigned dx=0,dy=y<a->y?a->y-y:y>endY?y-endY:0;
    if(x<a->x||x>endX){unsigned a0=WrapDistance(x,a->x),a1=WrapDistance(x,endX);dx=a0<a1?a0:a1;}
    return dx+dy>1;
}
static bool8 WeakerArea(const struct AtlasAreaRecord *a,const struct AtlasAreaRecord *b){
    if(AreaPower(a)!=AreaPower(b))return AreaPower(a)<AreaPower(b);
    if((a->strengthVisits>>4)!=(b->strengthVisits>>4))return (a->strengthVisits>>4)<(b->strengthVisits>>4);
    return AreaAge(a)>AreaAge(b);
}
static void ObserveAreas(struct AtlasAreaOwner *o,s32 x,s32 y){
    if(o->observed && o->lastX==x && o->lastY==y)return;
    for(unsigned t=0;t<ATLAS_AREA_TIERS;t++){
        unsigned sh=areaShift[t],col=(u32)x>>sh; s32 row=GridRow(y,sh);
        bool8 same=o->observed && col==((u32)o->lastX>>sh) && row==GridRow(o->lastY,sh);
        struct AtlasAreaRecord *rs=o->records[t];unsigned empty=ATLAS_AREA_SLOTS,weak=0,found=ATLAS_AREA_SLOTS;
        for(unsigned i=0;i<ATLAS_AREA_SLOTS;i++){
            struct AtlasAreaRecord *r=&rs[i];struct AtlasSpatialArea a;
            if(!DecodeArea(r,t,&a)){if(empty==ATLAS_AREA_SLOTS)empty=i;continue;}
            bool8 match=col==(Read24(r->col)&COL_MASK) && (unsigned)(row+(s32)ROW_BIAS)==(Read24(r->row)&ROW_MASK);
            if(match)found=i;
            else if(!(o->departed[t]&(1u<<i)) && LeftArea(&a,x,y))o->departed[t]|=1u<<i;
            if(WeakerArea(r,&rs[weak]))weak=i;
        }
        if(same)continue; /* No farm/re-creation by standing in an expired area. */
        unsigned idx=found,strength=4,visits=1;
        if(found!=ATLAS_AREA_SLOTS){
            if(!(o->departed[t]&(1u<<idx)))continue;
            strength=AreaPower(&rs[idx])+4;if(strength>15)strength=15;
            visits=(rs[idx].strengthVisits>>4)+1;if(visits>15)visits=15;
        }else {
            idx=empty!=ATLAS_AREA_SLOTS?empty:weak;
            if(empty==ATLAS_AREA_SLOTS && AreaPower(&rs[idx])>4)continue;
        }
        Write24(rs[idx].col,col);Write24(rs[idx].row,(unsigned)(row+(s32)ROW_BIAS));
        rs[idx].strengthVisits=(visits<<4)|strength;o->departed[t]&=~(1u<<idx);
        for(unsigned i=0;i<ATLAS_AREA_SLOTS;i++)if(i!=idx && AreaPower(&rs[i]))BumpAge(&rs[i]);
    }
    o->observed=TRUE;o->lastX=x;o->lastY=y;
}
static unsigned Elapsed(u16 *clock,unsigned ticks,unsigned period){
    if(ticks<period){unsigned v=*clock+ticks;if(v<period){*clock=v;return 0;}*clock=v-period;return 1;}
    unsigned steps=ticks/period,v=*clock+ticks%period;
    if(v>=period){v-=period;steps++;}*clock=v;return steps;
}
static void AgeAreas(struct AtlasSpatialFootprint *pool,unsigned ticks){
    for(unsigned t=0;t<ATLAS_AREA_TIERS;t++){
        unsigned steps=Elapsed(&pool->areaClocks[t],ticks,areaPeriod[t]);if(!steps)continue;
        for(unsigned n=0;n<ATLAS_SPATIAL_FOOTPRINT_INDIVIDUALS;n++)
            for(unsigned i=0;i<ATLAS_AREA_SLOTS;i++){
                struct AtlasAreaOwner *o=&pool->area[n];struct AtlasAreaRecord *r=&o->records[t][i];
                unsigned s=AreaPower(r);if(!s)continue;
                if(steps>=s){memset(r,0,sizeof(*r));o->departed[t]&=~(1u<<i);}
                else r->strengthVisits=(r->strengthVisits&0xf0)|(s-steps);
            }
    }
}

void AtlasSpatialFootprint_Reset(struct AtlasSpatialFootprint *pool,u32 seed,u16 version)
{
    if(!pool)return;
    memset(pool,0,sizeof(*pool));pool->seed=seed;pool->version=version;
}

void AtlasSpatialFootprint_Advance(struct AtlasSpatialFootprint *pool,unsigned ticks)
{
    if(!pool || !pool->version || !ticks)return;
    AgeAreas(pool,ticks);
    unsigned steps=Elapsed(&pool->decayClock,ticks,ATLAS_SPATIAL_FOOTPRINT_DECAY_TICKS);
    if(!steps)return;
    for(unsigned i=0;i<ATLAS_SPATIAL_FOOTPRINT_INDIVIDUALS;i++)
        for(unsigned p=0;p<ATLAS_SPATIAL_FOOTPRINT_CELLS;p++)
        {
            struct AtlasSpatialFootprintRecord *r=&pool->individuals[i].cells[p];
            unsigned strength=Strength(r);
            if(!strength)continue;
            if(steps>=strength)memset(r,0,sizeof(*r));
            else r->terrainStrength=(r->terrainStrength&TERRAIN_MASK)|((strength-steps)<<STRENGTH_SHIFT);
        }
}

static unsigned TotalStrength(const struct AtlasSpatialFootprintIndividual *i)
{
    unsigned total=0;
    for(unsigned p=0;p<ATLAS_SPATIAL_FOOTPRINT_CELLS;p++)total+=Strength(&i->cells[p]);
    return total;
}

static struct AtlasSpatialFootprintIndividual *FindOrAllocate(struct AtlasSpatialFootprint *pool,
                                                const struct AtlasActorSpawnKey *key)
{
    struct AtlasSpatialFootprintIndividual *free=NULL,*weak=NULL;
    unsigned lowest=0;
    for(unsigned n=0;n<ATLAS_SPATIAL_FOOTPRINT_INDIVIDUALS;n++)
    {
        struct AtlasSpatialFootprintIndividual *i=&pool->individuals[n];
        if(AtlasActor_SpawnKeyEquals(&i->key,key))return i;
        if(!i->key.species){if(!free)free=i;continue;}
        // No 48-entry scans for ordinary, already-known owners: defer
        // aggregate eviction comparisons until no identity matched.
    }
    if(!free)
        for(unsigned n=0;n<ATLAS_SPATIAL_FOOTPRINT_INDIVIDUALS;n++)
        {
            struct AtlasSpatialFootprintIndividual *i=&pool->individuals[n];
            unsigned sum=TotalStrength(i);
            for(unsigned t=0;t<ATLAS_AREA_TIERS;t++)
                for(unsigned p=0;p<ATLAS_AREA_SLOTS;p++)sum+=AreaPower(&pool->area[n].records[t][p]);
            if(!weak || sum<lowest || (sum==lowest && i->age>weak->age))
                {weak=i;lowest=sum;}
        }
    struct AtlasSpatialFootprintIndividual *i=free?free:weak;
    if(!i)return NULL;
    memset(&pool->area[i-pool->individuals],0,sizeof(pool->area[0]));
    memset(i,0,sizeof(*i));i->key=*key;
    return i;
}

static void Touch(struct AtlasSpatialFootprint *pool,struct AtlasSpatialFootprintIndividual *owner,
                  struct AtlasSpatialFootprintRecord *record)
{
    // Bounded relative ages, not a wrapping clock saved in every cell.
    // Once saturated, equal recency ties deterministically by slot index.
    for(unsigned n=0;n<ATLAS_SPATIAL_FOOTPRINT_INDIVIDUALS;n++)
    {
        struct AtlasSpatialFootprintIndividual *i=&pool->individuals[n];
        if(i!=owner && i->key.species && i->age<255)i->age++;
    }
    owner->age=0;
    for(unsigned p=0;p<ATLAS_SPATIAL_FOOTPRINT_CELLS;p++)
    {
        struct AtlasSpatialFootprintRecord *r=&owner->cells[p];
        if(r!=record && Strength(r) && Age(r)<MAX_CELL_AGE)
            r->visitsDepartureAge+=1u<<AGE_SHIFT;
    }
    // Preserve visit count, clear departure and age only on now-recorded visit.
    record->visitsDepartureAge&=VISITS_MASK;
}

static bool8 Weaker(const struct AtlasSpatialFootprintRecord *a,const struct AtlasSpatialFootprintRecord *b)
{
    return Strength(a)<Strength(b)
        || (Strength(a)==Strength(b) &&
            (Visits(a)<Visits(b) || (Visits(a)==Visits(b) && Age(a)>Age(b))));
}

bool8 AtlasSpatialFootprint_Observe(struct AtlasSpatialFootprint *pool,const struct AtlasActorSpawnKey *key,
                                    s32 x,s32 y,u8 terrain)
{
    s8 dx,dy;
    if(!KeyMatchesWorld(pool,key) || !TerrainValid(terrain) || (y< -ATLAS_WORLD_HALF_HEIGHT || y>=ATLAS_WORLD_HALF_HEIGHT))return FALSE;
    struct AtlasSpatialFootprintIndividual *owner=FindOrAllocate(pool,key);
    if(!owner)return FALSE;
    x=Wrap(x);ObserveAreas(&pool->area[owner-pool->individuals],x,y);
    if(!Offsets(key,x,y,&dx,&dy))return FALSE;
    // Only a distinct settled position needs the footprint stencil/eviction
    // scan. Idle field frames neither give recency credit nor refresh decay.
    if(owner->observed && owner->lastDx==dx && owner->lastDy==dy)return FALSE;
    owner->observed=TRUE;owner->lastDx=dx;owner->lastDy=dy;
    struct AtlasSpatialFootprintRecord *same=NULL,*free=NULL,*weak=NULL;
    for(unsigned p=0;p<ATLAS_SPATIAL_FOOTPRINT_CELLS;p++)
    {
        struct AtlasSpatialFootprintRecord *r=&owner->cells[p];
        if(!Strength(r)){if(!free)free=r;continue;}
        unsigned distance=Distance(dx,dy,r->dx,r->dy);
        if(!distance)same=r;
        if(distance>ATLAS_SPATIAL_FOOTPRINT_DEPART_RADIUS)r->visitsDepartureAge|=DEPARTED;
        if(!weak || Weaker(r,weak))weak=r;
    }
    if(same)
    {
        if(!(same->visitsDepartureAge&DEPARTED))return FALSE;
        unsigned strength=Strength(same)+ATLAS_SPATIAL_FOOTPRINT_REINFORCEMENT,visits=Visits(same)+1;
        if(strength>ATLAS_SPATIAL_FOOTPRINT_MAX_STRENGTH)strength=ATLAS_SPATIAL_FOOTPRINT_MAX_STRENGTH;
        if(visits>ATLAS_SPATIAL_FOOTPRINT_MAX_VISITS)visits=ATLAS_SPATIAL_FOOTPRINT_MAX_VISITS;
        same->terrainStrength=terrain|(strength<<STRENGTH_SHIFT);
        same->visitsDepartureAge=visits;
        Touch(pool,owner,same);
        return TRUE;
    }
    struct AtlasSpatialFootprintRecord *r=free?free:weak;
    if(!r || (!free && Strength(r)>ATLAS_SPATIAL_FOOTPRINT_INITIAL_STRENGTH))return FALSE;
    r->dx=dx;r->dy=dy;
    r->terrainStrength=terrain|(ATLAS_SPATIAL_FOOTPRINT_INITIAL_STRENGTH<<STRENGTH_SHIFT);
    r->visitsDepartureAge=1;
    Touch(pool,owner,r);
    return TRUE;
}

static const struct AtlasSpatialFootprintIndividual *FindOwner(const struct AtlasSpatialFootprint *pool,
                                                               const struct AtlasActorSpawnKey *key)
{
    for(unsigned i=0;i<ATLAS_SPATIAL_FOOTPRINT_INDIVIDUALS;i++)
        if(AtlasActor_SpawnKeyEquals(&pool->individuals[i].key,key))return &pool->individuals[i];
    return NULL;
}

static bool8 Decode(const struct AtlasSpatialFootprintRecord *r,const struct AtlasActorSpawnKey *key,
                    struct AtlasSpatialFootprintCell *out)
{
    if(!Strength(r) || !TerrainValid(r->terrainStrength&TERRAIN_MASK)|| !Visits(r)
     || r->dx < -ATLAS_SPATIAL_FOOTPRINT_OFFSET || r->dy < -ATLAS_SPATIAL_FOOTPRINT_OFFSET)return FALSE;
    s32 y=key->worldY+r->dy;
    if(y < -ATLAS_WORLD_HALF_HEIGHT || y>=ATLAS_WORLD_HALF_HEIGHT)return FALSE;
    out->x=Wrap(key->worldX+r->dx);out->y=y;
    out->terrain=r->terrainStrength&TERRAIN_MASK;
    out->strength=Strength(r);out->visits=Visits(r);out->age=Age(r);
    return TRUE;
}

bool8 AtlasSpatialFootprint_Get(const struct AtlasSpatialFootprint *pool,const struct AtlasActorSpawnKey *key,
                                unsigned index,struct AtlasSpatialFootprintCell *out)
{
    if(!out)return FALSE;
    memset(out,0,sizeof(*out));
    if(!KeyMatchesWorld(pool,key) || index>=ATLAS_SPATIAL_FOOTPRINT_CELLS)return FALSE;
    const struct AtlasSpatialFootprintIndividual *owner=FindOwner(pool,key);
    return owner && Decode(&owner->cells[index],key,out);
}

bool8 AtlasSpatialFootprint_Find(const struct AtlasSpatialFootprint *pool,const struct AtlasActorSpawnKey *key,
                                 s32 x,s32 y,struct AtlasSpatialFootprintCell *out)
{
    s8 dx,dy;
    if(!out)return FALSE;
    memset(out,0,sizeof(*out));
    if(!KeyMatchesWorld(pool,key) || !Offsets(key,x,y,&dx,&dy))return FALSE;
    const struct AtlasSpatialFootprintIndividual *owner=FindOwner(pool,key);
    if(!owner)return FALSE;
    for(unsigned p=0;p<ATLAS_SPATIAL_FOOTPRINT_CELLS;p++)
    {
        const struct AtlasSpatialFootprintRecord *r=&owner->cells[p];
        if(Strength(r) && r->dx==dx && r->dy==dy)return Decode(r,key,out);
    }
    return FALSE;
}

bool8 AtlasSpatialFootprint_GetArea(const struct AtlasSpatialFootprint *pool,
    const struct AtlasActorSpawnKey *key,unsigned tier,unsigned slot,struct AtlasSpatialArea *out)
{
    if(!out)return FALSE;
    memset(out,0,sizeof(*out));
    if(!KeyMatchesWorld(pool,key) || tier>=ATLAS_AREA_TIERS || slot>=ATLAS_AREA_SLOTS)return FALSE;
    const struct AtlasSpatialFootprintIndividual *owner=FindOwner(pool,key);
    return owner && DecodeArea(&pool->area[owner-pool->individuals].records[tier][slot],tier,out);
}
