#include "behavior_fixture.h"

static struct AtlasRoam pool;
static struct AtlasBonds history;

static bool8 Allow(const struct AtlasTrack *t, s32 x, s32 y, bool8 trail, void *context)
{
    return TRUE;
}

static struct AtlasTrack *Resident(int x, int y)
{
    struct AtlasActorSpawnKey key;
    assert(AtlasActor_MakeSpawnKey(&key,0,x,y,SPECIES_ZIGZAGOON,34));
    struct AtlasTrack *t=AtlasRoam_Attach(&pool,&key,x,y);
    assert(t);
    t->live=FALSE;
    return t;
}

static void Poll(struct AtlasTrack *t)
{
    t->wait=0;
    AtlasBehavior_Offscreen(&pool,t,&history,t->x,t->y,Allow,NULL);
}

static void Grow(unsigned ticks)
{
    while (ticks--) AtlasOrchard_Tick(&sOrchard);
}

/* Compare cached and uncached appetite against the original expression.
 * The invalid-id cases deliberately leave the cache untouched. */
static void AppetiteEquivalence(void)
{
    const struct AtlasActorSpawnKey key={.worldSeed=0xABCDEFu,.worldX=40074999,.worldY=-9999999,.species=SPECIES_ZIGZAGOON};
    const u32 hash=key.worldSeed ^ (u32)key.worldX*2654435761u ^ (u32)key.worldY*2246822519u ^ key.species;
    const unsigned times[]={0,1,179,180,1000,0xffffffffu};
    for (unsigned id=0;id<=ATLAS_TRACKS+1;id++)
    for (unsigned h=0;h<=1201;h+=13)
    for (unsigned t=0;t<sizeof(times)/sizeof(*times);t++)
    {
        struct AtlasOrchard farm={0};
        bool8 valid=id && id<=ATLAS_TRACKS;
        if (valid) farm.hunger[id-1]=h;
        unsigned want=valid && h ? h-1 : 540+((hash>>12)%661);
        want=times[t]>=BERRY_FULL_HUNGER-want ? BERRY_FULL_HUNGER : want+times[t];
        assert(AtlasOrchard_Appetite(&farm,id,&key,times[t])==want);
        if (valid) assert(farm.hunger[id-1]==want+1);
    }
}
static bool8 AnyTile(int x,int y) { return TRUE; }
static bool8 NoStep(const struct AtlasTrack *t,s32 x,s32 y,bool8 trail,void *context) { return FALSE; }
// Matched actorless meetings use their own facing, not the trainer's
// details or a knowledge leak from the resident list.
static void DetachedSight(void)
{
    static const s8 dx[]={0,0,0,-1,1},dy[]={0,1,-1,0,0};
    unsigned checked=0;
    for(unsigned face=DIR_SOUTH;face<=DIR_EAST;face++)
    for(unsigned peer=DIR_SOUTH;peer<=DIR_EAST;peer++)
    {
        struct AtlasRoam p={0};
        struct AtlasBonds bonds={0};
        struct AtlasRelations rel={0};
        struct AtlasActorSpawnKey k;
        memset(sFieldMind,0,sizeof(sFieldMind));
        memset(&sOrchard,0,sizeof(sOrchard));
        assert(AtlasActor_MakeSpawnKey(&k,0,10,10,SPECIES_ZIGZAGOON,34));
        struct AtlasTrack *a=AtlasRoam_Attach(&p,&k,10,10);assert(a);a->live=FALSE;
        assert(AtlasActor_MakeSpawnKey(&k,0,10+dx[peer],10+dy[peer],SPECIES_ZIGZAGOON,34));
        struct AtlasTrack *b=AtlasRoam_Attach(&p,&k,10+dx[peer],10+dy[peer]);assert(b);b->live=FALSE;
        AtlasBehavior_RecordFacing(1,face);
        a->wait=150;
        AtlasBehavior_Offscreen(&p,a,&bonds,10,10,NoStep,NULL);
        const bool seen=dx[face]*dx[peer]+dy[face]*dy[peer]>=0;
        const u8 ids[ATLAS_ACTOR_ROSTER_CAPACITY]={1,2};
        AtlasBonds_Sync(&bonds,&rel,ids,FALSE);
        assert(AtlasRelations_Read(&rel,0,1)->calm==(unsigned)seen);
        assert(!AtlasRelations_Read(&rel,1,0)->calm);
        assert(a->x==10&&a->y==10&&a->wait==100);
        checked++;
    }
    assert(checked==16);
    // The direct coarse view may have no reliable facing. Reject every
    // cardinal adjacent peer without erasing pre-existing memories.
    for(unsigned peer=DIR_SOUTH;peer<=DIR_EAST;peer++)
    {
        struct AtlasRoam p={0};struct AtlasOrchard farm={0};
        struct AtlasBonds bonds={0};struct AtlasRelations rel={0};
        struct AtlasActorSpawnKey k;
        assert(AtlasActor_MakeSpawnKey(&k,0,10,10,SPECIES_ZIGZAGOON,34));
        struct AtlasTrack *a=AtlasRoam_Attach(&p,&k,10,10);assert(a);a->live=FALSE;
        assert(AtlasActor_MakeSpawnKey(&k,0,10+dx[peer],10+dy[peer],SPECIES_ZIGZAGOON,34));
        struct AtlasTrack *b=AtlasRoam_Attach(&p,&k,10+dx[peer],10+dy[peer]);assert(b);b->live=FALSE;
        AtlasBonds_Observe(&bonds,1,2);
        a->wait=150;
        const struct AtlasFarmView unknown={.x=10,.y=10,.layer=ATLAS_LAYER_SURFACE,.facing=DIR_NONE,.clear=AnyTile,.flower=AnyTile,.permit=NoStep};
        AtlasEcology_Poll(&farm,&p,a,&bonds,&unknown);
        const u8 ids[ATLAS_ACTOR_ROSTER_CAPACITY]={1,2};
        AtlasBonds_Sync(&bonds,&rel,ids,FALSE);
        assert(AtlasRelations_Read(&rel,0,1)->calm==1);
        assert(!AtlasRelations_Read(&rel,1,0)->calm);
    }
    memset(sFieldMind,0,sizeof(sFieldMind));
    memset(&sOrchard,0,sizeof(sOrchard));
    puts("PASS detached own-facing 16 ordered cardinal encounters and four unknown-facing existing-memory controls");
}
static void LayerEcology(void)
{
    struct AtlasRoam p={0};
    struct AtlasOrchard farm={0};
    struct AtlasBonds bonds={0};
    struct AtlasRelations rel={0};
    struct AtlasActorSpawnKey k;
    assert(AtlasActor_MakeSpawnKey(&k,9,10,10,SPECIES_ZIGZAGOON,34));
    struct AtlasTrack *land=AtlasRoam_Attach(&p,&k,10,10);
    assert(land);land->live=FALSE;
    assert(AtlasActor_MakeSpawnKeyLayer(&k,9,10,11,SPECIES_MAGIKARP,34,ATLAS_LAYER_UNDERWATER));
    struct AtlasTrack *fish=AtlasRoam_Attach(&p,&k,10,11);
    assert(fish);fish->live=FALSE;
    k.worldX=11;
    struct AtlasTrack *peer=AtlasRoam_Attach(&p,&k,11,11);
    assert(peer);peer->live=FALSE;
    struct AtlasFarmView view={.x=10,.y=10,.layer=ATLAS_LAYER_SURFACE,.facing=DIR_EAST,.clear=AnyTile,.flower=AnyTile,.permit=NoStep};
    land->wait=150;
    farm.hunger[0]=1201;
    AtlasEcology_Poll(&farm,&p,land,&bonds,&view);
    view.layer=ATLAS_LAYER_UNDERWATER;
    land->wait=0;
    AtlasEcology_Poll(&farm,&p,land,&bonds,&view);
    assert(AtlasOrchard_Stock(&farm,10,10)==1 && farm.hunger[0]==1201);
    view.y=11;
    fish->wait=0;
    farm.hunger[1]=1201;
    AtlasEcology_Poll(&farm,&p,fish,&bonds,&view);
    assert(AtlasOrchard_Stock(&farm,10,11)==1 && farm.hunger[1]==1201);
    u8 ids[ATLAS_ACTOR_ROSTER_CAPACITY]={1,2,3};
    AtlasBonds_Sync(&bonds,&rel,ids,FALSE);
    assert(AtlasRelations_Read(&rel,1,2)->calm==1);
    assert(!AtlasRelations_Read(&rel,0,1)->calm && !AtlasRelations_Read(&rel,1,0)->calm);
    view.layer=ATLAS_LAYER_SURFACE;
    view.y=10;
    land->wait=0;
    AtlasEcology_Poll(&farm,&p,land,&bonds,&view);
    assert(!AtlasOrchard_Stock(&farm,10,10) && farm.hunger[0]==1);
    puts("PASS ecology contacts current same layer, underwater cannot harvest surface food");
}
int main(void)
{
    // Unvisited flowers are not a map overlay. Only a current, in-range,
    // ripe wildlife objective may carry the focal branch presentation.
    s16 vx,vy;
    assert(!AtlasBehavior_Crop(ATLAS_BEDS,10,10,&vx,&vy));
    sForage.active=1;sForage.idle=240;sForage.x=-1;sForage.y=10;
    assert(AtlasBehavior_Crop(ATLAS_BEDS,0,10,&vx,&vy)==3 && vx==-1 && !vy);
    sForage.phase=FEEDING;
    assert(AtlasBehavior_Crop(ATLAS_BEDS,0,10,&vx,&vy)==4);
    sForage.phase=CONTESTED;
    assert(AtlasBehavior_Crop(ATLAS_BEDS,0,10,&vx,&vy)==5);
    assert(!AtlasBehavior_Crop(ATLAS_BEDS,8,10,&vx,&vy));
    assert(!AtlasBehavior_Crop(ATLAS_BEDS,0,17,&vx,&vy));
    submerged=TRUE;assert(!AtlasBehavior_Crop(ATLAS_BEDS,0,10,&vx,&vy));submerged=FALSE;
    assert(AtlasOrchard_Pick(&sOrchard,-1,10,TRUE));
    assert(!AtlasBehavior_Crop(ATLAS_BEDS,0,10,&vx,&vy));
    Grow(299);assert(AtlasBehavior_Crop(0,0,10,&vx,&vy)==1);
    Grow(1);assert(AtlasBehavior_Crop(0,0,10,&vx,&vy)==2);
    Grow(299);assert(AtlasBehavior_Crop(0,0,10,&vx,&vy)==2);
    Grow(1);assert(!AtlasBehavior_Crop(0,0,10,&vx,&vy)); // focal, not duplicate
    sForage.active=0;
    assert(AtlasBehavior_Crop(0,0,10,&vx,&vy)==3);
    assert(AtlasOrchard_Stock(&sOrchard,-1,10)==1);
    assert(AtlasOrchard_Pick(&sOrchard,-1,10,FALSE) && !AtlasOrchard_Stock(&sOrchard,-1,10));
    AtlasBehavior_ResetFarm();memset(&sForage,0,sizeof(sForage));
    assert(!AtlasBehavior_Crop(0,0,10,&vx,&vy));
    AppetiteEquivalence();
    DetachedSight();
    LayerEcology();
    struct AtlasTrack *t=Resident(8,10);
    flower=1;
    sOrchard.hunger[0]=1201;
    Poll(t);
    assert(t->x==9);
    Poll(t);
    assert(t->x==10);
    wall=1;
    Poll(t);
    assert(!Depleted(11,10));
    wall=0;
    t->x=t->y=10;
    sForage.active=TRUE;
    sForage.x=11;
    sForage.y=10;
    Poll(t);
    assert(!Depleted(11,10));
    sForage.active=FALSE;
    t->x=t->y=10;
    Poll(t);
    assert(Depleted(11,10) && sOrchard.hunger[0]==1);
    assert(!AtlasOrchard_Pick(&sOrchard,11,10,FALSE));
    s16 dx,dy;
    assert(AtlasBehavior_Crop(0,16,10,&dx,&dy)==1 && dx==-5 && !dy);
    Grow(119);
    assert(!AtlasOrchard_Tend(&sOrchard,11,10));
    Grow(1);
    Poll(t);
    assert(AtlasBehavior_Crop(0,16,10,&dx,&dy)==2);
    assert(!AtlasOrchard_Tend(&sOrchard,11,10));
    Grow(329);
    assert(Depleted(11,10));
    Grow(1);
    assert(AtlasBehavior_Crop(0,16,10,&dx,&dy)==3);
    assert(AtlasOrchard_Stock(&sOrchard,11,10)==2);
    assert(AtlasOrchard_Pick(&sOrchard,11,10,FALSE));
    assert(AtlasOrchard_Pick(&sOrchard,11,10,TRUE));
    assert(!AtlasOrchard_Pick(&sOrchard,11,10,FALSE));

    Resident(10,11);
    AtlasBehavior_RecordFacing(1,DIR_SOUTH);
    u8 ids[ATLAS_ACTOR_ROSTER_CAPACITY]={1,2};
    for (unsigned n=0;n<FAMILIAR;n++)
    {
        t->wait=150;
        AtlasBehavior_Offscreen(&pool,t,&history,10,10,Allow,NULL);
    }
    AtlasBonds_Sync(&history,&sRelations,ids,FALSE);
    assert(AtlasField_Calm(0,1)==FAMILIAR && !AtlasField_Calm(1,0));
    AtlasBehavior_NewResident(1);
    assert(!sOrchard.hunger[0]);

    AtlasBehavior_ResetFarm();
    assert(AtlasOrchard_Pick(&sOrchard,-1,0,TRUE));
    Grow(599);
    assert(!AtlasOrchard_Pick(&sOrchard,ATLAS_WORLD_WIDTH-1,0,FALSE));
    Grow(1);
    assert(AtlasOrchard_Stock(&sOrchard,-1,0)==1);
    for (int i=0;i<ATLAS_BEDS-2;i++) assert(AtlasOrchard_Pick(&sOrchard,i,0,TRUE));
    assert(!AtlasOrchard_Pick(&sOrchard,20,0,TRUE));
    assert(AtlasOrchard_Pick(&sOrchard,20,0,FALSE));
    assert(AtlasOrchard_Pick(&sOrchard,21,0,FALSE));
    assert(!AtlasOrchard_Pick(&sOrchard,22,0,FALSE));
    assert(!AtlasOrchard_Stock(&sOrchard,0,0));
    return 0;
}
